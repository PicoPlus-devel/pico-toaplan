/*
 * The 68000's bus: what Musashi reads and writes, inline, through page
 * tables (tp.c). Included by m68kconf.h, so every file of Musashi sees it.
 *
 *   - tp_rd and tp_wr: a page of 64 KB each, with a pointer to the words
 *     it reaches (ROM, the work RAM, with its mirroring as an address mask)
 *     for the offsets lo..lo+span-1, or NULL; the rest goes to the slow side
 *     of tp.c (the BCU, the FCU, the video controller, the RAM shared with
 *     the Z80, writes to ROM).
 *   - tp_fetch_page: for instruction fetches in the first megabyte (where
 *     the games have their ROM), a page of 4 KB each: the ROM (its pages
 *     read most copied into SRAM), a page of zeros for the rest. Above it,
 *     fetches go through tp_rd.
 * The memory is 16-bit words in the host's byte order, so a byte at address
 * A is at byte A ^ 1 of its word (both the host and the board are
 * little-endian).
 *
 * From pico-robocop2's r2_bus.h (from pico-robocop's, pico-system16's,
 * pico-tmnt's, pico-rastan's and pico-salamander's).
 */
#ifndef TP_BUS_H
#define TP_BUS_H

#include <stdint.h>

#include "tp_internal.h"

extern tp_page_t tp_rd[256];
extern tp_wpage_t tp_wr[256];
extern const uint16_t *tp_fetch_page[256];

/* musashi/m68kcpu.c: for the polling loop detector, the I/O changes and the
 * words of RAM written since its last check, with what they held then */
extern uint32_t tp_m68k_changes;
typedef struct
{
    uint16_t *p[16];
    uint16_t old[16];
    uint8_t n, overflow;
} tp_m68k_wlog_t;
extern tp_m68k_wlog_t tp_m68k_wlog;

/* a word about to change */
static inline TP_INLINE_HOT void tp_m68k_log(uint16_t *p)
{
    if (tp_m68k_wlog.overflow)
        return;
    for (int i = 0; i < tp_m68k_wlog.n; i++)
        if (tp_m68k_wlog.p[i] == p)
            return;
    if (tp_m68k_wlog.n == 16)
    {
        tp_m68k_wlog.overflow = 1;
        return;
    }
    tp_m68k_wlog.p[tp_m68k_wlog.n] = p;
    tp_m68k_wlog.old[tp_m68k_wlog.n++] = *p;
}

/* r2.c: the interrupt acknowledge, and the slow side of the bus */
int tp_m68k_int_ack(int level);
unsigned tp_m68k_read16_slow(unsigned a);
unsigned tp_m68k_read8_slow(unsigned a);
void tp_m68k_write16_slow(unsigned a, unsigned v);
void tp_m68k_write8_slow(unsigned a, unsigned v);

static inline TP_INLINE_HOT unsigned tp_m68k_fetch16(unsigned a)
{
    a &= 0xffffff;
    if (a < 0x100000)
        return tp_fetch_page[a >> 12][(a & 0xfff) >> 1];
    const tp_page_t *p = &tp_rd[a >> 16];
    return p->ptr && (a & 0xffff) - p->lo < p->span ? p->ptr[(a & p->mask) >> 1] : 0;
}

static inline TP_INLINE_HOT unsigned tp_m68k_fetch32(unsigned a)
{
    return (tp_m68k_fetch16(a) << 16) | tp_m68k_fetch16(a + 2);
}

static inline TP_INLINE_HOT unsigned tp_m68k_read16(unsigned a)
{
    const tp_page_t *p = &tp_rd[(a >> 16) & 0xff];
    if (p->ptr && (a & 0xffff) - p->lo < p->span)
        return p->ptr[(a & p->mask) >> 1];
    return tp_m68k_read16_slow(a & 0xffffff);
}

static inline TP_INLINE_HOT unsigned tp_m68k_read8(unsigned a)
{
    const tp_page_t *p = &tp_rd[(a >> 16) & 0xff];
    if (p->ptr && (a & 0xffff) - p->lo < p->span)
        return ((const uint8_t *)p->ptr)[(a & p->mask) ^ 1];
    return tp_m68k_read8_slow(a & 0xffffff);
}

static inline TP_INLINE_HOT unsigned tp_m68k_read32(unsigned a)
{
    return (tp_m68k_read16(a) << 16) | tp_m68k_read16(a + 2);
}

static inline TP_INLINE_HOT void tp_m68k_write16(unsigned a, unsigned v)
{
    const tp_wpage_t *w = &tp_wr[(a >> 16) & 0xff];
    if (w->ptr && (a & 0xffff) - w->lo < w->span)
    {
        uint16_t *p = &w->ptr[(a & w->mask) >> 1];
        if (*p != (uint16_t)v)
        {
            tp_m68k_log(p);
            *p = (uint16_t)v;
        }
        return;
    }
    tp_m68k_write16_slow(a & 0xffffff, v);
}

static inline TP_INLINE_HOT void tp_m68k_write8(unsigned a, unsigned v)
{
    const tp_wpage_t *w = &tp_wr[(a >> 16) & 0xff];
    if (w->ptr && (a & 0xffff) - w->lo < w->span)
    {
        uint16_t *p = &w->ptr[(a & w->mask) >> 1];
        uint8_t *b = &((uint8_t *)p)[(a & 1) ^ 1];
        if (*b != (uint8_t)v)
        {
            tp_m68k_log(p);
            *b = (uint8_t)v;
        }
        return;
    }
    tp_m68k_write8_slow(a & 0xffffff, v);
}

static inline TP_INLINE_HOT void tp_m68k_write32(unsigned a, unsigned v)
{
    tp_m68k_write16(a, v >> 16);
    tp_m68k_write16(a + 2, v & 0xffff);
}

#endif
