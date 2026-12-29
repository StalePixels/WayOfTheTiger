/* Event 1, unarmed combat. The player stays in the middle and the desert moves: three planes
 * of things, each with its own place and its own width before it repeats. */
#include "rules/inside.h"

#define PLAYER_X 0x48           /* in units of 2 pixels, from 0x10 at the left edge */
#define GROUND   0x40
#define IN_VIEW  0x94           /* how much of a plane shows, in the same units */
#define MIDDLE   1
#define MIDDLE_WIDE 0x3C0

#define TYPE_DOG_UP  3          /* types that are a part of an enemy's life only */
#define TYPE_GIANT   7
#define TYPE_CLOUD   8
#define TYPE_CHANGES 9
#define TYPE_ROBE    5
#define TYPE_DOG     2

/* The original's tables. */
#define SPAWNS      0xB0E2
#define FOE_LISTS   0xB112
#define DEMO        0xAA88
#define MOVE_FRAMES 0xA6A7
#define HIGHS       0xA7DD      /* heights of a hop. The jumps start 9 and 11 later */
#define JUMP        0xA7E6
#define JUMP_BACK   0xA7E8
#define HIT_FRAMES  0xB3D5      /* the picture of each of the player's moves that hits */
#define HITS_OF     0xA940      /* the lists of what his blows meet: 4 for each type */
#define FEW_MOVES   0xB3D1

/* WORKAROUND(z88dk bank-array-integer-range): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static const uint16_t wide_all[3] = { 0x1E0, MIDDLE_WIDE, 0x780 };
static const uint16_t *wide = wide_all;


static uint8_t desert_all[DESERT_THINGS * 5];
uint8_t *desert = desert_all;

void desert_start(void)
{
    game.x = PLAYER_X;
    game.y = GROUND;
    game.plane[0] = 0x27;
    game.plane[1] = 0x4B;
    game.plane[2] = 0x94;
    game.speed = 1;
    game.spawn_at = SPAWNS;
    game.demo_at = DEMO;
}

/* ---- The planes ---- */

static void plane_move(uint8_t n, int8_t by)
{
    uint16_t at = game.plane[n] + by;

    if ((at >> 8) == 0xFF)
        at += wide[n];
    else if (at >= wide[n])
        at -= wide[n];
    game.plane[n] = at;
}

static void planes_move(void)
{
    game.half ^= (uint8_t)game.speed;
    if (game.half)
        plane_move(0, game.speed);
    plane_move(1, game.speed);
    plane_move(2, game.speed * 2);
}

/* Where a place of a plane is on the screen. 0: it does not show. */
static uint8_t plane_x(uint8_t n, uint16_t at)
{
    int16_t d = game.plane[n] - at;

    if (d < 0) {
        d += wide[n];
        if (d < 0)
            return 0;
    }
    return d < IN_VIEW ? IN_VIEW - (uint8_t)d : 0;
}

static void desert_put(uint8_t set, uint8_t frame, uint8_t x, uint8_t half, uint8_t y, uint8_t who)
{
    put(set, frame, (int16_t)(x << 1) + (int8_t)half - 32, y, who);
}

static void robber_put(void)
{
    uint8_t x;

    if ((game.foe_at >> 8) == 0xFF)
        game.foe_at += MIDDLE_WIDE;
    else if (game.foe_at >= MIDDLE_WIDE)
        game.foe_at -= MIDDLE_WIDE;
    x = plane_x(MIDDLE, game.foe_at);
    if (!x)
        return;
    game.foe_x = x;
    if (game.type)
        desert_put(game.type - 1, game.foe_frame, x, 0, game.rise + game.shake + game.foe_y, WHO_FOE);
}

/* An enemy that waits behind a thing of the middle plane comes when it is in view. He is
 * drawn right after his thing, so the things after it are in front of him. */
static void ambush_look(const uint8_t *thing, uint8_t x)
{
    if (game.emerge == 3)
        return;
    if (game.emerge == 4) {
        if (thing[2] != game.ambush || (uint8_t)(x - 0x1F) >= 0x60)
            return;
        game.foe_at = thing[0] | thing[1] << 8;
        game.foe_y = thing[3];
        game.foe_frames = ORIG16(game.foe_list + 2 * MOVE_FLIP_BACK);
        game.foe_frame = *ORIG(game.foe_frames);
    }
    if ((thing[2] & 0x7F) == game.ambush) {
        game.emerge = 3;
        robber_put();
    }
}

