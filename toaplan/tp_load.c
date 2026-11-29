/*
 * Loading a set: its files into what the machine runs from, after MAME's
 * toaplan/toaplan1.cpp (license BSD-3-Clause, Darren Olafson, Quench,
 * Stephane Humbert): the ROM regions and its tilelayout.
 *
 *   - the 68000's program: the even and the odd bytes (ROM_LOAD16_BYTE)
 *     made 16-bit words in the host's byte order;
 *   - the Z80's program as it is;
 *   - the BCU's tiles and the FCU's sprites, decoded once: tilelayout's
 *     8x8 tiles have two bit planes in each half of the region, a tile's 8
 *     rows of 16 bits each (16 bytes); pen bit 3 in the odd bytes of the
 *     second half, 2 in its even bytes, 1 in the odd bytes of the first half,
 *     0 in its even bytes; the leftmost pixel in bit 7. They become 8 rows of
 *     32 bits, pixel x in bits 4x..4x+3.
 *
 * A file loaded a byte at every other place fills its lane of the region
 * (the even or the odd bytes) without gaps: the files are loaded into the
 * lanes, which are then joined or decoded. Out Zone's tiles, whole words,
 * are loaded as they are and split into the lanes.
 *
 * From pico-bublbobl's bb_load.c and pico-robocop2's r2_load.c.
 */
#include <string.h>

#include "tp.h"

tp_files_t tp_load_files(tp_set_id_t set, tp_files_t want, const tp_io_t *io, const char *dir,
                         uint8_t *(*dest)(void *arg, int i), void *arg);

typedef struct
{
    const tp_set_info_t *s;
    uint8_t *lane[TP_R_COUNT][2]; /* ROM_LOAD16_BYTE regions: the even, odd bytes */
    uint8_t *plain[TP_R_COUNT];   /* ROM_LOAD regions */
} load_ctx_t;

/* where file i goes, or NULL (not loaded now) */
static uint8_t *dest(void *arg, int i)
{
    load_ctx_t *c = (load_ctx_t *)arg;
    const tp_romfile_t *f = &c->s->files[i];
    const uint32_t size = c->s->region_size[f->region];
    if (c->plain[f->region])
        return f->offset + f->size <= size ? c->plain[f->region] + f->offset : NULL;
    uint8_t *lane = c->lane[f->region][f->offset & 1];
    if (!lane || (f->offset >> 1) + f->size > size / 2)
        return NULL;
    return lane + (f->offset >> 1);
}

static tp_files_t files_of(const tp_set_info_t *s, tp_files_t want, uint32_t regions)
{
    tp_files_t m = 0;
    for (int i = 0; i < s->nfiles; i++)
        if ((want & ((tp_files_t)1 << i)) && (regions & (1u << s->files[i].region)))
            m |= (tp_files_t)1 << i;
    return m;
}

/* tilelayout, from the two lanes of a region of `size` bytes */
static void decode_tiles(const uint8_t *even, const uint8_t *odd, uint32_t size, uint32_t *out)
{
    const uint32_t ntiles = size / 32, h = size / 4; /* the second half's lane offset */
    for (uint32_t t = 0; t < ntiles; t++)
        for (uint32_t y = 0; y < 8; y++)
        {
            const uint32_t o = t * 8 + y;
            const uint8_t p0 = even[o], p1 = odd[o], p2 = even[h + o], p3 = odd[h + o];
            uint32_t w = 0;
            for (int x = 0; x < 8; x++)
            {
                const int b = 7 - x;
                const uint32_t pen = (uint32_t)(((p3 >> b) & 1) << 3 | ((p2 >> b) & 1) << 2 | ((p1 >> b) & 1) << 1 |
                                                ((p0 >> b) & 1));
                w |= pen << (4 * x);
            }
            out[o] = w;
        }
}

/* One region of tiles (TP_R_TILES, with TP_R_TILES_W for whole words) or
 * sprites: loaded into its lanes, decoded into out. */
static tp_files_t load_gfx(const tp_set_info_t *s, tp_set_id_t set, tp_files_t want, int region, int region_w,
                           const tp_io_t *io, const char *dir, void *(*alloc)(uint32_t), void (*free_fn)(void *),
                           uint32_t *out, int *ok)
{
    const uint32_t size = s->region_size[region];
    load_ctx_t c;
    memset(&c, 0, sizeof(c));
    c.s = s;
    uint8_t *even = (uint8_t *)alloc(size / 2), *odd = (uint8_t *)alloc(size / 2), *plain = NULL;
    tp_files_t got = 0;
    *ok = 0;
    if (!even || !odd)
        goto done;
    /* MAME's regions are 00 where no file is loaded */
    memset(even, 0, size / 2);
    memset(odd, 0, size / 2);
    c.lane[region][0] = even;
    c.lane[region][1] = odd;
    uint32_t regions = 1u << region;
    const tp_files_t ww = region_w >= 0 ? files_of(s, want, 1u << region_w) : 0;
    if (ww)
    {
        plain = (uint8_t *)alloc(size);
        if (!plain)
            goto done;
        memset(plain, 0, size);
        c.plain[region_w] = plain;
        regions |= 1u << region_w;
    }
    const tp_files_t w = files_of(s, want, regions);
    got = tp_load_files(set, w, io, dir, dest, &c);
    if (got != w)
        goto done;
    if (plain)
    {
        /* whole words: their even and odd bytes into the lanes */
        for (uint32_t k = 0; k < size / 2; k++)
        {
            even[k] = plain[2 * k];
            odd[k] = plain[2 * k + 1];
        }
    }
    decode_tiles(even, odd, size, out);
    *ok = 1;
done:
    if (plain)
        free_fn(plain);
    if (odd)
        free_fn(odd);
    if (even)
        free_fn(even);
    return got;
}

