/* What moves: hardware sprites, the lines of the scene that scroll, and the time of a pass.
 *
 * The rules put pictures, from the back to the front. A picture is tiles of 16x16 pixels
 * with 4 bits for a pixel. Pattern RAM is a cache of 128 tiles: the tiles on the screen stay
 * until the next pass is shown.
 *
 * The original draws a pass, shows it, and starts the next one. The time of a pass is what
 * the original needs to draw it. In that time everything slides from its last place to the
 * new one. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "dma/dma.h"
#include "sprite/sprite.h"
#include "game/game.h"
#include "rules/rules.h"

#define SPRITES 96              /* the busiest pass needs some 72 */
#define SLOTS   128
#define ITEMS   26              /* pictures in a pass. The most is some 16 */
#define WHOS    (WHO_THING + DESERT_THINGS)
#define NOBODY  0xFF
#define SLIDE_MOST 24           /* a longer way is a new start, not a move */
#define COLOURS_RED (looks - 1) /* the enemy with the player's pictures has the last look */

typedef struct {
    uint8_t picture, mirror, who, y, colours;
    int16_t x;                  /* the place at the end of the pass */
    int16_t fx, fy;             /* the place now, in 1/16 of a pixel */
    int16_t sx, sy;             /* and the way in a frame */
} item_t;

typedef struct {
    uint8_t item, x, y, slot;
} tile_t;

/* Two lists: the pictures on the screen, and those that the rules put for the next pass. */
static item_t lists[2][ITEMS];
item_t *items;                  /* the rules fill this one */
uint8_t item_count;
static item_t *now;             /* this one is on the screen */
static uint8_t now_count;
tile_t tiles[SPRITES];
uint8_t tile_count;
static uint8_t shown_count;
uint8_t attributes[5 * SPRITES];

uint8_t slot_of[1040];   /* the pattern slot of each tile of the event, or NOBODY */
uint16_t slot_tile[SLOTS];
static uint8_t slot_pass[SLOTS], slot_next;
uint8_t pass;                   /* the tests look at a pass when this changes */

static int16_t last_x[WHOS];
static uint8_t last_y[WHOS], last_pass[WHOS];

static uint8_t sets[24];
static uint8_t looks;
static int16_t due;             /* the time that this pass still has */
static uint8_t slide_part, slide_parts;

/* The lines that scroll: from strip_first to 127. Those before floor_first move as the
 * background does, and the others as the floor, each pair of lines at its own speed. */
static uint8_t strip_first, floor_first;
static uint8_t speeds[40];      /* 1/16 pixel for a unit of the middle plane. From line 48 on */
static uint16_t floor_at, floor_to;     /* the place of the floor in 1/16 units */
static int16_t floor_step;
static uint8_t back_at, back_to;

void stage_first(void)
{
    ZXN_WRITE_REG(REG_SPRITE_LAYER_SYSTEM, RSLS_LAYER_PRIORITY_SLU | RSLS_SPRITES_VISIBLE | 0x40);
    sp_spr_clip_set(LEFT, (uint8_t)(LEFT + WIDTH - 1), TOP, BOTTOM - 1);
    sp_spr_transparency_set(3);
    stage_close();
}

void time_drop(void)
{
    ticks = 0;
}

void stage_close(void)
{
    sp_spr_hide_all(0, 0);
    shown_count = 0;
}

/* The speed of a line of the floor: 0 at the horizon, then what the three planes have where
 * their things stand. */
static uint8_t speed_of(uint8_t y)
{
    if (y < 83)
        return (uint8_t)((uint16_t)(y - 46) * 16 / 37);
    if (y < 104)
        return 16 + (uint8_t)((uint16_t)(y - 83) * 16 / 21);
    return 32 + (uint8_t)((uint16_t)(y - 104) * 32 / 24);
}

