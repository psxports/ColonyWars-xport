#include "game_functions.h"

uint32 language_idx;

uint32 front_select_language(void)
{
    uint32 chosen_language;
    FUNCTION_MARKER(0x800A6EE4, "FRONT.OVL");
    chosen_language = (uint32)(sint16)front_flow.sel_action - 31;
    language_idx = chosen_language;
    return chosen_language;
}
