/*
 * Host harness for the Toaplan core: loads a set through the same
 * loader as the firmware, runs it, dumps frames as PPM and the audio as WAV,
 * or plays it in a window (live mode).
 *
 *   ./hosttest/tp_host <romroot> [set] <frames> <dump-every-N> [outdir] [options]
 *
 * <romroot> holds the set folders as on the SD card (ZEROWING, HELLFIRE,
 * OUTZONE, TRUXTON);
 * [set] is a folder or MAME's set name.
 *
 * Options:
 *   --variant N    the version of the set (see tp_sets.c); by default the
 *                  first one found
 *   --wav FILE     write the audio (stereo, 16-bit, 44.1 kHz)
 *   --coin F       insert a coin at frame F (held for 6 frames)
 *   --start F      press 1P start at frame F (held for 6 frames)
 *   --play F       from frame F: left and right in turn, button 1 often,
 *                  button 2 now and then
 *   --keys F:MASK  hold inputs MASK (TP_IN_*, hex) from frame F for 6 frames
 *   --hold MASK F G  hold inputs MASK (hex) from frame F to frame G
 *   --reset F      at frame F, reset the game (the settings menu's Reset)
 *   --sndmask MASK the sound heard: bit 0 the YM3812
 *   --dsw0 N, --dsw1 N, --tjump N, --opts N  the DIP switches, the territory
 *                  jumpers and the port's options (TP_OPT_*) instead of the
 *                  set's defaults
 *   --store        run from a copy made by the flash store (pico_shared's
 *                  flashstore_core.c), each part compared with the loader's;
 *                  --window N: its window (default: the board's smallest)
 *   --hash FILE    write, per frame, a CRC32 of the RAM, for comparing two
 *                  builds of the core
 *   --video FILE   every frame, as raw RGB24 (320x240), for
 *                  ffmpeg -f rawvideo -pix_fmt rgb24 -s 320x240 -r 60 -i FILE
 *   --view N       the dumped frames as a view of the picture alone, at its
 *                  size (tp_view_t): 0 the raster (320x240), 1 the raster
 *                  turned half round, 2 upright (240x320); written as
 *                  outdir/view_NNNNN.ppm
 *   --watch ADDR   print a byte of the shared RAM (the Z80's 8000-87ff, hex)
 *                  when it changes; up to eight
 *   --fbhash FILE  write, per frame, a CRC32 of the picture in each view
 *                  (raster, turned, upright), for proving that a change of
 *                  the renderer draws the same
 *   --profile F    from frame F, count the 68000's opcode handlers; with
 *   --handlers FILE  write the busiest to FILE, the hot list of
 *                  tools/m68k_dispatch.py (build.sh sets TP_M68K_PROFILE)
 *
 * Environment:
 *   TP_DUMP="F G DIR"  write the video state after each frame F..G (the BCU
 *                  and both palettes, DIR/state_NNNNN.bin)
 *   TP_DUMPROM=FILE    write the 68000's program as loaded (16-bit words in
 *                  the host's order), for a disassembler
 *
 * Built with DEFS=-DTP_Z80_COUNT=1 hosttest/build.sh, also:
 *   --count N      every N frames, the Z80's instructions a frame and the
 *                  cycles its polling loops were skipped
 *   --pchist sound F  the Z80's instructions by address from frame F on, the
 *                  busiest printed at the end
 *
 * Every dumped frame is outdir/frame_NNNNN.ppm (320x240, the raster). A
 * summary line per second reports the time spent per frame and what the
 * machine did.
 *
 * Live mode (built with SDL2, see build.sh):
 *
 *   ./hosttest/tp_host <romroot> [set] [frames] [dump-every-N] [outdir] --live [options]
 *
 * shows the frames in a window, plays the sound and reads the keyboard, in
 * real time. --scale N sizes the window, --mute leaves the sound out. The
 * keys are those of a USB keyboard on the board (tp_input.c, a keyboard plays
 * as a NES pad): arrows joystick, Z or V button 1 (shoot), X or C button 2
 * (bomb), A coin (when released), S start; also MAME's 5 coin, 1 start, 2 two
 * player start. Space pauses, N steps a frame while paused, Tab (held)
 * fast-forwards, F12 dumps the frame, Esc quits.
 *
 * From pico-robocop2's tp_host.c.
 */
#include <ctype.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>