void stage_open(uint8_t event)
{
    uint8_t n, old = ZXN_READ_MMU3();
    uint16_t i;

    ZXN_WRITE_MMU3(PAGE_PICS);
    for (n = 0; n != 24; ++n)
        sets[n] = *SP_PTR(WINDOW3 + PICS_SETS + n);
    ZXN_WRITE_MMU3(old);
    looks = event == EVENT_DESERT ? 12 : event == EVENT_BRIDGE ? 7 : 8;
    for (i = 0; i != sizeof(slot_of); ++i)
        slot_of[i] = NOBODY;
    for (n = 0; n != SLOTS; ++n) {
        slot_tile[n] = 0xFFFF;
        slot_pass[n] = 0;
    }
    for (n = 0; n != WHOS; ++n)
        last_pass[n] = 0;
    pass = 2;
    slot_next = 0;
    items = lists[0];
    now = lists[1];
    now_count = item_count = 0;
    due = 0;
    slide_part = slide_parts = 1;
    strip_first = event == EVENT_DESERT ? STRIP_DESERT : event == EVENT_TEMPLE ? STRIP_TEMPLE : BOTTOM;
    floor_first = event == EVENT_DESERT ? 48 : 70;
    for (n = 0; n != 40; ++n)
        speeds[n] = speed_of(48 + 2 * n);
    floor_at = floor_to = 0;
    floor_step = 0;
    back_at = back_to = 0;
}

void put(uint8_t set, uint8_t frame, int16_t x, uint8_t y, uint8_t who)
{
    item_t *t = items + item_count;
    const uint8_t *s = sets + (set << 1);

    if (item_count == ITEMS)
        return;
    t->picture = s[0] + (frame & 0x7F) - s[1];
    t->mirror = frame & MIRROR;
    t->x = x;
    t->y = y;
    t->who = who;
    t->colours = set == SET_PLAYER && who == WHO_FOE ? COLOURS_RED : NOBODY;
    ++item_count;
}

/* ---- Tiles ---- */

/* The slot of a tile. NOBODY: none is free. */
static uint8_t slot_get(uint16_t tile)
{
    uint8_t slot = slot_of[tile], n, used, before = pass == 3 ? 255 : pass - 1;

    if (slot == NOBODY) {
        slot = slot_next;
        for (n = SLOTS; n; --n) {
            used = slot_pass[slot];
            if (used != pass && used != before)
                break;
            slot = (slot + 1) & (SLOTS - 1);
        }
        if (!n)
            return NOBODY;
        slot_next = (slot + 1) & (SLOTS - 1);
        if (slot_tile[slot] != 0xFFFF)
            slot_of[slot_tile[slot]] = NOBODY;
        slot_tile[slot] = tile;
        slot_of[tile] = slot;
        ZXN_WRITE_MMU2(PAGE_TILES + (uint8_t)(tile >> 6));
        sp_spr_4bpp_pattern_upload(slot, 1, SP_PTR(WINDOW2 + (uint16_t)((uint8_t)tile & 63) * TILE_SIZE));
    }
    slot_pass[slot] = pass;
    return slot;
}

/* What the original needs for a pass, in units of 64 T-states: test/rules/time.py has the
 * numbers. */
static const uint16_t pass_time[3] = { 1564, 2276, 1606 };
static const uint8_t picture_time[3] = { 45, 97, 72 };

/* A cell, by how many pixels it is moved in its byte. */
static const uint8_t cell_time[8] = { 21, 44, 41, 38, 36, 33, 30, 27 };

static uint16_t item_time(const item_t *t, uint8_t cells)
{
    /* only the columns in view cost time. A wide picture has 5 or 6 of them */
    if (t->x < -8 || t->x > 216)
        cells >>= 1;
    return cells * (uint16_t)cell_time[(uint8_t)t->x & 7];
}

