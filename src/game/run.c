/* Bank rules: a match with the choices of the menu. */
#include "game/game.h"

void *rules_start(void)
{
    if (g.demo)
        match_start(2, MODE_SHOW, 1);
    else
        match_start(choice[CHOICE_LEVEL], choice[CHOICE_MODE], choice[CHOICE_SETS] + 1);
    return 0;
}

void *rules_play(void)
{
    return (void *)match_play();
}
