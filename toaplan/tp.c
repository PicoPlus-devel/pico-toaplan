/*
 * Toaplan's first board: the 68000, its memory map and the chips on its bus,
 * the frame, after MAME's toaplan/toaplan1.cpp (the games' main maps and
 * machine configs, reset_sound_w, screen_vblank), toaplan_bcu.cpp,
 * toaplan_fcu.cpp and toaplan_video_controller.cpp (their host maps)
 * (license BSD-3-Clause, Darren Olafson, Quench, Stephane Humbert).
 *
 * The 68000 and the Z80 run in turns of SLICE_LINES lines: 15 lines, 0.96
 * ms (MAME's quantum is 1/600 s, about 26 lines). The RAM they share is
 * the Z80's own, which the 68000 reaches on the slow side, a byte in each
 * word.
 *
 * Interrupts: the 68000's level 4 at the start of vblank when the video
 * controller enables it, taken back by the acknowledge (MAME's HOLD_LINE);
 * the Z80's is the YM3812's (tp_sndcpu.c).
 */
#include "tp_internal.h"

#include "musashi/m68k.h"
#include "tp_bus.h"

tp_t m;
int tp_video_mask = 3;

tp_page_t tp_rd[256];
tp_wpage_t tp_wr[256];
const uint16_t *tp_fetch_page[256];

/* what is not mapped executes as zeros */
static const uint16_t zero_page[2048];

/* The 4 KB pages of each game's program ROM kept in SRAM, by their offset
 * in the ROM, most read first: the host harness's --profile of attract mode
 * and scripted play, about 90% of the instructions of each (zerowing,
 * hellfire, outzone, truxton; another version laid out differently only
 * runs slower). */
#define NHOT_MAX 6
static const uint8_t hot_pages[TP_SET_COUNT][NHOT_MAX] = {
    [TP_SET_ZEROWING] = {0x05, 0x04, 0x0c, 0x00},
    [TP_SET_HELLFIRE] = {0x06, 0x00, 0x02, 0x07, 0x05, 0x0a},
    [TP_SET_OUTZONE] = {0x16, 0x00, 0x04, 0x0c, 0x05},
    [TP_SET_TRUXTON] = {0x02, 0x01, 0x00, 0x06},
};
static const uint8_t nhot[TP_SET_COUNT] = {4, 6, 5, 4};
static uint16_t *hot_copy[256]; /* by ROM offset / 4 KB: the SRAM copy, or NULL */

#if TP_FRAME_STATS
uint32_t tp_prof[TP_NPROF];
#endif

/* The games' maps: where the chips sit (toaplan1.cpp's *_main_map). */
typedef struct
{
    uint32_t ram, ram_size;
    uint32_t vctrl, shared, bcu, fcu, offs; /* offs: tile_offset_fcu_flip_map */
    int32_t sndreset;                       /* the sound reset's byte, or -1 */
    uint8_t reset_insn;                     /* the RESET instruction resets the sound */
} tp_map_t;

static const tp_map_t maps[TP_SET_COUNT] = {
    [TP_SET_ZEROWING] = {0x080000, 0x8000, 0x400000, 0x440000, 0x480000, 0x4c0000, 0x0c0000, -1, 1},
    [TP_SET_HELLFIRE] = {0x040000, 0x8000, 0x080000, 0x0c0000, 0x100000, 0x140000, 0x180000, 0x180009, 0},
    [TP_SET_OUTZONE] = {0x240000, 0x4000, 0x300000, 0x140000, 0x200000, 0x100000, 0x340000, -1, 1},
    [TP_SET_TRUXTON] = {0x080000, 0x4000, 0x140000, 0x180000, 0x100000, 0x0c0000, 0x1c0000, 0x1d0001, 0},
};
static const tp_map_t *map;

/* the 68000's cycles of this frame run so far (the last frame's overshoot
 * included) */
static int32_t done;
static int32_t debt;
static uint8_t irq4; /* the vblank interrupt, until acknowledged */

/* The turns of the two CPUs: lines each. */
#define SLICE_LINES 15

uint32_t TP_HOT(tp_main_cycle_now)(void)
{
    int32_t cycle = done + m68k_cycles_run();
    if (cycle < 0)
        cycle = 0;
    return (uint32_t)cycle;
}