static void plane_put(uint8_t n)
{
    uint8_t i = n == 0 ? 0 : n == 1 ? 20 : 60, end = n == 0 ? 20 : n == 1 ? 60 : DESERT_THINGS;
    uint8_t *p = desert + i * 5;
    uint8_t x, half = n ? 0 : game.half;

    for (; i != end; ++i, p += 5) {
        x = plane_x(n, p[0] | p[1] << 8);
        if (!x)
            continue;
        if (n == MIDDLE && game.emerge)
            ambush_look(p, x);
        if (p[4] & 0x80)
            p[4] = (p[4] + 1) & 0x83;
        desert_put(p[4] & 0x80 ? SET_LIVE : SET_THING, p[2] + (p[4] & 0x7F), x, half,
            game.rise + p[3] + game.shake, WHO_THING + i);
    }
}

/* ---- The player ---- */

static void hero_put(void)
{
    desert_put(SET_PLAYER, game.frame, game.x, 0, game.y + game.shake, WHO_PLAYER);
}

static void hero_rests(void)
{
    game.done = game.step = game.move = 0;
    game.frame = (game.frame & MIRROR) | 0x0F;
}

static void hero_walks(int8_t way)
{
    game.speed = game.frame & MIRROR ? way : -way;
    if (game.way != game.speed) {
        game.way = game.speed;
        game.half = 0;
    }
    game.walk = (game.walk - way) & 7;
    game.frame = (game.frame & 0xC0) | game.walk;
    game.step = 0;
    game.move &= ~MOVE_RUNS;
}

static void hero_leaps(int8_t by)
{
    game.speed = by;
    game.way = 0;
    if (game.step == 1)
        game.half = 0;
}

static void hero_rises(uint16_t heights)
{
    if (game.step == 1)
        game.half = 0;
    game.rise = *ORIG(heights + game.step);
}

/* What a move does beside its pictures. */
static void hero_acts(uint8_t move)
{
    int8_t ahead = game.frame & MIRROR ? 2 : -2;

    switch (move) {
    case MOVE_NONE:
        hero_rests();
        break;
    case MOVE_AHEAD:
        hero_walks(1);
        break;
    case MOVE_BACK:
        hero_walks(-1);
        break;
    case 0x04: case 0x06:
        game.rise = *ORIG(HIGHS + (uint8_t)(game.step - 1));
        break;
    case 0x08:
        hero_rises(JUMP);
        break;
    case 0x09: case 0x0A: case 0x19: case MOVE_LOW:
        game.set = 0;
        break;
    case 0x05: case 0x11:
        game.set = 1;
        break;
    case 0x15:
        game.set = 2;
        break;
    case 0x12:
        if (game.step == 4)
            game.frame ^= MIRROR;
        break;
    case 0x14: case 0x16:
        game.speed = -ahead;
        game.way = 0;
        hero_rises(JUMP);
        break;
    case 0x18:
        game.set = 0;
        game.speed = ahead;
        game.way = 0;
        hero_rises(JUMP_BACK);
        break;
    case 0x1B:
        hero_leaps(ahead);
        break;
    case 0x1C:
        game.rise = 2;
        hero_leaps(ahead);
        break;
    case 0x1D: case 0x1E:       /* a fault of the original: off the ground from one side only */
        if (!(game.frame & MIRROR))
            game.rise = 2;
        hero_leaps(-ahead);
        break;
    }
}

static void hero_hits(void)
{
    uint8_t move = game.move & 0x7F, behind, x = game.foe_x, i;

    if (!game.type)
        return;
    game.hits = ORIG16(HITS_OF + (((game.type - 1) << 2) + game.set) * 2);
    if (game.move == (MOVE_FLIP_BACK | MOVE_RUNS) && dice() >= 0xDC)
        return;
    if (x < 0x3D || x >= 0x54 || (x >= 0x40 && x < 0x4D))
        return;
    behind = x < 0x40 ? game.frame & MIRROR : !(game.frame & MIRROR);
    if (behind && move != MOVE_LOW)
        return;
    i = *ORIG(HIT_FRAMES + move);
    if (!i || (game.frame & FRAME) != i || !meets(game.foe_move, game.foe_frame & FRAME) || game.done)
        return;
    if (game.near && game.foe_y == GROUND) {
        /* A blow of his own that has gone on for some pictures does not stop. */
        i = 8;
        if (game.foe_step >= 3)
            for (i = 0; i != 8 && *ORIG(game.foe_list + 0x60 + i) != game.foe_move; ++i)
                ;
        if (i == 8)
            game.foe_forced = move == MOVE_LOW ? MOVE_THROWN : reaction();
    }
    game.hit_foe = game.done = (game.force >> 1) + 8;
    game.foe_damage += game.done;
}

