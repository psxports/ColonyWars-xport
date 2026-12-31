#include <stdlib.h>

#include "game_functions.h"
#include "hd.h"

CAMERA_STATE camera_state;

void camera_reset_follow(void)
{
    FUNCTION_MARKER(0x80024308, "SLUS_005.43");
    camera_state.follow_flags = 0;
}

void camera_set_target(GAME_OBJECT *object, const struct LOADING_MODEL *loading)
{
    FUNCTION_MARKER(0x80024328, "SLUS_005.43");
    camera_state.target.object = object;
    camera_state.target.loading = loading;
}

uint32 camera_set_follow_distance(uint32 distance, uint32 smooth)
{
    uint32 flags;
    FUNCTION_MARKER(0x80024410, "SLUS_005.43");
    flags = camera_state.follow_flags;
    camera_state.follow_distance = distance;
    camera_state.smooth_follow = smooth;
    flags |= 2;
    camera_state.follow_flags = flags;
    return flags;
}

OBJECT_MOTION *camera_set_pos(const VECTOR *pos)
{
    FUNCTION_MARKER(0x80024494, "SLUS_005.43");
    OBJECT_MOTION *camera;
    uint32 y, z;
    y = pos->vy;
    z = pos->vz;
    camera = camera_state.active;
    camera_state.x = pos->vx;
    camera_state.y = y;
    camera_state.z = z;
    camera->acceleration.vx = 0;
    camera->acceleration.vy = 0;
    camera->acceleration.vz = 0;
    return camera;
}

uint32 camera_lock_up(void)
{
    uint32 flags;
    FUNCTION_MARKER(0x80024438, "SLUS_005.43");
    flags = camera_state.follow_flags | 0x20;
    camera_state.follow_flags = flags;
    return flags;
}

void camera_set_up(uint32 x, uint32 y, uint32 z)
{
    FUNCTION_MARKER(0x80024570, "SLUS_005.43");
    camera_state.up.vx = x;
    camera_state.up.vy = y;
    camera_state.up.vz = z;
}

uint32 camera_build_axes(VECTOR *forward_input, VECTOR *up_input)
{
    VECTOR forward;
    VECTOR up;
    VECTOR right;
    VECTOR vertical;
    sint32 width;
    sint32 scaled_x;
    sint32 scaled_y;
    sint32 scaled_z;
    uint32 scaled_component;
    FUNCTION_MARKER(0x800234E0, "SLUS_005.43");
    vector_normalize(forward_input, &forward);
    vector_normalize(up_input, &up);
    OuterProduct12(&forward, &up, &right);
    vector_normalize(&right, &right);
    OuterProduct12(&forward, &right, &vertical);
    vector_normalize(&vertical, &vertical);
    camera_state.view.m[0][0] = (sint16)right.vx;
    camera_state.view.m[0][1] = (sint16)right.vy;
    camera_state.view.m[0][2] = (sint16)right.vz;
    camera_state.view.m[1][1] = (sint16)vertical.vy;
    width = video_view.width;
    camera_state.view.m[1][0] = (sint16)vertical.vx;
    camera_state.view.m[1][2] = (sint16)vertical.vz;
    camera_state.view.m[2][0] = (sint16)forward.vx;
    camera_state.view.m[2][1] = (sint16)forward.vy;
    camera_state.view.m[2][2] = (sint16)forward.vz;
    if (width == 320)
        return 1;
    if (width < 321)
    {
        if (width != 256)
            return 0x66660000;
        scaled_x = (sint16)right.vx * 4;
        scaled_y = (sint16)right.vy * 4;
        scaled_z = (sint16)right.vz * 4;
    }
    else if (width == 512)
    {
        scaled_x = (sint16)right.vx * 8;
        scaled_y = (sint16)right.vy * 8;
        scaled_z = (sint16)right.vz * 8;
    }
    else
    {
        scaled_component = (uint32)right.vx << 1;
        if (width != 640)
            return scaled_component;
        camera_state.view.m[0][0] = (sint16)scaled_component;
        camera_state.view.m[0][1] = (sint16)((uint32)right.vy << 1);
        scaled_component = (uint32)right.vz << 1;
        camera_state.view.m[0][2] = (sint16)scaled_component;
        return scaled_component;
    }
    camera_state.view.m[0][0] = (sint16)(scaled_x / 5);
    camera_state.view.m[0][1] = (sint16)(scaled_y / 5);
    scaled_component = scaled_z / 5;
    camera_state.view.m[0][2] = (sint16)scaled_component;
    return scaled_component;
}

