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

/* ---------------------------------------------------------------------------
 * A window of a part at a time (the flash store, pico_shared's
 * flashstore_core.h), the same bytes as tp_load's. A file's bytes go to its
 * region's even or odd lane (offset & 1, at offset >> 1), or as they are to
 * a plain region (the Z80's, Out Zone's whole-word tiles): the key is
 * region * 2 + lane. The program's word k is (even[k] << 8) | odd[k]; a
 * window of tiles takes rows o0..o1 of each lane from both halves, put after
 * the window as [first half][second half] lanes for decode_tiles (Out Zone:
 * the whole words first, split into the lanes).
 * ------------------------------------------------------------------------ */
void tp_part_sizes(tp_set_id_t set, int v, uint32_t *sizes)
{
    (void)v;
    const tp_set_info_t *s = &tp_sets[set];
    for (int p = 0; p < TP_P_COUNT; p++)
        sizes[p] = 0;
    sizes[TP_P_MAIN] = s->region_size[TP_R_MAIN];
    sizes[TP_P_SOUND] = s->region_size[TP_R_SOUND];
    sizes[TP_P_TILES] = s->region_size[TP_R_TILES];
    sizes[TP_P_SPRITES] = s->region_size[TP_R_SPRITES];
}

/* whether the version's tiles are whole words (TP_R_TILES_W, Out Zone) */
int tp_tiles_whole(tp_set_id_t set, int v)
{
    const tp_set_info_t *s = &tp_sets[set];
    const tp_files_t want = tp_variant_files(set, v);
    for (int i = 0; i < s->nfiles; i++)
        if ((want >> i & 1) && s->files[i].region == TP_R_TILES_W)
            return 1;
    return 0;
}

typedef struct
{
    const tp_set_info_t *s;
    tp_files_t want;
} files_ctx_t;

static int file_runs(void *ctx, int i, uint32_t *size, uint32_t *crc, fs_run_t *runs)
{
    const files_ctx_t *c = (const files_ctx_t *)ctx;
    if (!(c->want >> i & 1))
        return 0;
    const tp_romfile_t *f = &c->s->files[i];
    *size = f->size;
    *crc = f->crc;
    if (f->region == TP_R_SOUND || f->region == TP_R_TILES_W)
        runs[0] = (fs_run_t){f->region * 2, 0, f->size, f->offset};
    else
        runs[0] = (fs_run_t){f->region * 2 + (int)(f->offset & 1), 0, f->size, f->offset >> 1};
    return 1;
}

int tp_load_window(tp_set_id_t set, int v, const fs_reader_t *rd, const fs_locs_t *locs, fs_stream_t *st,
                   const uint8_t *extra, int part, uint32_t ofs, uint32_t size, uint8_t *buf)
{
    (void)extra;
    const tp_set_info_t *s = &tp_sets[set];
    uint32_t sizes[TP_P_COUNT];
    tp_part_sizes(set, v, sizes);
    if (part < 0 || part >= TP_P_COUNT || !size || ofs + size > sizes[part])
        return 0;
    fs_window_t w;
    memset(&w, 0, sizeof(w));
    uint8_t *even = NULL, *odd = NULL, *plain = NULL;
    uint32_t q = 0; /* a lane slice's bytes */
    switch (part)
    {
    case TP_P_MAIN:
        if ((ofs | size) & 1)
            return 0;
        memset(buf, 0, size);
        w.want[0] = (fs_want_t){TP_R_MAIN * 2, ofs / 2, (ofs + size) / 2, buf + 1, 2, 0};
        w.want[1] = (fs_want_t){TP_R_MAIN * 2 + 1, ofs / 2, (ofs + size) / 2, buf, 2, 0};
        w.nwant = 2;
        break;
    case TP_P_SOUND:
        memset(buf, 0, size);
        w.want[0] = (fs_want_t){TP_R_SOUND * 2, ofs, ofs + size, buf, 1, 0};
        w.nwant = 1;
        break;
    case TP_P_TILES:
    case TP_P_SPRITES:
    {
        if ((ofs | size) & 31)
            return 0;
        const int r = part == TP_P_TILES ? TP_R_TILES : TP_R_SPRITES;
        const uint32_t h = s->region_size[r] / 4; /* the second half's lane offset */
        const uint32_t o0 = ofs / 4;
        q = size / 4;
        even = buf + size;
        odd = even + 2 * q;
        memset(even, 0, 4 * q); /* MAME's regions are 00 where no file is loaded */
        if (part == TP_P_TILES && tp_tiles_whole(set, v))
        {
            /* whole words: plain bytes 2k, 2k+1 are lane byte k */
            plain = odd + 2 * q;
            memset(plain, 0, 4 * q);
            w.want[0] = (fs_want_t){TP_R_TILES_W * 2, 2 * o0, 2 * (o0 + q), plain, 1, 0};
            w.want[1] = (fs_want_t){TP_R_TILES_W * 2, 2 * (h + o0), 2 * (h + o0 + q), plain + 2 * q, 1, 0};
            w.nwant = 2;
        }
        else
        {
            w.want[0] = (fs_want_t){r * 2, o0, o0 + q, even, 1, 0};
            w.want[1] = (fs_want_t){r * 2, h + o0, h + o0 + q, even + q, 1, 0};
            w.want[2] = (fs_want_t){r * 2 + 1, o0, o0 + q, odd, 1, 0};
            w.want[3] = (fs_want_t){r * 2 + 1, h + o0, h + o0 + q, odd + q, 1, 0};
            w.nwant = 4;
        }
        break;
    }
    default:
        return 0;
    }
    files_ctx_t c = {s, tp_variant_files(set, v)};
    w.file = file_runs;
    w.ctx = &c;
    w.nfiles = s->nfiles;
    if (!fs_window_fill(&w, rd, locs, st))
        return 0;
    if (plain)
        for (uint32_t k = 0; k < 2 * q; k++)
        {
            even[k] = plain[2 * k];
            odd[k] = plain[2 * k + 1];
        }
    if (even)
        decode_tiles(even, odd, size, (uint32_t *)buf);
    return 1;
}
