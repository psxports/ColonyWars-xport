#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

sint32 matrix_set_identity(MATRIX *matrix)
{
    FUNCTION_MARKER(0x8002C0CC, "SLUS_005.43");
    matrix->m[0][0] = ONE;
    matrix->m[1][0] = 0;
    matrix->m[2][0] = 0;
    matrix->m[0][1] = 0;
    matrix->m[1][1] = ONE;
    matrix->m[2][1] = 0;
    matrix->m[0][2] = 0;
    matrix->m[1][2] = 0;
    matrix->m[2][2] = ONE;
    return ONE;
}

MATRIX *matrix_rotate_x(MATRIX *dst, MATRIX *src, uint32 angle)
{
    MATRIX matrix = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002BCC4, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos(angle);
    s = (sint16)rsin(angle);
    matrix.m[0][0] = ONE;
    matrix.m[0][1] = 0;
    matrix.m[0][2] = 0;
    matrix.m[1][0] = 0;
    matrix.m[1][1] = c;
    matrix.m[1][2] = -s;
    matrix.m[2][0] = 0;
    matrix.m[2][1] = s;
    matrix.m[2][2] = c;
    MulMatrix0(src, &matrix, dst);
    return dst;
}

MATRIX *matrix_rotate_y(MATRIX *dst, MATRIX *src, uint32 angle)
{
    MATRIX matrix = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002BE70, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos(angle);
    s = (sint16)rsin(angle);
    matrix.m[0][2] = -s;
    matrix.m[0][0] = c;
    matrix.m[0][1] = 0;
    matrix.m[1][0] = 0;
    matrix.m[1][1] = ONE;
    matrix.m[1][2] = 0;
    matrix.m[2][0] = s;
    matrix.m[2][1] = 0;
    matrix.m[2][2] = c;
    MulMatrix0(src, &matrix, dst);
    return dst;
}

MATRIX *matrix_rotate_z(MATRIX *dst, MATRIX *src, uint32 angle)
{
    MATRIX matrix = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002BF88, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos(angle);
    s = (sint16)rsin(angle);
    matrix.m[0][1] = s;
    matrix.m[1][0] = -s;
    matrix.m[0][0] = c;
    matrix.m[0][2] = 0;
    matrix.m[1][1] = c;
    matrix.m[1][2] = 0;
    matrix.m[2][0] = 0;
    matrix.m[2][1] = 0;
    matrix.m[2][2] = ONE;
    MulMatrix0(src, &matrix, dst);
    return dst;
}

sint32 vector_normalize(VECTOR *src, VECTOR *dst)
{
    sint32 *input[3] = {&src->vx, &src->vy, &src->vz};
    sint32 *output[3] = {&dst->vx, &dst->vy, &dst->vz};
    uint32 len_sq;
    uint32 axis_val;
    uint32 axis;
    sint32 len;
    sint32 numerator;
    sint32 unit_component;
    FUNCTION_MARKER(0x800233A4, "SLUS_005.43");
    len_sq = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        axis_val = *input[axis];
        len_sq += axis_val * axis_val;
    }
    len = SquareRoot0((sint32)len_sq);
    if (!len)
        len = 1;
    for (axis = 0; axis < 3; ++axis)
    {
        numerator = (uint32)*input[axis] << 12;
        if (len == -1 && numerator == (sint32)0x80000000)
            trap(0x5D);
        unit_component = (sint32)((sint64)numerator / len);
        *output[axis] = unit_component;
    }
    return unit_component;
}

