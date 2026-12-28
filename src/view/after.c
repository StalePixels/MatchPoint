/* After a match: the player who is glad or not, the cup, and the next stage. */
#include <string.h>

#include "palette/palette.h"
#include "inside.h"

#define TEXT_ROW      23
#define TEXT_MATCH    0xA0BB
#define TEXT_ANY_KEY  0x9FF4
#define TEXT_WON      0xA059
#define TEXT_NEXT     0xA07A
#define TEXT_CHAMPION 0xA09C
#define NAME_COLUMN   10
#define SCENE_FRAMES  5         /* for each picture */
#define SECOND        50
#define SILVER        32        /* the colours of the cup */
#define SILVERS       7

static void who_won(uint8_t ink)
{
    uint8_t side = g.hitter;

    clear_row(TEXT_ROW);
    put_text(TEXT_MATCH, ink);
    put_name(NAME_COLUMN, TEXT_ROW, side, ink);
    put_string(NAME_COLUMN + names[side][0], TEXT_ROW, TEXT_ANY_KEY, ink);
}

/* The near player: he throws his racket up, or he breaks it. */
static void last_scene(void)
{
    uint8_t won = !g.end_of[g.hitter], n = won ? 10 : 12;
    uint8_t shape = won ? SHAPE(PIC_WIN_00) : SHAPE(PIC_LOSE_00);

    tiles_send(scene_tiles, won ? scene_tiles + scene_lose : scene_tiles, won ? scene_win : scene_lose);
    scene_x = g.p[0].x & 0xF8;
    scene_y = g.p[0].y - (won ? 7 : 0);
    for (; n; --n) {
        scene_shape = shape++;
        wait_frames(SCENE_FRAMES);
    }
}

static void end_show(void)
{
    layer_show(0);
    people_on = 0;
    scene_shape = NO_SHAPE;
    behind = PAGE_END;
    screen_fill();
    colours_end();
    next_frame();
    layer_show(1);
}

/* The cup of the champion takes one colour of the Spectrum after the other. */
static void cup_shines(void)
{
    uint8_t n, i, level, colour = 7;

    for (n = 33; n; --n) {
        for (i = 0; i != SILVERS; ++i) {
            level = i + 1;
            sp_pal_9bit_set(RPC_SELECT_LAYER_2_PALETTE_0, SILVER + i, sp_rgb333_to_9bit(
                colour & 2 ? level : level >> 2, colour & 4 ? level : level >> 2, colour & 1 ? level : level >> 2));
        }
        colour = (colour + 1) & 7;
        wait_frames(4);
    }
    colours_load(RPC_SELECT_LAYER_2_PALETTE_0, SILVER, end_colours + SILVER * 2, SILVERS);
}

void *after_match(void)
{
    uint8_t c;

    if (g.mode == MODE_ONE && !g.hitter) {
        last_scene();
        clear_row(TEXT_ROW);
        put_text(TEXT_WON, INK_MESSAGE);
        key_wait(20 * SECOND);
        end_show();
        if (g.level == 2) {
            put_text(TEXT_CHAMPION, INK_END);
            cup_shines();
            key_wait(0);
            return 0;
        }
        put_text(TEXT_NEXT, INK_END);
        do
            c = key_wait(0);
        while (c != 'Y' && c != 'N');
        if (c == 'N')
            return 0;
        ++choice[CHOICE_LEVEL];
        return (void *)1;
    }
    if (g.mode == MODE_TWO) {
        who_won(INK_MESSAGE);
        key_wait(10 * SECOND);
    }
    if (g.mode != MODE_ONE)
        end_show();
    who_won(g.mode == MODE_ONE ? INK_MESSAGE : INK_END);
    key_wait(15 * SECOND);
    return 0;
}
