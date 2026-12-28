/* The computer's player. */
#include "inside.h"

/* The original has these in its code. */
#define HOME_CHANCE  0x9D88     /* for each level: goes home; 3 later: stays */
#define PLACES       0x9D68     /* 8 places for each end */
#define FAST_CHANCE  0x9D65
#define CHOICES      0x9CFD     /* 6 parts, 3 levels, 8 parts of the other */
#define LOB_1        0x9D56
#define LOB_2        0x9D4F
#define REACH_R      0x9D5D
#define REACH_L      0x9D61
#define AHEAD_OF_NET 0x8F28     /* in the table of the ends */

/* Which way to go from now_x, now_y to the target. A pixel to the side is
 * near enough. */
void computer_way(uint8_t end)
{
    player_t *p = &g.p[end];

    g.dy = p->to_y == p->now_y ? 0 : p->to_y < p->now_y ? 1 : -1;
    if ((uint8_t)(p->to_x - 1) == p->now_x || (uint8_t)(p->to_x + 1) == p->now_x || p->to_x == p->now_x)
        g.dx = 0;
    else
        g.dx = p->to_x < p->now_x ? -1 : 1;
}

void computer_walk(uint8_t end)
{
    player_t *p = &g.p[end];

    if (!g.walking && --p->step)
        return;
    p->step = g.cpu_step;
    player_move(end);
}

static void swing_if_near(uint8_t end)
{
    player_t *p = &g.p[end];

    p->flags &= ~P_SWING;
    if (g.x < (uint8_t)(p->now_x + END8(0x56, end)) || g.x > (uint8_t)(p->now_x + END8(0x58, end)))
        return;
    if (g.air_y < (uint8_t)(p->now_y + 3) || g.air_y > (uint8_t)(p->now_y + 0x12))
        return;
    swing_start(end);
}

/* After its own shot: a place that covers the court. */
static void place_choose(uint8_t end)
{
    player_t *p = &g.p[end];
    uint8_t r = rnd(), n, more;

    if (r < T8(HOME_CHANCE + g.level)) {
        p->to_x = END8(0x46, end);
        p->to_y = END8(0x48, end);
        return;
    }
    if (r < T8(HOME_CHANCE + 3 + g.level)) {
        p->to_x = p->now_x;
        p->to_y = p->now_y;
        return;
    }
    if (!g.level) {
        p->to_x = END8(0x46, end);
        p->to_y = p->now_y;
        return;
    }
    if (g.aim_x < 0x80)
        n = g.aim_x >= END8(0x4C, end);
    else
        n = g.aim_x >= END8(0x4A, end) ? 3 : 2;
    if (end ? g.aim_y < END8(0x4E, end) : g.aim_y > END8(0x4E, end))
        more = end ? p->now_y < END8(0x40, end) : p->now_y > END8(0x40, end);
    else
        more = rnd() >> 3 & 1;
    n = n * 4 + end * 16 + more * 2;
    p->to_x = T8(PLACES + n);
    p->to_y = T8(PLACES + 1 + n);
}

/* Where the ball's line on the ground crosses to_y. */
static uint8_t line_at(uint8_t y)
{
    uint8_t turns = 0;
    uint16_t a, b, c;
    int16_t q;

    a = y;
    a -= g.aim_y;
    if (y < g.aim_y) {
        a = -a;
        ++turns;
    }
    b = g.aim_x;
    b -= g.from_x;
    if (g.aim_x < g.from_x) {
        b = -b;
        ++turns;
    }
    c = g.aim_y;
    c -= g.from_y;
    if (g.aim_y < g.from_y) {
        c = -c;
        ++turns;
    }
    q = divide((uint32_t)a * b, c);
    if (turns & 1)
        q = -q;
    return (uint8_t)(g.aim_x + q);
}

/* After the other player's shot: goes where the ball will be. */
static void place_meet(uint8_t end)
{
    player_t *p = &g.p[end];
    uint8_t at_net = end ? p->now_y >= END8(0x40, end) : p->now_y < END8(0x40, end);

    if (at_net && g.clearance != 0x3C) {
        p->to_y = p->now_y;
        if (!end)
            p->to_y += orig_ends[AHEAD_OF_NET - ENDS_AT];
    } else {
        p->to_y = g.aim_y + END8(0x54, end);
    }
    p->to_x = line_at(p->to_y);
    p->to_y -= 15;
    if (p->now_x < p->to_x) {
        p->to_x += END8(0x50, end);
        if (p->legs >= LEGS_LEFT)
            swing_start(end);
    } else {
        p->to_x += END8(0x52, end);
        if (p->legs < LEGS_LEFT)
            swing_start(end);
    }
}

static void computer_hit(uint8_t end)
{
    player_t *p = &g.p[end], *other = &g.p[end ^ 1];
    uint16_t at = (p->body < 0xB170 ? REACH_R : REACH_L) + end;
    uint8_t part;

    if (p->flags & P_DONE || g.z > 0x21)
        return;
    if (g.x < (uint8_t)(p->now_x + T8(at)) || g.x >= (uint8_t)(p->now_x + T8(at + 2)))
        return;
    if (g.air_y < (uint8_t)(p->now_y + 3) || g.air_y >= (uint8_t)(p->now_y + 0x12))
        return;
    g.flags &= ~F_FAST;
    p->flags |= P_DONE | P_WAITS;
    p->flags &= ~P_TARGET;
    g.clearance = 0x14;
    click();
    part = court_part(end, p->now_x, p->now_y);
    other->flags &= ~(P_TARGET | P_WAITS);

    /* The table has the left half of the court. The right half is its mirror,
     * with a part of its own for the middle. */
    if (part == 2 || part == 3)
        part = 3 - part;
    else if (part >= 6)
        part = 11 - part;
    if (part >= 2)
        part -= 2;
    at = CHOICES + part * 24 + g.level * 8 + court_part(end ^ 1, other->x, other->y);
    if (rnd() < T8(FAST_CHANCE + g.level))
        g.flags |= F_FAST;
    else if (at == LOB_1 || at == LOB_2)
        g.clearance = 0x3C;
    shot(end, at);
}

void computer_play(uint8_t end)
{
    player_t *p = &g.p[end];

    if (p->flags & P_SWING) {
        swing_tick(end);
        computer_hit(end);
        return;
    }
    swing_if_near(end);
    p->now_x = p->x;
    p->now_y = p->y;
    if (p->flags & P_TARGET) {
        computer_way(end);
        computer_walk(end);
        return;
    }
    if (p->flags & P_WAITS) {
        place_choose(end);
        p->flags &= ~P_WAITS;
    } else {
        place_meet(end);
    }
    p->flags |= P_TARGET;
}
