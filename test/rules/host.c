/* The rules on a computer: host FILE LEVEL MODE SETS SEED KEYS GAMES GAMES SETS SETS
 * FILE is the original tape. KEYS has a byte for each picture: the low five
 * bits are the keys of player 1, and the next picture's byte follows. The
 * second half of KEYS is for player 2. One line of state for each picture. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"

static unsigned char *keys;
static long pictures, frames, limit, said;

static long idle;

/* A wait with no picture for this long is one that the keys never end. */
void next_frame(void)
{
    ++frames;
    if (++idle > 3000) {
        printf("waits\n");
        exit(0);
    }
}
void wait_frames(uint8_t n) { frames += n; }
void click(void) { ++frames; }       /* the original stands still for it */
void show_boy(uint8_t n) { (void)n; }
void say(uint16_t text) { said = text; }
void say_side(uint16_t text, uint8_t side) { said = text + side * 65536L; }
void say_nothing(void) { said = 0; }
void show_server(uint8_t side) { (void)side; }
void show_points(void) { }
void show_sets(void) { }
void show_set_done(void) { }
uint8_t any_key(void) { return 0; }
uint8_t stop_key(void) { return 0; }

uint8_t keys_of(uint8_t who)
{
    uint8_t k = keys[pictures + (who == 2 ? limit : 0)];

    return idle > 10 ? k & ~(who == 2 ? KEY_LEFT : KEY_FIRE) : k;
}

void show(uint8_t end)
{
    int n;

    idle = 0;
    printf("%ld %d %d %d %d %d", frames, end, g.x, g.y, g.z, g.air_y);
    for (n = 0; n != 2; ++n)
        printf(" %d %d %d %x %x %d %d", g.p[n].flags, g.p[n].x, g.p[n].y,
            g.p[n].body, g.p[n].legs, g.p[n].turn, g.p[n].lean);
    printf(" %d %d %d %d %d %d", g.score[0].points, g.score[0].games, g.score[0].sets,
        g.score[1].points, g.score[1].games, g.score[1].sets);
    printf(" %d %d %d %d %08lx %d %d %d %d %d %x\n", g.flags, g.server, g.serve_keys, g.crowd, (unsigned long)seed, g.aim_x, g.aim_y, g.clearance, g.far_x, g.far_y, (uint16_t)g.curve);
    if (++pictures == limit)
        exit(0);
}

int main(int argc, char **argv)
{
    static unsigned char file[100000];
    unsigned char *ram = file + 7045 - 0x5C6B;
    FILE *f;
    int n;

    if (argc != 11 || !(f = fopen(argv[1], "rb")))
        return 2;
    fread(file, 1, sizeof file, f);
    fclose(f);
    memcpy(orig_ends, ram + ENDS_AT, ENDS_LEN);
    memcpy(orig_tables, ram + TABLES_AT, TABLES_LEN);
    memcpy(orig_bodies, ram + BODIES_AT, BODIES_LEN);
    memcpy(orig_places, ram + PLACES_AT, PLACES_LEN);
    f = fopen(argv[6], "rb");
    keys = calloc(1, 4000000);
    limit = fread(keys, 1, 4000000, f) / 2;
    fclose(f);
    seed = strtoul(argv[5], 0, 0);
    match_start(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
    for (n = 0; n != 2; ++n) {
        g.score[n].games = atoi(argv[7 + n]);
        g.score[n].sets = atoi(argv[9 + n]);
    }
    match_play();
    printf("over\n");
    return 0;
}