tp_files_t tp_load(tp_set_id_t set, int v, const tp_io_t *io, const char *dir, void *(*alloc)(uint32_t),
                   void (*free_fn)(void *), const uint8_t **parts, uint32_t *part_sizes)
{
    const tp_set_info_t *s = &tp_sets[set];
    uint8_t *out[TP_P_COUNT];
    uint32_t out_size[TP_P_COUNT];
    for (int p = 0; p < TP_P_COUNT; p++)
    {
        out[p] = NULL;
        parts[p] = NULL;
        part_sizes[p] = 0;
    }
    out_size[TP_P_MAIN] = s->region_size[TP_R_MAIN];
    out_size[TP_P_SOUND] = s->region_size[TP_R_SOUND];
    out_size[TP_P_TILES] = s->region_size[TP_R_TILES]; /* 32 bytes a tile either way */
    out_size[TP_P_SPRITES] = s->region_size[TP_R_SPRITES];
    const tp_files_t want = tp_variant_files(set, v);
    tp_files_t got = 0;
    int ok;

    /* the tiles and the sprites first, the largest: each loaded, decoded,
     * the load freed */
    out[TP_P_TILES] = (uint8_t *)alloc(out_size[TP_P_TILES]);
    if (!out[TP_P_TILES])
        goto fail;
    got |= load_gfx(s, set, want, TP_R_TILES, TP_R_TILES_W, io, dir, alloc, free_fn, (uint32_t *)out[TP_P_TILES],
                    &ok);
    if (!ok)
        goto out;
    out[TP_P_SPRITES] = (uint8_t *)alloc(out_size[TP_P_SPRITES]);
    if (!out[TP_P_SPRITES])
        goto fail;
    got |= load_gfx(s, set, want, TP_R_SPRITES, -1, io, dir, alloc, free_fn, (uint32_t *)out[TP_P_SPRITES], &ok);
    if (!ok)
        goto out;

    /* the programs: the 68000's lanes, joined into words in place (the
     * even lane at the start of the part, the odd one after it, joined
     * from the front: word k takes the bytes at k and size/2 + k, past
     * the words written so far); the Z80's as it is */
    {
        const uint32_t size = out_size[TP_P_MAIN];
        out[TP_P_MAIN] = (uint8_t *)alloc(size);
        out[TP_P_SOUND] = (uint8_t *)alloc(out_size[TP_P_SOUND]);
        uint8_t *odd = (uint8_t *)alloc(size / 2);
        if (!out[TP_P_MAIN] || !out[TP_P_SOUND] || !odd)
        {
            if (odd)
                free_fn(odd);
            goto fail;
        }
        memset(out[TP_P_MAIN], 0, size);
        memset(odd, 0, size / 2);
        memset(out[TP_P_SOUND], 0, out_size[TP_P_SOUND]);
        load_ctx_t c;
        memset(&c, 0, sizeof(c));
        c.s = s;
        /* the even lane in the part's upper half: joining from the front
         * then never overtakes it (word k is written at bytes 2k, 2k+1, the
         * even byte read from size/2 + k >= 2k + 1 while k < size/2) */
        c.lane[TP_R_MAIN][0] = out[TP_P_MAIN] + size / 2;
        c.lane[TP_R_MAIN][1] = odd;
        c.plain[TP_R_SOUND] = out[TP_P_SOUND];
        const tp_files_t w = files_of(s, want, (1u << TP_R_MAIN) | (1u << TP_R_SOUND));
        const tp_files_t g = tp_load_files(set, w, io, dir, dest, &c);
        got |= g;
        if (g != w)
        {
            free_fn(odd);
            goto out;
        }
        uint16_t *words = (uint16_t *)out[TP_P_MAIN];
        const uint8_t *even = out[TP_P_MAIN] + size / 2;
        for (uint32_t k = 0; k < size / 2; k++)
            words[k] = (uint16_t)((even[k] << 8) | odd[k]);
        free_fn(odd);
    }

    for (int p = 0; p < TP_P_COUNT; p++)
    {
        parts[p] = out[p];
        part_sizes[p] = out_size[p];
    }
    return got;

fail:
    got = 0;
out:
    for (int p = 0; p < TP_P_COUNT; p++)
        if (out[p])
            free_fn(out[p]);
    return got;
}
