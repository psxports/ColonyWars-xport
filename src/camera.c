#include "game_functions.h"

CAMERA_STATE camera_state;

void camera_reset_follow(void)
{
    FUNCTION_MARKER(0x80024308, "SLUS_005.43");
    camera_state.follow_flags = 0;
    w_u32(0x8004EB54, 0);
    w_u32(0x8004EB58, 0);
}

void camera_set_target(uint32 object)
{
    FUNCTION_MARKER(0x80024328, "SLUS_005.43");
    w_u32(0x8004EB34, object);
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

static uint32 camera_set_position_body(uint32 x, uint32 y, uint32 z)
{
    uint32 camera;
    camera = r_u32(0x80040C94);
    camera_state.x = x;
    camera_state.y = y;
    camera_state.z = z;
    w_u32(camera + 252, 0);
    w_u32(camera + 256, 0);
    w_u32(camera + 260, 0);
    return camera;
}

uint32 camera_set_position(uint32 vector)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x80024494, "SLUS_005.43");
    x = r_u32(vector);
    y = r_u32(vector + 4);
    z = r_u32(vector + 8);
    return camera_set_position_body(x, y, z);
}

uint32 camera_set_position_native(const VECTOR *vector)
{
    uint32 x, y, z;
    x = (uint32)vector->vx;
    y = (uint32)vector->vy;
    z = (uint32)vector->vz;
    return camera_set_position_body(x, y, z);
}

uint32 camera_enable_flag20(void)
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
    camera_state.up.vx = (sint32)(x);
    camera_state.up.vy = (sint32)(y);
    camera_state.up.vz = (sint32)(z);
}

uint32 camera_build_axes(VECTOR *forward_input, VECTOR *up_input)
{
    VECTOR forward;
    VECTOR up;
    VECTOR right;
    VECTOR vertical;
    sint32 width;
    sint32 x;
    sint32 y;
    sint32 z;
    uint32 result;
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
    width = (sint32)video_view.width;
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
        x = (sint16)right.vx * 4;
        y = (sint16)right.vy * 4;
        z = (sint16)right.vz * 4;
    }
    else if (width == 512)
    {
        x = (sint16)right.vx * 8;
        y = (sint16)right.vy * 8;
        z = (sint16)right.vz * 8;
    }
    else
    {
        result = (uint32)right.vx << 1;
        if (width != 640)
            return result;
        camera_state.view.m[0][0] = (sint16)result;
        camera_state.view.m[0][1] = (sint16)((uint32)right.vy << 1);
        result = (uint32)right.vz << 1;
        camera_state.view.m[0][2] = (sint16)result;
        return result;
    }
    camera_state.view.m[0][0] = (sint16)(x / 5);
    camera_state.view.m[0][1] = (sint16)(y / 5);
    result = (uint32)(z / 5);
    camera_state.view.m[0][2] = (sint16)result;
    return result;
}

