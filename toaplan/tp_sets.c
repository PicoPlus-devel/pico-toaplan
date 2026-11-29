/*
 * The ROM sets, from MAME's toaplan/toaplan1.cpp (license BSD-3-Clause,
 * Darren Olafson, Quench, Stephane Humbert). The files are found by size and
 * CRC32 (romload.c), so their names are only for messages.
 *
 * Zero Wing: MAME's zerowing (2 players at once) and its clones zerowing1
 * (1 player) and zerowingw (2 players, Williams license). Hellfire:
 * hellfire (2 players), hellfire1 (1 player), hellfire2a and hellfire1a
 * (older). Out Zone: outzone, outzoneh (harder), outzonea and outzoneb
 * (older); outzonec, whose sound program does not belong to it, and
 * outzonecv, on Zero Wing's board, are not offered. Truxton: truxton.
 * The versions are in that order of preference.
 *
 * A file that versions share is listed once, for all of them: the loader
 * matches by CRC and would otherwise find the same file twice. MAME's merged
 * zips hold every version (the clones in subfolders); a split or non-merged
 * set holds one.
 *
 * The DIP switches start at MAME's defaults, the territory jumpers at
 * MAME's region (Zero Wing: USA, the others: Europe), which picks the coin
 * table: the menu offers that one. A menu offers the coinage and the games'
 * own switches, but not the territory, the test modes, invulnerability or
 * the flipped picture.
 */
#include "tp.h"

#define N(a) (uint8_t)(sizeof(a) / sizeof((a)[0]))

#define V0 0x001
#define V1 0x002
#define V2 0x004
#define V3 0x008

/* MAME's ROM_START blocks. The 68000's program, the tiles and the sprites
 * are loaded a byte at every other place (ROM_LOAD16_BYTE): the even bytes
 * from a file at an even offset, the odd ones from one at an odd offset. */
static const tp_romfile_t files_zerowing[] = {
    {"o15-11ii.bin", 0xe697ecb9, 0x08000, TP_R_MAIN, 0x000000, V0},
    {"o15-12ii.bin", 0xb29ee3ad, 0x08000, TP_R_MAIN, 0x000001, V0},
    {"o15-11.rom", 0x6ff2b9a0, 0x08000, TP_R_MAIN, 0x000000, V1},
    {"o15-12.rom", 0x9773e60b, 0x08000, TP_R_MAIN, 0x000001, V1},
    {"o15-11iiw.bin", 0x38b0bb5b, 0x08000, TP_R_MAIN, 0x000000, V2},
    {"o15-12iiw.bin", 0x74c91e6f, 0x08000, TP_R_MAIN, 0x000001, V2},
    {"o15-09.rom", 0x13764e95, 0x20000, TP_R_MAIN, 0x040000, 0},
    {"o15-10.rom", 0x351ba71a, 0x20000, TP_R_MAIN, 0x040001, 0},
    {"o15-13.rom", 0xe7b72383, 0x08000, TP_R_SOUND, 0x00000, 0},
    {"o15-05.rom", 0x4e5dd246, 0x20000, TP_R_TILES, 0x00000, 0},
    {"o15-06.rom", 0xc8c6d428, 0x20000, TP_R_TILES, 0x00001, 0},
    {"o15-07.rom", 0xefc40e99, 0x20000, TP_R_TILES, 0x40000, 0},
    {"o15-08.rom", 0x1b019eab, 0x20000, TP_R_TILES, 0x40001, 0},
    {"o15-03.rom", 0x7f245fd3, 0x20000, TP_R_SPRITES, 0x00000, 0},
    {"o15-04.rom", 0x0b1a1289, 0x20000, TP_R_SPRITES, 0x00001, 0},
    {"o15-01.rom", 0x70570e43, 0x20000, TP_R_SPRITES, 0x40000, 0},
    {"o15-02.rom", 0x724b487f, 0x20000, TP_R_SPRITES, 0x40001, 0},
}; /* 17 files */