#include "tp.h"
#include "flashstore_host.h" /* --store */
#include "tp_internal.h"
#include "tp_input.h"
#if HOST_SDL
#include "host_sdl.h"
#endif

#define SAMPLERATE 44100
#define SAMPLES_PER_FRAME (SAMPLERATE / 60)
#define CANVAS_W 320
#define CANVAS_H 240
#define MAX_KEYS 64

/* the 68000's instructions by 4 KB page of its address space (the hook of
 * musashi/m68kconf.h), for --profile: the ROM pages read most, to keep in
 * SRAM on the board */
static uint32_t m68k_pages[4096];
static uint32_t m68k_insns;
static int profile_from = -1, profile_on;
static const char *handlers_path;
static const char *fbhash_path; /* --handlers FILE: per handler, for m68k_dispatch.py --hot */
#include "musashi/tp_m68k_dispatch.h"
#include "musashi/tp_m68k_names.h"
extern const uint16_t *tp_fetch_page[256];
static uint32_t handler_count[TP_M68K_NHANDLERS];
void tp_m68k_profile_hook(unsigned int pc)
{
    if (!profile_on)
        return;
    pc &= 0xffffff;
    m68k_pages[(pc >> 12) & 0xfff]++;
    m68k_insns++;
    if (pc < 0x100000)
        handler_count[tp_m68k_index[tp_fetch_page[pc >> 12][(pc & 0xfff) >> 1]]]++;
}
extern int tp_snd_mask;
extern uint32_t tp_snd_writes;
extern uint32_t tp_snd_rhythm;

/* The machine's data is kept until the end: no leak reports for it. */
const char *__asan_default_options(void)
{
    return "detect_leaks=0";
}

/* --- stdio implementation of tp_io_t --------------------------------------- */

static int host_list_dir(void *ctx, const char *dir, tp_dir_cb cb, void *arg)
{
    (void)ctx;
    DIR *d = opendir(dir);
    if (!d)
        return 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL)
    {
        if (e->d_name[0] == '.')
            continue;
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        struct stat st;
        if (stat(path, &st) != 0)
            continue;
        cb(arg, e->d_name, (uint32_t)st.st_size, S_ISDIR(st.st_mode));
    }
    closedir(d);
    return 1;
}

static void *host_open(void *ctx, const char *path)
{
    (void)ctx;
    return fopen(path, "rb");
}

static uint32_t host_size(void *ctx, void *f)
{
    (void)ctx;
    long cur = ftell((FILE *)f);
    fseek((FILE *)f, 0, SEEK_END);
    long n = ftell((FILE *)f);
    fseek((FILE *)f, cur, SEEK_SET);
    return (uint32_t)n;
}

static int host_read_at(void *ctx, void *f, uint32_t ofs, void *buf, uint32_t len)
{
    (void)ctx;
    if (fseek((FILE *)f, ofs, SEEK_SET) != 0)
        return -1;
    return (int)fread(buf, 1, len, (FILE *)f);
}

static void host_close(void *ctx, void *f)
{
    (void)ctx;
    fclose((FILE *)f);
}

/* The loader's scratch memory, counted. */
static uint32_t scratch_now, scratch_peak;

static void *scratch_alloc(void *ctx, uint32_t size)
{
    (void)ctx;
    uint32_t *p = malloc(size + 8);
    p[0] = size;
    scratch_now += size;
    if (scratch_now > scratch_peak)
        scratch_peak = scratch_now;
    return p + 2;
}

static void scratch_free(void *ctx, void *p)
{
    (void)ctx;
    uint32_t *h = (uint32_t *)p - 2;
    scratch_now -= h[0];
    free(h);
}

static const tp_io_t io = {NULL,         host_list_dir, host_open,     host_size,
                           host_read_at, host_close,    scratch_alloc, scratch_free};

/* The machine's data: PSRAM on the board, counted. */
static uint32_t data_total;
static void *host_alloc(uint32_t size)
{
    data_total += size;
    return malloc(size);
}

static void *fast_alloc(uint32_t size) { return malloc(size); }

/* --- output helpers ------------------------------------------------------ */

static uint32_t rgb555(uint16_t p)
{
    return (uint32_t)(((p >> 10) & 0x1f) * 255 / 31) << 16 | (uint32_t)(((p >> 5) & 0x1f) * 255 / 31) << 8 |
           (uint32_t)((p & 0x1f) * 255 / 31);
}