/* MAME's HOLD_LINE: taking the interrupt clears it */
int TP_HOT(tp_m68k_int_ack)(int level)
{
    (void)level;
    irq4 = 0;
    m68k_set_irq(0);
    return M68K_INT_ACK_AUTOVECTOR;
}

static void reset_sound(void)
{
    tp_sndcpu_reset();
}

/* the RESET instruction (Zero Wing, Out Zone: MAME's reset_cb) */
void tp_m68k_reset_out(void)
{
    if (map && map->reset_insn)
        reset_sound();
}

/* ---------------------------------------------------------------------------
 * The ports, as the Z80 reads them (active high)
 * ------------------------------------------------------------------------ */

static uint8_t player(uint32_t in)
{
    uint8_t v = 0;
    if (in & TP_IN_UP)
        v |= 0x01;
    if (in & TP_IN_DOWN)
        v |= 0x02;
    if (in & TP_IN_LEFT)
        v |= 0x04;
    if (in & TP_IN_RIGHT)
        v |= 0x08;
    if (in & TP_IN_B1)
        v |= 0x10;
    if (in & TP_IN_B2)
        v |= 0x20;
    if (in & TP_IN_B3)
        v |= 0x40;
    return v;
}

uint8_t TP_HOT(tp_port_p1)(void) { return player(m.inputs & 0xff); }
uint8_t TP_HOT(tp_port_p2)(void) { return player((m.inputs >> 8) & 0xff); }

uint8_t TP_HOT(tp_port_system)(void)
{
    uint8_t v = 0;
    if (m.inputs & TP_IN_SERVICE)
        v |= 0x01;
    if (m.inputs & TP_IN_COIN1)
        v |= 0x08;
    if (m.inputs & TP_IN_COIN2)
        v |= 0x10;
    if (m.inputs & TP_IN_START1)
        v |= 0x20;
    if (m.inputs & TP_IN_START2)
        v |= 0x40;
    return v;
}

/* ---------------------------------------------------------------------------
 * The page tables
 * ------------------------------------------------------------------------ */

static void map_page(int p, const uint16_t *rd, uint16_t *wr, uint32_t mask, uint32_t lo, uint32_t span,
                     uint8_t type)
{
    tp_rd[p].ptr = rd;
    tp_rd[p].mask = mask;
    tp_rd[p].lo = lo;
    tp_rd[p].span = span;
    tp_rd[p].type = type;
    tp_wr[p].ptr = wr;
    tp_wr[p].mask = mask;
    tp_wr[p].lo = lo;
    tp_wr[p].span = span;
    tp_wr[p].type = type;
}

static void map_pages(void)
{
    for (int p = 0; p < 256; p++)
        map_page(p, NULL, NULL, 0xffff, 0, 0x10000, TP_PG_NONE);
    const uint16_t *rom = (const uint16_t *)m.part[TP_P_MAIN];
    const uint32_t rom_size = m.part_size[TP_P_MAIN];
    for (uint32_t p = 0; p < rom_size >> 16; p++)
        map_page((int)p, rom + (p << 15), NULL, 0xffff, 0, 0x10000, TP_PG_ROM);
    map_page((int)(map->ram >> 16), m.ram, m.ram, map->ram_size - 1, map->ram & 0xffff, map->ram_size, TP_PG_RAM);
    const uint32_t io[] = {map->vctrl, map->shared, map->bcu, map->fcu, map->offs};
    for (unsigned k = 0; k < sizeof(io) / sizeof(io[0]); k++)
        if (tp_rd[io[k] >> 16].type == TP_PG_NONE)
            map_page((int)(io[k] >> 16), NULL, NULL, 0xffff, 0, 0, TP_PG_IO);

    /* instruction fetches in the first megabyte: 4 KB pages */
    for (int page = 0; page < 256; page++)
    {
        const uint32_t ro = (uint32_t)page << 12;
        tp_fetch_page[page] = ro < rom_size ? (hot_copy[page] ? hot_copy[page] : rom + ro / 2) : zero_page;
    }
}

/* ---------------------------------------------------------------------------
 * The slow side of the bus: the chips
 * ------------------------------------------------------------------------ */

static inline void combine(uint16_t *r, unsigned v, unsigned mask)
{
    *r = (uint16_t)((*r & ~mask) | (v & mask));
}

