/*
 * The Z80 of Toaplan's first board, after MAME's toaplan/toaplan1.cpp
 * (sound_map, the games' *_sound_io_map, reset_sound; license BSD-3-Clause,
 * Darren Olafson, Quench, Stephane Humbert), and the YM3812's timers and
 * status, as pico-robocop keeps them and pico-bublbobl keeps the YM3526's.
 *
 * Z80 (3.5 MHz): 0000-7fff ROM, 8000-87ff RAM, which the 68000 shares. Its
 * I/O ports (by game) read the controls, the system inputs, the DIP switches
 * and the territory jumpers, write the coin counters, and reach the YM3812
 * (3.5 MHz). Its interrupt is the YM3812's.
 *
 * The 68000 reads what this CPU writes in the RAM they share, so it runs
 * with the 68000 (tp_run_frame), and so do the chip's timers and status,
 * which it waits on: a run of the CPU ends at the next timer overflow, where
 * the flag and the interrupt come, and a write to a timer register ends the
 * run it is in. What the chip plays is made elsewhere (tp_sound.c, core1 on
 * the board) from the frame's register writes, timestamped in this CPU's
 * cycles.
 *
 * From pico-bublbobl's bb_sndcpu.c.
 */
#include "tp_internal.h"

z80_t tp_snd;

#define T_OPL_1 0
#define T_OPL_2 1
#define NTIMERS 2

/* the YM3812's timers count every 4 x 72 and 16 x 72 clocks of the chip,
 * which runs at the CPU's clock */
#define OPL_T1_STEP 288u
#define OPL_T2_STEP 1152u

static struct
{
    uint32_t base;   /* the CPU's clock: the cycle its last run was given up to */
    uint32_t frame0; /* the cycle the frame started at */
    uint8_t opl_addr, opl_t1, opl_t2, opl_ctrl, opl_status;
    uint8_t on[NTIMERS];
    uint32_t due[NTIMERS]; /* the CPU cycle of the next overflow */
} s;

static inline uint32_t TP_HOT(now)(void) { return s.base - (uint32_t)tp_snd.icount; }

/* Ends the CPU's current run after the instruction being run: the clocks it
 * has left are given back (now() stays where it is). */
static inline void TP_HOT(stop_run)(void)
{
    s.base = now();
    tp_snd.icount = 0;
}

static void TP_HOT(log_event)(int kind, uint8_t value)
{
    if (m.nevents >= TP_MAX_EVENTS)
    {
        m.stats.events_dropped++;
        return;
    }
    uint32_t cycle = now() - s.frame0;
    if (cycle >= m.frame_cycles)
        cycle = m.frame_cycles - 1;
    tp_event_t *e = &m.events[m.nevents++];
    e->cycle = cycle;
    e->kind = (uint32_t)kind;
    e->value = value;
}

/* ---------------------------------------------------------------------------
 * The chip's timers and interrupt
 * ------------------------------------------------------------------------ */

static void TP_HOT(opl_update_irq)(void)
{
    const uint8_t was = s.opl_status & 0x80;
    if (s.opl_status & 0x60)
        s.opl_status |= 0x80;
    else
        s.opl_status &= 0x7f;
    if ((s.opl_status & 0x80) && !was)
        m.stats.sound_irqs++;
    z80_set_irq_line(&tp_snd, (s.opl_status & 0x80) != 0);
}

/* the overflows up to cycle t */
static void TP_HOT(timers_to)(uint32_t t)
{
    while (s.on[T_OPL_1] && (int32_t)(t - s.due[T_OPL_1]) >= 0)
    {
        if (!(s.opl_ctrl & 0x40))
            s.opl_status |= 0x40;
        s.due[T_OPL_1] += (256u - s.opl_t1) * OPL_T1_STEP;
        opl_update_irq();
    }
    while (s.on[T_OPL_2] && (int32_t)(t - s.due[T_OPL_2]) >= 0)
    {
        if (!(s.opl_ctrl & 0x20))
            s.opl_status |= 0x20;
        s.due[T_OPL_2] += (256u - s.opl_t2) * OPL_T2_STEP;
        opl_update_irq();
    }
}

