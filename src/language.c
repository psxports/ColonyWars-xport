#include "game_functions.h"

uint32 language_index;

uint32 front_select_language(void)
{
    uint32 value;
    FUNCTION_MARKER(0x800A6EE4, "FRONT.OVL");
    value = (uint32)(sint16)front_flow.selected_action - 31u;
    language_index = (uint32)(value);
    return value;
}
