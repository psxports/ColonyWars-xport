#include "game_functions.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

uint32 game_set_screen_tint(uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x8008281C, "GAME.OVL");
    w_u32(0x800ECE9Cu, red);
    w_u32(0x800ECEA0u, green);
    w_u32(0x800ECEA4u, blue);
    if ((sint32)red >= 256)
        w_u32(0x800ECE9Cu, 255u);
    if ((sint32)green >= 256)
        w_u32(0x800ECEA0u, 255u);
    if ((sint32)blue >= 256)
        w_u32(0x800ECEA4u, 255u);
    return 255u;
}

void game_attach_object_trail(uint32 object, uint32 type)
{
    uint32 slot, offset, sample;
    FUNCTION_MARKER(0x800B2738, "GAME.OVL");
    if (type == 0u)
        return;
    offset = 0u;
    for (slot = 0u; slot < 20u; ++slot, offset += 300u) {
        if (r_u32(0x80124D68u + offset) != 0u)
            continue;
        w_u32(0x80124D68u + offset, type);
        w_u32(0x80124D70u + offset, object);
        w_u32(0x80124D6Cu + offset, 0u);
        w_u32(0x80124D78u + offset, 0u);
        w_u32(0x80124D74u + offset, 0u);
        for (sample = 0u; sample < 10u; ++sample, offset += 28u) {
            w_u32(0x80124C64u + offset, 0u);
            w_u32(0x80124C68u + offset, 0u);
        }
        return;
    }
#ifndef NDEBUG
    printf("failed to attatch trail to object\n");
#endif
}

uint32 game_emit_vector_effect_native(uint32 position, VECTOR *direction, uint32 color, uint32 size)
{
    FUNCTION_MARKER(0x800C734C, "GAME.OVL");
    return game_emit_vector_effect_at_native((const VECTOR *)psx_addr(position, 12u), direction, color, size);
}

uint32 game_emit_vector_effect_at_native(const VECTOR *position, VECTOR *direction, uint32 color, uint32 size)
{
    uint32 random, index, record, value, next;
    sint32 divisor, remainder;
    random = random_streams.scene_seed;
    divisor = (sint32)size >> 1;
    random = (uint32)((sint32)random >> 1) ^ (random << 3);
    if (divisor == 0)
        xport_mips_break(7u);
    remainder = (sint32)(random & 32767u) % divisor;
    index = r_u32(0x800EF4F4u);
    record = 0x800FB5C8u + index * 56u;
    w_u32(record + 16u, 200u);
    w_u32(record + 28u, color & 255u);
    w_u32(record + 32u, (color >> 8) & 255u);
    w_u32(record + 36u, (color >> 16) & 255u);
    w_u32(record + 24u, size + (uint32)remainder);
    w_u32(record, (uint32)position->vx);
    w_u32(record + 4u, (uint32)position->vy);
    w_u32(record + 8u, (uint32)position->vz);
    value = (uint32)direction->vx;
    next = index + 1u;
    random_streams.scene_seed = (uint32)(random);
    w_u32(record + 40u, value);
    w_u32(record + 44u, (uint32)direction->vy);
    value = (uint32)direction->vz;
    w_u32(record + 20u, 20u);
    w_u32(record + 48u, value);
    next = (uint32)((sint32)next % 128);
    w_u32(0x800EF4F4u, next);
    return next;
}

void game_emit_radial_effect(uint32 x, uint32 y, uint32 z, uint32 size, uint32 color)
{
    SVECTOR vertex;
    sint32 screen, projection, flags, divisor, half_width, half_height;
    uint32 object, dx, dy, dz, ax, ay, az, shifts, depth, packet, numerator;
    uint32 left, right, top, bottom, page_x, page_y, palette_x, palette_y;
    uint16 page, palette;
    FUNCTION_MARKER(0x800C6E9C, "GAME.OVL");
    object = r_u32(0x80040C94u);
    dx = x - r_u32(object + 8u);
    dy = y - r_u32(object + 12u);
    dz = z - r_u32(object + 16u);
    shifts = 0u;
    for (;;) {
        ax = (sint32)dx < 0 ? 0u - dx : dx;
        ay = (sint32)dy < 0 ? 0u - dy : dy;
        az = (sint32)dz < 0 ? 0u - dz : dz;
        if ((sint32)ax < 32001 && (sint32)ay < 32001 && (sint32)az < 32001)
            break;
        ++shifts;
        dx = (uint32)((sint32)dx >> 1);
        dy = (uint32)((sint32)dy >> 1);
        dz = (uint32)((sint32)dz >> 1);
    }
    vertex.vx = (sint16)dx;
    vertex.vy = (sint16)dy;
    vertex.vz = (sint16)dz;
    depth = (uint32)RotTransPers(&vertex, &screen, &projection, &flags);
    depth <<= (shifts + 2u) & 31u;
    if ((sint32)depth <= 0)
        return;
    numerator = size * 64000u;
    divisor = (sint32)depth >> 1;
    if (divisor == 0)
        xport_mips_break(7u);
    half_width = ((sint32)numerator / divisor) >> 9;
    depth -= 8192u;
    if ((sint32)depth <= 0)
        depth = 1u;
    if (half_width >= 65)
        half_width = 64;
    half_height = half_width >> 1;
    x = (uint32)(sint32)(sint16)screen;
    packet = r_u32(0x80040690u);
    y = (uint32)(sint32)(sint16)((uint32)screen >> 16);
    left = x - (uint32)half_width;
    right = x + (uint32)half_width;
    top = y - (uint32)half_height;
    bottom = y + (uint32)half_height;
    w_u32(packet + 4u, color);
    SetPolyFT4((POLY_FT4 *)psx_addr(packet, sizeof(POLY_FT4)));
    SetSemiTrans((POLY_FT4 *)psx_addr(packet, sizeof(POLY_FT4)), 1);
    w_u8(packet + 12u, (uint8)r_u32(0x800F4020u));
    w_u8(packet + 13u, (uint8)r_u32(0x800F4230u));
    w_u8(packet + 20u, (uint8)r_u32(0x800F422Cu));
    w_u8(packet + 21u, (uint8)r_u32(0x800F4230u));
    w_u8(packet + 28u, (uint8)r_u32(0x800F4020u));
    w_u8(packet + 29u, (uint8)r_u32(0x800F4234u));
    w_u8(packet + 36u, (uint8)r_u32(0x800F422Cu));
    w_u8(packet + 37u, (uint8)r_u32(0x800F4234u));
    page_x = r_u32(0x800F4F60u);
    page_y = r_u32(0x800F4F70u);
    w_u16(packet + 8u, (uint16)left);
    w_u16(packet + 10u, (uint16)top);
    w_u16(packet + 16u, (uint16)right);
    w_u16(packet + 18u, (uint16)top);
    w_u16(packet + 24u, (uint16)left);
    w_u16(packet + 26u, (uint16)bottom);
    w_u16(packet + 32u, (uint16)right);
    w_u16(packet + 34u, (uint16)bottom);
    page = GetTPage(0, 1, (sint16)page_x, (sint16)page_y);
    palette_x = r_u32(0x800F4F28u);
    palette_y = r_u32(0x800F4F30u);
    w_u16(packet + 22u, page);
    palette = GetClut((sint32)palette_x, (sint16)palette_y);
    w_u16(packet + 14u, palette);
    render_insert_primitive((sint32)depth, packet);
    w_u32(0x80040690u, r_u32(0x80040690u) + 40u);
}

