#include "game_functions.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

void game_queue_hud_message(uint32 text)
{
    uint32 length, index, destination, value;
    sint32 count;
    FUNCTION_MARKER(0x80087498, "GAME.OVL");
    length = 0u;
    while (r_u8(text + length) != 0u)
        ++length;
    if ((sint32)length >= 121)
        diagnostic_report(0u, 0x80074660u, 0x8007465Cu);
    index = (uint32)(sint32)r_s16(0x800F3C6Au);
    destination = 0x801268B0u + index * 122u;
    strcpy((char *)psx_addr(destination, (size_t)length + 1u),
        (const char *)psx_addr(text, (size_t)length + 1u));
    index = (uint32)(sint32)r_s16(0x800F3C6Au);
    w_u16(0x80126928u + index * 122u, 90u);
    count = r_s16(0x800F3C68u);
    if (count < 4)
        w_u16(0x800F3C68u, (uint16)((uint32)count + 1u));
    value = r_u16(0x800F3C6Au) + 1u;
    w_u16(0x800F3C6Au, (uint16)value);
    if ((sint16)value >= 4)
        w_u16(0x800F3C6Au, 0u);
}

void game_attach_position_light(uint32 object, uint32 position, uint32 color, uint32 intensity, uint32 parameter)
{
    VECTOR relative, transformed;
    uint32 count, head, record, value, component;
    FUNCTION_MARKER(0x8008CF24, "GAME.OVL");
    count = r_u32(0x800ED390u);
    if ((sint32)count >= 64) {
#ifndef NDEBUG
        printf("run out of lights!\n");
#endif
        return;
    }
    head = r_u32(object + 0x118u);
    if (head == 0u) {
        record = 0x80124020u + count * 36u;
        w_u32(object + 0x118u, record);
    } else {
        while (r_u32(head + 32u) != 0u)
            head = r_u32(head + 32u);
        count = r_u32(0x800ED390u);
        record = 0x80124020u + count * 36u;
        w_u32(head + 32u, record);
    }
    value = r_u32(position);
    component = r_u32(object + 8u);
    relative.vx = (sint32)(value - component);
    value = r_u32(position + 4u);
    component = r_u32(object + 12u);
    relative.vy = (sint32)(value - component);
    value = r_u32(position + 8u);
    component = r_u32(object + 16u);
    count = r_u32(0x800ED390u);
    relative.vz = (sint32)(value - component);
    record = 0x80124020u + count * 36u;
    game_apply_transposed_matrix_native((const MATRIX *)psx_addr(object + 0x11Cu, 18u), &relative, &transformed);
    w_u32(record, (uint32)transformed.vx);
    w_u32(record + 4u, (uint32)transformed.vy);
    w_u32(record + 8u, (uint32)transformed.vz);
    count = r_u32(0x800ED390u);
    record = 0x80124020u + count * 36u;
    ++count;
    w_u32(record + 16u, object);
    w_u32(record + 20u, parameter);
    w_u32(record + 24u, intensity);
    w_u32(record + 28u, color);
    w_u32(record + 32u, 0u);
    w_u32(0x800ED390u, count);
}

void game_update_reprogrammed_target(uint32 object)
{
    FUNCTION_MARKER(0x800815AC, "GAME.OVL");
    w_u32(object + 0xE8u, 0u);
    game_update_object_state(object);
    game_update_object_movement(object);
}

sint32 game_limit_signed_step(sint32 value, sint32 limit)
{
    uint32 magnitude;
    FUNCTION_MARKER(0x80081CD8, "GAME.OVL");
    magnitude = value < 0 ? 0u - (uint32)value : (uint32)value;
    if (limit < (sint32)magnitude)
        return value > 0 ? limit : (sint32)(0u - (uint32)limit);
    return value;
}

void game_update_object_state(uint32 object)
{
    uint32 step, current, desired, value, axis, field, fraction, remaining, product_x, product_y, product_z, component;
    sint32 delta, ticks, movement;
    FUNCTION_MARKER(0x80081B14, "GAME.OVL");
    step = (uint32)(sint32)r_s16(object + 0x260u) << 3;
    current = r_u32(object + 0xECu);
    desired = r_u32(object + 0xE8u);
    if ((sint32)current < (sint32)desired) {
        value = current + r_u32(object + 0xF0u);
        w_u32(object + 0xECu, value);
        if ((sint32)desired < (sint32)value)
            w_u32(object + 0xECu, desired);
    } else if ((sint32)desired < (sint32)current) {
        value = r_u32(object + 0xF0u);
        desired = r_u32(object + 0xE8u);
        value = current - value;
        w_u32(object + 0xECu, value);
        if ((sint32)value < (sint32)desired)
            w_u32(object + 0xECu, desired);
    }
    for (axis = 0u; axis < 3u; ++axis) {
        field = object + 0x250u + axis * 2u;
        delta = r_s16(field);
        if (delta != 0) {
            fraction = r_u16(object + 0x256u + axis * 2u);
            w_u16(object + 0x1F8u + axis * 2u, (uint16)delta);
            fraction += step;
            ticks = (sint32)(sint16)fraction >> 8;
            w_u16(object + 0x256u + axis * 2u, (uint16)(fraction & 255u));
            if (ticks != 0) {
                movement = game_limit_signed_step(r_s16(field), ticks);
                remaining = r_u16(field);
                w_u32(object + 0x20u + axis * 4u, (uint32)movement);
                w_u16(field, (uint16)(remaining - (uint32)movement));
            }
        }
    }
    value = r_u32(object + 0xECu);
    component = (uint32)(sint32)r_s16(object + 0x120u);
    product_x = component * (uint32)((sint32)value >> 8);
    value = r_u32(object + 0xECu);
    component = (uint32)(sint32)r_s16(object + 0x126u);
    product_y = component * (uint32)((sint32)value >> 8);
    value = r_u32(object + 0xECu);
    component = (uint32)(sint32)r_s16(object + 0x12Cu);
    product_z = component * (uint32)((sint32)value >> 8);
    w_u32(object + 0xFCu, (uint32)((sint32)product_x >> 12));
    w_u32(object + 0x100u, (uint32)((sint32)product_y >> 12));
    w_u32(object + 0x104u, (uint32)((sint32)product_z >> 12));
}

MATRIX *game_multiply_transposed_right_native(MATRIX *left, const MATRIX *right, MATRIX *output)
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

