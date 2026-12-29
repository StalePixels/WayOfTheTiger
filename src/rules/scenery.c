/* What moves behind the fighters, and has no part in the fight: the river of event 2, and
 * the court of the temple of event 3. */
#include "rules/inside.h"

#define THERE 0x80
#define HELD  0x40              /* in `kind`: the thing keeps its picture in this pass */

/* A random number of 0 to 63 below `limit`. */
static uint8_t dice_below(uint8_t limit)
{
    uint8_t v;

    do
        v = dice() & 0x3F;
    while (v >= limit);
    return v;
}

/* The things from the highest to the lowest: a lower one is nearer. */
static void things_put(uint8_t count, void (*show)(thing_t *, uint8_t))
{
    uint8_t shown[THINGS], n, i, best, high;

    for (i = 0; i != count; ++i)
        shown[i] = 0;
    for (n = count; n; --n) {
        best = 0;
        high = 0xFF;
        for (i = 0; i != count; ++i)
            if (!shown[i] && things[i].y < high) {
                best = i;
                high = things[i].y;
            }
        shown[best] = 1;
        show(&things[best], best);
    }
}

static void thing_turns(thing_t *t)
{
    if (!(t->kind & HELD))
        t->state = (t->state + 1) & t->mask;
}

/* ---- Event 2 ---- */

#define RIPPLE 0
#define DUCK   1
#define DROP   2                /* it falls, then it is a ripple */
#define LOG    3

uint8_t river_place(void)
{
    return dice_below(0x34) + 0x2C;
}

static void river_begins(thing_t *t)
{
    uint8_t v;

    switch (t->kind) {
    case RIPPLE:
    case DROP:
        t->base = t->kind == DROP ? 0x22 : 0;
        t->mask = 0x87;
        t->x = river_place();
        t->y = dice_below(0x20) + 0x48;
        if (t->kind == DROP)
            t->y -= 0x18;
        break;
    case DUCK:
        v = dice() & MIRROR;
        t->base = v | 8;
        t->x = v ? 0x02 : 0x8A;
        t->y = dice_below(8) + 0x38;
        t->mask = 0x83;
        break;
    default:
        t->x = 0x68;
        t->y = 0x10;
        t->base = 0x10;
        t->mask = 0x80;
    }
}

static void duck_swims(thing_t *t)
{
    int8_t by = -2;

    if (t->kind & 0x80)         /* it has seen the fight, and flies up */
        --t->y;
    else {
        by = -1;
        if (!(t->state & 1))
            return;
    }
    t->x += t->base & MIRROR ? -by : by;
    if (t->x < 1 || t->x >= 0x8B) {
        t->state = 0;
        return;
    }
    if (t->x >= 0x5A || t->x < 0x3C || dice() >= 10)
        return;
    t->base = (t->base & MIRROR) | 0x0C;
    t->kind |= 0x80;
}

static void log_floats(thing_t *t)
{
    if (t->y < 0x38) {
        t->kind ^= HELD;
        if (!(t->kind & HELD))
            return;
    } else
        t->kind &= ~HELD;
    if (!(++t->y & 1))
        return;
    switch (--t->x) {           /* it grows on its way to the front */
    case 0x36:
        t->state = 0;
        return;
    case 0x42:
        t->base = 0x1A;
        break;
    case 0x4C:
        t->base = 0x16;
        break;
    case 0x59:
        t->mask = 0x83;
        t->base = 0x12;
        break;
    case 0x61:
        t->base = 0x11;
        break;
    default:
        return;
    }
    t->state = THERE;
}

static void river_show(thing_t *t, uint8_t n)
{
    uint8_t frame = (t->state & 0x7F) + t->base;

    if (!t->state)
        return;
    put(SET_THING, frame, (int16_t)t->x * 2 - 40, t->y, WHO_THING + n);
    thing_turns(t);
}

void river_step(void)
{
    uint8_t n, v;
    thing_t *t = things;

    for (n = 0; n != 4; ++n, ++t) {
        if (!(t->state & THERE)) {
            v = dice();
            v = (uint8_t)(v >> 2 | v << 7) ^ rules_r();
            if (v >= 4)
                continue;
            t->kind = v;
            t->state = THERE;
            river_begins(t);
            continue;
        }
        switch (t->kind & 0x3F) {
        case DUCK:
            duck_swims(t);
            break;
        case LOG:
            log_floats(t);
            break;
        default:
            if (t->state != THERE)
                break;
            if (t->kind == DROP) {
                t->y += 0x18;
                t->kind = RIPPLE;
                t->base = 0;
                game.tone = 8;
            } else
                t->state = 0;
        }
    }
    things_put(4, river_show);
}

/* ---- Event 3 ---- */

#define CLOUD   0               /* and 2 */
#define WALKERS 1               /* a man with a wheelbarrow, or a sedan chair */
#define BIRD    3               /* it lands on a wall, looks around, and goes */

#define CLOUDS  0x19            /* above this the background's movement does not count */
#define WAVES   0xA8E2          /* the original's pictures of walkers that stop */
#define LOOKS   0xA7FB          /* 8 lists of pictures of the bird on its wall */
#define PANS    0xA952          /* how the view moves: across, down, and for how many passes */
#define PAN_LAST 10             /* so many passes, and the list starts again */
#define WALLS   0xA90E

/* The bird's phases. `mask` is its step, and `turn` is where it looks, plus its first picture. */
#define FLIES_IN  0
#define LANDS     1
#define SITS      2
#define FLIES_OUT 3

