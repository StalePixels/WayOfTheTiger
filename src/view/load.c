/* What the program makes from the original's bytes and its own masks when an event loads: the
 * scene, the tiles of the pictures, and the lines that scroll. tools/pack_game.py makes the
 * same plain forms. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "file/file.h"
#include "palette/palette.h"
#include "inside.h"

/* A set of pictures of the original. A picture is a map of cells, down each column. Cell 0 is
 * empty, cell n is 8 bytes at tiles + 8 * (n - 1). With a table, the high byte of `tiles`
 * grows by the table's byte for the picture. */
typedef struct {
    uint8_t set;                /* a SET_ of the rules */
    uint16_t maps, tiles, table;
} set_t;

/* WORKAROUND(z88dk bank-array-integer-range): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static const set_t sets_all[] = {
    { 0, 0xD790, 0x6000, 0xA832 }, { 1, 0xD51A, 0x7910, 0 }, { 2, 0xD42A, 0x7EC8, 0 }, { 3, 0xD13C, 0x8068, 0 },
    { 4, 0xCDF4, 0x87D0, 0 }, { 5, 0xCD04, 0x8ED0, 0 }, { 6, 0xCB06, 0x9058, 0 }, { 7, 0xCA8E, 0x96E8, 0 },
    { 8, 0xCA16, 0xC856, 0 }, { 9, 0xF800, 0xF000, 0 }, { 10, 0xBEEE, 0xC056, 0 },
    { 0, 0x9400, 0x8000, 0xA9A2 }, { 1, 0xBC40, 0x6000, 0xB315 }, { 2, 0xC27C, 0x7330, 0xB43E }, { 9, 0xF6F2, 0xF000, 0 },
    { 10, 0x9B0E, 0xCDC8, 0 },
    { 0, 0x9400, 0x8000, 0xACDD }, { 1, 0xBC40, 0x6000, 0xB55B }, { 2, 0xC1AA, 0x7000, 0xB5E4 }, { 9, 0xF854, 0xF000, 0 },
    { 10, 0xCAC0, 0xC6C0, 0 }, { 11, 0xF800, 0xF000, 0 }
};
static const uint8_t sets_first_all[4] = { 0, 11, 16, 22 };
static const set_t *sets = sets_all;
static const uint8_t *sets_first = sets_first_all;

static const uint8_t pairs_all[4] = { 0x00, 0x0F, 0xF0, 0xFF };
static const uint8_t *pairs = pairs_all;

#define INK_ROW  8
#define INK_ROWS 72
static uint8_t ink_all[INK_ROW * INK_ROWS], map_all[42], eight_all[8];
static uint8_t *ink = ink_all, *map = map_all, *eight = eight_all;
static picture_t picture_all;
static picture_t *picture = &picture_all;

/* From the event's memory, over its pages. */
static void orig_copy(uint8_t *to, uint16_t from, uint8_t n)
{
    const uint8_t *s;
    uint8_t page;

    from -= 0x6000;
    page = PAGE_ORIG + (uint8_t)(from >> 13);
    ZXN_WRITE_MMU3(page);
    s = SP_PTR(WINDOW3 + (from & 0x1FFF));
    for (; n; --n) {
        *to++ = *s++;
        if ((uint16_t)s == WINDOW3 + 0x2000) {
            s = SP_PTR(WINDOW3);
            ZXN_WRITE_MMU3(++page);
        }
    }
}

/* ---- The card ---- */

/* The next bytes of data/game.bin, to pages of 8K. */
static uint8_t own_read(uint8_t page, uint16_t at, uint32_t size)
{
    uint16_t n;

    for (; size; size -= n, ++page) {
        n = size > 8192 ? 8192 : (uint16_t)size;
        ZXN_WRITE_MMU3(page);
        if (sp_nex_data_read(SP_PTR(WINDOW3 + at), n) != n)
            return 0;
    }
    return 1;
}