uint32 game_update_object_movement(uint32 object)
{
    SVECTOR rotation;
    MATRIX delta;
    uint32 value, x, y, z, vx, vy, vz, px, py, pz, player, spin, region;
    sint32 speed;
    int damp = 1;
    FUNCTION_MARKER(0x8008169C, "GAME.OVL");
    if ((r_u32(object + 0x114u) & 0x4000000u) != 0u)
        return 0u;
    x = r_u32(object + 0xFCu) * 12u;
    vx = r_u32(object + 0x14u);
    y = r_u32(object + 0x100u) * 12u;
    w_u32(object + 0x14u, vx + x);
    vy = r_u32(object + 0x18u);
    z = r_u32(object + 0x104u) * 12u;
    w_u32(object + 0x18u, vy + y);
    vz = r_u32(object + 0x1Cu);
    vx = r_u32(object + 0x14u);
    w_u32(object + 0x1Cu, vz + z);
    px = r_u32(object + 8u);
    vy = r_u32(object + 0x18u);
    w_u32(object + 8u, px + (uint32)((sint32)vx >> 8));
    py = r_u32(object + 12u);
    vz = r_u32(object + 0x1Cu);
    w_u32(object + 12u, py + (uint32)((sint32)vy >> 8));
    pz = r_u32(object + 16u);
    player = r_u32(0x80040FDCu);
    w_u32(object + 16u, pz + (uint32)((sint32)vz >> 8));
    if (object == player) {
        vx = r_u32(object + 0x14u);
        vy = r_u32(object + 0x18u);
        vz = r_u32(object + 0x1Cu);
        speed = vector_length_approx((sint32)vx >> 8, (sint32)vy >> 8, (sint32)vz >> 8);
        if (speed < 51)
            damp = 0;
    }
    if (damp) {
        vx = r_u32(object + 0x14u);
        vy = r_u32(object + 0x18u);
        w_u32(object + 0x14u, vx - (uint32)((sint32)vx >> 5));
        vz = r_u32(object + 0x1Cu);
        w_u32(object + 0x18u, vy - (uint32)((sint32)vy >> 5));
        w_u32(object + 0x1Cu, vz - (uint32)((sint32)vz >> 5));
    }
    spin = r_u32(object + 0x15Cu);
    if (spin == 0u)
        return 0u;
    region = video_standard;
    rotation.vx = (sint16)((sint32)spin >> 8);
    rotation.vy = 0;
    rotation.vz = 0;
    game_font.x = 128u;
    game_font.y = 64u;
    if (region != 0u)
        game_font.y = 68u;
    RotMatrix(&rotation, &delta);
    MulMatrix0((MATRIX *)psx_addr(object + 0x13Cu, 20u), &delta, &delta);
    game_multiply_transposed_right_native(&delta, (const MATRIX *)psx_addr(object + 0x13Cu, 18u), &delta);
    player = r_u32(0x80040FDCu);
    if (object != player) {
        if ((r_u32(object + 0x114u) & 0x80000u) == 0u) {
            value = r_u32(object + 0x15Cu);
            w_u32(object + 0x15Cu, value - (uint32)((sint32)value >> 5));
        }
        MulMatrix0(&delta, (MATRIX *)psx_addr(object + 0x11Cu, 20u), (MATRIX *)psx_addr(object + 0x11Cu, 20u));
    } else {
        if ((r_u32(object + 0x114u) & 0x80000u) == 0u) {
            value = r_u32(object + 0x15Cu);
            w_u32(object + 0x15Cu, value - (uint32)((sint32)value >> 4));
        }
        if (r_s32(object + 0x15Cu) < 32)
            w_u32(object + 0x15Cu, 0u);
        MulMatrix0((MATRIX *)psx_addr(object + 0x11Cu, 20u), &delta, (MATRIX *)psx_addr(object + 0x11Cu, 20u));
    }
    matrix_normalize(object + 0x11Cu, 1u);
    return 0u;
}

uint32 game_integrate_projectile(uint32 object)
{
    uint32 x, y, z, vx, vy, vz, px, py, pz;
    FUNCTION_MARKER(0x800805C0, "GAME.OVL");
    x = r_u32(object + 0xFCu) * 48u;
    vx = r_u32(object + 0x14u);
    y = r_u32(object + 0x100u) * 48u;
    w_u32(object + 0x14u, vx + x);
    vy = r_u32(object + 0x18u);
    z = r_u32(object + 0x104u) * 48u;
    w_u32(object + 0x18u, vy + y);
    vz = r_u32(object + 0x1Cu);
    vx = r_u32(object + 0x14u);
    w_u32(object + 0x1Cu, vz + z);
    vx -= (uint32)((sint32)vx >> 3);
    vy = r_u32(object + 0x18u);
    vz = r_u32(object + 0x1Cu);
    w_u32(object + 0x14u, vx);
    vy -= (uint32)((sint32)vy >> 3);
    vz -= (uint32)((sint32)vz >> 3);
    w_u32(object + 0x1Cu, vz);
    vx = r_u32(object + 0x14u);
    px = r_u32(object + 8u);
    w_u32(object + 0x18u, vy);
    px += (uint32)((sint32)vx >> 5);
    vy = r_u32(object + 0x18u);
    w_u32(object + 8u, px);
    py = r_u32(object + 12u);
    py += (uint32)((sint32)vy >> 5);
    vz = r_u32(object + 0x1Cu);
    w_u32(object + 12u, py);
    pz = r_u32(object + 16u);
    w_u32(object + 16u, pz + (uint32)((sint32)vz >> 5));
    return 0u;
}

void game_update_weapon_projectile(uint32 projectile)
{
    uint32 target, player, x, y, z, value, callback, identifier;
    FUNCTION_MARKER(0x8008068C, "GAME.OVL");
    target = r_u32(projectile + 0x178u);
    player = r_u32(0x80040FDCu);
    if (target == player) {
        value = frame_number;
        w_u32(0x800ECE68u, 1u);
        if ((value & 1u) != 0u)
            w_u32(projectile + 0x9Cu, r_u32(projectile + 0x9Cu) - 1u);
        x = r_u32(projectile + 0xFCu);
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 2));
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0x104u, (uint32)((sint32)z >> 2));
        w_u32(projectile + 0x100u, (uint32)((sint32)y >> 2));
        game_integrate_projectile(projectile);
        x = r_u32(projectile + 0xFCu);
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0xFCu, x << 2);
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0x104u, z << 2);
        w_u32(projectile + 0x100u, y << 2);
    } else {
        w_u32(projectile + 0x9Cu, r_u32(projectile + 0x9Cu) - 1u);
        game_integrate_projectile(projectile);
    }
    if (r_s32(projectile + 0x9Cu) > 0)
        return;
    if (r_u32(projectile) == 211u) {
        callback = r_u32(projectile + 0x48u);
        psx_dispatch_guest_call(callback, 1u, projectile, 0u, 0u);
        return;
    }
    callback = 0x80081294u;
    if (target != 0u) {
        identifier = r_u16(target + 0x24Au);
        if (identifier == r_u16(projectile + 0x17Cu))
            callback = 0x80080B8Cu;
    }
    w_u32(projectile + 0x40u, callback);
    w_u32(projectile + 0x9Cu, 120u);
}

void game_update_profile_0c_projectile(uint32 projectile)
{
    uint32 lifetime;
    FUNCTION_MARKER(0x800807D8, "GAME.OVL");
    game_integrate_projectile(projectile);
    lifetime = r_u32(projectile + 0x9Cu) - 1u;
    w_u32(projectile + 0x9Cu, lifetime);
    if ((sint32)lifetime <= 0) {
        w_u32(projectile + 0x40u, 0x80080828u);
        w_u32(projectile + 0x9Cu, 16u);
    }
}

