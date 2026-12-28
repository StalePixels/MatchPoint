/* The rules of the match. They change `g` and never the screen. docs/map.md
 * has the original that they follow, with its numbers and its faults.
 *
 * An "end" is a half of the court: 0 near, 1 far. A "side" is a name on the
 * scoreboard: 0 the top one, the first human player, and 1 the other. The sides
 * change ends. Coordinates are those of the 256 x 192 screen. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define RULES_BANK 16

/* flags of a player */
#define P_DONE    0x01      /* cannot hit the ball now */
#define P_TARGET  0x02      /* the computer knows where to go */
#define P_WAITS   0x04      /* his shot is on its way to the other end */
#define P_SWING   0x08
#define P_RUN     0x10      /* runs with the racket turned to that side */

typedef struct {
    uint8_t flags;
    uint8_t x, y;           /* the left edge and the head */
    uint8_t seen_x, seen_y; /* the place in his last picture */
    uint8_t step;           /* passes until the next step */
    uint8_t swing;          /* passes until the next picture of a swing */
    uint8_t pause;
    uint8_t turn;           /* above 0 while he turns round */
    uint8_t lean;           /* the last step: 0 back, 1 none, 2 to the net */
    uint8_t to_x, to_y;     /* where the computer goes */
    uint8_t now_x, now_y;   /* where it was when it decided */
    uint16_t body, legs;    /* addresses in the original's lists of pictures */
} player_t;

typedef struct {
    uint8_t points, games, sets;
} score_t;

typedef struct {
    uint8_t side;           /* 0 left, 1 right */
    uint8_t x, y;
    uint8_t pose;           /* BOY_* and 0 to 7 */
} boy_t;

#define BOY_RIGHT   0x00    /* runs to the right; the low bits are the picture */
#define BOY_LEFT    0x08
#define BOY_WAITS   0x10    /* on one knee; bit 0 is the side */

/* flags of the match */
#define F_POINT     0x01    /* set point or match point */
#define F_BOUNCED   0x02    /* the ball follows the list of a bounce */
#define F_FAST      0x04
#define F_RALLY     0x08
#define F_COUNTS    0x10    /* a fault now costs the point */
#define F_SERVICE   0x20
#define F_TIE       0x40    /* tie break */
#define F_OVER      0x80

#define MODE_SHOW   0       /* the computer plays itself */
#define MODE_ONE    1
#define MODE_TWO    2

typedef struct {
    uint8_t flags;
    uint8_t mode, level;    /* level: 0 quarter finals to 2 finals */
    uint8_t to_win;         /* sets */
    uint8_t demo;           /* the menu started it, without a player */
    uint8_t end_of[2];      /* the end of each side */
    uint8_t server;         /* its end */
    uint8_t serve_keys;     /* whose keys serve, 1 or 2 */
    uint8_t court;          /* 0 or 2: which court the serve comes from */
    uint8_t hitter;         /* the side of the last shot */
    uint8_t miss;           /* 0, MISS_WILD or MISS_CALLED */
    uint8_t decider;        /* the last set has no tie break */
    uint8_t set_done;       /* a set has just ended */
    uint8_t swing_time, cpu_step;
    uint8_t crowd;          /* 1: it looks at the far end */
    uint8_t turn;           /* whose picture is next */
    uint8_t walking;

    int8_t dx, dy;          /* the wish to move; dy is 1 for up */
    uint8_t fire;

    uint8_t ball_on;
    uint8_t x, y;           /* the ball's place on the ground */
    uint8_t z;              /* its height */
    uint8_t air_y;          /* where it shows: y - z */
    uint8_t from_x, from_y, aim_x, aim_y;
    uint8_t far_x, far_y;   /* the distance of the shot */
    int8_t way_x, way_y;
    uint8_t part;           /* what is left over of a step */
    uint8_t clearance;      /* the height above the net */
    uint8_t start_z;
    uint8_t bounces;        /* left before the point ends */
    int16_t curve, slope;
    uint16_t heights;       /* the next height, in the original's list */
    uint8_t taps;           /* bounces before a serve */

    player_t p[2];          /* by end */
    score_t score[2];       /* by side */
    boy_t boy[2];
} game_t;

#define MISS_WILD    0xFF
#define MISS_CALLED  0xFE

/* All in main memory. */
extern game_t g;
extern uint32_t seed;

/* The original's tables, read from the player's file. orig8 and orig16 take an
 * address of the original, in one of these parts. */
#define ENDS_AT     0x8ED4
#define ENDS_LEN    162
#define TABLES_AT   0x9A7E
#define TABLES_LEN  785
#define BODIES_AT   0xB156
#define BODIES_LEN  46
#define PLACES_AT   0x8E52
#define PLACES_LEN  4
extern uint8_t orig_ends[ENDS_LEN];
extern uint8_t orig_tables[TABLES_LEN];
extern uint8_t orig_bodies[BODIES_LEN];
extern uint8_t orig_places[PLACES_LEN];     /* y and x of the player who waits for a serve */

/* The menu's choice, then the match. */
void match_start(uint8_t level, uint8_t mode, uint8_t sets);
uint8_t match_play(void);

#define MATCH_OVER   0
#define MATCH_LEFT   1      /* the abort key, or a key in the demonstration */

/* --- what the rules need from outside ------------------------------------- */

void next_frame(void);              /* waits for the next fiftieth of a second */
void wait_frames(uint8_t n);
void show(uint8_t end);             /* this player's picture changes now */
void show_boy(uint8_t n);
void click(void);                   /* and one frame of standing still */

#define KEY_LEFT   0x01
#define KEY_RIGHT  0x02
#define KEY_DOWN   0x04
#define KEY_UP     0x08
#define KEY_FIRE   0x10
uint8_t keys_of(uint8_t who);       /* 1 or 2 */
uint8_t any_key(void);
uint8_t stop_key(void);             /* halts for the halt key; 1 for the abort key */

/* Texts, by the address in the original. say_side adds the name of a side. */
void say(uint16_t text);
void say_side(uint16_t text, uint8_t side);
void say_nothing(void);
void show_server(uint8_t side);
void show_points(void);
void show_sets(void);
void show_set_done(void);

#endif