sint32 matrix_from_trigonometry(MATRIX *matrix, uint32 sx, uint32 cx, uint32 sy, uint32 cy, uint32 sz, uint32 cz)
{
    uint32 sy_sx;
    uint32 sy_cx;
    sint32 scaled_yx;
    sint32 width;
    uint32 width_scale, pal_scale;
    sint32 result;
    FUNCTION_MARKER(0x8002BA04, "SLUS_005.43");
    sy_sx = (sint32)(sy * sx) >> 15;
    sy_cx = (sint32)(sy * cx) >> 15;
    matrix->m[0][1] = (sint16)(0u - ((sint32)(sz * cy) >> 15));
    matrix->m[1][1] = (sint16)((sint32)(cz * cy) >> 15);
    matrix->m[2][0] = (sint16)(0u - ((sint32)(cy * sx) >> 15));
    matrix->m[2][2] = (sint16)((sint32)(cy * cx) >> 15);
    matrix->m[0][0] = (sint16)((uint32)((sint32)(cz * cx) >> 15) - (uint32)((sint32)(sz * sy_sx) >> 15));
    matrix->m[0][2] = (sint16)((uint32)((sint32)(cz * sx) >> 15) + (uint32)((sint32)(sz * sy_cx) >> 15));
    matrix->m[1][0] = (sint16)((uint32)((sint32)(sz * cx) >> 15) + (uint32)((sint32)(cz * sy_sx) >> 15));
    width = video_view.width;
    matrix->m[2][1] = (sint16)sy;
    matrix->m[1][2] = (sint16)((sint32)((uint32)((sint32)(sz * sx) >> 15) - (uint32)((sint32)(cz * sy_cx) >> 15)));
    if (width == 640)
    {
        matrix->m[0][0] = (sint16)((uint32)(sint32)((uint16)matrix->m[0][0]) << 1);
        matrix->m[0][2] = (sint16)((uint32)(sint32)((uint16)matrix->m[0][2]) << 1);
        matrix->m[0][1] = (sint16)((uint32)(sint32)((uint16)matrix->m[0][1]) << 1);
    }
    else if (width == 256 || width == 512)
    {
        width_scale = width == 256 ? 4 : 8;
        matrix->m[0][0] = (sint16)(matrix->m[0][0] * (sint32)width_scale / 5);
        matrix->m[0][1] = (sint16)(matrix->m[0][1] * (sint32)width_scale / 5);
        matrix->m[0][2] = (sint16)(matrix->m[0][2] * (sint32)width_scale / 5);
    }
    result = video_standard;
    if (video_standard)
    {
        scaled_yx = matrix->m[1][0];
        pal_scale = video_pal_scale_numerator;
        scaled_yx *= pal_scale;
        matrix->m[1][0] = (sint16)(scaled_yx / 240);
        matrix->m[1][1] = (sint16)(((sint32)((uint32)matrix->m[1][1] * pal_scale)) / 240);
        result = ((sint32)((uint32)matrix->m[1][2] * pal_scale)) / 240;
        matrix->m[1][2] = (sint16)result;
    }
    return result;
}

sint32 matrix_from_angles(MATRIX *matrix, const uint32 angles[3])
{
    uint32 cx;
    uint32 sx;
    uint32 cy;
    uint32 sy;
    uint32 cz;
    uint32 sz;
    FUNCTION_MARKER(0x8002B948, "SLUS_005.43");
    cx = angle_c(angles[0]);
    sx = 0u - angle_s(angles[0]);
    cy = angle_c(angles[1]);
    sy = 0u - angle_s(angles[1]);
    cz = angle_c(angles[2]);
    sz = 0u - angle_s(angles[2]);
    return matrix_from_trigonometry(matrix, sx, cx, sy, cy, sz, cz);
}

sint32 matrix_shift(const MATRIX *src, MATRIX *dst, uint32 shift)
{
    uint32 element_idx;
    sint32 element;
    FUNCTION_MARKER(0x8002BDDC, "SLUS_005.43");
    shift &= 31;
    for (element_idx = 0; element_idx < 9; ++element_idx)
    {
        element = src->m[element_idx / 3][element_idx % 3];
        element >>= shift;
        dst->m[element_idx / 3][element_idx % 3] = (sint16)element;
    }
    return element;
}

void matrix_rotate_x_before(MATRIX *dst, MATRIX *src, uint32 angle)
{
    MATRIX matrix = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002BD50, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos((sint32)angle);
    s = (sint16)rsin((sint32)angle);
    matrix.m[0][0] = ONE;
    matrix.m[1][1] = c;
    matrix.m[1][2] = -s;
    matrix.m[2][1] = s;
    matrix.m[2][2] = c;
    MulMatrix0(&matrix, src, dst);
}

void matrix_rotate_y_before(MATRIX *dst, MATRIX *src, uint32 angle)
{
    MATRIX matrix = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002BEFC, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos((sint32)angle);
    s = (sint16)rsin((sint32)angle);
    matrix.m[0][2] = -s;
    matrix.m[0][0] = c;
    matrix.m[1][1] = ONE;
    matrix.m[2][0] = s;
    matrix.m[2][2] = c;
    MulMatrix0(&matrix, src, dst);
}

void matrix_rotate_z_before(MATRIX *dst, MATRIX *src, uint32 angle)
{
    MATRIX matrix = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002C014, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos((sint32)angle);
    s = (sint16)rsin((sint32)angle);
    matrix.m[0][1] = s;
    matrix.m[1][0] = -s;
    matrix.m[0][0] = c;
    matrix.m[1][1] = c;
    matrix.m[2][2] = ONE;
    MulMatrix0(&matrix, src, dst);
}

