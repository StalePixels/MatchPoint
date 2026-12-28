/* What the rules need from the machine: time, sprites, keys, the click. It is
 * in main memory, so both banks can call it. */
#include <stdint.h>
#include <arch/zxn.h>
#include <input.h>
#include <intrinsic.h>
#include <string.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "sprite/sprite.h"
#include "input/input.h"
#include "game/game.h"

#define L2_PAGE      SPO_PAGE_L2
#define CLICK_LINES  174        /* the original's 39000 T-states */
#define DAC_PORT     0xDF       /* both channels */
#define DAC_REST     0x80
#define DAC_CLICK    0xC0
#define NET_X        24
#define NET_TOP      97
#define NET_BEHIND   108        /* a thing with its foot above this row is behind the net */
#define BALL_PALETTE 4
#define NET_PALETTE  3
#define BOY_PALETTE  2
#define SPRITES_MAX  48

shape_t shapes[SHAPES];
uint8_t net_tile, scene_tiles, scene_lose, scene_win;
uint8_t people_on;
uint8_t scene_shape = NO_SHAPE, scene_x, scene_y;
uint8_t frame_60;
uint8_t table_scratch[512];
uint8_t key_table[20];
uint8_t joystick;
uint8_t halt_key[2] = { 0xBF, 0xEF }, abort_key[2];
uint8_t choice[4];
uint8_t view_side, view_server;

/* What the last pictures have of each player. */
typedef struct {
    uint8_t body, legs;
    uint8_t x, y;               /* where he is on the screen */
    uint8_t to_x, to_y;         /* where the rules have him */
    uint8_t age;                /* frames since the rules moved him */
} actor_t;
actor_t actors[2];

/* --- time ------------------------------------------------------------------*/

static uint8_t vectors[63];     /* 32 of them, from a multiple of 32 */
static volatile uint8_t ticks;
static uint8_t sixth;

/* The game has 50 steps a second. A display with 60 leaves out one in six. */
static void frame_isr(void)
{
    if (frame_60 && ++sixth == 6) {
        sixth = 0;
        return;
    }
    ++ticks;
}

static void tick_wait(void)
{
    while (!ticks)
        ;
    intrinsic_di();
    if (--ticks > 3)
        ticks = 0;
    intrinsic_ei();
}

/* --- sprites ---------------------------------------------------------------*/

static uint8_t table[SPRITES_MAX * 5], *table_end = table;
static uint8_t sent;            /* sprites in the last picture */
uint8_t crowd_now;

static void sprite_add(uint8_t x, uint8_t y, uint8_t tile, uint8_t look)
{
    uint8_t *to = table_end;

    if (to == table + sizeof table)
        return;
    to[0] = x + 32;
    to[1] = y + 32;
    to[2] = look | (x >= 224);
    to[3] = 0xC0 | tile >> 1;
    to[4] = tile & 1 ? 0xC0 : 0x80;
    table_end = to + 5;
}

static void shape_add(uint8_t n, uint8_t x, uint8_t y, uint8_t palette)
{
    const shape_t *s = &shapes[n];
    uint8_t tile = s->tile, across = s->across, down = s->down, left, i;

    palette <<= 4;
    x += s->dx;
    y += s->dy;
    for (; down; --down) {
        left = x;
        for (i = 0; i != across; ++i) {
            sprite_add(left, y, tile++, palette);
            left += 16;
        }
        y += 16;
    }
}

/* The original has these bodies in one place for all x of a cell. */
static uint8_t in_cell(uint8_t body)
{
    return body > SHAPE(PIC_SERVE_NEAR0) && body < SHAPE(PIC_LEGS_RIGHT0) && body != SHAPE(PIC_SERVE_FAR0);
}

static void player_add(uint8_t end)
{
    actor_t *a = &actors[end];
    uint8_t x = a->x, look = g.end_of[0] != end;

    if (!end && scene_shape != NO_SHAPE) {
        shape_add(scene_shape, scene_x, scene_y, look);
        return;
    }
    if (a->body == NO_SHAPE)
        return;
    if (in_cell(a->body))
        x &= 0xF8;
    shape_add(a->body, x, a->y, look);
    shape_add(a->legs, x, a->y + shapes[a->body].height, look);
}

/* The pictures of a boy who runs to the left are mirrors of the others. */
static void boy_add(uint8_t n)
{
    const boy_t *b = &g.boy[n];
    const shape_t *s;
    uint8_t shape, left;

    if (b->pose & BOY_WAITS) {
        shape_add(b->pose & 1 ? SHAPE(PIC_BOY_RIGHT) : SHAPE(PIC_BOY_LEFT), b->x, b->y, BOY_PALETTE);
        return;
    }
    shape = b->pose & 7;
    left = shape & 3 ? 24 : 16;
    shape += SHAPE(PIC_BOY_RUN0);
    if (!(b->pose & BOY_LEFT)) {
        shape_add(shape, b->x & 0xF8, b->y, BOY_PALETTE);
        return;
    }
    s = &shapes[shape];
    left -= (uint8_t)s->dx + 16;
    sprite_add((b->x & 0xF8) + left, b->y + s->dy, s->tile, SP_SPR_PALETTE(BOY_PALETTE) | SP_SPR_XMIRROR);
}

