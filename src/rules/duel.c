/* Events 2 and 3, pole and sword fighting. Both fighters walk on the screen. */
#include "rules/inside.h"

/* What is different between the two. The addresses are tables of the original. */
typedef struct {
    uint8_t ground;             /* the y of a fighter on the ground */
    uint8_t left, right;        /* how far the player can go */
    uint8_t walks, flips, reach; /* distances: he walks from the first on, he flips below the second */
    uint16_t spawns, lists, demo, move_frames, hit_frames, hits_of, few_moves;
    uint16_t jump, drop;        /* the y of a fighter for each picture of a jump */
} rules_t;

static const rules_t both[2] = {
    { 0x20, 0x26, 0x5C, 0x10, 0x0D, 0x10, 0xAF92, 0xAFA6, 0xAA9E, 0xA796, 0xB1EF, 0xAA85, 0xB1A3, 0xA96E, 0xA965 },
    { 0x40, 0x24, 0x56, 0x0D, 0x0B, 0x0E, 0xB211, 0xB225, 0xADCE, 0xAAAD, 0xB456, 0xADB5, 0xB40A, 0xACC3, 0xACC3 }
};
#define BRIDGE (game.event == EVENT_BRIDGE)

#define TYPE_BONES 2            /* event 2: the skeleton. He comes up from the bridge */
#define TYPE_BALL  3            /* event 2: the dwarf with the ball */
#define TYPE_RIVER 4            /* event 2: the dust of the bones, a picture of the scenery */

static rules_t r;

void duel_start(void)
{
    r = both[game.event - EVENT_BRIDGE];
    game.x = 0x40;
    game.y = r.ground;
    game.spawn_at = r.spawns;
    game.demo_at = r.demo;
    if (BRIDGE) {
        const uint8_t *p = ORIG(0xA5BB);
        uint8_t n;
        /* The river starts with two things on it. */
        for (n = 0; n != 4; ++n, p += 6) {
            things[n].state = p[0];
            things[n].x = p[1];
            things[n].y = p[2];
            things[n].kind = p[3];
            things[n].base = p[4];
            things[n].mask = p[5];
        }
    } else
        temple_start();
}

static void duel_put(uint8_t set, uint8_t frame, uint8_t x, uint8_t y, uint8_t who)
{
    uint8_t across = x + game.view_x;

    if (frame & MIRROR)
        across += 4;
    put(set, frame, (across >= 0xC0 ? (int16_t)across - 256 : (int16_t)across) * 2 - 40, y + game.view_y, who);
}

void player_put(void)
{
    duel_put(SET_PLAYER, game.frame, game.x, game.y, WHO_PLAYER);
    if (game.splash) {
        if (++game.splash == 0x85)
            game.splash = 0;
        else
            duel_put(SET_LIVE, (game.splash & 7) - 1, game.x + (game.frame & MIRROR ? 4 : 0), game.y, WHO_SPLASH);
    }
}

void foe_put(void)
{
    duel_put(game.type == TYPE_RIVER ? SET_THING : game.type - 1, game.foe_frame, game.foe_x, game.foe_y,
        game.type == TYPE_RIVER ? WHO_FOE_2 : WHO_FOE);
    if (game.foe_splash) {
        if (++game.foe_splash == 0x85)
            game.foe_splash = 0;
        else
            duel_put(SET_LIVE, (game.foe_splash & 7) - 1, game.foe_x + (game.foe_frame & MIRROR ? 4 : 0), game.foe_y, WHO_SPLASH);
    }
}

/* ---- The player ---- */

static uint8_t new_frame;       /* a picture that the end of a step can still take back */

static void fighter_goes(int8_t by)
{
    uint8_t x = game.x + by;

    if (x < r.left || x >= r.right) {
        x = game.x;             /* no further. He gets his last picture again */
        game.frame = game.last_frame;
        if (game.move < (0x03 | MOVE_RUNS))
            new_frame = 8;
        if (BRIDGE && game.y < 0x14)
            game.falls = MOVE_DIE | MOVE_RUNS;
    }
    game.x = x;
}

static void fighter_keeps(uint8_t frame)
{
    game.frame = game.last_frame = (game.frame & MIRROR) | frame;
}

static void fighter_walks(int8_t way)
{
    game.walk = (game.walk + way) & 7;
    new_frame = game.walk;
    fighter_goes(game.frame & MIRROR ? way : -way);
    fighter_keeps(new_frame);
    game.move = 0;
}

