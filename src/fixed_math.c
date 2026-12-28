#include <stdlib.h>

#include "game_functions.h"

static sint32 integer_sign(sint32 val);

sint32 vector_len_approx(sint32 x, sint32 y, sint32 z)
{
    uint32 abs_x, xz_len;
    uint32 abs_y;
    uint32 abs_z;
    uint32 larger;
    uint32 smaller;
    FUNCTION_MARKER(0x8002E310, "SLUS_005.43");
    abs_x = x < 0 ? 0 - (uint32)x : (uint32)x;
    abs_y = y < 0 ? 0 - (uint32)y : (uint32)y;
    abs_z = z < 0 ? 0 - (uint32)z : (uint32)z;
    if ((sint32)abs_x < (sint32)abs_z)
    {
        larger = abs_z;
        smaller = abs_x;
    }
    else
    {
        larger = abs_x;
        smaller = abs_z;
    }
    xz_len = (sint32)((larger << 4) + (smaller << 2) + smaller) >> 4;
    if ((sint32)xz_len < (sint32)abs_y)
    {
        larger = abs_y;
        smaller = xz_len;
    }
    else
    {
        larger = xz_len;
        smaller = abs_y;
    }
    return (sint32)((larger << 4) + (smaller << 2) + smaller) >> 4;
}

sint32 math_scale_cos(uint32 scale, uint32 angle)
{
    uint32 product;
    FUNCTION_MARKER(0x8002E188, "SLUS_005.43");
    product = rcos(angle & 0xFFF) * scale;
    return (sint32)product >> 12;
}

sint32 math_scale_sin(uint32 scale, uint32 angle)
{
    uint32 product;
    FUNCTION_MARKER(0x8002E1C0, "SLUS_005.43");
    product = rsin(angle & 0xFFF) * scale;
    return (sint32)product >> 12;
}

sint32 angle_c(uint32 angle)
{
    FUNCTION_MARKER(0x8002E1F8, "SLUS_005.43");
    return rcos(angle & 0xFFF);
}

sint32 angle_s(uint32 angle)
{
    FUNCTION_MARKER(0x8002E218, "SLUS_005.43");
    return rsin(angle & 0xFFF);
}

sint32 vector_subtract(VECTOR *lhs, VECTOR *rhs, VECTOR *output)
{
    sint32 delta_z;
    FUNCTION_MARKER(0x8002C910, "SLUS_005.43");
    output->vx = (uint32)lhs->vx - (uint32)rhs->vx;
    output->vy = (uint32)lhs->vy - (uint32)rhs->vy;
    delta_z = (uint32)lhs->vz - (uint32)rhs->vz;
    output->vz = delta_z;
    return delta_z;
}

static sint32 vector_dot(VECTOR *lhs, VECTOR *rhs)
{
    FUNCTION_MARKER(0x8002C9A4, "SLUS_005.43");
    return (sint32)((uint32)lhs->vx * (uint32)rhs->vx + (uint32)lhs->vy * (uint32)rhs->vy + (uint32)lhs->vz * (uint32)rhs->vz);
}

sint32 vector_project(VECTOR *input, VECTOR *axis, VECTOR *output)
{
    uint32 factor;
    sint32 proj_z;
    FUNCTION_MARKER(0x8002CB8C, "SLUS_005.43");
    factor = vector_dot(input, axis) >> 12;
    output->vx = (sint32)(axis->vx * factor) >> 12;
    output->vy = (sint32)(axis->vy * factor) >> 12;
    proj_z = (sint32)(axis->vz * factor) >> 12;
    output->vz = proj_z;
    return proj_z;
}

uint32 math_divide_mips(uint32 numerator, uint32 denominator)
{
    if (denominator == 0)
        xport_mips_break(7);
    if (denominator == 0xFFFFFFFF && numerator == 0x80000000)
        xport_mips_break(0x5D);
    return (uint32)((sint64)(sint32)numerator / (sint32)denominator);
}

uint32 math_add_checked(uint32 lhs, uint32 rhs, uint32 pc)
{
    sint64 result = (sint64)(sint32)lhs + (sint32)rhs;
    if (result < -2147483647LL - 1 || result > 2147483647LL)
        xport_mips_overflow_exception(pc);
    return (uint32)result;
}

uint32 math_subtract_checked(uint32 lhs, uint32 rhs, uint32 pc)
{
    sint64 result = (sint64)(sint32)lhs - (sint32)rhs;
    if (result < -2147483647LL - 1 || result > 2147483647LL)
        xport_mips_overflow_exception(pc);
    return (uint32)result;
}

sint32 math_divide_checked(uint32 numerator, uint32 denominator)
{
    if (denominator == 0 || numerator == 0x80000000 && denominator == 0xFFFFFFFF)
        abort();
    return (sint32)numerator / (sint32)denominator;
}

VECTOR *matrix_apply_transposed_short(const MATRIX *matrix, SVECTOR *input, VECTOR *output)
{
    MATRIX transposed;
    FUNCTION_MARKER(0x80097BE8, "GAME.OVL");
    transposed.m[0][0] = matrix->m[0][0];
    transposed.m[0][1] = matrix->m[1][0];
    transposed.m[0][2] = matrix->m[2][0];
    transposed.m[1][0] = matrix->m[0][1];
    transposed.m[1][1] = matrix->m[1][1];
    transposed.m[1][2] = matrix->m[2][1];
    transposed.m[2][0] = matrix->m[0][2];
    transposed.m[2][1] = matrix->m[1][2];
    transposed.m[2][2] = matrix->m[2][2];
    return ApplyMatrix(&transposed, input, output);
}

