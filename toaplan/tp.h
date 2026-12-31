/*
 * Toaplan's first board (Zero Wing, Hellfire, Out Zone, Truxton), the
 * emulated board, for the Frens family of RP2350 emulators.
 *
 * Plain C with no Pico dependencies: the same sources build for the board
 * and for the host harness in hosttest/.
 *
 * The board, after MAME's toaplan/toaplan1.cpp, toaplan_bcu.cpp,
 * toaplan_fcu.cpp and toaplan_video_controller.cpp (license BSD-3-Clause;
 * Darren Olafson, Quench, Stephane Humbert):
 *   - a 68000 at 10 MHz with the game;
 *   - a Z80 at 3.5 MHz, whose RAM the 68000 shares: it reads the controls,
 *     the DIP switches and the coins for the 68000, and plays the music on
 *     a YM3812;
 *   - the BCU: four scrolling layers of 64x64 tiles of 8x8, each tile with
 *     a priority of its own; the FCU: 256 sprites of 8x8 to 128x128;
 *   - two palettes of 1024 colours (tiles, sprites), xBGR 555.
 * The raster is 320x240 at 57.61 Hz (Out Zone: 55.16 Hz); Out Zone's and
 * Truxton's monitor is turned (ROT270).
 *
 * Speed. One frame of the board runs per frame of the display (60 Hz).
 *
 * Video. The picture is drawn in bands (tp_render_rows), from the machine's
 * state as it is right after a frame (tp_run_frame), which ends at the start
 * of vblank.
 *
 * Sound. The 68000 and the Z80 share RAM, so both run here, in
 * tp_run_frame, in turns. The YM3812's timers and status are kept here too;
 * what the chip plays is made elsewhere (tp_sound_frame, on core1 on the
 * board) from the frame's list of timestamped register writes.
 */
#ifndef TP_CORE_H
#define TP_CORE_H

#include <stdint.h>

#include "flashstore_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The raster. */
#define TP_W 320
#define TP_H 240

/* The games. */
typedef enum
{
    TP_SET_ZEROWING = 0,
    TP_SET_HELLFIRE,
    TP_SET_OUTZONE,
    TP_SET_TRUXTON,
    TP_SET_COUNT
} tp_set_id_t;

/* Pixel format of the canvas: RGB555. */
typedef enum
{
    TP_FMT_RGB555 = 0
} tp_fmt_t;

/* Inputs, active high: player 1 in the low byte, player 2 shifted by 8. */
#define TP_IN_LEFT 0x01
#define TP_IN_RIGHT 0x02
#define TP_IN_UP 0x04
#define TP_IN_DOWN 0x08
#define TP_IN_B1 0x10
#define TP_IN_B2 0x20
#define TP_IN_B3 0x40
#define TP_IN_P2(b) ((uint32_t)(b) << 8)
#define TP_IN_START1 0x10000u
#define TP_IN_START2 0x20000u
#define TP_IN_COIN1 0x40000u
#define TP_IN_COIN2 0x80000u
#define TP_IN_SERVICE 0x100000u

/* --- File access, implemented by the board (FatFs) and the host (stdio) --- */

typedef void (*tp_dir_cb)(void *arg, const char *name, uint32_t size, int is_dir);

typedef struct
{
    void *ctx;
    /* Calls cb for every entry of dir; returns 0 when dir cannot be opened. */
    int (*list_dir)(void *ctx, const char *dir, tp_dir_cb cb, void *arg);
    void *(*open)(void *ctx, const char *path);
    uint32_t (*size)(void *ctx, void *file);
    /* Returns the number of bytes read, or -1. */
    int (*read_at)(void *ctx, void *file, uint32_t offset, void *buf, uint32_t len);
    void (*close)(void *ctx, void *file);
    /* The loader's scratch memory, all freed before it returns: the list of a
     * folder's files, a 4 KB read buffer and the inflate state (about 8 KB).
     * NULL for malloc and free. */
    void *(*alloc)(void *ctx, uint32_t size);
    void (*free)(void *ctx, void *p);
    /* Told of each file loaded, by its size: for a progress bar. NULL: nobody. */
    void (*loaded)(void *ctx, uint32_t size);
} tp_io_t;

/* --- The ROM sets ----------------------------------------------------------- */

/* The regions the files are loaded into, MAME's, by how a file is placed:
 * ROM_LOAD16_BYTE (a byte at every other place: the even or the odd bytes,
 * by the offset) or ROM_LOAD (as it is). */
typedef enum
{
    TP_R_MAIN = 0, /* the 68000's program: ROM_LOAD16_BYTE */
    TP_R_SOUND,    /* the Z80's: ROM_LOAD */
    TP_R_TILES,    /* the BCU's tiles: ROM_LOAD16_BYTE */
    TP_R_TILES_W,  /* the same region, ROM_LOAD16_WORD (as it is: Out Zone) */
    TP_R_SPRITES,  /* the FCU's tiles: ROM_LOAD16_BYTE */
    TP_R_COUNT
} tp_region_t;

