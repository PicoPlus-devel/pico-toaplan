/*
 * Toaplan's first board: the picture, after MAME's toaplan/toaplan1.cpp
 * (screen_update, pri_cb), toaplan_bcu.cpp and toaplan_fcu.cpp (license
 * BSD-3-Clause, Darren Olafson, Quench).
 *
 * MAME draws layer 0 whole first (every tile, hidden and priority 0
 * included, pen 0 too) at priority 0, then for each priority 1-15 the tiles
 * of that priority of layers 3, 2, 1 and 0, pen 0 transparent, each pixel
 * marking its priority, and the sprites last, from the last to the first:
 * a sprite's pixel shows where the priority under it is below the sprite's,
 * and, shown or not, claims the pixel from the sprites after it.
 *
 * Here each pixel keeps a key: its priority times 4 plus the layer's rank
 * in MAME's order within a priority (layer 3: 0 ... layer 0: 3), 0 where
 * nothing of priority 1-15 was drawn. A tile's pixel is drawn where its key
 * is above the pixel's: the same picture as MAME's passes, in one pass per
 * layer, in any order. A sprite's pixel is drawn where the priority (the key
 * / 4) is below the sprite's, and sets the key to 0xff.
 *
 * Coordinates: the raster's row r is MAME's screen line r + pic_top. A
 * layer's tilemap pixel for screen (x, y) is (x + scroll x - offset x + 501 -
 * 2 L, y + scroll y - offset y + 257), MAME's scrolldx of the BCU (-0x1ef,
 * the layers 6, 4, 2, 0 pixels apart) and scrolldy (-0x101); the scroll
 * registers hold pixels in their bits 7-15. The flipped picture is not drawn.
 *
 * Views: the raster as it is (drawn straight into the band); turned half
 * round, and upright (MAME's ROT270: the view's row v is the raster's column
 * 319 - v, its column u the raster's row u), drawn into a strip of the
 * raster and copied turned.
 */
#include "tp_internal.h"

static uint16_t TP_RAM_DATA colours[2][1024];
static uint8_t TP_RAM_DATA keys[TP_W * 16];

/* a bit per tile: all its pixels pen 0 (transparent) */
static uint8_t TP_RAM_DATA blank_tiles[32768 / 8];
static uint8_t TP_RAM_DATA blank_sprites[16384 / 8];
static uint32_t tile_mask, sprite_mask;

/* the frame's sprites, in MAME's order of drawing */
typedef struct
{
    int16_t x, y; /* the raster's column and row of the top left */
    uint8_t w, h; /* in 8x8 tiles */
    uint8_t pri, colour;
    uint16_t code;
} sprite_t;
static sprite_t TP_RAM_DATA sprites[256];
static int nsprites;

static tp_view_t view = TP_VIEW_RASTER;

#if TP_DRAW_COUNT
/* host harness: per layer, tile rows visited, skipped (hidden, priority 0,
 * blank or transparent row), pixels written */
uint32_t tp_draw_rows[4], tp_draw_skipped[4], tp_draw_pixels[4];
#define DRAW_COUNT(x) (x)
#else
#define DRAW_COUNT(x) ((void)0)
#endif
static uint8_t pic_top;

void tp_set_view(tp_view_t v) { view = v; }
int tp_view_w(void) { return view == TP_VIEW_UPRIGHT ? TP_H : TP_W; }
int tp_view_h(void) { return view == TP_VIEW_UPRIGHT ? TP_W : TP_H; }

void tp_video_init(void) {}

static void find_blank(const uint32_t *gfx, uint32_t n, uint8_t *bits)
{
    memset(bits, 0, (n + 7) / 8);
    for (uint32_t t = 0; t < n; t++)
    {
        uint32_t any = 0;
        for (int r = 0; r < 8; r++)
            any |= gfx[t * 8 + (uint32_t)r];
        if (!any)
            bits[t >> 3] |= (uint8_t)(1u << (t & 7));
    }
}

