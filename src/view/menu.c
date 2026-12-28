/* The four menus, new keys, and the names of the players. */
#include <string.h>

#include "inside.h"

/* The original's tables and texts. */
#define MENUS        0x99F1     /* 15 bytes for each menu */
#define BOXES        0x99D1
#define HELP         0x9D8E
#define HELP_NAMES   0x9E1A
#define TEXT_KEYS    0x9E8C     /* R for new keys */
#define KEYS_ONE     0x9977
#define KEYS_TWO     0x9981
#define KEYS_STICKS  0x9995
#define ASK_HALT     0xA003
#define NEW_HALT     0xA022
#define NEW_ABORT    0xA03B
#define YOUR_NAME    0xA0D8
#define NAME_1       0xA0E5
#define NAME_COMPUTER 0xA0F6
#define NAME_2       0xA107
#define SHOW_STARTS  0xA118
#define DEFAULT_1    0x9F38     /* a length and 8 letters */
#define DEFAULT_2    0x9F42
#define DEFAULT_COMPUTER 0x9F4B
#define KEY_ROWS     0xF3E5     /* the 8 ports, then 5 letters for each */
#define KEY_NAMES    0x99A9
#define MENU_WAIT    4500       /* 90 seconds */

#define DIM          136
#define LIGHT        139
#define HELP_COLOUR  143
#define BOX_COLOUR   144
#define NAME_COLUMN  18
#define NAME_ROW     12
#define KEY_DELETE   12
#define KEY_ENTER    13

uint8_t names[2][10];

static uint8_t menu;            /* the one with the box */
static uint8_t keys_one[10], keys_two[20];
static uint8_t key_names[10];
static uint8_t ready;

/* The texts for the redefinition are inside the original's code. */
static const uint16_t key_asks[10] = {
    0xF212, 0xF22D, 0xF241, 0xF255, 0xF268, 0xF284, 0xF297, 0xF2AB, 0xF2BF, 0xF2D2
};
#define TEXT_ONE     0xF1EB
#define TEXT_TWO     0xF27B

static void copy(uint8_t *to, uint16_t from, uint8_t n)
{
    for (; n; --n)
        *to++ = orig_byte(from++);
}

static void help_lines(uint16_t at)
{
    uint8_t x, y;

    do {
        x = orig_byte(at);
        y = orig_byte(at + 1);
        at = put_small(x, y, at + 2, HELP_COLOUR);
    } while (orig_byte(at) != 1);
}

/* The lines of the menu with the box, large. */
static void large_draw(void)
{
    uint16_t at = MENUS + menu * 15, text = orig_word(at);
    uint8_t n = orig_byte(at + 2), i;

    for (i = 10; i != 16; ++i)
        clear_row(i);
    for (i = 0; i != n; ++i) {
        put_string(orig_byte(at + 3 + i * 4), orig_byte(at + 4 + i * 4), text,
            i == choice[menu] ? INK_CHOSEN : INK_MENU);
        while (orig_byte(text++))
            ;
    }
}

/* All menus, small, at the top. */
static void small_draw(void)
{
    uint8_t m, n, i;
    uint16_t at, text;

    for (i = 0; i != 5; ++i)
        clear_row(i);
    for (m = 0; m != 4; ++m) {
        at = MENUS + m * 15;
        text = orig_word(at);
        n = orig_byte(at + 2);
        for (i = 0; i != n; ++i)
            text = put_small(orig_byte(at + 5 + i * 4) + 3, orig_byte(at + 6 + i * 4), text,
                i == choice[m] ? LIGHT : DIM);
    }
    at = BOXES + menu * 4;
    put_box(orig_byte(at), orig_byte(at + 1), orig_byte(at + 3) + 1, orig_byte(at + 2) + 1, BOX_COLOUR);
}

static void middle_clear(void)
{
    uint8_t row;

    for (row = 6; row != 19; ++row)
        clear_row(row);
}

static uint8_t menu_key(uint16_t frames)
{
    uint8_t c = key_wait(frames);

    if (!ready) {
        /* The time of the first key starts the random numbers. */
        ready = 1;
        seed = seed & 0x7FFFFF00UL | ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
    }
    return c;
}

/* One key alone: its port and its mask. */
static void key_take(uint8_t *to)
{
    uint8_t port, keys, n, bit;

    while (any_key())
        next_frame();
    for (;;) {
        next_frame();
        for (port = 0x7F; ; port = port >> 1 | 0x80) {
            keys = z80_inp((uint16_t)port << 8 | 0xFE) | 0xE0;
            n = 0;
            for (bit = 1; bit != 0x20; bit <<= 1)
                if (!(keys & bit))
                    ++n;
            if (n == 1) {
                to[0] = port;
                to[1] = keys;
                return;
            }
            if (port == 0xFE)
                break;
        }
    }
}

static uint8_t key_letter(const uint8_t *key)
{
    uint16_t at = KEY_ROWS;
    uint8_t row, bit;

    for (row = 0; orig_byte(at) != key[0]; ++row)
        ++at;
    for (bit = 0; key[1] >> bit & 1; ++bit)
        ;
    return orig_byte(KEY_ROWS + 8 + row * 5 + bit);
}

static void key_show(uint8_t letter)
{
    uint16_t name;

    switch (letter) {
    case 'e': name = 0x9F70; break;
    case 'c': name = 0x9F77; break;
    case 'b': name = 0x9F83; break;
    case 's': name = 0x9F8A; break;
    default:
        put_letter(15, 16, letter, INK_CHOSEN);
        return;
    }
    put_string(15 - orig_byte(name), 16, name + 1, INK_CHOSEN);
}