static const tp_romfile_t files_hellfire[] = {
    {"b90_14.10m", 0x101df9f5, 0x20000, TP_R_MAIN, 0x000000, V0},
    {"b90_15.9m", 0xe67fd452, 0x20000, TP_R_MAIN, 0x000001, V0},
    {"b90_01.10m", 0x034966d3, 0x20000, TP_R_MAIN, 0x000000, V1},
    {"b90_02.9m", 0x06dd24c7, 0x20000, TP_R_MAIN, 0x000001, V1},
    {"b90_01.10m", 0xc94acf53, 0x20000, TP_R_MAIN, 0x000000, V2},
    {"b90_02.9m", 0xd17f03c3, 0x20000, TP_R_MAIN, 0x000001, V2},
    {"b90_14x.10m", 0xa3141ea5, 0x20000, TP_R_MAIN, 0x000000, V3},
    {"b90_15x.9m", 0xe864daf4, 0x20000, TP_R_MAIN, 0x000001, V3},
    {"b90_03.11e", 0x4058fa67, 0x08000, TP_R_SOUND, 0x00000, V0 | V1 | V2},
    {"b90_03x.11e", 0xf58c368f, 0x08000, TP_R_SOUND, 0x00000, V3},
    {"b90_04.7x", 0xea6150fc, 0x20000, TP_R_TILES, 0x00000, 0},
    {"b90_05.7v", 0xbb52c507, 0x20000, TP_R_TILES, 0x00001, 0},
    {"b90_06.7t", 0xcf5b0252, 0x20000, TP_R_TILES, 0x40000, 0},
    {"b90_07.7r", 0xb98af263, 0x20000, TP_R_TILES, 0x40001, 0},
    {"b90_11.3a", 0xc33e543c, 0x20000, TP_R_SPRITES, 0x00000, 0},
    {"b90_10.3c", 0x35fd1092, 0x20000, TP_R_SPRITES, 0x00001, 0},
    {"b90_09.3d", 0xcf01009e, 0x20000, TP_R_SPRITES, 0x40000, 0},
    {"b90_08.3f", 0x3404a5e3, 0x20000, TP_R_SPRITES, 0x40001, 0},
}; /* 18 files */

/* Out Zone's program: the parent's 07 holds the odd bytes, the clones' the
 * even ones. The tiles are two 512 KB ROMs of whole words. */
static const tp_romfile_t files_outzone[] = {
    {"tp_018_07.6h", 0x9704db16, 0x20000, TP_R_MAIN, 0x000001, V0},
    {"tp_018_08.6f", 0x127a38d7, 0x20000, TP_R_MAIN, 0x000000, V0},
    {"tp_018_07h.6h", 0x0c2ac02d, 0x20000, TP_R_MAIN, 0x000000, V1},
    {"tp_018_08h.6f", 0xca7e48aa, 0x20000, TP_R_MAIN, 0x000001, V1},
    {"18.6h", 0x31a171bb, 0x20000, TP_R_MAIN, 0x000000, V2},
    {"19.6f", 0x804ecfd1, 0x20000, TP_R_MAIN, 0x000001, V2},
    {"tp07.6h", 0xa85a1d48, 0x20000, TP_R_MAIN, 0x000000, V3},
    {"tp08.6f", 0xd8cc44af, 0x20000, TP_R_MAIN, 0x000001, V3},
    {"tp_018_09.3j", 0x73d8e235, 0x08000, TP_R_SOUND, 0x00000, V0 | V1 | V2},
    {"tp09.3j", 0xdd56041f, 0x08000, TP_R_SOUND, 0x00000, V3},
    {"tp-018_rom5.19h", 0xc64ec7b6, 0x80000, TP_R_TILES_W, 0x00000, 0},
    {"tp-018_rom6.22h", 0x64b6c5ac, 0x80000, TP_R_TILES_W, 0x80000, 0},
    {"tp-018_rom2.1c", 0x6bb72d16, 0x20000, TP_R_SPRITES, 0x00000, 0},
    {"tp-018_rom1.1e", 0x0934782d, 0x20000, TP_R_SPRITES, 0x00001, 0},
    {"tp-018_rom3.1d", 0xec903c07, 0x20000, TP_R_SPRITES, 0x40000, 0},
    {"tp-018_rom4.1b", 0x50cbf1a8, 0x20000, TP_R_SPRITES, 0x40001, 0},
}; /* 16 files */

