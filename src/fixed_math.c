#include "game_functions.h"
#include <stdlib.h>

sint32 vector_length_approx(sint32 x, sint32 y, sint32 z)
{
    uint32 ax;
    uint32 ay;
    uint32 az;
    uint32 larger;
    uint32 smaller;
    uint32 value;
    FUNCTION_MARKER(0x8002E310, "SLUS_005.43");
    ax = x < 0 ? 0 - (uint32)x : (uint32)x;
    ay = y < 0 ? 0 - (uint32)y : (uint32)y;
    az = z < 0 ? 0 - (uint32)z : (uint32)z;
    if ((sint32)ax < (sint32)az)
    {
        larger = az;
        smaller = ax;
    }
    else
    {
        larger = ax;
        smaller = az;
    }
    value = (larger << 4) + (smaller << 2) + smaller;
    ax = (uint32)((sint32)value >> 4);
    if ((sint32)ax < (sint32)ay)
    {
        larger = ay;
        smaller = ax;
    }
    else
    {
        larger = ax;
        smaller = ay;
    }
    value = (larger << 4) + (smaller << 2) + smaller;
    return (sint32)value >> 4;
}

sint32 math_scale_cos(uint32 scale, uint32 angle)
{
    uint32 product;
    FUNCTION_MARKER(0x8002E188, "SLUS_005.43");
    product = (uint32)rcos((sint32)(angle & 0xFFF)) * scale;
    return (sint32)product >> 12;
}

sint32 math_scale_sin(uint32 scale, uint32 angle)
{
    uint32 product;
    FUNCTION_MARKER(0x8002E1C0, "SLUS_005.43");
    product = (uint32)rsin((sint32)(angle & 0xFFF)) * scale;
    return (sint32)product >> 12;
}

sint32 angle_cosine(uint32 angle)
{
    FUNCTION_MARKER(0x8002E1F8, "SLUS_005.43");
    return rcos((sint32)(angle & 0xFFF));
}

sint32 angle_sine(uint32 angle)
{
    FUNCTION_MARKER(0x8002E218, "SLUS_005.43");
    return rsin((sint32)(angle & 0xFFF));
}

sint32 angle_atan2(sint32 y, sint32 x)
{
    FUNCTION_MARKER(0x8002E238, "SLUS_005.43");
    return ratan2(y, x);
}

sint32 vector_subtract_native(VECTOR *first, VECTOR *second, VECTOR *output)
{
    sint32 result;
    FUNCTION_MARKER(0x8002C910, "SLUS_005.43");
    output->vx = (sint32)((uint32)first->vx - (uint32)second->vx);
    output->vy = (sint32)((uint32)first->vy - (uint32)second->vy);
    result = (sint32)((uint32)first->vz - (uint32)second->vz);
    output->vz = result;
    return result;
}

sint32 vector_dot_native(VECTOR *first, VECTOR *second)
{
    uint32 x;
    uint32 y;
    uint32 z;
    FUNCTION_MARKER(0x8002C9A4, "SLUS_005.43");
    x = (uint32)first->vx * (uint32)second->vx;
    y = (uint32)first->vy * (uint32)second->vy;
    z = (uint32)first->vz * (uint32)second->vz;
    return (sint32)(x + y + z);
}

sint32 vector_project_native(VECTOR *first, VECTOR *axis, VECTOR *output)
{
    uint32 factor;
    sint32 result;
    FUNCTION_MARKER(0x8002CB8C, "SLUS_005.43");
    factor = (uint32)(vector_dot_native(first, axis) >> 12);
    output->vx = (sint32)((uint32)axis->vx * factor) >> 12;
    output->vy = (sint32)((uint32)axis->vy * factor) >> 12;
    result = (sint32)((uint32)axis->vz * factor) >> 12;
    output->vz = result;
    return result;
}

sint32 vector_length_approx2(sint32 first, sint32 second)
{
    uint32 maximum;
    uint32 minimum;
    uint32 result;
    FUNCTION_MARKER(0x8002E2C4, "SLUS_005.43");
    if (first < 0)
        first = (sint32)(0 - (uint32)first);
    if (second < 0)
        second = (sint32)(0 - (uint32)second);
    if (first < second)
    {
        maximum = (uint32)second;
        minimum = (uint32)first;
    }
    else
    {
        maximum = (uint32)first;
        minimum = (uint32)second;
    }
    result = (maximum << 4) + (minimum << 2) + minimum;
    return (sint32)result >> 4;
}

uint32 divide_signed_words(uint32 numerator, uint32 denominator)
{
    if (denominator == 0u)
        xport_mips_break(7u);
    if (denominator == 0xFFFFFFFFu && numerator == 0x80000000u)
        xport_mips_break(0x5Du);
    return (uint32)((sint64)(sint32)numerator / (sint32)denominator);
}

uint32 checked_signed_subtract(uint32 first, uint32 second, uint32 pc)
{
    sint64 result = (sint64)(sint32)first - (sint32)second;
    if (result < -2147483647LL - 1 || result > 2147483647LL)
        xport_mips_overflow_exception(pc);
    return (uint32)result;
}

sint32 checked_signed_quotient(uint32 numerator, uint32 denominator)
{
    if (denominator == 0 || (numerator == 0x80000000u && denominator == 0xFFFFFFFFu))
        abort();
    return (sint32)numerator / (sint32)denominator;
}