static void fighter_rests(void)
{
    game.backwards = game.done = game.step = game.move = 0;
    fighter_keeps(8);
}

static void fighter_jumps(uint16_t heights)
{
    game.y = *ORIG(heights + (uint8_t)(game.step - 1));
    if (BRIDGE && (dice() & 0x1F) == 0x0F)
        game.falls = MOVE_DIE;          /* the bridge is slippery */
}

/* From the last pictures of a flip he can go on with a blow. */
static void flip_goes_on(void)
{
    uint8_t v;

    if ((game.frame & 0x7F) != 0x14 || game.step < 7)
        return;
    v = player_asks();
    if (v != 0x1A && v != 0x16 && v != 0x11)
        return;
    game.move = v | MOVE_RUNS;
    game.done = 0;
    game.step = 3;
    game.first = 1;
}

static void bridge_acts(uint8_t move)
{
    switch (move) {
    case 0x05: case 0x15:
        game.set = 2;
        break;
    case 0x0A:                  /* his pole meets the enemy's: both run back */
        game.set = 1;
        if (game.step == 3 && game.foe_move == MOVE_DUCK && game.foe_step >= 2 && game.foe_step < 7) {
            --game.step;
            game.backwards = game.hit_player = game.foe_step;
        }
        break;
    case MOVE_DIE: case MOVE_FALL:
        fighter_jumps(r.drop);
        if (game.step == 4)
            game.splash = 0x80;
        break;
    case 0x11:
        game.set = 1;
        flip_goes_on();
        break;
    case 0x16:
        game.set = 2;
        flip_goes_on();
        break;
    case 0x19:
        game.set = 0;
        break;
    case MOVE_LOW:
        game.set = 0;
        flip_goes_on();
        break;
    }
}

static void temple_acts(uint8_t move)
{
    switch (move) {
    case 0x05: case 0x11:
        game.set = 1;
        break;
    case 0x06: case 0x15: case 0x16:
        game.set = 2;
        break;
    case 0x19: case MOVE_LOW:
        game.set = 0;
        break;
    }
}

static void fighter_acts(uint8_t move)
{
    int8_t ahead = game.frame & MIRROR ? 2 : -2;

    switch (move) {
    case 0x12:
        if (game.step == 3)
            game.frame ^= MIRROR;
        return;
    case 0x08:
        fighter_jumps(r.jump);
        return;
    case MOVE_FLIP:
        fighter_goes(-ahead);
        fighter_jumps(r.jump);
        return;
    case MOVE_FLIP_BACK:
        if (BRIDGE)
            game.set = 0;
        fighter_goes(ahead);
        fighter_jumps(r.jump);
        return;
    case 0x1C:
        fighter_goes(ahead);
        return;
    case 0x1D:
        fighter_goes(-ahead);
        return;
    case 0x1F:
        if (!BRIDGE)
            fighter_goes(-ahead);
        return;
    }
    if (BRIDGE)
        bridge_acts(move);
    else
        temple_acts(move);
}

static void fighter_hits(void)
{
    uint8_t move, frame, i;

    if (game.delay != 1 || game.foe_falls || !game.near || game.done || game.foe_y != r.ground || !game.type)
        return;
    game.hits = ORIG16(r.hits_of + (((game.type - 1) << 2) + game.set) * 2);
    if ((BRIDGE && !game.hits) || game.distance >= r.reach || (game.side < 0) != ((game.frame & MIRROR) != 0))
        return;
    move = game.move & 0x7F;
    frame = *ORIG(r.hit_frames + move);
    if (!frame || (game.frame & FRAME) != frame || meets(game.foe_move, game.foe_frame & FRAME))
        return;
    /* His own blow, when it has begun, does not stop. */
    if (BRIDGE)
        i = game.foe_move < 3 || game.foe_step >= 3;
    else {
        for (i = 0; i != 8 && *ORIG(game.foe_list + 0x40 + i) != (game.foe_move & 0x7F); ++i)
            ;
        i = i == 8;
    }
    if (i)
        game.foe_forced = reaction();
    game.hit_foe = game.done = (game.force >> 1) + 8;
    game.foe_damage += game.done;
}

static uint8_t no_move(uint8_t move)
{
    return move == 0x03 || move == 0x07 || (move >= 0x0B && move < 0x0F) || move == MOVE_BLOCK || move == 0x13;
}