typedef struct
{
    const char *name; /* MAME's name, for messages */
    uint32_t crc;
    uint32_t size;
    uint8_t region;  /* tp_region_t */
    uint32_t offset; /* in the region */
    /* 0: every variant of the set needs the file; else the variants (bit v)
     * whose own file it is */
    uint16_t variants;
} tp_romfile_t;

#define TP_MAX_VARIANTS 8

/* The DIP switches, as rows of a menu: the two banks and the territory
 * jumpers; and the port's own options, which are not on the board
 * (TP_DIP_OPTS: TP_OPT_*). */
typedef enum
{
    TP_DIP_DSWA = 0,
    TP_DIP_DSWB,
    TP_DIP_TJUMP,
    TP_DIP_OPTS,
    TP_DIP_PORTS
} tp_dip_port_t;

/* Zero Wing: the red frame the game shows when an enemy is destroyed left
 * out (tp.c); the default, for photosensitive players */
#define TP_OPT_NO_KILL_FLASH 0x01

typedef struct
{
    const char *label;        /* "Difficulty" */
    const char *help;         /* at most 40 characters */
    uint8_t port;             /* tp_dip_port_t */
    uint8_t mask;             /* its bits in that port */
    uint8_t count;            /* its choices */
    const char *const *names; /* what each choice is shown as */
    const uint8_t *values;    /* the bits of each choice */
} tp_dip_t;

typedef struct
{
    const char *title;   /* "Zero Wing" */
    const char *folder;  /* below /roms/arcade: "ZEROWING" */
    const char *mameset; /* "zerowing": the zip the set is usually found in */
    /* The variants in order of preference: MAME's set names and what is shown
     * for each. */
    const char *variant_set[TP_MAX_VARIANTS];
    const char *variant_name[TP_MAX_VARIANTS];
    uint8_t nvariants;
    const tp_romfile_t *files;
    uint8_t nfiles;
    uint32_t region_size[TP_R_COUNT];
    const tp_dip_t *dips;
    uint8_t ndips;
    uint8_t dsw[TP_DIP_PORTS]; /* MAME's defaults */
    uint8_t vertical;          /* the monitor is turned (ROT270) */
    uint16_t lines;            /* the frame's lines: 270, or 282 (Out Zone) */
    uint8_t pic_top;           /* MAME's first line of the picture: 0, or 16 */
} tp_set_info_t;

extern const tp_set_info_t tp_sets[TP_SET_COUNT];

/* The rows of a variant's DIP switches. */
const tp_dip_t *tp_variant_dips(tp_set_id_t set, int variant, int *count);

/* MAME's defaults of a variant's DIP switches. */
void tp_dip_defaults(tp_set_id_t set, int variant, uint8_t *ports);

/* A row's choice in ports, or -1 when the bits match none. */
int tp_dip_choice(const tp_dip_t *d, const uint8_t *ports);

/* Sets a row's choice in ports. */
void tp_dip_select(const tp_dip_t *d, uint8_t *ports, int choice);

/* A set of files: bit i for tp_sets[set].files[i]. */
typedef uint64_t tp_files_t;

/* The files a variant needs. */
tp_files_t tp_variant_files(tp_set_id_t set, int v);

/* The first variant (in the order of preference) whose files are all found,
 * or -1. */
int tp_variant_found(tp_set_id_t set, tp_files_t found);

/* The variant with the fewest files missing, for the message that names them. */
int tp_variant_nearest(tp_set_id_t set, tp_files_t found);

/* Which of a set's files are in dir (as zips or as files), by size and CRC32,
 * without loading them. */
tp_files_t tp_probe(tp_set_id_t set, const tp_io_t *io, const char *dir);

/* What the machine runs from, made by tp_load. */
typedef enum
{
    TP_P_MAIN = 0, /* the 68000's program: 16-bit words in the host's order */
    TP_P_SOUND,    /* the Z80's */
    TP_P_TILES,    /* the BCU's tiles, 4 bits a pixel: 8 rows of 32 bits */
    TP_P_SPRITES,  /* the FCU's, the same */
    TP_P_COUNT
} tp_part_t;

/* Loads a variant's files from dir into what the machine runs from: memory
 * from alloc (PSRAM on the board), freed with free_fn when it fails. Returns
 * the files found; all of the variant's on success. */
tp_files_t tp_load(tp_set_id_t set, int v, const tp_io_t *io, const char *dir, void *(*alloc)(uint32_t),
                   void (*free_fn)(void *), const uint8_t **parts, uint32_t *part_sizes);

/* --- The flash store (boards without PSRAM; pico_shared's flashstore_core.h)
 * Finds the files in `want` as tp_probe does and notes in locs where each is,
 * so that the store can stream them again without a scan of the folders.
 * Returns the mask of the wanted files found. */
tp_files_t tp_locate(tp_set_id_t set, tp_files_t want, const tp_io_t *io, const char *dir, fs_locs_t *locs);

/* Whether the version's tiles are whole words (Out Zone): a window of them
 * needs more room (tp_flash.c). */
int tp_tiles_whole(tp_set_id_t set, int v);