static uint32 camera_follow_target(void)
{
    const uint32 *camera_coords;
    VECTOR dir;
    GAME_OBJECT *object;
    OBJECT_MOTION *camera;
    uint32 basis_selector;
    uint32 pos_x, pos_y, pos_z;
    uint32 up_x, up_y, up_z;
    uint32 forward_x, forward_y, forward_z;
    uint32 vertical_x, vertical_y, vertical_z;
    uint32 follow_x, follow_y, follow_z;
    uint32 up_delta_x, up_delta_y, up_delta_z;
    uint32 player_y, player_z;
    uint32 prev_x, prev_y, prev_z;
    uint32 dx, dy, dz;
    sint32 axis_mag;
    FUNCTION_MARKER(0x800236B0, "SLUS_005.43");
    object = object_pool.player;
    camera_state.basis_selector = 0x155C;
    camera_state.active = camera_state.follow_camera;
    camera_state.subject.object = object;
    camera_state.subject.loading = NULL;
    if (camera_state.alternate_follow)
    {
        pos_x = object->motion.coords[0];
        pos_y = object->motion.coords[1];
        pos_z = object->motion.coords[2];
        forward_x = object->rot.m[2][0];
        forward_y = object->rot.m[2][1];
        camera_state.x = pos_x;
        pos_x += forward_x;
        camera_state.y = pos_y;
        pos_y += forward_y;
        forward_z = object->rot.m[2][2];
        vertical_x = (uint16)object->rot.m[1][0];
        camera_state.z = pos_z;
        camera_state.x = pos_x;
        pos_z += forward_z;
        pos_x -= (uint32)((sint16)vertical_x >> 2);
        vertical_y = (uint16)object->rot.m[1][1];
        vertical_z = (uint16)object->rot.m[1][2];
        camera_state.y = pos_y;
        camera_state.z = pos_z;
        camera_state.x = pos_x;
        pos_y -= (uint32)((sint16)vertical_y >> 2);
        pos_z -= (uint32)((sint16)vertical_z >> 2);
        camera_state.y = pos_y;
        camera_state.z = pos_z;
    }
    else
    {
        follow_x = object->rot.m[2][0] >> 2;
        follow_y = object->rot.m[2][1] >> 2;
        follow_z = object->rot.m[2][2] >> 2;
        follow_x += object->rot.m[1][0] >> 3;
        follow_y += object->rot.m[1][1] >> 3;
        pos_x = camera_state.x;
        follow_z += object->rot.m[1][2] >> 3;
        pos_x += (uint32)((sint32)(object->motion.coords[0] - (follow_x << 2) - pos_x) >> 2);
        player_y = object->motion.coords[1];
        camera_state.x = pos_x;
        pos_y = camera_state.y;
        pos_y += (uint32)((sint32)(player_y - (follow_y << 2) - pos_y) >> 2);
        player_z = object->motion.coords[2];
        camera_state.y = pos_y;
        pos_z = camera_state.z;
        pos_z += (uint32)((sint32)(player_z - (follow_z << 2) - pos_z) >> 2);
        camera_state.z = pos_z;
    }
    object = camera_state.subject.object;
    dx = object->motion.coords[0] - camera_state.x;
    dy = object->motion.coords[1] - camera_state.y;
    dz = object->motion.coords[2] - camera_state.z;
    if (camera_state.alternate_follow)
    {
        dx -= (uint32)((sint16)(uint32)((uint16)(camera_state.basis_selector == 0x155C ? object->rot.m[2][0] : object->rot.m[0][2])) >> 1);
        dy -= (uint32)((sint16)(uint32)((uint16)(camera_state.basis_selector == 0x155C ? object->rot.m[2][1] : object->rot.m[1][2])) >> 1);
        dz -= object->rot.m[2][2] >> 1;
    }
    else
    {
        dx += (camera_state.basis_selector == 0x155C ? object->rot.m[2][0] : object->rot.m[0][2]);
        dz += object->rot.m[2][2];
        dy += (camera_state.basis_selector == 0x155C ? object->rot.m[2][1] : object->rot.m[1][2]);
    }
    for (;;)
    {
        axis_mag = dx;
        if (axis_mag < 0)
            axis_mag = 0u - axis_mag;
        if (axis_mag < 32001)
        {
            axis_mag = dy;
            if (axis_mag < 0)
                axis_mag = 0u - axis_mag;
            if (axis_mag < 32001)
            {
                axis_mag = dz;
                if (axis_mag < 0)
                    axis_mag = 0u - axis_mag;
                if (axis_mag < 32001)
                    break;
            }
        }
        dx = (sint32)dx >> 1;
        dy = (sint32)dy >> 1;
        dz = (sint32)dz >> 1;
    }
    camera = camera_state.active;
    pos_x = camera_state.x;
    pos_y = camera_state.y;
    pos_z = camera_state.z;
    camera_coords = camera->coords;
    prev_x = camera_coords[0];
    prev_y = camera_coords[1];
    prev_z = camera_coords[2];
    camera->coords[0] = pos_x;
    camera->coords[1] = pos_y;
    camera->coords[2] = pos_z;
    camera->acceleration.vx = pos_x - prev_x;
    camera->vel.x = ((uint32)camera->acceleration.vx) << 8;
    camera->acceleration.vy = pos_y - prev_y;
    camera->acceleration.vz = pos_z - prev_z;
    camera->vel.z = ((uint32)camera->acceleration.vz) << 8;
    camera->vel.y = ((uint32)camera->acceleration.vy) << 8;
    basis_selector = camera_state.basis_selector;
    dir.vx = dx;
    dir.vy = dy;
    dir.vz = dz;
    object = basis_selector == 0x155C ? object_pool.player_view : camera_state.subject.object;
    up_delta_x = -object->rot.m[0][1];
    up_delta_y = -object->rot.m[1][1];
    up_delta_z = -object->rot.m[2][1];
    up_x = camera_state.up.vx;
    up_y = camera_state.up.vy;
    up_z = camera_state.up.vz;
    up_delta_x -= up_x;
    up_delta_y -= up_y;
    up_delta_z -= up_z;
    up_x += (uint32)((sint32)up_delta_x >> 4);
    up_y += (uint32)((sint32)up_delta_y >> 4);
    up_z += (uint32)((sint32)up_delta_z >> 4);
    camera_state.up.vx = up_x;
    camera_state.up.vy = up_y;
    camera_state.up.vz = up_z;
    camera_build_axes(&dir, &camera_state.up);
    return camera_apply_vertical_scale();
}