static void fighter_step(void)
{
    uint8_t move, frame;

    if (game.forced) {
        game.move = game.forced;
        game.step = game.forced = 0;
    }
    if (!(game.move & MOVE_RUNS))
        demo_or_keys();
    for (;;) {
        move = game.move & 0x1F;
        game.move |= MOVE_RUNS;
        frame = no_move(move) ? 0xFF : *ORIG(ORIG16(r.move_frames + move * 2) + (int8_t)game.step);
        if (frame == 0xFF && !no_move(move)) {
            if (game.move == (MOVE_DIE | MOVE_RUNS)) {
                game.lost = 1;
                return;
            }
            if (!game.falls && game.first == 1)
                game.first = 0;
        }
        if (frame != 0xFF && move > MOVE_BACK)
            break;
        if (!game.falls) {      /* a move ends, or he walks: this is when he can die */
            if (frame != 0xFF)
                break;
            fighter_rests();
            return;
        }
        game.move = game.falls | MOVE_RUNS;
        game.step = 0;
    }
    if (move == MOVE_NONE)
        fighter_rests();
    else if (move <= MOVE_BACK)
        fighter_walks(move == MOVE_AHEAD ? 1 : -1);
    else {
        if (frame != 0xFE) {
            ++game.step;
            if (game.backwards)
                game.step -= 2;
            if (game.step == 1 && !game.first)
                game.first = 1;
            fighter_keeps(frame);
        }
        fighter_acts(move);
    }
    fighter_hits();
}

/* ---- The enemy ---- */

static void foe_rests(void)
{
    game.foe_y = r.ground;
    game.foe_frame = (game.foe_frame & MIRROR) | 8;
}

static void foe_goes(int8_t ahead)
{
    game.foe_x += game.foe_frame & MIRROR ? ahead : -ahead;
}

static void foe_walks(int8_t way)
{
    game.foe_step = (game.foe_step + way) & 7;
    game.foe_frame = (game.foe_frame & MIRROR) | game.foe_step;
    foe_goes(way);
}

static void foe_jumps(uint16_t heights, int8_t ahead)
{
    game.foe_y = *ORIG(heights + (uint8_t)(game.foe_step - 1 + (game.foe_backwards ? 2 : 0)));
    foe_goes(ahead);
}

static void foe_does(uint8_t move);

static void foe_dies(void)
{
    game.gentle = game.clash = 0;
    game.state = ENEMY_NEXT;
    game.force += 4;
    if (game.force >= 64)
        game.force = 64;
    dial_fill(DIAL_FORCE, game.force);
    ++game.kills;
}

static void foe_picture(void)
{
    uint8_t frame = *ORIG(game.foe_frames + (int8_t)game.foe_step), dies;

    ++game.foe_step;
    if (game.foe_backwards)
        game.foe_step -= 2;
    if (frame != 0xFF) {
        game.foe_frame = (game.foe_frame & MIRROR) | frame;
        return;
    }
    dies = game.foe_move == MOVE_DIE || (BRIDGE && game.foe_move == MOVE_FALL);
    if (dies && !game.foe_backwards) {
        foe_dies();
        return;
    }
    game.foe_backwards = game.foe_step = game.foe_move = game.foe_done = 0;
    if (game.foe_falls) {
        foe_does(game.foe_falls);
        return;
    }
    if (game.first == 2)
        game.first = 0;
    foe_rests();
}

static void foe_begins(void)
{
    if (!game.first)
        game.first = 2;
    game.foe_frames = ORIG16(game.foe_list + game.foe_move * 2);
    foe_picture();
}

/* From the last picture of some blows he can go on with another one. */
static void blow_goes_on(uint8_t a, uint8_t b, uint8_t c)
{
    uint8_t n = 3, v;

    if (game.foe_step != 8)
        return;
    do {
        v = dice() & 0x1F;
        if (v == a || v == b || v == c) {
            game.foe_move = v;
            game.foe_done = 0;
            game.foe_step = 2;
            foe_begins();
            return;
        }
    } while (--n);
}

/* The player's block with the third picture of this blow: it runs back. */
static uint8_t blow_blocked(void)
{
    if (game.foe_step != 3 || (game.frame & 0x7F) != MOVE_BLOCK)
        return 0;
    --game.foe_step;
    game.foe_backwards = MOVE_BLOCK;
    return MOVE_BLOCK;
}

