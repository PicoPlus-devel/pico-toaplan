/*
 * The machine's state and what the core's files share; not part of the API
 * (tp.h).
 */
#ifndef TP_INTERNAL_H
#define TP_INTERNAL_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "tp.h"
#include "tp_port.h"
#include "cpu/z80.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The frame starts at the start of vblank; the picture's 240 lines follow its
 * vblank lines (30, Out Zone 42). */
#define TP_PIC_LINES 240

/* A page of 64 KB of the 68000's address space: its words at offsets
 * lo..lo+span-1 reached directly through ptr (the offset masked with mask),
 * the rest on the slow side (tp.c). */
typedef struct
{
    const uint16_t *ptr; /* NULL: all of the page on the slow side */
    uint32_t mask;
    uint32_t lo, span;
    uint8_t type; /* TP_PG_* */
} tp_page_t;

typedef struct
{
    uint16_t *ptr;
    uint32_t mask;
    uint32_t lo, span;
    uint8_t type;
} tp_wpage_t;

enum
{
    TP_PG_NONE = 0, /* nothing: reads 0, writes ignored */
    TP_PG_ROM,      /* the program: writes ignored */
    TP_PG_RAM,      /* the work RAM */
    TP_PG_IO,       /* the chips: on the slow side */
};

/* The BCU: four layers of 64x64 tiles, a 32-bit word each (tp.h) */
typedef struct
{
    uint32_t vram[4][0x1000];
    uint16_t ram_offs;
    uint16_t scrollx[4], scrolly[4];
    uint16_t offsetx, offsety;
    uint8_t flip;
} tp_bcu_t;

/* The FCU: the sprite RAM and its size table, written through a port, and
 * the copy the chip draws from (made at the start of vblank) */
typedef struct
{
    uint16_t spr[0x400];
    uint16_t size[0x40];
    uint16_t sprbuf[0x400];
    uint16_t sizebuf[0x40];
    uint16_t offs;
    uint8_t flip;
} tp_fcu_t;

typedef struct
{
    int set; /* tp_set_id_t, or -1 */
    int variant;
    tp_fmt_t fmt;
    int samplerate;
    const uint8_t *part[TP_P_COUNT];
    uint32_t part_size[TP_P_COUNT];

    uint16_t ram[0x4000];  /* the 68000's work RAM: 16 or 32 KB */
    uint8_t shared[0x800]; /* the Z80's RAM, the 68000's odd bytes */
    uint16_t pal[2][0x400]; /* the video controller's palettes: tiles, sprites */
    uint8_t pal_dirty[2];
    tp_bcu_t bcu;
    tp_fcu_t fcu;
    uint8_t intenable;
    uint16_t vtiming[4];
    uint8_t vblank; /* the picture's vblank, as the ports read it */

    uint8_t dsw[TP_DIP_PORTS];
    uint32_t inputs;
    uint32_t frame;
    uint32_t frame_cycles; /* the 68000's cycles in a frame */
    tp_event_t events[TP_MAX_EVENTS];
    int nevents;
    tp_stats_t stats;
    uint32_t fast_bytes;
} tp_t;

extern tp_t m;
extern z80_t tp_snd;

/* tp.c: the 68000's cycle of the frame now */
uint32_t tp_main_cycle_now(void);
/* tp.c: the board's ports as the Z80 reads them */
uint8_t tp_port_p1(void);
uint8_t tp_port_p2(void);
uint8_t tp_port_system(void);

/* tp_sndcpu.c: the Z80 (with the YM3812's timers and status), run in turns
 * with the 68000 */
void tp_sndcpu_start(void);
void tp_sndcpu_reset(void);
/* runs the Z80 and the chip's timers up to its cycle `target` of the frame */
void tp_sndcpu_run_to(uint32_t target);
void tp_sndcpu_frame_end(void);
uint32_t tp_sndcpu_pc(void);
/* the 68000 wrote the shared RAM: what the Z80's loops wait on changed */
void tp_sndcpu_shared_changed(void);

/* tp_video.c */
void tp_video_init(void);
void tp_video_reset(void);

/* --- Profiling ---------------------------------------------------------------
 * In TP_FRAME_STATS builds: CPU cycles summed per part of the frame into
 * tp_prof[]: 0 the 68000, 7 the Z80; 1 the sound (core1), 3 the YM3812; 4
 * drawing (8 the layers, 6 the sprites, 9 the transform of a turned view);
 * 11 the 68000's own runs, 12 the slow side of its bus. The board provides
 * tp_cycles() and prints the sums. */
#if TP_FRAME_STATS
#define TP_NPROF 13
extern uint32_t tp_prof[TP_NPROF];
uint32_t tp_cycles(void);
#define TP_PROF_START(t) const uint32_t t = tp_cycles()
#define TP_PROF_ADD(i, t) (tp_prof[i] += tp_cycles() - (t))
#else
#define TP_PROF_START(t) ((void)0)
#define TP_PROF_ADD(i, t) ((void)0)
#endif

#ifdef __cplusplus
}
#endif

#endif