uint32 camera_apply_vertical_scale(void)
{
    uint32 factor;
    uint32 vertical_x;
    uint32 basis[9];
    FUNCTION_MARKER(0x8002C548, "SLUS_005.43");
    if (video_standard)
    {
        vertical_x = camera_state.view.m[1][0];
        factor = video_pal_scale_numerator;
        vertical_x *= factor;
        camera_state.view.m[1][0] = (sint16)((sint32)vertical_x / 240);
        camera_state.view.m[1][1] = (sint16)((sint32)((uint32)camera_state.view.m[1][1] * factor) / 240);
        camera_state.view.m[1][2] = (sint16)((sint32)((uint32)camera_state.view.m[1][2] * factor) / 240);
    }
    basis[0] = (uint16)camera_state.view.m[0][0];
    basis[1] = (uint16)camera_state.view.m[1][0];
    basis[2] = (uint16)camera_state.view.m[2][0];
    basis[3] = (uint16)camera_state.view.m[0][1];
    basis[4] = (uint16)camera_state.view.m[1][1];
    basis[5] = (uint16)camera_state.view.m[2][1];
    basis[6] = (uint16)camera_state.view.m[0][2];
    basis[7] = (uint16)camera_state.view.m[1][2];
    basis[8] = (uint16)camera_state.view.m[2][2];
    camera_state.render.m[0][0] = (sint16)basis[0];
    camera_state.render.m[1][0] = (sint16)basis[1];
    camera_state.render.m[2][0] = (sint16)basis[2];
    camera_state.render.m[0][1] = (sint16)basis[3];
    camera_state.render.m[1][1] = (sint16)basis[4];
    camera_state.render.m[2][1] = (sint16)basis[5];
    camera_state.render.m[0][2] = (sint16)basis[6];
    camera_state.render.m[1][2] = (sint16)basis[7];
    camera_state.render.m[2][2] = (sint16)basis[8];
    SetRotMatrix(&camera_state.render);
    SetLightMatrix(&lighting.matrix);
    return basis[0];
}

static void camera_follow_up(const MATRIX *matrix)
{
    uint32 up_x, up_y, up_z;
    uint32 up_delta_x, up_delta_y, up_delta_z;

    up_delta_x = -matrix->m[0][1];
    up_delta_y = -matrix->m[1][1];
    up_delta_z = -matrix->m[2][1];
    if (!(camera_state.follow_flags & 0x20))
    {
        up_x = camera_state.up.vx;
        up_y = camera_state.up.vy;
        up_z = camera_state.up.vz;
        up_delta_x -= up_x;
        up_delta_y -= up_y;
        up_delta_z -= up_z;
        up_x += (uint32)((sint32)up_delta_x >> 4);
        up_y += (uint32)((sint32)up_delta_y >> 4);
        up_z += (uint32)((sint32)up_delta_z >> 4);
        camera_state.up.vx = up_x;
        camera_state.up.vy = up_y;
        camera_state.up.vz = up_z;
    }
}

uint32 camera_update_modes(void)
{
    const uint32 *camera_coords;
    const MATRIX *matrix;
    const LOADING_MODEL *loading;
    VECTOR dir;
    GAME_OBJECT *object;
    GAME_OBJECT *src;
    OBJECT_MOTION *camera;
    uint32 forward_x_product;
    uint32 target_x, target_y, target_z;
    uint32 pos_x, pos_y, pos_z;
    uint32 eye_y, eye_z, subject_z;
    uint32 follow_x, follow_y, follow_z;
    uint32 ref_offset_x, ref_offset_y, ref_offset_z;
    GAME_OBJECT *player_object;
    uint32 prev_x, prev_y, prev_z;
    uint32 dx, dy, dz;
    sint32 axis_mag;
    FUNCTION_MARKER(0x80023B34, "SLUS_005.43");
    dx = 0;
    dy = 0;
    dz = 0;
    object = camera_state.target.object;
    loading = camera_state.target.loading;
    camera_state.active = &camera_state.follow_motion;
    camera_state.subject = camera_state.target;
    if (camera_state.follow_flags & 2)
    {
        matrix = loading ? &loading->matrix : &object->rot;
        forward_x_product = matrix->m[0][2];
        forward_x_product *= camera_state.follow_distance;
        follow_x = (sint32)forward_x_product >> 12;
        follow_y = (sint32)((uint32)matrix->m[1][2] * camera_state.follow_distance) >> 12;
        follow_z = (sint32)((uint32)matrix->m[2][2] * camera_state.follow_distance) >> 12;
        follow_x += (uint32)((sint32)((uint32)matrix->m[0][1] * camera_state.follow_distance) >> 13);
        follow_y += (uint32)((sint32)((uint32)matrix->m[1][1] * camera_state.follow_distance) >> 13);
        follow_z += (uint32)((sint32)((uint32)matrix->m[2][1] * camera_state.follow_distance) >> 13);
        if (camera_state.snap_requested)
        {
            target_x = (loading ? loading->pos.x : object->motion.coords[0]);
            target_y = (loading ? loading->pos.y : object->motion.coords[1]);
            target_z = (loading ? loading->pos.z : object->motion.coords[2]);
            camera_state.snap_requested = 0;
            camera_state.x = target_x - follow_x;
            camera_state.y = target_y - follow_y;
            camera_state.z = target_z - follow_z;
        }
        else
        {
            dx = (sint32)((loading ? loading->pos.x : object->motion.coords[0]) - follow_x - camera_state.x) >> 2;
            dy = (sint32)((loading ? loading->pos.y : object->motion.coords[1]) - follow_y - camera_state.y) >> 2;
            dz = (sint32)((loading ? loading->pos.z : object->motion.coords[2]) - follow_z - camera_state.z) >> 2;
            if (camera_state.smooth_follow)
            {
                camera_state.x += dx;
                camera_state.y += dy;
                camera_state.z += dz;
            }
        }
        if (camera_state.follow_flags & 4)
        {
            src = camera_state.reference;
            object = camera_state.subject.object;
            ref_offset_x = src->motion.coords[0] - (loading ? loading->pos.x : object->motion.coords[0]);
            ref_offset_x = (sint32)(ref_offset_x << 6) >> 8;
            ref_offset_y = src->motion.coords[1] - (loading ? loading->pos.y : object->motion.coords[1]);
            ref_offset_y = (sint32)(ref_offset_y << 6) >> 8;
            ref_offset_z = src->motion.coords[2] - (loading ? loading->pos.z : object->motion.coords[2]);
            ref_offset_z = (sint32)(ref_offset_z << 6) >> 8;
            dx = ref_offset_x + (loading ? loading->pos.x : object->motion.coords[0]) - camera_state.x;
            dy = ref_offset_y + (loading ? loading->pos.y : object->motion.coords[1]) - camera_state.y;
            dz = ref_offset_z + (loading ? loading->pos.z : object->motion.coords[2]) - camera_state.z;
        }
        else
        {
            object = camera_state.subject.object;
            dx = (loading ? loading->pos.x : object->motion.coords[0]) - camera_state.x;
            dy = (loading ? loading->pos.y : object->motion.coords[1]) - camera_state.y;
            dz = (loading ? loading->pos.z : object->motion.coords[2]) - camera_state.z;
        }
        object = camera_state.subject.object;
        src = object;
        if (object == object_pool.player)
            src = object_pool.player_view;
        matrix = loading ? &loading->matrix : &src->rot;
        camera_follow_up(matrix);
    }
    if (camera_state.follow_flags & 0x10)
    {
        src = camera_state.eye_object;
        object = camera_state.subject.object;
        eye_y = src->motion.coords[1];
        dx = (loading ? loading->pos.x : object->motion.coords[0]) - src->motion.coords[0];
        dy = (loading ? loading->pos.y : object->motion.coords[1]) - eye_y;
        eye_z = src->motion.coords[2];
        subject_z = (loading ? loading->pos.z : object->motion.coords[2]);
        player_object = object_pool.player;
        camera_state.x = src->motion.coords[0];
        camera_state.y = eye_y;
        camera_state.z = eye_z;
        dz = subject_z - eye_z;
        src = object;
        if (object == player_object)
            src = object_pool.player_view;
        matrix = loading ? &loading->matrix : &src->rot;
        camera_follow_up(matrix);
    }
    if (camera_state.follow_flags == 0 || camera_state.follow_flags == 8)
    {
        if (camera_state.follow_flags == 0)
        {
            object = camera_state.subject.object;
            dx = (loading ? loading->pos.x : object->motion.coords[0]) - camera_state.x;
            dy = (loading ? loading->pos.y : object->motion.coords[1]) - camera_state.y;
            dz = (loading ? loading->pos.z : object->motion.coords[2]) - camera_state.z;
        }
        else
        {
            dx = camera_state.focus->vx - camera_state.x;
            dy = camera_state.focus->vy - camera_state.y;
            object = camera_state.subject.object;
            dz = camera_state.focus->vz - camera_state.z;
        }
        src = object;
        if (object == object_pool.player)
            src = object_pool.player_view;
        matrix = loading ? &loading->matrix : &src->rot;
        camera_follow_up(matrix);
    }
    for (;;)
    {
        axis_mag = dx;
        if (axis_mag < 0)
            axis_mag = 0u - axis_mag;
        if (axis_mag < 16001)
        {
            axis_mag = dy;
            if (axis_mag < 0)
                axis_mag = 0u - axis_mag;
            if (axis_mag < 16001)
            {
                axis_mag = dz;
                if (axis_mag < 0)
                    axis_mag = 0u - axis_mag;
                if (axis_mag < 16001)
                    break;
            }
        }
        dx = (sint32)dx >> 1;
        dy = (sint32)dy >> 1;
        dz = (sint32)dz >> 1;
    }
    camera = camera_state.active;
    pos_x = camera_state.x;
    pos_y = camera_state.y;
    pos_z = camera_state.z;
    camera_coords = camera->coords;
    prev_x = camera_coords[0];
    prev_y = camera_coords[1];
    prev_z = camera_coords[2];
    camera->coords[0] = pos_x;
    camera->coords[1] = pos_y;
    camera->coords[2] = pos_z;
    camera->acceleration.vx = pos_x - prev_x;
    camera->vel.x = ((uint32)camera->acceleration.vx) << 8;
    camera->acceleration.vz = pos_z - prev_z;
    camera->acceleration.vy = pos_y - prev_y;
    camera->vel.z = ((uint32)camera->acceleration.vz) << 8;
    camera->vel.y = ((uint32)camera->acceleration.vy) << 8;
    dir.vx = dx;
    dir.vy = dy;
    dir.vz = dz;
    camera_build_axes(&dir, &camera_state.up);
    return camera_apply_vertical_scale();
}