static void bridge_foe_acts(void)
{
    switch (game.foe_move) {
    case 0x0A:
        game.hits = 0xB14B;
        if (game.type != TYPE_BALL && blow_blocked())
            game.hit_player = MOVE_BLOCK;
        break;
    case 0x0D:                  /* he turns, hits what is behind him, and turns back */
        game.hits = 0xB14B;
        if (game.foe_step == 3 || game.foe_step == 4)
            game.foe_frame ^= MIRROR;
        break;
    case 0x0E:
        if (game.foe_step < 9)
            foe_goes(-2);
        break;
    case MOVE_DIE:
        if (game.type != TYPE_BONES && game.foe_step == 4)
            game.foe_splash = game.gentle = 0x80;
        foe_jumps(r.drop, 0);
        break;
    case 0x11:
        game.hits = 0xB14B;
        blow_goes_on(0x1A, 0x16, 0x11);
        break;
    case 0x15:
        game.hits = 0xB156;
        break;
    case 0x16:
        game.hits = 0xB156;
        blow_goes_on(0x1A, 0x16, 0x11);
        break;
    case 0x19:
        game.hits = 0xB13B;
        break;
    case 0x1A:
        game.hits = 0xB13B;
        blow_goes_on(0x1A, 0x16, 0x11);
        break;
    case 0x1B: case 0x1C:
        game.foe_y = 0x1E;
        foe_goes(2);
        break;
    case 0x1D:
        game.foe_y = 0x1E;
        foe_goes(-2);
        break;
    }
}

static void temple_foe_acts(void)
{
    switch (game.foe_move) {
    case 0x05: case 0x0E: case 0x11:
        game.hits = 0xB3B4;
        break;
    case 0x06: case 0x15: case 0x16:
        game.hits = 0xB3BF;
        break;
    case 0x0A:
        game.hits = 0xB3BF;
        blow_goes_on(0x0A, 0x0B, 0x0C);
        break;
    case 0x0B:
        game.hits = 0xB3B4;
        blow_goes_on(0x0A, 0x0B, 0x0C);
        break;
    case 0x0C:
        game.hits = 0xB3A4;
        blow_goes_on(0x0A, 0x0B, 0x0C);
        break;
    case 0x0D: case 0x19:
        game.hits = 0xB3A4;
        break;
    case 0x1A:
        game.hits = 0xB3B4;
        if (blow_blocked())
            game.clash = MOVE_BLOCK;
        break;
    case 0x1B: case 0x1C:
        foe_goes(2);
        break;
    case 0x1D:
        foe_goes(-2);
        break;
    }
}

static void foe_acts(void)
{
    switch (game.foe_move) {
    case MOVE_NONE:
        foe_rests();
        return;
    case MOVE_AHEAD:
        foe_walks(1);
        return;
    case MOVE_BACK:
        foe_walks(-1);
        return;
    case MOVE_TURN:
        if (game.foe_step == 3)
            game.foe_frame ^= MIRROR;
        return;
    case 0x08:
        foe_jumps(r.jump, 0);
        return;
    case MOVE_FLIP:
        foe_jumps(r.jump, -2);
        return;
    case MOVE_FLIP_BACK:
        foe_jumps(r.jump, 2);
        return;
    }
    if (BRIDGE)
        bridge_foe_acts();
    else
        temple_foe_acts();
}

static void foe_hits(void)
{
    uint8_t frame;

    if (game.falls || (BRIDGE && game.forced) || (!BRIDGE && game.foe_done))
        return;
    if (game.distance >= r.walks || (game.side < 0) == ((game.foe_frame & MIRROR) != 0))
        return;
    frame = *ORIG(game.foe_list + 0x48 + game.foe_move);
    if (!frame || (game.foe_frame & FRAME) != frame || game.y != r.ground || game.foe_done)
        return;
    if (meets(game.move & 0x7F, game.frame & FRAME))
        return;
    game.forced = game.hit_player = game.foe_done = reaction() | MOVE_RUNS;
    game.damage = (game.foe_force >> 2) + 8;
}

static void foe_does(uint8_t move)
{
    game.foe_move = move;
    if (move <= MOVE_BACK) {
        foe_acts();
        foe_hits();
        return;
    }
    game.foe_y = r.ground;
    game.foe_step = game.foe_forced = 0;
    foe_begins();
}

