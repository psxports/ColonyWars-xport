#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

void game_get_object_forward(GAME_OBJECT *object, VECTOR *dst)
{
    FUNCTION_MARKER(0x800AE8DC, "GAME.OVL");
    if (object == object_pool.player)
    {
        dst->vx = ((uint32)(sint32)object->rot.m[2][0]);
        dst->vy = ((uint32)(sint32)object->rot.m[2][1]);
    }
    else
    {
        dst->vx = ((uint32)(sint32)object->rot.m[0][2]);
        dst->vy = ((uint32)(sint32)object->rot.m[1][2]);
    }
    dst->vz = ((uint32)(sint32)object->rot.m[2][2]);
}

void game_update_reprogrammed_target(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800815AC, "GAME.OVL");
    object->motion.desired_speed = 0;
    game_update_object_state(object);
    game_update_object_movement(object);
}

void game_update_object_state(GAME_OBJECT *object)
{
    uint32 turn_step, next_speed, axis, turn_fraction, remaining_turn, product_y, product_z;
    OBJECT_MOTION *motion;
    sint32 requested_turn, turn_limit, applied_turn;
    FUNCTION_MARKER(0x80081B14, "GAME.OVL");
    motion = &object->motion;
    turn_step = (uint32)(sint32)(sint16)motion->turn_rate << 3;
    if ((sint32)motion->speed < (sint32)motion->desired_speed)
    {
        next_speed = motion->speed + motion->speed_step;
        motion->speed = next_speed;
        if ((sint32)motion->desired_speed < (sint32)next_speed)
            motion->speed = motion->desired_speed;
    }
    else if ((sint32)motion->desired_speed < (sint32)motion->speed)
    {
        next_speed = motion->speed - motion->speed_step;
        motion->speed = next_speed;
        if ((sint32)next_speed < (sint32)motion->desired_speed)
            motion->speed = motion->desired_speed;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        requested_turn = (sint16)motion->turn[axis];
        if (requested_turn != 0)
        {
            turn_fraction = motion->fraction[axis];
            motion->last_turn[axis] = (uint16)requested_turn;
            turn_fraction += turn_step;
            turn_limit = ((sint16)turn_fraction) >> 8;
            motion->fraction[axis] = (uint16)(turn_fraction & 255);
            if (turn_limit != 0)
            {
                applied_turn = game_limit_signed_step((sint16)motion->turn[axis], turn_limit);
                remaining_turn = motion->turn[axis];
                motion->angles[axis] = applied_turn;
                motion->turn[axis] = (uint16)(remaining_turn - applied_turn);
            }
        }
    }
    product_y = ((uint32)(sint32)object->rot.m[1][2]) * (uint32)((sint32)motion->speed >> 8);
    product_z = ((uint32)(sint32)object->rot.m[2][2]) * (uint32)((sint32)motion->speed >> 8);
    object->motion.acceleration.vx = (sint32)(((uint32)(sint32)object->rot.m[0][2]) * (uint32)((sint32)motion->speed >> 8)) >> 12;
    object->motion.acceleration.vy = (sint32)product_y >> 12;
    object->motion.acceleration.vz = (sint32)product_z >> 12;
}

uint32 game_update_object_movement(GAME_OBJECT *object)
{
    SVECTOR spin_angles;
    MATRIX spin_matrix;
    GAME_OBJECT *player;
    uint32 is_pal;
    int damp_vel = 1;
    FUNCTION_MARKER(0x8008169C, "GAME.OVL");
    if ((object->flags & 0x4000000) != 0)
        return 0;
    object->motion.vel.coords[0] += object->motion.acceleration.vx * 12u;
    object->motion.vel.coords[1] += object->motion.acceleration.vy * 12u;
    object->motion.vel.coords[2] += object->motion.acceleration.vz * 12u;
    object->motion.coords[0] += object->motion.vel.x >> 8;
    object->motion.coords[1] += object->motion.vel.y >> 8;
    player = object_pool.player;
    object->motion.coords[2] += object->motion.vel.z >> 8;
    if (object == player)
    {
        if (vector_len_approx(object->motion.vel.x >> 8, object->motion.vel.y >> 8, object->motion.vel.z >> 8) < 51)
            damp_vel = 0;
    }
    if (damp_vel)
    {
        object->motion.vel.coords[0] -= object->motion.vel.x >> 5;
        object->motion.vel.coords[1] -= object->motion.vel.y >> 5;
        object->motion.vel.coords[2] -= object->motion.vel.z >> 5;
    }
    if (object->motion.spin == 0)
        return 0;
    is_pal = video_standard;
    spin_angles.vx = (sint16)((sint32)object->motion.spin >> 8);
    spin_angles.vy = 0;
    spin_angles.vz = 0;
    game_font.x = 128;
    game_font.y = 64;
    if (is_pal != 0)
        game_font.y = 68;
    RotMatrix(&spin_angles, &spin_matrix);
    MulMatrix0(&object->col_matrix, &spin_matrix, &spin_matrix);
    matrix_multiply_transposed_right(&spin_matrix, &object->col_matrix, &spin_matrix);
    if (object != object_pool.player)
    {
        if ((object->flags & 0x80000) == 0)
        {
            object->motion.spin -= (uint32)((sint32)object->motion.spin >> 5);
        }
        MulMatrix0(&spin_matrix, &object->rot, &object->rot);
    }
    else
    {
        if ((object->flags & 0x80000) == 0)
        {
            object->motion.spin -= (uint32)((sint32)object->motion.spin >> 4);
        }
        if ((sint32)object->motion.spin < 32)
            object->motion.spin = 0;
        MulMatrix0(&object->rot, &spin_matrix, &object->rot);
    }
    matrix_normalize(&object->rot, 1);
    return 0;
}

