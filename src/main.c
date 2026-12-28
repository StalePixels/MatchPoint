/* The start-up, then the game. Interrupts are off until machine_first. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "game/game.h"

#define RULES  SP_BANK16(RULES_BANK)
#define VIEW   SP_BANK16(VIEW_BANK)
#define LOADING_FRAMES 100      /* the loading screen stays for two seconds more */

int main(void)
{
    uint8_t again = 0, end;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0x00);
    if (sp_far16(load_all, VIEW)) {
        /* The card failed after the start-up. */
        ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
        layer_show(0);
        for (;;)
            ;
    }
    machine_first();
    wait_frames(LOADING_FRAMES);

    for (;;) {
        if (!again) {
            g.demo = sp_far16(menu_run, VIEW) != 0;
            sp_far16(names_ask, VIEW);
        }
        again = 0;
        sp_far16(rules_start, RULES);
        sp_far16(court_show, VIEW);
        end = (uint8_t)(uint16_t)sp_far16(rules_play, RULES);
        if (end == MATCH_OVER && !g.demo)
            again = sp_far16(after_match, VIEW) != 0;
        scene_shape = NO_SHAPE;
    }
}
