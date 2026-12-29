#ifndef VIEW_INSIDE_H
#define VIEW_INSIDE_H

/* Between the files of bank view. */
#include <stdint.h>
#include "game/game.h"

/* load.c */
void *load_first(void);         /* 0, or not 0 when the card fails */
void *load_event(void);         /* event_ask */

/* draw.c. They use MMU2 and MMU3, and put them back. */
void view_colours(void);        /* the event's colours */
void view_clear(void);          /* the inside of the frame is black */
void view_line(uint8_t row);    /* a line of the scene, 8 pixels high */
/* A text of the first program. pick 1: the line is chosen, dark on light. Another value but 0
 * takes the place of the first character. */
void view_text(uint8_t row, uint8_t column, uint16_t at, uint8_t pick);

/* notes.c */
void notes_first(void);
void tune(uint16_t from);       /* the original's notes at this address of the event */

#endif