static uint32 camera_from_transform(OBJECT_MOTION *transform)
{
    OBJECT_MOTION *camera;
    FUNCTION_MARKER(0x8002C0F8, "SLUS_005.43");
    matrix_from_angles(&camera_state.view, transform->vel.coords);
    camera = camera_state.active;
    camera->coords[0] = transform->coords[0];
    camera->coords[1] = transform->coords[1];
    camera->coords[2] = transform->coords[2];
    return camera_apply_vertical_scale();
}

static uint32 camera_build_look_view(const OBJECT_MOTION *object, uint32 x, uint32 y, uint32 z, uint32 sq_x, uint32 sq_z)
{
    uint32 sx;
    uint32 cx;
    uint32 sy;
    uint32 cy;
    uint32 sz;
    uint32 cz;
    sint32 horizontal_len;
    sint32 len;

    horizontal_len = SquareRoot0((sint32)(sq_x + sq_z));
    len = SquareRoot0((sint32)(sq_x + y * y + sq_z));
    if (horizontal_len <= 0)
        horizontal_len = 4096;
    if (len <= 0)
        len = 4096;
    sx = (sint32)(x - (x << 12)) / horizontal_len;
    cx = (sint32)((z << 12) - z) / horizontal_len;
    cy = (sint32)(((uint32)horizontal_len << 12) - (uint32)horizontal_len) / len;
    sy = (sint32)(y - (y << 12)) / len;
    sz = 0u - angle_s(object->angles[OBJECT_ROLL]);
    cz = angle_c(object->angles[OBJECT_ROLL]);
    matrix_from_trigonometry(&camera_state.view, sx, cx, sy, cy, sz, cz);
    return camera_apply_vertical_scale();
}

static uint32 camera_from_dir(OBJECT_MOTION *object)
{
    uint32 x;
    uint32 y;
    uint32 z;
    OBJECT_MOTION *camera;
    FUNCTION_MARKER(0x8002C158, "SLUS_005.43");
    x = object->prev_pos.vx;
    z = object->prev_pos.vz;
    camera = camera_state.active;
    y = object->prev_pos.vy;
    camera->coords[0] = object->coords[0];
    camera->coords[1] = object->coords[1];
    camera->coords[2] = object->coords[2];
    return camera_build_look_view(object, x, y, z, x * x, z * z);
}