/* From the list of pictures to the list of tiles, from the front to the back. */
static void tiles_make(void)
{
    uint8_t n = item_count, i, slot, tx, ty, wide = game.event == EVENT_DESERT ? 24 : 32, each = picture_time[game.event - 1], old2 = ZXN_READ_MMU2(), old3 = ZXN_READ_MMU3();
    const picture_t *p;
    const uint8_t *at;
    item_t *t = items + n;
    tile_t *to = tiles;
    uint16_t tile;
    int16_t x;

    due += pass_time[game.event - 1];
    if (game.event == EVENT_TEMPLE && game.pan)
        due += 548;
    pass = pass == 255 ? 3 : pass + 1;      /* 0 to 2 say that a thing was never there */
    tile_count = 0;
    ZXN_WRITE_MMU3(PAGE_PICS);
    while (n) {
        --n;
        --t;
        p = (const picture_t *)SP_PTR(WINDOW3 + (uint16_t)t->picture * PIC_SIZE);
        due += each + item_time(t, p->cells);
        if (t->colours == NOBODY)
            t->colours = p->colours;
        at = p->at;
        tile = p->first;
        for (i = p->tiles; i; --i, at += 2, ++tile) {
            tx = at[0];
            if (t->mirror)
                tx = wide - tx;
            ty = at[1];
            x = t->x + (int8_t)tx;
            /* it can still slide in or out by some pixels */
            if (x < LEFT - 16 - SLIDE_MOST || x >= LEFT + WIDTH + SLIDE_MOST || t->y + ty >= BOTTOM + SLIDE_MOST)
                continue;
            if (tile_count == SPRITES)
                break;
            slot = slot_get(tile);
            if (slot == NOBODY)
                continue;
            to->item = n;
            to->x = tx;
            to->y = ty;
            to->slot = slot;
            ++to;
            ++tile_count;
        }
    }
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
}

/* ---- Sprites ---- */

static void attributes_make(void)
{
    const tile_t *t = tiles;
    const item_t *i;
    uint8_t *to = attributes;
    uint8_t n;
    int16_t x;

    for (n = tile_count; n; --n, ++t) {
        i = now + t->item;
        x = (i->fx >> 4) + (int8_t)t->x + 32;
        to[0] = (uint8_t)x;
        to[1] = (uint8_t)(i->fy >> 4) + t->y + 32;
        to[2] = i->colours << 4 | (i->mirror ? 0x08 : 0) | ((uint8_t)(x >> 8) & 1);
        to[3] = 0xC0 | t->slot >> 1;
        to[4] = t->slot & 1 ? 0xC0 : 0x80;
        to += 5;
    }
    for (n = tile_count; n < shown_count; ++n) {
        to[3] = 0x40;
        to += 5;
    }
}

static void attributes_send(void)
{
    uint8_t n = tile_count > shown_count ? tile_count : shown_count;
    const uint8_t *from = attributes;

    IO_SPRITE_SLOT = 0;
    for (; n > 50; n -= 50) {
        z80_otir((void *)from, __IO_SPRITE_ATTRIBUTE, 250);
        from += 250;
    }
    if (n)
        z80_otir((void *)from, __IO_SPRITE_ATTRIBUTE, n * 5);
}

/* ---- The lines that scroll ---- */

static void strip_draw(void)
{
    uint8_t y = strip_first, row = 0, old2 = ZXN_READ_MMU2(), old3 = ZXN_READ_MMU3(), offset;

    if (y < floor_first && back_at == back_to) {
        /* the background has not moved */
        row = floor_first - y;
        y = floor_first;
    }
    back_at = back_to;
    for (; y != BOTTOM; ++y, ++row) {
        ZXN_WRITE_MMU2(SPO_PAGE_L2 + (y >> 5));
        ZXN_WRITE_MMU3(PAGE_STRIP + (row >> 4));
        if (y < floor_first)
            offset = -back_at;
        else
            offset = (uint16_t)(floor_at * speeds[(uint8_t)(y - 48) >> 1]) >> 8;
        sp_dma_copy(SP_PTR(WINDOW3 + ((uint16_t)(row & 15) << 9) + LEFT + offset), SP_PTR(WINDOW2 + ((uint16_t)(y & 31) << 8) + LEFT), WIDTH);
    }
    ZXN_WRITE_MMU2(old2);
    ZXN_WRITE_MMU3(old3);
}

