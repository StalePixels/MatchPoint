/* The serve: the ball bounces at the server's feet until he throws it up. */
#include "inside.h"

/* The original has these in its code. */
#define TAPS_FIRST   0x9AF3     /* lists of heights */
#define TAPS_NEXT    0x9AEA
#define THROW        0x9A93
#define THROW_SWING  0x9AB3
#define THROW_HIT    0x9ABA
#define THROW_END    0x9ABD
#define TEXT_SECOND  0x9B36
#define AIM_ASIDE    0x14
#define SERVE_HEIGHT 0x20

static uint16_t pose;           /* the next picture of the serve */

static void server_pose(void)
{
    player_t *p = &g.p[g.server];

    p->body = T16(pose);
    p->legs = T16(pose + 2);
    pose += 4;
    next_frame();
    player_show(g.server);
}

static void ball_lift(void)
{
    g.z = ball_height_next();
    g.air_y = g.y - g.z;
}

static void other_moves(void)
{
    player_receive(g.server ^ 1, 3 - g.serve_keys);
    next_frame();
    player_show(g.server ^ 1);
}

static void ball_lifts(uint16_t until)
{
    do {
        ball_lift();
        other_moves();
    } while (g.heights != until);
}

static void stand(uint8_t end)
{
    g.p[end].body = END16(0x30, end);
    g.p[end].legs = END16(0x34, end);
}

/* Returns 1 when the abort key ends the match. */
uint8_t serve(void)
{
    uint8_t me = g.server, other = me ^ 1, at, n, r, human;
    player_t *p = &g.p[me];

    g.crowd = me != 0;
    g.miss = 0;
    g.p[0].flags &= ~(P_SWING | P_RUN);
    g.p[1].flags &= ~(P_SWING | P_RUN);
    g.flags |= F_SERVICE;
    g.flags &= ~F_FAST;
    if (g.flags & F_COUNTS) {
        g.flags &= ~F_COUNTS;
        g.court ^= 2;
    } else {
        g.flags |= F_COUNTS;
        say(TEXT_SECOND);
    }
    g.hitter = g.end_of[0] != me;
    show_server(g.hitter);

    n = g.court + me;
    at = END16(0x28, other) - PLACES_AT;
    g.p[other].y = orig_places[at];
    g.p[other].x = orig_places[at + 1] + (g.court ? END8(0x38, other) : 0);
    stand(other);
    p->y = orig_ends[0x6A + n * 2] + 10;
    p->x = orig_ends[0x6B + n * 2];

    pose = END16(0x2C, me);
    server_pose();
    g.heights = TAPS_FIRST;
    g.x = SERVE8(0x08, n);
    g.y = END8(0x14, me);
    g.ball_on = 1;
    g.taps = (rnd() & 7) + 2;

    human = g.mode == MODE_TWO || (g.mode == MODE_ONE && g.end_of[0] == me);
    for (;;) {
        ball_lift();
        if (stop_key())
            return 1;
        if (!g.z) {
            click();
            --g.taps;
            g.heights = TAPS_NEXT;
        }
        other_moves();
        if (human) {
            g.fire = 0;
            keys_read(g.serve_keys);
            if (g.fire)
                break;
        } else if (!g.taps) {
            r = rnd();
            g.dy = !(r & 1);
            g.dx = r & 2 ? 0 : r & 4 ? -1 : 1;
            break;
        }
    }

    g.aim_x = SERVE8(0x04, n);
    if (g.dx < 0)
        g.aim_x -= AIM_ASIDE;
    else if (g.dx)
        g.aim_x += AIM_ASIDE;
    if (g.dy)
        g.flags |= F_FAST;
    p->y -= 10;
    server_pose();
    g.heights = THROW;
    g.x = SERVE8(0x00, n);
    ball_lifts(THROW_SWING);
    server_pose();
    ball_lifts(THROW_HIT);
    server_pose();
    click();
    ball_lifts(THROW_END);
    stand(me);

    p->flags |= P_DONE;
    g.from_x = g.x;
    g.from_y = g.y;
    g.aim_y = END8(0x16, me);
    g.clearance = 0x10;
    g.start_z = SERVE_HEIGHT;
    r = rnd();
    if (g.flags & F_FAST)
        r &= 0x3F;
    if (r >= 0x0C && r < 0x18) {
        g.miss = MISS_WILD;
        g.aim_x += END8(0x18, me);
        g.aim_y += END8(0x1A, me);
    } else {
        if (r < 0x0C)
            g.clearance = 9;
        g.aim_x += rnd() & 0x0F;
        g.aim_y += rnd() >> 4;
    }
    ball_aim();
    g.flags |= F_RALLY;
    /* A fault of the original: with the server at the far end, this clears his
     * own flag and leaves that of the receiver. */
    p->flags |= P_WAITS;
    g.p[1].flags &= ~P_WAITS;
    g.p[0].flags &= ~P_TARGET;
    g.p[1].flags &= ~P_TARGET;
    p->y += 10;
    return 0;
}
