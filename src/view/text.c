/* Letters and pictures on Layer 2. */
#include <string.h>

#include "dma/dma.h"
#include "palette/palette.h"
#include "inside.h"

#define ORIG_PAGE   48
#define ORIG_FIRST  0x5C6B
#define ROM_FONT    0x3C00
#define MENU_BANDS  128         /* 8 colours */
#define NO_SHADOW   0

uint8_t behind;
uint8_t end_colours[END_COLOURS];
uint8_t court_colours[512];

/* Eight rows, then the shadow. */
static const uint8_t inks[6][9] = {
    { 2, 2, 2, 2, 1, 1, 1, 1, NO_SHADOW },
    { 6, 6, 6, 5, 5, 5, 4, 4, NO_SHADOW },
    { 8, 8, 8, 8, 9, 9, 9, 9, 10 },
    { 136, 136, 136, 136, 137, 137, 137, 137, NO_SHADOW },
    { 139, 139, 139, 139, 138, 138, 138, 138, NO_SHADOW },
    { 56, 57, 57, 58, 58, 59, 59, 60, NO_SHADOW },
};

uint8_t orig_byte(uint16_t at)
{
    at -= ORIG_FIRST;
    return sp_peek(at & 0x1FFF, ORIG_PAGE + (at >> 13));
}

uint16_t orig_word(uint16_t at)
{
    return orig_byte(at) | (uint16_t)orig_byte(at + 1) << 8;
}

/* The row of the screen in window B, and the same of the picture in window A. */
static uint8_t *row_see(uint8_t y)
{
    see_b(SPO_PAGE_L2 + (y >> 5));
    if (behind)
        see_a(behind + (y >> 5));
    return SP_PTR(WINDOW_B + ((uint16_t)(y & 31) << 8));
}

static uint8_t band(uint8_t y)
{
    return MENU_BANDS + y / 24;
}

static void behind_put(uint8_t *to, uint8_t y, uint8_t length)
{
    if (behind)
        memcpy(to, to - (WINDOW_B - WINDOW_A), length);
    else
        memset(to, band(y), length);
}

void put_letter(uint8_t column, uint8_t row, uint8_t letter, uint8_t ink)
{
    const uint8_t *from = SP_PTR(ROM_FONT + ((uint16_t)letter << 3)), *colours = inks[ink];
    uint8_t y = row << 3, r, bits, above = 0, shadow = colours[8], n;
    uint8_t *to = row_see(y) + (column << 3);

    for (r = 0; r != 8; ++r) {
        behind_put(to, y, 8);
        bits = *from++;
        if (shadow) {
            above >>= 1;
            for (n = 0; n != 8; ++n) {
                if (above & 0x80)
                    to[n] = shadow;
                above <<= 1;
            }
            above = bits;
        }
        for (n = 0; bits; ++n) {
            if (bits & 0x80)
                to[n] = colours[r];
            bits <<= 1;
        }
        to += 256;
        ++y;
    }
    see_none();
}

uint8_t put_string(uint8_t column, uint8_t row, uint16_t text, uint8_t ink)
{
    uint8_t c;

    while ((c = orig_byte(text++)) > 1) {
        put_letter(column, row, c, ink);
        if (++column == 32) {
            column = 0;
            ++row;
        }
    }
    return column;
}

void put_text(uint16_t text, uint8_t ink)
{
    uint8_t column, row, c;

    do {
        column = orig_byte(text++);
        row = orig_byte(text++);
        put_string(column, row, text, ink);
        while ((c = orig_byte(text++)) > 1)
            ;
    } while (c);
}

void put_name(uint8_t column, uint8_t row, uint8_t side, uint8_t ink)
{
    const uint8_t *from = names[side] + 1;

    while (*from)
        put_letter(column++, row, *from++, ink);
}

void clear_row(uint8_t row)
{
    uint8_t y = row << 3, n;
    uint8_t *to = row_see(y);

    for (n = 8; n; --n) {
        behind_put(to, y, 255);
        behind_put(to + 255, y, 1);
        to += 256;
        ++y;
    }
    see_none();
}

uint16_t put_small(uint8_t x, uint8_t y, uint16_t text, uint8_t colour)
{
    uint8_t c, r, bits, at;
    uint16_t glyph;
    uint8_t *to;

    while ((c = orig_byte(text++)) != 0) {
        glyph = c == ' ' ? 0xF974 : 0xF8E8 + (uint16_t)(c - 64) * 5;
        for (r = 0; r != 5; ++r) {
            bits = orig_byte(glyph + r);
            to = row_see(y + r);
            for (at = x; bits; bits >>= 1) {
                if (bits & 1)
                    to[at] = colour;
                --at;
            }
        }
        x += 4;
    }
    see_none();
    return text;
}

void put_box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    uint8_t *to = row_see(y) + x;
    uint8_t n;

    memset(to, colour, w);
    for (n = h - 2; n; --n) {
        ++y;
        to = row_see(y) + x;
        to[0] = colour;
        to[w - 1] = colour;
    }
    memset(row_see(y + 1) + x, colour, w);
    see_none();
}

void screen_fill(void)
{
    uint8_t n, y;

    for (n = 0; n != 6; ++n) {
        see_b(SPO_PAGE_L2 + n);
        if (behind) {
            see_a(behind + n);
            sp_dma_copy(SP_PTR(WINDOW_A), SP_PTR(WINDOW_B), 8192);
        } else {
            for (y = 0; y != 4; ++y)
                sp_dma_fill(SP_PTR(WINDOW_B + ((uint16_t)y << 11)), 2048, band(n * 32 + y * 8));
        }
    }
    see_none();
}

/* `count` colours from index `first` on, 0 for all 256. The framework's
 * function for this is in page disk, which this bank cannot call. */
void colours_load(uint8_t palette, uint8_t first, const uint8_t *from, uint8_t count)
{
    do {
        sp_pal_9bit_set(palette, first++, from[0] | (uint16_t)from[1] << 8);
        from += 2;
    } while (--count);
}

void colours_court(void)
{
    colours_load(RPC_SELECT_LAYER_2_PALETTE_0, 0, court_colours, 0);
}

void colours_end(void)
{
    colours_load(RPC_SELECT_LAYER_2_PALETTE_0, 0, end_colours, 0);
}
