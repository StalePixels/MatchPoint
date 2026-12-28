/* A racket meets the ball: where the shot goes. */
#include "inside.h"

/* The original has these in its code. */
#define HIT_HEIGHT   0x21       /* no racket reaches a higher ball */
#define REACH        0x9BA5     /* left, right, top and bottom of each stroke */
#define TARGETS      0x9CBD     /* 8 places for each end: x, then y */
#define WILD         0x9CDD     /* what a bad shot adds to them */
#define CLEAR_LOW    9          /* into the net */

/* The part of the court that a player is in: 0 to 3 from the left near the
 * net, 4 to 7 at the back. */
uint8_t court_part(uint8_t end, uint8_t x, uint8_t y)
{
    uint8_t n;

    if (x < END8(0x3A, end))
        n = x < END8(0x3C, end) ? 0 : 1;
    else
        n = x < END8(0x3E, end) ? 2 : 3;
    if (end ? y < END8(0x40, end) : y >= END8(0x40, end))
        n += 4;
    return n;
}

/* The moment of the swing at which the racket meets the ball, 1 to 5, or 0. */
static uint8_t stroke(uint8_t end)
{
    static const uint16_t lists[4] = { 0xB17A, 0xB170, 0xB164, 0xB158 };
    player_t *p = &g.p[end];
    /* WORKAROUND(z88dk bank-array-integer-range): lists[n], which warns in a bank. */
    const uint16_t *list = lists;
    uint8_t n = 0, i;
    uint16_t at, picture;

    while (p->body < *list) {
        ++list;
        ++n;
    }
    picture = (p->body - *list) >> 1;
    if (picture >= (n < 2 ? 3 : 4))
        return 0;
    i = n < 2 ? 5 - (uint8_t)picture : (uint8_t)picture - 1;
    at = REACH + i + (end ? 20 : 0);
    if (g.x < (uint8_t)(p->seen_x + T8(at)) || g.x >= (uint8_t)(p->seen_x + T8(at + 5)))
        return 0;
    if (g.air_y < (uint8_t)(p->seen_y + T8(at + 10)) || g.air_y >= (uint8_t)(p->seen_y + T8(at + 15)))
        return 0;
    return i + 1;
}

/* A shot. `choice` is the place of a byte with two targets. */
void shot(uint8_t end, uint16_t choice)
{
    uint8_t two = T8(choice), n, r;
    uint16_t at = TARGETS + (end ? 16 : 0);

    g.miss = 0;
    g.flags &= ~F_SERVICE;
    g.flags |= F_COUNTS;
    g.hitter = end != g.end_of[0];
    n = (rnd() & 1 ? two & 0x0F : two >> 4) - 1;
    g.aim_x = T8(at + n);
    g.aim_y = T8(at + 8 + n);
    r = rnd();
    if (r >= 5 && r < 15) {
        at += WILD - TARGETS;
        g.miss = MISS_WILD;
        g.aim_x += T8(at + n);
        g.aim_y += T8(at + 8 + n);
    } else {
        if (r < 5)
            g.clearance = CLEAR_LOW;
        g.aim_x += rnd() & 0x1F;
        g.aim_y += rnd() & 0x07;
        g.aim_y += rnd() & 0x0F;
    }
    g.from_x = g.x;
    g.from_y = g.y;
    g.start_z = g.z + 1;
    ball_aim();
}

void human_hit(uint8_t end)
{
    player_t *p = &g.p[end], *other = &g.p[end ^ 1];
    uint8_t n, part;

    if (p->flags & P_DONE || g.z > HIT_HEIGHT)
        return;
    n = stroke(end);
    if (!n)
        return;
    g.flags &= ~F_FAST;
    p->flags |= P_DONE;
    other->flags &= ~P_TARGET;
    g.clearance = 0x14;
    click();
    part = court_part(end, p->seen_x, p->seen_y);
    if (part >= 4 && !p->lean) {
        if (court_part(end ^ 1, other->x, other->y) < 4) {
            p->lean = 2;                /* a lob over the player at the net */
            g.clearance = 0x3C;
        }
    } else if (p->lean == 2) {
        g.flags |= F_FAST;
        g.clearance = 0x10;
    }
    /* A fault of the original: its multiplication loses the zeros at the end
     * of the first number, so strokes 2, 3 and 5 share a table. */
    --n;
    while (n && !(n & 1))
        n >>= 1;
    shot(end, END16(0x42, end) + n * 24 + p->lean * 8 + part);
}