uint32 camera_follow_target(void)
{
    VECTOR direction;
    uint32 object;
    uint32 camera;
    uint32 mode;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 a;
    uint32 b;
    uint32 c;
    uint32 old_x;
    uint32 old_y;
    uint32 old_z;
    uint32 dx;
    uint32 dy;
    uint32 dz;
    sint32 magnitude;
    FUNCTION_MARKER(0x800236B0, "SLUS_005.43");
    camera = r_u32(0x80042174);
    object = r_u32(0x80040FDC);
    mode = camera_state.alternate_follow;
    camera_state.basis_selector = 0x155C;
    w_u32(0x80040C94, camera);
    w_u32(0x8004EB1C, object);
    if (mode)
    {
        x = r_u32(object + 8);
        y = r_u32(object + 12);
        z = r_u32(object + 16);
        a = (uint32)r_s16(object + 0x128);
        b = (uint32)r_s16(object + 0x12A);
        camera_state.x = x;
        x += a;
        camera_state.y = y;
        y += b;
        c = (uint32)r_s16(object + 0x12C);
        a = r_u16(object + 0x122);
        camera_state.z = z;
        camera_state.x = x;
        z += c;
        x -= (uint32)((sint16)a >> 2);
        b = r_u16(object + 0x124);
        a = r_u16(object + 0x126);
        camera_state.y = y;
        camera_state.z = z;
        camera_state.x = x;
        y -= (uint32)((sint16)b >> 2);
        z -= (uint32)((sint16)a >> 2);
        camera_state.y = y;
        camera_state.z = z;
    }
    else
    {
        a = (uint32)(r_s16(object + 0x128) >> 2);
        b = (uint32)(r_s16(object + 0x12A) >> 2);
        c = (uint32)(r_s16(object + 0x12C) >> 2);
        a += (uint32)(r_s16(object + 0x122) >> 3);
        b += (uint32)(r_s16(object + 0x124) >> 3);
        old_z = (uint32)(r_s16(object + 0x126) >> 3);
        x = camera_state.x;
        c += old_z;
        dx = r_u32(object + 8) - (a << 2) - x;
        x += (uint32)((sint32)dx >> 2);
        old_y = r_u32(object + 12);
        camera_state.x = x;
        y = camera_state.y;
        dy = old_y - (b << 2) - y;
        y += (uint32)((sint32)dy >> 2);
        old_z = r_u32(object + 16);
        camera_state.y = y;
        z = camera_state.z;
        dz = old_z - (c << 2) - z;
        z += (uint32)((sint32)dz >> 2);
        camera_state.z = z;
    }
    object = r_u32(0x8004EB1C);
    x = camera_state.x;
    y = camera_state.y;
    a = r_u32(object + 8);
    b = r_u32(object + 12);
    dx = a - x;
    dy = b - y;
    c = r_u32(object + 16);
    z = camera_state.z;
    mode = camera_state.alternate_follow;
    dz = c - z;
    if (mode)
    {
        mode = camera_state.basis_selector;
        a = r_u16(object + (mode == 0x155C ? 0x128 : 0x120));
        b = r_u16(object + (mode == 0x155C ? 0x12A : 0x126));
        dx -= (uint32)((sint16)a >> 1);
        dy -= (uint32)((sint16)b >> 1);
        dz -= (uint32)(r_s16(object + 0x12C) >> 1);
    }
    else
    {
        mode = camera_state.basis_selector;
        a = (uint32)r_s16(object + (mode == 0x155C ? 0x128 : 0x120));
        c = (uint32)r_s16(object + 0x12C);
        dx += a;
        b = (uint32)r_s16(object + (mode == 0x155C ? 0x12A : 0x126));
        dz += c;
        dy += b;
    }
    for (;;)
    {
        magnitude = (sint32)dx;
        if (magnitude < 0)
            magnitude = (sint32)(0u - (uint32)magnitude);
        if (magnitude < 32001)
        {
            magnitude = (sint32)dy;
            if (magnitude < 0)
                magnitude = (sint32)(0u - (uint32)magnitude);
            if (magnitude < 32001)
            {
                magnitude = (sint32)dz;
                if (magnitude < 0)
                    magnitude = (sint32)(0u - (uint32)magnitude);
                if (magnitude < 32001)
                    break;
            }
        }
        dx = (uint32)((sint32)dx >> 1);
        dy = (uint32)((sint32)dy >> 1);
        dz = (uint32)((sint32)dz >> 1);
    }
    camera = r_u32(0x80040C94);
    x = camera_state.x;
    y = camera_state.y;
    z = camera_state.z;
    old_x = r_u32(camera + 8);
    old_y = r_u32(camera + 12);
    old_z = r_u32(camera + 16);
    w_u32(camera + 8, x);
    w_u32(camera + 12, y);
    w_u32(camera + 16, z);
    w_u32(camera + 252, x - old_x);
    a = r_u32(camera + 252);
    w_u32(camera + 256, y - old_y);
    w_u32(camera + 260, z - old_z);
    c = r_u32(camera + 260);
    w_u32(camera + 20, a << 8);
    b = r_u32(camera + 256);
    w_u32(camera + 28, c << 8);
    w_u32(camera + 24, b << 8);
    mode = camera_state.basis_selector;
    direction.vx = (sint32)dx;
    direction.vy = (sint32)dy;
    direction.vz = (sint32)dz;
    object = r_u32(mode == 0x155C ? 0x8003FE74 : 0x8004EB1C);
    a = 0u - (uint32)r_s16(object + 0x11E);
    b = 0u - (uint32)r_s16(object + 0x124);
    c = 0u - (uint32)r_s16(object + 0x12A);
    x = (uint32)camera_state.up.vx;
    y = (uint32)camera_state.up.vy;
    z = (uint32)camera_state.up.vz;
    a -= x;
    b -= y;
    c -= z;
    x += (uint32)((sint32)a >> 4);
    y += (uint32)((sint32)b >> 4);
    z += (uint32)((sint32)c >> 4);
    camera_state.up.vx = (sint32)(x);
    camera_state.up.vy = (sint32)(y);
    camera_state.up.vz = (sint32)(z);
    camera_build_axes(&direction, &camera_state.up);
    return camera_apply_vertical_scale();
}

