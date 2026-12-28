#include "game_functions.h"

RANDOM_STREAMS random_streams = {0x12345678, 0x12345678};

sint32 random_between(sint32 bound0, sint32 bound1)
{
    sint32 lower;
    sint32 upper;
    sint32 random_sample;
    sint32 inclusive_span;
    FUNCTION_MARKER(0x8002E0C8, "SLUS_005.43");
    if (bound1 < bound0)
    {
        lower = bound1;
        upper = bound0;
    }
    else
    {
        lower = bound0;
        upper = bound1;
    }
    random_sample = randPSX();
    inclusive_span = (uint32)upper - (uint32)lower + 1;
    if (!inclusive_span)
        trap(7);
    if (inclusive_span == -1 && random_sample == (sint32)0x80000000)
        trap(0x5D);
    return (sint32)((uint32)(random_sample % inclusive_span) + (uint32)lower);
}

sint32 random_signed_between(sint32 bound0, sint32 bound1)
{
    FUNCTION_MARKER(0x8002E390, "SLUS_005.43");
    if (random_between(0, 1))
        return random_between((sint32)(0u - bound1), (sint32)(0u - bound0));
    return random_between(bound0, bound1);
}

uint32 game_effect_next_seed(uint32 seed)
{
    return (sint32)seed >> 1 ^ seed << 3;
}
