#ifndef INSIDE_H
#define INSIDE_H

#include "rules/rules.h"

/* common.c */
uint8_t dice(void);             /* a random number of 0 to 255 */
uint8_t player_asks(void);      /* the move of the keys, as seen from where he looks */
void demo_or_keys(void);
uint8_t reaction(void);         /* the move that the last blow gives */
uint8_t meets(uint8_t move, uint8_t frame);     /* game.hits has this move with this picture */
#define DIAL_OUT  1             /* the inner force is gone */
#define DIAL_FULL 2             /* the player's endurance starts again. A fault of the original: the
                                 * enemy's dials then stand still for a pass */
uint8_t dials_player(void);
uint8_t dials_foe(void);
void foe_read(uint8_t size, uint16_t lists);    /* the next enemy, and the original's tables of him */

/* desert.c */
void desert_start(void);
void desert_pass(void);

/* duel.c */
void duel_start(void);
void duel_pass(void);
void foe_put(void);
void player_put(void);

/* scenery.c */
void river_step(void);
uint8_t river_place(void);      /* a random x on the river */
void temple_start(void);
void temple_step(void);
void temple_front(void);

#endif