static void ball_add(void)
{
    if (g.ball_on)
        shape_add(SHAPE(PIC_BALL_BALL), g.x, g.air_y, BALL_PALETTE);
}

/* The nearest thing first: a lower number is on top. */
static void table_make(void)
{
    uint8_t near_ball = g.y >= NET_BEHIND, n, x;

    table_end = table;
    if (!people_on)
        return;
    if (near_ball && g.y > actors[0].y + 18)
        ball_add();
    player_add(0);
    boy_add(1);
    if (near_ball)
        ball_add();
    x = NET_X;
    for (n = 0; n != NET_TILES; ++n) {
        sprite_add(x, NET_TOP, net_tile + n, SP_SPR_PALETTE(NET_PALETTE));
        x += 16;
    }
    if (!near_ball && g.y > actors[1].y + 18)
        ball_add();
    player_add(1);
    boy_add(0);
    if (!near_ball)
        ball_add();
    if (g.ball_on)
        shape_add(SHAPE(PIC_BALL_SHADOW), g.x, g.y, BALL_PALETTE);
}

static void table_send(void)
{
    uint8_t n = (uint16_t)(table_end - table) / 5, i;
    const uint8_t *from = table;

    z80_outp(0x303B, 0);
    while (from != table_end)
        z80_outp(0x57, *from++);
    for (i = n; i < sent; ++i) {
        z80_outp(0x57, 0);
        z80_outp(0x57, 0);
        z80_outp(0x57, 0);
        z80_outp(0x57, 0x40);
        z80_outp(0x57, 0);
    }
    sent = n;
}

void tiles_send(uint8_t to, uint8_t from, uint8_t count)
{
    uint8_t page = PAGE_TILES + (from >> 6);

    from &= 63;
    while (count) {
        see_a(page + (from >> 6));
        sp_spr_4bpp_pattern_upload(to, 1, SP_PTR(WINDOW_A + ((uint16_t)(from & 63) << 7)));
        ++to;
        ++from;
        --count;
    }
    see_none();
}

/* The people beside the court look at the ball. */
static void crowd_turn(void)
{
    uint8_t y;
    uint8_t *to;
    const uint8_t *from;

    crowd_now = g.crowd;
    for (y = 8; y != 72; ++y) {
        see_b(L2_PAGE + (y >> 5));
        to = SP_PTR(WINDOW_B + ((uint16_t)(y & 31) << 8));
        if (crowd_now) {
            see_a(PAGE_COURT + (y >> 5));
            from = SP_PTR(WINDOW_A + ((uint16_t)(y & 31) << 8));
            memcpy(to, from, 32);
            memcpy(to + 224, from + 224, 32);
        } else {
            see_a(PAGE_CROWD);
            from = SP_PTR(WINDOW_A + ((uint16_t)(y - 8) << 6));
            memcpy(to, from, 32);
            memcpy(to + 224, from + 32, 32);
        }
    }
    see_none();
}

/* The rules move a player in every second frame. He slides to his new place:
 * half of the way now, and the rest in the next frame. */
static uint8_t half_way(uint8_t from, uint8_t to)
{
    uint8_t way = to >= from ? to - from : from - to;

    if (way > 6)
        return to;
    return to >= from ? from + (way >> 1) : from - (way >> 1);
}

void show(uint8_t end)
{
    actor_t *a = &actors[end];
    const player_t *p = &g.p[end];
    uint16_t body = p->body, record;

    if (body < BODIES_AT + BODIES_LEN) {
        body -= BODIES_AT;
        record = orig_bodies[body] | (uint16_t)orig_bodies[body + 1] << 8;
        if (record >= 0xB7EC)
            a->body = SHAPE(PIC_BODY_LOW_LEFT) + (uint8_t)(record - 0xB7EC) / 18;
        else
            a->body = SHAPE(PIC_BODY_LOW_RIGHT) + (uint8_t)(record - 0xB0FE) / 18;
        a->legs = SHAPE(PIC_LEGS_RIGHT0) + orig_tables[p->legs - TABLES_AT];
    } else {
        /* A serve: four pictures for each end, and one place for all four legs. */
        if (body == 0xB979 || body == 0xBAAE)
            record = 0;
        else
            record = ((body - (end ? 0xBF05 : 0xBD52)) >> 1) + 1;
        a->body = SHAPE(PIC_SERVE_NEAR0) + (end ? 4 : 0) + (uint8_t)record;
        a->legs = SHAPE(PIC_LEGS_NEAR0) + (end ? 4 : 0) + (uint8_t)record;
    }
    a->to_x = p->x;
    a->to_y = p->y;
    if (a->age == 2) {
        a->x = half_way(a->x, a->to_x);
        a->y = half_way(a->y, a->to_y);
    } else {
        a->x = a->to_x;
        a->y = a->to_y;
    }
    a->age = 0;
}