sint32 game_set_acceleration_from_basis(GAME_OBJECT *object, uint32 scale)
{
    uint32 product_z;
    FUNCTION_MARKER(0x80081AC8, "GAME.OVL");
    product_z = object->rot.m[2][2] * scale;
    object->motion.acceleration.vx = (sint32)(object->rot.m[0][2] * scale) >> 12;
    object->motion.acceleration.vy = (sint32)(object->rot.m[1][2] * scale) >> 12;
    object->motion.acceleration.vz = (sint32)product_z >> 12;
    return (sint32)product_z >> 12;
}

void game_rotate_object_basis(GAME_OBJECT *object)
{
    const OBJECT_MOTION *motion;
    MATRIX yaw_matrix, pitch_matrix, roll_matrix, yaw_pitch_matrix;
    MATRIX *basis;
    uint32 yaw, pitch, roll;
    FUNCTION_MARKER(0x8009294C, "GAME.OVL");
    motion = &object->motion;
    yaw = motion->angles[OBJECT_YAW];
    if (yaw != 0)
    {
        if (motion->angles[OBJECT_PITCH] != 0)
        {
            roll = motion->angles[OBJECT_ROLL];
            basis = &object->rot;
            matrix_rotate_y(&yaw_matrix, basis, 0 - yaw);
            if (roll != 0)
            {
                matrix_rotate_x(&yaw_pitch_matrix, &yaw_matrix, motion->angles[OBJECT_PITCH]);
                matrix_rotate_z(basis, &yaw_pitch_matrix, 0 - motion->angles[OBJECT_ROLL]);
            }
            else
            {
                matrix_rotate_x(basis, &yaw_matrix, motion->angles[OBJECT_PITCH]);
            }
        }
        else
        {
            roll = motion->angles[OBJECT_ROLL];
            basis = &object->rot;
            matrix_rotate_y(&yaw_matrix, basis, 0 - yaw);
            if (roll != 0)
                matrix_rotate_z(basis, &yaw_matrix, 0 - motion->angles[OBJECT_ROLL]);
            else
                matrix_copy_rot(&object->rot, &yaw_matrix);
        }
    }
    else
    {
        pitch = motion->angles[OBJECT_PITCH];
        if (pitch != 0)
        {
            roll = motion->angles[OBJECT_ROLL];
            basis = &object->rot;
            matrix_rotate_x(&pitch_matrix, basis, pitch);
            if (roll != 0)
                matrix_rotate_z(basis, &pitch_matrix, 0 - motion->angles[OBJECT_ROLL]);
            else
                matrix_copy_rot(&object->rot, &pitch_matrix);
        }
        else
        {
            roll = motion->angles[OBJECT_ROLL];
            if (roll != 0)
            {
                basis = &object->rot;
                matrix_rotate_z(&roll_matrix, basis, 0 - roll);
                matrix_copy_rot(&object->rot, &roll_matrix);
            }
        }
    }
}

void game_set_object_rot(GAME_OBJECT *object, uint32 yaw, uint32 pitch, uint32 roll)
{
    MATRIX yaw_matrix, yaw_pitch_matrix;
    MATRIX *matrix;
    FUNCTION_MARKER(0x80083A7C, "GAME.OVL");
    matrix = &object->rot;
    matrix_set_identity(matrix);
    matrix_rotate_y(&yaw_matrix, matrix, 0 - yaw);
    matrix_rotate_x(&yaw_pitch_matrix, &yaw_matrix, pitch);
    matrix_rotate_z(matrix, &yaw_pitch_matrix, 0 - roll);
}
