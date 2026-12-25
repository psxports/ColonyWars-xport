#include "game_functions.h"
#include <string.h>

void game_try_fire_motion_missile(uint32 object)
{
    uint32 metadata, target, offset;
    FUNCTION_MARKER(0x800EC060, "GAME.OVL");
    metadata = r_u32(object + 0x110);
    if (r_u8(metadata + 0x14C) == 0) {
        diagnostic_report(r_u32(object + 4), 0x80076D38, 0);
        return;
    }
    if (r_u32(metadata + 0x174) == 0)
        return;
    target = r_u32(object + 0x178);
    offset = r_u32(metadata + 0x150);
    game_create_profile_06_projectile(object, target, offset, 1);
    w_u32(metadata + 0x170, frame_number);
    game_synchronize_missile_cooldowns(object);
}

void game_try_fire_stun_missile(uint32 object)
{
    uint32 metadata;
    FUNCTION_MARKER(0x800EC0F4, "GAME.OVL");
    metadata = r_u32(object + 0x110);
    if (r_u8(metadata + 0x178) == 0) {
        diagnostic_report(r_u32(object + 4), 0x80076D5C, 0);
        return;
    }
    if (r_u32(metadata + 0x1A0) == 0)
        return;
    game_create_stun_missile(object);
    w_u32(metadata + 0x19C, frame_number);
    game_synchronize_missile_cooldowns(object);
}

void game_try_fire_antishield_missile(uint32 object)
{
    uint32 metadata, target, offset;
    FUNCTION_MARKER(0x800EC204, "GAME.OVL");
    metadata = r_u32(object + 0x110);
    if (r_u8(metadata + 0x1D0) == 0) {
        diagnostic_report(r_u32(object + 4), 0x80076D9C, 0);
        return;
    }
    if (r_u32(metadata + 0x1F8) == 0)
        return;
    target = r_u32(object + 0x178);
    offset = r_u32(metadata + 0x1D4);
    game_create_antishield_missile(object, target, offset, 2);
    w_u32(metadata + 0x1F4, frame_number);
    game_synchronize_missile_cooldowns(object);
}

void game_try_fire_rear_lasers(uint32 object)
{
    FUNCTION_MARKER(0x800EB9F0, "GAME.OVL");
    uint32 metadata, row, cursor, index, target, offset;
    metadata = r_u32(object + 0x110);
    row = metadata + 0x30;
    if (r_u8(row) == 0) {
        diagnostic_report(r_u32(object + 4), 0x80076C64, 0);
        return;
    }
    if (r_u32(row + 0x2C) == 0)
        return;
    index = 0;
    cursor = row;
    if (r_s32(row + 4) > 0) {
        do {
            target = r_u32(object + 0x178);
            offset = r_u32(cursor + 8);
            cursor += 4;
            game_create_rear_laser(object, target, offset);
            index += 1;
        } while ((sint32)index < r_s32(row + 4));
    }
    w_u32(row + 0x24, frame_number);
}

void game_try_fire_scatter_lasers(uint32 object)
{
    FUNCTION_MARKER(0x800EBF00, "GAME.OVL");
    uint32 metadata, row, cursor, index, target, offset;
    metadata = r_u32(object + 0x110);
    row = metadata + 0xF0;
    if (r_u8(row) == 0) {
        diagnostic_report(r_u32(object + 4), 0x80076CF0, 0);
        return;
    }
    if (r_u32(row + 0x2C) == 0)
        return;
    index = 0;
    cursor = row;
    if (r_s32(row + 4) > 0) {
        do {
            target = r_u32(object + 0x178);
            offset = r_u32(cursor + 8);
            cursor += 4;
            game_create_scatter_laser(object, target, offset);
            index += 1;
        } while ((sint32)index < r_s32(row + 4));
    }
    w_u32(row + 0x24, frame_number);
}

void game_try_fire_hull_lasers(uint32 object)
{
    FUNCTION_MARKER(0x800EB8A4, "GAME.OVL");
    uint32 metadata, row, count, target, offset;
    EFFECT *third;
    EFFECT *second;
    EFFECT *first;
    metadata = r_u32(object + 0x110);
    row = metadata + 0x0;
    if (r_u8(row) == 0) {
        diagnostic_report(r_u32(object + 4), 0x80076C34, 0);
        return;
    }
    if (r_u32(row + 0x2C) == 0)
        return;
    count = r_u32(row + 4);
    if (count == 1 || count == 2 || count == 3) {
        target = r_u32(object + 0x178);
        offset = r_u32(row + 8);
        first = game_create_hull_laser(object, target, offset);
        if (count >= 2) {
            target = r_u32(object + 0x178);
            offset = r_u32(row + 0xC);
            second = game_create_hull_laser(object, target, offset);
            if (count == 2) {
                first->linked_shot = second;
            } else {
                target = r_u32(object + 0x178);
                offset = r_u32(row + 0x10);
                third = game_create_hull_laser(object, target, offset);
                first->linked_shot = third;
                second->linked_shot = third;
            }
        }
    } else {
        diagnostic_report(r_u32(object + 4), 0x80076C54, 0x80076BD0);
    }
    w_u32(row + 0x24, frame_number);
}

void game_try_fire_antishield_lasers(uint32 object)
{
    FUNCTION_MARKER(0x800EBABC, "GAME.OVL");
    uint32 metadata, row, count, target, offset;
    EFFECT *third;
    EFFECT *second;
    EFFECT *first;
    metadata = r_u32(object + 0x110);
    row = metadata + 0x60;
    if (r_u8(row) == 0) {
        diagnostic_report(r_u32(object + 4), 0x80076C84, 0);
        return;
    }
    if (r_u32(row + 0x2C) == 0)
        return;
    count = r_u32(row + 4);
    if (count == 1 || count == 2 || count == 3) {
        target = r_u32(object + 0x178);
        offset = r_u32(row + 8);
        first = game_create_antishield_laser(object, target, offset);
        if (count >= 2) {
            target = r_u32(object + 0x178);
            offset = r_u32(row + 0xC);
            second = game_create_antishield_laser(object, target, offset);
            if (count == 2) {
                first->linked_shot = second;
            } else {
                target = r_u32(object + 0x178);
                offset = r_u32(row + 0x10);
                third = game_create_antishield_laser(object, target, offset);
                first->linked_shot = third;
                second->linked_shot = third;
            }
        }
    } else {
        diagnostic_report(r_u32(object + 4), 0x80076C54, 0x80076BD0);
    }
    w_u32(row + 0x24, frame_number);
}

void game_try_fire_emp_lasers(uint32 object)
{
    FUNCTION_MARKER(0x800EBC58, "GAME.OVL");
    uint32 metadata, row, count, target, offset;
    EFFECT *third;
    EFFECT *second;
    EFFECT *first;
    metadata = r_u32(object + 0x110);
    row = metadata + 0x90;
    if (r_u8(row) == 0) {
        diagnostic_report(r_u32(object + 4), 0x80076CAC, 0);
        return;
    }
    if (r_u32(row + 0x2C) == 0)
        return;
    count = r_u32(row + 4);
    if (count == 1 || count == 2 || count == 3) {
        target = r_u32(object + 0x178);
        offset = r_u32(row + 8);
        first = game_create_emp_laser(object, target, offset);
        if (count >= 2) {
            target = r_u32(object + 0x178);
            offset = r_u32(row + 0xC);
            second = game_create_emp_laser(object, target, offset);
            if (count == 2) {
                first->linked_shot = second;
            } else {
                target = r_u32(object + 0x178);
                offset = r_u32(row + 0x10);
                third = game_create_emp_laser(object, target, offset);
                first->linked_shot = third;
                second->linked_shot = third;
            }
        }
    } else {
        diagnostic_report(r_u32(object + 4), 0x80076C54, 0x80076BD0);
    }
    w_u32(row + 0x24, frame_number);
}

void game_try_fire_ki_plasma_lasers(uint32 object)
{
    FUNCTION_MARKER(0x800EBDAC, "GAME.OVL");
    uint32 metadata, row, count, target, offset;
    EFFECT *third;
    EFFECT *second;
    EFFECT *first;
    metadata = r_u32(object + 0x110);
    row = metadata + 0xC0;
    if (r_u8(row) == 0) {
        diagnostic_report(r_u32(object + 4), 0x80076CCC, 0);
        return;
    }
    if (r_u32(row + 0x2C) == 0)
        return;
    count = r_u32(row + 4);
    if (count == 1 || count == 2 || count == 3) {
        target = r_u32(object + 0x178);
        offset = r_u32(row + 8);
        first = game_create_ki_plasma_laser(object, target, offset);
        if (count >= 2) {
            target = r_u32(object + 0x178);
            offset = r_u32(row + 0xC);
            second = game_create_ki_plasma_laser(object, target, offset);
            if (count == 2) {
                first->linked_shot = second;
            } else {
                target = r_u32(object + 0x178);
                offset = r_u32(row + 0x10);
                third = game_create_ki_plasma_laser(object, target, offset);
                first->linked_shot = third;
                second->linked_shot = third;
            }
        }
    } else {
        diagnostic_report(r_u32(object + 4), 0x80076C54, 0x80076BD0);
    }
    w_u32(row + 0x24, frame_number);
}

