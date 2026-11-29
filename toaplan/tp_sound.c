/*
 * Toaplan's first board: what the YM3812 plays, after MAME's
 * toaplan/toaplan1.cpp (the machine configs: a YM3812 at 3.5 MHz, at 1.0;
 * license BSD-3-Clause, Darren Olafson, Quench, Stephane Humbert).
 *
 * The Z80, the chip's timers and its status run with the 68000
 * (tp_sndcpu.c), which logs every write to the chip's registers with the
 * Z80's cycle of the frame. Here, a frame later (core1 on the board), the
 * writes are made at their sample of the frame, the chip rendered up to each
 * by emu8950 at the chip's own rate, stepped to the output rate.
 *
 * From pico-bublbobl's bb_sound.c (from pico-robocop's rc_sound.c).
 */
#include "tp_internal.h"

#include "emu8950.h"

#define YM3812_CLOCK 3500000
#define OPL_RATE (YM3812_CLOCK / 72)

/* MAME's level: 1.0 of ymfm, which is 1.97 times emu8950 (pico-robocop) */
#define OPL_GAIN_Q8 504

/* the whole mix, in Q8: 0.75 of MAME's level, at which the games play
 * louder than this family's other arcade ports (the host harness's --play:
 * RMS 3750 to 5950) and Out Zone clips */
#define MASTER_Q8 192

#define MAX_CHUNK 64

static struct
{
    OPL *opl;
    uint8_t opl_addr;
    int16_t *out; /* the frame's output (stereo, the same twice) */
    int nout, pos;
    /* the chip's step to the output rate: 16.16 position between its last
     * two samples */
    uint32_t opl_pos, opl_step;
    int32_t opl_prev, opl_cur;
} s;

/* the host harness: whether the chip is heard, and its writes */
int tp_snd_mask = 1;
uint32_t tp_snd_writes;
/* the host harness: writes that turn the rhythm mode on (register bd bit
 * 5), which emu8950's fast form leaves out */
uint32_t tp_snd_rhythm;

/* Renders the chip up to sample `upto` of the frame, into the output. */
static void TP_HOT(render_upto)(int upto)
{
    if (upto > s.nout)
        upto = s.nout;
    while (s.pos < upto)
    {
        int n = upto - s.pos;
        if (n > MAX_CHUNK)
            n = MAX_CHUNK;
        TP_PROF_START(t1);
        /* the chunk's samples of the chip made first, exactly as many as
         * the chunk uses */
        int need = 0;
        uint32_t pos = s.opl_pos;
        for (int j = 0; j < n; j++)
        {
            while (pos >= 0x10000)
            {
                pos -= 0x10000;
                need++;
            }
            pos += s.opl_step;
        }
        /* the chip's rate (48.6 kHz) is above the output's: up to 71 of its
         * samples for a chunk of 64 */
        int32_t chip[MAX_CHUNK * 2 + 2];
        if (need)
            OPL_calc_buffer_stereo(s.opl, chip, (uint32_t)need);
        int c = 0;
        const int32_t g = (tp_snd_mask & 1) ? (OPL_GAIN_Q8 * MASTER_Q8) >> 8 : 0;
        int16_t *out = s.out + 2 * s.pos;
        for (int j = 0; j < n; j++)
        {
            while (s.opl_pos >= 0x10000)
            {
                s.opl_pos -= 0x10000;
                s.opl_prev = s.opl_cur;
                s.opl_cur = (int16_t)(chip[c++] & 0xffff);
            }
            const int32_t f = (int32_t)(s.opl_pos >> 4); /* 12 bits */
            const int32_t sm = s.opl_prev + (((s.opl_cur - s.opl_prev) * f) >> 12);
            int32_t v = (sm * g) >> 8;
            if (v > 32767)
                v = 32767;
            else if (v < -32768)
                v = -32768;
            out[2 * j] = out[2 * j + 1] = (int16_t)v;
            s.opl_pos += s.opl_step;
        }
        TP_PROF_ADD(3, t1);
        s.pos += n;
    }
}

static void chip_reset(void)
{
    OPL_reset(s.opl);
    s.opl_addr = 0;
    s.opl_pos = 0x10000;
    s.opl_prev = s.opl_cur = 0;
}

void tp_sound_reset(void)
{
    if (!s.opl)
    {
        s.opl = OPL_new(YM3812_CLOCK, OPL_RATE);
        s.opl_step = (uint32_t)(((uint64_t)OPL_RATE << 16) / (uint32_t)m.samplerate);
    }
    chip_reset();
}

void TP_HOT(tp_sound_frame)(const tp_event_t *events, int nevents, uint32_t frame_cycles, int16_t *audio, int n)
{
    TP_PROF_START(t0);
    s.out = audio;
    s.nout = n;
    s.pos = 0;
    if (!s.opl)
        tp_sound_reset();
    for (int e = 0; e < nevents; e++)
    {
        render_upto((int)(((uint32_t)events[e].cycle * (uint32_t)n) / frame_cycles));
        const uint8_t v = (uint8_t)events[e].value;
        if (events[e].kind == TP_EV_OPL_ADDR)
        {
            if (v == 0xff)
                chip_reset(); /* tp_sndcpu.c's mark of the chip's reset */
            else
                s.opl_addr = v;
            continue;
        }
        tp_snd_writes++;
        if (s.opl_addr >= 2 && s.opl_addr <= 4)
            continue; /* the timers: kept by tp_sndcpu.c */
        if (s.opl_addr == 0xbd && (v & 0x20))
            tp_snd_rhythm++;
        OPL_writeReg(s.opl, s.opl_addr, v);
    }
    render_upto(n);
    TP_PROF_ADD(1, t0);
}
