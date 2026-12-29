/* What the three events share. */
#include "rules/inside.h"

uint8_t dice(void)
{
    uint16_t v = (uint16_t)game.seed * 254;
    uint8_t low = (uint8_t)v, high = v >> 8;

    game.seed = low - high;
    if (low >= high)
        --game.seed;
    return game.event == EVENT_DESERT ? game.seed : game.seed ^ rules_r();
}

/* The keys as a joystick: Q W E, A D, Z X C, and any key from SPACE to B. The first that is
 * down in this order counts. */
static uint8_t keyboard(void)
{
    static const uint8_t keys[8][3] = {
        { 2, 0x01, 0x0A }, { 2, 0x02, 0x08 }, { 2, 0x04, 0x09 }, { 1, 0x01, 0x02 },
        { 1, 0x04, 0x01 }, { 0, 0x02, 0x06 }, { 0, 0x04, 0x04 }, { 0, 0x08, 0x05 } };
    uint8_t n, v = keys_row(7) & 0x1F ? 0x10 : 0;

    for (n = 0; n != 8; ++n)
        if (keys_row(keys[n][0]) & keys[n][1])
            return v | keys[n][2];
    return v;
}

uint8_t player_asks(void)
{
    uint8_t v = game.sticks ? keyboard() : keys_stick();

    if (game.frame & MIRROR)
        return v;
    return (v & 0xFC) | (v & 1) << 1 | (v >> 1 & 1);
}

void demo_or_keys(void)
{
    if (!game.demo) {
        game.move = player_asks();
        return;
    }
    if (!--game.demo_time) {
        game.move = game.demo_move = *ORIG(game.demo_at) | MOVE_RUNS;
        game.demo_time = *ORIG(game.demo_at + 1);
        game.demo_at += 2;
    } else
        game.move = game.demo_move | MOVE_RUNS;
}

uint8_t reaction(void)
{
    uint8_t v = *ORIG(game.hits);

    if (v != MOVE_STAYS && !((game.foe_frame ^ game.frame) & MIRROR))
        v -= 2;
    return v;
}

/* The list is a reaction, then rows: a move, how many pictures, the pictures. 0xFF ends it. */
uint8_t meets(uint8_t move, uint8_t frame)
{
    const uint8_t *p = ORIG(game.hits + 1);
    uint8_t n;

    while (*p != 0xFF) {
        n = p[1];
        if (*p == move) {
            p += 2;
            do
                if (*p++ == frame)
                    return 1;
            while (--n);
        } else
            p += n + 2;
    }
    return 0;
}

/* A light of endurance goes out in each pass while there is damage. The last of 16 takes
 * a light of inner force too. After the last of all, endurance is full again. */
uint8_t dials_player(void)
{
    if (!game.damage)
        return 0;
    --game.damage;
    if (!game.endurance--) {
        game.endurance = 64;
        dial_fill(DIAL_ENDURANCE, 64);
        return DIAL_FULL;
    }
    dial_drop(DIAL_ENDURANCE, game.endurance);
    if (!(game.endurance & 3))
        game.tone = 0;
    if (game.endurance & 15)
        return 0;
    if (!--game.force)
        return DIAL_OUT;
    dial_drop(DIAL_FORCE, game.force);
    return 0;
}

uint8_t dials_foe(void)
{
    if (!game.foe_damage)
        return 0;
    --game.foe_damage;
    if (!game.foe_endurance--) {
        game.foe_endurance = 64;
        dial_fill(DIAL_FOE_ENDURANCE, 64);
        return 0;
    }
    dial_drop(DIAL_FOE_ENDURANCE, game.foe_endurance);
    if (!(game.foe_endurance & 15)) {
        if (!--game.foe_force)
            return DIAL_OUT;
        dial_drop(DIAL_FOE_FORCE, game.foe_force);
    }
    if (!(game.foe_endurance & 3))
        game.tone = 2;
    return 0;
}

void foe_read(uint8_t size, uint16_t lists)
{
    const uint8_t *p = ORIG(game.spawn_at);

    game.spawn_at += size;
    game.foe_force = p[0];
    game.foe_endurance = p[1];
    p += 2;
    if (size == 6)
        game.ambush = *p++;
    game.state = p[0];
    game.type = p[1];
    game.delay = p[2];
    game.foe_list = ORIG16(lists + (game.type - 1) * 2);
}

void rules_start(uint8_t event, uint8_t demo)
{
    uint8_t *p = (uint8_t *)&game, sticks = game.sticks, endurance = game.endurance, force = game.force;
    uint16_t n;

    for (n = 0; n != sizeof game; ++n)
        p[n] = 0;
    game.event = event;
    game.demo = demo;
    game.sticks = sticks;
    game.endurance = endurance;
    game.force = force;
    game.result = RESULT_GOES;
    game.tone = 0xFF;
    game.demo_time = 1;
    dial_fill(DIAL_ENDURANCE, endurance);
    dial_fill(DIAL_FORCE, force);
    if (event == EVENT_DESERT)
        desert_start();
    else
        duel_start();
}

void rules_pass(void)
{
    uint8_t demo_kills = 4;

    game.hit_foe = game.hit_player = game.clash = 0;
    game.tone = 0xFF;
    if (game.event == EVENT_DESERT)
        desert_pass();
    else {
        duel_pass();
        demo_kills = 3;
    }
    if (game.lost)
        game.result = RESULT_LOST;
    else if (game.kills == (game.event == EVENT_DESERT ? 8 : 4))
        game.result = RESULT_WON;
    else if (game.demo && game.kills == demo_kills)
        game.result = RESULT_DEMO;
    else if ((keys_row(7) & 1) && (keys_row(0) & 1))
        game.result = RESULT_LEFT;
}