/* a word of the chips, `a` even */
static unsigned TP_HOT(read_word)(unsigned a)
{
    uint32_t o;
    if ((o = a - map->vctrl) < 0x8000)
    {
        if (o < 2)
            return m.vblank; /* the VBLANK port */
        if (o >= 0x4000)
            return m.pal[(o >> 13) & 1][(o >> 1) & 0x3ff];
        return 0;
    }
    if ((o = a - map->shared) < 0x1000)
        return m.shared[(o >> 1) & 0x7ff]; /* the low byte; the high one is not driven */
    if ((o = a - map->bcu) < 0x20)
    {
        switch (o >> 1)
        {
        case 1:
            return m.bcu.ram_offs;
        case 2:
        case 3:
        {
            const int layer = m.bcu.ram_offs >> 12;
            if (layer > 3)
                return 0;
            const uint32_t w = m.bcu.vram[layer][m.bcu.ram_offs & 0xfff];
            return (o >> 1) == 2 ? (w >> 16) : (w & 0xffff);
        }
        }
        if (o >= 0x10)
        {
            const int r = (int)((o - 0x10) >> 1);
            return (r & 1) ? m.bcu.scrolly[r >> 1] : m.bcu.scrollx[r >> 1];
        }
        return 0;
    }
    if ((o = a - map->fcu) < 8)
    {
        switch (o >> 1)
        {
        case 0:
            return m.vblank; /* frame done */
        case 1:
            return m.fcu.offs;
        case 2:
            return m.fcu.spr[m.fcu.offs & 0x3ff];
        default:
            return m.fcu.size[m.fcu.offs & 0x3f];
        }
    }
    return 0;
}

uint32_t tp_slow_count[256][2]; /* host harness: slow reads, writes per page */

unsigned TP_HOT(tp_m68k_read16_slow)(unsigned a)
{
#if TP_SLOW_COUNT
    tp_slow_count[(a >> 16) & 0xff][0]++;
#endif
    return read_word(a & ~1u) & 0xffff;
}

unsigned TP_HOT(tp_m68k_read8_slow)(unsigned a)
{
#if TP_SLOW_COUNT
    tp_slow_count[(a >> 16) & 0xff][0]++;
#endif
    const unsigned w = read_word(a & ~1u);
    return (a & 1) ? (w & 0xff) : (w >> 8);
}

/* a word of the chips written, `v` in place, `mask` its bytes */
static void TP_HOT(write_slow)(unsigned a, unsigned v, unsigned mask)
{
    uint32_t o;
    extern uint32_t tp_m68k_changes;
    if ((o = a - map->vctrl) < 0x8000)
    {
        if (o >= 0x4000)
        {
            const int layer = (o >> 13) & 1;
            uint16_t *p = &m.pal[layer][(o >> 1) & 0x3ff];
            const uint16_t old = *p;
            combine(p, v, mask);
            if (*p != old)
                m.pal_dirty[layer] = 1;
        }
        else if (o == 2 && (mask & 0xff))
            m.intenable = (uint8_t)v;
        else if (o >= 8 && o < 0x10)
            combine(&m.vtiming[(o - 8) >> 1], v, mask);
        tp_m68k_changes++;
        return;
    }
    if ((o = a - map->shared) < 0x1000)
    {
        if (mask & 0xff)
        {
            uint8_t *p = &m.shared[(o >> 1) & 0x7ff];
            m.stats.latch_writes++;
            if (*p != (uint8_t)v)
            {
                *p = (uint8_t)v;
                tp_sndcpu_shared_changed();
            }
        }
        return;
    }
    if ((o = a - map->bcu) < 0x20)
    {
        tp_bcu_t *b = &m.bcu;
        switch (o >> 1)
        {
        case 0:
            if (mask & 0xff)
                b->flip = (uint8_t)(v & 1);
            break;
        case 1:
            combine(&b->ram_offs, v, mask);
            break;
        case 2:
        case 3:
        {
            const int layer = b->ram_offs >> 12;
            if (layer <= 3)
            {
                uint32_t *w = &b->vram[layer][b->ram_offs & 0xfff];
                const int shift = (o >> 1) == 2 ? 16 : 0;
                *w = (*w & ~((uint32_t)mask << shift)) | ((uint32_t)(v & mask) << shift);
            }
            break;
        }
        default:
            if (o >= 0x10)
            {
                const int r = (int)((o - 0x10) >> 1);
                /* Zero Wing's kill flash: when an enemy is destroyed, the
                 * vblank routine adds 0x8000 to layer 1's vertical scroll at
                 * 0x186 (every version), which shows for a frame the half of
                 * the layer the game filled with red. Left out when the
                 * player turned it off. */
                if (r == 3 && m.set == TP_SET_ZEROWING && (m.dsw[TP_DIP_OPTS] & TP_OPT_NO_KILL_FLASH) &&
                    m68k_get_reg(NULL, M68K_REG_PPC) == 0x186)
                    break;
                combine((r & 1) ? &b->scrolly[r >> 1] : &b->scrollx[r >> 1], v, mask);
            }
            break;
        }
        tp_m68k_changes++;
        return;
    }
    if ((o = a - map->fcu) < 8)
    {
        tp_fcu_t *f = &m.fcu;
        switch (o >> 1)
        {
        case 1:
            combine(&f->offs, v, mask);
            break;
        case 2:
            combine(&f->spr[f->offs & 0x3ff], v, mask);
            if (f->offs < 0x400)
                f->offs++;
            break;
        case 3:
            combine(&f->size[f->offs & 0x3f], v, mask);
            if (f->offs < 0x40)
                f->offs++;
            break;
        }
        tp_m68k_changes++;
        return;
    }
    if ((o = a - map->offs) < 8)
    {
        if (o < 4)
            combine(o < 2 ? &m.bcu.offsetx : &m.bcu.offsety, v, mask);
        else if (o == 6 && (mask & 0xff))
            m.fcu.flip = (uint8_t)((v >> 7) & 1);
        tp_m68k_changes++;
    }
    /* the sound reset (truxton, hellfire): a write of 0 */
    if (map->sndreset >= 0 && (a | 1) == (uint32_t)map->sndreset && (mask & 0xff) && (v & 0xff) == 0)
    {
        reset_sound();
        tp_m68k_changes++;
    }
}

