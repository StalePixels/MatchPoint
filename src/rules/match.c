/* A match from its first serve to its end. */
#include "inside.h"

/* The original has these in its code. */
#define SWING_TIMES  0x9B9F     /* a word for each level */

void match_start(uint8_t level, uint8_t mode, uint8_t sets)
{
    uint8_t end, *at = (uint8_t *)&g, demo = g.demo, turn = g.turn;
    uint16_t n;
    player_t *p;

    for (n = sizeof g; n; --n)
        *at++ = 0;
    g.demo = demo;
    g.turn = turn;
    g.level = level;
    g.mode = mode;
    g.to_win = sets;
    g.flags = F_RALLY | F_COUNTS;
    g.crowd = 1;
    g.clearance = 0x14;
    g.end_of[1] = 1;
    g.serve_keys = 1;
    g.court = 2;
    g.cpu_step = level ? 2 : 4;
    g.swing_time = T8(SWING_TIMES + level * 2);
    for (end = 0; end != 2; ++end) {
        p = &g.p[end];
        p->swing = g.swing_time;
        p->step = g.cpu_step;
        p->pause = 2;
        p->legs = end ? LEGS_LEFT : LEGS_RIGHT;
        p->body = end ? 0xB15A : 0xB166;
        g.boy[end].x = end ? 0x0E : 0x16;
        g.boy[end].y = end ? 0x6C : 0x53;
        g.boy[end].pose = BOY_WAITS;
    }
    g.p[0].x = 0x80;
    g.p[0].y = 0x94;
    g.p[1].x = 0x6E;
    g.p[1].y = 0x23;
}

static uint8_t is_human(uint8_t side)
{
    return g.mode > side;
}

/* Side 1 first, then side 0, then the ball. */
static void pass(void)
{
    uint8_t side = 2;

    do {
        --side;
        if (is_human(side))
            player_human(g.end_of[side], side + 1);
        else
            computer_play(g.end_of[side]);
    } while (side);
    ball_step();
    if (g.level == 2 || (g.level && g.flags & F_FAST))
        ball_step();
}

uint8_t match_play(void)
{
    do {
        if (g.mode != MODE_SHOW)
            /* A fault of the original: of player 2 it looks at the wrong key. */
            while (keys_of(1) & KEY_FIRE || keys_of(2) & KEY_LEFT)
                next_frame();
        if (serve())
            return MATCH_LEFT;
        say_nothing();
        while (g.flags & F_RALLY) {
            pass();
            if (g.demo ? any_key() : stop_key())
                return MATCH_LEFT;
            g.turn ^= 1;
            next_frame();
            player_show(g.turn);
            g.crowd = g.y < 0x6D;
        }
        g.ball_on = 0;
        point_done();
    } while (!(g.flags & F_OVER));
    return MATCH_OVER;
}