static void hero_step(void)
{
    uint8_t move, frame;

    game.speed = 0;
    game.rise = 0;
    if (game.forced) {
        game.move = game.forced;
        game.step = game.forced = 0;
    }
    if (!(game.move & MOVE_RUNS))
        demo_or_keys();
    move = game.move & 0x1F;
    game.move |= MOVE_RUNS;
    if (move == 0x03 || move == 0x07 || (move >= 0x0B && move < 0x0F) || move == 0x10 || move == 0x13) {
        hero_rests();           /* no move has these numbers */
        return;
    }
    frame = *ORIG(ORIG16(MOVE_FRAMES + move * 2) + game.step);
    if (frame == 0xFF) {
        if (game.move == (MOVE_FALL | MOVE_RUNS)) {
            game.lost = 1;
            return;
        }
        if (game.first == 1)
            game.first = 0;
        hero_rests();
        return;
    }
    if (frame != 0xFE) {
        if (++game.step == 1 && !game.first)
            game.first = 1;
        game.frame = (game.frame & MIRROR) | frame;
    }
    hero_acts(move);
    hero_hits();
}

/* ---- The enemy ---- */

static void robber_picture(void);

static void robber_does(uint8_t move)
{
    int8_t by;

    game.foe_y = GROUND;
    game.foe_move = move;
    if (move == MOVE_NONE) {
        game.foe_frame = (game.foe_frame & MIRROR) | 0x0F;
        return;
    }
    if (move <= MOVE_BACK) {
        by = move == MOVE_BACK ? 1 : -1;
        game.foe_at += game.foe_frame & MIRROR ? -by : by;
        if (move == MOVE_AHEAD)
            --game.foe_step;
        else
            ++game.foe_step;
        game.foe_step &= 7;
        game.foe_frame = (game.foe_frame & 0xC0) | game.foe_step;
        if (game.type == TYPE_GIANT && !(game.foe_step & 3))
            game.shake_next = 1;
        return;
    }
    if (!game.first)
        game.first = 2;
    game.foe_frames = ORIG16(game.foe_list + move * 2);
    game.foe_frame &= ~0x40;
    game.foe_step = game.foe_forced = 0;
    robber_picture();
}

static void robber_thinks(void)
{
    uint8_t x = game.foe_x, right = game.foe_frame & MIRROR, v;

    game.near = 0;
    if (((x - 0x47) & 0x80) != right) {
        robber_does(MOVE_TURN);
        return;
    }
    if (x >= 0x54 || x < 0x3D) {
        robber_does(MOVE_AHEAD);
        return;
    }
    if (game.type != TYPE_GIANT && x >= 0x40 && x < 0x50) {     /* too near: over the player, or away */
        robber_does((x < 0x47) == !right ? MOVE_FLIP_BACK : MOVE_FLIP);
        return;
    }
    game.near = game.type == TYPE_GIANT ? TYPE_GIANT : x;
    if (game.foe_force >= 0x1C) {
        if (dice() < 0xC8) {
            v = game.move & 0x1F;
            if (v < 0x1B) {
                robber_does(*ORIG(game.foe_list + 0x40 + v));
                return;
            }
        }
    } else if (game.foe_force < 8 && game.first == 1) {
        robber_does(*ORIG(game.foe_list + 0x68 + (dice() & 3)));
        return;
    }
    robber_does(*ORIG(game.foe_list + 0x60 + (dice() & 7)));
}

static void robber_dies(void)
{
    game.gentle = 0;
    game.state = ENEMY_NEXT;
    game.foe_x = 0;
    game.force += 8;
    if (game.force >= 64)
        game.force = 64;
    dial_fill(DIAL_FORCE, game.force);
    ++game.kills;
}

/* The next picture of a move. After the last one he thinks again, in the same pass. */
static void robber_picture(void)
{
    uint8_t frame = *ORIG(game.foe_frames + game.foe_step++);

    if (frame < 0xFE) {
        game.foe_frame = (game.foe_frame & 0xC0) | frame;
        return;
    }
    if (game.foe_move == MOVE_DIE || game.foe_move == MOVE_FALL) {
        robber_dies();
        return;
    }
    game.foe_step = game.foe_move = 0;
    if (game.foe_falls) {
        robber_does(game.foe_falls);
        return;
    }
    if (game.first == 2)
        game.first = 0;
    robber_thinks();
}