void game_fire_auxiliary_weapon(uint32 slot)
{
    uint32 player, target, projectile, linked, identifier;
    sint32 component;
    FUNCTION_MARKER(0x8007EF74, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    target = r_u32(0x800EF4E0u);
    w_u32(0x80119C50u + slot * 52u, 30u);
    projectile = game_create_weapon_projectile(player, target, 0x800ECDFCu, 0u);
    player = r_u32(0x80040FDCu);
    w_u32(projectile + 0x1E4u, DAMAGE_PLAYER_LIGHT_MINE);
    w_u32(projectile, 212u);
    w_u32(projectile + 0x3Cu, 0x800B37B0u);
    w_u32(projectile + 0x38u, 0x800B4184u);
    w_u32(projectile + 0x40u, 0x800812E0u);
    w_u32(projectile + 0x9Cu, 120u);
    component = -r_s16(player + 0x128u);
    w_u32(projectile + 0xFCu, (uint32)(component >> 5));
    component = -r_s16(player + 0x12Au);
    w_u32(projectile + 0x100u, (uint32)(component >> 5));
    component = r_s16(player + 0x12Cu);
    w_u32(projectile + 0x14u, 0u);
    w_u32(projectile + 0x18u, 0u);
    w_u32(projectile + 0x1Cu, 0u);
    w_u32(projectile + 0x104u, (uint32)((-component) >> 5));
    sound_play_sample_full(14u);
    player = r_u32(0x80040FDCu);
    target = r_u32(player + 0x1A0u);
    if (target == 0u)
        return;
    identifier = r_u16(target + 0x24Au);
    if (identifier != r_u16(player + 0x1A4u))
        return;
    linked = r_u32(target + 0x178u);
    if (linked != player)
        return;
    w_u32(target + 0x178u, projectile);
    target = r_u32(linked + 0x1A0u);
    identifier = r_u16(projectile + 0x24Au);
    w_u16(target + 0x17Cu, (uint16)identifier);
}

void game_dispatch_destruction_shape(uint32 object)
{
    FUNCTION_MARKER(0x800C2428, "GAME.OVL");
    if (r_u32(object + 0x68u) != 0u)
        game_emit_model_breakup(object);
    else
        game_emit_object_debris(object);
}

void game_launch_escape_pod_sequence(void)
{
    uint32 lists[3], list, object, player, pod, x, y, z, px, py, pz, value, component, random, next, intensity;
    uint32 row, column, result, model;
    sint32 nearest, distance;
    FUNCTION_MARKER(0x8007B840, "GAME.OVL");
    lists[0] = r_u32(0x80074500u);
    lists[1] = r_u32(0x80074504u);
    lists[2] = r_u32(0x80074508u);
    for (;;) {
        nearest = 0x7FFFFFF;
        for (list = 0u; list < 3u; ++list) {
            object = object_lookup(lists[list]);
            while (object != 0u) {
                if ((r_u32(object + 0x114u) & 0x10u) != 0u) {
                    player = r_u32(0x80040FDCu);
                    x = r_u32(object + 8u);
                    y = r_u32(object + 12u);
                    px = r_u32(player + 8u);
                    py = r_u32(player + 12u);
                    pz = r_u32(player + 16u);
                    z = r_u32(object + 16u);
                    distance = vector_length_approx((sint32)(x - px), (sint32)(y - py), (sint32)(z - pz));
                    gameplay_scratch = (uint32)distance;
                    if (distance < nearest)
                        nearest = distance;
                }
                object = r_u32(object + 0x1DCu);
            }
        }
        if (nearest > 160000)
            break;
        player = r_u32(0x80040FDCu);
        x = (uint32)(sint32)r_s16(player + 0x128u);
        y = (uint32)(sint32)r_s16(player + 0x12Au);
        value = x * 625u;
        px = r_u32(player + 8u) - (uint32)((sint32)value >> 8);
        value = y * 625u;
        w_u32(player + 8u, px);
        py = r_u32(player + 12u);
        z = (uint32)(sint32)r_s16(player + 0x12Cu);
        py -= (uint32)((sint32)value >> 8);
        value = z * 625u;
        w_u32(player + 12u, py);
        pz = r_u32(player + 16u) - (uint32)((sint32)value >> 8);
        w_u32(player + 16u, pz);
    }
    player = r_u32(0x80040FDCu);
    model = model_indices.lescape;
    x = r_u32(player + 8u);
    y = r_u32(player + 12u);
    z = r_u32(player + 16u);
    w_u32(0x800EEF14u, frame_number);
    pod = game_create_object(model, x, y, z, 0u);
    w_u32(pod + 0x3Cu, 0x8002D2BCu);
    w_u32(pod + 0x38u, 0x8002B8FCu);
    value = (uint32)(sint32)r_s16(0x80059614u);
    player = r_u32(0x80040FDCu);
    w_u32(pod + 4u, value);
    for (row = 0u; row < 3u; ++row) {
        for (column = 0u; column < 3u; ++column) {
            component = r_u16(player + 0x11Cu + column * 6u + row * 2u);
            if (row == 2u && column == 2u) {
                w_u32(pod + 0x40u, 0x8007B12Cu);
                w_u32(pod + 0x9Cu, 1u);
                w_u32(pod + 0x84u, 0xFFFFFFFDu);
            }
            w_u16(pod + 0x11Cu + row * 6u + column * 2u, (uint16)component);
        }
    }
    value = (uint32)random_signed_between(3, 32);
    w_u32(pod + 0xA8u, value);
    value = (uint32)random_signed_between(3, 32);
    random = random_streams.scene_seed;
    player = r_u32(0x80040FDCu);
    w_u32(pod + 0xACu, value);
    w_u32(pod + 0xD8u, 200000u);
    next = (uint32)((sint32)random >> 1) ^ (random << 3);
    intensity = (next & 15u) | 32u;
    random = (uint32)((sint32)next >> 1) ^ (next << 3);
    w_u32(pod + 0x170u, player);
    component = r_u16(player + 0x24Au);
    random_streams.scene_seed = (uint32)(random);
    w_u16(pod + 0x174u, (uint16)component);
    game_attach_object_light(pod, 10u, 0xBBBBBBu, intensity, random & 31u);
    player = r_u32(0x80040FDCu);
    w_u32(pod + 0x48u, 0x800A5030u);
    w_u32(pod + 0xF0u, 512u);
    component = r_u16(player + 0x122u);
    value = r_u32(pod + 8u) - (uint32)((sint32)(sint16)component >> 11);
    w_u32(pod + 8u, value);
    component = r_u16(player + 0x124u);
    value = r_u32(pod + 12u) - (uint32)((sint32)(sint16)component >> 11);
    w_u32(pod + 12u, value);
    component = r_u16(player + 0x126u);
    value = r_u32(pod + 16u) - (uint32)((sint32)(sint16)component >> 11);
    w_u32(pod + 16u, value);
    component = r_u16(player + 0x128u);
    value = r_u32(pod + 8u) - (uint32)((sint32)(sint16)component >> 11);
    w_u32(pod + 8u, value);
    component = r_u16(player + 0x12Au);
    value = r_u32(pod + 12u) - (uint32)((sint32)(sint16)component >> 11);
    w_u32(pod + 12u, value);
    component = r_u16(player + 0x12Cu);
    value = r_u32(pod + 16u) - (uint32)((sint32)(sint16)component >> 11);
    w_u32(pod + 16u, value);
    x = r_u32(player + 8u);
    y = r_u32(player + 12u);
    z = r_u32(player + 16u);
    game_emit_wide_particles(8u, x, y, z, 0u, 0u, 0u);
    player = r_u32(0x80040FDCu);
    x = r_u32(player + 8u);
    y = r_u32(player + 12u);
    z = r_u32(player + 16u);
    game_emit_narrow_particles(8u, x, y, z, 0u, 0u, 0u);
    game_set_screen_tint(255u, 255u, 255u);
    value = camera_state.mode;
    w_u32(0x8011F2B8u, pod);
    w_u32(0x800F32C8u, (sint32)value >= 4 ? 1u : 0u);
    w_u32(0x800F32C8u, 1u);
    w_u32(0x80126A98u, 1024u);
    camera_state.mode = 5u;
    w_u32(0x800EC888u, 60u);
    camera_reset_follow();
    if (r_u32(0x800F32C8u) != 0u) {
        camera_set_target_pair(pod, r_u32(0x8003FE74u));
        camera_set_follow_distance(r_u32(0x80126A98u), 1u);
    } else {
        camera_set_target(r_u32(0x80040FDCu));
        camera_set_look_at_point(pod + 8u);
    }
    camera_request_snap();
    message_init();
    result = (uint32)random_between(0, 2);
    gameplay_scratch = result;
    if (result == 0u)
        game_request_radio_message(21u, r_u32(0x800F23D8u));
    else if (result == 1u)
        game_request_radio_message(20u, r_u32(0x800F23DCu));
    else if (result == 2u)
        game_request_radio_message(17u, r_u32(0x800F23E0u));
}

uint32 game_create_weapon_projectile(uint32 owner, uint32 target, uint32 offset, uint32 mode)
{
    uint32 type, kind, projectile, value, player, identifier, x, y, z;
    FUNCTION_MARKER(0x8007FA2C, "GAME.OVL");
    type = r_u32(owner);
    kind = type == 3u ? 4u : type == 1u ? 2u : 5u;
    projectile = game_create_object(0u, 0u, 0u, 0u, kind);
    w_u32(projectile + 0x1E4u, DAMAGE_TRACKER_MISSILE);
    if (offset != 0u) {
        game_position_at_object_offset(owner, offset, projectile);
    } else {
        w_u32(projectile + 8u, r_u32(owner + 8u));
        w_u32(projectile + 12u, r_u32(owner + 12u));
        w_u32(projectile + 16u, r_u32(owner + 16u));
    }
    object_extract_angles(projectile, owner);
    w_u32(projectile + 0x3Cu, 0x8002493Cu);
    w_u32(projectile, 207u);
    w_u32(projectile + 0x160u, owner);
    identifier = r_u16(owner + 0x24Au);
    player = r_u32(0x80040FDCu);
    w_u32(projectile + 0x178u, target);
    w_u16(projectile + 0x164u, (uint16)identifier);
    identifier = r_u16(target + 0x24Au);
    w_u32(projectile + 0xECu, 200u);
    w_u32(projectile + 0x9Cu, 5u);
    w_u16(projectile + 0x17Cu, (uint16)identifier);
    w_u32(projectile + 0xC4u, target == player ? 30u : 0u);
    w_u32(projectile + 0x40u, 0x8008068Cu);
    w_u32(projectile + 0x5Cu, 0x8008132Cu);
    w_u32(projectile + 0x48u, 0x8008132Cu);
    game_get_object_forward(owner, projectile + 0xFCu);
    x = r_u32(projectile + 0xFCu);
    z = r_u32(projectile + 0x104u);
    w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 3));
    y = r_u32(projectile + 0x100u);
    w_u32(projectile + 0x104u, (uint32)((sint32)z >> 3));
    z = r_u32(projectile + 0x104u);
    w_u32(projectile + 0x100u, (uint32)((sint32)y >> 3));
    x = r_u32(projectile + 0xFCu);
    y = r_u32(projectile + 0x100u);
    w_u32(projectile + 0x1Cu, z);
    w_u32(projectile + 0x14u, x);
    w_u32(projectile + 0x18u, y);
    if (target != 0u) {
        value = r_u32(target);
        if (value != 0u) {
            w_u32(target + 0x1A0u, projectile);
            identifier = r_u16(projectile + 0x24Au);
            w_u16(target + 0x1A4u, (uint16)identifier);
        }
    }
    game_attach_object_trail(projectile, mode);
    return projectile;
}