/* ---- Time ---- */

static void slide(void)
{
    item_t *t = now;
    uint8_t n;

    ++slide_part;
    if (slide_part >= slide_parts) {
        for (n = now_count; n; --n, ++t) {
            t->fx = t->x << 4;
            t->fy = (int16_t)t->y << 4;
        }
        floor_at = floor_to;
    } else {
        for (n = now_count; n; --n, ++t) {
            t->fx += t->sx;
            t->fy += t->sy;
        }
        floor_at += floor_step;
    }
    attributes_make();
}

uint8_t moved;                  /* the strip is not on the screen as floor_at says. The tests
                                 * take the 0 after a copy as its end */

/* One frame. Everything on the screen changes right after the interrupt. */
static void frame_show(void)
{
    frame_next();
    attributes_send();
    if (moved && strip_first != BOTTOM)
        strip_draw();
    moved = 0;
}

/* Waits while the pass has time, and moves what slides. With `ahead`, the rules of the next
 * pass run one frame before the end: they and the tiles together would take too long for one
 * frame. Returns 1 when they have run. */
static uint8_t spend(uint8_t ahead)
{
    uint16_t before;
    uint8_t ran = 0;

    while (due > 0) {
        if (slide_part < slide_parts) {
            before = floor_at;
            slide();
            moved |= floor_at != before;
            frame_show();
        } else
            frame_next();
        due -= frame_time;
        if (ahead && due > 0 && due <= frame_time) {
            ahead = 0;
            ran = 1;
            item_count = 0;
            RULES(rules_next);
        }
    }
    return ran;
}

void stage_still(void)
{
    if (slide_part >= slide_parts)
        return;
    slide_part = slide_parts;
    slide();
    moved = 1;
    frame_show();
}

/* How far the middle plane moves in a pass. */
static int8_t floor_way(void)
{
    if (game.event == EVENT_DESERT)
        return game.speed;
    return game.event == EVENT_TEMPLE ? -game.pan : 0;
}

uint8_t stage_show(uint8_t ahead)
{
    item_t *t = items;
    uint8_t n, before = pass;
    int16_t dx, dy, parts;

    tiles_make();
    parts = (due + frame_time - 1) / frame_time;        /* the frames that spend() will wait */
    slide_parts = parts < 1 ? 1 : parts > 40 ? 40 : (uint8_t)parts;
    slide_part = 0;
    items = now;
    now = t;
    now_count = item_count;
    for (n = now_count; n; --n, ++t) {
        dx = dy = 0;
        if (last_pass[t->who] == before) {
            dx = t->x - last_x[t->who];
            dy = (int16_t)t->y - last_y[t->who];
            if (dx > SLIDE_MOST || dx < -SLIDE_MOST || dy > SLIDE_MOST || dy < -SLIDE_MOST)
                dx = dy = 0;
        }
        last_pass[t->who] = pass;
        last_x[t->who] = t->x;
        last_y[t->who] = t->y;
        t->fx = (t->x - dx) << 4;
        t->fy = ((int16_t)t->y - dy) << 4;
        t->sx = dx ? (dx << 4) / slide_parts : 0;
        t->sy = dy ? (dy << 4) / slide_parts : 0;
    }
    dx = (int16_t)floor_way() << 4;
    floor_at = floor_to;
    floor_to += dx;
    floor_step = dx / slide_parts;
    back_to = game.back;
    moved = back_at != back_to;
    n = spend(ahead);
    shown_count = tile_count;
    if (!n)
        item_count = 0;
    return n;
}
