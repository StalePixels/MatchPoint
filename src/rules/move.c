/* How a player runs, turns and swings. */
#include "inside.h"

/* The original has these in its code. */
#define BODY_AT       0xB156    /* before the first list */
#define SWING_FAR_L   0xB158
#define SWING_NEAR_L  0xB164
#define SWING_FAR_R   0xB170
#define SWING_NEAR_R  0xB17A
#define STAND_FAR_L   0xB15A
#define STAND_NEAR_L  0xB166
#define RUN_LISTS     0x9A8B    /* near left, near right, far left, far right */
#define TURN_TIME     8

uint8_t rnd(void)
{
    uint32_t turned = seed << 9 | seed >> 22;

    seed += turned & 0x7FFFFFFFUL;
    if (seed & 0x80000000UL) {
        /* One more, but a low byte of 255 becomes 2: a fault of the original. */
        seed &= 0x7FFFFFFFUL;
        if ((uint8_t)seed == 0xFF)
            seed -= 0xFD;
        else
            ++seed;
    }
    return (uint8_t)seed;
}

/* A human player hits from the place where the last picture had him. */
void player_show(uint8_t end)
{
    g.p[end].seen_x = g.p[end].x;
    g.p[end].seen_y = g.p[end].y;
    show(end);
}

/* The wishes of a human player. g.fire stays set until its reader clears it. */
void keys_read(uint8_t who)
{
    uint8_t k = keys_of(who);

    if (k & KEY_FIRE)
        g.fire = 1;
    g.dx = 0;
    if (k & KEY_RIGHT)
        ++g.dx;
    if (k & KEY_LEFT)
        --g.dx;
    g.dy = 0;
    if (k & KEY_UP)
        ++g.dy;
    if (k & KEY_DOWN)
        --g.dy;
}

static uint8_t try_x(uint8_t end, int8_t by)
{
    uint8_t x = g.p[end].x + by;

    if (x < END8(0x08, end) || x >= END8(0x0A, end))
        return 0;
    g.p[end].x = x;
    return 1;
}

static void try_y(uint8_t end, int8_t by)
{
    uint8_t y = g.p[end].y + by;
    uint8_t first = g.flags & F_SERVICE ? END8(0x10, end) : END8(0x0C, end);
    uint8_t last = g.flags & F_SERVICE ? END8(0x12, end) : END8(0x0E, end);

    if ((int8_t)(uint8_t)(y - first) < 0 || (int8_t)(uint8_t)(y - last) >= 0)
        g.dy = 0;
    else
        g.p[end].y = y;
}

static uint16_t body_at(uint16_t at)
{
    uint8_t n = (uint8_t)(at - BODY_AT);

    return orig_bodies[n] | (uint16_t)orig_bodies[n + 1] << 8;
}

/* The next picture of a swing or a run. A list ends with 0 or 1, which says
 * the way that the player then looks. */
static void body_next(player_t *p)
{
    uint16_t next = body_at(p->body + 2);

    if (next > 1) {
        p->body += 2;
        return;
    }
    p->flags &= ~(P_SWING | P_RUN);
    p->legs = next ? LEGS_LEFT : LEGS_RIGHT;
}

static void legs_next(player_t *p)
{
    p->turn = 0;
    if (T8(++p->legs) == LEGS_END)
        p->legs -= 5;
}

static void player_goes(uint8_t end, int8_t up_down)
{
    player_t *p = &g.p[end];
    int8_t by;

    p->lean = (end ? up_down : -up_down) + 1;
    if (p->turn) {
        if (--p->pause)
            return;
        p->pause = 2;
    }
    if (g.dx) {
        by = end ? 2 : 3;               /* the near player is nearer to us */
        if (g.dx < 0)
            by = -by;
        if (try_x(end, by)) {
            if (p->flags & P_RUN) {
                body_next(p);
            } else if ((by < 0) == (p->legs >= LEGS_LEFT)) {
                legs_next(p);
            } else if (p->turn < TURN_TIME) {
                p->turn += 2;           /* steps back while he turns */
                if (T8(--p->legs) == LEGS_END)
                    p->legs += 5;
            } else {
                p->turn = 0;
                p->flags |= P_RUN;
                p->body = T16(RUN_LISTS + (by < 0 ? 0 : 2) + (end ? 4 : 0));
                body_next(p);
            }
            return;
        }
        g.dx = 0;
    }
    p->turn = 0;
    p->flags &= ~P_RUN;
    if (g.dy) {
        legs_next(p);
        return;
    }
    if (p->flags & P_SWING)
        return;
    if (T8(p->legs) <= 4) {
        p->legs = LEGS_RIGHT;
        p->body = end ? SWING_FAR_R : STAND_NEAR_L;
    } else {
        p->legs = LEGS_LEFT;
        p->body = end ? STAND_FAR_L : SWING_NEAR_R;
    }
}

void player_move(uint8_t end)
{
    int8_t by = -g.dy;

    if (by)
        try_y(end, by);
    player_goes(end, by);
}

void player_sway(uint8_t end)
{
    g.dy = 0;
    player_goes(end, 0);
}

/* Each player takes a step on every second pass. */
static uint8_t step_due(uint8_t end)
{
    if (--g.p[end].step)
        return 0;
    g.p[end].step = 2;
    return 1;
}

void swing_start(uint8_t end)
{
    player_t *p = &g.p[end];

    if (p->legs >= LEGS_LEFT)
        p->body = end ? SWING_FAR_L : SWING_NEAR_R;
    else
        p->body = end ? SWING_FAR_R : SWING_NEAR_L;
    p->flags |= P_SWING;
    p->swing = 1;
}

void swing_tick(uint8_t end)
{
    player_t *p = &g.p[end];

    if (--p->swing)
        return;
    p->swing = g.swing_time;
    body_next(p);
}

static void swing_wish(uint8_t end, uint8_t who)
{
    g.fire = 0;
    keys_read(who);
    if (g.fire)
        swing_start(end);
}

void player_human(uint8_t end, uint8_t who)
{
    if (step_due(end)) {
        keys_read(who);
        player_move(end);
    }
    if (g.p[end].flags & P_SWING) {
        swing_tick(end);
        human_hit(end);
    } else {
        swing_wish(end, who);
    }
}

/* The other player during a serve. The original gives the keys to the computer
 * too, and so does this. */
void player_receive(uint8_t end, uint8_t who)
{
    if (g.p[end].flags & P_SWING) {
        swing_tick(end);
        return;
    }
    if (step_due(end)) {
        keys_read(who);
        player_sway(end);
    }
    swing_wish(end, who);
}

/* Both players walk to one of two pairs of places: 0 the chairs at the net,
 * 2 the corners where they wait. */
void walk_to(uint8_t place)
{
    uint8_t end = 0, half = 0;
    int8_t old_x = 1, old_y = 1;
    player_t *p;

    g.walking = 1;
    g.flags &= ~F_SERVICE;
    for (;;) {
        end ^= 1;
        p = &g.p[end];
        p->to_x = SERVE8(0x3C, place + end);
        p->to_y = SERVE8(0x40, place + end);
        p->now_x = p->x;
        p->now_y = p->y;
        computer_way(end);
        computer_walk(end);
        half ^= 1;
        if (half)
            next_frame();
        player_show(end);
        if (!g.dx && !g.dy && !old_x && !old_y)
            break;
        old_x = g.dx;
        old_y = g.dy;
    }
    g.walking = 0;
}
