#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The rules of the three events. They change `game` and never the screen. docs/map.md has
 * where each number comes from.
 *
 * A place is in units of 2 pixels across and 1 pixel down. The top bit of a picture's
 * number mirrors it: then it looks to the right. */

#define MIRROR 0x80
#define FRAME  0x3F

#define EVENT_DESERT 1          /* unarmed combat */
#define EVENT_BRIDGE 2          /* pole fighting */
#define EVENT_TEMPLE 3          /* sword fighting */

/* Moves with a meaning in the rules. The others are rows of the original's tables only. */
#define MOVE_NONE   0x00
#define MOVE_AHEAD  0x01
#define MOVE_BACK   0x02
#define MOVE_TURN   0x07        /* of an enemy */
#define MOVE_DUCK   0x09
#define MOVE_DIE    0x0F
#define MOVE_BLOCK  0x10
#define MOVE_FLIP   0x14
#define MOVE_FALL   0x17
#define MOVE_FLIP_BACK 0x18
#define MOVE_LOW    0x1A        /* event 1: the only blow that reaches behind */
#define MOVE_THROWN 0x1D
#define MOVE_STAYS  0x1F        /* a reaction that is the same from both sides */
#define MOVE_RUNS   0x80        /* the player's move goes on until its last picture */

/* What enemy_state says. */
#define ENEMY_NEXT   0          /* the next one comes */
#define ENEMY_FIGHTS 0xFF

typedef struct {
    uint8_t event;
    uint8_t demo;               /* not 0: the original's script plays */
    uint8_t sticks;             /* 0: joystick. Else the keyboard */
    uint8_t result;             /* RESULT_ */
    uint8_t endurance, force;   /* the player's, 0 to 64 */
    uint8_t kills;
    uint8_t seed;               /* events 2 and 3 mix it with the R register */

    /* the player */
    uint8_t x, y;
    uint8_t move, step, frame, last_frame;
    uint8_t walk;
    uint8_t backwards;          /* two blows met: the move runs back to its start */
    uint8_t forced;             /* the move that a blow gives him */
    uint8_t falls;              /* not 0: he dies, with this move */
    uint8_t lost;
    uint8_t done;               /* this move has hit already */
    uint8_t damage;             /* endurance that the panel still takes away */
    uint8_t splash;
    uint8_t demo_move, demo_time, demo_left;
    uint16_t demo_at;

    /* the enemy */
    uint8_t type, state, delay, sub, ambush;
    uint8_t foe_endurance, foe_force;
    uint16_t foe_at;            /* event 1: his place in the desert */
    uint8_t foe_x, foe_y;
    uint8_t foe_move, foe_step, foe_frame;
    uint8_t foe_backwards, foe_forced, foe_falls, foe_done, foe_damage, foe_splash;
    uint16_t foe_frames;        /* the original's list of the pictures of his move */
    uint16_t foe_list;          /* the original's tables of his type */
    uint16_t spawn_at;
    uint8_t near;               /* not 0: he is where blows count */
    uint8_t distance;           /* events 2 and 3 */
    int8_t side;
    uint8_t first, first_last;  /* who struck first: 1 the player, 2 the enemy */
    uint16_t hits;              /* the original's list of what a blow meets */

    /* what shows and sounds */
    uint8_t gentle;             /* not 0: a soft noise goes with each picture */
    uint8_t clash;              /* event 3: the noise of two blades */
    uint8_t hit_foe, hit_player;
    uint8_t tone;               /* a tone for the panel. 0xFF: none */

    /* event 1 */
    uint16_t plane[3];          /* the place of each plane: far, middle, near */
    int8_t speed;
    uint8_t half;               /* the far plane's odd pixels */
    int8_t way;                 /* the last way of the walk */
    uint8_t rise;               /* how high the player jumps: the desert sinks */
    uint8_t shake, shake_next;
    uint8_t emerge;             /* an enemy comes from behind a thing: 0 no, 4 waits, 2, 3 */
    uint8_t emerge_base, emerge_left;
    uint8_t set;                /* which list of what a blow meets */
    uint8_t type_kept;

    /* event 3 */
    int8_t pan;                 /* the background moves one pixel: 1 right, -1 left */
    int8_t pan_y;
    uint8_t pan_left;
    uint16_t pan_at;
    uint8_t view_x, view_y;
    uint8_t back;               /* how far the background has moved to the right, in pixels */
    uint8_t bird;               /* the number of the thing that is the bird, plus 1 */
} game_t;