static uint8_t orig_get(uint8_t file, uint32_t offset, uint16_t length, uint8_t page, uint16_t at)
{
    read_ask.file = file;
    read_ask.pos = offset;
    read_ask.len = length;
    read_ask.page = page;
    read_ask.off = at;
    return sp_far8_ptr(orig_read, &read_ask, SPO_PAGE_DISK) == SPO_OK;
}

void *load_first(void)
{
    uint8_t old = ZXN_READ_MMU3(), ok;

    ok = orig_get(0, 8620, 1024, PAGE_MASTER, 0) && orig_get(0, 9651, 251, PAGE_MASTER, MASTER_2);
    ok = ok && !sp_nex_data_seek((uint32_t)0 - COMMON_SIZE) && own_read(PAGE_COLOURS, COMMON_AT, COMMON_SIZE);
    ZXN_WRITE_MMU3(PAGE_COLOURS);
    sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_0, 0, SP_PTR(WINDOW3 + COMMON_AT), COMMON_SIZE / 2);
    ZXN_WRITE_MMU3(old);
    return (void *)(uint16_t)!ok;
}

/* ---- The scene ---- */

/* Where the original has the ink of a line. 0: the line is all our own. */
static uint16_t line_at(uint8_t y)
{
    uint16_t screen = (uint16_t)(y & 0xC0) << 5 | (uint16_t)(y & 7) << 8 | (uint16_t)(y & 0x38) << 2;

    if (event_ask == 1)
        return y >= 8 && y < 48 ? 0xE800 + screen : 0;
    if (event_ask == 2)
        return y >= 8 ? 0xD000 + screen : 0;
    if (y < 32 || y >= 80)
        return 0;
    return y < 64 ? 0xDC00 + ((uint16_t)(y - 32) << 5) : 0xDA00 + ((uint16_t)(y - 64) << 5);
}

static void scene_make(void)
{
    uint8_t y, n, k, bits, side = event_ask != 3;
    const uint8_t *from;
    uint8_t *to;
    uint16_t at;

    for (y = 0; y != 128; ++y) {
        at = line_at(y);
        if (!at)
            continue;
        at -= 0x6000;
        ZXN_WRITE_MMU3(PAGE_ORIG + (uint8_t)(at >> 13));
        from = SP_PTR(WINDOW3 + (at & 0x1FFF));
        ZXN_WRITE_MMU2(PAGE_SCENE + (y >> 5));
        to = SP_PTR(WINDOW2 + ((uint16_t)(y & 31) << 8));
        for (n = 0; n != 32; ++n) {
            bits = *from++;
            if (!bits || (side && (!n || n == 31))) {   /* the frame is at the sides */
                to += 8;
                continue;
            }
            for (k = 8; k; --k) {
                if (bits & 0x80)
                    *to = ~*to;
                bits <<= 1;
                ++to;
            }
        }
    }
}

static void strip_make(void)
{
    uint8_t y = event_ask == 1 ? STRIP_DESERT : STRIP_TEMPLE, row;
    uint8_t *from, *to;

    if (event_ask == 2)
        return;
    for (row = 0; y != 128; ++y, ++row) {
        ZXN_WRITE_MMU2(PAGE_SCENE + (y >> 5));
        ZXN_WRITE_MMU3(PAGE_STRIP + (row >> 4));
        from = SP_PTR(WINDOW2 + ((uint16_t)(y & 31) << 8));
        to = SP_PTR(WINDOW3 + ((uint16_t)(row & 15) << 9));
        sp_dma_copy(from, to, 256);
        sp_dma_copy(from, to + 256, 256);
    }
}

/* ---- The pictures ---- */

