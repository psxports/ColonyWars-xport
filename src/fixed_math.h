#ifndef FIXED_MATH_H
#define FIXED_MATH_H

#include "psx.h"

// signed world components share storage with indexed wrapping arithmetic
typedef union WORLD_VECTOR
{
    struct
    {
        sint32 x, y, z;
    };

    uint32 coords[3];
} WORLD_VECTOR;

// three signed components without the SDK vector padding
typedef union LOCAL_VECTOR
{
    struct
    {
        sint16 x, y, z;
    };

    sint16 coords[3];
} LOCAL_VECTOR;

typedef char local_vector_size_check[sizeof(LOCAL_VECTOR) == 6 ? 1 : -1];

sint32 vector_len_approx(sint32 x, sint32 y, sint32 z);
sint32 math_scale_cos(uint32 scale, uint32 angle);
sint32 math_scale_sin(uint32 scale, uint32 angle);
sint32 angle_c(uint32 angle);
sint32 angle_s(uint32 angle);
sint32 vector_subtract(VECTOR *lhs, VECTOR *rhs, VECTOR *output);
sint32 vector_project(VECTOR *input, VECTOR *axis, VECTOR *output);

sint32 math_divide_checked(uint32 numerator, uint32 denominator);
uint32 math_divide_mips(uint32 numerator, uint32 denominator);
uint32 math_add_checked(uint32 lhs, uint32 rhs, uint32 pc);
uint32 math_subtract_checked(uint32 lhs, uint32 rhs, uint32 pc);
uint32 math_shift_right_signed(uint32 val, uint32 shift);
#endif