void game_try_fire_primary_lasers(uint32 object)
{
    FUNCTION_MARKER(0x800EBC10, "GAME.OVL");
    uint32 target;
    target = r_u32(object + 0x178);
    if (r_s32(target + 0x234) > 0)
        game_try_fire_antishield_lasers(object);
    else
        game_try_fire_hull_lasers(object);
}

EFFECT *game_create_emp_laser(uint32 owner, uint32 target, uint32 offset)
{
    FUNCTION_MARKER(0x800B1884, "GAME.OVL");
    EFFECT *effect;
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.emp);
    effect->alternate_color = 0x40FFC800;
    effect->color = 0x40FF5A00;
    effect->damage_source = DAMAGE_EMP;
    return effect;
}

static EFFECT *game_create_hull_laser_body(uint32 owner, uint32 target, uint32 offset, SVECTOR *native_offset)
{
    EFFECT *effect;
    effect = native_offset != NULL
        ? game_create_profile_effect_native(owner, target, native_offset, &combat_settings.shots.hull)
        : game_create_profile_effect(owner, target, offset, &combat_settings.shots.hull);
    effect->palette = &streak_colors[STREAK_HULL];
    effect->maximum_shift = 3;
    effect->damage_source = DAMAGE_LASER;
    return effect;
}

EFFECT *game_create_hull_laser(uint32 owner, uint32 target, uint32 offset)
{
    FUNCTION_MARKER(0x800B1994, "GAME.OVL");
    return game_create_hull_laser_body(owner, target, offset, NULL);
}

EFFECT *game_create_hull_laser_native(uint32 owner, uint32 target, SVECTOR *offset)
{
    return game_create_hull_laser_body(owner, target, 0, offset);
}

EFFECT *game_create_antishield_laser(uint32 owner, uint32 target, uint32 offset)
{
    FUNCTION_MARKER(0x800B1A40, "GAME.OVL");
    EFFECT *effect;
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.anti_shield);
    effect->palette = &streak_colors[STREAK_ANTI_SHIELD];
    effect->maximum_shift = 3;
    effect->damage_source = DAMAGE_ANTI_SHIELD_LASER;
    return effect;
}

EFFECT *game_create_rear_laser(uint32 owner, uint32 target, uint32 offset)
{
    FUNCTION_MARKER(0x800B19D8, "GAME.OVL");
    uint32 x, z, y;
    EFFECT *effect;
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.hull);
    effect->palette = &streak_colors[STREAK_HULL];
    effect->maximum_shift = 3;
    x = (uint32)effect->velocity.vx;
    effect->damage_source = DAMAGE_LASER;
    z = (uint32)effect->velocity.vz;
    effect->velocity.vx = (sint32)(0 - x);
    y = (uint32)effect->velocity.vy;
    effect->velocity.vz = (sint32)(0 - z);
    effect->velocity.vy = (sint32)(0 - y);
    return effect;
}

EFFECT *game_create_ki_plasma_laser(uint32 owner, uint32 target, uint32 offset)
{
    uint32 x, y, z, owner_y, owner_z, position;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B18CC, "GAME.OVL");
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.ki_plasma);
    if (effect == NULL)
        return NULL;
    x = (uint32)effect->velocity.vx;
    effect->palette = &streak_colors[STREAK_HULL];

    x += r_u32(owner + 0xFC);
    effect->velocity.vx = (sint32)(x);
    y = (uint32)effect->velocity.vy;
    owner_y = r_u32(owner + 0x100);
    x = (uint32)effect->velocity.vx;
    effect->velocity.vy = (sint32)(y + owner_y);
    position = (uint32)effect->position.vx;
    owner_z = r_u32(owner + 0x104);
    effect->position.vx = (sint32)(position + (x << 1));
    z = (uint32)effect->velocity.vz;
    effect->damage_source = DAMAGE_PLASMA;
    effect->velocity.vz = (sint32)(z + owner_z);
    y = (uint32)effect->velocity.vy;
    position = (uint32)effect->position.vy;
    z = (uint32)effect->velocity.vz;
    effect->position.vy = (sint32)(position + (y << 1));
    position = (uint32)effect->position.vz;
    effect->position.vz = (sint32)(position + (z << 1));
    return effect;
}

EFFECT *game_create_scatter_laser(uint32 owner, uint32 target, uint32 offset)
{
    MATRIX yaw_rotation = {0}, spread = {0};
    uint32 component;
    EFFECT *effect;
    sint32 angle;
    FUNCTION_MARKER(0x800B177C, "GAME.OVL");
    effect = game_create_profile_effect(owner, target, offset, &combat_settings.shots.scatter);
    effect->palette = &streak_colors[STREAK_SCATTER];
    angle = random_between(-56, 56);
    matrix_rotate_y(&yaw_rotation,
        (MATRIX *)psx_addr(owner + 0x11C, 20), (uint32)angle);
    angle = random_between(-56, 56);
    matrix_rotate_x(&spread,
        &yaw_rotation, (uint32)angle);
    component = (uint32)spread.m[0][2];
    component = (((component << 5) - component) << 2) + component;
    effect->velocity.vx = (sint32)((sint32)component >> 8);
    component = (uint32)spread.m[1][2];
    component = (((component << 5) - component) << 2) + component;
    effect->velocity.vy = (sint32)((sint32)component >> 8);
    component = (uint32)spread.m[2][2];
    effect->damage_source = DAMAGE_SCATTER;
    component = (((component << 5) - component) << 2) + component;
    effect->velocity.vz = (sint32)((sint32)component >> 8);
    return effect;
}

static EFFECT *game_create_model_effect_body(uint32 position, const VECTOR *native_position, sint32 model_index)
{
    uint32 index, value;
    EFFECT *effect;
    effect = game_allocate_effect(3, 0);
    /* retain the original heap budget and allocation order */
    effect->heap_reservation = heap_alloc_back(0x3C);
    index = (uint32)(sint32)(sint16)model_index;
    effect->model.index = index;
    XASSERT(index < MODEL_CAPACITY);
    value = model_table.records[index].mesh;
    effect->model.mesh = value;
    effect->category = (uint16)(1);
    matrix_set_identity_native(&effect->model.rotation);
    value = native_position ? (uint32)native_position->vx : r_u32(position);
    effect->position.vx = (sint32)(value);
    effect->position.vy = (sint32)(native_position ? (uint32)native_position->vy : r_u32(position + 4));
    effect->position.vz = (sint32)(native_position ? (uint32)native_position->vz : r_u32(position + 8));
    effect->model.normalize_countdown = 1;
    effect->lifetime = 0x12C;
    effect->scale = (uint16)(0);
    effect->model.detail_distances = NULL;
    effect->radius = (uint16)(0x1B58);
    return effect;
}

EFFECT *game_create_model_effect(uint32 position, sint32 model_index)
{
    FUNCTION_MARKER(0x800B1FE4, "GAME.OVL");
    return game_create_model_effect_body(position, 0, model_index);
}

EFFECT *game_create_model_effect_native(const VECTOR *position, sint32 model_index)
{
    return game_create_model_effect_body(0, position, model_index);
}

void game_clear_trail_slots(void)
{
    sint32 offset;
    FUNCTION_MARKER(0x800B2710, "GAME.OVL");
    for (offset = 0x1644; offset >= 0; offset -= 0x12C)
        w_u32(0x80124D68 + (uint32)offset, 0);
}

uint32 game_draw_laser_projectile(uint32 object)
{
    FUNCTION_MARKER(0x800B37B0, "GAME.OVL");
    return object_draw_visible(object);
}

void game_bind_overlay_effect_textures(void)
{
    FUNCTION_MARKER(0x800B5D78, "GAME.OVL");
    game_bind_mesh_effect_texture(0x194, 1);
    game_bind_mesh_effect_texture(0x195, 2);
    game_bind_mesh_effect_texture(0x196, 3);
    game_bind_mesh_effect_texture(0x1A3, 4);
    game_bind_mesh_effect_texture(0x190, 0x1A);
    game_bind_mesh_effect_texture(0x191, 0x1B);
    game_bind_mesh_effect_texture(0x192, 0x1C);
    game_bind_mesh_effect_texture(0x193, 0x1D);
    game_bind_mesh_effect_texture(0xE4, 0x1E);
    game_bind_mesh_effect_texture(0x1A2, 0x1F);
}

uint32 game_pack_palette_color(sint32 red, sint32 green, sint32 blue)
{
    uint32 value;
    FUNCTION_MARKER(0x800B5E30, "GAME.OVL");
    value = (uint32)(red >> 3);
    value += ((uint32)(green >> 3) << 5) + 0xFFFF8000;
    value += (uint32)(blue >> 3) << 10;
    return value & 0xFFFF;
}

sint32 game_upload_palette_row(uint32 x, uint32 y, uint32 pixels)
{
    FUNCTION_MARKER(0x800B5E5C, "GAME.OVL");
    return game_upload_palette_row_native(x, y, (const uint16 *)psx_addr(pixels, 32));
}

