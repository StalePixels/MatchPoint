/* What the files of the rules share. */
#ifndef RULES_INSIDE_H
#define RULES_INSIDE_H

#include "rules.h"

#define T8(a)     (orig_tables[(a) - TABLES_AT])
#define T16(a)    ((uint16_t)(T8(a) | (uint16_t)T8((a) + 1) << 8))
/* A byte for each end, one after the other. A word is two of those. */
#define END8(ofs, end)   (orig_ends[(uint8_t)((ofs) + (end))])
#define END16(ofs, end)  ((uint16_t)(END8(ofs, end) | (uint16_t)END8((ofs) + 2, end) << 8))
/* The four serves: the court, 0 or 2, plus the server's end. */
#define SERVE8(ofs, n)   (orig_ends[(uint8_t)(0x5E + (ofs) + (n))])

/* the lists of leg pictures: five to the right, five to the left */
#define LEGS_RIGHT  0x9A7F
#define LEGS_LEFT   0x9A85
#define LEGS_END    0xFF

#define NET_Y       0x6E
#define NET_LINE    0x6C

uint8_t rnd(void);

/* move.c */
void player_show(uint8_t end);
void keys_read(uint8_t who);
void player_move(uint8_t end);
void player_sway(uint8_t end);      /* before a serve: only to the sides */
void player_human(uint8_t end, uint8_t who);
void player_receive(uint8_t end, uint8_t who);
void swing_start(uint8_t end);
void swing_tick(uint8_t end);
void walk_to(uint8_t place);

/* shot.c */
void human_hit(uint8_t end);
uint8_t court_part(uint8_t end, uint8_t x, uint8_t y);
void shot(uint8_t end, uint16_t choice);
void ball_aim(void);

/* ball.c */
void ball_step(void);
uint8_t ball_height_next(void);
int16_t divide(uint32_t n, uint16_t by);

/* computer.c */
void computer_play(uint8_t end);
void computer_way(uint8_t end);
void computer_walk(uint8_t end);

/* serve.c */
uint8_t serve(void);

/* score.c */
void point_done(void);

#endif