static void temple_begins(thing_t *t)
{
    uint8_t v;

    t->turn = 0;
    switch (t->kind) {
    case WALKERS:
        t->y = dice_below(0x10) + 0x38;
        t->mask = 0x83;
        v = dice() & 0x88;
        t->base = v | 2;
        t->x = v & MIRROR ? 0x98 : 0xEA;
        t->phase = v & MIRROR ? 0xFF : 1;
        break;
    case BIRD:
        v = dice() & MIRROR;
        t->base = t->turn = v;
        t->x = v ? 0x98 : 0xE8;
        t->y = 0x16;
        t->phase = t->mask = 0;
        break;
    default:
        t->y = dice_below(0x10) + 8;
        t->x = 0x98;
        t->mask = 0x80;
        t->phase = 0xFF;
        t->base = rules_r() & 1;
    }
}

/* Clouds and walkers. `phase` is how far they go in a pass. */
static void walkers_go(thing_t *t)
{
    uint8_t v;

    if (t->turn) {              /* they stop and wave */
        v = *ORIG(WAVES + t->turn++);
        if (v == 0xFF) {
            t->turn = 0;
            t->state = THERE;
            t->kind &= ~HELD;
        } else
            t->state = THERE | v;
        return;
    }
    t->x += t->phase;
    if (t->x == 0xE8 || t->x == 0x99)
        t->state = 0;
    else if (t->kind == WALKERS && dice() < 5) {
        t->kind |= HELD;
        t->turn = 1;
    }
}

static void bird_flies(thing_t *t)
{
    t->x += t->base & MIRROR ? -4 : 4;
    if (!(t->x & 7))
        ++t->y;
}

static void bird_goes(thing_t *t)
{
    uint8_t v;

    switch (t->phase) {
    case FLIES_IN:
        t->mask = (t->mask + 1) & 3;
        t->base = t->turn + t->mask;
        bird_flies(t);
        if (t->x == (t->base & MIRROR ? 0x14 : 0x6C)) {
            t->phase = LANDS;
            t->turn = (t->turn & MIRROR) | 4;
            t->mask = 0;
        }
        return;
    case LANDS:
        bird_flies(t);
        if (++t->mask != 4) {
            t->base = t->turn + t->mask;
            return;
        }
        t->phase = SITS;
        t->mask = 0;
        break;
    case FLIES_OUT:
        t->mask = (t->mask + 1) & 3;
        t->base = t->turn + t->mask;
        bird_flies(t);
        --t->y;
        if (t->x == 0xE7 || t->x == 0x99)
            t->state = game.bird = 0;
        return;
    }
    for (;;) {
        if (!t->mask) {
            v = dice() & 7;
            if (!v) {
                ++t->x;
                t->mask = 0x83;
                t->turn = (t->turn & MIRROR) | 8;
                t->phase = FLIES_OUT;
                return;
            }
            t->state = THERE | v;
        }
        v = *ORIG(ORIG16(LOOKS + (t->state & 0x7F) * 2) + t->mask++);
        if (v != 0xFF) {
            t->base = (t->turn & MIRROR) + v;
            return;
        }
        t->mask = 0;
    }
}

static void temple_put(uint8_t set, uint8_t frame, uint8_t x, uint8_t y, uint8_t who)
{
    put(set, frame, (x >= 0xC0 ? (int16_t)x - 256 : (int16_t)x) * 2 - 40, y, who);
}

static void temple_show(thing_t *t, uint8_t n)
{
    uint8_t frame = ((t->state & 0x3F) + t->base) & ~HELD;

    if (t->kind == BIRD || !t->state)
        return;
    if (t->y < CLOUDS)
        temple_put(SET_THING, frame, t->x + 0x18, t->y, WHO_THING + n);
    else
        temple_put(SET_THING, frame, t->x + game.view_x, t->y + game.view_y, WHO_THING + n);
    thing_turns(t);
}

static void view_moves(void)
{
    const uint8_t *p;

    if (!game.pan_left) {
        p = ORIG(game.pan_at);
        game.pan = p[0];
        game.pan_y = p[1];
        game.pan_left = p[2];
        game.pan_at = p[2] == PAN_LAST ? PANS : game.pan_at + 3;
    }
    --game.pan_left;
    game.view_x += game.pan;
    game.view_y += game.pan_y;
}

void temple_start(void)
{
    uint8_t n;

    for (n = 0; n != 3; ++n)
        things[n].state = things[n].kind = things[n].x = things[n].y = 0;
    game.pan_at = PANS;
}

void temple_step(void)
{
    uint8_t n, v;
    thing_t *t = things;

    view_moves();
    for (n = 0; n != 3; ++n, ++t) {
        if (t->state & THERE) {
            if ((t->kind & 0x3F) == BIRD) {
                game.bird = n + 1;
                bird_goes(t);
            } else
                walkers_go(t);
            continue;
        }
        v = dice() & 0x0F;
        if (v >= 4 || (v == BIRD && game.bird))
            continue;
        t->kind = v;
        t->state = THERE;
        temple_begins(t);
    }
    things_put(3, temple_show);
}

/* The walls at the front, and the bird on them. */
void temple_front(void)
{
    const uint8_t *p = ORIG(WALLS);
    uint8_t n;
    thing_t *t;

    for (n = 0; n != 4; ++n, p += 3)
        temple_put(SET_FRONT, p[2], p[0] + game.view_x, p[1] + game.view_y, WHO_THING + 4 + n);
    if (!game.bird)
        return;
    t = &things[game.bird - 1];
    temple_put(SET_LIVE, t->base, t->x + game.view_x, t->y + game.view_y, WHO_THING + 8);
    t->base &= MIRROR;
}