/* A type turns into another one: its tables, and nothing else of a new enemy. */
static void robber_new(void)
{
    game.foe_list = ORIG16(FOE_LISTS + (game.type - 1) * 2);
    game.sub = game.foe_falls = game.foe_damage = game.foe_move = game.foe_forced = 0;
    dial_fill(DIAL_FOE_ENDURANCE, game.foe_endurance);
    dial_fill(DIAL_FOE_FORCE, game.foe_force);
    hero_put();
}

static void robber_high(uint16_t heights)
{
    game.foe_y = GROUND - (*ORIG(heights + (uint8_t)(game.foe_step - 1)) << 1);
}

static void robber_moves(int8_t by)
{
    game.foe_at += game.foe_frame & MIRROR ? by : -by;
}

/* What an enemy's move does beside its pictures. */
static void robber_acts(void)
{
    switch (game.foe_move) {
    case 0x04:
        robber_high(HIGHS);
        break;
    case 0x05: case 0x11:
        game.hits = 0xB2C1;
        if (game.type == TYPE_ROBE)
            game.tone = dice() & 7;
        break;
    case MOVE_TURN:
        if (game.foe_step == 3)
            game.foe_frame ^= MIRROR;
        break;
    case 0x08:
        robber_high(JUMP + 1);
        break;
    case 0x09: case 0x0A: case 0x19: case 0x1A:
        game.hits = 0xB298;
        break;
    case 0x0B: case 0x0C:       /* the dog and the robe are one: he changes */
        game.near = 0;
        game.type = TYPE_CHANGES;
        if (game.foe_step == 5) {
            game.type = game.foe_move == 0x0B ? TYPE_ROBE : TYPE_DOG;
            robber_new();
        }
        break;
    case MOVE_BLOCK:
        game.hits = 0xB298;
        robber_moves(1);
        robber_high(JUMP_BACK);
        break;
    case 0x14:
        robber_moves(-2);
        robber_high(JUMP_BACK);
        break;
    case 0x15:
        game.hits = 0xB2FF;
        break;
    case 0x18:
        if (game.type == TYPE_ROBE)
            game.tone = dice() & 7;
        game.hits = 0xB298;
        robber_moves(2);
        robber_high(JUMP_BACK);
        break;
    case 0x1B: case 0x1C:
        game.foe_y = GROUND - 4;
        robber_moves(3);
        break;
    case 0x1D: case 0x1E:
        game.foe_y = GROUND - 4;
        robber_moves(-3);
        break;
    }
}

static void robber_hits(void)
{
    uint8_t x = game.foe_x, frame;

    if (x < 0x3B || x >= 0x55 || (x < 0x47) != ((game.foe_frame & MIRROR) != 0))
        return;
    frame = *ORIG(game.foe_list + 0x6C + game.foe_move);
    if (!frame || (game.foe_frame & FRAME) != frame || !meets(game.move & 0x7F, game.frame & FRAME))
        return;
    if (game.rise)              /* in the air he takes the blow and goes on */
        game.hit_player = game.rise;
    else
        game.hit_player = game.forced = reaction() | MOVE_RUNS;
    game.damage = (game.foe_force >> 2) + 8;
}

static void robber_fights(void)
{
    if (game.foe_forced) {
        robber_does(game.foe_forced);
        return;
    }
    if (game.foe_move < 3) {
        robber_thinks();
        return;
    }
    robber_picture();
    if (game.foe_move)
        robber_acts();
    robber_hits();
}

/* Beside the player, at the edge that he looks to. */
static void robber_place(void)
{
    uint8_t left = game.frame & MIRROR;

    game.foe_at = game.plane[MIDDLE] + (left ? -10 : -142);
    game.foe_x = left ? 0x8E : 0x01;
    game.foe_frame = left ? 0 : MIRROR;
    game.foe_y = GROUND;
    game.foe_step = game.emerge_left = 0;
}

static uint8_t robber_waits(void)
{
    if (!game.delay)
        return 0;
    --game.delay;
    hero_put();
    return 1;
}

static void robber_rolls(void)
{
    game.foe_step = (game.foe_step + 1) & 3;
    game.foe_frame = (game.foe_frame & MIRROR) | game.foe_step;
}