static void put_rgb(FILE *f, const uint16_t *fb)
{
    static uint8_t rgb[CANVAS_W * CANVAS_H * 3];
    for (int i = 0; i < CANVAS_W * CANVAS_H; i++)
    {
        const uint32_t px = rgb555(fb[i]);
        rgb[3 * i] = (uint8_t)(px >> 16);
        rgb[3 * i + 1] = (uint8_t)(px >> 8);
        rgb[3 * i + 2] = (uint8_t)px;
    }
    fwrite(rgb, 3, CANVAS_W * CANVAS_H, f);
}

static void dump_frame(const char *outdir, int frame, const uint16_t *fb)
{
    char path[1100];
    snprintf(path, sizeof(path), "%s/frame_%05d.ppm", outdir, frame);
    FILE *f = fopen(path, "wb");
    if (!f)
        return;
    fprintf(f, "P6\n%d %d\n255\n", CANVAS_W, CANVAS_H);
    put_rgb(f, fb);
    fclose(f);
}

static void put16(FILE *f, uint16_t v)
{
    fputc(v & 0xff, f);
    fputc(v >> 8, f);
}

static void put32(FILE *f, uint32_t v)
{
    put16(f, v & 0xffff);
    put16(f, v >> 16);
}

static void wav_header(FILE *f, uint32_t samples)
{
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f);
    put32(f, 36 + samples * 4);
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);
    put16(f, 1);
    put16(f, 2);
    put32(f, SAMPLERATE);
    put32(f, SAMPLERATE * 4);
    put16(f, 4);
    put16(f, 16);
    fwrite("data", 1, 4, f);
    put32(f, samples * 4);
}

static double now_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static int set_by_name(const char *s)
{
    for (int i = 0; i < TP_SET_COUNT; i++)
        if (!strcasecmp(s, tp_sets[i].folder) || !strcasecmp(s, tp_sets[i].mameset))
            return i;
    for (int i = 0; i < TP_SET_COUNT; i++)
        for (int v = 0; v < tp_sets[i].nvariants; v++)
            if (!strcasecmp(s, tp_sets[i].variant_set[v]))
                return i;
    return -1;
}

static uint32_t crc32_buf(uint32_t crc, const uint8_t *p, size_t n)
{
    crc = ~crc;
    while (n--)
    {
        crc ^= *p++;
        for (int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1)));
    }
    return ~crc;
}

/* --- main ---------------------------------------------------------------- */