static void keys_define(void)
{
    uint8_t keys[20], n, *name = key_names;

    middle_clear();
    for (n = 19; n != 24; ++n)
        clear_row(n);
    put_text(TEXT_ONE, INK_MENU);
    for (n = 0; n != 10; ++n) {
        if (n == 5)
            put_text(TEXT_TWO, INK_MENU);
        clear_row(12);
        put_text(0xF212, INK_MENU);
        put_text(key_asks[n], INK_MENU);
        clear_row(16);
        key_show(*name);
        key_take(keys + n * 2);
        *name++ = key_letter(keys + n * 2);
    }
    memcpy(keys_one, keys, 10);
    memcpy(keys_two, keys, 20);

    middle_clear();
    put_text(ASK_HALT, INK_MENU);
    do
        n = key_wait(0);
    while (n != 'Y' && n != 'N');
    if (n == 'Y') {
        middle_clear();
        put_text(NEW_HALT, INK_MENU);
        key_take(halt_key);
        middle_clear();
        put_text(NEW_ABORT, INK_MENU);
        key_take(abort_key);
    }
}

static void all_draw(void)
{
    screen_fill();
    small_draw();
    large_draw();
    help_lines(HELP);
}

/* Which keys play, from the choices. */
static void keys_set(void)
{
    uint8_t two = choice[CHOICE_MODE] == MODE_TWO;

    memset(key_table, 0xFF, 20);
    joystick = choice[CHOICE_KEYS] == 1;
    if (joystick)
        memcpy(key_table + 10, keys_one, 10);
    else if (!choice[CHOICE_KEYS])
        copy(key_table, KEYS_STICKS, 20);
    else if (two)
        memcpy(key_table, keys_two, 20);
    else
        memcpy(key_table, keys_one, 10);
}

void *menu_run(void)
{
    uint8_t c, n;

    if (!ready) {
        copy(keys_one, KEYS_ONE, 10);
        copy(keys_two, KEYS_TWO, 20);
        copy(key_names, KEY_NAMES, 10);
    }
    layer_show(0);
    people_on = 0;
    behind = BEHIND_MENU;
    menu = 0;
    all_draw();
    colours_court();
    next_frame();
    layer_show(1);
    for (;;) {
        c = menu_key(MENU_WAIT);
        if (!c)
            return (void *)1;
        if (c == KEY_ENTER)
            break;
        if (c == ' ') {
            menu = (menu + 1) & 3;
        } else if (c == '0') {
            n = choice[menu] + 1;
            choice[menu] = n == orig_byte(MENUS + 2 + menu * 15) ? 0 : n;
        } else {
            continue;
        }
        small_draw();
        large_draw();
        clear_row(18);
        while (menu == 3 && choice[3] == 2) {
            put_small(orig_byte(TEXT_KEYS), orig_byte(TEXT_KEYS + 1), TEXT_KEYS + 2, HELP_COLOUR);
            c = key_wait(0);
            if (c == 'R') {
                keys_define();
                all_draw();
                continue;
            }
            if (c == KEY_ENTER)
                goto done;
            if (c == ' ')
                menu = 0;
            else if (c == '0')
                choice[3] = 0;
            else
                continue;
            clear_row(18);
            small_draw();
            large_draw();
        }
    }
done:
    keys_set();
    return 0;
}

/* Up to 8 letters. With none, the name is the original's. */
static void name_type(uint8_t side, uint16_t default_name)
{
    uint8_t *name = names[side];
    uint8_t n = 0, c;

    memset(name, 0, 10);
    for (;;) {
        put_letter(NAME_COLUMN + n, NAME_ROW, n == 8 ? ' ' : '_', INK_CHOSEN);
        c = key_wait(0);
        if (c == KEY_ENTER)
            break;
        if (c == KEY_DELETE) {
            if (n) {
                put_letter(NAME_COLUMN + n, NAME_ROW, ' ', INK_CHOSEN);
                name[n--] = 0;
            }
        } else if (n != 8 && (c == ' ' || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'))) {
            put_letter(NAME_COLUMN + n, NAME_ROW, c, INK_CHOSEN);
            name[++n] = c;
        }
    }
    put_letter(NAME_COLUMN + n, NAME_ROW, ' ', INK_CHOSEN);
    name[0] = n;
    if (!n)
        copy(name, default_name, 9);
}

void *names_ask(void)
{
    uint8_t one = choice[CHOICE_MODE] == MODE_ONE, row;

    if (g.demo) {
        memset(names, 0, sizeof names);
        copy(names[0], DEFAULT_1, 9);
        copy(names[1], DEFAULT_2, 9);
        return 0;
    }
    middle_clear();
    for (row = 19; row != 24; ++row)
        clear_row(row);
    help_lines(HELP_NAMES);
    put_text(one ? YOUR_NAME : NAME_1, INK_MENU);
    name_type(0, DEFAULT_1);
    middle_clear();
    put_text(one ? NAME_COMPUTER : NAME_2, INK_MENU);
    name_type(1, one ? DEFAULT_COMPUTER : DEFAULT_2);
    if (choice[CHOICE_MODE] == MODE_SHOW) {
        put_text(SHOW_STARTS, INK_MENU);
        key_wait(250);
    }
    return 0;
}