sint32 game_upload_palette_row_native(uint32 x, uint32 y, const uint16 *pixels)
{
    PSX_RECT rectangle;
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = 16;
    rectangle.h = 1;
    LoadImagePSX(&rectangle, (uint32 *)pixels);
    return DrawSync(0);
}

void game_initialize_head_models_and_palettes(void)
{
    char bundle_name[32], model_name[32];
    uint16 palette[16];
    uint32 type, index, model, first, second, geometry, value, row, slot;
    sint32 count, scan, width, height, color;
    FUNCTION_MARKER(0x800B5EA0, "GAME.OVL");
    w_u32(0x80118260, 300);
    width = (sint32)video_view.width;
    height = (sint32)video_view.height;
    w_u32(0x800FB420, 0);
    w_u32(0x800EF4A4, 0);
    width >>= 1;
    height >>= 1;
    w_u32(0x800F4F34, width);
    w_u32(0x800F4F38, height);
    w_u32(0x800F80F8, width);
    w_u32(0x800F8148, height);
    for (type = 1; type < 17; ++type) {
        w_u32(0x8010AC90 + (type - 1) * 4, 0);
        if (type == 7)
            continue;
        value = r_u32(0x80127044);
        count = (sint32)(value + r_u32(0x80127040));
        value = 0;
        for (scan = 0; scan < count; ++scan) {
            if (r_u32(0x80119C54 + (uint32)scan * 0x34) == type)
                value = 1;
        }
        if (value == 0)
            continue;
        sprintf(bundle_name, "W_%d_HD.BND", (int)type);
        game_model_load.selected_count = (uint32)(1);
        index = game_load_resource_bundle(bundle_name);
        game_model_load.first_model = (uint32)(index);
        game_bind_model_name_native(bundle_name, index);
        sprintf(model_name, "W_%d_HD", (int)type);
        index = game_find_model_name_native(model_name);
        XASSERT(index < MODEL_CAPACITY);
        MODEL_RECORD *head = &model_table.records[index];
        model = head->mesh;
        model = mesh_import_primitives(model);
        w_u32(0x8010AC90 + (type - 1) * 4, model);
        value = head->mesh;
        heap_free(value - 0xC);
        value = r_u32(0x8010AC90 + (type - 1) * 4);
        head->mesh = value;
        head->imported = 1;
    }
    first = r_u32(0x800EC890);
    second = r_u32(0x800EC894);
    XASSERT(first < MODEL_CAPACITY);
    first = model_table.records[first].mesh;
    XASSERT(second < MODEL_CAPACITY);
    second = model_table.records[second].mesh;
    geometry = r_u32(first + 0x10);
    w_u32(geometry + 0x1014, 0xFF808080);
    w_u32(r_u32(first + 0x10) + 0x10C8, 0xFF808080);
    w_u32(r_u32(first + 0x10) + 0xEE8, 0xFF808080);
    w_u32(r_u32(first + 0x10) + 0x11F4, 0xFF808080);
    w_u32(r_u32(first + 0x10) + 0xFD8, 0xFF808080);
    w_u32(r_u32(second + 0x10) + 0x1014, 0xFF808080);
    w_u32(r_u32(second + 0x10) + 0x10C8, 0xFF808080);
    w_u32(r_u32(second + 0x10) + 0xEE8, 0xFF808080);
    w_u32(r_u32(second + 0x10) + 0x11F4, 0xFF808080);
    geometry = r_u32(second + 0x10);
    w_u32(0x80123F48, first);
    w_u32(0x800F3D9C, second);
    w_u32(geometry + 0xFD8, 0xFF808080);
    for (index = 0; index < 16; ++index) {
        value = ((0x200 + index * 16) >> 4) & 0x3F;
        w_u16(0x800F33B8 + index * 2, value | 0x7E80);
        w_u16(0x80108968 + index * 2, value | 0x7EC0);
    }
    for (row = 0; row < 15; ++row) {
        for (scan = 14; scan >= 0; --scan)
            palette[scan] = 0x8000;
        palette[15] = (uint16)game_pack_palette_color(20, 20, 20);
        for (index = 1; index <= row; ++index)
            palette[index] = (uint16)game_pack_palette_color((15 - index) * 10 + 100, 100 + index * 10, 100 + index * 10);
        game_upload_palette_row_native(0x200 + row * 16, 0x1FA, palette);
    }
    for (row = 0; row < 7; ++row) {
        for (scan = 15; scan >= 0; --scan)
            palette[scan] = 0x8000;
        for (index = 0; index < row; ++index) {
            slot = (5 - index) * 2 + 1;
            palette[slot] = (uint16)game_pack_palette_color(255, 255, 0);
            palette[slot + 1] = (uint16)game_pack_palette_color(255, 0, 0);
        }
        game_upload_palette_row_native(0x200 + row * 16, 0x1FB, palette);
    }
    for (scan = 15; scan >= 0; --scan)
        palette[scan] = 0x8000;
    for (index = 1; index < 8; ++index) {
        color = (7 - index) * 255 / 7;
        palette[index] = (uint16)game_pack_palette_color(color, color, color);
    }
    for (index = 0; index < 8; ++index) {
        color = (7 - index) * 255 / 7;
        palette[index + 8] = (uint16)game_pack_palette_color(color, color, color);
    }
    game_upload_palette_row_native(0x2E0, 0x1FB, palette);
    for (scan = 15; scan >= 0; --scan)
        palette[scan] = 0x8000;
    for (index = 0; index < 8; ++index) {
        color = (7 - index) * 255 / 7;
        palette[index + 8] = (uint16)game_pack_palette_color(color, color, color);
    }
    game_upload_palette_row_native(0x2F0, 0x1FB, palette);
}

static void game_emit_model_fragments_body(uint32 position, const VECTOR *native_position, sint32 count, uint32 mode)
{
    MATRIX first_rotation, second_rotation;
    uint32 used, limit, index, value, speed, product;
    EFFECT *effect;
    sint32 random_value;
    used = frame_vsync_sample;
    limit = mission_limits.asteroid_fragments;
    if (mode != 0) {
        if ((sint32)limit < (sint32)used)
            count >>= 1;
    } else {
        if ((sint32)limit < (sint32)used)
            return;
        if ((sint32)(limit - 100) < (sint32)used)
            count = 1;
    }
    for (index = 0; (sint32)index < count; ++index) {
        value = model_indices.astera + 3;
        effect = native_position != NULL ? game_create_model_effect_native(native_position, (sint32)(sint16)value) : game_create_model_effect(position, (sint32)(sint16)value);
        effect->category = (uint16)(0x6B);
        effect->flags = (uint16)(0);
        effect->model.detail_distances = NULL;
        random_value = random_signed_between(3, 24);
        effect->model.spin[0] = (sint16)random_value;
        random_value = random_signed_between(3, 24);
        effect->model.spin[1] = (sint16)random_value;
        random_value = random_signed_between(3, 24);
        effect->model.spin[2] = (sint16)random_value;
        random_value = random_between(0, 0xFFF);
        matrix_rotate_y(&first_rotation, &effect->model.rotation, 0 - (uint32)random_value);
        random_value = random_between(0, 0xFFF);
        matrix_rotate_x(&second_rotation, &first_rotation, (uint32)random_value);
        random_value = random_between(0, 0xFFF);
        matrix_rotate_z(&effect->model.rotation, &second_rotation, 0 - (uint32)random_value);
        if (index == 0 && mode != 0) {
            effect->scale = (uint16)-2;
            speed = 0x226;
        } else {
            effect->scale = (uint16)-3;
            speed = (uint32)random_between(0x172, 0x1F4);
        }
        product = (uint32)effect->model.rotation.m[0][2] * speed;
        effect->velocity.vx = (sint32)((sint32)product >> 12);
        product = (uint32)effect->model.rotation.m[1][2] * speed;
        effect->velocity.vy = (sint32)((sint32)product >> 12);
        product = (uint32)effect->model.rotation.m[2][2] * speed;
        effect->previous_distance = 0x7FFFFFF;
        effect->contact = NULL;
        effect->lifetime = 0x96;
        effect->velocity.vz = (sint32)((sint32)product >> 12);
        value = active_fragments;
        active_fragments = value + 1;
    }
}

void game_emit_model_fragments(uint32 position, sint32 count, uint32 mode)
{
    FUNCTION_MARKER(0x800A2F58, "GAME.OVL");
    game_emit_model_fragments_body(position, NULL, count, mode);
}

void game_emit_model_fragments_native(const VECTOR *position, sint32 count, uint32 mode)
{
    game_emit_model_fragments_body(0, position, count, mode);
}

