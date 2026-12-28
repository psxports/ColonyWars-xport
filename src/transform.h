#ifndef TRANSFORM_H
#define TRANSFORM_H

#include "objects.h"

sint32 matrix_set_identity(MATRIX *matrix);
MATRIX *matrix_rotate_x(MATRIX *dst, MATRIX *src, uint32 angle);
MATRIX *matrix_rotate_y(MATRIX *dst, MATRIX *src, uint32 angle);
MATRIX *matrix_rotate_z(MATRIX *dst, MATRIX *src, uint32 angle);
sint32 vector_normalize(VECTOR *src, VECTOR *dst);
sint32 matrix_from_trigonometry(MATRIX *matrix, uint32 sx, uint32 cx, uint32 sy, uint32 cy, uint32 sz, uint32 cz);
sint32 matrix_from_angles(MATRIX *matrix, const uint32 angles[3]);
sint32 matrix_shift(const MATRIX *src, MATRIX *dst, uint32 shift);
void matrix_rotate_x_before(MATRIX *dst, MATRIX *src, uint32 angle);
void matrix_rotate_y_before(MATRIX *dst, MATRIX *src, uint32 angle);
void matrix_rotate_z_before(MATRIX *dst, MATRIX *src, uint32 angle);
uint32 matrix_copy_rot(MATRIX *dst, const MATRIX *src);
void matrix_normalize_rot(MATRIX *matrix);
void matrix_normalize(MATRIX *matrix, uint32 technique);
sint32 object_basis_from_vectors(VECTOR *forward, VECTOR *up, GAME_OBJECT *object);
sint32 matrix_basis_from_vectors(VECTOR *forward, VECTOR *up, MATRIX *matrix);
uint32 object_extract_angles(GAME_OBJECT *dst, GAME_OBJECT *src);

#endif