void tp_video_reset(void)
{
    nsprites = 0;
    pic_top = tp_sets[m.set].pic_top;
    const uint32_t nt = m.part_size[TP_P_TILES] / 32, ns = m.part_size[TP_P_SPRITES] / 32;
    tile_mask = nt - 1;
    sprite_mask = ns - 1;
    find_blank((const uint32_t *)m.part[TP_P_TILES], nt, blank_tiles);
    find_blank((const uint32_t *)m.part[TP_P_SPRITES], ns, blank_sprites);
}

/* xBGR 555 to the canvas's RGB 555 */
static inline uint16_t TP_HOT(rgb555)(uint16_t v)
{
    return (uint16_t)(((v & 0x1f) << 10) | (v & 0x3e0) | ((v >> 10) & 0x1f));
}

void TP_HOT(tp_render_begin)(void)
{
    TP_PROF_START(t0);
    for (int p = 0; p < 2; p++)
        if (m.pal_dirty[p])
        {
            for (int i = 0; i < 1024; i++)
                colours[p][i] = rgb555(m.pal[p][i]);
            m.pal_dirty[p] = 0;
        }
    /* the sprites, from the last to the first (toaplan_fcu.cpp) */
    nsprites = 0;
    if (tp_video_mask & 2)
    {
        const uint16_t *src = m.fcu.sprbuf;
        for (int offs = 0x400 - 4; offs >= 0; offs -= 4)
        {
            if (src[offs] & 0x8000)
                continue; /* hidden */
            const uint16_t attrib = src[offs + 1];
            const uint16_t size = m.fcu.sizebuf[(attrib >> 6) & 0x3f];
            const int w = size & 15, h = (size >> 4) & 15;
            if (!w || !h)
                continue;
            int sx = (src[offs + 2] >> 7) & 0x1ff, sy = (src[offs + 3] >> 7) & 0x1ff;
            if (sx >= 0x180)
                sx -= 0x200;
            if (sy >= 0x180)
                sy -= 0x200;
            sprite_t *s = &sprites[nsprites++];
            s->x = (int16_t)sx;
            s->y = (int16_t)(sy - pic_top);
            s->w = (uint8_t)w;
            s->h = (uint8_t)h;
            s->pri = (uint8_t)(attrib >> 12);
            s->colour = (uint8_t)(attrib & 0x3f);
            s->code = src[offs] & 0x7fff;
        }
    }
    m.stats.sprites_drawn = (uint32_t)nsprites;
    TP_PROF_ADD(6, t0);
}

/* One layer over rows r0..r1-1, columns c0..c1-1 of the raster, into dst
 * (pitch) with its keys (kpitch). Layer 0 is opaque. A tile at a time: its
 * word looked up once for all its rows in the rectangle, a whole row of it
 * drawn without a loop. The output's pixel at the rectangle's column c and
 * row r is dst[(c - c0) * xs + (r - r0) * ys]: the views turn the picture
 * by their steps. */
#define PEN(b, i) (((b) >> (4 * (i))) & 15)
#define OPAQUE_PX(i)                                                                                                   \
    do                                                                                                                 \
    {                                                                                                                  \
        const uint32_t pen = PEN(bits, i);                                                                             \
        out[(i) * xs] = pal[pen];                                                                                      \
        key[i] = pen ? k : 0;                                                                                          \
    } while (0)
#define TRANS_PX(i)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        const uint32_t pen = PEN(bits, i);                                                                             \
        if (pen && k > key[i])                                                                                         \
        {                                                                                                              \
            out[(i) * xs] = pal[pen];                                                                                  \
            key[i] = k;                                                                                                \
            DRAW_COUNT(tp_draw_pixels[L]++);                                                                           \
        }                                                                                                              \
    } while (0)