static const tp_romfile_t files_truxton[] = {
    {"b65_11.7k", 0x1a62379a, 0x20000, TP_R_MAIN, 0x000000, 0},
    {"b65_10.7l", 0xaff5195d, 0x20000, TP_R_MAIN, 0x000001, 0},
    {"b65_09.2f", 0x1bdd4ddc, 0x04000, TP_R_SOUND, 0x00000, 0},
    {"b65_08.13e", 0xd2315b37, 0x20000, TP_R_TILES, 0x00000, 0},
    {"b65_07.11e", 0xfb83252a, 0x20000, TP_R_TILES, 0x00001, 0},
    {"b65_06.10e", 0x36cedcbe, 0x20000, TP_R_TILES, 0x40000, 0},
    {"b65_05.8e", 0x81cd95f1, 0x20000, TP_R_TILES, 0x40001, 0},
    {"b65_04.20c", 0x8c6ff461, 0x20000, TP_R_SPRITES, 0x00000, 0},
    {"b65_03.20b", 0x58b1350b, 0x20000, TP_R_SPRITES, 0x00001, 0},
    {"b65_02.20ab", 0x1dd55161, 0x20000, TP_R_SPRITES, 0x40000, 0},
    {"b65_01.20a", 0xe974937f, 0x20000, TP_R_SPRITES, 0x40001, 0},
}; /* 11 files */

#define DIP_HELP(text) text ". Saving restarts game"
#define DIP(label, text, port, mask, names, values) {label, DIP_HELP(text), port, mask, N(values), names, values}
/* an option of the port (TP_DIP_OPTS): it applies at once, without a restart */
#define OPT(label, text, mask, names, values) {label, text, TP_DIP_OPTS, mask, N(values), names, values}

/* toaplipt.h: the coinage of the "world" territories, and of the others */
static const char *const world_a_names[] = {"1 coin, 1 credit", "2 coins, 1 credit", "3 coins, 1 credit",
                                            "4 coins, 1 credit"};
static const uint8_t world_a_values[] = {0x00, 0x10, 0x20, 0x30};
static const char *const world_b_names[] = {"1 coin, 2 credits", "1 coin, 3 credits", "1 coin, 4 credits",
                                            "1 coin, 6 credits"};
static const uint8_t world_b_values[] = {0x00, 0x40, 0x80, 0xc0};
static const char *const japan_names[] = {"1 coin, 1 credit", "2 coins, 1 credit", "2 coins, 3 credits",
                                          "1 coin, 2 credits"};
static const uint8_t japan_a_values[] = {0x00, 0x20, 0x30, 0x10};
static const uint8_t japan_b_values[] = {0x00, 0x80, 0xc0, 0x40};
static const char *const on_off_names[] = {"On", "Off"};
static const uint8_t demo_values[] = {0x00, 0x08};
static const char *const difficulty_names[] = {"Easy", "Normal", "Hard", "Very hard"};
static const uint8_t difficulty_values[] = {0x01, 0x00, 0x02, 0x03};
static const char *const lives_2345_names[] = {"2", "3", "4", "5"};
static const uint8_t lives_2345_values[] = {0x30, 0x00, 0x20, 0x10};

#define COINS_WORLD                                                                                  \
    DIP("Coin A", "Coin slot 1", TP_DIP_DSWA, 0x30, world_a_names, world_a_values),                \
        DIP("Coin B", "Coin slot 2", TP_DIP_DSWA, 0xc0, world_b_names, world_b_values)
#define COINS_JAPAN                                                                                  \
    DIP("Coin A", "Coin slot 1", TP_DIP_DSWA, 0x30, japan_names, japan_a_values),                  \
        DIP("Coin B", "Coin slot 2", TP_DIP_DSWA, 0xc0, japan_names, japan_b_values)
#define COMMON_ROWS                                                                                  \
    DIP("Demo sounds", "Sound in attract", TP_DIP_DSWA, 0x08, on_off_names, demo_values),          \
        DIP("Difficulty", "Game difficulty", TP_DIP_DSWB, 0x03, difficulty_names, difficulty_values)

static const char *const zw_bonus_names[] = {"200K 700K 500K+", "500K 1500K 1000K+", "500K only", "None"};
static const uint8_t bonus_values[] = {0x00, 0x04, 0x08, 0x0c};
static const uint8_t kill_flash_values[] = {0x00, TP_OPT_NO_KILL_FLASH};
static const tp_dip_t dips_zerowing[] = {
    COINS_JAPAN,
    COMMON_ROWS,
    DIP("Bonus life", "Extra lives at", TP_DIP_DSWB, 0x0c, zw_bonus_names, bonus_values),
    DIP("Lives", "Lives at start", TP_DIP_DSWB, 0x30, lives_2345_names, lives_2345_values),
    /* not a switch of the board: the port's option (tp.c) */
    OPT("Kill flash", "Red screen flash on each kill", TP_OPT_NO_KILL_FLASH, on_off_names, kill_flash_values),
};