void game_update_expiring_projectile(uint32 projectile)
{
    uint32 lifetime, callback;
    FUNCTION_MARKER(0x80081294, "GAME.OVL");
    game_integrate_projectile(projectile);
    lifetime = r_u32(projectile + 0x9Cu) - 1u;
    w_u32(projectile + 0x9Cu, lifetime);
    if ((sint32)lifetime < 0) {
        callback = r_u32(projectile + 0x48u);
        psx_dispatch_guest_call(callback, 1u, projectile, 0u, 0u);
    }
}

void game_update_auxiliary_projectile(uint32 projectile)
{
    uint32 lifetime, callback;
    FUNCTION_MARKER(0x800812E0, "GAME.OVL");
    game_integrate_projectile(projectile);
    lifetime = r_u32(projectile + 0x9Cu) - 1u;
    w_u32(projectile + 0x9Cu, lifetime);
    if ((sint32)lifetime < 0) {
        callback = r_u32(projectile + 0x48u);
        psx_dispatch_guest_call(callback, 1u, projectile, 0u, 0u);
    }
}

void game_split_projectile(uint32 projectile)
{
    SVECTOR offset;
    uint32 coordinate, index, state, even_x, even_y, even_z, owner, identifier;
    EFFECT *effect;
    uint32 x, y, z, squared, value, product, px, py, pz, scale, callback;
    sint32 length;
    FUNCTION_MARKER(0x80080828, "GAME.OVL");
    memcpy(&offset, psx_addr(0x8007460Cu, 8u), 8u);
    coordinate = r_u32(projectile + 8u);
    game_emit_wide_particles(32u, coordinate, coordinate, coordinate, 0u, 0u, 0u);
    coordinate = r_u32(projectile + 8u);
    game_emit_narrow_particles(32u, coordinate, coordinate, coordinate, 0u, 0u, 0u);
    for (index = 0u; index < 32u; ++index) {
        effect = game_create_profile_effect_native(projectile, projectile, &offset, &combat_settings.shots.split);
        if (effect == NULL)
            continue;
        state = random_streams.scene_seed;
        effect->palette = &streak_colors[STREAK_SCATTER];
        state = (uint32)((sint32)state >> 1) ^ (state << 3);
        x = state & 32767u;
        even_x = (uint32)((sint32)state >> 1) ^ (state << 3);
        x -= even_x & 32767u;
        squared = x * x;
        state = (uint32)((sint32)even_x >> 1) ^ (even_x << 3);
        y = state & 32767u;
        even_y = (uint32)((sint32)state >> 1) ^ (state << 3);
        y -= even_y & 32767u;
        squared += y * y;
        effect->maximum_shift = 3u;
        effect->lifetime = 16u;
        state = (uint32)((sint32)even_y >> 1) ^ (even_y << 3);
        z = state & 32767u;
        even_z = (uint32)((sint32)state >> 1) ^ (state << 3);
        z -= even_z & 32767u;
        owner = r_u32(projectile + 0x160u);
        squared += z * z;
        effect->owner = owner;
        identifier = r_u16(projectile + 0x164u);
        random_streams.scene_seed = (uint32)(even_x);
        random_streams.scene_seed = (uint32)(even_y);
        random_streams.scene_seed = (uint32)(even_z);
        effect->owner_id = (uint16)identifier;
        length = (sint32)SquareRoot0((sint32)squared);
        if (length == 0)
            length = 1;
        effect->velocity.vx = (sint32)((uint32)((sint32)(x * 2000u) / length));
        effect->velocity.vy = (sint32)((uint32)((sint32)(y * 2000u) / length));
        effect->velocity.vz = (sint32)((uint32)((sint32)(z * 2000u) / length));
        x = (uint32)effect->velocity.vx;
        scale = combat_settings.shots.hull.streak_scale;
        product = x * scale;
        y = (uint32)effect->velocity.vy;
        effect->streak[0] = (sint16)(uint16)(product);
        scale = combat_settings.shots.hull.streak_scale;
        product = y * scale;
        value = (uint32)effect->position.vx;
        x = (uint32)effect->velocity.vx;
        z = (uint32)effect->velocity.vz;
        px = value + x;
        pz = (uint32)effect->position.vz;
        effect->streak[1] = (sint16)(uint16)(product);
        scale = combat_settings.shots.hull.streak_scale;
        effect->position.vx = (sint32)(px);
        product = z * scale;
        py = (uint32)effect->position.vy;
        y = (uint32)effect->velocity.vy;
        z = (uint32)effect->velocity.vz;
        effect->position.vy = (sint32)(py + y);
        effect->damage_source = DAMAGE_PLAYER_BURST_BOLT;
        effect->position.vz = (sint32)(pz + z);
        effect->category = (uint16)(214u);
        effect->streak[2] = (sint16)(uint16)(product);
    }
    callback = r_u32(projectile + 0x48u);
    psx_dispatch_guest_call(callback, 1u, projectile, 0u, 0u);
}

