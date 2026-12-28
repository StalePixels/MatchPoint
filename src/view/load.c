/* The start: everything that the game needs goes to RAM, and nothing reads the
 * card after that. */
#include <string.h>

#include "file/file.h"
#include "palette/palette.h"
#include "inside.h"

#define END_ROWS     0x7E03     /* the original's picture for a match won */
#define NET_X        24
#define NET_TOP      97
#define NET_FIRST    48         /* the 16 colours of the net */
#define CLEAR        (PIC_TRANSPARENT & 0x0F)

static uint8_t tiles;           /* made up to now */

static void table_read(uint8_t *to, uint16_t from, uint16_t length)
{
    for (; length; --length)
        *to++ = orig_byte(from++);
}

/* Writes a pixel of the tiles: two in a byte, the left one in the high bits. */
static void tile_pixel(uint8_t tile, uint8_t x, uint8_t y, uint8_t colour)
{
    uint8_t *to = SP_PTR(WINDOW_B + ((uint16_t)(tile & 63) << 7) + (y << 3) + (x >> 1));

    see_b(PAGE_TILES + (tile >> 6));
    if (x & 1)
        *to = *to & 0xF0 | colour;
    else
        *to = *to & 0x0F | (uint8_t)(colour << 4);
}

static void tiles_clear(uint8_t count)
{
    uint8_t n;

    for (n = tiles; n != tiles + count; ++n) {
        see_b(PAGE_TILES + (n >> 6));
        memset(SP_PTR(WINDOW_B + ((uint16_t)(n & 63) << 7)), CLEAR << 4 | CLEAR, 128);
    }
}

/* Cuts a picture into tiles, without its transparent edges. */
static void shape_make(uint8_t n)
{
    pic_t *p = (pic_t *)table_scratch;
    shape_t *s = &shapes[n];
    const uint8_t *from;
    uint8_t x, y, x0 = 255, x1 = 0, y0 = 255, y1 = 0, c;

    pic_get(PIC_BODY_LOW_LEFT + n, p);
    see_a(p->page);
    from = SP_PTR(WINDOW_A) + p->off;
    for (y = 0; y != (uint8_t)p->h; ++y)
        for (x = 0; x != (uint8_t)p->w; ++x)
            if (*from++ != PIC_TRANSPARENT) {
                if (x < x0)
                    x0 = x;
                if (x > x1)
                    x1 = x;
                if (y < y0)
                    y0 = y;
                y1 = y;
            }
    s->tile = tiles;
    s->dx = x0;
    s->dy = y0;
    s->height = p->h;
    s->across = ((x1 - x0) >> 4) + 1;
    s->down = ((y1 - y0) >> 4) + 1;
    tiles_clear(s->across * s->down);
    from = SP_PTR(WINDOW_A) + p->off;
    for (y = 0; y <= y1; ++y)
        for (x = 0; x != (uint8_t)p->w; ++x) {
            c = *from++;
            if (c != PIC_TRANSPARENT)
                tile_pixel(tiles + (uint8_t)((y - y0) >> 4) * s->across + ((uint8_t)(x - x0) >> 4),
                    (x - x0) & 15, (y - y0) & 15, c & 15);
        }
    tiles += s->across * s->down;
}

/* The original has 1 before a body that is 8 pixels more to the left. */
static void bodies_place(void)
{
    uint8_t n;

    for (n = 0; n != 5; ++n) {
        if (orig_byte(0xB7EC + n * 18))
            shapes[SHAPE(PIC_BODY_LOW_LEFT) + n].dx -= 8;
        if (orig_byte(0xB0FE + n * 18))
            shapes[SHAPE(PIC_BODY_LOW_RIGHT) + n].dx -= 8;
    }
}