uint32 camera_apply_vertical_scale(void)
{
    uint32 factor;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 basis[9];
    FUNCTION_MARKER(0x8002C548, "SLUS_005.43");
    if (video_standard)
    {
        first = (uint32)camera_state.view.m[1][0];
        factor = video_pal_scale_numerator;
        first *= factor;
        second = (uint32)camera_state.view.m[1][1] * factor;
        third = (uint32)camera_state.view.m[1][2] * factor;
        camera_state.view.m[1][0] = (sint16)((sint32)first / 240);
        camera_state.view.m[1][1] = (sint16)((sint32)second / 240);
        camera_state.view.m[1][2] = (sint16)((sint32)third / 240);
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

uint32 camera_update_modes(void)
{
    VECTOR direction;
    uint32 object;
    uint32 source;
    uint32 camera;
    uint32 mode;
    uint32 factor;
    uint32 product;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 a;
    uint32 b;
    uint32 c;
    uint32 old_x;
    uint32 old_y;
    uint32 old_z;
    uint32 dx;
    uint32 dy;
    uint32 dz;
    sint32 magnitude;
    FUNCTION_MARKER(0x80023B34, "SLUS_005.43");
    dx = 0;
    dy = 0;
    dz = 0;
    object = r_u32(0x8004EB34);
    mode = camera_state.follow_flags;
    w_u32(0x80040C94, 0x80040CA0);
    w_u32(0x8004EB1C, object);
    if (mode & 2)
    {
        product = (uint32)r_s16(object + 0x120);
        factor = camera_state.follow_distance;
        product *= factor;
        a = (uint32)((sint32)product >> 12);
        product = (uint32)r_s16(object + 0x126) * factor;
        b = (uint32)((sint32)product >> 12);
        product = (uint32)r_s16(object + 0x12C) * factor;
        c = (uint32)((sint32)product >> 12);
        product = (uint32)r_s16(object + 0x11E) * factor;
        a += (uint32)((sint32)product >> 13);
        product = (uint32)r_s16(object + 0x124) * factor;
        b += (uint32)((sint32)product >> 13);
        product = (uint32)r_s16(object + 0x12A) * factor;
        mode = camera_state.snap_requested;
        c += (uint32)((sint32)product >> 13);
        if (mode)
        {
            x = r_u32(object + 8);
            y = r_u32(object + 12);
            z = r_u32(object + 16);
            camera_state.snap_requested = 0;
            camera_state.x = x - a;
            camera_state.y = y - b;
            camera_state.z = z - c;
        }
        else
        {
            x = r_u32(object + 8);
            old_x = camera_state.x;
            mode = camera_state.smooth_follow;
            dx = (uint32)((sint32)(x - a - old_x) >> 2);
            y = r_u32(object + 12);
            old_y = camera_state.y;
            dy = (uint32)((sint32)(y - b - old_y) >> 2);
            z = r_u32(object + 16);
            old_z = camera_state.z;
            dz = (uint32)((sint32)(z - c - old_z) >> 2);
            if (mode)
            {
                camera_state.x = old_x + dx;
                camera_state.y = old_y + dy;
                camera_state.z = old_z + dz;
            }
        }
        if (camera_state.follow_flags & 4)
        {
            source = r_u32(0x8004EB38);
            object = r_u32(0x8004EB1C);
            a = r_u32(source + 8) - r_u32(object + 8);
            x = camera_state.x;
            a = (uint32)((sint32)(a << 6) >> 8);
            b = r_u32(source + 12) - r_u32(object + 12);
            b = (uint32)((sint32)(b << 6) >> 8);
            c = r_u32(source + 16) - r_u32(object + 16);
            c = (uint32)((sint32)(c << 6) >> 8);
            dx = a + r_u32(object + 8) - x;
            a = r_u32(object + 12);
            y = camera_state.y;
            dy = b + a - y;
            a = r_u32(object + 16);
            z = camera_state.z;
            dz = c + a - z;
        }
        else
        {
            object = r_u32(0x8004EB1C);
            x = camera_state.x;
            a = r_u32(object + 8);
            b = r_u32(object + 12);
            c = r_u32(object + 16);
            dx = a - x;
            y = camera_state.y;
            z = camera_state.z;
            dy = b - y;
            dz = c - z;
        }
        object = r_u32(0x8004EB1C);
        source = object;
        if (object == r_u32(0x80040FDC))
            source = r_u32(0x8003FE74);
        a = 0u - (uint32)r_s16(source + 0x11E);
        b = 0u - (uint32)r_s16(source + 0x124);
        c = 0u - (uint32)r_s16(source + 0x12A);
        if (!(camera_state.follow_flags & 0x20))
        {
            x = (uint32)camera_state.up.vx;
            y = (uint32)camera_state.up.vy;
            z = (uint32)camera_state.up.vz;
            a -= x;
            b -= y;
            c -= z;
            x += (uint32)((sint32)a >> 4);
            y += (uint32)((sint32)b >> 4);
            z += (uint32)((sint32)c >> 4);
            camera_state.up.vx = (sint32)(x);
            camera_state.up.vy = (sint32)(y);
            camera_state.up.vz = (sint32)(z);
        }
    }
    if (camera_state.follow_flags & 0x10)
    {
        source = r_u32(0x8004EB40);
        object = r_u32(0x8004EB1C);
        x = r_u32(source);
        y = r_u32(source + 4);
        a = r_u32(object + 8);
        b = r_u32(object + 12);
        dx = a - x;
        dy = b - y;
        z = r_u32(source + 8);
        c = r_u32(object + 16);
        old_x = r_u32(0x80040FDC);
        camera_state.x = x;
        camera_state.y = y;
        camera_state.z = z;
        dz = c - z;
        source = object;
        if (object == old_x)
            source = r_u32(0x8003FE74);
        a = 0u - (uint32)r_s16(source + 0x11E);
        b = 0u - (uint32)r_s16(source + 0x124);
        c = 0u - (uint32)r_s16(source + 0x12A);
        if (!(camera_state.follow_flags & 0x20))
        {
            x = (uint32)camera_state.up.vx;
            y = (uint32)camera_state.up.vy;
            z = (uint32)camera_state.up.vz;
            a -= x;
            b -= y;
            c -= z;
            x += (uint32)((sint32)a >> 4);
            y += (uint32)((sint32)b >> 4);
            z += (uint32)((sint32)c >> 4);
            camera_state.up.vx = (sint32)(x);
            camera_state.up.vy = (sint32)(y);
            camera_state.up.vz = (sint32)(z);
        }
    }
    mode = camera_state.follow_flags;
    if (mode == 0 || mode == 8)
    {
        if (mode == 0)
        {
            object = r_u32(0x8004EB1C);
            x = camera_state.x;
            y = camera_state.y;
            a = r_u32(object + 8);
            b = r_u32(object + 12);
            dx = a - x;
            dy = b - y;
            c = r_u32(object + 16);
            z = camera_state.z;
            dz = c - z;
        }
        else
        {
            source = r_u32(0x8004EB3C);
            x = camera_state.x;
            y = camera_state.y;
            a = r_u32(source);
            b = r_u32(source + 4);
            dx = a - x;
            dy = b - y;
            c = r_u32(source + 8);
            z = camera_state.z;
            object = r_u32(0x8004EB1C);
            dz = c - z;
        }
        source = object;
        if (object == r_u32(0x80040FDC))
            source = r_u32(0x8003FE74);
        a = 0u - (uint32)r_s16(source + 0x11E);
        b = 0u - (uint32)r_s16(source + 0x124);
        c = 0u - (uint32)r_s16(source + 0x12A);
        if (!(camera_state.follow_flags & 0x20))
        {
            x = (uint32)camera_state.up.vx;
            y = (uint32)camera_state.up.vy;
            z = (uint32)camera_state.up.vz;
            a -= x;
            b -= y;
            c -= z;
            x += (uint32)((sint32)a >> 4);
            y += (uint32)((sint32)b >> 4);
            z += (uint32)((sint32)c >> 4);
            camera_state.up.vx = (sint32)(x);
            camera_state.up.vy = (sint32)(y);
            camera_state.up.vz = (sint32)(z);
        }
    }
    for (;;)
    {
        magnitude = (sint32)dx;
        if (magnitude < 0)
            magnitude = (sint32)(0u - (uint32)magnitude);
        if (magnitude < 16001)
        {
            magnitude = (sint32)dy;
            if (magnitude < 0)
                magnitude = (sint32)(0u - (uint32)magnitude);
            if (magnitude < 16001)
            {
                magnitude = (sint32)dz;
                if (magnitude < 0)
                    magnitude = (sint32)(0u - (uint32)magnitude);
                if (magnitude < 16001)
                    break;
            }
        }
        dx = (uint32)((sint32)dx >> 1);
        dy = (uint32)((sint32)dy >> 1);
        dz = (uint32)((sint32)dz >> 1);
    }
    camera = r_u32(0x80040C94);
    x = camera_state.x;
    y = camera_state.y;
    z = camera_state.z;
    old_x = r_u32(camera + 8);
    old_y = r_u32(camera + 12);
    old_z = r_u32(camera + 16);
    w_u32(camera + 8, x);
    w_u32(camera + 12, y);
    w_u32(camera + 16, z);
    w_u32(camera + 252, x - old_x);
    a = r_u32(camera + 252);
    w_u32(camera + 260, z - old_z);
    w_u32(camera + 256, y - old_y);
    c = r_u32(camera + 260);
    w_u32(camera + 20, a << 8);
    b = r_u32(camera + 256);
    w_u32(camera + 28, c << 8);
    w_u32(camera + 24, b << 8);
    direction.vx = (sint32)dx;
    direction.vy = (sint32)dy;
    direction.vz = (sint32)dz;
    camera_build_axes(&direction, &camera_state.up);
    return camera_apply_vertical_scale();
}

uint32 camera_from_transform(uint32 transform)
{
    uint32 camera;
    FUNCTION_MARKER(0x8002C0F8, "SLUS_005.43");
    matrix_from_angles(&camera_state.view, transform + 8);
    camera = r_u32(0x80040C94);
    w_u32(camera + 8, r_u32(transform + 8));
    w_u32(camera + 12, r_u32(transform + 12));
    w_u32(camera + 16, r_u32(transform + 16));
    return camera_apply_vertical_scale();
}

uint32 camera_from_direction(uint32 object)
{
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 square_x;
    uint32 square_z;
    uint32 camera;
    uint32 sx;
    uint32 cx;
    uint32 sy;
    uint32 cy;
    uint32 sz;
    uint32 cz;
    sint32 horizontal;
    sint32 length;
    FUNCTION_MARKER(0x8002C158, "SLUS_005.43");
    x = r_u32(object + 144);
    square_x = x * x;
    z = r_u32(object + 152);
    square_z = z * z;
    camera = r_u32(0x80040C94);
    y = r_u32(object + 148);
    w_u32(camera + 8, r_u32(object + 8));
    w_u32(camera + 12, r_u32(object + 12));
    w_u32(camera + 16, r_u32(object + 16));
    horizontal = (sint32)SquareRoot0((sint32)(square_x + square_z));
    length = (sint32)SquareRoot0((sint32)(square_x + y * y + square_z));
    if (horizontal <= 0)
        horizontal = 4096;
    if (length <= 0)
        length = 4096;
    sx = (uint32)((sint32)(x - (x << 12)) / horizontal);
    cx = (uint32)((sint32)((z << 12) - z) / horizontal);
    cy = (uint32)((sint32)(((uint32)horizontal << 12) - (uint32)horizontal) / length);
    sy = (uint32)((sint32)(y - (y << 12)) / length);
    sz = 0u - (uint32)angle_sine(r_u32(object + 40));
    cz = (uint32)angle_cosine(r_u32(object + 40));
    matrix_from_trigonometry(&camera_state.view, sx, cx, sy, cy, sz, cz);
    return camera_apply_vertical_scale();
}

uint32 camera_look_at_object_point(uint32 object)
{
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 position_x;
    uint32 position_y;
    uint32 target_y;
    uint32 square_x;
    uint32 square_z;
    uint32 camera;
    uint32 sx;
    uint32 cx;
    uint32 sy;
    uint32 cy;
    uint32 sz;
    uint32 cz;
    sint32 horizontal;
    sint32 length;
    FUNCTION_MARKER(0x8002C348, "SLUS_005.43");
    x = r_u32(object + 144);
    position_x = r_u32(object + 8);
    x -= position_x;
    square_x = x * x;
    z = r_u32(object + 152) - r_u32(object + 16);
    square_z = z * z;
    target_y = r_u32(object + 148);
    position_y = r_u32(object + 12);
    camera = r_u32(0x80040C94);
    w_u32(camera + 8, position_x);
    w_u32(camera + 12, r_u32(object + 12));
    y = target_y - position_y;
    w_u32(camera + 16, r_u32(object + 16));
    horizontal = (sint32)SquareRoot0((sint32)(square_x + square_z));
    length = (sint32)SquareRoot0((sint32)(square_x + y * y + square_z));
    if (horizontal <= 0)
        horizontal = 4096;
    if (length <= 0)
        length = 4096;
    sx = (uint32)((sint32)(x - (x << 12)) / horizontal);
    cx = (uint32)((sint32)((z << 12) - z) / horizontal);
    cy = (uint32)((sint32)(((uint32)horizontal << 12) - (uint32)horizontal) / length);
    sy = (uint32)((sint32)(y - (y << 12)) / length);
    sz = 0u - (uint32)angle_sine(r_u32(object + 40));
    cz = (uint32)angle_cosine(r_u32(object + 40));
    matrix_from_trigonometry(&camera_state.view, sx, cx, sy, cy, sz, cz);
    return camera_apply_vertical_scale();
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
        return camera_look_at_object_point(r_u32(0x80040C94));
    case 2:
        return camera_from_direction(r_u32(0x80040C94));
    case 3:
        return camera_apply_vertical_scale();
    case 4:
        (void)r_u32(0x80040C94);
        return camera_follow_target();
    case 5:
        (void)r_u32(0x80040C94);
        return camera_update_modes();
    default:
        return camera_from_transform(r_u32(0x80040C94));
    }
}

uint32 camera_set_target_pair(uint32 object, uint32 reference)
{
    uint32 flags;
    FUNCTION_MARKER(0x80024338, "SLUS_005.43");
    flags = camera_state.follow_flags;
    w_u32(0x8004EB34, object);
    w_u32(0x8004EB38, reference);
    flags |= 4;
    camera_state.follow_flags = flags;
    return flags;
}

uint32 camera_set_offset(uint32 vector, uint32 first_parameter, uint32 second_parameter)
{
    uint32 value;
    FUNCTION_MARKER(0x80024360, "SLUS_005.43");
    value = camera_state.follow_flags | 1;
    camera_state.follow_flags = value;
    value = r_u32(vector);
    w_u32(0x8004EB44, value);
    value = r_u32(vector + 4);
    w_u32(0x8004EB48, value);
    value = r_u32(vector + 8);
    w_u32(0x8004EB54, first_parameter);
    w_u32(0x8004EB58, second_parameter);
    w_u32(0x8004EB4C, value);
    return value;
}

uint32 camera_set_look_at_object_offset(uint32 object, uint32 vector)
{
    uint32 value;
    FUNCTION_MARKER(0x800243BC, "SLUS_005.43");
    value = camera_state.follow_flags;
    w_u32(0x8004EB3C, object);
    value |= 8;
    camera_state.follow_flags = value;
    value = r_u32(vector);
    w_u32(0x8004EB44, value);
    value = r_u32(vector + 4);
    w_u32(0x8004EB48, value);
    value = r_u32(vector + 8);
    w_u32(0x8004EB4C, value);
    return value;
}

uint32 camera_set_look_at_point(uint32 vector)
{
    uint32 flags;
    FUNCTION_MARKER(0x80024454, "SLUS_005.43");
    flags = camera_state.follow_flags;
    w_u32(0x8004EB40, vector);
    flags |= 0x10;
    camera_state.follow_flags = flags;
    return flags;
}

uint32 camera_set_look_at_object(uint32 object)
{
    uint32 flags;
    FUNCTION_MARKER(0x80024474, "SLUS_005.43");
    flags = camera_state.follow_flags;
    w_u32(0x8004EB3C, object);
    flags |= 8;
    camera_state.follow_flags = flags;
    return flags;
}

uint32 camera_apply_translation(uint32 vector)
{
    FUNCTION_MARKER(0x800244D0, "SLUS_005.43");
    return camera_apply_translation_native((const VECTOR *)psx_addr(vector, 12u));
}

uint32 camera_apply_translation_native(const VECTOR *vector)
{
    uint32 object;
    uint32 value;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 component;
    object = r_u32(0x80040C94);
    value = (uint32)vector->vx;
    x = (uint32)vector->vx;
    y = (uint32)vector->vy;
    z = (uint32)vector->vz;
    w_u32(object + 0xFC, value);
    value = (uint32)vector->vy;
    w_u32(object + 0x100, value);
    value = (uint32)vector->vz;
    w_u32(object + 0x104, value);
    value = camera_state.x;
    component = (uint32)vector->vx;
    value += x;
    camera_state.x = value;
    value = camera_state.y;
    w_u32(object + 0x14, component);
    component = (uint32)vector->vy;
    value += y;
    camera_state.y = value;
    value = camera_state.z;
    w_u32(object + 0x18, component);
    component = (uint32)vector->vz;
    value += z;
    camera_state.z = value;
    w_u32(object + 0x1C, component);
    return value;
}

uint32 camera_request_snap(void)
{
    FUNCTION_MARKER(0x8002455C, "SLUS_005.43");
    camera_state.snap_requested = 1;
    return 1;
}