/* the YM3812's registers 2, 3 and 4 */
static void TP_HOT(opl_timer_w)(uint8_t reg, uint8_t v, uint32_t t)
{
    switch (reg)
    {
    case 2:
        s.opl_t1 = v;
        break;
    case 3:
        s.opl_t2 = v;
        break;
    case 4:
        if (v & 0x80)
        {
            s.opl_status = 0; /* IRQ reset: the flags and the IRQ */
            opl_update_irq();
            break;
        }
        s.opl_ctrl = v;
        s.opl_status &= (uint8_t) ~(v & 0x60);
        if ((v & 1) && !s.on[T_OPL_1])
            s.due[T_OPL_1] = t + (256u - s.opl_t1) * OPL_T1_STEP;
        if ((v & 2) && !s.on[T_OPL_2])
            s.due[T_OPL_2] = t + (256u - s.opl_t2) * OPL_T2_STEP;
        s.on[T_OPL_1] = v & 1;
        s.on[T_OPL_2] = (v >> 1) & 1;
        opl_update_irq();
        break;
    }
}

static uint8_t TP_HOT(opl_read)(void) { return (uint8_t)(s.opl_status | 0x06); }

static void TP_HOT(opl_write)(z80_t *cpu, int a0, uint8_t v)
{
    if (!a0)
    {
        s.opl_addr = v;
        log_event(TP_EV_OPL_ADDR, v);
        return;
    }
    log_event(TP_EV_OPL_DATA, v);
    if (s.opl_addr >= 2 && s.opl_addr <= 4)
    {
        const uint32_t t = now();
        timers_to(t);
        opl_timer_w(s.opl_addr, v, t);
        stop_run(); /* the next overflow has moved */
    }
    z80_spin_break(cpu);
}

/* ---------------------------------------------------------------------------
 * The I/O ports, by game (MAME's *_sound_io_map, global mask ff)
 * ------------------------------------------------------------------------ */

enum
{
    IO_NONE = 0,
    IO_P1,
    IO_P2,
    IO_SYSTEM,
    IO_DSWA,
    IO_DSWB,
    IO_TJUMP,
    IO_COIN,
    IO_OPL0,
    IO_OPL1,
};

static uint8_t io_map[256];

static void make_io_map(int set)
{
    memset(io_map, IO_NONE, sizeof(io_map));
    switch (set)
    {
    case TP_SET_TRUXTON:
        io_map[0x00] = IO_P1;
        io_map[0x10] = IO_P2;
        io_map[0x20] = IO_SYSTEM;
        io_map[0x30] = IO_COIN;
        io_map[0x40] = IO_DSWA;
        io_map[0x50] = IO_DSWB;
        io_map[0x60] = IO_OPL0;
        io_map[0x61] = IO_OPL1;
        io_map[0x70] = IO_TJUMP;
        break;
    case TP_SET_HELLFIRE:
        io_map[0x00] = IO_DSWA;
        io_map[0x10] = IO_DSWB;
        io_map[0x20] = IO_TJUMP;
        io_map[0x30] = IO_COIN;
        io_map[0x40] = IO_P1;
        io_map[0x50] = IO_P2;
        io_map[0x60] = IO_SYSTEM;
        io_map[0x70] = IO_OPL0;
        io_map[0x71] = IO_OPL1;
        break;
    case TP_SET_ZEROWING:
        io_map[0x00] = IO_P1;
        io_map[0x08] = IO_P2;
        io_map[0x20] = IO_DSWA;
        io_map[0x28] = IO_DSWB;
        io_map[0x80] = IO_SYSTEM;
        io_map[0x88] = IO_TJUMP;
        io_map[0xa0] = IO_COIN;
        io_map[0xa8] = IO_OPL0;
        io_map[0xa9] = IO_OPL1;
        break;
    case TP_SET_OUTZONE:
        io_map[0x00] = IO_OPL0;
        io_map[0x01] = IO_OPL1;
        io_map[0x04] = IO_COIN;
        io_map[0x08] = IO_DSWA;
        io_map[0x0c] = IO_DSWB;
        io_map[0x10] = IO_SYSTEM;
        io_map[0x14] = IO_P1;
        io_map[0x18] = IO_P2;
        io_map[0x1c] = IO_TJUMP;
        break;
    }
}