uint32 game_get_object_forward(uint32 object, uint32 destination)
{
    uint32 player, value;
    FUNCTION_MARKER(0x800AE8DC, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    if (object == player) {
        value = (uint32)(sint32)r_s16(object + 0x128u);
        w_u32(destination, value);
        value = (uint32)(sint32)r_s16(object + 0x12Au);
        w_u32(destination + 4u, value);
    } else {
        value = (uint32)(sint32)r_s16(object + 0x120u);
        w_u32(destination, value);
        value = (uint32)(sint32)r_s16(object + 0x126u);
        w_u32(destination + 4u, value);
    }
    value = (uint32)(sint32)r_s16(object + 0x12Cu);
    w_u32(destination + 8u, value);
    return value;
}

VECTOR *game_apply_transposed_short_matrix_native(const MATRIX *matrix, SVECTOR *input, VECTOR *output)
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

uint32 game_position_at_object_offset(uint32 object, uint32 offset, uint32 destination)
{
    uint32 player, value, component;
    FUNCTION_MARKER(0x800A47E4, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    if (object == player)
        game_apply_transposed_short_matrix_native((const MATRIX *)psx_addr(object + 0x11Cu, 18u),
            (SVECTOR *)psx_addr(offset, 8u), (VECTOR *)psx_addr(destination + 8u, 12u));
    else
        ApplyMatrix((MATRIX *)psx_addr(object + 0x11Cu, 20u),
            (SVECTOR *)psx_addr(offset, 8u), (VECTOR *)psx_addr(destination + 8u, 12u));
    value = r_u32(destination + 8u);
    component = r_u32(object + 8u);
    w_u32(destination + 8u, value + component);
    value = r_u32(destination + 12u);
    component = r_u32(object + 12u);
    w_u32(destination + 12u, value + component);
    value = r_u32(destination + 16u);
    component = r_u32(object + 16u);
    value += component;
    w_u32(destination + 16u, value);
    return value;
}

void game_attach_object_light(uint32 object, uint32 type, uint32 color, uint32 intensity, uint32 parameter)
{
    uint32 count, mesh, tail, vertices, record, source, scale, value;
    FUNCTION_MARKER(0x8008CCEC, "GAME.OVL");
    count = r_u32(0x800ED390u);
    if ((sint32)count >= 64) {
#ifndef NDEBUG
        printf("run out of lights!\n");
#endif
        return;
    }
    mesh = r_u32(object + 0x64u);
    tail = r_u32(object + 0x118u);
    vertices = r_u32(mesh);
    if (tail == 0u) {
        record = 0x80124020u + count * 36u;
        w_u32(object + 0x118u, record);
    } else {
        while (r_u32(tail + 32u) != 0u)
            tail = r_u32(tail + 32u);
        count = r_u32(0x800ED390u);
        record = 0x80124020u + count * 36u;
        w_u32(tail + 32u, record);
    }
    scale = r_u32(object + 0x84u);
    source = vertices + (type << 3);
    count = r_u32(0x800ED390u);
    record = 0x80124020u + count * 36u;
    if ((sint32)scale > 0) {
        value = (uint32)(sint32)r_s16(source);
        w_u32(record, value << (scale & 31u));
        value = (uint32)(sint32)r_s16(source + 2u);
        scale = r_u32(object + 0x84u);
        w_u32(record + 4u, value << (scale & 31u));
        value = (uint32)(sint32)r_s16(source + 4u);
        scale = r_u32(object + 0x84u);
        w_u32(record + 8u, value << (scale & 31u));
    } else {
        value = (uint32)(sint32)r_s16(source);
        w_u32(record, (uint32)((sint32)value >> ((0u - scale) & 31u)));
        scale = r_u32(object + 0x84u);
        value = (uint32)(sint32)r_s16(source + 2u);
        w_u32(record + 4u, (uint32)((sint32)value >> ((0u - scale) & 31u)));
        scale = r_u32(object + 0x84u);
        value = (uint32)(sint32)r_s16(source + 4u);
        w_u32(record + 8u, (uint32)((sint32)value >> ((0u - scale) & 31u)));
    }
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

void game_fire_weapon_profile_16(uint32 slot)
{
    uint32 record, value, rate, region, limit;
    FUNCTION_MARKER(0x8007E474, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    if (r_u32(record + 24u) != 0u) {
        value = r_u32(record + 28u);
        rate = r_u32(record + 12u);
        region = video_standard;
        value += rate;
        w_u32(record + 28u, value);
        if (region != 0u && r_u32(0x800F2B68u) != 0u)
            w_u32(record + 28u, value + r_u32(record + 12u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)limit < (sint32)value)
            w_u32(record + 28u, limit);
    }
    if (r_u32(record + 32u) == 0u) {
        game_emit_weapon_profile_16();
        if (r_u32(record + 24u) != 0u)
            w_u32(record + 32u, r_u32(record + 4u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)value >= (sint32)limit)
            w_u32(record + 32u, r_u32(record + 8u));
    }
    if (r_u32(record + 24u) == 0u) {
        value = r_u32(record + 4u);
        w_u32(record + 24u, 1u);
        w_u32(record + 32u, value);
    }
}

void game_emit_weapon_profile_16(void)
{
    uint32 selected, state, profile, player, volume;
    sint32 sample;
    FUNCTION_MARKER(0x8007F244, "GAME.OVL");
    selected = r_u32(0x800ECBD0u);
    state = camera_state.mode;
    profile = r_u32(0x800ECBF8u + selected * 44u);
    if (r_s16(profile + 0x16u) != 0) {
        player = r_u32(0x80040FDCu);
        game_create_profile_16_effect(player, player, 0x800ECE58u + (state != 3u ? 8u : 0u));
    }
    sample = sound_sample_handles[26];
    volume = audio_settings.effects;
    sound_start_voice_at(sample, (volume >> 3) & 255u, 0, 0, 128u, 0u, 20u);
}

EFFECT *game_create_profile_16_effect(uint32 owner, uint32 target, uint32 offset)
{
    uint32 x, y, z, px, py, pz;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1AF8, "GAME.OVL");
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.player_hull);
    effect->palette = &streak_colors[STREAK_HULL];
    effect->maximum_shift = 2u;
    effect->damage_source = DAMAGE_PLAYER_LASER;
    x = (uint32)effect->velocity.vx;
    y = (uint32)effect->velocity.vy;
    effect->velocity.vx = (sint32)(0u - x);
    z = (uint32)effect->velocity.vz;
    effect->velocity.vy = (sint32)(0u - y);
    px = (uint32)effect->position.vx;
    x = (uint32)effect->velocity.vx;
    px += x;
    effect->velocity.vz = (sint32)(0u - z);
    py = (uint32)effect->position.vy;
    y = (uint32)effect->velocity.vy;
    effect->position.vx = (sint32)(px);
    pz = (uint32)effect->position.vz;
    z = (uint32)effect->velocity.vz;
    effect->position.vy = (sint32)(py + y);
    effect->position.vz = (sint32)(pz + z);
    return effect;
}

EFFECT *game_create_profile_effect(uint32 owner, uint32 target, uint32 offset, const SHOT_PROFILE *profile)
{
    FUNCTION_MARKER(0x800B1514, "GAME.OVL");
    return game_create_profile_effect_native(owner, target,
        offset != 0u ? (SVECTOR *)psx_addr(offset, 8u) : NULL, profile);
}

EFFECT *game_create_profile_effect_native(uint32 owner, uint32 target, SVECTOR *offset, const SHOT_PROFILE *profile)
{
    uint32 player, value, component, scale, shift, x, y, z, product, vy_offset;
    EFFECT *effect;
    effect = game_allocate_effect(profile->type, owner);
    if (offset != NULL) {
        player = r_u32(0x80040FDCu);
        if (owner == player) {
            game_apply_transposed_short_matrix_native((const MATRIX *)psx_addr(owner + 0x11Cu, 18u),
                offset, &effect->position);
        } else {
            ApplyMatrix((MATRIX *)psx_addr(owner + 0x11Cu, 20u),
                offset, &effect->position);
            scale = (uint32)(sint32)(sint16)r_u32(owner + 0x84u);
            x = (uint32)effect->position.vx;
            z = (uint32)effect->position.vz;
            if ((sint32)scale < 0) {
                shift = (0u - scale) & 31u;
                effect->position.vx = (sint32)((uint32)((sint32)x >> shift));
                y = (uint32)effect->position.vy;
                effect->position.vz = (sint32)((uint32)((sint32)z >> shift));
                effect->position.vy = (sint32)((uint32)((sint32)y >> shift));
            } else {
                shift = scale & 31u;
                effect->position.vx = (sint32)(x << shift);
                y = (uint32)effect->position.vy;
                effect->position.vz = (sint32)(z << shift);
                effect->position.vy = (sint32)(y << shift);
            }
        }
        value = (uint32)effect->position.vx;
        component = r_u32(owner + 8u);
        effect->position.vx = (sint32)(value + component);
        value = (uint32)effect->position.vy;
        component = r_u32(owner + 12u);
        effect->position.vy = (sint32)(value + component);
        value = (uint32)effect->position.vz;
        component = r_u32(owner + 16u);
        value += component;
    } else {
        effect->position.vx = (sint32)(r_u32(owner + 8u));
        effect->position.vy = (sint32)(r_u32(owner + 12u));
        value = r_u32(owner + 16u);
    }
    effect->position.vz = (sint32)(value);
    value = profile->category;
    player = r_u32(0x80040FDCu);
    effect->category = (uint16)value;
    value = profile->lifetime;
    effect->lifetime = value;
    if (owner == player) {
        component = (uint32)(sint32)r_s16(owner + 0x128u);
        vy_offset = 0x12Au;
    } else {
        component = (uint32)(sint32)r_s16(owner + 0x120u);
        vy_offset = 0x126u;
    }
    product = component * profile->speed;
    effect->velocity.vx = (sint32)((uint32)((sint32)product >> 12));
    component = (uint32)(sint32)r_s16(owner + vy_offset);
    product = component * profile->speed;
    effect->velocity.vy = (sint32)((uint32)((sint32)product >> 12));
    component = (uint32)(sint32)r_s16(owner + 0x12Cu);
    product = component * profile->speed;
    effect->velocity.vz = (sint32)((uint32)((sint32)product >> 12));
    x = (uint32)effect->velocity.vx;
    product = x * profile->streak_scale;
    y = (uint32)effect->velocity.vy;
    effect->streak[0] = (sint16)(uint16)(product);
    product = y * profile->streak_scale;
    z = (uint32)effect->velocity.vz;
    effect->streak[1] = (sint16)(uint16)(product);
    product = z * profile->streak_scale;
    effect->streak[2] = (sint16)(uint16)(product);
    return effect;
}


void game_fire_weapon_profile_12(uint32 slot)
{
    uint32 record, value, rate, region, limit;
    FUNCTION_MARKER(0x8007E354, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    if (r_u32(record + 24u) != 0u) {
        value = r_u32(record + 28u);
        rate = r_u32(record + 12u);
        region = video_standard;
        value += rate;
        w_u32(record + 28u, value);
        if (region != 0u && r_u32(0x800F2B68u) != 0u)
            w_u32(record + 28u, value + r_u32(record + 12u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)limit < (sint32)value)
            w_u32(record + 28u, limit);
    }
    if (r_u32(record + 32u) == 0u) {
        game_emit_weapon_profile_12();
        if (r_u32(record + 24u) != 0u)
            w_u32(record + 32u, r_u32(record + 4u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)value >= (sint32)limit)
            w_u32(record + 32u, r_u32(record + 8u));
    }
    if (r_u32(record + 24u) == 0u) {
        value = r_u32(record + 4u);
        w_u32(record + 24u, 1u);
        w_u32(record + 32u, value);
    }
}


void game_fire_weapon_profile_18(uint32 slot)
{
    uint32 record, value, rate, region, limit;
    FUNCTION_MARKER(0x8007E594, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    if (r_u32(record + 24u) != 0u) {
        value = r_u32(record + 28u);
        rate = r_u32(record + 12u);
        region = video_standard;
        value += rate;
        w_u32(record + 28u, value);
        if (region != 0u && r_u32(0x800F2B68u) != 0u)
            w_u32(record + 28u, value + r_u32(record + 12u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)limit < (sint32)value)
            w_u32(record + 28u, limit);
    }
    if (r_u32(record + 32u) == 0u) {
        game_emit_weapon_profile_18();
        if (r_u32(record + 24u) != 0u)
            w_u32(record + 32u, r_u32(record + 4u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)value >= (sint32)limit)
            w_u32(record + 32u, r_u32(record + 8u));
    }
    if (r_u32(record + 24u) == 0u) {
        value = r_u32(record + 4u);
        w_u32(record + 24u, 1u);
        w_u32(record + 32u, value);
    }
}


void game_fire_weapon_profile_10(uint32 slot)
{
    uint32 record, value, rate, region, limit;
    FUNCTION_MARKER(0x8007E6B4, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    if (r_u32(record + 24u) != 0u) {
        value = r_u32(record + 28u);
        rate = r_u32(record + 12u);
        region = video_standard;
        value += rate;
        w_u32(record + 28u, value);
        if (region != 0u && r_u32(0x800F2B68u) != 0u)
            w_u32(record + 28u, value + r_u32(record + 12u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)limit < (sint32)value)
            w_u32(record + 28u, limit);
    }
    if (r_u32(record + 32u) == 0u) {
        game_emit_weapon_profile_10();
        if (r_u32(record + 24u) != 0u)
            w_u32(record + 32u, r_u32(record + 4u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)value >= (sint32)limit)
            w_u32(record + 32u, r_u32(record + 8u));
    }
    if (r_u32(record + 24u) == 0u) {
        value = r_u32(record + 4u);
        w_u32(record + 24u, 1u);
        w_u32(record + 32u, value);
    }
}


void game_fire_weapon_profile_1a(uint32 slot)
{
    uint32 record, value, rate, region, limit;
    FUNCTION_MARKER(0x8007E7D4, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    if (r_u32(record + 24u) != 0u) {
        value = r_u32(record + 28u);
        rate = r_u32(record + 12u);
        region = video_standard;
        value += rate;
        w_u32(record + 28u, value);
        if (region != 0u && r_u32(0x800F2B68u) != 0u)
            w_u32(record + 28u, value + r_u32(record + 12u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)limit < (sint32)value)
            w_u32(record + 28u, limit);
    }
    if (r_u32(record + 32u) == 0u) {
        game_emit_weapon_profile_1a();
        if (r_u32(record + 24u) != 0u)
            w_u32(record + 32u, r_u32(record + 4u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)value >= (sint32)limit)
            w_u32(record + 32u, r_u32(record + 8u));
    }
    if (r_u32(record + 24u) == 0u) {
        value = r_u32(record + 4u);
        w_u32(record + 24u, 1u);
        w_u32(record + 32u, value);
    }
}


void game_fire_weapon_profile_14(uint32 slot)
{
    uint32 record, value, rate, region, limit;
    FUNCTION_MARKER(0x8007E8F4, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    if (r_u32(record + 24u) != 0u) {
        value = r_u32(record + 28u);
        rate = r_u32(record + 12u);
        region = video_standard;
        value += rate;
        w_u32(record + 28u, value);
        if (region != 0u && r_u32(0x800F2B68u) != 0u)
            w_u32(record + 28u, value + r_u32(record + 12u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)limit < (sint32)value)
            w_u32(record + 28u, limit);
    }
    if (r_u32(record + 32u) == 0u) {
        game_emit_weapon_profile_14();
        if (r_u32(record + 24u) != 0u)
            w_u32(record + 32u, r_u32(record + 4u));
        value = r_u32(record + 28u);
        limit = r_u32(record + 20u);
        if ((sint32)value >= (sint32)limit)
            w_u32(record + 32u, r_u32(record + 8u));
    }
    if (r_u32(record + 24u) == 0u) {
        value = r_u32(record + 4u);
        w_u32(record + 24u, 1u);
        w_u32(record + 32u, value);
    }
}

void game_emit_weapon_profile_12(void)
{
    uint32 selected, state, profile, offset, player, volume;
    EFFECT *last;
    EFFECT *first;
    EFFECT *center = NULL;
    sint32 mode, sample;
    FUNCTION_MARKER(0x8007F0CC, "GAME.OVL");
    selected = r_u32(0x800ECBD0u);
    state = camera_state.mode;
    profile = r_u32(0x800ECBF8u + selected * 44u);
    mode = r_s16(profile + 0x12u);
    offset = state != 3u ? 8u : 0u;
    if (mode != 0) {
        if (mode == 1 || mode == 3) {
            player = r_u32(0x80040FDCu);
            center = game_create_profile_12_effect(player, player, 0x800ECE48u + offset);
        }
        if (mode != 1) {
            player = r_u32(0x80040FDCu);
            first = game_create_profile_12_effect(player, player, 0x800ECE08u + offset);
            player = r_u32(0x80040FDCu);
            last = game_create_profile_12_effect(player, player, 0x800ECE18u + offset);
            if (mode == 2)
                first->linked_shot = last;
            if (mode == 3)
                center->linked_shot = last;
        }
    }
    w_u8(0x800ECE98u, 64u);
    w_u8(0x800ECE99u, 16u);
    sample = sound_sample_handles[26];
    volume = audio_settings.effects;
    w_u8(0x800ECE9Au, 0u);
    sound_start_voice_at(sample, (volume >> 3) & 255u, 0, 0, 128u, 0u, 20u);
}

void game_emit_weapon_profile_10(void)
{
    uint32 selected, state, profile, offset, player, volume;
    EFFECT *last;
    EFFECT *first;
    EFFECT *center = NULL;
    sint32 mode, sample;
    FUNCTION_MARKER(0x8007F490, "GAME.OVL");
    selected = r_u32(0x800ECBD0u);
    state = camera_state.mode;
    profile = r_u32(0x800ECBF8u + selected * 44u);
    mode = r_s16(profile + 0x10u);
    offset = state != 3u ? 8u : 0u;
    if (mode != 0) {
        if (mode == 1 || mode == 3) {
            player = r_u32(0x80040FDCu);
            center = game_create_profile_10_effect(player, player, 0x800ECE48u + offset);
        }
        if (mode != 1) {
            player = r_u32(0x80040FDCu);
            first = game_create_profile_10_effect(player, player, 0x800ECE08u + offset);
            player = r_u32(0x80040FDCu);
            last = game_create_profile_10_effect(player, player, 0x800ECE18u + offset);
            if (mode == 2)
                first->linked_shot = last;
            if (mode == 3)
                center->linked_shot = last;
        }
    }
    sample = sound_sample_handles[29];
    volume = audio_settings.effects;
    sound_start_voice_at(sample, (volume >> 2) & 255u, 0, 0, 64u, 0u, 20u);
    w_u8(0x800ECE98u, 32u);
    w_u8(0x800ECE99u, 10u);
    w_u8(0x800ECE9Au, 64u);
}

void game_emit_weapon_profile_14(void)
{
    uint32 selected, state, profile, offset, player, volume;
    EFFECT *last;
    EFFECT *first;
    EFFECT *center = NULL;
    sint32 mode, sample;
    FUNCTION_MARKER(0x8007F744, "GAME.OVL");
    selected = r_u32(0x800ECBD0u);
    state = camera_state.mode;
    profile = r_u32(0x800ECBF8u + selected * 44u);
    mode = r_s16(profile + 0x14u);
    offset = state != 3u ? 8u : 0u;
    if (mode != 0) {
        if (mode == 1 || mode == 3) {
            player = r_u32(0x80040FDCu);
            center = game_create_profile_14_effect(player, player, 0x800ECE48u + offset);
        }
        if (mode != 1) {
            player = r_u32(0x80040FDCu);
            first = game_create_profile_14_effect(player, player, 0x800ECE08u + offset);
            player = r_u32(0x80040FDCu);
            last = game_create_profile_14_effect(player, player, 0x800ECE18u + offset);
            if (mode == 2)
                first->linked_shot = last;
            if (mode == 3)
                center->linked_shot = last;
        }
    }
    sample = sound_sample_handles[26];
    volume = audio_settings.effects;
    sound_start_voice_at(sample, (volume >> 3) & 255u, 0, 0, 80u, 0u, 20u);
    w_u8(0x800ECE99u, 16u);
    w_u8(0x800ECE98u, 0u);
    w_u8(0x800ECE9Au, 80u);
}

void game_emit_weapon_profile_18(void)
{
    uint32 selected, state, profile, offset, player, volume;
    sint32 mode, sample;
    FUNCTION_MARKER(0x8007F2FC, "GAME.OVL");
    selected = r_u32(0x800ECBD0u);
    state = camera_state.mode;
    profile = r_u32(0x800ECBF8u + selected * 44u);
    mode = r_s16(profile + 0x18u);
    offset = state != 3u ? 8u : 0u;
    if (mode != 0) {
        if (mode == 1 || mode == 3) {
            player = r_u32(0x80040FDCu);
            game_create_profile_18_effect(player, player, 0x800ECE48u + offset);
        }
        if (mode != 1) {
            player = r_u32(0x80040FDCu);
            game_create_profile_18_effect(player, player, 0x800ECE08u + offset);
            player = r_u32(0x80040FDCu);
            game_create_profile_18_effect(player, player, 0x800ECE18u + offset);
        }
        if (mode == 4) {
            player = r_u32(0x80040FDCu);
            game_create_profile_18_effect(player, player, 0x800ECE28u + offset);
            player = r_u32(0x80040FDCu);
            game_create_profile_18_effect(player, player, 0x800ECE38u + offset);
        }
    }
    sample = sound_sample_handles[25];
    volume = audio_settings.effects;
    sound_start_voice_at(sample, (volume >> 2) & 255u, 0, 0, 256u, 0u, 20u);
    w_u8(0x800ECE98u, 64u);
    w_u8(0x800ECE99u, 16u);
    w_u8(0x800ECE9Au, 0u);
}

void game_emit_weapon_profile_1a(void)
{
    uint32 state, selected, profile, offset, player;
    EFFECT *last;
    EFFECT *first;
    EFFECT *center = NULL;
    sint32 mode;
    FUNCTION_MARKER(0x8007F60C, "GAME.OVL");
    state = camera_state.mode;
    selected = r_u32(0x800ECBD0u);
    profile = r_u32(0x800ECBF8u + selected * 44u);
    mode = r_s16(profile + 0x1Au);
    offset = state != 3u ? 8u : 0u;
    if (mode == 1 || mode == 3) {
        player = r_u32(0x80040FDCu);
        center = game_create_profile_1a_effect(player, player, 0x800ECE48u + offset);
    }
    if (mode != 1) {
        player = r_u32(0x80040FDCu);
        first = game_create_profile_1a_effect(player, player, 0x800ECE08u + offset);
        player = r_u32(0x80040FDCu);
        last = game_create_profile_1a_effect(player, player, 0x800ECE18u + offset);
        if (mode == 2)
            first->linked_shot = last;
        if (mode == 3)
            center->linked_shot = last;
    }
    w_u8(0x800ECE99u, 16u);
    w_u8(0x800ECE98u, 0u);
    w_u8(0x800ECE9Au, 64u);
}

EFFECT *game_create_profile_12_effect(uint32 owner, uint32 target, uint32 offset)
{
    uint32 x, y, z, vx, vy, vz;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1A84, "GAME.OVL");
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.player_hull);
    x = (uint32)effect->position.vx;
    vx = (uint32)effect->velocity.vx;
    effect->palette = &streak_colors[STREAK_HULL];
    effect->maximum_shift = 2u;
    effect->damage_source = DAMAGE_PLAYER_LASER;
    y = (uint32)effect->position.vy;
    vz = (uint32)effect->velocity.vz;
    vy = (uint32)effect->velocity.vy;
    effect->position.vx = (sint32)(x + vx);
    z = (uint32)effect->position.vz;
    effect->position.vy = (sint32)(y + vy);
    effect->position.vz = (sint32)(z + vz);
    return effect;
}

EFFECT *game_create_profile_14_effect(uint32 owner, uint32 target, uint32 offset)
{
    uint32 x, y, z, vx, vy, vz;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1C84, "GAME.OVL");
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.player_anti_shield);
    x = (uint32)effect->position.vx;
    vx = (uint32)effect->velocity.vx;
    effect->palette = &streak_colors[STREAK_ANTI_SHIELD];
    effect->maximum_shift = 2u;
    effect->damage_source = DAMAGE_PLAYER_ANTI_SHIELD_LASER;
    y = (uint32)effect->position.vy;
    vz = (uint32)effect->velocity.vz;
    vy = (uint32)effect->velocity.vy;
    effect->position.vx = (sint32)(x + vx);
    z = (uint32)effect->position.vz;
    effect->position.vy = (sint32)(y + vy);
    effect->position.vz = (sint32)(z + vz);
    return effect;
}

EFFECT *game_create_profile_18_effect(uint32 owner, uint32 target, uint32 offset)
{
    uint32 random, next, vx, vy, vz, x, y, z;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1B90, "GAME.OVL");
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.player_scatter);
    random = random_streams.scene_seed;
    vx = (uint32)effect->velocity.vx;
    vz = (uint32)effect->velocity.vz;
    effect->palette = &streak_colors[STREAK_SCATTER];
    effect->maximum_shift = 2u;
    effect->damage_source = DAMAGE_PLAYER_SCATTER;
    next = (uint32)((sint32)random >> 1) ^ (random << 3);
    effect->velocity.vx = (sint32)(vx - 63u + (next & 127u));
    random_streams.scene_seed = (uint32)(next);
    random = (uint32)((sint32)next >> 1) ^ (next << 3);
    vy = (uint32)effect->velocity.vy;
    vz -= 63u;
    random_streams.scene_seed = (uint32)(random);
    effect->velocity.vy = (sint32)(vy - 63u + (random & 127u));
    next = (uint32)((sint32)random >> 1) ^ (random << 3);
    random_streams.scene_seed = (uint32)(next);
    vz += next & 127u;
    x = (uint32)effect->position.vx;
    vx = (uint32)effect->velocity.vx;
    vy = (uint32)effect->velocity.vy;
    effect->velocity.vz = (sint32)(vz);
    vz = (uint32)effect->velocity.vz;
    effect->position.vx = (sint32)(x + vx);
    y = (uint32)effect->position.vy;
    z = (uint32)effect->position.vz;
    effect->position.vy = (sint32)(y + vy);
    effect->position.vz = (sint32)(z + vz);
    return effect;
}

EFFECT *game_create_profile_10_effect(uint32 owner, uint32 target, uint32 offset)
{
    uint32 state, vx, vy, vz, velocity, x, y, z;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1CF8, "GAME.OVL");
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.player_plasma);
    if (effect == NULL)
        return NULL;
    state = camera_state.alternate_follow;
    effect->palette = &streak_colors[STREAK_HULL];

    if (state == 0u && (sint32)camera_state.mode < 4) {
        game_draw_projected_ring(64u, video_view.height, 96u, 0xFF8060u, 0u);
        game_draw_projected_ring(64u, video_view.height, 128u, 0xFF0000u, 0u);
        game_draw_projected_ring(448u, video_view.height, 96u, 0xFF8060u, 0u);
        game_draw_projected_ring(448u, video_view.height, 128u, 0xFF0000u, 0u);
        state = 1u;
    } else {
        state = 3u;
    }
    effect->maximum_shift = state;
    vx = (uint32)effect->velocity.vx;
    velocity = r_u32(owner + 0xFCu);
    vy = (uint32)effect->velocity.vy;
    effect->velocity.vx = (sint32)(vx + velocity);
    velocity = r_u32(owner + 0x100u);
    effect->velocity.vy = (sint32)(vy + velocity);
    x = (uint32)effect->position.vx;
    vx = (uint32)effect->velocity.vx;
    velocity = r_u32(owner + 0x104u);
    effect->position.vx = (sint32)(x + vx);
    vz = (uint32)effect->velocity.vz;
    effect->damage_source = DAMAGE_PLAYER_PLASMA;
    z = (uint32)effect->position.vz;
    effect->velocity.vz = (sint32)(vz + velocity);
    y = (uint32)effect->position.vy;
    vy = (uint32)effect->velocity.vy;
    vz = (uint32)effect->velocity.vz;
    effect->position.vy = (sint32)(y + vy);
    effect->position.vz = (sint32)(z + vz);
    return effect;
}