/* The mole of types 3 and 6 comes along under the sand, then grows into the next lower type. */
static void robber_digs(void)
{
    if (!game.sub) {
        robber_place();
        ++game.type;
        game.gentle = game.sub = 1;
    }
    robber_rolls();
    if (game.sub == 1) {
        if (game.foe_x >= 0x28 && game.foe_x < 0x64) {
            game.sub = 2;
            game.gentle = game.foe_step = game.tone = 0;
            game.foe_frame = (game.foe_frame & MIRROR) | 4;
        }
    } else {
        game.foe_frame |= 4;
        game.tone = game.foe_frame;
        if ((game.foe_frame & 0x7F) == 7) {
            hero_put();
            robber_put();
            --game.type;
            game.tone = 0xFF;
            game.state = ENEMY_FIGHTS;
            return;
        }
    }
    hero_put();
    robber_put();
}

/* He appears out of a cloud. */
static void robber_appears(void)
{
    uint8_t frame;

    if (!game.sub) {
        robber_place();
        game.foe_at += game.foe_frame & MIRROR ? 40 : -40;
        game.type_kept = game.type;
        game.gentle = game.sub = 1;
    }
    if (game.sub == 2) {
        game.type = game.type_kept;
        game.state = ENEMY_FIGHTS;
        game.gentle = 0;
    } else {
        game.type = game.type_kept;
        frame = game.foe_frame & 0xC0;
        game.foe_frame = frame | 0x0F;
        robber_put();
        robber_rolls();
        game.type = TYPE_CLOUD;
        if (game.foe_step == 3)
            game.sub = 2;
    }
    hero_put();
    robber_put();
}

/* He jumps out from behind his thing. */
static void robber_emerges(void)
{
    game.foe_y = game.emerge_base;
    if (game.emerge_left) {
        --game.emerge_left;
        game.foe_y = game.emerge_base++ + 1 - *ORIG(JUMP_BACK + game.emerge_left);
        game.foe_at -= 3;
        robber_picture();
    } else {
        game.emerge = 0;
        game.state = ENEMY_FIGHTS;
    }
    hero_put();
}

static void robber_step(void)
{
    uint8_t first;

    switch (game.state) {
    case ENEMY_NEXT:
        if (game.emerge) {
            if (game.emerge != 3) {
                hero_put();
                break;
            }
            game.emerge_base = game.foe_y;
            game.emerge_left = 8;
            game.foe_step = 0;
            game.state = 1;
            robber_emerges();
            break;
        }
        if (game.demo)
            game.demo_left = 100;
        foe_read(6, FOE_LISTS);
        if (!game.state)
            game.emerge = 4;
        robber_new();
        break;
    case 2:
        if (robber_waits())
            break;
        robber_place();
        if (dice() < 0x80)
            game.foe_move = 0;
        else
            robber_does(MOVE_FLIP_BACK);
        game.state = ENEMY_FIGHTS;
        hero_put();
        break;
    case 3:
        if (!robber_waits())
            robber_digs();
        break;
    case 4:
        if (!robber_waits())
            robber_appears();
        break;
    case ENEMY_FIGHTS:
        robber_fights();
        first = game.first ? game.first : game.first_last;
        game.first_last = first;
        if (game.foe_x >= 0x2E && game.foe_x < 0x5E) {
            if (game.move == MOVE_AHEAD || game.move == MOVE_BACK)
                game.frame |= 0x40;
            if (game.type == 1 && (game.foe_move == MOVE_AHEAD || game.foe_move == MOVE_BACK))
                game.foe_frame |= 0x40;
        } else {
            game.frame &= ~0x40;
            game.foe_frame &= ~0x40;
        }
        /* Who struck first is in front. */
        if (first == 2)
            hero_put();
        robber_put();
        if (first != 2)
            hero_put();
        if (game.demo && !--game.demo_left)
            robber_does(game.foe_falls = game.gentle = (dice() & 8) + MOVE_DIE);
        break;
    default:
        robber_emerges();
    }
}

void desert_pass(void)
{
    uint8_t dials;

    game.shake = game.shake_next;
    game.shake_next = 0;
    planes_move();
    hero_step();
    plane_put(0);
    game.rise <<= 1;
    game.shake <<= 1;
    game.emerge &= 0xFE;
    plane_put(1);
    robber_step();
    dials = dials_player();
    if (dials == DIAL_OUT)
        game.forced = MOVE_FALL | MOVE_RUNS;
    if (dials != DIAL_FULL && dials_foe())
        robber_does(game.foe_falls = game.gentle = (dice() & 8) + MOVE_DIE);
    game.rise <<= 1;
    game.shake <<= 1;
    plane_put(2);
}