void game_update_homing_projectile(uint32 projectile)
{
    uint32 lifetime, callback, target, identifier, x, y, z, value, kind;
    VECTOR saved, direction, side, vertical;
    FUNCTION_MARKER(0x80080B8C, "GAME.OVL");
    lifetime = r_u32(projectile + 0x9Cu) - 1u;
    w_u32(projectile + 0x9Cu, lifetime);
    if ((sint32)lifetime <= 0) {
        callback = r_u32(projectile + 0x48u);
        psx_dispatch_guest_call(callback, 1u, projectile, 0u, 0u);
        return;
    }
    target = r_u32(projectile + 0x178u);
    if (target == r_u32(0x80040FDCu))
        w_u32(0x800ECE68u, 1u);
    identifier = r_u16(target + 0x24Au);
    if (identifier != r_u16(projectile + 0x17Cu) || target == 0u) {
        w_u32(projectile + 0x40u, 0x80081294u);
        game_update_expiring_projectile(projectile);
        return;
    }
    saved.vx = r_s32(projectile + 0xFCu);
    saved.vy = r_s32(projectile + 0x100u);
    saved.vz = r_s32(projectile + 0x104u);
    x = r_u32(target + 8u);
    value = r_u32(projectile + 8u);
    w_u32(projectile + 0xFCu, x - value);
    y = r_u32(target + 12u);
    value = r_u32(projectile + 12u);
    w_u32(projectile + 0x100u, y - value);
    z = r_u32(target + 16u);
    value = r_u32(projectile + 16u);
    x = r_u32(projectile + 0xFCu);
    w_u32(projectile + 0x104u, z - value);
    direction.vx = (sint32)x;
    direction.vy = r_s32(projectile + 0x100u);
    direction.vz = r_s32(projectile + 0x104u);
    vector_normalize((VECTOR *)psx_addr(projectile + 0xFCu, 12u),
        (VECTOR *)psx_addr(projectile + 0xFCu, 12u));
    kind = r_u32(projectile);
    if (kind == 210u) {
        x = r_u32(projectile + 0xFCu);
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 5));
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0x104u, (uint32)((sint32)z >> 5));
        w_u32(projectile + 0x100u, (uint32)((sint32)y >> 5));
        vector_normalize(&saved, &saved);
        vector_normalize(&direction, &direction);
        value = (uint32)saved.vx - (uint32)direction.vx;
        if ((sint32)value < 0)
            value = 0u - value;
        if ((sint32)value >= 129) {
            value = (uint32)saved.vy - (uint32)direction.vy;
            if ((sint32)value < 0)
                value = 0u - value;
            if ((sint32)value >= 129) {
                value = (uint32)saved.vz - (uint32)direction.vz;
                if ((sint32)value < 0)
                    value = 0u - value;
                if ((sint32)value >= 129) {
                    OuterProduct12(&direction, &saved, &side);
                    vector_normalize(&side, &side);
                    OuterProduct12(&direction, &side, &vertical);
                    vector_normalize(&vertical, &vertical);
                    w_u16(projectile + 0x11Cu, (uint16)side.vx);
                    w_u16(projectile + 0x122u, (uint16)side.vy);
                    w_u16(projectile + 0x128u, (uint16)side.vz);
                    w_u16(projectile + 0x11Eu, (uint16)vertical.vx);
                    w_u16(projectile + 0x124u, (uint16)vertical.vy);
                    w_u16(projectile + 0x12Au, (uint16)vertical.vz);
                    w_u16(projectile + 0x120u, (uint16)direction.vx);
                    w_u16(projectile + 0x126u, (uint16)direction.vy);
                    w_u16(projectile + 0x12Cu, (uint16)direction.vz);
                }
            }
        }
    } else {
        x = r_u32(projectile + 0xFCu);
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 3));
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0x100u, (uint32)((sint32)y >> 3));
        kind = r_u32(projectile);
        w_u32(projectile + 0x104u, (uint32)((sint32)z >> 3));
        if (kind - 205u < 2u) {
            x = r_u32(projectile + 0xFCu);
            z = r_u32(projectile + 0x104u);
            w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 3));
            y = r_u32(projectile + 0x100u);
            w_u32(projectile + 0x104u, (uint32)((sint32)z >> 3));
            w_u32(projectile + 0x100u, (uint32)((sint32)y >> 3));
        }
    }
    if (target == r_u32(0x80040FDCu)) {
        x = r_u32(projectile + 0xFCu);
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 2));
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0x104u, (uint32)((sint32)z >> 2));
        w_u32(projectile + 0x100u, (uint32)((sint32)y >> 2));
        game_integrate_projectile(projectile);
        x = r_u32(projectile + 0xFCu);
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0xFCu, x << 2);
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0x104u, z << 2);
        w_u32(projectile + 0x100u, y << 2);
    } else {
        game_integrate_projectile(projectile);
    }
}

void game_update_speed_gated_projectile(uint32 projectile)
{
    uint32 lifetime, callback, target, identifier, x, y, z, value, kind;
    VECTOR saved, direction, side, vertical;
    FUNCTION_MARKER(0x80080EF4, "GAME.OVL");
    lifetime = r_u32(projectile + 0x9Cu) - 1u;
    w_u32(projectile + 0x9Cu, lifetime);
    if ((sint32)lifetime <= 0) {
        callback = r_u32(projectile + 0x48u);
        psx_dispatch_guest_call(callback, 1u, projectile, 0u, 0u);
        return;
    }
    target = r_u32(projectile + 0x178u);
    x = r_u32(target + 0x14u);
    y = r_u32(target + 0x18u);
    z = r_u32(target + 0x1Cu);
    if (vector_length_approx((sint32)x >> 8, (sint32)y >> 8, (sint32)z >> 8) < 256)
        w_u32(projectile + 0x40u, 0x80081294u);
    if (target == r_u32(0x80040FDCu))
        w_u32(0x800ECE68u, 1u);
    identifier = r_u16(target + 0x24Au);
    if (identifier != r_u16(projectile + 0x17Cu) || target == 0u) {
        w_u32(projectile + 0x40u, 0x80081294u);
        game_update_expiring_projectile(projectile);
        return;
    }
    saved.vx = r_s32(projectile + 0xFCu);
    saved.vy = r_s32(projectile + 0x100u);
    saved.vz = r_s32(projectile + 0x104u);
    x = r_u32(target + 8u);
    value = r_u32(projectile + 8u);
    w_u32(projectile + 0xFCu, x - value);
    y = r_u32(target + 12u);
    value = r_u32(projectile + 12u);
    w_u32(projectile + 0x100u, y - value);
    z = r_u32(target + 16u);
    value = r_u32(projectile + 16u);
    x = r_u32(projectile + 0xFCu);
    w_u32(projectile + 0x104u, z - value);
    direction.vx = (sint32)x;
    direction.vy = r_s32(projectile + 0x100u);
    direction.vz = r_s32(projectile + 0x104u);
    vector_normalize((VECTOR *)psx_addr(projectile + 0xFCu, 12u),
        (VECTOR *)psx_addr(projectile + 0xFCu, 12u));
    kind = r_u32(projectile);
    if (kind == 210u) {
        x = r_u32(projectile + 0xFCu);
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 5));
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0x104u, (uint32)((sint32)z >> 5));
        w_u32(projectile + 0x100u, (uint32)((sint32)y >> 5));
        vector_normalize(&saved, &saved);
        vector_normalize(&direction, &direction);
        value = (uint32)saved.vx - (uint32)direction.vx;
        if ((sint32)value < 0)
            value = 0u - value;
        if ((sint32)value >= 129) {
            value = (uint32)saved.vy - (uint32)direction.vy;
            if ((sint32)value < 0)
                value = 0u - value;
            if ((sint32)value >= 129) {
                value = (uint32)saved.vz - (uint32)direction.vz;
                if ((sint32)value < 0)
                    value = 0u - value;
                if ((sint32)value >= 129) {
                    OuterProduct12(&direction, &saved, &side);
                    vector_normalize(&side, &side);
                    OuterProduct12(&direction, &side, &vertical);
                    vector_normalize(&vertical, &vertical);
                    w_u16(projectile + 0x11Cu, (uint16)side.vx);
                    w_u16(projectile + 0x122u, (uint16)side.vy);
                    w_u16(projectile + 0x128u, (uint16)side.vz);
                    w_u16(projectile + 0x11Eu, (uint16)vertical.vx);
                    w_u16(projectile + 0x124u, (uint16)vertical.vy);
                    w_u16(projectile + 0x12Au, (uint16)vertical.vz);
                    w_u16(projectile + 0x120u, (uint16)direction.vx);
                    w_u16(projectile + 0x126u, (uint16)direction.vy);
                    w_u16(projectile + 0x12Cu, (uint16)direction.vz);
                }
            }
        }
    } else {
        x = r_u32(projectile + 0xFCu);
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 3));
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0x100u, (uint32)((sint32)y >> 3));
        kind = r_u32(projectile);
        w_u32(projectile + 0x104u, (uint32)((sint32)z >> 3));
        if (kind - 205u < 2u) {
            x = r_u32(projectile + 0xFCu);
            z = r_u32(projectile + 0x104u);
            w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 3));
            y = r_u32(projectile + 0x100u);
            w_u32(projectile + 0x104u, (uint32)((sint32)z >> 3));
            w_u32(projectile + 0x100u, (uint32)((sint32)y >> 3));
        }
    }
    if (target == r_u32(0x80040FDCu)) {
        x = r_u32(projectile + 0xFCu);
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 2));
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0x104u, (uint32)((sint32)z >> 2));
        w_u32(projectile + 0x100u, (uint32)((sint32)y >> 2));
        game_integrate_projectile(projectile);
        x = r_u32(projectile + 0xFCu);
        z = r_u32(projectile + 0x104u);
        w_u32(projectile + 0xFCu, x << 2);
        y = r_u32(projectile + 0x100u);
        w_u32(projectile + 0x104u, z << 2);
        w_u32(projectile + 0x100u, y << 2);
    } else {
        game_integrate_projectile(projectile);
    }
}