EFFECT *game_create_profile_1a_effect(uint32 owner, uint32 target, uint32 offset)
{
    uint32 state, vx, vy, vz, velocity, x, y, z;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B1E68, "GAME.OVL");
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.emp);
    if (effect == NULL)
        return NULL;
    effect->color = 0x40FF5A00u;
    state = camera_state.alternate_follow;
    effect->alternate_color = 0x40FFC800u;
    effect->damage_source = DAMAGE_PLAYER_EMP;
    if (state == 0u && (sint32)camera_state.mode < 4) {
        game_draw_projected_ring(64u, video_view.height, 96u, 0xFF8060u, 0u);
        game_draw_projected_ring(64u, video_view.height, 128u, 0xFF0000u, 0u);
        game_draw_projected_ring(448u, video_view.height, 96u, 0xFF8060u, 0u);
        game_draw_projected_ring(448u, video_view.height, 128u, 0xFF0000u, 0u);
        state = 1u;
    } else {
        state = 3u;
    }
    effect->maximum_shift = state;
    vx = (uint32)effect->velocity.vx;
    velocity = r_u32(owner + 0xFCu);
    effect->velocity.vx = (sint32)(vx + velocity);
    vy = (uint32)effect->velocity.vy;
    velocity = r_u32(owner + 0x100u);
    vx = (uint32)effect->velocity.vx;
    vz = (uint32)effect->velocity.vz;
    effect->velocity.vy = (sint32)(vy + velocity);
    x = (uint32)effect->position.vx;
    velocity = r_u32(owner + 0x104u);
    effect->position.vx = (sint32)(x + vx);
    y = (uint32)effect->position.vy;
    vy = (uint32)effect->velocity.vy;
    effect->velocity.vz = (sint32)(vz + velocity);
    z = (uint32)effect->position.vz;
    vz = (uint32)effect->velocity.vz;
    effect->position.vy = (sint32)(y + vy);
    effect->position.vz = (sint32)(z + vz);
    return effect;
}

