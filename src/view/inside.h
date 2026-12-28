/* What the files of bank view share. */
#ifndef VIEW_INSIDE_H
#define VIEW_INSIDE_H

#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "game/game.h"

/* What is behind the texts. */
#define BEHIND_MENU   0
extern uint8_t behind;          /* BEHIND_MENU, PAGE_COURT or PAGE_END */

/* The colours of the letters, one for each row, and of their shadow. */
#define INK_DARK      0
#define INK_SERVER    1
#define INK_MESSAGE   2
#define INK_MENU      3
#define INK_CHOSEN    4
#define INK_END       5

/* The original's texts are strings that end with 0. A 1 in place of the 0
 * says that another column, row and text come next. */
uint8_t orig_byte(uint16_t at);
uint16_t orig_word(uint16_t at);
void put_letter(uint8_t column, uint8_t row, uint8_t letter, uint8_t ink);
uint8_t put_string(uint8_t column, uint8_t row, uint16_t text, uint8_t ink);
void put_text(uint16_t text, uint8_t ink);
void put_name(uint8_t column, uint8_t row, uint8_t side, uint8_t ink);
void clear_row(uint8_t row);
/* The original's small letters. x is the right edge of the first one. */
uint16_t put_small(uint8_t x, uint8_t y, uint16_t text, uint8_t colour);
void put_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour);

void screen_fill(void);         /* what is behind the texts, on all of it */
void colours_load(uint8_t palette, uint8_t first, const uint8_t *from, uint8_t count);
void colours_court(void);
void colours_end(void);
extern uint8_t end_colours[END_COLOURS];
extern uint8_t court_colours[512];

extern uint8_t names[2][10];    /* the length, 8 letters and 0 */

#endif
