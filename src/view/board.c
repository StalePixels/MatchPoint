/* The court with its scoreboard, and the line of text below it. */
#include <string.h>

#include "inside.h"

#define TEXT_ROW     23
#define TEXT_DEMO    0x9E6A
#define TEXT_SET     0x9B78
#define POINTS       0x9B8F     /* 00 15 30 40 AD */
#define NAME_COLUMN  11
#define OLD_COLUMN   4
#define SETS_COLUMN  20
#define GAMES_COLUMN 22
#define POINT_COLUMN 26

/* WORKAROUND(z88dk bank-array-integer-range): an array of [2][5], which warns in a bank. */
static uint8_t old_all[10], *old_sets = old_all;    /* 5 for each side */
static uint8_t old_count;

/* A number of one or two digits, with the first one at `column`. */
static void number(uint8_t column, uint8_t row, uint8_t n, uint8_t ink)
{
    put_letter(column, row, n % 10 + '0', ink);
}

static void points_draw(uint8_t side, uint8_t row, uint8_t ink)
{
    uint8_t mine = g.score[side].points, other = g.score[side ^ 1].points, n;

    if (g.flags & F_TIE) {
        number(POINT_COLUMN, row, mine / 10, ink);
        number(POINT_COLUMN + 1, row, mine, ink);
        return;
    }
    n = mine <= 3 ? mine : mine > other ? 4 : 3;
    n <<= 1;
    put_letter(POINT_COLUMN, row, orig_byte(POINTS + n), ink);
    put_letter(POINT_COLUMN + 1, row, orig_byte(POINTS + 1 + n), ink);
}

/* The games of the sets before this one. */
static void old_draw(uint8_t side, uint8_t ink)
{
    uint8_t n, games, column;

    for (n = 0; n != old_count; ++n) {
        games = old_sets[side * 5 + n];
        column = OLD_COLUMN + n;
        if (games > 9)
            put_letter(column++, side << 1, games / 10 + '0', ink);
        number(column, side << 1, games, ink);
    }
}

void *view_board(void)
{
    uint8_t side, row, ink;
    const score_t *s = g.score;

    for (side = 0; side != 2; ++side) {
        row = side << 1;
        ink = side == view_server ? INK_SERVER : INK_DARK;
        put_name(NAME_COLUMN, row, side, ink);
        number(SETS_COLUMN, row, s->sets, ink);
        put_letter(GAMES_COLUMN, row, s->games > 9 ? s->games / 10 + '0' : ' ', ink);
        number(GAMES_COLUMN + 1, row, s->games, ink);
        points_draw(side, row, ink);
        old_draw(side, ink);
        ++s;
    }
    return 0;
}

void *view_set_done(void)
{
    if (old_count != 5) {
        old_sets[old_count] = g.score[0].games;
        old_sets[5 + old_count] = g.score[1].games;
        ++old_count;
    }
    old_draw(0, view_server ? INK_DARK : INK_SERVER);
    old_draw(1, view_server ? INK_SERVER : INK_DARK);
    return 0;
}

void *view_say_nothing(void)
{
    clear_row(TEXT_ROW);
    return 0;
}

void *view_say(void *text)
{
    clear_row(TEXT_ROW);
    put_text((uint16_t)text, INK_MESSAGE);
    return 0;
}

/* SET or GAME, and who won it. */
void *view_say_side(void *text)
{
    view_say(text);
    put_name((uint16_t)text == TEXT_SET ? 14 : 15, TEXT_ROW, view_side, INK_MESSAGE);
    return 0;
}

void *court_show(void)
{
    layer_show(0);
    behind = PAGE_COURT;
    old_count = 0;
    view_server = 0;
    screen_fill();
    view_board();
    if (g.demo)
        put_text(TEXT_DEMO, INK_MESSAGE);
    colours_court();
    people_on = 1;
    crowd_now = 1;
    show(0);
    show(1);
    next_frame();
    layer_show(1);
    return 0;
}