void game_handle_effect_contact(EFFECT *effect, EFFECT *other)
{
    uint32 kind, x, y, z, vx, vy, vz, value;
    sint32 random_value;
    FUNCTION_MARKER(0x800B2520, "GAME.OVL");
    kind = (uint32)(sint16)effect->category;
    if (kind != 0x64 && kind != 0x69)
        return;
    vx = (uint32)effect->position.vx - (uint32)other->position.vx;
    vy = (uint32)effect->position.vy - (uint32)other->position.vy;
    vz = (uint32)effect->position.vz - (uint32)other->position.vz;
    x = (uint32)effect->position.vx;
    y = (uint32)effect->position.vy;
    z = (uint32)effect->position.vz;
    game_emit_narrow_particles(kind == 0x64 ? 8 : 12, x, y, z, vx, vy, vz);
    if (kind == 0x64) {
        random_value = random_between(-50, 50);
        value = (uint32)effect->velocity.vz;
        effect->velocity.vz = (sint32)(value + (uint32)random_value);
        random_value = random_between(-50, 50);
        value = (uint32)effect->velocity.vx;
        effect->velocity.vx = (sint32)(value + (uint32)random_value);
        sound_play_sample(4);
        if (random_between(0, 120) < 3) {
            value = (uint16)effect->scale - 1;
            effect->scale = (uint16)(value);
            if ((sint16)value < -3)
                game_mark_effect_for_removal(effect);
            random_value = random_between(12, 18);
            game_emit_model_fragments_native(&effect->position, random_value, 1);
        } else {
            random_value = random_between(1, 2);
            game_emit_model_fragments_native(&effect->position, random_value, 0);
        }
    } else {
        x = (uint32)effect->position.vx;
        vx = (uint32)other->velocity.vx;
        effect->position.vx = (sint32)(x + vx);
        y = (uint32)effect->position.vy;
        vy = (uint32)other->velocity.vy;
        effect->position.vy = (sint32)(y + vy);
        z = (uint32)effect->position.vz;
        vz = (uint32)other->velocity.vz;
        effect->position.vz = (sint32)(z + vz);
        sound_play_sample(4);
    }
}

uint32 game_draw_horizontal_reticle(uint32 packet)
{
    uint32 x, y, ordering, current;
    FUNCTION_MARKER(0x800B5C74, "GAME.OVL");
    w_u32(packet + 4, 0x8040);
    x = (uint32)video_view.center_x;
    y = (uint32)video_view.center_y;
    w_u16(packet + 8, x - 8);
    w_u16(packet + 0xA, y);
    w_u16(packet + 0xC, x - 16);
    w_u16(packet + 0xE, y);
    setLineF2((LINE_F2 *)psx_addr(packet, 8));
    current = r_u32(0x80040690);
    SetSemiTrans(psx_addr(current, 8), 1);
    ordering = r_u32(0x8004608C);
    current = r_u32(0x80040690);
    AddPrim(psx_addr(ordering + 0x70, 4), psx_addr(current, 4));
    current = r_u32(0x80040690);
    packet = current + 0x10;
    w_u32(0x80040690, packet);
    w_u32(current + 0x14, 0x8040);
    x = (uint32)video_view.center_x;
    y = (uint32)video_view.center_y;
    w_u16(current + 0x18, x + 8);
    w_u16(current + 0x1A, y);
    w_u16(current + 0x1C, x + 16);
    w_u16(current + 0x1E, y);
    setLineF2((LINE_F2 *)psx_addr(packet, 8));
    current = r_u32(0x80040690);
    SetSemiTrans(psx_addr(current, 8), 1);
    ordering = r_u32(0x8004608C);
    current = r_u32(0x80040690);
    AddPrim(psx_addr(ordering + 0x70, 4), psx_addr(current, 4));
    current = r_u32(0x80040690) + 0x10;
    w_u32(0x80040690, current);
    return current;
}