int main(int argc, char **argv)
{
    /* the positional arguments come before the options */
    const char *pos[5] = {NULL};
    int npos = 0, a = 1;
    for (; a < argc && argv[a][0] != '-'; a++)
    {
        if (npos == 5)
        {
            fprintf(stderr, "unexpected argument %s\n", argv[a]);
            return 1;
        }
        pos[npos++] = argv[a];
    }
    int live = 0, mute = 0, scale = 0, variant = -1, reset_at = -1, count_every = 0;
    int view = -1; /* --view: frames dumped as a view (tp_view_t), at its size */
    static uint16_t vbuf[320 * 320];
    int watch[8], nwatch = 0, watched[8];
    for (int i = 0; i < 8; i++)
        watched[i] = -1;
#if TP_Z80_COUNT
    static uint32_t hist[65536];
    z80_t *hist_cpu = NULL;
    int hist_from = 0;
#endif
    int coin_at = -1, start_at = -1, play_at = -1, dsw[TP_DIP_PORTS] = {-1, -1, -1, -1};
    int key_at[MAX_KEYS], nkeys = 0;
    uint32_t key_mask[MAX_KEYS], hold_bits = 0;
    int hold_from = -1, hold_to = -1;
    const char *wav_path = NULL, *hash_path = NULL, *video_path = NULL;
    int use_store = 0;          /* --store */
    uint32_t store_window = 0; /* --window */
    for (; a < argc; a++)
    {
        if (!strcmp(argv[a], "--profile") && a + 1 < argc)
            profile_from = atoi(argv[++a]); /* the 68000's pages from frame F on */
        else if (!strcmp(argv[a], "--fbhash") && a + 1 < argc)
            fbhash_path = argv[++a]; /* a CRC of each frame's picture, per view 0 and 2 */
        else if (!strcmp(argv[a], "--handlers") && a + 1 < argc)
            handlers_path = argv[++a];
        else if (!strcmp(argv[a], "--view") && a + 1 < argc)
            view = atoi(argv[++a]);
        else if (!strcmp(argv[a], "--count") && a + 1 < argc)
            count_every = atoi(argv[++a]);
        else if (!strcmp(argv[a], "--watch") && a + 1 < argc && nwatch < 8)
            watch[nwatch++] = (int)strtol(argv[++a], NULL, 16); /* a main CPU address, c000-f7ff */
#if TP_Z80_COUNT
        else if (!strcmp(argv[a], "--pchist") && a + 2 < argc)
        {
            /* --pchist main|sub|sound FROM: the opcodes fetched by address
             * from frame FROM on, the busiest printed at the end */
            const char *w = argv[++a];
            (void)w;
            hist_cpu = &tp_snd;
            hist_from = atoi(argv[++a]);
        }
#endif
        else if (!strcmp(argv[a], "--live"))
            live = 1;
        else if (!strcmp(argv[a], "--mute"))
            mute = 1;
        else if (!strcmp(argv[a], "--scale") && a + 1 < argc)
            scale = atoi(argv[++a]);
        else if (!strcmp(argv[a], "--variant") && a + 1 < argc)
            variant = atoi(argv[++a]);
        else if (!strcmp(argv[a], "--wav") && a + 1 < argc)
            wav_path = argv[++a];
        else if (!strcmp(argv[a], "--video") && a + 1 < argc)
            video_path = argv[++a];
        else if (!strcmp(argv[a], "--hash") && a + 1 < argc)
            hash_path = argv[++a];
        else if (!strcmp(argv[a], "--store"))
            use_store = 1;
        else if (!strcmp(argv[a], "--window") && a + 1 < argc)
            store_window = (uint32_t)atoi(argv[++a]);
        else if (!strcmp(argv[a], "--slots") && a + 1 < argc)
            fs_host_slots = atoi(argv[++a]);
        else if (!strcmp(argv[a], "--coin") && a + 1 < argc)
            coin_at = atoi(argv[++a]);
        else if (!strcmp(argv[a], "--start") && a + 1 < argc)
            start_at = atoi(argv[++a]);
        else if (!strcmp(argv[a], "--play") && a + 1 < argc)
            play_at = atoi(argv[++a]);
        else if (!strcmp(argv[a], "--reset") && a + 1 < argc)
            reset_at = atoi(argv[++a]);
        else if (!strcmp(argv[a], "--sndmask") && a + 1 < argc)
            tp_snd_mask = (int)strtol(argv[++a], NULL, 0);
        else if (!strcmp(argv[a], "--dsw0") && a + 1 < argc)
            dsw[0] = (int)strtol(argv[++a], NULL, 0);
        else if (!strcmp(argv[a], "--dsw1") && a + 1 < argc)
            dsw[1] = (int)strtol(argv[++a], NULL, 0);
        else if (!strcmp(argv[a], "--tjump") && a + 1 < argc)
            dsw[2] = (int)strtol(argv[++a], NULL, 0);
        else if (!strcmp(argv[a], "--opts") && a + 1 < argc)
            dsw[3] = (int)strtol(argv[++a], NULL, 0); /* the port's options (TP_OPT_*) */
        else if (!strcmp(argv[a], "--hold") && a + 3 < argc)
        {
            hold_bits = (uint32_t)strtoul(argv[++a], NULL, 16);
            hold_from = atoi(argv[++a]);
            hold_to = atoi(argv[++a]);
        }
        else if (!strcmp(argv[a], "--keys") && a + 1 < argc && nkeys < MAX_KEYS)
        {
            if (sscanf(argv[++a], "%d:%x", &key_at[nkeys], &key_mask[nkeys]) == 2)
                nkeys++;
        }
        else
        {
            fprintf(stderr, "unknown option %s\n", argv[a]);
            return 1;
        }
    }
    if (npos < 1)
    {
        fprintf(stderr, "usage: %s <romroot> [set] <frames> <dump-every-N> [outdir] [options]\n", argv[0]);
        return 1;
    }
    const char *romroot = pos[0];
    int set = 0, k = 1;
    if (npos > 1 && !isdigit((unsigned char)pos[1][0]))
    {
        set = set_by_name(pos[1]);
        if (set < 0)
        {
            fprintf(stderr, "unknown set %s\n", pos[1]);
            return 1;
        }
        k = 2;
    }
    const int frames = npos > k ? atoi(pos[k]) : (live ? 1 << 30 : 600);
    const int every = npos > k + 1 ? atoi(pos[k + 1]) : 0;
    const char *outdir = npos > k + 2 ? pos[k + 2] : ".";

    /* the set */
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s/%s", romroot, tp_sets[set].folder);
    const tp_set_info_t *si = &tp_sets[set];
    const tp_files_t found = tp_probe((tp_set_id_t)set, &io, dir);
    printf("%-17s %d of %d files found\n", si->title, __builtin_popcountll(found), si->nfiles);
    if (variant < 0)
        variant = tp_variant_found((tp_set_id_t)set, found);
    if (variant < 0)
    {
        const int near = tp_variant_nearest((tp_set_id_t)set, found);
        const tp_files_t missing = tp_variant_files((tp_set_id_t)set, near) & ~found;
        printf("%s is incomplete; for %s these are missing:\n", si->title, si->variant_set[near]);
        for (int i = 0; i < si->nfiles; i++)
            if (missing & ((tp_files_t)1 << i))
                printf("  %s (crc %08x)\n", si->files[i].name, si->files[i].crc);
        return 2;
    }
    const uint8_t *parts[TP_P_COUNT];
    uint32_t part_sizes[TP_P_COUNT];
    double t0 = now_s();
    if (tp_load((tp_set_id_t)set, variant, &io, dir, host_alloc, free, parts, part_sizes) !=
        tp_variant_files((tp_set_id_t)set, variant))
    {
        printf("%s (%s): loading failed\n", si->title, si->variant_set[variant]);
        return 2;
    }
    const double t_load = now_s() - t0;
    if (use_store)
    {
        /* the same version copied by the flash store into a flash of its own,
         * compared with the loader's parts, and run from there: the board
         * without PSRAM */
        static fs_set_t fset;
        static tp_flash_ctx_t fctx;
        tp_flash_set(&fset, &fctx, (tp_set_id_t)set, variant, &io, dir);
        const uint8_t *sparts[FS_MAX_PARTS];
        uint32_t ssizes[FS_MAX_PARTS];
        if (fs_host_copy(&fset, store_window, parts, part_sizes, sparts, ssizes))
            return 2;
        for (int p = 0; p < TP_P_COUNT; p++)
            if (ssizes[p]) /* else the loader's: the game's RAM, not in the store */
            {
                parts[p] = sparts[p];
                part_sizes[p] = ssizes[p];
            }
    }
    tp_init(TP_FMT_RGB555, SAMPLERATE);
    if (!tp_start((tp_set_id_t)set, variant, parts, part_sizes, fast_alloc, host_alloc))
    {
        printf("start failed\n");
        return 2;
    }
    uint8_t dips[TP_DIP_PORTS];
    tp_dip_defaults((tp_set_id_t)set, variant, dips);
    for (int p = 0; p < TP_DIP_PORTS; p++)
        if (dsw[p] >= 0)
            dips[p] = (uint8_t)dsw[p];
    tp_set_dips(dips);
    tp_sound_reset();
    printf("%s (%s, %s): loaded in %.0f ms (%u KB of data, %u bytes of scratch at most)\n", si->title,
           si->variant_set[variant], si->variant_name[variant], t_load * 1000, data_total / 1024, scratch_peak);

    FILE *wav = NULL;
    if (wav_path)
    {
        wav = fopen(wav_path, "wb");
        if (wav)
            wav_header(wav, 0);
    }
    FILE *video = video_path ? fopen(video_path, "wb") : NULL;
    FILE *hash = hash_path ? fopen(hash_path, "w") : NULL;

    static uint16_t fb[CANVAS_W * CANVAS_H];
    int16_t audio[2 * SAMPLES_PER_FRAME];
    uint32_t total_samples = 0;
    double t_emu = 0, t_snd = 0, t_render = 0, t_emu_max = 0;
    int peak = 0;
#if HOST_SDL
    static uint32_t px[CANVAS_W * CANVAS_H];
    if (live && !hsdl_init(CANVAS_W, CANVAS_H, 0, scale ? scale : 3, !mute, 16667))
        return 1;
#else
    (void)scale;
    (void)mute;
    if (live)
    {
        fprintf(stderr, "built without SDL2: no live mode\n");
        return 1;
    }
#endif

    tp_pads_t pads;
    tp_pads_reset(&pads);
    pads.wait_release = 0;
    uint32_t pad = 0; /* live: the keyboard */
    int quit = 0;
    for (int f = 0; f < frames && !quit; f++)
    {
        int settings = 0, fps = 0;
        uint32_t in = tp_pads_map(&pads, pad, 0, tp_pads_roles(pad, 0), 0, 0, &settings, &fps);
        if (settings || f == reset_at)
        {
            printf("frame %d: reset\n", f);
            tp_reset();
            tp_sound_reset();
            tp_pads_reset(&pads);
        }
        if (coin_at >= 0 && f >= coin_at && f < coin_at + 6)
            in |= TP_IN_COIN1;
        if (start_at >= 0 && f >= start_at && f < start_at + 6)
            in |= TP_IN_START1;
        for (int i = 0; i < nkeys; i++)
            if (f >= key_at[i] && f < key_at[i] + 6)
                in |= key_mask[i];
        if (hold_from >= 0 && f >= hold_from && f < hold_to)
            in |= hold_bits;
        if (play_at >= 0 && f >= play_at)
        {
            const int p = f - play_at;
            in |= ((p / 50) & 1) ? TP_IN_LEFT : TP_IN_RIGHT;
            if ((p & 15) < 4)
                in |= TP_IN_B1;
            if ((p % 70) < 6)
                in |= TP_IN_B2;
        }

#if TP_Z80_COUNT
        if (hist_cpu && f == hist_from)
            hist_cpu->hist = hist;
#endif
        profile_on = profile_from >= 0 && f >= profile_from;
        double ta = now_s();
        tp_run_frame(in);
        double tb = now_s();
        if (nwatch)
        {
            /* --watch: a byte of the shared RAM (the Z80's 8000-87ff), when
             * it changes */
            extern uint8_t *tp_debug_ram(uint32_t *size);
            uint32_t size;
            const uint8_t *ram = tp_debug_ram(&size);
            const uint8_t *shared = ram + 0x8000; /* after the 68000's work RAM */
            for (int i = 0; i < nwatch; i++)
            {
                const int v = shared[(watch[i] - 0x8000) & 0x7ff];
                if (v != watched[i])
                {
                    printf("frame %d: %04x = %02x\n", f, watch[i], v);
                    watched[i] = v;
                }
            }
        }
#if TP_Z80_COUNT
        if (count_every > 0 && (f + 1) % count_every == 0)
        {
            /* per frame over the window: opcodes, cycles skipped by the
             * polling-loop detector, loops skipped */
            static uint32_t pi, ps, pn, mspins;
            const z80_t *c = &tp_snd;
            const uint32_t sp = tp_stats()->m68k_spins;
            printf("frame %d, a frame: sound %u ops %u skipped %u spins; 68000 %u spins\n", f + 1,
                   (c->insns - pi) / count_every, (c->skipped - ps) / count_every, (c->spins - pn) / count_every,
                   (sp - mspins) / count_every);
            pi = c->insns;
            ps = c->skipped;
            pn = c->spins;
            mspins = sp;
        }
#endif
        const tp_event_t *ev;
        const int nev = tp_take_events(&ev);
        tp_sound_frame(ev, nev, tp_frame_cycles(), audio, SAMPLES_PER_FRAME);
        double tc = now_s();
        tp_render_begin();
        for (int i = 0; i < CANVAS_W * CANVAS_H; i++)
            fb[i] = 0;
        for (int y = 0; y < TP_H; y += 16) /* in bands, as the board draws */
            tp_render_rows(fb + (y + (CANVAS_H - TP_H) / 2) * CANVAS_W + (CANVAS_W - TP_W) / 2, CANVAS_W, y, y + 16);
        double td = now_s();
        if (f == 0 && getenv("TP_DUMPROM"))
        {
            FILE *rf = fopen(getenv("TP_DUMPROM"), "wb");
            if (rf)
            {
                fwrite(m.part[TP_P_MAIN], 1, m.part_size[TP_P_MAIN], rf);
                fclose(rf);
            }
        }
        {
            /* TP_DUMP="first last dir": the video state after each frame
             * (BCU, both palettes), for finding what a picture comes from */
            static int d0 = -1, d1;
            static char ddir[256];
            if (d0 == -1)
            {
                const char *e = getenv("TP_DUMP");
                d0 = -2;
                if (e && sscanf(e, "%d %d %255s", &d0, &d1, ddir) != 3)
                    d0 = -2;
            }
            if (d0 >= 0 && f >= d0 && f <= d1)
            {
                char path[300];
                snprintf(path, sizeof(path), "%s/state_%05d.bin", ddir, f);
                FILE *df = fopen(path, "wb");
                if (df)
                {
                    fwrite(&m.bcu, sizeof(m.bcu), 1, df);
                    fwrite(m.pal, sizeof(m.pal), 1, df);
                    fclose(df);
                }
            }
        }
        if (fbhash_path)
        {
            /* the raster and the upright view, drawn in bands, each hashed */
            static FILE *fh;
            static uint16_t vb[320 * 320];
            if (!fh)
                fh = fopen(fbhash_path, "w");
            uint32_t crc[3];
            for (int vv = 0; vv < 3; vv++)
            {
                tp_set_view((tp_view_t)vv);
                tp_render_begin();
                const int vw = tp_view_w(), vh = tp_view_h();
                for (int y = 0; y < vh; y += 16)
                    tp_render_rows(vb + y * vw, vw, y, y + 16);
                crc[vv] = crc32_buf(0, (const uint8_t *)vb, (size_t)vw * vh * 2);
            }
            tp_set_view(TP_VIEW_RASTER);
            tp_render_begin();
            if (fh)
                fprintf(fh, "%d %08x %08x %08x\n", f, crc[0], crc[1], crc[2]);
        }
        t_emu += tb - ta;
        t_snd += tc - tb;
        t_render += td - tc;
        if (tb - ta > t_emu_max)
            t_emu_max = tb - ta;
        for (int i = 0; i < 2 * SAMPLES_PER_FRAME; i++)
            if (abs(audio[i]) > peak)
                peak = abs(audio[i]);

        if (wav)
        {
            fwrite(audio, 4, SAMPLES_PER_FRAME, wav);
            total_samples += SAMPLES_PER_FRAME;
        }
        if (video)
            put_rgb(video, fb);
        if (hash)
        {
            extern uint8_t *tp_debug_ram(uint32_t *size);
            uint32_t size;
            const uint8_t *ram = tp_debug_ram(&size);
            fprintf(hash, "%d %08x\n", f, crc32_buf(0, ram, size));
        }
        if (every > 0 && f % every == 0)
        {
            if (view >= 0)
            {
                /* --view: the view alone, at its size */
                tp_set_view((tp_view_t)view);
                tp_render_begin();
                const int vw = tp_view_w(), vh = tp_view_h();
                for (int y = 0; y < vh; y += 16)
                    tp_render_rows(vbuf + y * vw, vw, y, y + 16);
                tp_set_view(TP_VIEW_RASTER);
                tp_render_begin();
                char path[1100];
                snprintf(path, sizeof(path), "%s/view_%05d.ppm", outdir, f);
                FILE *vf = fopen(path, "wb");
                if (vf)
                {
                    fprintf(vf, "P6\n%d %d\n255\n", vw, vh);
                    for (int i = 0; i < vw * vh; i++)
                    {
                        const uint16_t c = vbuf[i];
                        const uint8_t r = (uint8_t)(((c >> 10) & 31) * 255 / 31), g = (uint8_t)(((c >> 5) & 31) * 255 / 31),
                                      b = (uint8_t)((c & 31) * 255 / 31);
                        fputc(r, vf);
                        fputc(g, vf);
                        fputc(b, vf);
                    }
                    fclose(vf);
                }
            }
            else
                dump_frame(outdir, f, fb);
        }
#if HOST_SDL
        if (live)
        {
            int events = 0;
            pad = hsdl_poll(&events);
            if (events & HSDL_EV_QUIT)
                quit = 1;
            if (events & HSDL_EV_DUMP)
                dump_frame(outdir, f, fb);
            for (int i = 0; i < CANVAS_W * CANVAS_H; i++)
                px[i] = rgb555(fb[i]);
            hsdl_present(px);
            if (!mute)
                hsdl_audio(audio, SAMPLES_PER_FRAME);
            hsdl_pace();
        }
#endif
        if ((f + 1) % 60 == 0)
        {
            const tp_stats_t *st = tp_stats();
            printf("frame %5d  cpu %.2f ms (max %.2f)  sound %.2f  render %.2f  peak %5d  pc %06x/%04x  "
                   "irq %u/%u  shared writes %u  sprites %u  events max %u  spins %u\n",
                   f + 1, t_emu * 1000 / 60, t_emu_max * 1000, t_snd * 1000 / 60, t_render * 1000 / 60, peak,
                   st->main_pc, st->sound_pc, st->main_irqs, st->sound_irqs, st->latch_writes, st->sprites_drawn,
                   st->max_events, st->m68k_spins);
            t_emu = t_snd = t_render = t_emu_max = 0;
            peak = 0;
        }
    }
    if (wav)
    {
        wav_header(wav, total_samples);
        fclose(wav);
    }
    if (video)
        fclose(video);
    if (hash)
        fclose(hash);
    if (profile_from >= 0 && m68k_insns)
    {
        /* the ROM pages read most, with the share of the instructions each
         * adds up to */
        printf("68000: %u instructions, %.0f a frame; the 4 KB pages run most:\n", m68k_insns,
               (double)m68k_insns / (frames - profile_from));
        double cum = 0;
        for (int k = 0; k < 16; k++)
        {
            int best = 0;
            for (int i = 1; i < 4096; i++)
                if (m68k_pages[i] > m68k_pages[best])
                    best = i;
            if (!m68k_pages[best])
                break;
            cum += 100.0 * m68k_pages[best] / m68k_insns;
            printf("  %06x %5.1f%% (%.1f%%)\n", best << 12, 100.0 * m68k_pages[best] / m68k_insns, cum);
            m68k_pages[best] = 0;
        }
        if (handlers_path)
        {
            /* the handlers, most run first: name and count */
            FILE *hf = fopen(handlers_path, "w");
            if (hf)
            {
                for (;;)
                {
                    int best = 0;
                    for (int i = 1; i < TP_M68K_NHANDLERS; i++)
                        if (handler_count[i] > handler_count[best])
                            best = i;
                    if (!handler_count[best])
                        break;
                    fprintf(hf, "%s %u\n", tp_m68k_names[best], handler_count[best]);
                    handler_count[best] = 0;
                }
                fclose(hf);
            }
        }
    }
#if TP_DRAW_COUNT
    {
        extern uint32_t tp_draw_rows[4], tp_draw_skipped[4], tp_draw_pixels[4];
        for (int L = 0; L < 4; L++)
            printf("layer %d: a frame %u tile rows, %u skipped, %u pixels written\n", L, tp_draw_rows[L] / frames,
                   tp_draw_skipped[L] / frames, tp_draw_pixels[L] / frames);
    }
#endif
    printf("sound writes: YM3812 data %u (rhythm mode on: %u); events dropped %u\n", tp_snd_writes, tp_snd_rhythm,
           tp_stats()->events_dropped);
#if HOST_SDL
    if (live)
        hsdl_quit();
#endif
#if TP_Z80_COUNT
    if (hist_cpu)
    {
        /* the 40 busiest addresses, then the busiest 32-byte ranges */
        uint32_t tot = 0;
        for (int i = 0; i < 65536; i++)
            tot += hist[i];
        printf("pchist: %u opcodes\n", tot);
        {
            /* the busiest single addresses */
            static uint32_t h2[65536];
            memcpy(h2, hist, sizeof(h2));
            for (int k = 0; k < 40; k++)
            {
                int best = 0;
                for (int i = 1; i < 65536; i++)
                    if (h2[i] > h2[best])
                        best = i;
                if (!h2[best])
                    break;
                printf("    %04x %u\n", best, h2[best]);
                h2[best] = 0;
            }
        }
        static uint32_t rng[2048];
        for (int i = 0; i < 65536; i++)
            rng[i >> 5] += hist[i];
        for (int k = 0; k < 24; k++)
        {
            int best = 0;
            for (int i = 1; i < 2048; i++)
                if (rng[i] > rng[best])
                    best = i;
            if (!rng[best])
                break;
            printf("  %04x-%04x %5.1f%%\n", best << 5, (best << 5) + 31, 100.0 * rng[best] / (tot ? tot : 1));
            rng[best] = 0;
        }
    }
#endif
    return 0;
}