static uint8_t foe_thinks(void)
{
    game.near = 0;
    if (!BRIDGE && (game.foe_x & 0x80))
        return MOVE_AHEAD;
    if ((game.side < 0) == ((game.foe_frame & MIRROR) != 0))
        return MOVE_TURN;
    if (game.distance >= r.walks)
        return MOVE_AHEAD;
    if (game.distance < r.flips)
        return (game.foe_frame ^ game.frame) & MIRROR ? MOVE_FLIP : MOVE_FLIP_BACK;
    game.near = game.distance;
    if (game.foe_force >= 0x18 && game.move == (0x0A | MOVE_RUNS))
        return MOVE_DUCK;
    if (game.foe_force < 0x10 && game.first == 1)
        return *ORIG(r.few_moves + (dice() & 3));
    return *ORIG(game.foe_list + 0x40 + (dice() & 7));
}

static void foe_fights(void)
{
    game.side = (int8_t)(uint8_t)(game.x - game.foe_x);
    game.distance = game.side < 0 ? -game.side : game.side;
    if (game.foe_forced)
        foe_does(game.foe_forced);
    else if (game.foe_move < 3)
        foe_does(foe_thinks());
    else {
        foe_picture();
        if (game.foe_move)
            foe_acts();
        foe_hits();
    }
}

static void foe_place(void)
{
    uint8_t left = game.frame & MIRROR;

    if (BRIDGE)
        game.foe_x = left ? 0x88 : 0x02;
    else
        game.foe_x = left ? 0x98 : 0xE8;
    game.foe_frame = left ? 0 : MIRROR;
    game.foe_y = r.ground;
}

/* The bones come together on the bridge: dust, then the skeleton's end, backwards. */
static void bones_rise(void)
{
    uint8_t n;

    if (!game.sub) {
        game.foe_x = river_place();
        game.foe_step = 0;
        game.sub = 1;
        player_put();
        return;
    }
    if (game.sub == 2) {
        player_put();
        game.foe_backwards = game.foe_step = 5;
        game.state = ENEMY_FIGHTS;
        game.foe_move = MOVE_DIE;
        foe_begins();
        foe_put();
        return;
    }
    n = game.foe_step;
    game.foe_step = (n + 1) & 7;
    game.foe_frame = (game.foe_frame & MIRROR) | n;
    if (n == 7)
        game.sub = 2;
    game.type = TYPE_RIVER;
    game.foe_y = 0x78;
    foe_put();
    game.type = TYPE_BONES;
    game.foe_frame = 0x24;
    game.foe_y = 0x48;
    foe_put();
    player_put();
}

static void foe_falls(void)
{
    if (BRIDGE)
        game.foe_falls = game.foe_x >= 0x20 && game.foe_x < 0x5C ? MOVE_DIE : MOVE_FALL;
    else
        game.foe_falls = game.clash = MOVE_DIE;
}

static void foe_step(void)
{
    if (game.state == ENEMY_NEXT) {
        if (game.demo)
            game.demo_left = 100;
        foe_read(5, r.lists);
        game.sub = game.foe_damage = game.foe_move = game.foe_falls = game.foe_forced = game.near = 0;
        dial_fill(DIAL_FOE_ENDURANCE, game.foe_endurance);
        dial_fill(DIAL_FOE_FORCE, game.foe_force);
        player_put();
        return;
    }
    if (game.state != ENEMY_FIGHTS) {
        if (game.delay != 1) {
            --game.delay;
            player_put();
        } else if (BRIDGE && game.state == 2)
            bones_rise();
        else {
            foe_place();
            game.state = ENEMY_FIGHTS;
            player_put();
        }
        return;
    }
    foe_fights();
    if (game.first)
        game.first_last = game.first;
    /* Who struck first is in front. */
    if (game.first_last == 2)
        player_put();
    foe_put();
    if (game.first_last != 2)
        player_put();
    if (game.demo && !--game.demo_left)
        foe_falls();
}

void duel_pass(void)
{
    uint8_t dials = 0;

    game.back += game.pan;      /* the background is a pass behind the rest */
    fighter_step();
    if (BRIDGE)
        river_step();
    else
        temple_step();
    foe_step();
    if (!BRIDGE)
        temple_front();
    if (!game.falls)
        dials = dials_player();
    if (dials == DIAL_OUT)
        game.falls = MOVE_DIE | MOVE_RUNS;
    if (dials != DIAL_FULL && !game.foe_falls && dials_foe())
        foe_falls();
}
