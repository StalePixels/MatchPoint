/* What the parts of the program share: the page plan, and what is in main
 * memory for the banks to call. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "spooge.h"
#include "rules/rules.h"

/* --- pages ------------------------------------------------------------------
 *
 * 32, 33     bank rules (16)
 * 34, 35     bank view (17)
 * 48 to 53   the original's main block             gfx/pictures.json
 * 54 to 60   the court, and the other crowd        gfx/pictures.json
 * 61 to 65   the pictures of the people            gfx/pictures.json
 * 66 to 68   their tiles, 128 bytes each
 * 69 to 74   the picture for a match won
 */
#define VIEW_BANK    17
#define PAGE_COURT   54
#define PAGE_CROWD   60
#define PAGE_TILES   66
#define PAGE_END     69

/* data/end.bin, in front of SPO/OGE's data in the NEX */
#define END_COLOURS  512
#define END_SIZE     (END_COLOURS + 49152UL)

/* Two places where any page can be seen. The first one hides the variables of
 * NextZXOS, so a read of the card needs page 10 back. */
#define WINDOW_A     0x4000
#define WINDOW_B     0x6000
#define see_a(page)  ZXN_WRITE_MMU2(page)
#define see_b(page)  ZXN_WRITE_MMU3(page)
#define see_none()   do { ZXN_WRITE_MMU2(10); ZXN_WRITE_MMU3(11); } while (0)

/* --- the people ------------------------------------------------------------*/

/* Shapes have the order of the pictures from PIC_BODY_LOW_LEFT on. */
#define SHAPE(pic)   ((uint8_t)((pic) - PIC_BODY_LOW_LEFT))
#define SHAPES       (PIC_BALL_SHADOW + 1 - PIC_BODY_LOW_LEFT)
#define NO_SHAPE     0xFF
#define NET_TILES    13

typedef struct {
    uint8_t tile;               /* the first one in pattern memory */
    uint8_t across, down;       /* tiles */
    int8_t dx;                  /* from the original's place to the first tile */
    uint8_t dy;
    uint8_t height;             /* rows of the original's picture */
} shape_t;

extern shape_t shapes[SHAPES];
extern uint8_t net_tile;        /* where its tiles start */
extern uint8_t scene_tiles;     /* and those of the end of a match: of the list
                                   in use, the lost one or the won one */
extern uint8_t scene_lose, scene_win;   /* how many tiles each has */
extern uint8_t crowd_now;       /* the crowd that Layer 2 has, as g.crowd */
extern uint8_t people_on;       /* 0: no sprites */

/* One picture in place of the near player, for the end of a match. */
extern uint8_t scene_shape, scene_x, scene_y;

/* 512 bytes in main memory for what a call cannot take from a bank. */
extern uint8_t table_scratch[512];

extern uint8_t frame_60;        /* the display has 60 frames a second */

void machine_first(void);
void layer_show(uint8_t on);     /* Layer 2 */
void tiles_send(uint8_t to, uint8_t from, uint8_t count);

/* --- keys ------------------------------------------------------------------*/

/* A port and a mask for each: left, right, down, up and fire of player 1, then
 * of player 2. */
extern uint8_t key_table[20];
extern uint8_t joystick;        /* player 1 has the joystick */
/* The halt key and the abort key. With no abort key, T with H aborts. */
extern uint8_t halt_key[2], abort_key[2];

uint8_t key_code(void);         /* the letter of the key that is down, or 0 */
uint8_t key_wait(uint16_t frames);  /* a new key, or 0; with 0 it waits for ever */

/* --- bank rules ------------------------------------------------------------*/

void *rules_start(void);
void *rules_play(void);         /* returns MATCH_* */

/* --- bank view -------------------------------------------------------------*/

/* The choices of the four menus, as the original numbers them. */
extern uint8_t choice[4];
#define CHOICE_LEVEL  0
#define CHOICE_MODE   1
#define CHOICE_SETS   2
#define CHOICE_KEYS   3

void *load_all(void);           /* returns SPO_* */
void *menu_run(void);           /* returns 1 when nobody touches a key: the demonstration */
void *names_ask(void);
void *court_show(void);
void *after_match(void);        /* returns 1 for the next stage */
void *view_say(void *text);
void *view_say_side(void *text);
void *view_say_nothing(void);
void *view_board(void);
void *view_set_done(void);
extern uint8_t view_side;       /* of view_say_side */
extern uint8_t view_server;     /* the side with the light on the board */

#endif
