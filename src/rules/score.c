/* The count: points, games, sets, and who serves next. */
#include "inside.h"

/* The original has these in its code. */
#define TEXT_SET_POINT    0x9B5E
#define TEXT_MATCH_POINT  0x9B6A
#define TEXT_SET          0x9B78
#define TEXT_GAME         0x9B7F
#define TEXT_TIE          0xA186
#define TIE_WAIT          42

static void other_keys(void)
{
    g.serve_keys = 3 - g.serve_keys;
}

static void change_ends(void)
{
    uint8_t end;

    walk_to(0);
    end = g.end_of[0];
    g.end_of[0] = g.end_of[1];
    g.end_of[1] = end;
    walk_to(2);
}

static void last_point(uint8_t match)
{
    g.flags |= F_POINT;
    say(match ? TEXT_MATCH_POINT : TEXT_SET_POINT);
}

/* After a game: the other player serves. After an odd number of games he does
 * it by changing ends. */
static void next_server(void)
{
    g.court = 2;
    if ((g.score[0].games + g.score[1].games) & 1) {
        change_ends();
        return;
    }
    if (g.set_done && !((g.score[0].sets + g.score[1].sets) & 1))
        other_keys();
    else
        g.server ^= 1;
}

static void game_won(uint8_t side)
{
    score_t *a = &g.score[side], *b = &g.score[side ^ 1];
    uint8_t won = 0, over = 0, games_a, games_b, sets;

    ++a->games;
    a->points = 0;
    b->points = 0;
    other_keys();
    if (g.decider) {
        if ((uint8_t)(a->games - b->games) == 2)
            won = over = 1;
    } else if (a->games >= 6) {
        if (b->games != 6) {
            won = b->games + 1 < a->games;
        } else if (a->games == 6) {
            sets = a->sets + b->sets;
            if (g.to_win == 3)
                --sets;
            if (g.to_win != 1 && sets == g.to_win) {
                g.decider = 1;
            } else {
                g.flags |= F_TIE;
                say(TEXT_TIE);
                wait_frames(TIE_WAIT);
            }
        } else {
            won = 1;
        }
    }
    if (!won) {
        say_side(TEXT_GAME, side);
        show_points();
        next_server();
        return;
    }
    ++a->sets;
    show_sets();
    if (over || a->sets == g.to_win)
        g.flags |= F_OVER;
    games_a = a->games;
    games_b = b->games;
    a->games = 0;
    b->games = 0;
    say_side(TEXT_SET, side);
    show_points();
    a->games = games_a;
    b->games = games_b;
    g.set_done = 1;
    show_set_done();
    if (!(g.flags & F_OVER))
        next_server();
    a->games = 0;
    b->games = 0;
    g.set_done = 0;
}

static void tie_point(uint8_t side)
{
    score_t *a = &g.score[side], *b = &g.score[side ^ 1];
    uint8_t sum;

    if (a->points > 6 && a->points - 1 > b->points) {
        g.flags &= ~F_TIE;
        game_won(side);
        return;
    }
    if ((a->points == 6 && b->points != 6)
        || (a->points > 6 && a->points - 1 == b->points && b->points != 6))
        last_point(a->sets + 1 >= g.to_win);
    sum = a->points + b->points;
    if (sum & 1) {
        other_keys();
        g.server ^= 1;
    } else if (!(sum % 6)) {
        g.server ^= 1;
        show_points();
        change_ends();
        return;
    }
    show_points();
}

/* The rally is over. */
void point_done(void)
{
    uint8_t side;
    score_t *a, *b;

    g.flags &= ~F_POINT;
    if (g.miss) {
        g.hitter ^= 1;
        if (!(g.flags & F_COUNTS) && g.flags & F_SERVICE)
            return;                     /* the first fault of a serve */
    }
    g.flags |= F_COUNTS;
    side = g.hitter;
    a = &g.score[side];
    b = &g.score[side ^ 1];
    ++a->points;
    if (g.flags & F_TIE) {
        tie_point(side);
        return;
    }
    if (a->points >= 4 && a->points - 1 > b->points) {
        game_won(side);
        return;
    }
    if (a->points >= 3 && a->points > b->points && a->games > b->games) {
        if (g.decider)
            last_point(1);
        else if (a->games >= 5)
            last_point(a->sets + 1 >= g.to_win);
    }
    show_points();
}