static void TP_HOT(draw_layer)(int L, uint16_t *dst, int xs, int ys, uint8_t *kb, int kpitch, int c0, int c1, int r0,
                               int r1)
{
    const tp_bcu_t *b = &m.bcu;
    const uint32_t *gfx = (const uint32_t *)m.part[TP_P_TILES];
    const uint32_t *vram = b->vram[L];
    const int sx = (b->scrollx[L] >> 7) - b->offsetx + 501 - 2 * L;
    const int sy = (b->scrolly[L] >> 7) - b->offsety + 257;
    const uint8_t rank = (uint8_t)(3 - L);
    /* the tilemap's rows and columns the rectangle covers, from its top
     * left (both wrap at 512) */
    const int ty0 = (r0 + pic_top + sy) & 511, tx0 = (c0 + sx) & 511;
    for (int r = r0; r < r1;)
    {
        const int ty = (ty0 + (r - r0)) & 511;
        const int la = ty & 7;
        int nrows = 8 - la;
        if (nrows > r1 - r)
            nrows = r1 - r;
        const uint32_t *row = vram + (ty >> 3) * 64;
        for (int c = c0; c < c1;)
        {
            const int tx = (tx0 + (c - c0)) & 511;
            const int pa = tx & 7;
            int n = 8 - pa;
            if (n > c1 - c)
                n = c1 - c;
            const uint32_t w = row[tx >> 3];
            const uint32_t code = (w & 0x7fff) & tile_mask;
            const uint32_t cat = (w >> 28) & 15;
            const int shown = !(w & 0x8000) && cat;
            DRAW_COUNT(tp_draw_rows[L] += (uint32_t)nrows);
            if (L == 0 || (shown && !(blank_tiles[code >> 3] & (1u << (code & 7)))))
            {
                const uint16_t *pal = colours[0] + (((w >> 16) & 0x3f) << 4);
                const uint32_t *td = gfx + code * 8 + la;
                uint16_t *out = dst + (r - r0) * ys + (c - c0) * xs;
                uint8_t *key = kb + (r - r0) * kpitch + (c - c0);
                if (L == 0)
                {
                    /* opaque: every pen; a key where the tile has a priority */
                    const uint8_t k = shown ? (uint8_t)(cat * 4 + rank) : 0;
                    for (int y = 0; y < nrows; y++, out += ys, key += kpitch)
                    {
                        uint32_t bits = td[y] >> (4 * pa);
                        if (n == 8)
                        {
                            OPAQUE_PX(0);
                            OPAQUE_PX(1);
                            OPAQUE_PX(2);
                            OPAQUE_PX(3);
                            OPAQUE_PX(4);
                            OPAQUE_PX(5);
                            OPAQUE_PX(6);
                            OPAQUE_PX(7);
                        }
                        else
                            for (int i = 0; i < n; i++)
                                OPAQUE_PX(i);
                    }
                }
                else
                {
                    const uint8_t k = (uint8_t)(cat * 4 + rank);
                    for (int y = 0; y < nrows; y++, out += ys, key += kpitch)
                    {
                        uint32_t bits = td[y] >> (4 * pa);
                        if (!bits)
                        {
                            DRAW_COUNT(tp_draw_skipped[L]++);
                            continue; /* the row's pixels all transparent */
                        }
                        if (n == 8)
                        {
                            TRANS_PX(0);
                            TRANS_PX(1);
                            TRANS_PX(2);
                            TRANS_PX(3);
                            TRANS_PX(4);
                            TRANS_PX(5);
                            TRANS_PX(6);
                            TRANS_PX(7);
                        }
                        else
                            for (int i = 0; i < n; i++)
                                TRANS_PX(i);
                    }
                }
            }
            else
                DRAW_COUNT(tp_draw_skipped[L] += (uint32_t)nrows);
            c += n;
        }
        r += nrows;
    }
}