static const char *const hf_bonus_names[] = {"70K 270K 200K+", "100K 350K 250K+", "100K only", "200K only"};
static const tp_dip_t dips_hellfire[] = {
    COINS_WORLD,
    COMMON_ROWS,
    DIP("Bonus life", "Extra lives at", TP_DIP_DSWB, 0x0c, hf_bonus_names, bonus_values),
    DIP("Lives", "Lives at start", TP_DIP_DSWB, 0x30, lives_2345_names, lives_2345_values),
};

static const char *const oz_bonus_names[] = {"Every 300K", "200K and 500K", "300K only", "None"};
static const char *const oz_lives_names[] = {"1", "2", "3", "5"};
static const uint8_t oz_lives_values[] = {0x30, 0x20, 0x00, 0x10};
static const tp_dip_t dips_outzone[] = {
    COINS_WORLD,
    COMMON_ROWS,
    DIP("Bonus life", "Extra lives at", TP_DIP_DSWB, 0x0c, oz_bonus_names, bonus_values),
    DIP("Lives", "Lives at start", TP_DIP_DSWB, 0x30, oz_lives_names, oz_lives_values),
};

static const char *const tx_bonus_names[] = {"50K 200K 150K+", "70K 270K 200K+", "100K only", "None"};
static const uint8_t tx_bonus_values[] = {0x04, 0x00, 0x08, 0x0c};
static const char *const yes_no_names[] = {"Yes", "No"};
static const uint8_t tx_continue_values[] = {0x00, 0x80};
static const tp_dip_t dips_truxton[] = {
    COINS_WORLD,
    COMMON_ROWS,
    DIP("Bonus life", "Extra lives at", TP_DIP_DSWB, 0x0c, tx_bonus_names, tx_bonus_values),
    DIP("Lives", "Lives at start", TP_DIP_DSWB, 0x30, lives_2345_names, lives_2345_values),
    DIP("Continue", "Continue a game", TP_DIP_DSWB, 0x80, yes_no_names, tx_continue_values),
};