void TP_HOT(tp_m68k_write16_slow)(unsigned a, unsigned v)
{
#if TP_SLOW_COUNT
    tp_slow_count[(a >> 16) & 0xff][1]++;
#endif
    write_slow(a & ~1u, v & 0xffff, 0xffff);
}

void TP_HOT(tp_m68k_write8_slow)(unsigned a, unsigned v)
{
#if TP_SLOW_COUNT
    tp_slow_count[(a >> 16) & 0xff][1]++;
#endif
    if (a & 1)
        write_slow(a & ~1u, v & 0xff, 0x00ff);
    else
        write_slow(a, (v & 0xff) << 8, 0xff00);
}

/* ---------------------------------------------------------------------------
 * Start and reset
 * ------------------------------------------------------------------------ */

void tp_init(tp_fmt_t fmt, int samplerate)
{
    m.fmt = fmt;
    m.samplerate = samplerate;
    m.set = -1;
    for (int p = 0; p < 256; p++)
        tp_fetch_page[p] = zero_page;
    tp_video_init();
}

void *tp_idle_memory(uint32_t *bytes)
{
    *bytes = (uint32_t)sizeof(m);
    return &m;
}

int tp_start(tp_set_id_t set, int variant, const uint8_t *const *parts, const uint32_t *part_sizes,
             tp_alloc_fn fast, tp_alloc_fn slow)
{
    (void)slow;
    if ((int)set < 0 || set >= TP_SET_COUNT || variant < 0 || variant >= tp_sets[set].nvariants)
        return 0;
    m.set = -1;
    m.fast_bytes = 0;
    for (int p = 0; p < TP_P_COUNT; p++)
    {
        m.part[p] = parts[p];
        m.part_size[p] = part_sizes[p];
    }

    /* the hottest pages of the program ROM, copied into SRAM */
    for (int i = 0; i < 256; i++)
        hot_copy[i] = NULL;
    for (int i = 0; i < nhot[set]; i++)
    {
        const uint32_t ro = (uint32_t)hot_pages[set][i] << 12;
        if (ro + 4096 > part_sizes[TP_P_MAIN])
            continue;
        uint16_t *copy = fast ? (uint16_t *)fast(4096) : NULL;
        if (!copy)
            break;
        memcpy(copy, parts[TP_P_MAIN] + ro, 4096);
        hot_copy[ro >> 12] = copy;
        m.fast_bytes += 4096;
    }
    map = &maps[set];
    uint8_t dips[TP_DIP_PORTS];
    tp_dip_defaults(set, variant, dips);
    tp_set_dips(dips);
    m.set = set;
    m.variant = variant;
    m.frame_cycles = (uint32_t)tp_sets[set].lines * TP_Z80_LINE_CYCLES;

    static int cpu_done;
    if (!cpu_done)
    {
        m68k_init();
        m68k_set_cpu_type(M68K_CPU_TYPE_68000);
        cpu_done = 1;
    }
    tp_sndcpu_start();
    tp_reset();
    return 1;
}