uint32 game_remove_fragmenting_projectile(uint32 projectile)
{
    sint32 count;
    FUNCTION_MARKER(0x80081408, "GAME.OVL");
    if (r_s32(projectile + 0x9Cu) > 0) {
        count = (sint32)(sint16)random_between(6, 12);
        game_emit_projectile_fragments(projectile + 8u, projectile, count, 0u);
    }
    game_detach_object_trails(projectile);
    return game_mark_object_for_removal(projectile);
}

sint32 game_decrement_nonnegative(sint32 value)
{
    uint32 result;
    FUNCTION_MARKER(0x800815E0, "GAME.OVL");
    result = (uint32)value - 1u;
    return (sint32)result < 0 ? 0 : (sint32)result;
}

sint32 game_wrap_signed_angle(uint32 angle)
{
    FUNCTION_MARKER(0x800815F8, "GAME.OVL");
    angle &= 4095u;
    if (angle >= 2048u)
        angle -= 4096u;
    return (sint32)angle;
}

sint32 game_set_acceleration_from_angles(uint32 object, uint32 scale)
{
    uint32 angle, component;
    sint32 result;
    FUNCTION_MARKER(0x800818F8, "GAME.OVL");
    angle = r_u32(object + 0x20u);
    component = (uint32)math_scale_sin(scale, angle);
    angle = r_u32(object + 0x24u);
    result = math_scale_cos(component, 0u - angle);
    angle = r_u32(object + 0x20u);
    w_u32(object + 0xFCu, (uint32)result);
    component = (uint32)math_scale_cos(scale, angle);
    angle = r_u32(object + 0x24u);
    result = math_scale_cos(component, 0u - angle);
    angle = r_u32(object + 0x24u);
    w_u32(object + 0x104u, (uint32)result);
    result = math_scale_sin(scale, 0u - angle);
    w_u32(object + 0x100u, (uint32)result);
    return result;
}

sint32 game_reduce_without_sign_change(sint32 value, uint32 step)
{
    sint32 sign, current_sign;
    uint32 result;
    FUNCTION_MARKER(0x8008197C, "GAME.OVL");
    sign = integer_sign(value);
    current_sign = integer_sign(value);
    result = (uint32)value + (uint32)current_sign * (0u - step);
    return integer_sign((sint32)result) == sign ? (sint32)result : 0;
}

uint32 game_canonicalize_object_angles(uint32 object)
{
    uint32 x, y, z, condition;
    FUNCTION_MARKER(0x800819EC, "GAME.OVL");
    x = r_u32(object + 0x20u);
    y = r_u32(object + 0x24u);
    w_u32(object + 0x20u, x & 4095u);
    z = r_u32(object + 0x28u);
    w_u32(object + 0x24u, y & 4095u);
    y = r_u32(object + 0x24u);
    condition = y - 1025u;
    w_u32(object + 0x28u, z & 4095u);
    if (condition < 1024u) {
        z = r_u32(object + 0x28u);
        x = r_u32(object + 0x20u);
        w_u32(object + 0x28u, z + 2048u);
        y = r_u32(object + 0x24u);
        w_u32(object + 0x20u, x + 2048u);
        w_u32(object + 0x24u, 2048u - y);
    }
    x = r_u32(object + 0x20u);
    y = r_u32(object + 0x24u);
    w_u32(object + 0x20u, x & 4095u);
    z = r_u32(object + 0x28u);
    w_u32(object + 0x24u, y & 4095u);
    y = r_u32(object + 0x24u);
    condition = y - 2049u;
    w_u32(object + 0x28u, z & 4095u);
    if (condition < 1023u) {
        x = r_u32(object + 0x20u);
        y = r_u32(object + 0x24u);
        w_u32(object + 0x20u, x + 2048u);
        z = r_u32(object + 0x28u);
        w_u32(object + 0x24u, y - 2048u);
        w_u32(object + 0x28u, z + 2048u);
    }
    x = r_u32(object + 0x20u);
    z = r_u32(object + 0x28u);
    w_u32(object + 0x20u, x & 4095u);
    y = r_u32(object + 0x24u);
    w_u32(object + 0x28u, z & 4095u);
    w_u32(object + 0x24u, y & 4095u);
    return y & 4095u;
}

sint32 game_set_acceleration_from_basis(uint32 object, uint32 scale)
{
    uint32 x, y, z;
    FUNCTION_MARKER(0x80081AC8, "GAME.OVL");
    x = (uint32)(sint32)r_s16(object + 0x120u) * scale;
    y = (uint32)(sint32)r_s16(object + 0x126u) * scale;
    z = (uint32)(sint32)r_s16(object + 0x12Cu) * scale;
    w_u32(object + 0xFCu, (uint32)((sint32)x >> 12));
    w_u32(object + 0x100u, (uint32)((sint32)y >> 12));
    w_u32(object + 0x104u, (uint32)((sint32)z >> 12));
    return (sint32)z >> 12;
}

uint32 game_step_toward_angle(uint32 target, uint32 current, sint32 limit)
{
    sint32 difference, sign, magnitude;
    FUNCTION_MARKER(0x80081D0C, "GAME.OVL");
    difference = game_wrap_signed_angle(target - current);
    sign = integer_sign(difference);
    magnitude = difference < 0 ? -difference : difference;
    if (limit < magnitude)
        magnitude = limit;
    return current + (uint32)sign * (uint32)magnitude;
}

