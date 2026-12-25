#include "game_functions.h"

uint8 cheat_enabled[4];

void front_apply_named_code(sint32 index)
{
    FUNCTION_MARKER(0x800AC58C, "FRONT.OVL");
    switch ((uint32)index) {
    case 0u:
        cheat_enabled[0] = (uint8)(1u);
        break;
    case 1u:
        cheat_enabled[1] = (uint8)(1u);
        break;
    case 2u:
        cheat_enabled[2] = (uint8)(1u);
        break;
    case 3u:
        cheat_enabled[3] = (uint8)(1u);
        break;
    case 4u:
        cheat_enabled[0] = (uint8)(0u);
        cheat_enabled[1] = (uint8)(0u);
        cheat_enabled[2] = (uint8)(0u);
        cheat_enabled[3] = (uint8)(0u);
        break;
    default:
        break;
    }
}