void game_fire_weapon_profile_02(uint32 slot)
{
    uint32 player, target, projectile;
    FUNCTION_MARKER(0x8007EA14, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    target = r_u32(0x800EF4E0u);
    w_u32(0x80119C50u + slot * 52u, 30u);
    projectile = game_create_weapon_projectile(player, target, 0x800ECDFCu, 1u);
    w_u32(projectile + 0x1E4u, DAMAGE_PLAYER_TRACKER_MISSILE);
    sound_play_sample_full(21u);
}

void game_fire_mission_weapon(uint32 slot)
{
    uint32 player, target, projectile;
    FUNCTION_MARKER(0x8007EA8C, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    target = r_u32(0x800EF4E0u);
    w_u32(0x80119C50u + slot * 52u, 30u);
    projectile = game_create_mission_projectile(player, target, 0x800ECDFCu, 3u);
    w_u32(projectile + 0x1E4u, DAMAGE_PLAYER_MOLE_MISSILE);
    w_u32(projectile + 0x178u, 0u);
    sound_play_sample_full(21u);
}

void game_fire_weapon_profile_06(uint32 slot)
{
    uint32 record, player, target, projectile, mode;
    FUNCTION_MARKER(0x8007EB08, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    player = r_u32(0x80040FDCu);
    target = r_u32(0x800EF4E0u);
    mode = (uint32)(sint32)r_s16(record + 48u);
    w_u32(record + 32u, 30u);
    projectile = game_create_profile_06_projectile(player, target, 0x800ECDFCu, mode);
    w_u32(projectile + 0x1E4u, DAMAGE_PLAYER_MOTION_MISSILE);
    sound_play_sample_full(21u);
}

void game_fire_weapon_profile_04(uint32 slot)
{
    uint32 player, target, projectile;
    FUNCTION_MARKER(0x8007EB80, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    target = r_u32(0x800EF4E0u);
    w_u32(0x80119C50u + slot * 52u, 30u);
    projectile = game_create_weapon_projectile(player, target, 0x800ECDFCu, 2u);
    w_u32(projectile + 0x1E4u, DAMAGE_PLAYER_ANTI_SHIELD_MISSILE);
    sound_play_sample_full(21u);
}

void game_fire_weapon_profile_00(uint32 slot)
{
    uint32 player, target, projectile;
    FUNCTION_MARKER(0x8007EBF8, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    target = r_u32(0x800EF4E0u);
    w_u32(0x80119C50u + slot * 52u, 30u);
    projectile = game_create_weapon_projectile(player, target, 0x800ECDFCu, 0u);
    w_u32(projectile + 0x1E4u, DAMAGE_PLAYER_STUN_MISSILE);
    w_u32(projectile, 209u);
    w_u32(projectile + 0x3Cu, 0x800B37B0u);
    w_u32(projectile + 0x38u, 0x800B3EE8u);
    sound_play_sample_full(21u);
}

void game_fire_weapon_profile_0c(uint32 slot)
{
    uint32 player, projectile;
    FUNCTION_MARKER(0x8007EC90, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    w_u32(0x80119C50u + slot * 52u, 30u);
    projectile = game_create_profile_0c_projectile(player, 0x800ECDFCu);
    w_u32(projectile + 0x1E4u, DAMAGE_PLAYER_BURST_BOLT);
    w_u32(projectile + 0x178u, 0u);
    sound_play_sample_full(21u);
}

void game_fire_weapon_profile_0e(uint32 slot)
{
    uint32 player, target, projectile, component, velocity, next_component;
    FUNCTION_MARKER(0x8007ED04, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    target = r_u32(0x800EF4E0u);
    w_u32(0x80119C50u + slot * 52u, 30u);
    projectile = game_create_weapon_projectile(player, target, 0x800ECDFCu, 0u);
    player = r_u32(0x80040FDCu);
    w_u32(projectile + 0x1E4u, DAMAGE_PLAYER_PLASMA_TORPEDO);
    w_u32(projectile, 205u);
    w_u32(projectile + 0x3Cu, 0x800B37B0u);
    w_u32(projectile + 0x178u, 0u);
    w_u32(projectile + 0x38u, 0x800B3E14u);
    component = (uint32)(sint32)r_s16(player + 0x128u);
    velocity = r_u32(player + 0x14u) - (component << 6);
    next_component = (uint32)(sint32)r_s16(player + 0x12Au);
    w_u32(player + 0x14u, velocity);
    velocity = r_u32(player + 0x18u) - (next_component << 6);
    component = (uint32)(sint32)r_s16(player + 0x12Cu);
    w_u32(player + 0x18u, velocity);
    velocity = r_u32(player + 0x1Cu) - (component << 6);
    w_u32(player + 0x1Cu, velocity);
    sound_play_sample_full(21u);
}

void game_fire_weapon_profile_0a(uint32 slot)
{
    uint32 player, target, projectile, component, velocity, next_component;
    FUNCTION_MARKER(0x8007EDE4, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    target = r_u32(0x800EF4E0u);
    w_u32(0x80119C50u + slot * 52u, 30u);
    projectile = game_create_weapon_projectile(player, target, 0x800ECDFCu, 0u);
    player = r_u32(0x80040FDCu);
    w_u32(projectile + 0x1E4u, DAMAGE_PLAYER_ANTI_SHIELD_TORPEDO);
    w_u32(projectile, 206u);
    w_u32(projectile + 0x3Cu, 0x800B37B0u);
    w_u32(projectile + 0x178u, 0u);
    w_u32(projectile + 0x38u, 0x800B3C08u);
    component = (uint32)(sint32)r_s16(player + 0x128u);
    velocity = r_u32(player + 0x14u) - (component << 6);
    next_component = (uint32)(sint32)r_s16(player + 0x12Au);
    w_u32(player + 0x14u, velocity);
    velocity = r_u32(player + 0x18u) - (next_component << 6);
    component = (uint32)(sint32)r_s16(player + 0x12Cu);
    w_u32(player + 0x18u, velocity);
    velocity = r_u32(player + 0x1Cu) - (component << 6);
    w_u32(player + 0x1Cu, velocity);
    sound_play_sample_full(21u);
}

void game_fire_weapon_profile_20(uint32 slot)
{
    uint32 previous, target, flags, y, player, x, px, py, z, pz, distance;
    FUNCTION_MARKER(0x8007EECC, "GAME.OVL");
    previous = r_u32(0x800EF4E4u);
    if (previous != 0u) {
        flags = r_u32(previous + 0x114u);
        if ((flags & 0x40000u) != 0u)
            w_u32(previous + 0x114u, flags ^ 0x40000u);
    }
    target = r_u32(0x800EF4E0u);
    if ((r_u32(target + 0x114u) & 0x40000u) != 0u)
        return;
    flags = r_u32(target + 0x114u);
    y = r_u32(target + 12u);
    w_u32(0x800EF4E4u, target);
    w_u32(target + 0x114u, flags | 0x40000u);
    player = r_u32(0x80040FDCu);
    x = r_u32(target + 8u);
    px = r_u32(player + 8u);
    py = r_u32(player + 12u);
    z = r_u32(target + 16u);
    pz = r_u32(player + 16u);
    distance = (uint32)vector_length_approx((sint32)(x - px), (sint32)(y - py), (sint32)(z - pz));
    w_u32(0x800EF554u, distance);
    w_u32(0x80123F40u, distance);
}

uint32 game_create_profile_0c_projectile(uint32 owner, uint32 offset)
{
    uint32 type, kind, projectile, identifier, x, y, z;
    FUNCTION_MARKER(0x8007F8BC, "GAME.OVL");
    type = r_u32(owner);
    kind = type == 3u ? 4u : type == 1u ? 2u : 5u;
    projectile = game_create_object(0u, 0u, 0u, 0u, kind);
    if (offset != 0u) {
        game_position_at_object_offset(owner, offset, projectile);
    } else {
        w_u32(projectile + 8u, r_u32(owner + 8u));
        w_u32(projectile + 12u, r_u32(owner + 12u));
        w_u32(projectile + 16u, r_u32(owner + 16u));
    }
    object_extract_angles(projectile, owner);
    w_u32(projectile + 0x3Cu, 0x8002493Cu);
    w_u32(projectile, 207u);
    w_u32(projectile + 0x160u, owner);
    identifier = r_u16(owner + 0x24Au);
    w_u32(projectile + 0xECu, 1600u);
    w_u32(projectile + 0x9Cu, 40u);
    w_u32(projectile + 0x40u, 0x800807D8u);
    w_u32(projectile + 0x5Cu, 0x80080828u);
    w_u32(projectile + 0x48u, 0x8008132Cu);
    w_u16(projectile + 0x164u, (uint16)identifier);
    game_get_object_forward(owner, projectile + 0xFCu);
    x = r_u32(projectile + 0xFCu);
    z = r_u32(projectile + 0x104u);
    w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 3));
    y = r_u32(projectile + 0x100u);
    w_u32(projectile + 0x104u, (uint32)((sint32)z >> 3));
    z = r_u32(projectile + 0x104u);
    w_u32(projectile + 0x100u, (uint32)((sint32)y >> 3));
    x = r_u32(projectile + 0xFCu);
    y = r_u32(projectile + 0x100u);
    w_u32(projectile + 0x1Cu, z);
    w_u32(projectile + 0x14u, x);
    w_u32(projectile + 0x18u, y);
    game_attach_object_trail(projectile, 1u);
    return projectile;
}

uint32 game_create_mission_projectile(uint32 owner, uint32 target, uint32 offset, uint32 mode)
{
    uint32 type, kind, projectile, identifier, x, y, z;
    FUNCTION_MARKER(0x8007FC04, "GAME.OVL");
    type = r_u32(owner);
    kind = type == 3u ? 4u : type == 1u ? 2u : 5u;
    projectile = game_create_object(0u, 0u, 0u, 0u, kind);
    w_u32(projectile + 0x1E4u, DAMAGE_MOLE_MISSILE);
    if (offset != 0u) {
        game_position_at_object_offset(owner, offset, projectile);
    } else {
        w_u32(projectile + 8u, r_u32(owner + 8u));
        w_u32(projectile + 12u, r_u32(owner + 12u));
        w_u32(projectile + 16u, r_u32(owner + 16u));
    }
    object_extract_angles(projectile, owner);
    w_u32(projectile + 0x3Cu, 0x8002493Cu);
    w_u32(projectile, 211u);
    w_u32(projectile + 0x160u, owner);
    identifier = r_u16(owner + 0x24Au);
    w_u32(projectile + 0x178u, target);
    w_u16(projectile + 0x164u, (uint16)identifier);
    identifier = r_u16(target + 0x24Au);
    w_u32(projectile + 0xECu, 800u);
    w_u32(projectile + 0x9Cu, 30u);
    w_u32(projectile + 0x40u, 0x8008068Cu);
    w_u32(projectile + 0x5Cu, 0x8008146Cu);
    w_u32(projectile + 0x48u, 0x8008157Cu);
    w_u16(projectile + 0x17Cu, (uint16)identifier);
    game_get_object_forward(owner, projectile + 0xFCu);
    x = r_u32(projectile + 0xFCu);
    z = r_u32(projectile + 0x104u);
    w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 3));
    y = r_u32(projectile + 0x100u);
    w_u32(projectile + 0x104u, (uint32)((sint32)z >> 3));
    z = r_u32(projectile + 0x104u);
    w_u32(projectile + 0x100u, (uint32)((sint32)y >> 3));
    x = r_u32(projectile + 0xFCu);
    y = r_u32(projectile + 0x100u);
    w_u32(projectile + 0x1Cu, z);
    w_u32(projectile + 0x14u, x);
    w_u32(projectile + 0x18u, y);
    if (target != 0u && r_u32(target) != 0u) {
        w_u32(target + 0x1A0u, projectile);
        identifier = r_u16(projectile + 0x24Au);
        w_u16(target + 0x1A4u, (uint16)identifier);
    }
    game_attach_object_trail(projectile, mode);
    return projectile;
}

uint32 game_create_profile_06_projectile(uint32 owner, uint32 target, uint32 offset, uint32 mode)
{
    uint32 type, kind, projectile, identifier, x, y, z, player, row, column, source_offset, destination_offset;
    FUNCTION_MARKER(0x8007FF84, "GAME.OVL");
    type = r_u32(owner);
    kind = type == 3u ? 4u : type == 1u ? 2u : 5u;
    projectile = game_create_object(0u, 0u, 0u, 0u, kind);
    w_u32(projectile + 0x1E4u, DAMAGE_MOTION_MISSILE);
    if (offset != 0u) {
        game_position_at_object_offset(owner, offset, projectile);
    } else {
        w_u32(projectile + 8u, r_u32(owner + 8u));
        w_u32(projectile + 12u, r_u32(owner + 12u));
        w_u32(projectile + 16u, r_u32(owner + 16u));
    }
    object_extract_angles(projectile, owner);
    w_u32(projectile + 0x3Cu, 0x800B37B0u);
    w_u32(projectile + 0x38u, 0x800B37D0u);
    w_u32(projectile, 210u);
    w_u32(projectile + 0x160u, owner);
    identifier = r_u16(owner + 0x24Au);
    w_u32(projectile + 0x178u, target);
    w_u16(projectile + 0x164u, (uint16)identifier);
    identifier = r_u16(target + 0x24Au);
    w_u32(projectile + 0xECu, 400u);
    w_u32(projectile + 0x9Cu, 120u);
    w_u32(projectile + 0x40u, 0x80080EF4u);
    w_u32(projectile + 0x5Cu, 0x8008132Cu);
    w_u32(projectile + 0x48u, 0x8008132Cu);
    w_u16(projectile + 0x17Cu, (uint16)identifier);
    game_get_object_forward(owner, projectile + 0xFCu);
    x = r_u32(projectile + 0xFCu);
    z = r_u32(projectile + 0x104u);
    w_u32(projectile + 0xFCu, (uint32)((sint32)x >> 3));
    y = r_u32(projectile + 0x100u);
    w_u32(projectile + 0x104u, (uint32)((sint32)z >> 3));
    z = r_u32(projectile + 0x104u);
    w_u32(projectile + 0x100u, (uint32)((sint32)y >> 3));
    x = r_u32(projectile + 0xFCu);
    y = r_u32(projectile + 0x100u);
    w_u32(projectile + 0x1Cu, z);
    w_u32(projectile + 0x14u, x);
    w_u32(projectile + 0x18u, y);
    if (target != 0u && r_u32(target) != 0u) {
        w_u32(target + 0x1A0u, projectile);
        identifier = r_u16(projectile + 0x24Au);
        w_u16(target + 0x1A4u, (uint16)identifier);
    }
    player = r_u32(0x80040FDCu);
    for (row = 0u; row < 3u; ++row) {
        for (column = 0u; column < 3u; ++column) {
            destination_offset = column * 6u + row * 2u;
            source_offset = owner == player ? row * 6u + column * 2u : destination_offset;
            identifier = r_u16(owner + 0x11Cu + source_offset);
            w_u16(projectile + 0x11Cu + destination_offset, (uint16)identifier);
        }
    }
    return projectile;
}

void game_detach_object_trails(uint32 object)
{
    uint32 slot, offset = 0u;
    FUNCTION_MARKER(0x800B3764, "GAME.OVL");
    for (slot = 0u; slot < 20u; ++slot, offset += 300u) {
        if (r_u32(0x80124D70u + offset) == object)
            w_u32(0x80124D68u + offset, 0u);
    }
}

void game_destroy_weapon_projectile(uint32 projectile)
{
    uint32 target, identifier, x, y, z;
    sint32 count;
    FUNCTION_MARKER(0x8008132C, "GAME.OVL");
    if (r_s32(projectile + 0x9Cu) > 0) {
        count = random_between(6, 12);
        game_emit_projectile_fragments(projectile + 8u, projectile, (sint16)count, 0u);
        sound_play_distant_at_camera(projectile + 8u, 4u, 192u);
        x = r_u32(projectile + 8u);
        y = r_u32(projectile + 12u);
        z = r_u32(projectile + 16u);
        game_emit_projectile_impact(x, y, z);
    }
    target = r_u32(projectile + 0x178u);
    if (target != 0u) {
        identifier = r_u16(projectile + 0x17Cu);
        if (identifier == r_u16(target + 0x24Au) && r_u32(target) != 0u
            && r_u32(target + 0x1A0u) == projectile)
            w_u32(target + 0x1A0u, 0u);
    }
    game_detach_object_trails(projectile);
    game_mark_object_for_removal(projectile);
}

void game_destroy_mission_projectile(uint32 projectile)
{
    FUNCTION_MARKER(0x8008157C, "GAME.OVL");
    game_detach_object_trails(projectile);
    game_mark_object_for_removal(projectile);
}

void game_emit_projectile_impact(uint32 x, uint32 y, uint32 z)
{
    uint32 index, record;
    FUNCTION_MARKER(0x800BCB48, "GAME.OVL");
    index = r_u32(0x800EF504u);
    record = 0x801077D0u + index * 48u;
    ++index;
    w_u32(record, x);
    w_u32(record + 40u, 13u);
    w_u32(record + 20u, 128u);
    w_u32(record + 4u, y);
    w_u32(record + 8u, z);
    w_u32(record + 16u, 0u);
    w_u32(record + 36u, 255u);
    w_u32(record + 24u, 255u);
    w_u32(record + 28u, 255u);
    w_u32(record + 32u, 255u);
    w_u32(record + 44u, 3u);
    w_u32(0x800EF504u, (uint32)((sint32)index % 10));
}


sint32 game_reflect_vector_native(const VECTOR *input, const VECTOR *normal, VECTOR *output)
{
    VECTOR reflected;
    uint32 normal_x, x, product_x, product_y, product_z, value, component, doubled;
    FUNCTION_MARKER(0x80097C70, "GAME.OVL");
    normal_x = (uint32)normal->vx;
    x = (uint32)input->vx;
    product_x = normal_x * x;
    value = (uint32)normal->vy;
    component = (uint32)input->vy;
    product_y = value * component;
    value = (uint32)normal->vz;
    component = (uint32)input->vz;
    product_z = value * component;
    doubled = ((uint32)((sint32)product_x >> 12) + (uint32)((sint32)product_y >> 12)
        + (uint32)((sint32)product_z >> 12)) << 1;
    value = doubled * normal_x;
    reflected.vx = (sint32)(x - (uint32)((sint32)value >> 12));
    value = doubled * (uint32)normal->vy;
    component = (uint32)input->vy;
    reflected.vy = (sint32)(component - (uint32)((sint32)value >> 12));
    value = doubled * (uint32)normal->vz;
    component = (uint32)input->vz;
    reflected.vz = (sint32)(component - (uint32)((sint32)value >> 12));
    return vector_normalize(&reflected, output);
}

static void game_emit_projectile_fragments_body(uint32 position, const VECTOR *native_position, uint32 object, sint32 count, uint32 mode, VECTOR *native_mode)
{
    VECTOR rotated, normalized, reflected;
    uint32 x, y, z, vx, vy, vz, component, listener;
    count = (sint16)count;
    if (count != 0) {
        if ((r_u32(object + 0x114u) & 0x10u) != 0u && (mode != 0u || native_mode != NULL)) {
            ApplyMatrixLV((MATRIX *)psx_addr(object + 0x11Cu, 20u),
                &collision_state.normal, &rotated);
            collision_state.normal.vx = (sint32)rotated.vx;
            collision_state.normal.vy = (sint32)rotated.vy;
            collision_state.normal.vz = (sint32)rotated.vz;
            vector_normalize(native_mode != NULL ? native_mode : (VECTOR *)psx_addr(mode, 12u), &normalized);
            game_reflect_vector_native(&normalized, &collision_state.normal, &reflected);
            x = (native_position != NULL ? (uint32)native_position->vx : r_u32(position));
            y = (native_position != NULL ? (uint32)native_position->vy : r_u32(position + 4u));
            z = (native_position != NULL ? (uint32)native_position->vz : r_u32(position + 8u));
            game_emit_reflected_particles((uint32)count, x, y, z,
                (uint32)reflected.vx, (uint32)reflected.vy, (uint32)reflected.vz);
        } else {
            vx = (native_position != NULL ? (uint32)native_position->vx : r_u32(position));
            component = r_u32(object + 8u);
            vx -= component;
            vy = (native_position != NULL ? (uint32)native_position->vy : r_u32(position + 4u));
            component = r_u32(object + 12u);
            vy -= component;
            vz = (native_position != NULL ? (uint32)native_position->vz : r_u32(position + 8u));
            component = r_u32(object + 16u);
            vz -= component;
            x = (native_position != NULL ? (uint32)native_position->vx : r_u32(position));
            y = (native_position != NULL ? (uint32)native_position->vy : r_u32(position + 4u));
            z = (native_position != NULL ? (uint32)native_position->vz : r_u32(position + 8u));
            game_emit_narrow_particles((uint32)count, x, y, z, vx, vy, vz);
        }
    }
    x = (native_position != NULL ? (uint32)native_position->vx : r_u32(position));
    y = (native_position != NULL ? (uint32)native_position->vy : r_u32(position + 4u));
    z = (native_position != NULL ? (uint32)native_position->vz : r_u32(position + 8u));
    game_emit_fragment_flash(x, y, z);
    listener = r_u32(0x80040C94u);
    if (native_position != NULL)
        sound_play_at_listener_native(native_position, 5u, 0u, listener);
    else
        sound_play_at_listener(position, 5u, 0u, listener);
}

void game_emit_projectile_fragments(uint32 position, uint32 object, sint32 count, uint32 mode)
{
    FUNCTION_MARKER(0x800A2E08, "GAME.OVL");
    game_emit_projectile_fragments_body(position, NULL, object, count, mode, NULL);
}

void game_emit_projectile_fragments_native(const VECTOR *position, uint32 object, sint32 count, VECTOR *mode)
{
    game_emit_projectile_fragments_body(0, position, object, count, 0, mode);
}

void game_collide_mission_projectile(uint32 projectile)
{
    uint32 target, flags, category, format_address, name_address, value, callback;
    FUNCTION_MARKER(0x8008146C, "GAME.OVL");
    target = r_u32(projectile + 0x178u);
    if (r_u32(target) != 0u && (r_u32(target + 0x114u) & 0x800000u) == 0u) {
        category = (uint32)(sint32)r_s16(target + 0x24Eu);
        format_address = r_u32(0x800F2580u);
        name_address = 0x80059E70u + category * 44u;
        sprintfPSX(0x800FA368u, format_address, name_address);
        game_queue_hud_message(0x800FA368u);
        value = r_u32(target + 0x84u);
        game_emit_sized_fragment_flash((const VECTOR *)psx_addr(projectile + 8u, sizeof(VECTOR)), 1000u << (value & 31u));
        flags = r_u32(target + 0x114u);
        w_u32(target + 0x114u, flags | 0x40800000u);
        game_attach_position_light(target, projectile + 8u, 0xFFFFFFu, 8u, 0u);
        w_u32(target + 0x40u, 0x800815ACu);
    }
    callback = r_u32(projectile + 0x48u);
    psx_dispatch_guest_call(callback, 1u, projectile, 0u, 0u);
}