uint32 game_create_view_controller(void)
{
    uint32 object, offset, identifier, model;
    FUNCTION_MARKER(0x8008246C, "GAME.OVL");
    object = game_create_object(0u, 0u, 0u, 300u, 0u);
    offset = r_u32(0x800ECBD0u) * 44u;
    identifier = (uint32)(sint32)r_s16(0x800ECBEEu + offset);
    w_u32(object + 0x74u, identifier);
    identifier = (uint32)(sint32)r_s16(0x800ECBEEu + offset);
    XASSERT(identifier < MODEL_CAPACITY);
    model = model_table.records[identifier].mesh;
    w_u32(object + 0x3Cu, 0x80081D84u);
    w_u16(object + 0x228u, (uint16)-1240);
    w_u16(object + 0x224u, 0u);
    w_u32(object + 0x214u, 0u);
    w_u16(object + 0x226u, 0u);
    w_u32(object + 0x218u, 0u);
    w_u32(object + 0x21Cu, 0u - 1240u);
    w_u32(object + 0x64u, model);
    return object;
}

uint32 game_cycle_view_mode(void)
{
    sint32 index, mode;
    uint32 state, player;
    FUNCTION_MARKER(0x80082530, "GAME.OVL");
    index = (sint32)(sint16)display_options.view_mode + 1;
    index %= 3;
    mode = (sint32)camera_state.mode;
    display_options.view_mode = (uint16)index;
    if (mode >= 4) {
        camera_state.mode = 3u;
        w_u32(0x800ECE70u, 1u);
        return 1u;
    }
    state = r_u32(0x800ECE70u);
    if (state == 1u) {
        w_u32(0x800ECE70u, 0u);
    } else {
        player = r_u32(0x80040FDCu);
        camera_state.mode = 4u;
        w_u32(0x8004EB1Cu, player);
    }
    return 4u;
}

void game_draw_screen_flash(void)
{
    uint32 red, green, blue, packet, width, height, table, page, value;
    FUNCTION_MARKER(0x800825DC, "GAME.OVL");
    red = r_u32(0x800ECE9Cu);
    green = r_u32(0x800ECEA0u);
    blue = r_u32(0x800ECEA4u);
    if (red + green + blue == 0u && (sint32)scene_loading.fade <= 0)
        return;
    packet = r_u32(0x80040690u);
    w_u32(0x80040690u, packet + 16u);
    setTile(psx_addr(packet, 16u));
    setSemiTrans(psx_addr(packet, 16u), 1);
    red = r_u32(0x800ECE9Cu);
    width = video_view.width;
    height = video_view.height;
    w_u8(packet + 4u, (uint8)red);
    green = r_u32(0x800ECEA0u);
    w_u8(packet + 5u, (uint8)green);
    blue = r_u32(0x800ECEA4u);
    w_u16(packet + 8u, 0u);
    w_u16(packet + 10u, 0u);
    w_u16(packet + 12u, (uint16)width);
    w_u16(packet + 14u, (uint16)height);
    w_u8(packet + 6u, (uint8)blue);
    red = r_u32(0x800ECE9Cu) - 5u;
    green = r_u32(0x800ECEA0u) - 5u;
    blue = r_u32(0x800ECEA4u) - 5u;
    w_u32(0x800ECE9Cu, red);
    w_u32(0x800ECEA0u, green);
    w_u32(0x800ECEA4u, blue);
    if ((sint32)red < 0)
        w_u32(0x800ECE9Cu, 0u);
    if ((sint32)green < 0)
        w_u32(0x800ECEA0u, 0u);
    if ((sint32)blue < 0)
        w_u32(0x800ECEA4u, 0u);
    table = r_u32(0x8004608Cu) + 0x70u;
    AddPrim(psx_addr(table, 4u), psx_addr(packet, 16u));
    if ((sint32)scene_loading.fade <= 0)
        return;
    packet = r_u32(0x80040690u);
    page = GetTPage(0, 2, 0, 0);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12u), 1, 1, (uint16)page, NULL);
    table = r_u32(0x8004608Cu) + 0x70u;
    AddPrim(psx_addr(table, 4u), psx_addr(packet, 12u));
    value = scene_loading.fade - 10u;
    w_u32(0x80040690u, packet + 12u);
    scene_loading.fade = (uint32)(value);
    if ((sint32)value < 0)
        scene_loading.fade = (uint32)(0u);
    red = r_u32(0x800ECE9Cu) - 5u;
    green = r_u32(0x800ECEA0u) - 5u;
    blue = r_u32(0x800ECEA4u) - 5u;
    w_u32(0x800ECE9Cu, red);
    w_u32(0x800ECEA0u, green);
    w_u32(0x800ECEA4u, blue);
    if ((sint32)red < 0)
        w_u32(0x800ECE9Cu, 0u);
    if ((sint32)green < 0)
        w_u32(0x800ECEA0u, 0u);
    if ((sint32)blue < 0)
        w_u32(0x800ECEA4u, 0u);
}