const tp_set_info_t tp_sets[TP_SET_COUNT] = {
    [TP_SET_ZEROWING] =
        {
            .title = "Zero Wing",
            .folder = "ZEROWING",
            .mameset = "zerowing",
            .variant_set = {"zerowing", "zerowing1", "zerowingw"},
            .variant_name = {"2P set", "1P set", "2P set, Williams license"},
            .nvariants = 3,
            .files = files_zerowing,
            .nfiles = N(files_zerowing),
            .region_size = {[TP_R_MAIN] = 0x80000, [TP_R_SOUND] = 0x8000, [TP_R_TILES] = 0x80000,
                            [TP_R_TILES_W] = 0x80000, [TP_R_SPRITES] = 0x80000},
            .dips = dips_zerowing,
            .ndips = N(dips_zerowing),
            /* DSWA: demo sounds, 1 coin 1 credit; DSWB: normal, 200K 700K
             * 500K+, 3 lives; the territory: USA (zerowing2's inputs); the
             * kill flash off (photosensitive players) */
            .dsw = {0x00, 0x00, 0x00, TP_OPT_NO_KILL_FLASH},
            .vertical = 0,
            .lines = 270,
            .pic_top = 16,
        },
    [TP_SET_HELLFIRE] =
        {
            .title = "Hellfire",
            .folder = "HELLFIRE",
            .mameset = "hellfire",
            .variant_set = {"hellfire", "hellfire1", "hellfire2a", "hellfire1a"},
            .variant_name = {"2P set", "1P set", "2P set, older", "1P set, older"},
            .nvariants = 4,
            .files = files_hellfire,
            .nfiles = N(files_hellfire),
            .region_size = {[TP_R_MAIN] = 0x40000, [TP_R_SOUND] = 0x8000, [TP_R_TILES] = 0x80000,
                            [TP_R_TILES_W] = 0x80000, [TP_R_SPRITES] = 0x80000},
            .dips = dips_hellfire,
            .ndips = N(dips_hellfire),
            /* DSWA: demo sounds, 1 coin 1 credit, 1 coin 2 credits; DSWB:
             * normal, 70K 270K 200K+, 3 lives; the territory: Europe */
            .dsw = {0x00, 0x00, 0x02},
            .vertical = 0,
            .lines = 270,
            .pic_top = 16,
        },
    [TP_SET_OUTZONE] =
        {
            .title = "Out Zone",
            .folder = "OUTZONE",
            .mameset = "outzone",
            .variant_set = {"outzone", "outzoneh", "outzonea", "outzoneb"},
            .variant_name = {"newer", "harder", "old", "older"},
            .nvariants = 4,
            .files = files_outzone,
            .nfiles = N(files_outzone),
            .region_size = {[TP_R_MAIN] = 0x40000, [TP_R_SOUND] = 0x8000, [TP_R_TILES] = 0x100000,
                            [TP_R_TILES_W] = 0x100000, [TP_R_SPRITES] = 0x80000},
            .dips = dips_outzone,
            .ndips = N(dips_outzone),
            /* DSWA: demo sounds, 1 coin 1 credit, 1 coin 2 credits; DSWB:
             * normal, every 300K, 3 lives; the territory: Europe */
            .dsw = {0x00, 0x00, 0x02},
            .vertical = 1,
            .lines = 282,
            .pic_top = 0,
        },
    [TP_SET_TRUXTON] =
        {
            .title = "Truxton",
            .folder = "TRUXTON",
            .mameset = "truxton",
            .variant_set = {"truxton"},
            .variant_name = {"Europe, US"},
            .nvariants = 1,
            .files = files_truxton,
            .nfiles = N(files_truxton),
            .region_size = {[TP_R_MAIN] = 0x40000, [TP_R_SOUND] = 0x8000, [TP_R_TILES] = 0x80000,
                            [TP_R_TILES_W] = 0x80000, [TP_R_SPRITES] = 0x80000},
            .dips = dips_truxton,
            .ndips = N(dips_truxton),
            /* DSWA: upright, demo sounds, 1 coin 1 credit, 1 coin 2 credits;
             * DSWB: normal, 70K 270K 200K+, 3 lives, continue; the
             * territory: Europe */
            .dsw = {0x01, 0x00, 0x02},
            .vertical = 1,
            .lines = 270,
            .pic_top = 0,
        },
};

const tp_dip_t *tp_variant_dips(tp_set_id_t set, int variant, int *count)
{
    (void)variant;
    *count = tp_sets[set].ndips;
    return tp_sets[set].dips;
}

void tp_dip_defaults(tp_set_id_t set, int variant, uint8_t *ports)
{
    (void)variant;
    for (int p = 0; p < TP_DIP_PORTS; p++)
        ports[p] = tp_sets[set].dsw[p];
}

int tp_dip_choice(const tp_dip_t *d, const uint8_t *ports)
{
    for (int c = 0; c < d->count; c++)
        if ((ports[d->port] & d->mask) == d->values[c])
            return c;
    return -1;
}

void tp_dip_select(const tp_dip_t *d, uint8_t *ports, int choice)
{
    ports[d->port] = (uint8_t)((ports[d->port] & ~d->mask) | d->values[choice]);
}

tp_files_t tp_variant_files(tp_set_id_t set, int v)
{
    const tp_set_info_t *s = &tp_sets[set];
    tp_files_t m = 0;
    for (int i = 0; i < s->nfiles; i++)
        if (!s->files[i].variants || (s->files[i].variants & (1u << v)))
            m |= (tp_files_t)1 << i;
    return m;
}

int tp_variant_found(tp_set_id_t set, tp_files_t found)
{
    for (int v = 0; v < tp_sets[set].nvariants; v++)
    {
        const tp_files_t need = tp_variant_files(set, v);
        if ((found & need) == need)
            return v;
    }
    return -1;
}

int tp_variant_nearest(tp_set_id_t set, tp_files_t found)
{
    int best = 0, best_missing = 1000;
    for (int v = 0; v < tp_sets[set].nvariants; v++)
    {
        const tp_files_t missing = tp_variant_files(set, v) & ~found;
        const int n = __builtin_popcountll(missing);
        if (n < best_missing)
        {
            best_missing = n;
            best = v;
        }
    }
    return best;
}