int tp_running(void) { return m.set; }

uint32_t tp_fast_bytes(void) { return m.fast_bytes; }

const tp_stats_t *tp_stats(void)
{
    m.stats.main_pc = m68k_get_reg(NULL, M68K_REG_PC);
    m.stats.sound_pc = tp_sndcpu_pc();
    extern uint32_t tp_m68k_spins;
    m.stats.m68k_spins = tp_m68k_spins;
    return &m.stats;
}

void tp_set_dips(const uint8_t *ports)
{
    for (int p = 0; p < TP_DIP_PORTS; p++)
        m.dsw[p] = ports[p];
}

void tp_reset(void)
{
    if (m.set < 0)
        return;
    memset(m.ram, 0, sizeof(m.ram));
    memset(m.shared, 0, sizeof(m.shared));
    memset(m.pal, 0, sizeof(m.pal));
    m.pal_dirty[0] = m.pal_dirty[1] = 1;
    memset(&m.bcu, 0, sizeof(m.bcu));
    memset(&m.fcu, 0, sizeof(m.fcu));
    m.intenable = 0;
    memset(m.vtiming, 0, sizeof(m.vtiming));
    m.vblank = 0;
    m.nevents = 0;
    m.frame = 0;
    done = debt = 0;
    irq4 = 0;
    memset(&m.stats, 0, sizeof(m.stats));
    map_pages();
    tp_video_reset();
    tp_sndcpu_reset();
    m68k_set_irq(0);
    m68k_pulse_reset();
}

/* ---------------------------------------------------------------------------
 * Running
 * ------------------------------------------------------------------------ */

static void TP_HOT(run_main_to)(int32_t target)
{
    while (done < target)
    {
        TP_PROF_START(t0);
        done += m68k_execute(target - done);
        TP_PROF_ADD(11, t0);
    }
}

void TP_HOT(tp_run_frame)(uint32_t inputs)
{
    if (m.set < 0)
        return;
    m.inputs = inputs;
    m.nevents = 0;
    const int lines = tp_sets[m.set].lines, vblank_lines = lines - TP_PIC_LINES;

    /* the start of vblank: the FCU's copy of the sprites, the 68000's
     * interrupt */
    m.vblank = 1;
    memcpy(m.fcu.sprbuf, m.fcu.spr, sizeof(m.fcu.sprbuf));
    memcpy(m.fcu.sizebuf, m.fcu.size, sizeof(m.fcu.sizebuf));
    if (m.intenable)
    {
        irq4 = 1;
        m68k_set_irq(4);
        m.stats.main_irqs++;
    }

    done = debt;
    for (int line = 0; line < lines;)
    {
        int end = line + SLICE_LINES;
        if (line < vblank_lines && end > vblank_lines)
            end = vblank_lines; /* the vblank bit changes between turns */
        if (end > lines)
            end = lines;
        TP_PROF_START(t0);
        run_main_to(end * TP_LINE_CYCLES);
        TP_PROF_ADD(0, t0);
        TP_PROF_START(t1);
        tp_sndcpu_run_to((uint32_t)end * TP_Z80_LINE_CYCLES);
        TP_PROF_ADD(7, t1);
        line = end;
        if (line == vblank_lines)
            m.vblank = 0; /* the picture starts */
    }
    debt = done - lines * TP_LINE_CYCLES;
    tp_sndcpu_frame_end();
    m.frame++;
    if (m.nevents > (int)m.stats.max_events)
        m.stats.max_events = (uint32_t)m.nevents;
}

int tp_take_events(const tp_event_t **events)
{
    *events = m.events;
    return m.nevents;
}

uint32_t tp_frame_cycles(void) { return m.frame_cycles; }

/* the host harness's --hash: the 68000's RAM and the shared RAM */
uint8_t *tp_debug_ram(uint32_t *size)
{
    *size = sizeof(m.ram) + sizeof(m.shared);
    return (uint8_t *)m.ram;
}