void show_boy(uint8_t n)
{
    (void)n;                    /* the next frame has him */
}

void next_frame(void)
{
    uint8_t n;
    actor_t *a;

    table_make();
    tick_wait();
    table_send();
    if (people_on && crowd_now != g.crowd)
        crowd_turn();
    for (n = 0; n != 2; ++n) {
        a = &actors[n];
        if (a->age != 3)
            ++a->age;
        a->x = a->to_x;
        a->y = a->to_y;
    }
}

void wait_frames(uint8_t n)
{
    for (; n; --n)
        next_frame();
}

/* --- sound -----------------------------------------------------------------
 *
 * The original has one sound. It moves the speaker so fast that only the
 * start and the end are heard: for 11 ms the cone is half way out. The game
 * stands still for it. */
static uint8_t line_low(void)
{
    return ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
}

void click(void)
{
    uint8_t n, line = line_low(), now;

    z80_outp(DAC_PORT, DAC_CLICK);
    for (n = CLICK_LINES; n; ) {
        now = line_low();
        if (now != line) {
            line = now;
            --n;
        }
    }
    z80_outp(DAC_PORT, DAC_REST);
    tick_wait();
}

/* --- keys ------------------------------------------------------------------*/

static uint8_t is_down(const uint8_t *key)
{
    return (uint8_t)(z80_inp((uint16_t)key[0] << 8 | 0xFE) | 0xE0 | key[1]) != 0xFF;
}

uint8_t keys_of(uint8_t who)
{
    const uint8_t *key = key_table;
    uint8_t bit, keys = 0, stick;

    if (who == 2) {
        key += 10;
    } else if (joystick) {
        stick = sp_joy1_read();
        keys = stick & (KEY_DOWN | KEY_UP | KEY_FIRE);
        if (stick & SP_JOY_LEFT)
            keys |= KEY_LEFT;
        if (stick & SP_JOY_RIGHT)
            keys |= KEY_RIGHT;
        return keys;
    }
    for (bit = 1; bit != 0x20; bit <<= 1) {
        if (is_down(key))
            keys |= bit;
        key += 2;
    }
    return keys;
}

uint8_t any_key(void)
{
    return (uint8_t)(z80_inp(0x00FE) | 0xE0) != 0xFF;
}

uint8_t key_code(void)
{
    uint8_t c = (uint8_t)in_inkey();

    return c >= 'a' && c <= 'z' ? c - 32 : c;
}

uint8_t key_wait(uint16_t frames)
{
    uint8_t c;

    while (any_key())
        next_frame();
    for (;;) {
        next_frame();
        c = key_code();
        if (c)
            return c;
        if (frames && !--frames)
            return 0;
    }
}

uint8_t stop_key(void)
{
    static const uint8_t with_h[2] = { 0xFB, 0xEF };

    if (abort_key[0]) {
        if (is_down(abort_key)) {
            wait_frames(7);
            if (is_down(abort_key))
                return 1;
        }
    } else if (is_down(with_h) && is_down(halt_key)) {
        return 1;
    }
    if (is_down(halt_key)) {
        while (is_down(halt_key))
            next_frame();
        key_wait(0);
    }
    return 0;
}

/* --- texts, which bank view writes -----------------------------------------*/

#define VIEW  SP_BANK16(VIEW_BANK)

void say(uint16_t text)
{
    if (!g.demo)
        sp_far16_ptr(view_say, (void *)text, VIEW);
}

void say_side(uint16_t text, uint8_t side)
{
    view_side = side;
    if (!g.demo)
        sp_far16_ptr(view_say_side, (void *)text, VIEW);
}

void say_nothing(void)
{
    if (!g.demo)
        sp_far16(view_say_nothing, VIEW);
}

void show_points(void)
{
    sp_far16(view_board, VIEW);
}

void show_sets(void)
{
    sp_far16(view_board, VIEW);
}

void show_server(uint8_t side)
{
    view_server = side;
    sp_far16(view_board, VIEW);
}

void show_set_done(void)
{
    sp_far16(view_set_done, VIEW);
}

void layer_show(uint8_t on)
{
    /* Bits 5 and 4 say another thing when they are not 0. */
    IO_LAYER_2_CONFIG = (IO_LAYER_2_CONFIG & 0xCD) | (on ? IL2C_SHOW_LAYER_2 : 0);
}

/* --- the start -------------------------------------------------------------*/

void machine_first(void)
{
    frame_60 = sp_video_is_60hz();
    ZXN_NEXTREGA(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);     /* the DACs */
    z80_outp(DAC_PORT, DAC_REST);
    actors[0].body = NO_SHAPE;
    actors[1].body = NO_SHAPE;
    sp_spr_transparency_set(PIC_TRANSPARENT);
    sp_spr_hide_all(0, 0);
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | 0x40);
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_isr);
}