#define RESULT_GOES 0xFE
#define RESULT_LOST 0
#define RESULT_LEFT 1
#define RESULT_DEMO 3           /* the demonstration is over */
#define RESULT_WON  0xFF

extern game_t game;

/* A thing of the scenery that moves. Event 2 has 4, event 3 has 3. */
typedef struct {
    uint8_t state;              /* bit 7: there. The rest is the picture */
    uint8_t x, y, kind;
    uint8_t base;               /* added to the picture */
    uint8_t mask;               /* how many pictures there are */
    uint8_t phase;
    uint8_t turn;
} thing_t;
#define THINGS 4
extern thing_t things[THINGS];
#define DESERT_THINGS 80
#define DESERT_AT 0xFAE0        /* event 1: the original's list, x, x, picture, y, picture */
extern uint8_t *desert;         /* a copy of it. Whoever calls rules_start fills it before */

/* The sets of pictures. */
#define SET_PLAYER 0
#define SET_FOE2   1            /* the enemies' types 2 to 9 */
#define SET_FOE3   2
#define SET_THING  9            /* the scenery */
#define SET_LIVE   10           /* event 1: scenery that moves. Event 2: the splash. Event 3: the bird */
#define SET_FRONT  11           /* event 3: the walls */

/* A byte of the original between 0xA000 and 0xBFFF, where all tables of an event are. */
#ifdef HOST
extern const uint8_t *orig_mem;
#define ORIG(a) (orig_mem + (uint16_t)(a))
#else
#include "game/game.h"
#define ORIG(a) ((const uint8_t *)(WINDOW_ORIG + ((uint16_t)(a) & 0x1FFF)))
#endif
#define ORIG16(a) ((uint16_t)(*ORIG(a) | (uint16_t)*ORIG((a) + 1) << 8))

/* Before the first pass. endurance, force and sticks are set by whoever calls. */
void rules_start(uint8_t event, uint8_t demo);
/* One pass. Then game.result says if the event goes on. */
void rules_pass(void);

/* ---- What the rules need from outside ---- */

/* The picture `frame` of `set` with its left edge at x, in pixels, and its top at y. The
 * later ones are in front. `who` stays the same for the same thing in every pass. */
void put(uint8_t set, uint8_t frame, int16_t x, uint8_t y, uint8_t who);
#define WHO_PLAYER 0
#define WHO_FOE    1
#define WHO_FOE_2  2
#define WHO_SPLASH 3
#define WHO_THING  4            /* and later */
#ifdef HOST
uint8_t rules_r(void);          /* the R register */
#else
uint8_t rules_r(void) __z88dk_fastcall __preserves_regs(b,c,d,e,h,iyl,iyh);
#endif
uint8_t keys_row(uint8_t row);  /* the keys that are down, bit 0 the outer one. row is 0 for 0xFEFE to 7 */
uint8_t keys_stick(void);       /* right 1, left 2, down 4, up 8, button 16 */
#define DIAL_FOE_ENDURANCE 0
#define DIAL_ENDURANCE     1
#define DIAL_FOE_FORCE     2
#define DIAL_FORCE         3
void dial_fill(uint8_t dial, uint8_t value);    /* all of it goes on again, up to the value */
void dial_drop(uint8_t dial, uint8_t value);    /* the light `value` goes out */

#endif