static uint8_t TP_HOT(snd_in)(z80_t *cpu, uint16_t port)
{
    (void)cpu;
    switch (io_map[port & 0xff])
    {
    case IO_P1:
        return tp_port_p1();
    case IO_P2:
        return tp_port_p2();
    case IO_SYSTEM:
        return tp_port_system();
    case IO_DSWA:
        return m.dsw[TP_DIP_DSWA];
    case IO_DSWB:
        return m.dsw[TP_DIP_DSWB];
    case IO_TJUMP:
        return m.dsw[TP_DIP_TJUMP];
    case IO_OPL0:
    case IO_OPL1:
        return opl_read();
    }
    return 0;
}

static void TP_HOT(snd_out)(z80_t *cpu, uint16_t port, uint8_t v)
{
    switch (io_map[port & 0xff])
    {
    case IO_OPL0:
        opl_write(cpu, 0, v);
        break;
    case IO_OPL1:
        opl_write(cpu, 1, v);
        break;
    }
    /* IO_COIN: the coin counters and lockouts */
}

static uint8_t TP_HOT(snd_read)(z80_t *cpu, uint16_t a)
{
    (void)cpu;
    (void)a;
    return 0; /* nothing else is mapped */
}

static void TP_HOT(snd_write)(z80_t *cpu, uint16_t a, uint8_t v)
{
    (void)cpu;
    (void)a;
    (void)v;
}

/* All that the CPU sees outside its ROM and RAM, for its polling loop
 * detector, which then follows a loop from one run to the next: the inputs
 * and switches, the chip's status and the interrupt line. The 68000's
 * writes to the RAM they share are events (tp_sndcpu_shared_changed). */
static uint64_t TP_HOT(snd_spin_state)(void)
{
    return (uint64_t)m.inputs | ((uint64_t)m.dsw[0] << 24) | ((uint64_t)m.dsw[1] << 32) |
           ((uint64_t)m.dsw[2] << 40) | ((uint64_t)s.opl_status << 48) | ((uint64_t)tp_snd.irq_state << 56);
}

void TP_HOT(tp_sndcpu_shared_changed)(void) { z80_spin_break(&tp_snd); }

/* ---------------------------------------------------------------------------
 * Life cycle
 * ------------------------------------------------------------------------ */

void tp_sndcpu_start(void)
{
    z80_t *c = &tp_snd;
    z80_init(c);
    for (int pg = 0; pg < 256; pg++)
    {
        c->rd_page[pg] = NULL;
        c->wr_page[pg] = NULL;
    }
    for (int pg = 0; pg < 0x80; pg++)
        c->rd_page[pg] = (uint8_t *)(m.part[TP_P_SOUND] + pg * 0x100);
    for (int pg = 0; pg < 8; pg++)
        c->rd_page[0x80 + pg] = c->wr_page[0x80 + pg] = m.shared + pg * 0x100;
    c->read = snd_read;
    c->write = snd_write;
    c->in = snd_in;
    c->out = snd_out;
    c->spin_state = snd_spin_state;
    c->spin_keep = 1;
    make_io_map(m.set);
}

/* MAME's reset_sound: the CPU and the chip */
void tp_sndcpu_reset(void)
{
    s.opl_addr = s.opl_t1 = s.opl_t2 = s.opl_ctrl = s.opl_status = 0;
    for (int i = 0; i < NTIMERS; i++)
    {
        s.on[i] = 0;
        s.due[i] = 0;
    }
    log_event(TP_EV_OPL_ADDR, 0xff); /* tp_sound.c's mark of the chip's reset */
    z80_reset(&tp_snd);
    z80_set_irq_line(&tp_snd, 0);
}

uint32_t tp_sndcpu_pc(void) { return tp_snd.pc.w; }

/* ---------------------------------------------------------------------------
 * Running
 * ------------------------------------------------------------------------ */

void TP_HOT(tp_sndcpu_run_to)(uint32_t target)
{
    const uint32_t end_cycle = s.frame0 + target;
    while ((int32_t)(end_cycle - now()) > 0)
    {
        uint32_t end = end_cycle;
        for (int i = 0; i < NTIMERS; i++)
            if (s.on[i] && (int32_t)(s.due[i] - end) < 0)
                end = s.due[i];
        if ((int32_t)(end - now()) <= 0)
            end = now() + 1;
        const int32_t n = (int32_t)(end - s.base);
        s.base = end;
        z80_run(&tp_snd, n);
        timers_to(now());
    }
}

void TP_HOT(tp_sndcpu_frame_end)(void) { s.frame0 += m.frame_cycles; }