void game_draw_burst_effect(uint32 object)
{
    SVECTOR vertex;
    sint32 screen, projection, flags, divisor, radius;
    uint32 camera, x, y, z, ax, ay, az, shifts, depth;
    FUNCTION_MARKER(0x800B3C08, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera = r_u32(0x80040C94);
    x = r_u32(object + 8) - r_u32(camera + 8);
    y = r_u32(object + 0xC) - r_u32(camera + 0xC);
    z = r_u32(object + 0x10) - r_u32(camera + 0x10);
    shifts = 0;
    for (;;) {
        ax = (sint32)x < 0 ? 0 - x : x;
        ay = (sint32)y < 0 ? 0 - y : y;
        az = (sint32)z < 0 ? 0 - z : z;
        if ((sint32)ax <= 32000 && (sint32)ay <= 32000 && (sint32)az <= 32000)
            break;
        ++shifts;
        x = (uint32)((sint32)x >> 1);
        y = (uint32)((sint32)y >> 1);
        z = (uint32)((sint32)z >> 1);
    }
    vertex.vx = (sint16)x;
    vertex.vy = (sint16)y;
    vertex.vz = (sint16)z;
    vertex.pad = 0;
    depth = (uint32)RotTransPers(&vertex, &screen, &projection, &flags);
    depth <<= (shifts + 2) & 31;
    if ((sint32)depth > 0) {
        divisor = (sint32)depth >> 1;
        if (divisor == 0)
            xport_mips_break(7);
        radius = (0xB71B000 / divisor) >> 9;
        game_draw_projected_ring((sint16)screen, (sint16)((uint32)screen >> 16), radius, 0x200000, 0x500000);
    }
    x = r_u32(object + 8);
    y = r_u32(object + 0xC);
    z = r_u32(object + 0x10);
    game_emit_radial_effect(x, y, z, 0x4B0, 0x805090);
    game_draw_position_glow(object + 8, 0xFFD0A0, 0xBB8);
    x = r_u32(object + 8);
    y = r_u32(object + 0xC);
    z = r_u32(object + 0x10);
    game_emit_drifting_particles(8, x, y, z);
}

void game_draw_pulsing_burst_effect(uint32 object)
{
    SVECTOR vertex;
    sint32 screen, projection, flags, divisor, radius;
    uint32 factor, camera, x, y, z, ax, ay, az, shifts, depth, size, product;
    FUNCTION_MARKER(0x800B4184, "GAME.OVL");
    factor = (uint32)((rsin(frame_number << 8) >> 2) + 0x1000);
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera = r_u32(0x80040C94);
    x = r_u32(object + 8) - r_u32(camera + 8);
    y = r_u32(object + 0xC) - r_u32(camera + 0xC);
    z = r_u32(object + 0x10) - r_u32(camera + 0x10);
    shifts = 0;
    for (;;) {
        ax = (sint32)x < 0 ? 0 - x : x;
        ay = (sint32)y < 0 ? 0 - y : y;
        az = (sint32)z < 0 ? 0 - z : z;
        if ((sint32)ax <= 32000 && (sint32)ay <= 32000 && (sint32)az <= 32000)
            break;
        ++shifts;
        x = (uint32)((sint32)x >> 1);
        y = (uint32)((sint32)y >> 1);
        z = (uint32)((sint32)z >> 1);
    }
    vertex.vx = (sint16)x;
    vertex.vy = (sint16)y;
    vertex.vz = (sint16)z;
    vertex.pad = 0;
    depth = (uint32)RotTransPers(&vertex, &screen, &projection, &flags);
    depth <<= (shifts + 2) & 31;
    if ((sint32)depth > 0) {
        divisor = (sint32)depth >> 1;
        if (divisor == 0)
            xport_mips_break(7);
        radius = (0xB71B000 / divisor) >> 9;
        product = (uint32)radius * factor;
        radius = (sint32)product >> 12;
        game_draw_projected_ring((sint16)screen, (sint16)((uint32)screen >> 16), radius, 0x20, 0x50);
    }
    size = (factor << 2) + factor;
    size = ((size << 4) - size) << 4;
    x = r_u32(object + 8);
    y = r_u32(object + 0xC);
    z = r_u32(object + 0x10);
    game_emit_radial_effect(x, y, z, (uint32)((sint32)size >> 12), 0x208080);
    size = ((factor << 1) + factor) << 4;
    size -= factor;
    size = (size << 3) - factor;
    size = (size << 3);
    game_draw_position_glow(object + 8, 0xA0D0FF, (uint32)((sint32)size >> 12));
}

static uint32 game_ring_add(uint32 first, uint32 second, uint32 pc)
{
    sint64 sum = (sint64)(sint32)first + (sint32)second;
    if (sum > 2147483647 || sum < (-2147483647 - 1))
        xport_mips_overflow_exception(pc);
    return first + second;
}

void game_draw_projected_ring(sint32 x, sint32 y, sint32 radius, uint32 center_color, uint32 edge_color)
{
    uint32 angle, outer_radius, sine, cosine, product, first_x, first_y, next_x, next_y;
    uint32 packet, ordering;
    FUNCTION_MARKER(0x800CE3D4, "GAME.OVL");
    outer_radius = game_ring_add((uint32)(radius >> 2), (uint32)radius, 0x800CE424);
    angle = 0;
    do {
        sine = (uint32)r_s16(0x8003DC68 + (angle & 0xFFF) * 2);
        cosine = (uint32)r_s16(0x8003DC68 + ((angle + 0x400) & 0xFFF) * 2);
        product = sine * (uint32)radius;
        first_x = game_ring_add((uint32)((sint32)product >> 12), (uint32)x, 0x800CE470);
        product = cosine * (uint32)radius;
        first_y = game_ring_add((uint32)((sint32)product >> 13), (uint32)y, 0x800CE480);
        product = sine * outer_radius;
        game_ring_add((uint32)((sint32)product >> 12), (uint32)x, 0x800CE490);
        product = cosine * outer_radius;
        game_ring_add((uint32)((sint32)product >> 13), (uint32)y, 0x800CE4A0);
        angle += 0x100;
        sine = (uint32)r_s16(0x8003DC68 + (angle & 0xFFF) * 2);
        cosine = (uint32)r_s16(0x8003DC68 + ((angle + 0x400) & 0xFFF) * 2);
        product = sine * (uint32)radius;
        next_x = game_ring_add((uint32)((sint32)product >> 12), (uint32)x, 0x800CE4F0);
        product = cosine * (uint32)radius;
        next_y = game_ring_add((uint32)((sint32)product >> 13), (uint32)y, 0x800CE500);
        product = sine * outer_radius;
        game_ring_add((uint32)((sint32)product >> 12), (uint32)x, 0x800CE510);
        product = cosine * outer_radius;
        game_ring_add((uint32)((sint32)product >> 13), (uint32)y, 0x800CE520);
        packet = r_u32(0x80040690);
        w_u32(packet + 4, center_color);
        w_u32(packet + 0xC, edge_color);
        w_u32(packet + 0x14, edge_color);
        w_u8(packet + 7, 0x32);
        w_u8(packet + 3, 6);
        w_u16(packet + 8, x);
        w_u16(packet + 0xA, y);
        w_u16(packet + 0x10, first_x);
        w_u16(packet + 0x12, first_y);
        w_u16(packet + 0x18, next_x);
        w_u16(packet + 0x1A, next_y);
        ordering = r_u32(0x800421AC);
        AddPrim(psx_addr(ordering, 4), psx_addr(packet, 4));
        packet = r_u32(0x80040690);
        packet = game_ring_add(packet, 0x1C, 0x800CE5BC);
        w_u32(0x80040690, packet);
    } while (angle < 0x1000);
}

static void game_draw_position_glow_body(uint32 position, const uint32 *native_position, uint32 color, uint32 size)
{
    SVECTOR vertex;
    sint32 screen, projection, flags, quotient;
    uint32 camera, x, y, z, ax, ay, az, scaled_size, size_shifts, shifts, angle, depth;
    uint32 numerator, large_radius, small_radius, packet, secondary_angle, product;
    uint32 sx, sy, iteration, side, dim_color;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera = r_u32(0x80040C94);
    x = (native_position ? native_position[0] : r_u32(position)) - r_u32(camera + 8);
    y = (native_position ? native_position[1] : r_u32(position + 4)) - r_u32(camera + 0xC);
    angle = frame_number << 5;
    z = (native_position ? native_position[2] : r_u32(position + 8)) - r_u32(camera + 0x10);
    scaled_size = size;
    size_shifts = 0;
    while ((sint32)scaled_size > 64000) {
        scaled_size = (uint32)((sint32)scaled_size >> 1);
        x = (uint32)((sint32)x >> 1);
        z = (uint32)((sint32)z >> 1);
        y = (uint32)((sint32)y >> 1);
        ++size_shifts;
    }
    shifts = 0;
    for (;;) {
        ax = (sint32)x < 0 ? 0 - x : x;
        ay = (sint32)y < 0 ? 0 - y : y;
        az = (sint32)z < 0 ? 0 - z : z;
        if ((sint32)ax <= 16380 && (sint32)ay <= 16380 && (sint32)az <= 16380)
            break;
        x = (uint32)((sint32)x >> 1);
        y = (uint32)((sint32)y >> 1);
        z = (uint32)((sint32)z >> 1);
        ++shifts;
    }
    vertex.vx = (sint16)x;
    vertex.vy = (sint16)y;
    vertex.vz = (sint16)z;
    vertex.pad = 0;
    depth = (uint32)RotTransPers(&vertex, &screen, &projection, &flags);
    depth <<= ((uint32)(sint32)(sint16)shifts + 2) & 31;
    if ((sint32)depth < 32)
        return;
    numerator = (((scaled_size << 5) - scaled_size) << 2) + scaled_size;
    numerator <<= 9;
    quotient = (sint32)numerator / (sint32)depth;
    depth += (uint32)(sint32)(sint16)size_shifts;
    large_radius = (uint32)(quotient >> 8);
    small_radius = (uint32)(quotient >> 11);
    sx = (uint16)screen;
    sy = (uint16)((uint32)screen >> 16);
    for (iteration = 0; iteration < 4; ++iteration) {
        for (side = 0; side < 2; ++side) {
            packet = r_u32(0x80040690);
            w_u32(0x80040690, packet + 0x1C);
            w_u32(packet + 4, color);
            w_u32(packet + 0xC, 0);
            w_u32(packet + 0x14, 0);
            SetPolyG3(psx_addr(packet, 8));
            SetSemiTrans(psx_addr(packet, 8), 1);
            w_u16(packet + 8, sx);
            w_u16(packet + 0xA, sy);
            product = large_radius * (uint32)rsin(angle);
            w_u16(packet + 0x10, sx + (uint32)((sint32)product >> 12));
            product = large_radius * (uint32)rcos(angle);
            secondary_angle = side == 0 ? angle - 0x400 : angle + 0x400;
            w_u16(packet + 0x12, sy + (uint32)((sint32)product >> 13));
            product = small_radius * (uint32)rsin(secondary_angle);
            w_u16(packet + 0x18, sx + (uint32)((sint32)product >> 12));
            product = small_radius * (uint32)rcos(secondary_angle);
            w_u16(packet + 0x1A, sy + (uint32)((sint32)product >> 13));
            if (side != 0)
                angle = secondary_angle;
            render_insert_primitive((sint32)depth, packet);
        }
    }
    dim_color = ((uint32)((sint32)color >> 2) & 0x3F) + ((uint32)((sint32)color >> 2) & 0x3F00);
    dim_color += (((uint32)((sint32)color >> 18) & 0x3F) << 16);
    x = (native_position ? native_position[0] : r_u32(position));
    y = (native_position ? native_position[1] : r_u32(position + 4));
    z = (native_position ? native_position[2] : r_u32(position + 8));
    game_emit_radial_effect(x, y, z, (uint32)((sint32)size >> 1), dim_color);
    x = (native_position ? native_position[0] : r_u32(position));
    y = (native_position ? native_position[1] : r_u32(position + 4));
    z = (native_position ? native_position[2] : r_u32(position + 8));
    game_emit_radial_effect(x, y, z, (uint32)((sint32)size >> 3), color);
}

void game_draw_position_glow(uint32 position, uint32 color, uint32 size)
{
    FUNCTION_MARKER(0x8008E590, "GAME.OVL");
    game_draw_position_glow_body(position, NULL, color, size);
}

void game_draw_position_glow_native(const uint32 position[3], uint32 color, uint32 size)
{
    game_draw_position_glow_body(0, position, color, size);
}

sint32 anim_play_default_movie(void)
{
    FUNCTION_MARKER(0x80091824, "ANIM.OVL");
    anim_movie.clear = 1;
    anim_movie.skip_delay = 0;
    // the default movie name starts at projected vertex 133
    return anim_play_movie((const char *)&geometry_workspace.raw_screen + 133 * sizeof(sint32));
}

sint32 anim_play_movie_with_skip_delay(const char *path)
{
    FUNCTION_MARKER(0x80091860, "ANIM.OVL");
    anim_movie.clear = 1;
    anim_movie.skip_delay = 0x37;
    return anim_play_movie(path);
}

sint32 anim_play_movie_without_clear(const char *path)
{
    FUNCTION_MARKER(0x80091898, "ANIM.OVL");
    anim_movie.clear = 0;
    anim_movie.skip_delay = 0;
    return anim_play_movie(path);
}

static sint32 game_project_orbit_point(uint32 radius, uint32 angle, sint32 *screen)
{
    SVECTOR vertex;
    uint32 product;
    sint32 projection, flags;
    product = radius * (uint32)rsin(angle);
    vertex.vy = 0;
    vertex.vx = (sint16)((sint32)product >> 12);
    product = radius * (uint32)rcos(angle);
    vertex.vz = (sint16)((sint32)product >> 12);
    vertex.pad = 0;
    return RotTransPers(&vertex, screen, &projection, &flags);
}

static void game_emit_orbit_triangle(sint32 first, sint32 second, sint32 third, sint32 depth)
{
    uint32 packet;
    packet = r_u32(0x80040690);
    w_u32(0x80040690, packet + 0x1C);
    w_u32(packet + 8, first);
    w_u32(packet + 0x10, second);
    w_u32(packet + 4, 0);
    w_u32(packet + 0xC, 0xFF9040);
    w_u32(packet + 0x14, 0);
    w_u32(packet + 0x18, third);
    SetPolyG3(psx_addr(packet, 8));
    SetSemiTrans(psx_addr(packet, 8), 1);
    render_insert_primitive(depth, packet);
}

void game_draw_orbiting_projectile_effect(uint32 object)
{
    SVECTOR origin = {0};
    sint32 first, outer, center, trailing, leading, depth, projection, flags;
    uint32 ring, quarter, radius, outer_radius, leading_radius, angle, x, y, z;
    FUNCTION_MARKER(0x800B37D0, "GAME.OVL");
    radius = 0x200;
    outer_radius = 0x400;
    for (ring = 0; ring < 3; ++ring) {
        leading_radius = radius + (radius >> 1);
        angle = (ring + frame_number) << 8;
        for (quarter = 0; quarter < 4; ++quarter) {
            game_project_orbit_point(radius, angle, &first);
            game_project_orbit_point(outer_radius, angle - 0x100, &outer);
            RotTransPers(&origin, &center, &projection, &flags);
            game_project_orbit_point(radius, angle - 0x140, &trailing);
            depth = game_project_orbit_point(leading_radius, angle + 0x100, &leading);
            game_emit_orbit_triangle(center, first, leading, depth);
            game_emit_orbit_triangle(outer, first, leading, depth);
            angle += 0x400;
            game_emit_orbit_triangle(outer, first, trailing, depth);
            game_emit_orbit_triangle(center, first, trailing, depth);
        }
        outer_radius += 0x100;
        radius += 0x80;
    }
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    x = r_u32(object + 8);
    y = r_u32(object + 0xC);
    z = r_u32(object + 0x10);
    game_emit_radial_effect(x, y, z, 0x800, 0xFF0000);
    x = r_u32(object + 8);
    y = r_u32(object + 0xC);
    z = r_u32(object + 0x10);
    game_emit_radial_effect(x, y, z, 0x400, 0x404040);
    x = r_u32(object + 8);
    y = r_u32(object + 0xC);
    z = r_u32(object + 0x10);
    game_emit_radial_effect(x, y, z, 0x200, 0xFFFFFF);
}

void game_begin_mesh_effect_sequence(uint32 object)
{
    FUNCTION_MARKER(0x80083B38, "GAME.OVL");
    w_u32(object + 0x3C, 0x8002493C);
    w_u32(object + 0x5C, 0x800D332C);
    w_u32(object + 0x48, 0x800D3478);
    w_u32(object, 0x29B);
    w_u32(object + 0x238, 0x29B);
    game_initialize_radial_mesh(0x12C, 0x64, 0x400);
    sky_mesh.warphole_ticks = 0xF;
    radial_mesh_active = 1;
}

void game_orient_radial_mesh(uint32 x, uint32 y, uint32 z)
{
    VECTOR direction = {0}, reference = {0}, basis = {0}, first_axis = {0}, second_axis = {0};
    uint32 ax, ay, az, product;
    FUNCTION_MARKER(0x800907D0, "GAME.OVL");
    for (;;) {
        ax = (sint32)x < 0 ? 0 - x : x;
        ay = (sint32)y < 0 ? 0 - y : y;
        az = (sint32)z < 0 ? 0 - z : z;
        if ((sint32)ax <= 32000 && (sint32)ay <= 32000 && (sint32)az <= 32000)
            break;
        x = (uint32)((sint32)x >> 1);
        y = (uint32)((sint32)y >> 1);
        z = (uint32)((sint32)z >> 1);
    }
    direction.vx = (sint32)x;
    direction.vy = (sint32)y;
    direction.vz = (sint32)z;
    vector_normalize(&direction, &direction);
    product = (uint32)direction.vx * 1500;
    sky_mesh.radial_offset.vx = (sint32)product >> 12;
    product = (uint32)direction.vy * 1500;
    sky_mesh.radial_offset.vy = (sint32)product >> 12;
    product = (uint32)direction.vz * 1500;
    sky_mesh.radial_offset.vz = (sint32)product >> 12;
    direction.vx = (sint32)(0 - (uint32)direction.vx);
    direction.vy = (sint32)(0 - (uint32)direction.vy);
    direction.vz = (sint32)(0 - (uint32)direction.vz);
    reference.vx = direction.vz;
    reference.vy = direction.vx;
    reference.vz = direction.vy;
    vector_normalize(&reference, &basis);
    OuterProduct12(&direction, &basis, &first_axis);
    vector_normalize(&first_axis, &first_axis);
    OuterProduct12(&direction, &first_axis, &second_axis);
    vector_normalize(&second_axis, &second_axis);
    w_u32(0x800F4E8C, 0);
    w_u32(0x800F4E90, 0);
    w_u32(0x800F4E94, 0);
    w_u16(0x800F4E78, first_axis.vx);
    w_u16(0x800F4E7E, first_axis.vy);
    w_u16(0x800F4E84, first_axis.vz);
    w_u16(0x800F4E7A, second_axis.vx);
    w_u16(0x800F4E80, second_axis.vy);
    w_u16(0x800F4E86, second_axis.vz);
    w_u16(0x800F4E7C, direction.vx);
    w_u16(0x800F4E82, direction.vy);
    w_u16(0x800F4E88, direction.vz);
}

static sint32 game_radial_texture_coordinate(uint32 value)
{
    uint32 product = (((value << 3) - value) << 5) - value;
    return (sint32)product / 2048;
}

void game_initialize_radial_mesh(uint32 x, uint32 y, uint32 z)
{
    uint32 allocation, sector, radial, copy, vertex, next, packet, base_u, base_v;
    uint32 radius, actual_radius, product, seed, page_x, page_y, palette_x, palette_y;
    sint32 height, rise, red, green, blue, back_red, back_green, back_blue;
    sint32 uv[8];
    FUNCTION_MARKER(0x80090A38, "GAME.OVL");
    allocation = heap_alloc_back(0x6800);
    w_u32(0x80123F60, allocation);
    w_u32(0x800ED3A8, 1);
    sky_mesh.warphole_ticks = 0;
    game_orient_radial_mesh(x, y, z);
    base_u = mesh_effect_textures[31].u;
    base_v = mesh_effect_textures[31].v;
    for (sector = 0; sector < 16; ++sector) {
        height = 0;
        rise = 150;
        radius = 64;
        for (radial = 0; radial < 16; ++radial) {
            vertex = 0x800F4658 + sector * 128 + radial * 8;
            product = radius * (uint32)rsin(sector * 0x100);
            w_u16(vertex, (sint32)product >> 12);
            product = radius * (uint32)rcos(sector * 0x100);
            w_u16(vertex + 4, height);
            height += rise;
            rise -= 16;
            w_u16(vertex + 2, (sint32)product >> 12);
            if (rise < 0)
                rise = 0;
            radius += 64;
        }
    }
    for (sector = 0; sector < 16; ++sector) {
        for (radial = 0; radial < 15; ++radial) {
            for (copy = 0; copy < 2; ++copy) {
                vertex = 0x800F4658 + sector * 128 + radial * 8;
                next = 0x800F4658 + ((sector + 1) & 15) * 128 + radial * 8;
                uv[0] = r_s16(vertex) + 1024;
                uv[2] = r_s16(next) + 1024;
                uv[3] = r_s16(next + 2) + 1024;
                allocation = r_u32(0x80123F60);
                uv[4] = r_s16(vertex + 8) + 1024;
                uv[6] = r_s16(next + 8) + 1024;
                uv[7] = r_s16(next + 10) + 1024;
                uv[1] = r_s16(vertex + 2) + 1024;
                uv[5] = r_s16(vertex + 10) + 1024;
                packet = allocation + sector * 0x680 + radial * 0x68 + copy * 0x34;
                uv[0] = game_radial_texture_coordinate((uint32)uv[0]);
                uv[2] = game_radial_texture_coordinate((uint32)uv[2]);
                uv[4] = game_radial_texture_coordinate((uint32)uv[4]);
                uv[6] = game_radial_texture_coordinate((uint32)uv[6]);
                uv[1] = game_radial_texture_coordinate((uint32)uv[1]);
                uv[3] = game_radial_texture_coordinate((uint32)uv[3]);
                uv[5] = game_radial_texture_coordinate((uint32)uv[5]);
                uv[7] = game_radial_texture_coordinate((uint32)uv[7]);
                SetPolyGT4(psx_addr(packet, 8));
                if (radial == 0) {
                    red = green = blue = 0;
                } else {
                    red = (16 - radial) * (111 - radial) / 16;
                    if (red >= 256)
                        red = 255;
                    blue = (16 - radial) * (radial * 16 + 96) / 16;
                    if (blue >= 256)
                        blue = 255;
                    green = (red + blue) >> 1;
                }
                w_u8(packet + 4, red);
                w_u8(packet + 5, green);
                w_u8(packet + 6, blue);
                w_u8(packet + 0x10, red);
                w_u8(packet + 0x11, green);
                w_u8(packet + 0x12, blue);
                if (radial == 14) {
                    back_red = back_green = back_blue = 0;
                } else {
                    back_red = (15 - radial) * (110 - radial) / 16;
                    if (back_red >= 256)
                        back_red = 255;
                    back_blue = (15 - radial) * ((radial + 1) * 16 + 96) / 16;
                    if (back_blue >= 256)
                        back_blue = 255;
                    back_green = (back_red + back_blue) >> 1;
                }
                w_u8(packet + 0x1C, back_red);
                w_u8(packet + 0x1D, back_green);
                w_u8(packet + 0x1E, back_blue);
                w_u8(packet + 0x28, back_red);
                w_u8(packet + 0x29, back_green);
                w_u8(packet + 0x2A, back_blue);
                w_u8(packet + 0xC, base_u + uv[0]);
                w_u8(packet + 0xD, base_v + uv[1]);
                w_u8(packet + 0x18, base_u + uv[2]);
                w_u8(packet + 0x19, base_v + uv[3]);
                w_u8(packet + 0x24, base_u + uv[4]);
                w_u8(packet + 0x25, base_v + uv[5]);
                w_u8(packet + 0x30, base_u + uv[6]);
                w_u8(packet + 0x31, base_v + uv[7]);
                page_x = (uint32)mesh_effect_textures[31].page_x;
                page_y = (uint32)mesh_effect_textures[31].page_y;
                w_u16(packet + 0x1A, GetTPage(0, 1, page_x, page_y));
                palette_x = (uint32)mesh_effect_textures[31].clut_x;
                palette_y = (uint32)mesh_effect_textures[31].clut_y;
                w_u16(packet + 0xE, GetClut(palette_x, palette_y));
            }
        }
    }
    for (sector = 0; sector < 16; ++sector) {
        height = 0;
        rise = 150;
        radius = 64;
        for (radial = 0; radial < 16; ++radial) {
            seed = random_streams.scene_seed;
            seed = (uint32)((sint32)seed >> 1) ^ (seed << 3);
            actual_radius = radius + (seed & 0x7FFF) % (radius >> 4);
            random_streams.scene_seed = (uint32)(seed);
            product = actual_radius * (uint32)rsin(sector * 0x100);
            vertex = 0x800F4658 + sector * 128 + radial * 8;
            w_u16(vertex, (sint32)product >> 12);
            product = actual_radius * (uint32)rcos(sector * 0x100);
            w_u16(vertex + 4, height);
            height += rise;
            rise -= 16;
            w_u16(vertex + 2, (sint32)product >> 12);
            if (rise < 0)
                rise = 0;
            radius += 64;
        }
    }
}

void game_clear_model_binding_slots(void)
{
    uint32 index;
    FUNCTION_MARKER(0x80091210, "GAME.OVL");
    game_model_textures.shared_count = 0xFFFFu;
    for (index = 0; index < 540; ++index) {
        game_model_textures.slots[index].clut_ready = 0xFFFFu;
        game_model_textures.slots[index].pixel_ready = 0xFFFFu;
    }
}



void game_apply_control_rotation(uint32 matrix, uint32 yaw, uint32 pitch, uint32 roll)
{
    MATRIX first, second;
    MATRIX *target;
    FUNCTION_MARKER(0x80092808, "GAME.OVL");
    if (yaw == 0 && pitch == 0 && roll == 0)
        return;
    target = (MATRIX *)psx_addr(matrix, 20);
    if (yaw != 0) {
        if (pitch != 0) {
            matrix_rotate_y_before(&first, target, yaw);
            if (roll != 0) {
                matrix_rotate_x_before_native(&second, &first, pitch);
                matrix_rotate_z_before_native(target, &second, roll);
            } else {
                matrix_rotate_x_before_native(target, &first, pitch);
            }
        } else {
            matrix_rotate_y_before(&first, target, yaw);
            if (roll != 0)
                matrix_rotate_z_before_native(target, &first, roll);
            else
                matrix_copy_rotation_native(matrix, &first);
        }
    } else if (pitch != 0) {
        if (roll != 0) {
            matrix_rotate_x_before_native(&first, target, pitch);
            matrix_rotate_z_before_native(target, &first, roll);
        } else {
            matrix_rotate_x_before_native(target, target, pitch);
        }
    } else {
        matrix_rotate_z_before_native(&first, target, roll);
        matrix_copy_rotation_native(matrix, &first);
    }
}







uint32 game_get_controller_state(void)
{
    FUNCTION_MARKER(0x80092B24, "GAME.OVL");
    return 0x80040CA0;
}

void game_initialize_direction_indicator(void)
{
    FUNCTION_MARKER(0x80092EEC, "GAME.OVL");
    if (r_s16(0x800595F0) != 0)
        return;
    w_u16(0x80123F78, 0xF000);
    w_u32(0x80123F80, 0xFFFFF000);
    w_u16(0x80123F92, 0x40);
    w_u16(0x80123F7A, 0);
    w_u32(0x80123F84, 0);
    w_u16(0x80123F7C, 0);
    w_u32(0x80123F88, 0);
    w_u16(0x80123F90, 0);
    w_u16(0x800595F0, 1);
}

void game_config_select_ship(const uint32 *arguments, uint32 first)
{
    uint32 text, length, identifier, offset;
    FUNCTION_MARKER(0x80093274, "GAME.OVL");
    text = arguments[first + 1];
    length = 0;
    while (r_u8(text + length) != 0)
        ++length;
    identifier = (uint32)string_to_integer((const char *)psx_addr(text, (size_t)length + 1));
    w_u32(0x8012401C, identifier);
    if ((sint32)identifier >= 20)
        diagnostic_report(0x29A, 0x80074F64, 0x80074F80);
    identifier = r_u32(0x8012401C);
    w_u32(0x800ED490, 0);
    offset = ((identifier << 4) - identifier) << 2;
    w_u16(0x800536BA + offset, 0);
    w_u16(0x800536BE + offset, 0);
    w_u16(0x800536C0 + offset, 0);
}

void game_config_set_ship_model(const uint32 *arguments, uint32 first)
{
    char path[128];
    const char *name;
    uint32 identifier, offset, text, length, model, table, index, gate_model;
    FUNCTION_MARKER(0x80093318, "GAME.OVL");
    identifier = r_u32(0x8012401C);
    w_u32(0x800ED468, 0xFFFFFFFF);
    text = arguments[first + 1];
    length = 0;
    while (r_u8(text + length) != 0)
        ++length;
    name = (const char *)psx_addr(text, (size_t)length + 1);
    offset = ((identifier << 4) - identifier) << 2;
    strcpy((char *)psx_addr(0x800536C6 + offset, (size_t)length + 1), name);
    if (strcmp(name, "NESCAPE") == 0 || strcmp(name, "LESCAPE") == 0) {
        identifier = r_u32(0x8012401C);
        w_u32(0x800ED468, 7);
        offset = ((identifier << 4) - identifier) << 2;
        w_u16(0x80059614, identifier);
        w_u32(0x80053698 + offset, 7);
    }
    if (strcmp(name, "BIGAST") == 0)
        w_u32(0x800ED468, 6);
    if (strcmp(name, "NMINING") == 0)
        w_u16(0x80059618, r_u32(0x8012401C));
    if (strcmp(name, "WARPGATE") == 0) {
        identifier = r_u32(0x8012401C);
        w_u32(0x800ED468, 0);
        offset = ((identifier << 4) - identifier) << 2;
        gate_model = MODEL_WARPGATE;
        w_u16(0x800536B8 + offset, gate_model);
        return;
    }
    if (strcmp(name, "JUMPGATE") == 0) {
        identifier = r_u32(0x8012401C);
        w_u32(0x800ED468, 0);
        offset = ((identifier << 4) - identifier) << 2;
        gate_model = MODEL_JUMPGATE;
        w_u16(0x800536B8 + offset, gate_model);
        return;
    }
    if (game_model_load.condition == 0 && game_find_model_name(text) == 0) {
        strcpy(path, name);
        strcat(path, ".BND");
        game_load_bound_bundle_native(path);
    }
    text = arguments[first + 1];
    model = game_find_model_name(text);
    identifier = r_u32(0x8012401C);
    offset = ((identifier << 4) - identifier) << 2;
    w_u16(0x800536B8 + offset, model);
    if (identifier != 0)
        return;
    text = arguments[first + 1];
    w_u32(0x800ECBD0, 0);
    length = 0;
    while (r_u8(text + length) != 0)
        ++length;
    strcpy(path, (const char *)psx_addr(text, (size_t)length + 1));
    table = 0x800ECBD4;
    for (index = 0; index < 10; ++index) {
        length = 0;
        while (r_u8(table + length) != 0)
            ++length;
        if (strcmp(path, (const char *)psx_addr(table, (size_t)length + 1)) == 0) {
            w_u32(0x800ECBD0, index);
            break;
        }
        table += 0x2C;
    }
}

void game_config_set_ship_type(const uint32 *arguments, uint32 first)
{
    uint32 type, identifier, offset, text, length;
    FUNCTION_MARKER(0x800935D4, "GAME.OVL");
    type = r_u32(0x800ED468);
    if (type != 0xFFFFFFFF) {
        identifier = r_u32(0x8012401C);
    } else {
        text = arguments[first + 1];
        length = 0;
        while (r_u8(text + length) != 0)
            ++length;
        type = (uint32)string_to_integer((const char *)psx_addr(text, (size_t)length + 1));
        identifier = r_u32(0x8012401C);
    }
    offset = ((identifier << 4) - identifier) << 2;
    w_u32(0x80053698 + offset, type);
}

void game_update_stream_callback(void)
{
    uint32 active;
    active = sound_scene.stream_callback_active;
    FUNCTION_MARKER(0x80092B3C, "GAME.OVL");
    if (active != 0)
        return;
    sound_scene.stream_callback_active = (uint32)(1);
    stream_update();
    sound_scene.stream_callback_active = (uint32)(0);
}

void game_clear_scene_effect_flags(void)
{
    sint32 offset;
    FUNCTION_MARKER(0x800DE6E4, "GAME.OVL");
    for (offset = 0x64C; offset >= 0; offset -= 0x34)
        w_u8(0x801094E8 + (uint32)offset, 0);
}

void game_clear_scene_link_slots(void)
{
    uint32 index, offset;
    FUNCTION_MARKER(0x8008CCA4, "GAME.OVL");
    w_u32(0x800ED390, 0);
    offset = 0;
    for (index = 0; index < 64; ++index) {
        w_u32(0x80124030 + offset, 0);
        w_u32(0x80124040 + offset, 0);
        offset += 0x24;
    }
}

void game_clear_auxiliary_effect_slots(void)
{
    sint32 offset;
    FUNCTION_MARKER(0x800BC9F0, "GAME.OVL");
    for (offset = 0x1B0; offset >= 0; offset -= 0x30)
        w_u32(0x801077F4 + (uint32)offset, 0);
    for (offset = 0x1B0; offset >= 0; offset -= 0x30)
        w_u32(0x800FD53C + (uint32)offset, 0);
}

void game_clear_ship_effect_counters(void)
{
    sint32 offset;
    FUNCTION_MARKER(0x80087458, "GAME.OVL");
    w_u16(0x800F3C68, 0);
    w_u16(0x800F3C6A, 0);
    w_u16(0x800F3C6C, 0);
    for (offset = 0x16E; offset >= 0; offset -= 0x7A)
        w_u16(0x80126928 + (uint32)offset, 0);
}

void game_initialize_local_starfield(void)
{
    uint32 index, offset, value, state;
    FUNCTION_MARKER(0x8008C5CC, "GAME.OVL");
    game_initialize_spherical_starfield();
    offset = 0;
    for (index = 0; index < 0x159; ++index) {
        value = (uint32)random_between(-0x4000, 0x4000);
        w_u16(0x80116560 + offset, value);
        value = (uint32)random_between(-0x4000, 0x4000);
        w_u16(0x80116562 + offset, value);
        value = (uint32)random_between(-0x4000, 0x4000);
        w_u16(0x80116564 + offset, value);
        value = (uint32)random_between(0, 2);
        state = random_streams.scene_seed;
        w_u16(0x80116570 + offset, value);
        state = (uint32)((sint32)state >> 1) ^ (state << 3);
        random_streams.scene_seed = (uint32)(state);
        value = (uint32)random_between(0x50, 0xFF);
        w_u32(0x80116568 + offset, 0x68000000 + (value << 16) + (value << 8) + value);
        offset += 0x14;
    }
}

void game_initialize_spherical_starfield(void)
{
    MATRIX matrix = {0};
    SVECTOR angles = {0}, point = {0};
    VECTOR output = {0};
    uint32 index, address, state, first_state, second_state, squared;
    sint32 x, y, z, length, azimuth, elevation, flags;
    FUNCTION_MARKER(0x8008CB0C, "GAME.OVL");
    SetTransMatrix(&matrix);
    address = 0x800F4224;
    for (index = 0; index < 128; ++index) {
        w_u32(address, 0);
        address -= 4;
    }
    w_u32(0x800ED38C, 0);
    for (index = 0; index < 0x38E; ++index) {
        state = random_streams.scene_seed;
        first_state = (uint32)((sint32)state >> 1) ^ (state << 3);
        x = (sint32)(first_state & 0xFFF) - 0x800;
        second_state = (uint32)((sint32)first_state >> 1) ^ (first_state << 3);
        state = (uint32)((sint32)second_state >> 1) ^ (second_state << 3);
        y = (sint32)(state & 0xFFF) - 0x800;
        z = (sint32)(second_state & 0xFFF) - 0x800;
        squared = (uint32)x * (uint32)x + (uint32)y * (uint32)y;
        random_streams.scene_seed = (uint32)(state);
        length = (sint32)SquareRoot0((sint32)squared);
        azimuth = ratan2(x, y);
        elevation = ratan2(length, z);
        angles.vx = 0;
        angles.vy = (sint16)azimuth;
        angles.vz = 0;
        RotMatrixYXZ(&angles, &matrix);
        SetRotMatrix(&matrix);
        point.vx = 0;
        point.vy = (sint16)rcos(elevation);
        point.vz = (sint16)rsin(elevation);
        RotTrans(&point, &output, &flags);
        game_insert_spherical_star(output.vx, output.vy, output.vz, elevation, azimuth);
    }
}

void game_insert_spherical_star(uint32 x, uint32 y, uint32 z, uint32 elevation, uint32 azimuth)
{
    uint32 band, column, cell, offset, record, head, tail, next;
    uint32 state, first_state, second_state, third_state, jitter_x, jitter_y;
    FUNCTION_MARKER(0x8008C808, "GAME.OVL");
    elevation = (elevation + 0x400) & 0x7FF;
    band = elevation >> 8;
    column = (azimuth & 0xFFF) >> 8;
    offset = r_u32(0x800ED38C) * 12;
    cell = 0x800F4028 + ((band * 16 + column) << 2);
    record = 0x8011F2C0 + offset;
    w_u16(record, x);
    w_u16(record + 2, y);
    w_u16(record + 4, z);
    w_u32(record + 8, 0);
    head = r_u32(cell);
    if (head == 0) {
        w_u32(cell, record);
        column = ((0u - azimuth) & 0xFFF) >> 8;
        w_u32(0x80118A88 + ((band * 16 + column) << 2), record);
        band = ((0x800 - elevation) & 0x7FF) >> 8;
        column = (azimuth & 0xFFF) >> 8;
        w_u32(0x80118C88 + ((band * 16 + column) << 2), record);
    } else {
        jitter_x = r_u16(record);
        state = random_streams.scene_seed;
        jitter_y = r_u16(record + 2);
        first_state = (uint32)((sint32)state >> 1) ^ (state << 3);
        jitter_x = jitter_x - 0x200 + (first_state & 0x3FF);
        second_state = (uint32)((sint32)first_state >> 1) ^ (first_state << 3);
        jitter_y = jitter_y - 0x200 + (second_state & 0x3FF);
        w_u16(record + 2, jitter_y);
        third_state = (uint32)((sint32)second_state >> 1) ^ (second_state << 3);
        w_u16(record, jitter_x);
        z = r_u16(record + 4);
        z = z - 0x200 + (third_state & 0x3FF);
        w_u16(record + 4, z);
        tail = r_u32(cell);
        next = r_u32(tail + 8);
        random_streams.scene_seed = (uint32)(first_state);
        random_streams.scene_seed = (uint32)(second_state);
        random_streams.scene_seed = (uint32)(third_state);
        while (next != 0) {
            tail = r_u32(tail + 8);
            next = r_u32(tail + 8);
        }
        w_u32(tail + 8, 0x8011F2C0 + r_u32(0x800ED38C) * 12);
    }
    w_u32(0x800ED38C, r_u32(0x800ED38C) + 1);
}

static sint32 anim_movie_source_frame(void *context, uint32 number)
{
    anim_movie.frame = (uint16)number;
    return 1;
}

sint32 anim_play_movie(const char *path)
{
    char logical_path[64];
    uint32 index;
    const char *runtime_path;
    XportFmvPresentation presentation;
    sint32 result;
    if (path == NULL)
        return 0;
    for (index = 0; index < sizeof(logical_path); ++index)
    {
        logical_path[index] = path[index];
        if (logical_path[index] == 0)
            break;
    }
    if (index == sizeof(logical_path) || index == 0)
        return 0;
    runtime_path = game_movie_resolve_path(logical_path);
    if (runtime_path == NULL)
        return 0;
    anim_movie.active = 1;
    anim_movie.display_parameter = 448;
    anim_movie.height = 240;
    anim_movie.width = 320;
    anim_movie.result = 0;
    anim_movie.frame = 0;
    memset(&presentation, 0, sizeof(presentation));
    presentation.width = 320;
    presentation.height = 240;
    presentation.video_y = 24;
    presentation.controllers = 1;
    presentation.skip_buttons = PADstart | PADRdown;
    presentation.frame = anim_movie_source_frame;
    result = xport_fmv_play_presented(runtime_path, 0, 0, &presentation);
    if (!game_mount_stream_source())
        result = -1;
    if (result < 0)
        return 0;
    anim_movie.result = result == 2 ? 2 : 1;
    return 2;
}