uint32 matrix_copy_rot(MATRIX *dst, const MATRIX *src)
{
    FUNCTION_MARKER(0x8002C7AC, "SLUS_005.43");
    uint32 row, column;
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            dst->m[row][column] = src->m[row][column];
        }
    }
    return (uint16)dst->m[2][2];
}

static sint32 matrix_orthonormalize(MATRIX *matrix)
{
    VECTOR row0;
    VECTOR row1;
    VECTOR row2;
    VECTOR unit_row0;
    VECTOR unit_row1;
    VECTOR unit_row2;
    VECTOR row1_proj_on_row0, row2_proj_on_row0, orthogonal_row2;
    VECTOR orthogonal_row1, row2_proj_on_row1;
    VECTOR row2_without_row0;
    FUNCTION_MARKER(0x8002CC08, "SLUS_005.43");
    row0.vx = matrix->m[0][0];
    row0.vy = matrix->m[0][1];
    row0.vz = matrix->m[0][2];
    row1.vx = matrix->m[1][0];
    row1.vy = matrix->m[1][1];
    row1.vz = matrix->m[1][2];
    row2.vx = matrix->m[2][0];
    row2.vy = matrix->m[2][1];
    row2.vz = matrix->m[2][2];
    VectorNormal(&row0, &unit_row0);
    vector_project(&row1, &unit_row0, &row1_proj_on_row0);
    vector_subtract(&row1, &row1_proj_on_row0, &orthogonal_row1);
    VectorNormal(&orthogonal_row1, &unit_row1);
    vector_project(&row2, &unit_row0, &row2_proj_on_row0);
    vector_project(&row2, &unit_row1, &row2_proj_on_row1);
    vector_subtract(&row2, &row2_proj_on_row0, &row2_without_row0);
    vector_subtract(&row2_without_row0, &row2_proj_on_row1, &orthogonal_row2);
    VectorNormal(&orthogonal_row2, &unit_row2);
    matrix->m[0][0] = (sint16)unit_row0.vx;
    matrix->m[0][1] = (sint16)unit_row0.vy;
    matrix->m[0][2] = (sint16)unit_row0.vz;
    matrix->m[1][0] = (sint16)unit_row1.vx;
    matrix->m[1][1] = (sint16)unit_row1.vy;
    matrix->m[1][2] = (sint16)unit_row1.vz;
    matrix->m[2][0] = (sint16)unit_row2.vx;
    matrix->m[2][1] = (sint16)unit_row2.vy;
    matrix->m[2][2] = (sint16)unit_row2.vz;
    return unit_row2.vz;
}

void matrix_normalize_rot(MATRIX *matrix)
{
    VECTOR row0, row1, neg_unit_row1, unit_row2, unit_row0, unit_row1, row0_cross_row2, row0_cross_row1;
    row0.vx = matrix->m[0][0];
    row0.vy = matrix->m[0][1];
    row0.vz = matrix->m[0][2];
    row1.vx = matrix->m[1][0];
    row1.vy = matrix->m[1][1];
    row1.vz = matrix->m[1][2];
    VectorNormal(&row0, &unit_row0);
    VectorNormal(&row1, &unit_row1);
    OuterProduct12(&unit_row0, &unit_row1, &row0_cross_row1);
    VectorNormal(&row0_cross_row1, &unit_row2);
    OuterProduct12(&unit_row0, &unit_row2, &row0_cross_row2);
    VectorNormal(&row0_cross_row2, &neg_unit_row1);
    matrix->m[0][0] = (sint16)unit_row0.vx;
    matrix->m[0][1] = (sint16)unit_row0.vy;
    matrix->m[0][2] = (sint16)unit_row0.vz;
    matrix->m[1][0] = (sint16)(0u - neg_unit_row1.vx);
    matrix->m[1][1] = (sint16)(0u - neg_unit_row1.vy);
    matrix->m[1][2] = (sint16)(0u - neg_unit_row1.vz);
    matrix->m[2][0] = (sint16)unit_row2.vx;
    matrix->m[2][1] = (sint16)unit_row2.vy;
    matrix->m[2][2] = (sint16)unit_row2.vz;
}