static uint32 camera_look_at_object_point(OBJECT_MOTION *object)
{
    const uint32 *object_coords;
    uint32 x;
    uint32 z;
    uint32 pos_y;
    uint32 target_y;
    OBJECT_MOTION *camera;
    FUNCTION_MARKER(0x8002C348, "SLUS_005.43");
    x = object->prev_pos.vx;
    object_coords = object->coords;
    x -= object_coords[0];
    z = object->prev_pos.vz - object_coords[2];
    target_y = object->prev_pos.vy;
    pos_y = object_coords[1];
    camera = camera_state.active;
    camera->coords[0] = object_coords[0];
    camera->coords[1] = object->coords[1];
    camera->coords[2] = object->coords[2];
    return camera_build_look_view(object, x, target_y - pos_y, z, x * x, z * z);
}

uint32 camera_dispatch(void)
{
    uint32 mode;
    FUNCTION_MARKER(0x8002C6E4, "SLUS_005.43");
    mode = camera_state.mode;
    FUNCTION_MARKER(0x8002C6EC, "SLUS_005.43");
    switch (mode)
    {
        case 1:
            return camera_look_at_object_point(camera_state.active);
        case 2:
            return camera_from_dir(camera_state.active);
        case 3:
            return camera_apply_vertical_scale();
        case 4:
            return camera_follow_target();
        case 5:
            return camera_update_modes();
        default:
            return camera_from_transform(camera_state.active);
    }
}

uint32 camera_set_target_pair(GAME_OBJECT *object, GAME_OBJECT *reference)
{
    uint32 flags;
    FUNCTION_MARKER(0x80024338, "SLUS_005.43");
    flags = camera_state.follow_flags;
    camera_state.target.object = object;
    camera_state.target.loading = NULL;
    camera_state.reference = reference;
    flags |= 4;
    camera_state.follow_flags = flags;
    return flags;
}

uint32 camera_set_eye_object(GAME_OBJECT *object)
{
    uint32 flags;
    FUNCTION_MARKER(0x80024454, "SLUS_005.43");
    flags = camera_state.follow_flags;
    camera_state.eye_object = object;
    flags |= 0x10;
    camera_state.follow_flags = flags;
    return flags;
}

uint32 camera_set_focus(const VECTOR *point)
{
    uint32 flags;
    FUNCTION_MARKER(0x80024474, "SLUS_005.43");
    flags = camera_state.follow_flags;
    camera_state.focus = point;
    flags |= 8;
    camera_state.follow_flags = flags;
    return flags;
}

uint32 camera_apply_translation(const VECTOR *translation)
{
    FUNCTION_MARKER(0x800244D0, "SLUS_005.43");
    OBJECT_MOTION *camera;
    uint32 pos_component;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 vel_component;
    camera = camera_state.active;
    x = translation->vx;
    y = translation->vy;
    z = translation->vz;
    camera->acceleration.vx = ((uint32)translation->vx);
    camera->acceleration.vy = ((uint32)translation->vy);
    camera->acceleration.vz = ((uint32)translation->vz);
    pos_component = camera_state.x;
    vel_component = translation->vx;
    pos_component += x;
    camera_state.x = pos_component;
    pos_component = camera_state.y;
    camera->vel.x = vel_component;
    vel_component = translation->vy;
    pos_component += y;
    camera_state.y = pos_component;
    pos_component = camera_state.z;
    camera->vel.y = vel_component;
    vel_component = translation->vz;
    pos_component += z;
    camera_state.z = pos_component;
    camera->vel.z = vel_component;
    return pos_component;
}

uint32 camera_request_snap(void)
{
    FUNCTION_MARKER(0x8002455C, "SLUS_005.43");
    camera_state.snap_requested = 1;
    return 1;
}

static void camera_scale_cockpit(MATRIX *matrix, const MATRIX *src)
{
    uint32 vertical_x, pal_mode, pal_scale;

    matrix_copy_rot(matrix, src);
    matrix->m[0][0] = (sint16)((uint32)(matrix->m[0][0] * 8 / 5));
    pal_mode = video_standard;
    matrix->m[0][1] = (sint16)((uint32)(matrix->m[0][1] * 8 / 5));
    matrix->m[0][2] = (sint16)((uint32)(matrix->m[0][2] * 8 / 5));
    if (pal_mode != 0)
    {
        vertical_x = matrix->m[1][0];
        pal_scale = video_pal_scale_numerator;
        vertical_x *= pal_scale;
        matrix->m[1][0] = (sint16)((sint32)vertical_x / 240);
        matrix->m[1][1] = (sint16)((sint32)(matrix->m[1][1] * pal_scale) / 240);
        matrix->m[1][2] = (sint16)((sint32)(matrix->m[1][2] * pal_scale) / 240);
    }
}

