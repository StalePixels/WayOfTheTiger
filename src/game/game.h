#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#include "mem/mem.h"
#include "spooge.h"
#include "game/sizes.h"

/* The pages of the game. docs/memory.md of SPO/OGE has the pages below 48. */
#define BANK_RULES   16         /* pages 32 and 33: src/rules */
#define BANK_VIEW    17         /* pages 34 and 35: src/view */
#define PAGE_MASTER  30         /* the texts of the original's first program: 0x5BF4 on, and at MASTER_2 0xBB3E on */
#define MASTER_2     1024
#define PAGE_ORIG    48         /* 48 to 52: the event's memory from 0x6000 on */
#define PAGE_SCENE   54         /* 54 to 57: 256x128, one byte for each pixel */
#define PAGE_TILES   58         /* 58 to 74: 64 tiles of 128 bytes in each */
#define PAGE_PICS    75         /* the pictures and the sets, as tools/pack_game.py has them */
#define PAGE_COLOURS 76
#define PAGE_STRIP   78         /* 78 to 83: lines of the scene that move, each one twice, 512 bytes */

/* data/game.bin */
#define SCENE_SIZE   32768UL
#define TILE_SIZE    128
#define PICS_SIZE    8192UL
#define PIC_SIZE     32
#define PICS_SETS    8064       /* in PAGE_PICS: 12 pairs, a set's first picture and its number */
#define PICS_COUNTS  (PICS_SETS + 24)   /* 12 bytes: how many pictures a set has */
#define SCENE_COLOURS 160
#define SPRITE_COLOURS_AT (2 * SCENE_COLOURS)
#define COLOURS_SIZE (SPRITE_COLOURS_AT + 512)
#define COMMON_AT    1024       /* in PAGE_COLOURS: the common colours, the end of game.bin */
#define COMMON_SIZE  128
#define EVENT_SIZE(tiles) (SCENE_SIZE + (uint32_t)(tiles) * TILE_SIZE + PICS_SIZE + COLOURS_SIZE)
#define GAME_SIZE    (EVENT_SIZE(TILES_1) + EVENT_SIZE(TILES_2) + EVENT_SIZE(TILES_3) + COMMON_SIZE)

typedef struct {
    uint16_t first;             /* the number of its first tile */
    uint8_t tiles, colours, cells;
    uint8_t free[3];
    uint8_t at[24];             /* x and y of each tile */
} picture_t;

/* The windows for data. MMU2 and MMU3 are free for whoever puts them back. The rules find
 * the original's page from 0xA000 on in MMU3. */
#define WINDOW2 0x4000
#define WINDOW3 0x6000
#define WINDOW_ORIG WINDOW3
#define PAGE_TABLES (PAGE_ORIG + 2)

#define ROM_FONT 0x3C00         /* the characters of the 48K ROM, 8 bytes each, from code 0 */

/* The part of the screen inside the frame. */
#define LEFT   8
#define WIDTH  240
#define TOP    8
#define BOTTOM 128

/* Of the common colours: tools/art/common.py. */
#define C_FOE_ON   36           /* and 37 off, 38 and 39 for the player */
#define C_TEXT     40           /* 8, one for each line of a letter */
#define C_PICK     48
#define C_PICK_BACK 56
#define C_SCENE    64

/* ---- src/game/machine.c ---- */
#define FIFTIETH 1092           /* a frame of the 48K Spectrum in units of 64 T-states */
extern volatile uint8_t ticks;  /* frames that nothing has waited for */
extern int16_t frame_time;      /* a frame of the display, in the same units */
void frame_isr(void);
void frame_next(void);
uint8_t any_key(void);
void keys_up(void);             /* waits until no key is down */
void dials_open(void);          /* reads where the lights are, from the event */

/* ---- src/game/stage.c ---- */
void stage_first(void);
void stage_open(uint8_t event);
#define STRIP_DESERT 48         /* the first line that moves */
#define STRIP_TEMPLE 32
void stage_close(void);         /* no sprites */
/* The pictures that the rules have put, for the time of a pass. With `ahead` it can run the
 * rules of the next pass before its own end. Then it returns 1. */
uint8_t stage_show(uint8_t ahead);
void stage_still(void);         /* ends every slide */
void time_drop(void);           /* what went by does not count */

/* ---- src/game/sound.c ---- */
void noise(uint8_t n);          /* n bytes of the ROM */
void tone(uint8_t v);           /* a tone that rises. Higher v: longer and lower */

/* What the banks ask each other for: src/game/machine.c. */
extern uint8_t event_ask, demo_ask, sticks_ask;
extern orig_read_t read_ask;    /* a request must be in main memory */

/* ---- Bank view: src/view/inside.h has the rest ---- */
void *master(void);             /* the menu and all events. It never returns */

/* ---- Bank rules ---- */
#define RULES(fn) sp_far16(fn, SP_BANK16(BANK_RULES))
void *rules_open(void);         /* event_ask, demo_ask */
void *rules_next(void);

#endif