/* The sprites over rows r0..r1-1, columns c0..c1-1 */
static void TP_HOT(draw_sprites)(uint16_t *dst, int xs, int ys, uint8_t *kb, int kpitch, int c0, int c1, int r0,
                                 int r1)
{
    const uint32_t *gfx = (const uint32_t *)m.part[TP_P_SPRITES];
    for (int i = 0; i < nsprites; i++)
    {
        const sprite_t *s = &sprites[i];
        const int x0 = s->x, y0 = s->y;
        if (y0 >= r1 || y0 + s->h * 8 <= r0 || x0 >= c1 || x0 + s->w * 8 <= c0)
            continue;
        const uint16_t *pal = colours[1] + (s->colour << 4);
        const uint8_t pri = s->pri;
        for (int ty = 0; ty < s->h; ty++)
        {
            const int y = y0 + ty * 8;
            if (y >= r1 || y + 8 <= r0)
                continue;
            for (int tx = 0; tx < s->w; tx++)
            {
                const int x = x0 + tx * 8;
                if (x >= c1 || x + 8 <= c0)
                    continue;
                const uint32_t code = ((uint32_t)s->code + (uint32_t)(ty * s->w + tx)) & sprite_mask;
                if (blank_sprites[code >> 3] & (1u << (code & 7)))
                    continue;
                const uint32_t *td = gfx + code * 8;
                const int ra = y < r0 ? r0 - y : 0, rb = y + 8 > r1 ? r1 - y : 8;
                const int ca = x < c0 ? c0 - x : 0, cb = x + 8 > c1 ? c1 - x : 8;
                for (int rr = ra; rr < rb; rr++)
                {
                    const uint32_t bits = td[rr];
                    if (!bits)
                        continue;
                    uint16_t *out = dst + (y + rr - r0) * ys + (x - c0) * xs;
                    uint8_t *key = kb + (y + rr - r0) * kpitch + (x - c0);
                    for (int cc = ca; cc < cb; cc++)
                    {
                        const uint32_t pen = (bits >> (4 * cc)) & 15;
                        if (!pen)
                            continue;
                        if ((key[cc] >> 2) < pri)
                            out[cc * xs] = pal[pen];
                        key[cc] = 0xff;
                    }
                }
            }
        }
    }
}

/* Rows r0..r1-1, columns c0..c1-1 of the raster, into dst: the pixel at
 * column c and row r at dst[(c - c0) * xs + (r - r0) * ys]. */
static void TP_HOT(draw_rect)(uint16_t *dst, int xs, int ys, int c0, int c1, int r0, int r1)
{
    const int kpitch = c1 - c0;
    if (!(tp_video_mask & 1))
    {
        for (int r = r0; r < r1; r++)
            for (int x = c0; x < c1; x++)
            {
                dst[(r - r0) * ys + (x - c0) * xs] = 0;
                keys[(r - r0) * kpitch + (x - c0)] = 0;
            }
    }
    else
    {
        TP_PROF_START(t0);
        for (int L = 0; L < 4; L++)
            draw_layer(L, dst, xs, ys, keys, kpitch, c0, c1, r0, r1);
        TP_PROF_ADD(8, t0);
    }
    TP_PROF_START(t1);
    draw_sprites(dst, xs, ys, keys, kpitch, c0, c1, r0, r1);
    TP_PROF_ADD(6, t1);
}

void TP_HOT(tp_render_rows)(uint16_t *dst, int pitch, int y0, int y1)
{
    TP_PROF_START(t0);
    switch (view)
    {
    case TP_VIEW_RASTER:
        draw_rect(dst, 1, pitch, 0, TP_W, y0, y1);
        break;
    case TP_VIEW_TURNED:
    {
        /* the view's pixel (x, y) is the raster's (319 - x, 239 - y): the
         * band's raster rows are 240 - y1 .. 239 - y0 */
        const int r0 = TP_H - y1;
        draw_rect(dst + (TP_H - 1 - r0 - y0) * pitch + (TP_W - 1), -1, -pitch, 0, TP_W, r0, TP_H - y0);
        break;
    }
    case TP_VIEW_UPRIGHT:
    {
        /* the view's row v is the raster's column 319 - v, its column u the
         * raster's row u: the band's raster columns are 320 - y1 .. 319 - y0 */
        const int c0 = TP_W - y1;
        draw_rect(dst + (TP_W - 1 - c0 - y0) * pitch, -pitch, 1, c0, TP_W - y0, 0, TP_H);
        break;
    }
    }
    TP_PROF_ADD(4, t0);
}
