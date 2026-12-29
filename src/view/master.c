/* The original's first program: the menu, and the way from event to event. It never returns. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "inside.h"
#include "rules/rules.h"

/* Its texts. The last letter has bit 7. */
#define TEXT_TITLE   0x5DE9
#define TEXT_WHOLE   0x5DFD
#define TEXT_ONE     0x5E14     /* its number, then the text, and the name comes after it */
#define TEXT_KEYS    0x5E22
#define TEXT_STICK   0x5E35
#define TEXT_READY   0x5E73
#define TEXT_FAILED  0x5E8F
#define TEXT_WON     0x5EAC
#define TEXT_MASTER  0x5EC9
#define TEXT_ANY_KEY 0x5EDE
#define TEXT_LOADING 0xBC2C

#define WAIT_DEMO 31            /* seconds, then an event that is in memory shows itself */

static uint8_t event_now;       /* the event in memory */
/* WORKAROUND(z88dk bank-array-integer-range): an index into an array of a bank warns. So each array here has a
 * pointer, and the code uses that. The plain form is the array alone. */
static const uint16_t names_all[3] = { 0x5DC0, 0x5DCE, 0x5DDB }, tunes_all[3] = { 0x9FE1, 0x9FD7, 0xA17B };
static const uint16_t *names = names_all, *tunes = tunes_all;

/* The card failed after the start-up: the red border says so. */
static void stop(void)
{
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
    for (;;)
        ;
}

static void text(uint8_t row, uint8_t column, uint16_t at)
{
    view_text(row, column, at, 0);
}

static void press_a_key(void)
{
    keys_up();
    while (!any_key())
        frame_next();
}

static void message(uint8_t row, uint8_t column, uint16_t at)
{
    view_clear();
    text(row, column, at);
}

/* Plays an event. The result is one of the rules. */
static uint8_t play(uint8_t event)
{
    uint8_t row, result;

    game.sticks = sticks_ask;
    view_clear();
    if (event == EVENT_BRIDGE)
        view_colours();
    tune(tunes[event - 1]);
    view_colours();
    stage_open(event);
    /* The scene comes line by line, with a noise for each. The bridge comes at once. */
    for (row = 1; row != 16; ++row) {
        view_line(row);
        if (event != EVENT_BRIDGE)
            noise(20);
    }
    dials_open();
    ZXN_WRITE_MMU3(PAGE_TABLES);        /* the rules find it there */
    RULES(rules_open);
    ticks = 0;
    RULES(rules_next);
    for (;;) {
        /* The rules of the next pass can run early, when nothing has to be heard before */
        result = game.result;
        if (result == RESULT_GOES && !game.gentle && !game.clash && !game.shake && game.tone == 0xFF && !game.hit_player && !game.hit_foe &&
            game.move != (MOVE_DIE | MOVE_RUNS)) {
            if (!stage_show(1))
                RULES(rules_next);
            continue;
        }
        stage_show(0);
        if (game.gentle)
            noise(event == EVENT_BRIDGE ? 6 : 2);
        if (game.clash)
            noise(50);
        if (game.shake)
            noise(100);
        if (game.tone != 0xFF) {
            stage_still();
            tone(game.tone);
        }
        if (game.hit_player) {
            stage_still();
            noise(200);
        }
        if (game.hit_foe) {
            stage_still();
            noise(200);
        }
        if (game.move == (MOVE_DIE | MOVE_RUNS))
            noise(100);
        if (result != RESULT_GOES)
            break;
        RULES(rules_next);
    }
    stage_close();
    return result;
}

static void event_load(uint8_t event)
{
    event_ask = event;
    if (event == event_now)
        return;
    event_now = 0;
    intrinsic_di();
    if (load_event())
        stop();
    intrinsic_ei();
    event_now = event;
}

static uint8_t event_play(uint8_t event)
{
    if (event != event_now)
        message(8, 2, TEXT_LOADING);
    event_load(event);
    message(7, 2, TEXT_READY);
    text(9, 9, names[event - 1]);
    press_a_key();
    demo_ask = 0;
    return play(event);
}

static void game_whole(void)
{
    uint8_t event = EVENT_DESERT, r;

    game.force = 64;
    for (;;) {
        r = event_play(event);
        if (r == RESULT_LEFT)
            return;
        if (r == RESULT_LOST) {
            message(8, 1, TEXT_FAILED);
            break;
        }
        if (event == EVENT_TEMPLE) {
            message(7, 2, TEXT_WON);
            break;
        }
        message(7, 6, TEXT_MASTER);
        text(9, 10, names[event - 1]);
        press_a_key();
        ++event;
    }
    press_a_key();
}

static void menu_show(void)
{
    uint8_t n;

    text(1, 6, TEXT_TITLE);
    if (event_now)
        text(3, 9, names[event_now - 1]);
    text(5, 3, TEXT_WHOLE);
    for (n = 0; n != 3; ++n) {
        view_text(7 + 2 * n, 3, TEXT_ONE, '2' + n);     /* the digit of this line */
        text(7 + 2 * n, 16, names[n]);
    }
    view_text(13, 3, TEXT_KEYS, sticks_ask != 0);
    view_text(15, 3, TEXT_STICK, sticks_ask == 0);
}

void *master(void)
{
    uint8_t v, seconds, frames, n;

    if (load_first())
        stop();
    notes_first();
    intrinsic_ei();
    message(8, 9, TEXT_ANY_KEY);
    press_a_key();
    for (;;) {
        view_clear();
again:
        menu_show();
        keys_up();
        for (seconds = frames = 0;;) {
            frame_next();
            game.endurance = 64;
            game.force = 20;
            v = keys_row(3);
            if (v & 1) {
                game_whole();
                break;
            }
            for (n = 1; n != 4; ++n)
                if (v & 1 << n)
                    break;
            if (n != 4) {
                event_play(n);
                break;
            }
            if (v & 0x10) {
                sticks_ask = 0x2F;
                goto again;
            }
            if (keys_row(4) & 0x10) {
                sticks_ask = 0;
                goto again;
            }
            if (++frames == 50) {
                frames = 0;
                if (++seconds == WAIT_DEMO) {
                    seconds = 0;
                    if (event_now) {
                        event_ask = event_now;
                        demo_ask = 1;
                        play(event_now);
                        break;
                    }
                }
            }
        }
    }
}