static void camera_draw_cockpit(GAME_OBJECT *object)
{
    GAME_OBJECT *player;
    uint32 r, g, b, show_cockpit, light_component;
    uint32 thrust, thrust_x, thrust_y, thrust_z, yaw_offset, roll_offset;
    sint32 mode;
    VECTOR pos;
    SVECTOR angles;
    MATRIX delta_matrix, light_matrix;
    MATRIX cockpit = {0}, instruments = {0};
    mode = camera_state.mode;
    FUNCTION_MARKER(0x80081D8C, "GAME.OVL");
    if (mode < 4 && game_flight.cockpit_enabled == 1 && (scr_flash.weapon_r != 0 || scr_flash.weapon_g != 0 || scr_flash.weapon_b != 0))
    {
        r = scr_flash.weapon_r;
        g = scr_flash.weapon_g;
        b = scr_flash.weapon_b;
        r += lighting.background[0];
        g += lighting.background[1];
        b += lighting.background[2];
        SetBackColor(r < 256 ? r : 255, g < 256 ? g : 255, b < 256 ? b : 255);
    }
    if (camera_state.alternate_follow != 0 || game_flight.sequence.control_mode != 0)
        return;
    if (((sint32)camera_state.mode) >= 4)
    {
        if (camera_state.subject.loading || camera_state.subject.object != object_pool.player)
            return;
        show_cockpit = 0;
    }
    else
    {
        show_cockpit = game_flight.cockpit_enabled;
    }
    if (show_cockpit == 0)
    {
        game_flight.pitch.view_offset = 0;
        game_flight.yaw.view_offset = 0;
        game_flight.roll.view_offset = 0;
        game_flight.view_thrust = 0;
    }
    matrix_apply_transposed(&object->rot, &object->task_offset, &pos);
    object->motion.coords[0] = pos.vx;
    object->motion.coords[1] = pos.vy;
    object->motion.coords[2] = pos.vz;
    camera_scale_cockpit(&cockpit, &object->rot);
    if (camera_state.mode == 3 && game_flight.cockpit_enabled == 1)
    {
        thrust = game_flight.view_thrust >> 1;
        thrust_x = cockpit.m[2][0] * thrust;
        thrust_y = cockpit.m[2][1] * thrust;
        thrust_z = cockpit.m[2][2] * thrust;
        game_flight.view_thrust = thrust;
        camera_state.render.t[0] = object->motion.coords[0] + ((sint32)thrust_x >> 10);
        camera_state.render.t[1] = object->motion.coords[1] + ((sint32)thrust_y >> 10);
        camera_state.render.t[2] = object->motion.coords[2] + ((sint32)thrust_z >> 10);
    }
    else
    {
        camera_state.render.t[0] = object->motion.coords[0];
        camera_state.render.t[1] = object->motion.coords[1];
        camera_state.render.t[2] = object->motion.coords[2];
    }
    SetTransMatrix(&camera_state.render);
    roll_offset = game_flight.roll.view_offset;
    angles.vx = (sint16)((sint32)((uint32)game_flight.pitch.view_offset) >> 8);
    yaw_offset = game_flight.yaw.view_offset;
    angles.vz = (sint16)((sint32)roll_offset >> 8);
    angles.vy = (sint16)((sint32)yaw_offset >> 8);
    RotMatrix(&angles, &delta_matrix);
    MulMatrix0(&cockpit, &delta_matrix, &cockpit);
    camera_scale_cockpit(&instruments, &object->rot);
    angles.vx = (sint16)(angles.vx >> 1);
    angles.vy = (sint16)(angles.vy >> 1);
    angles.vz = (sint16)(angles.vz >> 1);
    RotMatrix(&angles, &delta_matrix);
    MulMatrix0(&instruments, &delta_matrix, &instruments);
    player = object_pool.player;
    light_matrix.m[0][0] = player->rot.m[0][0];
    light_matrix.m[1][0] = player->rot.m[0][1];
    light_matrix.m[2][0] = player->rot.m[0][2];
    light_matrix.m[0][1] = player->rot.m[1][0];
    light_matrix.m[1][1] = player->rot.m[1][1];
    light_matrix.m[2][1] = player->rot.m[1][2];
    light_matrix.m[0][2] = player->rot.m[2][0];
    light_component = (uint16)player->rot.m[2][1];
    mesh_draw_state.prim_flags = 0;
    light_matrix.m[1][2] = (sint16)light_component;
    light_component = (uint16)player->rot.m[2][2];
    mesh_draw_state.depth_mode = 0xFFFFFFFF;
    light_matrix.m[2][2] = (sint16)light_component;
    MulMatrix0(&lighting.dir_matrix, &light_matrix, &light_matrix);
    SetLightMatrix(&light_matrix);
    SetRotMatrix(&cockpit);
    if (hd_active())
        hd_cockpit_view(&object->rot, &camera_state.render);
    hud_draw_flight(&cockpit, &camera_state.render, &instruments);
    r = lighting.background[0];
    g = lighting.background[1];
    b = lighting.background[2];
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetBackColor(r, g, b);
    scr_flash.weapon_r = 0;
    scr_flash.weapon_g = 0;
    scr_flash.weapon_b = 0;
}

GAME_OBJECT *camera_create_cockpit(void)
{
    const MODEL_GEOMETRY *mesh;
    GAME_OBJECT *object;
    uint32 craft_idx, model_idx;
    FUNCTION_MARKER(0x8008246C, "GAME.OVL");
    object = object_create(0, 0, 0, 300, 0);
    craft_idx = game_flight.craft_idx;
    object->model_idx = player_craft[craft_idx].view_model;
    model_idx = player_craft[craft_idx].view_model;
    XASSERT(model_idx < MODEL_CAPACITY);
    mesh = &model_table.recs[model_idx].mesh;
    object->draw = (OBJECT_CALLBACK){camera_draw_cockpit, NULL, NULL};
    object->docking_dir[2] = (uint16)-1240;
    object->docking_dir[0] = 0;
    object->task_coords[0] = 0;
    object->docking_dir[1] = 0;
    object->task_coords[1] = 0;
    object->task_coords[2] = 0 - 1240u;
    object->mesh = mesh;
    return object;
}

uint32 camera_cycle_view(void)
{
    sint32 view_idx, mode;
    GAME_OBJECT *player;
    FUNCTION_MARKER(0x80082530, "GAME.OVL");
    view_idx = ((sint16)disp_options.view_mode) + 1;
    view_idx %= 3;
    mode = camera_state.mode;
    disp_options.view_mode = (uint16)view_idx;
    if (mode >= 4)
    {
        camera_state.mode = 3;
        game_flight.cockpit_enabled = 1;
        return 1;
    }
    if (game_flight.cockpit_enabled == 1)
    {
        game_flight.cockpit_enabled = 0;
    }
    else
    {
        player = object_pool.player;
        camera_state.mode = 4;
        camera_state.subject.object = player;
        camera_state.subject.loading = NULL;
    }
    return 4;
}

static void camera_update_tmp(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x8007A770, "GAME.OVL");
    matrix_normalize(&object->rot, 1);
    camera_state.mode = 1;
    camera_state.active = &object->motion;
    game_update_object_movement(object);
    object->action_timer -= 1;
}

