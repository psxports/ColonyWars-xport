#include "game_functions.h"

LIGHTING lighting;

uint32 light_set_angles(sint32 index, uint32 red, uint32 green, uint32 blue, uint32 azimuth, uint32 elevation)
{
    MATRIX light;
    MATRIX color;
    sint32 horizontal;
    sint32 forward;
    sint32 vertical;
    sint16 negative_horizontal;
    sint16 negative_forward;
    uint32 row;
    FUNCTION_MARKER(0x80022BD8, "SLUS_005.43");
    lighting.sources[(uint32)index].enabled = (uint32)(1);
    ReadLightMatrix(&light);
    ReadColorMatrix(&color);
    horizontal = math_scale_sin(4095, azimuth);
    horizontal = math_scale_cos((uint32)horizontal, elevation);
    forward = math_scale_cos(4095, azimuth);
    forward = math_scale_cos((uint32)forward, elevation);
    vertical = math_scale_sin(4095, elevation);
    if (index >= 0 && index < 3)
    {
        row = (uint32)index;
        negative_horizontal = (sint16)(0u - (uint32)horizontal);
        negative_forward = (sint16)(0u - (uint32)forward);
        light.m[row][1] = (sint16)vertical;
        lighting.directions.m[row][1] = (sint16)((uint32)vertical);
        light.m[row][0] = negative_horizontal;
        light.m[row][2] = negative_forward;
        lighting.directions.m[row][0] = (sint16)((uint16)negative_horizontal);
        lighting.directions.m[row][2] = (sint16)((uint16)negative_forward);
        color.m[0][row] = (sint16)((sint32)(red << 12) / 255);
        color.m[1][row] = (sint16)((sint32)(green << 12) / 255);
        color.m[2][row] = (sint16)((sint32)(blue << 12) / 255);
    }
    SetLightMatrix(&light);
    SetColorMatrix(&color);
    row = (uint32)index << 2;
    lighting.sources[(uint32)index].color[0] = (uint8)(red);
    lighting.sources[(uint32)index].color[1] = (uint8)(green);
    lighting.sources[(uint32)index].color[2] = (uint8)(blue);
    return row;
}

uint32 light_set_direction(uint32 index, uint32 x, uint32 y, uint32 z)
{
    uint32 sum;
    sint32 length;
    uint32 nx;
    uint32 ny;
    uint32 nz;
    uint32 row;
    FUNCTION_MARKER(0x80022EE4, "SLUS_005.43");
    ReadLightMatrix(&lighting.matrix);
    sum = x * x + y * y + z * z;
    lighting.sources[index].enabled = (uint32)(1);
    length = (sint32)SquareRoot0((sint32)sum);
    if (!length)
        length = 4096;
    nx = (uint32)((sint32)(x << 12) / length);
    ny = (uint32)((sint32)(y << 12) / length);
    nz = (uint32)((sint32)(z << 12) / length);
    row = ((index << 1) + index) << 1;
    lighting.matrix.m[index][0] = (sint16)(0u - nx);
    lighting.matrix.m[index][1] = (sint16)(0u - ny);
    lighting.matrix.m[index][2] = (sint16)(0u - nz);
    lighting.directions.m[index][0] = (sint16)(0u - nx);
    lighting.directions.m[index][1] = (sint16)(0u - ny);
    lighting.directions.m[index][2] = (sint16)(0u - nz);
    SetLightMatrix(&lighting.matrix);
    return row;
}

uint32 light_set_color(uint32 index, uint32 red, uint32 green, uint32 blue)
{
    MATRIX color;
    sint32 result;
    FUNCTION_MARKER(0x8002309C, "SLUS_005.43");
    ReadColorMatrix(&color);
    color.m[0][index] = (sint16)((sint32)(red << 12) / 255);
    color.m[1][index] = (sint16)((sint32)(green << 12) / 255);
    result = (sint32)(blue << 12) / 255;
    color.m[2][index] = (sint16)result;
    SetColorMatrix(&color);
    lighting.sources[index].color[0] = (uint8)(red);
    lighting.sources[index].color[1] = (uint8)(green);
    lighting.sources[index].color[2] = (uint8)(blue);
    return (uint32)result;
}

uint32 light_set_scaled_color(uint32 index, uint32 red, uint32 green, uint32 blue)
{
    MATRIX color;
    sint32 result;
    FUNCTION_MARKER(0x80023198, "SLUS_005.43");
    ReadColorMatrix(&color);
    color.m[0][index] = (sint16)((sint32)(red << 12) / 255);
    color.m[1][index] = (sint16)((sint32)(green << 12) / 255);
    result = (sint32)(blue << 12) / 255;
    color.m[2][index] = (sint16)result;
    SetColorMatrix(&color);
    return (uint32)result;
}

uint32 light_scale_scene(uint32 scale)
{
    uint32 red;
    uint32 green;
    uint32 blue;
    uint32 light;
    FUNCTION_MARKER(0x80023288, "SLUS_005.43");
    red = lighting.background[0];
    FUNCTION_MARKER(0x80023290, "SLUS_005.43");
    red *= scale;
    green = lighting.background[1] * scale;
    blue = lighting.background[2] * scale;
    SetBackColor((sint32)red >> 8, (sint32)green >> 8, (sint32)blue >> 8);
    for (light = 0; light < 3; ++light)
    {
        if (lighting.sources[light].enabled)
        {
            red = lighting.sources[light].color[0] * scale;
            green = lighting.sources[light].color[1] * scale;
            blue = lighting.sources[light].color[2] * scale;
            light_set_scaled_color(light, (uint32)((sint32)red >> 8),
                (uint32)((sint32)green >> 8), (uint32)((sint32)blue >> 8));
        }
    }
    return 0;
}