void game_update_view_controller(uint32 object)
{
    uint32 red, green, blue, base_red, base_green, base_blue, player, value, scale;
    uint32 x, y, z, timing, amplitude;
    sint32 mode;
    VECTOR position;
    SVECTOR angles;
    MATRIX delta, light;
    MATRIX cockpit = {0}, instruments = {0};
    mode = (sint32)camera_state.mode;
    FUNCTION_MARKER(0x80081D8C, "GAME.OVL");
    if (mode < 4 && r_u32(0x800ECE70u) == 1u &&
        (r_u8(0x800ECE98u) != 0u || r_u8(0x800ECE99u) != 0u || r_u8(0x800ECE9Au) != 0u)) {
        red = r_u8(0x800ECE98u);
        base_red = lighting.background[0];
        green = r_u8(0x800ECE99u);
        blue = r_u8(0x800ECE9Au);
        base_green = lighting.background[1];
        base_blue = lighting.background[2];
        red += base_red;
        green += base_green;
        blue += base_blue;
        SetBackColor(red < 256u ? red : 255u, green < 256u ? green : 255u, blue < 256u ? blue : 255u);
    }
    if (camera_state.alternate_follow != 0u || r_u32(0x800EC884u) != 0u)
        return;
    mode = (sint32)camera_state.mode;
    if (mode >= 4) {
        value = r_u32(0x8004EB1Cu);
        player = r_u32(0x80040FDCu);
        if (value != player)
            return;
        value = 0u;
    } else {
        value = r_u32(0x800ECE70u);
    }
    if (value == 0u) {
        game_flight.pitch.view_offset = (sint32)(0u);
        game_flight.yaw.view_offset = (sint32)(0u);
        game_flight.roll.view_offset = (sint32)(0u);
        game_flight.view_thrust = (sint32)(0u);
    }
    game_apply_transposed_matrix_native((const MATRIX *)psx_addr(object + 0x11Cu, 18u),
        (VECTOR *)psx_addr(object + 0x214u, 12u), &position);
    w_u32(object + 8u, (uint32)position.vx);
    w_u32(object + 12u, (uint32)position.vy);
    w_u32(object + 16u, (uint32)position.vz);
    matrix_copy_rotation_to_native(&cockpit, object + 0x11Cu);
    x = (uint32)((sint32)cockpit.m[0][0] * 8 / 5);
    y = (uint32)((sint32)cockpit.m[0][1] * 8 / 5);
    z = (uint32)((sint32)cockpit.m[0][2] * 8 / 5);
    cockpit.m[0][0] = (sint16)x;
    timing = video_standard;
    cockpit.m[0][1] = (sint16)y;
    cockpit.m[0][2] = (sint16)z;
    if (timing != 0u) {
        x = (uint32)(sint32)cockpit.m[1][0];
        scale = video_pal_scale_numerator;
        x *= scale;
        y = (uint32)(sint32)cockpit.m[1][1] * scale;
        z = (uint32)(sint32)cockpit.m[1][2] * scale;
        cockpit.m[1][0] = (sint16)((sint32)x / 240);
        cockpit.m[1][1] = (sint16)((sint32)y / 240);
        cockpit.m[1][2] = (sint16)((sint32)z / 240);
    }
    if (camera_state.mode == 3u && r_u32(0x800ECE70u) == 1u) {
        amplitude = (uint32)(game_flight.view_thrust >> 1);
        x = (uint32)(sint32)cockpit.m[2][0] * amplitude;
        y = (uint32)(sint32)cockpit.m[2][1] * amplitude;
        z = (uint32)(sint32)cockpit.m[2][2] * amplitude;
        game_flight.view_thrust = (sint32)(amplitude);
        camera_state.render.t[0] = (sint32)(r_u32(object + 8u) + (uint32)((sint32)x >> 10));
        camera_state.render.t[1] = (sint32)(r_u32(object + 12u) + (uint32)((sint32)y >> 10));
        camera_state.render.t[2] = (sint32)(r_u32(object + 16u) + (uint32)((sint32)z >> 10));
    } else {
        camera_state.render.t[0] = (sint32)(r_u32(object + 8u));
        camera_state.render.t[1] = (sint32)(r_u32(object + 12u));
        camera_state.render.t[2] = (sint32)(r_u32(object + 16u));
    }
    SetTransMatrix(&camera_state.render);
    x = (uint32)game_flight.pitch.view_offset;
    z = (uint32)game_flight.roll.view_offset;
    angles.vx = (sint16)((sint32)x >> 8);
    y = (uint32)game_flight.yaw.view_offset;
    angles.vz = (sint16)((sint32)z >> 8);
    angles.vy = (sint16)((sint32)y >> 8);
    RotMatrix(&angles, &delta);
    MulMatrix0(&cockpit, &delta,
        &cockpit);
    matrix_copy_rotation_to_native(&instruments, object + 0x11Cu);
    x = (uint32)((sint32)instruments.m[0][0] * 8 / 5);
    y = (uint32)((sint32)instruments.m[0][1] * 8 / 5);
    z = (uint32)((sint32)instruments.m[0][2] * 8 / 5);
    instruments.m[0][0] = (sint16)x;
    timing = video_standard;
    instruments.m[0][1] = (sint16)y;
    instruments.m[0][2] = (sint16)z;
    if (timing != 0u) {
        x = (uint32)(sint32)instruments.m[1][0];
        scale = video_pal_scale_numerator;
        x *= scale;
        y = (uint32)(sint32)instruments.m[1][1] * scale;
        z = (uint32)(sint32)instruments.m[1][2] * scale;
        instruments.m[1][0] = (sint16)((sint32)x / 240);
        instruments.m[1][1] = (sint16)((sint32)y / 240);
        instruments.m[1][2] = (sint16)((sint32)z / 240);
    }
    angles.vx = (sint16)(angles.vx >> 1);
    angles.vy = (sint16)(angles.vy >> 1);
    angles.vz = (sint16)(angles.vz >> 1);
    RotMatrix(&angles, &delta);
    MulMatrix0(&instruments, &delta,
        &instruments);
    player = r_u32(0x80040FDCu);
    light.m[0][0] = r_s16(player + 0x11Cu);
    light.m[1][0] = r_s16(player + 0x11Eu);
    light.m[2][0] = r_s16(player + 0x120u);
    light.m[0][1] = r_s16(player + 0x122u);
    light.m[1][1] = r_s16(player + 0x124u);
    light.m[2][1] = r_s16(player + 0x126u);
    light.m[0][2] = r_s16(player + 0x128u);
    value = r_u16(player + 0x12Au);
    mesh_draw_state.primitive_flags = 0u;
    light.m[1][2] = (sint16)value;
    value = r_u16(player + 0x12Cu);
    mesh_draw_state.depth_mode = 0xFFFFFFFFu;
    light.m[2][2] = (sint16)value;
    MulMatrix0(&lighting.directions, &light, &light);
    SetLightMatrix(&light);
    SetRotMatrix(&cockpit);
    game_draw_flight_hud(&cockpit, &camera_state.render, &instruments);
    red = lighting.background[0];
    green = lighting.background[1];
    blue = lighting.background[2];
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetBackColor(red, green, blue);
    w_u8(0x800ECE98u, 0u);
    w_u8(0x800ECE99u, 0u);
    w_u8(0x800ECE9Au, 0u);
}

void game_initialize_weapon_defaults(void)
{
    FUNCTION_MARKER(0x80082CCC, "GAME.OVL");
    player_defaults.weapon_defaults[0] = 1u;
    player_defaults.shield = 250u;
    player_defaults.hull = 350u;
    w_u32(0x800ED42Cu, 0x800ED3BCu);
    combat_settings.shots.player_hull.speed = 600u;
    combat_settings.shots.player_anti_shield.speed = 600u;
    player_defaults.weapon_defaults[1] = 0u;
    player_defaults.weapon_defaults[2] = 0u;
    combat_settings.shots.hull.speed = 900u;
    combat_settings.shots.anti_shield.speed = 900u;
}

sint32 game_measure_mesh_radius(uint32 mesh)
{
    uint32 vertex, index;
    sint32 count, maximum, length, x, y, z;
    FUNCTION_MARKER(0x8007D2FC, "GAME.OVL");
    maximum = 0;
    index = 0u;
    count = r_s32(mesh + 4u);
    vertex = r_u32(mesh);
    if (count <= 0)
        return maximum;
    do {
        x = r_s16(vertex);
        y = r_s16(vertex + 2u);
        z = r_s16(vertex + 4u);
        length = vector_length_approx(x, y, z);
        if (maximum < length)
            maximum = length;
        count = r_s32(mesh + 4u);
        ++index;
        vertex += 8u;
    } while ((sint32)index < count);
    return maximum;
}

uint32 game_uppercase_text(char *text)
{
    uint32 value;
    FUNCTION_MARKER(0x80097A74, "GAME.OVL");
    do {
        value = (uint8)*text;
        if (value - 97u < 26u)
            *text = (char)(uint8)((uint8)*text + 224u);
        ++text;
    } while (value != 0u);
    return 0u;
}

uint32 game_find_model_name(uint32 name)
{
    uint32 length;
    FUNCTION_MARKER(0x800975C4, "GAME.OVL");
    length = 0u;
    while (r_u8(name + length) != 0u)
        ++length;
    return game_find_model_name_native((const char *)psx_addr(name, (size_t)length + 1u));
}