sint32 vector_reflect(const VECTOR *input, const VECTOR *n, VECTOR *output)
{
    VECTOR reflected;
    uint32 twice_dot;
    FUNCTION_MARKER(0x80097C70, "GAME.OVL");
    twice_dot = ((uint32)((sint32)((uint32)n->vx * (uint32)input->vx) >> 12) + (uint32)((sint32)(((uint32)n->vy) * ((uint32)input->vy)) >> 12) + (uint32)((sint32)(((uint32)n->vz) * ((uint32)input->vz)) >> 12)) << 1;
    reflected.vx = (uint32)input->vx - (uint32)((sint32)(twice_dot * n->vx) >> 12);
    reflected.vy = ((uint32)input->vy) - (uint32)((sint32)(twice_dot * n->vy) >> 12);
    reflected.vz = ((uint32)input->vz) - (uint32)((sint32)(twice_dot * n->vz) >> 12);
    return vector_normalize(&reflected, output);
}

sint32 game_limit_signed_step(sint32 step, sint32 limit)
{
    FUNCTION_MARKER(0x80081CD8, "GAME.OVL");
    if (limit < (sint32)(step < 0 ? 0u - step : (uint32)step))
        return step > 0 ? limit : (sint32)(0u - limit);
    return step;
}

MATRIX *matrix_multiply_transposed_right(MATRIX *left, const MATRIX *right, MATRIX *output)
{
    MATRIX transposed;
    FUNCTION_MARKER(0x80081614, "GAME.OVL");
    transposed.m[0][0] = right->m[0][0];
    transposed.m[1][0] = right->m[0][1];
    transposed.m[2][0] = right->m[0][2];
    transposed.m[0][1] = right->m[1][0];
    transposed.m[1][1] = right->m[1][1];
    transposed.m[2][1] = right->m[1][2];
    transposed.m[0][2] = right->m[2][0];
    transposed.m[1][2] = right->m[2][1];
    transposed.m[2][2] = right->m[2][2];
    return MulMatrix0(left, &transposed, output);
}

sint32 game_reduce_without_sign_change(sint32 val, uint32 step)
{
    sint32 sign;
    uint32 result;
    FUNCTION_MARKER(0x8008197C, "GAME.OVL");
    sign = integer_sign(val);
    result = val + integer_sign(val) * (0 - step);
    return integer_sign((sint32)result) == sign ? (sint32)result : 0;
}

void vector_normalize_dir(VECTOR *output, VECTOR *input)
{
    uint32 x, y, z;
    sint32 len;
    FUNCTION_MARKER(0x800AE92C, "GAME.OVL");
    for (;;)
    {
        if ((sint32)((sint32)(uint32)input->vx < 0 ? 0u - input->vx : (uint32)input->vx) <= 32768 && (sint32)((sint32)(uint32)input->vy < 0 ? 0u - input->vy : (uint32)input->vy) <= 32768 && (sint32)((sint32)(uint32)input->vz < 0 ? 0u - input->vz : (uint32)input->vz) <= 32768)
            break;
        input->vy >>= 1;
        input->vx >>= 1;
        input->vz >>= 1;
    }
    x = input->vx;
    y = input->vy;
    z = input->vz;
    len = SquareRoot0((sint32)(x * x + y * y + z * z));
    if (len <= 0)
        len = 1;
    output->vx = (sint32)((uint32)input->vx << 12) / len;
    output->vy = (sint32)((uint32)input->vy << 12) / len;
    output->vz = (sint32)((uint32)input->vz << 12) / len;
}

uint32 math_shift_right_signed(uint32 val, uint32 shift)
{
    return (uint32)((sint32)val >> (shift & 31));
}

VECTOR *matrix_apply_transposed(const MATRIX *matrix, VECTOR *input, VECTOR *output)
{
    MATRIX transposed;
    FUNCTION_MARKER(0x80097B60, "GAME.OVL");
    transposed.m[0][0] = matrix->m[0][0];
    transposed.m[0][1] = matrix->m[1][0];
    transposed.m[0][2] = matrix->m[2][0];
    transposed.m[1][0] = matrix->m[0][1];
    transposed.m[1][1] = matrix->m[1][1];
    transposed.m[1][2] = matrix->m[2][1];
    transposed.m[2][0] = matrix->m[0][2];
    transposed.m[2][1] = matrix->m[1][2];
    transposed.m[2][2] = matrix->m[2][2];
    return ApplyMatrixLV(&transposed, input, output);
}

static sint32 integer_sign(sint32 val)
{
    FUNCTION_MARKER(0x8002E09C, "SLUS_005.43");
    return val > 0 ? 1 : val >> 31;
}

sint32 integer_shift_away(sint32 val, uint32 shift)
{
    sint32 sign;
    FUNCTION_MARKER(0x8002E048, "SLUS_005.43");
    sign = integer_sign(val);
    return (sint32)((0u - sign) * ((sint32)(0 - (val < 0 ? 0u - val : (uint32)val)) >> (shift & 31)));
}