GAME_OBJECT *camera_create_tmp(GAME_OBJECT *owner, uint32 duration)
{
    GAME_OBJECT *object;
    uint32 random_pitch, random_yaw, yaw, pitch;
    FUNCTION_MARKER(0x8007A6BC, "GAME.OVL");
    object = object_create(0, owner->motion.coords[0], owner->motion.coords[1], owner->motion.coords[2], 0);
    object->target.object = owner;
    random_pitch = random_between(-1024, 1024);
    object->motion.angles[OBJECT_PITCH] = random_pitch;
    random_yaw = random_between(0, 4095);
    object->motion.angles[OBJECT_YAW] = random_yaw;
    game_set_acceleration_from_basis(object, 200);
    object->update = (OBJECT_CALLBACK){camera_update_tmp, NULL, NULL};
    yaw = object->motion.angles[OBJECT_YAW];
    pitch = object->motion.angles[OBJECT_PITCH];
    object->motion.angles[OBJECT_ROLL] = 0;
    object->action_timer = duration;
    object->motion.angles[OBJECT_YAW] = yaw + 2048;
    object->motion.angles[OBJECT_PITCH] = 0 - pitch;
    return object;
}

static void camera_update_shake(GAME_OBJECT *object)
{
    uint32 remaining, mag, jitter, x, y;
    FUNCTION_MARKER(0x800A2D3C, "GAME.OVL");
    remaining = object->action_timer - 1;
    object->action_timer = remaining;
    if ((sint32)remaining < 0)
    {
        x = video_view.center_x;
        y = video_view.center_y;
        video_view.geom_x = x;
        video_view.geom_y = y;
        system_set_proj_offset((sint32)x, (sint32)y);
        object_mark_for_removal(object);
        scene_state.camera_shake = NULL;
    }
    else
    {
        mag = object->action.shake_mag;
        jitter = random_between((sint32)(0 - mag), (sint32)mag);
        mag = object->action.shake_mag;
        video_view.geom_x = video_view.center_x + jitter;
        jitter = random_between((sint32)(0 - mag), (sint32)mag);
        y = video_view.center_y;
        y += jitter;
        video_view.geom_y = y;
        system_set_proj_offset((sint32)((uint32)video_view.geom_x), (sint32)y);
    }
}

GAME_OBJECT *camera_start_shake(uint32 mag, uint32 duration)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800A2CC4, "GAME.OVL");
    if (scene_state.camera_shake == NULL)
    {
        object = object_create(0, 0, 0, 0, 0);
        scene_state.camera_shake = object;
    }
    object = scene_state.camera_shake;
    object->update = (OBJECT_CALLBACK){camera_update_shake, NULL, NULL};
    object->action_timer = duration;
    object->action.shake_mag = mag;
    return object;
}

static uint32 camera_divide_docking_step(uint32 numerator, sint32 denominator)
{
    if (denominator == 0)
        trap(7);
    if (denominator == -1 && numerator == 0x80000000)
        trap(0x5D);
    return (uint32)((sint64)(sint32)numerator / denominator);
}