/* The net comes out of the court's picture: the pixels with its colours. */
static void net_make(void)
{
    uint8_t x, y, c;
    const uint8_t *from;

    net_tile = tiles;
    tiles_clear(NET_TILES);
    for (y = 0; y != 12; ++y) {
        see_a(PAGE_COURT + ((NET_TOP + y) >> 5));
        from = SP_PTR(WINDOW_A + ((uint16_t)((NET_TOP + y) & 31) << 8) + NET_X);
        for (x = 0; x != NET_TILES * 16; ++x) {
            c = *from++;
            if ((c & 0xF0) == NET_FIRST)
                tile_pixel(tiles + (x >> 4), x & 15, y, c & 15);
        }
    }
    tiles += NET_TILES;
}

/* Each row of the original: the blank bytes at the left, those at the right,
 * then the bytes between them. The rows have the order of the screen's memory. */
static void end_make(void)
{
    uint16_t from = END_ROWS;
    uint8_t n, y, left, right, i, bits, b;
    uint8_t *to;

    for (n = 0; n != 192; ++n) {
        y = n & 0xC0 | (n & 7) << 3 | n >> 3 & 7;
        left = orig_byte(from++);
        right = 32 - orig_byte(from++);
        see_b(PAGE_END + (y >> 5));
        to = SP_PTR(WINDOW_B + ((uint16_t)(y & 31) << 8) + (left << 3));
        for (i = left; i != right; ++i) {
            bits = orig_byte(from++);
            for (b = 8; b; --b) {
                if (bits & 0x80)
                    *to ^= 0xFF;
                ++to;
                bits <<= 1;
            }
        }
    }
}

static uint8_t end_read(void)
{
    uint8_t n, ok;

    if (sp_nex_data_seek((uint32_t)0 - END_SIZE)
        || sp_nex_data_read(table_scratch, END_COLOURS) != END_COLOURS)
        return SPO_PROGRAM;
    memcpy(end_colours, table_scratch, END_COLOURS);
    for (n = 0; n != 6; ++n) {
        see_b(PAGE_END + n);
        ok = sp_nex_data_read(SP_PTR(WINDOW_B), 8192) == 8192;
        see_b(11);
        if (!ok)
            return SPO_PROGRAM;
    }
    return SPO_OK;
}

void *load_all(void)
{
    uint8_t r, n;

    r = load_group(GROUP_COURT);
    if (r == SPO_OK)
        r = load_group(GROUP_PEOPLE);
    if (r == SPO_OK)
        r = load_palette(SET_PEOPLE, RPC_SELECT_SPRITES_PALETTE_0);
    if (r == SPO_OK)
        r = load_palette(SET_COURT, RPC_SELECT_LAYER_2_PALETTE_1);
    if (r == SPO_OK)
        r = end_read();
    if (r != SPO_OK)
        return (void *)r;
    sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_1, 0, court_colours, 0);
    colours_load(RPC_SELECT_SPRITES_PALETTE_0, NET_FIRST, court_colours + NET_FIRST * 2, 16);

    table_read(orig_ends, ENDS_AT, ENDS_LEN);
    table_read(orig_tables, TABLES_AT, TABLES_LEN);
    table_read(orig_bodies, BODIES_AT, BODIES_LEN);
    table_read(orig_places, PLACES_AT, PLACES_LEN);
    seed = orig_word(0x9A67) | (uint32_t)orig_word(0x9A69) << 16;

    /* The tiles of a match first, then those of its end. */
    tiles = 0;
    for (n = 0; n != SHAPE(PIC_LOSE_00); ++n)
        shape_make(n);
    for (n = SHAPE(PIC_BOY_RUN0); n != SHAPES; ++n)
        shape_make(n);
    net_make();
    scene_tiles = tiles;
    for (n = SHAPE(PIC_LOSE_00); n != SHAPE(PIC_WIN_00); ++n)
        shape_make(n);
    scene_lose = tiles - scene_tiles;
    for (; n != SHAPE(PIC_BOY_RUN0); ++n) {
        shape_make(n);
        shapes[n].tile -= scene_lose;
    }
    scene_win = tiles - scene_tiles - scene_lose;
    bodies_place();
    end_make();
    see_none();
    tiles_send(0, 0, scene_tiles);
    return (void *)SPO_OK;
}