/* A picture as one bit for each pixel, INK_ROW bytes to a line. */
static void picture_plain(const set_t *s, uint8_t n)
{
    uint8_t columns = event_ask == 1 ? 5 : 6, rows = columns + 1, c, r, y, high = 0, cell;
    const uint8_t *m = map, *from;
    uint8_t *to;

    memset(ink, 0, INK_ROW * INK_ROWS);
    if (s->table) {
        orig_copy(eight, s->table + n, 1);
        high = *eight;
    }
    orig_copy(map, s->maps + (uint16_t)n * (uint8_t)(columns * rows), columns * rows);
    for (c = 0; c != columns; ++c) {
        to = ink + c;
        for (r = rows; r; --r) {
            cell = *m++;
            if (!cell) {
                to += 8 * INK_ROW;
                continue;
            }
            orig_copy(eight, s->tiles + ((uint16_t)high << 8) + ((uint16_t)(uint8_t)(cell - 1) << 3), 8);
            from = eight;
            for (y = 8; y; --y) {
                *to = *from++;
                to += INK_ROW;
            }
        }
    }
}

/* The mask of a tile is at p: puts the ink under it. */
static void tile_mask(uint8_t *p, uint8_t x, uint8_t y)
{
    const uint8_t *from = ink + (uint16_t)y * INK_ROW + (x >> 3), *pair = pairs;
    uint8_t row, k, shift = x & 7;
    uint16_t bits;

    for (row = 16; row; --row) {
        bits = (uint16_t)from[0] << 8 | from[1];
        if (shift)
            bits = bits << shift | from[2] >> (8 - shift);
        from += INK_ROW;
        if (!bits) {
            p += 8;
            continue;
        }
        for (k = 8; k; --k) {
            *p++ ^= pair[(uint8_t)(bits >> 14)];
            bits <<= 2;
        }
    }
}

static void pictures_make(void)
{
    const set_t *s = sets + sets_first[event_ask - 1];
    const uint8_t *at;
    uint8_t left = sets_first[event_ask] - sets_first[event_ask - 1], count, record, n, i;
    uint16_t tile;

    for (; left; --left, ++s) {
        ZXN_WRITE_MMU3(PAGE_PICS);
        record = *SP_PTR(WINDOW3 + PICS_SETS + 2 * s->set);
        n = *SP_PTR(WINDOW3 + PICS_SETS + 1 + 2 * s->set);
        count = *SP_PTR(WINDOW3 + PICS_COUNTS + s->set);
        for (; count; --count, ++n, ++record) {
            ZXN_WRITE_MMU3(PAGE_PICS);
            *picture = *(const picture_t *)SP_PTR(WINDOW3 + (uint16_t)record * PIC_SIZE);
            if (!picture->tiles)
                continue;
            picture_plain(s, n);
            tile = picture->first;
            at = picture->at;
            for (i = picture->tiles; i; --i, at += 2, ++tile) {
                ZXN_WRITE_MMU2(PAGE_TILES + (uint8_t)(tile >> 6));
                tile_mask(SP_PTR(WINDOW2 + (uint16_t)((uint8_t)tile & 63) * TILE_SIZE), at[0], at[1]);
            }
        }
    }
}

void *load_event(void)
{
    uint8_t old2 = ZXN_READ_MMU2(), old3 = ZXN_READ_MMU3(), ok, e = event_ask;
    uint32_t at = (uint32_t)0 - GAME_SIZE;
    uint16_t tiles = TILES_1, first = 252, second = 23631;

    if (e == 2) {
        first = 251;
        second = 23630;
        at += EVENT_SIZE(TILES_1);
        tiles = TILES_2;
    } else if (e == 3) {
        first = 260;
        second = 23639;
        at += EVENT_SIZE(TILES_1) + EVENT_SIZE(TILES_2);
        tiles = TILES_3;
    }
    /* All reads first: a file call needs the system variables in MMU2. */
    ok = orig_get(e, first, 23358, PAGE_ORIG, 0) && orig_get(e, second, 17344, PAGE_ORIG + 2, 0x1C40) &&
        !sp_nex_data_seek(at) && own_read(PAGE_SCENE, 0, SCENE_SIZE) && own_read(PAGE_TILES, 0, (uint32_t)tiles * TILE_SIZE) &&
        own_read(PAGE_PICS, 0, PICS_SIZE) && own_read(PAGE_COLOURS, 0, COLOURS_SIZE);
    if (ok) {
        scene_make();
        strip_make();
        pictures_make();
    }
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
    return (void *)(uint16_t)!ok;
}