void camera_update_docking(GAME_OBJECT *object)
{
    GAME_OBJECT *view = object_pool.player_view;
    CARRIER_BAY *bay;
    GAME_OBJECT *carrier;
    uint32 stage, restore_follow, camera_phase;
    uint32 approach_step, remaining, offset_coord, carrier_right_y;
    uint32 camera_coord, prev_coord, target_yaw, target_pitch;
    uint32 goal_x, goal_y, goal_z;
    uint32 step_x, step_y, step_z;
    uint32 carrier_dir_x, carrier_dir_y, carrier_dir_z;
    uint32 distance;
    sint32 step_len, carrier_distance;
    VECTOR camera_pos;
    uint32 camera_ready = 0;
    FUNCTION_MARKER(0x80086124, "GAME.OVL");
    camera_set_up(-view->rot.m[0][1], -view->rot.m[1][1], -view->rot.m[2][1]);
    stage = object->action_state;
    carrier = object->task_target.object;
    bay = object->action_bay;
    if ((sint32)stage < 3)
    {
        game_steer_to_target_offset(object, carrier, &bay->center, 0);
        target_pitch = target_geometry.pitch;
        target_yaw = target_geometry.yaw;
        object->motion.angles[OBJECT_PITCH] = target_pitch;
        stage = object->action_state;
        object->motion.angles[OBJECT_ROLL] = 0;
        object->motion.angles[OBJECT_YAW] = target_yaw;
        if (stage == 1)
        {
            object->motion.desired_speed = 0xFA00;
            approach_step = 0x100;
        }
        else
        {
            object->motion.desired_speed = 0x1C200;
            approach_step = 0x200;
        }
        object->motion.speed_step = approach_step;
        object->motion.turn_rate = 0x100;
    }
    game_update_object_state(object);
    game_update_object_movement(object);
    stage = object->action_state;
    switch (stage)
    {
        case 1:
            if ((sint32)target_geometry.distance < 30000)
            {
                object->action_state = 2;
                bay->step = 1;
                bay->progress = 0;
                bay->target = 10;
                bay->phase = 0;
            }
            break;
        case 2:
            game_draw_carrier_launch_bay(object->task_target.object, bay);
            if ((sint32)target_geometry.distance < 15000)
            {
                object->action_state = 3;
                object->action_timer = 60;
            }
            break;
        case 3:
            game_draw_carrier_launch_bay(object->task_target.object, bay);
            remaining = object->action_timer - 1;
            object->action_timer = remaining;
            if ((sint32)remaining <= 0)
            {
                object->action_timer = 30;
                object->action_state = 4;
                bay->progress = 10;
                bay->step = -1;
                bay->target = 0;
                object->lights = NULL;
            }
            break;
        case 4:
            if (((uint32)bay->progress) != ((uint32)bay->target))
                game_draw_carrier_launch_bay(object->task_target.object, bay);
            remaining = object->action_timer - 1;
            object->action_timer = remaining;
            if ((sint32)remaining <= 0)
            {
                restore_follow = game_flight.sequence.follow;
                scene_state.exit_code = 3;
                if (restore_follow == 0)
                    camera_state.mode = 3;
                if (restore_follow == 1)
                    camera_state.mode = stage;
            }
            break;
    }
    camera_phase = object->action.docking_phase;
    object->action.docking_ticks -= 1;
    if (camera_phase == 1)
    {
        offset_coord = object->task_coords[0];
        offset_coord += (uint32)((sint32)(((uint32)(sint16)object->docking_dir[0]) * 3) >> 9);
        object->task_coords[0] = offset_coord;
        offset_coord = object->task_coords[1];
        offset_coord += (uint32)((sint32)(((uint32)(sint16)object->docking_dir[1]) * 3) >> 9);
        object->task_coords[1] = offset_coord;
        offset_coord = object->task_coords[2];
        offset_coord += (uint32)((sint32)(((uint32)(sint16)object->docking_dir[2]) * 3) >> 9);
        object->task_coords[2] = offset_coord;
        if ((sint32)object->action.docking_ticks <= 0)
            object->action.docking_phase = 2;
    }
    else if (camera_phase == 2)
    {
        goal_x = object->motion.coords[0] - ((uint32)object->rot.m[0][2] << 1);
        goal_y = object->motion.coords[1] - ((uint32)object->rot.m[1][2] << 1);
        goal_z = object->motion.coords[2] - ((uint32)object->rot.m[2][2] << 1);
        goal_x -= (uint32)((sint32)(((uint32)object->rot.m[0][1]) * 625) >> 10);
        goal_y -= (uint32)((sint32)(((uint32)object->rot.m[1][1]) * 625) >> 10);
        goal_z -= (uint32)((sint32)(((uint32)object->rot.m[2][1]) * 625) >> 10);
        step_x = object->motion.coords[0] - object->task_coords[0];
        step_y = object->motion.coords[1] - object->task_coords[1];
        step_z = object->motion.coords[2] - object->task_coords[2];
        step_x = goal_x - step_x;
        step_y = goal_y - step_y;
        step_z = goal_z - step_z;
        step_len = vector_len_approx((sint32)step_x, (sint32)step_y, (sint32)step_z);
        gameplay_scratch = step_len;
        if (step_len == 0)
            gameplay_scratch = 1;
        step_len = gameplay_scratch;
        step_x = camera_divide_docking_step(step_x << 5, step_len);
        step_y = camera_divide_docking_step(step_y << 5, step_len);
        step_z = camera_divide_docking_step(step_z << 5, step_len);
        object->task_coords[0] -= step_x;
        object->task_coords[1] -= step_y;
        distance = target_geometry.distance;
        object->task_coords[2] -= step_z;
        if ((sint32)distance < 25000)
        {
            object->action.docking_x = object->motion.coords[0] - object->task_coords[0];
            camera_pos.vx = object->action.docking_x;
            object->action.docking_y = object->motion.coords[1] - object->task_coords[1];
            camera_pos.vy = object->action.docking_y;
            object->action.docking_z = object->motion.coords[2] - object->task_coords[2];
            camera_pos.vz = object->action.docking_z;
            camera_ready = 1;
            object->task_coords[0] = carrier->motion.coords[0] - object->motion.coords[0];
            object->task_coords[1] = carrier->motion.coords[1] - object->motion.coords[1];
            object->task_coords[2] = carrier->motion.coords[2] - object->motion.coords[2];
            carrier_distance = vector_len_approx((sint32)object->task_coords[0], (sint32)object->task_coords[1], (sint32)object->task_coords[2]);
            carrier_dir_x = camera_divide_docking_step(object->task_coords[0] << 4, carrier_distance);
            carrier_dir_y = camera_divide_docking_step(object->task_coords[1] << 4, carrier_distance);
            carrier_dir_z = camera_divide_docking_step(object->task_coords[2] << 4, carrier_distance);
            object->docking_dir[0] = (uint16)carrier_dir_x;
            object->docking_dir[1] = (uint16)carrier_dir_y;
            object->docking_dir[2] = (uint16)carrier_dir_z;
            object->docking_dir[0] = (uint16)((uint32)object->docking_dir[0] + ((sint32)(((uint32)carrier->rot.m[0][0]) * 5) >> 10));
            carrier_right_y = carrier->rot.m[1][0];
            gameplay_scratch = carrier_distance;
            object->docking_dir[1] = (uint16)((uint32)object->docking_dir[1] + ((sint32)(carrier_right_y * 5) >> 10));
            object->docking_dir[2] = (uint16)((uint32)object->docking_dir[2] + ((sint32)(((uint32)carrier->rot.m[2][0]) * 5) >> 10));
            object->motion.desired_speed = 0x6400;
            object->motion.speed_step = 0x400;
            object->action.docking_phase = 3;
        }
    }
    else if (camera_phase == 3)
    {
        camera_coord = object->action.docking_x - ((uint32)(sint16)object->docking_dir[0]);
        camera_pos.vx = camera_coord;
        prev_coord = object->action.docking_y;
        object->action.docking_x = camera_coord;
        camera_coord = prev_coord - ((uint32)(sint16)object->docking_dir[1]);
        camera_pos.vy = camera_coord;
        prev_coord = object->action.docking_z;
        object->action.docking_y = camera_coord;
        camera_coord = prev_coord - ((uint32)(sint16)object->docking_dir[2]);
        camera_pos.vz = camera_coord;
        camera_ready = 1;
        object->action.docking_z = camera_coord;
    }
    if ((sint32)object->action.docking_phase < 3)
    {
        camera_pos.vx = object->motion.coords[0] - object->task_coords[0];
        camera_pos.vy = object->motion.coords[1] - object->task_coords[1];
        camera_pos.vz = object->motion.coords[2] - object->task_coords[2];
        camera_ready = 1;
    }
    if (!camera_ready)
        abort();
    camera_set_pos(&camera_pos);
}