/* Each part's size in the flash store for the variant (0: none there). */
void tp_part_sizes(tp_set_id_t set, int v, uint32_t *sizes);

/* A window of a part, ofs..ofs+size-1, built in buf from the files
 * tp_locate found (rd reads them): the same bytes as tp_load makes.
 * Returns 1 when done. */
int tp_load_window(tp_set_id_t set, int v, const fs_reader_t *rd, const fs_locs_t *locs, fs_stream_t *st,
                   const uint8_t *extra, int part, uint32_t ofs, uint32_t size, uint8_t *buf);

/* The store's description of a version (tp_flash.c): its parts, and how to
 * build them, from dir through io. ctx must stay while s is used. */
typedef struct
{
    tp_set_id_t set;
    int variant;
    const tp_io_t *io;
    const char *dir;
    fs_reader_t rd;
} tp_flash_ctx_t;
void tp_flash_set(fs_set_t *s, tp_flash_ctx_t *ctx, tp_set_id_t set, int v, const tp_io_t *io,
                  const char *dir);

/* Once: the canvas format and the sound's sample rate. */
void tp_init(tp_fmt_t fmt, int samplerate);

/* The machine's own memory (*bytes of it), for a buffer while no set runs
 * (the flash store's copy). It holds nothing then that is kept: clear it and
 * call tp_init again before a set is started. */
void *tp_idle_memory(uint32_t *bytes);

/* Memory the machine asks for once at its start: fast (SRAM on the board)
 * for what it reads all the time, slow (PSRAM) for the rest. */
typedef void *(*tp_alloc_fn)(uint32_t size);

/* Starts a variant from what tp_load made. Returns 0 on failure. */
int tp_start(tp_set_id_t set, int variant, const uint8_t *const *parts, const uint32_t *part_sizes,
             tp_alloc_fn fast, tp_alloc_fn slow);

/* The set running, or -1. */
int tp_running(void);

/* The SRAM the running set took through `fast`. */
uint32_t tp_fast_bytes(void);

/* The reset of the board (the DIP switches stay). */
void tp_reset(void);

/* The DIP switches (TP_DIP_PORTS bytes). */
void tp_set_dips(const uint8_t *ports);

/* --- A frame ---------------------------------------------------------------- */

/* The board's line: 450 pixels at 7 MHz, 642.86 cycles of the 68000 (643
 * here) and 225 of the Z80. The frame runs from the start of vblank to the
 * next: 270 lines (Out Zone 282). */
#define TP_LINE_CYCLES 643
#define TP_Z80_LINE_CYCLES 225
#define TP_MAX_LINES 282

/* Runs one frame of the board with these inputs (TP_IN_*). */
void tp_run_frame(uint32_t inputs);

/* A YM3812 register write in the frame, for tp_sound_frame: when (in Z80
 * cycles of the frame), address or data, and the byte. */
typedef struct
{
    uint32_t cycle : 20;
    uint32_t kind : 4; /* TP_EV_* */
    uint32_t value : 8;
} tp_event_t;

#define TP_EV_OPL_ADDR 0
#define TP_EV_OPL_DATA 1
#define TP_MAX_EVENTS 1024

/* The frame's events, in order; valid until the next tp_run_frame. */
int tp_take_events(const tp_event_t **events);

/* The Z80 cycles of a frame (its length, for the events' times). */
uint32_t tp_frame_cycles(void);

/* The sound of a frame from its events: n stereo samples (the same twice). */
void tp_sound_frame(const tp_event_t *events, int nevents, uint32_t frame_cycles, int16_t *audio, int n);

/* The sound chip's own reset (with tp_reset when it is rendered elsewhere). */
void tp_sound_reset(void);

/* How the picture is drawn: the raster as it is (TP_W x TP_H; Out Zone and
 * Truxton on a monitor turned counter-clockwise), turned half round (on one
 * turned clockwise), or upright (the vertical games' picture turned counter-
 * clockwise, MAME's ROT270: TP_H wide, TP_W tall). */
typedef enum
{
    TP_VIEW_RASTER = 0,
    TP_VIEW_TURNED,
    TP_VIEW_UPRIGHT
} tp_view_t;

void tp_set_view(tp_view_t view);

/* The view's width and height. */
int tp_view_w(void);
int tp_view_h(void);

/* Draws rows y0..y1-1 of the view into dst, pitch in pixels. */
void tp_render_rows(uint16_t *dst, int pitch, int y0, int y1);

/* Before the bands of a picture: the colours and the sprites, from the frame
 * just run. */
void tp_render_begin(void);

/* --- Statistics, for the stats build and the host harness -------------------- */

typedef struct
{
    uint32_t main_pc, sound_pc;
    uint32_t main_irqs, sound_irqs;
    uint32_t latch_writes; /* the 68000's writes to the shared RAM */
    uint32_t sprites_drawn;
    uint32_t max_events, events_dropped;
    uint32_t m68k_spins;
} tp_stats_t;

const tp_stats_t *tp_stats(void);

/* The host harness: what is drawn (bit 0 the tiles, 1 the sprites) */
extern int tp_video_mask;

#ifdef __cplusplus
}
#endif

#endif
