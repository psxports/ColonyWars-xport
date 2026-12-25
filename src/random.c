#include "game_functions.h"

RANDOM_STREAMS random_streams = {0x12345678, 0x12345678};

sint32 random_between(sint32 first, sint32 second)
{
    sint32 lower;
    sint32 upper;
    sint32 value;
    sint32 range;
    FUNCTION_MARKER(0x8002E0C8, "SLUS_005.43");
    if (second < first)
    {
        lower = second;
        upper = first;
    }
    else
    {
        lower = first;
        upper = second;
    }
    value = randPSX();
    range = (sint32)((uint32)upper - (uint32)lower + 1);
    if (!range)
        trap(7);
    if (range == -1 && value == (sint32)0x80000000u)
        trap(0x5D);
    return (sint32)((uint32)(value % range) + (uint32)lower);
}

sint32 random_signed_between(sint32 first, sint32 second)
{
    sint32 choice;
    FUNCTION_MARKER(0x8002E390, "SLUS_005.43");
    choice = random_between(0, 1);
    if (choice)
        return random_between((sint32)(0u - (uint32)second), (sint32)(0u - (uint32)first));
    return random_between(first, second);
}

uint32 game_effect_next_seed(uint32 seed)
{
    return (uint32)((sint32)seed >> 1) ^ (seed << 3);
}