void game_bind_model_name(uint32 name, uint32 first)
{
    uint32 length;
    FUNCTION_MARKER(0x80097680, "GAME.OVL");
    length = 0u;
    while (r_u8(name + length) != 0u)
        ++length;
    game_bind_model_name_native((const char *)psx_addr(name, (size_t)length + 1u), first);
}

sint32 game_config_set_condition(const uint32 *arguments, uint32 first)
{
    uint32 name, length;
    sint32 value;
    FUNCTION_MARKER(0x80097B2C, "GAME.OVL");
    name = arguments[first + 1u];
    length = 0u;
    while (r_u8(name + length) != 0u)
        ++length;
    value = string_to_integer((const char *)psx_addr(name, (size_t)length + 1u));
    game_model_load.condition = (uint32)((uint32)value);
    return value;
}

void game_config_load_tmd(const uint32 *arguments, uint32 first)
{
    uint32 name, length, index;
    FUNCTION_MARKER(0x800974C8, "GAME.OVL");
    if (game_model_load.condition == 0u)
        return;
    name = arguments[first + 1u];
    game_model_load.selected_count = (uint32)(1u);
    length = 0u;
    while (r_u8(name + length) != 0u)
        ++length;
    index = game_load_tmd_model((const char *)psx_addr(name, (size_t)length + 1u));
    name = arguments[first + 1u];
    game_model_load.first_model = (uint32)(index);
    game_bind_model_name(name, index);
}

static void game_load_bound_bundle_body(const char *name)
{
    uint32 index;
    index = game_load_resource_bundle(name);
    game_model_load.first_model = (uint32)(index);
    game_bind_model_name_native(name, index);
}

void game_load_bound_bundle(uint32 name)
{
    uint32 length;
    FUNCTION_MARKER(0x8009756C, "GAME.OVL");
    game_model_load.selected_count = (uint32)(1u);
    length = 0u;
    while (r_u8(name + length) != 0u)
        ++length;
    game_load_bound_bundle_body((const char *)psx_addr(name, (size_t)length + 1u));
}

void game_load_bound_bundle_native(const char *name)
{
    game_model_load.selected_count = (uint32)(1);
    game_load_bound_bundle_body(name);
}

void game_config_load_bundle(const uint32 *arguments, uint32 first)
{
    uint32 condition;
    FUNCTION_MARKER(0x80097528, "GAME.OVL");
    condition = game_model_load.condition;
    video_texture_blend = 1u;
    if (condition != 0u)
        game_load_bound_bundle(arguments[first + 1u]);
}

void game_stop_config_parse(void)
{
    FUNCTION_MARKER(0x800975B4, "GAME.OVL");
    game_model_load.parsing = (uint32)(0u);
}

void game_scale_mesh(uint32 mesh, uint32 scale)
{
    uint32 vertex, index, x, y, z;
    sint32 count;
    FUNCTION_MARKER(0x8007D050, "GAME.OVL");
    count = r_s32(mesh + 4u);
    vertex = r_u32(mesh);
    for (index = 0u; (sint32)index < count; ++index) {
        x = (uint32)(sint32)r_s16(vertex) * scale;
        y = (uint32)(sint32)r_s16(vertex + 2u) * scale;
        z = (uint32)(sint32)r_s16(vertex + 4u) * scale;
        w_u16(vertex, (uint16)((sint32)x / 4096));
        w_u16(vertex + 2u, (uint16)((sint32)y / 4096));
        w_u16(vertex + 4u, (uint16)((sint32)z / 4096));
        vertex += 8u;
    }
}

void game_config_scale_models(const uint32 *arguments, uint32 first)
{
    uint32 condition, index, name, length, base, scale;
    sint32 count;
    condition = game_model_load.condition;
    FUNCTION_MARKER(0x80097838, "GAME.OVL");
    if (condition == 0u)
        return;
    count = (sint32)game_model_load.selected_count;
    if (count <= 0)
        return;
    index = 0u;
    do
    {
        MODEL_RECORD *model;
        name = arguments[first + 1u];
        length = 0u;
        while (r_u8(name + length) != 0u)
        {
            ++length;
        }
        scale = (uint32)string_to_integer((const char *)psx_addr(name, (size_t)length + 1u));
        base = game_model_load.first_model;
        XASSERT(base + index < MODEL_CAPACITY);
        model = &model_table.records[base + index];
        game_scale_mesh(model->mesh, scale);
        game_initialize_model_bounds(model);
        ++index;
        count = (sint32)game_model_load.selected_count;
    } while ((sint32)index < count);
}

static void game_dispatch_config_command(const GAME_CONFIG_COMMAND *command, const uint32 *arguments, uint32 first)
{
    if (command->no_arguments) {
        command->no_arguments();
        return;
    }
    if (command->arguments_only) {
        command->arguments_only(arguments, first);
        return;
    }
    if (command->arguments_result) {
        command->arguments_result(arguments, first);
        return;
    }
    abort();
}

void game_load_configuration(const char *name)
{
    uint32 arguments[20];
    uint32 line, size, data, loaded, cursor, end, count, text, length;
    const GAME_CONFIG_COMMAND *callback;
    sint32 command;
    FUNCTION_MARKER(0x80097910, "GAME.OVL");
    line = heap_alloc_back(3000u);
    size = disc_file_size(name);
    if (size == 0u)
        return;
    data = heap_alloc_back(size);
    loaded = resource_load_into(name, data);
    if (loaded == 0u)
        return;
    cursor = data;
    end = data + loaded;
    game_model_load.parsing = (uint32)(1u);
    do {
        w_u32(0x8011A3B8u, 0u);
        cursor = config_read_line(cursor, line);
        if (r_u8(line) != 59u) {
            count = config_split_arguments(line, arguments);
            if ((sint32)count > 0) {
                text = arguments[0];
                length = 0u;
                while (r_u8(text + length) != 0u)
                    ++length;
                command = string_table_find((const char *)psx_addr(text, (size_t)length + 1u), game_config_keywords);
                if (command == -1)
                    diagnostic_report(666u, 0x80075958u, (intptr)name);
                callback = &game_config_commands[command];
                game_dispatch_config_command(callback, arguments, 0u);
            }
        }
    } while (cursor < end && game_model_load.parsing == 1u);
    heap_free(data);
    heap_free(line);
}

void game_stop_scene_stream(void)
{
    uint32 index;
    FUNCTION_MARKER(0x80082F8C, "GAME.OVL");
    stream_stop();
    stream_cancel_current();
    heap_free(r_u32(0x800F2B08u));
    for (index = 0u; index < 20u; ++index)
        VSync(0);
    psx_bios_vsync_callback(NULL);
}

void game_free_effect_payloads(void)
{
    uint32 allocation;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B14BC, "GAME.OVL");
    effect = effect_pool.active_head;
    while (effect != NULL) {
        allocation = effect->heap_reservation;
        if (allocation != 0u)
            heap_free(allocation);
        effect = effect->next;
    }
}
