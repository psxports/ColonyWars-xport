#ifndef FIXED_MATH_H
#define FIXED_MATH_H

#include "psx.h"

sint32 vector_length_approx(sint32 x, sint32 y, sint32 z);
sint32 math_scale_cos(uint32 scale, uint32 angle);
sint32 math_scale_sin(uint32 scale, uint32 angle);
sint32 angle_cosine(uint32 angle);
sint32 angle_sine(uint32 angle);
sint32 vector_subtract_native(VECTOR *first, VECTOR *second, VECTOR *output);
sint32 vector_dot_native(VECTOR *first, VECTOR *second);
sint32 vector_project_native(VECTOR *first, VECTOR *axis, VECTOR *output);
sint32 angle_atan2(sint32 y, sint32 x);
sint32 vector_length_approx2(sint32 first, sint32 second);

sint32 checked_signed_quotient(uint32 numerator, uint32 denominator);
uint32 divide_signed_words(uint32 numerator, uint32 denominator);
uint32 checked_signed_subtract(uint32 first, uint32 second, uint32 pc);
#endif
