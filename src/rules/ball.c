/* The flight of the ball. On the ground it goes from place to place in a
 * straight line. Its height is a parabola over the net, then a list for each
 * bounce. */
#include "inside.h"

/* The original has these in its code. */
#define BOUNCE_LIST  0x9AFE
#define CURVE_SCALE  10
#define NET_HEIGHT   0x0C
#define COURT_TOP    0x25
#define COURT_BOTTOM 0xBD
#define TEXT_OUT     0x9B30

/* The original's division of 32 bits by 16. It is a plain one, with its own
 * results when they do not fit in 16 bits. */
int16_t divide(uint32_t n, uint16_t by)
{
    uint16_t high, low;
    uint8_t i;

    if (by) {
        uint32_t q = n / by;
        if (!(q >> 16))
            return (int16_t)(uint16_t)q;
    }
    high = (uint16_t)(n >> 16);
    low = (uint16_t)n;
    for (i = 17; i; --i) {
        high -= by;
        if (!++low)
            ++high;
        if (high & 0x8000) {
            high += by;
            if (!low--)
                --high;
        }
        high = high << 1 | low >> 15;
        low <<= 1;
    }
    return (int16_t)(low >> 1 | (high & 1 ? 0x8000 : 0));
}

/* 10 dd / curve, with the sign of the curve. */
static int16_t bend(uint8_t d)
{
    uint32_t n = (uint32_t)((uint16_t)d * d) * CURVE_SCALE;

    if (g.curve < 0)
        return -divide(n, (uint16_t)-g.curve);
    return divide(n, g.curve);
}

/* A shot starts at from_x, from_y and start_z, and goes to aim_x, aim_y. */
void ball_aim(void)
{
    uint8_t to_net, past;
    uint16_t up, down;
    int16_t q;

    g.flags &= ~F_BOUNCED;
    g.way_x = g.from_x >= g.aim_x ? -1 : 1;
    g.far_x = g.way_x < 0 ? g.from_x - g.aim_x : g.aim_x - g.from_x;
    g.way_y = g.from_y >= g.aim_y ? -1 : 1;
    g.far_y = g.way_y < 0 ? g.from_y - g.aim_y : g.aim_y - g.from_y;
    g.part = (g.far_y >= g.far_x ? g.far_y : g.far_x) >> 1;
    g.x = g.from_x;
    g.y = g.from_y;

    to_net = g.y >= NET_Y ? g.y - NET_Y : NET_Y - g.y;
    past = g.far_y - to_net;
    up = (uint16_t)g.far_y * g.clearance;
    down = (uint16_t)past * g.start_z;
    q = divide((uint32_t)((uint16_t)past * CURVE_SCALE) * to_net,
               up >= down ? up - down : down - up);
    q = (int16_t)((uint16_t)q * g.far_y);
    g.curve = up >= down ? -q : q;
    g.slope = -(int16_t)(g.start_z + bend(g.far_y));
    g.z = g.start_z;
    g.air_y = g.y - g.z;
    g.bounces = 2;
}

/* One step along the longer way, and sometimes one along the other. */
static void ball_ground(void)
{
    if (g.far_x > g.far_y) {
        g.x += g.way_x;
        g.part += g.far_y;
        if (g.part >= g.far_x) {
            g.part -= g.far_x;
            g.y += g.way_y;
        }
    } else {
        g.y += g.way_y;
        g.part += g.far_x;
        if (g.part >= g.far_y) {
            g.part -= g.far_y;
            g.x += g.way_x;
        }
    }
}

uint8_t ball_height_next(void)
{
    return T8(g.heights++);
}

static void ball_height(void)
{
    uint8_t d = g.y >= g.from_y ? g.y - g.from_y : g.from_y - g.y;
    int16_t straight;

    if (g.slope < 0)
        straight = -divide((uint32_t)(uint16_t)-g.slope * d, g.far_y);
    else
        straight = divide((uint32_t)(uint16_t)g.slope * d, g.far_y);
    g.z = (uint8_t)(straight + bend(d) + g.start_z);
}

static void boy_draws(uint8_t n)
{
    next_frame();
    show_boy(n);
}

/* A ball boy runs until he is at to_x. */
static void boy_runs(uint8_t n, uint8_t to_x, int8_t way)
{
    boy_t *b = &g.boy[n];
    uint8_t picture = ((way < 0 ? -b->x : b->x) & 0x0E) >> 1;

    for (;;) {
        b->pose = (way < 0 ? BOY_LEFT : BOY_RIGHT) | picture;
        boy_draws(n);
        if (to_x == b->x || (uint8_t)(to_x + 1) == b->x)
            return;
        b->x += way * 2;
        picture = (picture + 1) & 7;
    }
}

/* The ball is in the net. The players walk back, and the boy on the side of
 * the shot takes the ball to the nearer end of the net. */
static void ball_fetch(void)
{
    uint8_t n = !g.end_of[g.hitter];
    boy_t *b = &g.boy[n];
    uint8_t flags;
    int8_t way;

    g.air_y = g.y;
    flags = g.flags;
    walk_to(2);
    g.flags = flags;
    boy_runs(n, g.x, b->side ? -1 : 1);
    wait_frames(3);
    g.ball_on = 0;
    b->side = g.x >= 0x80;
    way = b->side ? 1 : -1;
    if (b->side)
        boy_runs(n, n ? 0xE8 : 0xDE, way);
    else
        boy_runs(n, n ? 0x0E : 0x16, way);
    b->x = b->side ? (n ? 0xE8 : 0xDE) : (n ? 0x0E : 0x16);
    b->pose = BOY_WAITS | b->side;
    show_boy(n);
}

void ball_step(void)
{
    ball_ground();
    if (g.flags & F_BOUNCED)
        g.z = ball_height_next();
    else
        ball_height();

    if (g.y < COURT_TOP || g.y >= COURT_BOTTOM || g.x < 1 || g.x >= 0xFE) {
        g.flags &= ~(F_RALLY | F_BOUNCED);
        return;
    }
    g.air_y = g.y - g.z;
    if (g.y == NET_LINE) {
        if (g.way_y == 1)
            g.p[0].flags &= ~P_DONE;
        if (g.z < NET_HEIGHT) {
            g.flags &= ~F_RALLY;
            g.miss = MISS_WILD;
            ball_fetch();
        }
    } else if (g.y < NET_LINE && g.bounces == 2 && g.way_y != 1) {
        g.p[1].flags &= ~P_DONE;
    }

    if (g.z && g.z < 0x80)
        return;
    g.heights = BOUNCE_LIST;
    g.flags |= F_BOUNCED;
    click();
    if (g.miss == MISS_WILD) {
        g.p[0].flags |= P_DONE;
        g.p[1].flags |= P_DONE;
        g.miss = MISS_CALLED;
        say(TEXT_OUT);
    }
    if (!--g.bounces) {
        g.p[0].flags |= P_DONE;
        g.p[1].flags |= P_DONE;
    }
}