void matrix_normalize(MATRIX *matrix, uint32 technique)
{
    FUNCTION_MARKER(0x8002CDC0, "SLUS_005.43");
    if (!technique)
    {
        matrix_orthonormalize(matrix);
        return;
    }
    if (technique != 1)
    {
        diagnostic_report(210, 0x80011EDC, (intptr)0x80011EC0);
        return;
    }
    matrix_normalize_rot(matrix);
}

sint32 object_basis_from_vectors(VECTOR *forward, VECTOR *up, GAME_OBJECT *object)
{
    VECTOR forward_unit;
    VECTOR up_unit;
    VECTOR side;
    VECTOR vertical;
    FUNCTION_MARKER(0x8002DE60, "SLUS_005.43");
    vector_normalize(forward, &forward_unit);
    vector_normalize(up, &up_unit);
    OuterProduct12(&forward_unit, &up_unit, &side);
    vector_normalize(&side, &side);
    OuterProduct12(&forward_unit, &side, &vertical);
    vector_normalize(&vertical, &vertical);
    object->rot.m[0][0] = (sint16)side.vx;
    object->rot.m[1][0] = (sint16)side.vy;
    object->rot.m[2][0] = (sint16)side.vz;
    object->rot.m[0][1] = (sint16)vertical.vx;
    object->rot.m[1][1] = (sint16)vertical.vy;
    object->rot.m[2][1] = (sint16)vertical.vz;
    object->rot.m[0][2] = (sint16)forward_unit.vx;
    object->rot.m[1][2] = (sint16)forward_unit.vy;
    object->rot.m[2][2] = (sint16)forward_unit.vz;
    return forward_unit.vz;
}

sint32 matrix_basis_from_vectors(VECTOR *forward, VECTOR *up, MATRIX *matrix)
{
    VECTOR forward_unit;
    VECTOR up_unit;
    VECTOR side;
    VECTOR vertical;
    FUNCTION_MARKER(0x8002DF54, "SLUS_005.43");
    vector_normalize(forward, &forward_unit);
    vector_normalize(up, &up_unit);
    OuterProduct12(&forward_unit, &up_unit, &side);
    vector_normalize(&side, &side);
    OuterProduct12(&forward_unit, &side, &vertical);
    vector_normalize(&vertical, &vertical);
    matrix->m[0][0] = (sint16)side.vx;
    matrix->m[1][0] = (sint16)side.vy;
    matrix->m[2][0] = (sint16)side.vz;
    matrix->m[0][1] = (sint16)vertical.vx;
    matrix->m[1][1] = (sint16)vertical.vy;
    matrix->m[2][1] = (sint16)vertical.vz;
    matrix->m[0][2] = (sint16)forward_unit.vx;
    matrix->m[1][2] = (sint16)forward_unit.vy;
    matrix->m[2][2] = (sint16)forward_unit.vz;
    return forward_unit.vz;
}

uint32 object_extract_angles(GAME_OBJECT *dst, GAME_OBJECT *src)
{
    GAME_OBJECT *player;
    const sint16 *pitch_component;
    uint32 yaw, pitch, roll;
    sint32 pitch_term;
    sint32 pitch_base_sq, pitch_base;
    FUNCTION_MARKER(0x8002CFC4, "SLUS_005.43");
    player = object_pool.player;
    FUNCTION_MARKER(0x8002CFCC, "SLUS_005.43");
    if (src == player)
    {
        yaw = ratan2(src->rot.m[2][0], src->rot.m[2][2]);
        pitch_component = &src->rot.m[2][1];
    }
    else
    {
        yaw = ratan2(src->rot.m[0][2], src->rot.m[2][2]);
        pitch_component = &src->rot.m[1][2];
    }
    dst->motion.angles[OBJECT_YAW] = yaw;
    dst->motion.prev_angles[OBJECT_YAW] = yaw;
    pitch_term = *pitch_component;
    pitch_base_sq = 0xFFE001 - (uint32)pitch_term * (uint32)pitch_term;
    if (pitch_base_sq < 0)
        pitch_base_sq = 0;
    pitch_base = SquareRoot0(pitch_base_sq);
    pitch_term = *pitch_component;
    pitch = ratan2((sint32)(0 - (uint32)pitch_term), pitch_base);
    dst->motion.angles[OBJECT_PITCH] = pitch;
    dst->motion.prev_angles[OBJECT_PITCH] = pitch;
    roll = ratan2((src == player ? src->rot.m[0][1] : src->rot.m[1][0]), src->rot.m[1][1]);
    dst->motion.angles[OBJECT_ROLL] = roll;
    dst->motion.prev_angles[OBJECT_ROLL] = roll;
    return roll;
}
