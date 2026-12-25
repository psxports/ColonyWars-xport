#include <string.h>

#include "game_functions.h"

enum { FLASH_CAPACITY = 79, FLASH_TYPES = 10 };

typedef struct FLASH
{
    uint32 position[3];
    uint32 first_texture;
    struct FLASH *next, *previous;
    struct FLASH *next_of_type, *previous_of_type;
    uint32 color;
    uint16 size;
    sint16 frame, duration;
    uint16 type, projection;
} FLASH;

static struct
{
    FLASH nodes[FLASH_CAPACITY];
    FLASH *free_head, *active_head;
    FLASH *by_type[FLASH_TYPES];
    FLASH *expired[FLASH_CAPACITY];
    uint32 expired_count, allocations, active_count;
} flashes;

void flashes_reset(void)
{
    memset(&flashes, 0, sizeof(flashes));
}

void game_initialize_mesh_effect_pool(void)
{
    uint32 index;
    FLASH *node, *previous = NULL;
    FUNCTION_MARKER(0x800BB944, "GAME.OVL");
    for (index = 0; index < FLASH_CAPACITY - 1; ++index)
    {
        node = &flashes.nodes[index];
        node->previous = previous;
        previous = node;
        node->next_of_type = NULL;
        node->previous_of_type = NULL;
        node->next = node + 1;
    }
    node = &flashes.nodes[index];
    node->previous = previous;
    node->next = NULL;
    flashes.free_head = flashes.nodes;
    flashes.active_head = NULL;
    memset(flashes.by_type, 0, sizeof(flashes.by_type));
    flashes.allocations = 0;
    flashes.active_count = 0;
}

static FLASH *game_allocate_flash(uint32 type)
{
    FLASH *effect, *next, *head;
    sint32 minimum = 9999;
    FUNCTION_MARKER(0x800BB9DC, "GAME.OVL");
    effect = flashes.free_head;
    if (effect)
    {
        next = effect->next;
        head = flashes.active_head;
        flashes.free_head = next;
        if (next)
            next->previous = NULL;
        effect->next = head;
        effect->previous = NULL;
        if (head)
            head->previous = effect;

        effect->type = (uint16)type;
        effect->previous_of_type = NULL;
        effect->next_of_type = flashes.by_type[type];
        flashes.active_head = effect;
        if (effect->next_of_type)
            effect->next_of_type->previous_of_type = effect;
        flashes.by_type[type] = effect;
        ++flashes.allocations;
        ++flashes.active_count;
        return effect;
    }

    // the original scan does not evict an active flash
    for (effect = flashes.by_type[0]; effect; effect = effect->next_of_type)
    {
        if (effect->frame < minimum)
            minimum = effect->frame;
    }
    (void)minimum;
    return NULL;
}

static void game_unlink_mesh_effect_type(FLASH *effect)
{
    FLASH *previous, *next;
    FUNCTION_MARKER(0x800BBBF0, "GAME.OVL");
    previous = effect->previous_of_type;
    next = effect->next_of_type;
    if (previous)
        previous->next_of_type = next;
    if (next)
        next->previous_of_type = previous;
    if (!previous)
        flashes.by_type[effect->type] = next;
    effect->next_of_type = NULL;
    effect->previous_of_type = NULL;
}

static void game_process_mesh_effect_removals(void)
{
    uint32 index;
    FLASH *effect, *next, *previous, *free_head;
    FUNCTION_MARKER(0x800BBAD0, "GAME.OVL");
    for (index = 0; index < flashes.expired_count; ++index)
    {
        effect = flashes.expired[index];
        previous = effect->previous;
        next = effect->next;
        if (previous)
            previous->next = next;
        if (next)
            next->previous = previous;
        if (!previous)
            flashes.active_head = next;
        --flashes.active_count;
        game_unlink_mesh_effect_type(effect);
        free_head = flashes.free_head;
        flashes.free_head = effect;
        effect->next = free_head;
        if (free_head)
            free_head->previous = effect;
    }
}

static uint32 game_append_flash_reference(FLASH *effect)
{
    FUNCTION_MARKER(0x800BBC8C, "GAME.OVL");
    flashes.expired[flashes.expired_count] = effect;
    return ++flashes.expired_count;
}

void game_emit_fragment_flash(uint32 x, uint32 y, uint32 z)
{
    FLASH *effect;
    uint32 jitter;
    FUNCTION_MARKER(0x800BBD64, "GAME.OVL");
    effect = game_allocate_flash(0);
    if (!effect)
        return;
    effect->color = 0xC0C0C0u;
    effect->size = 500;
    effect->first_texture = 384;
    effect->position[0] = x;
    effect->position[1] = y;
    effect->position[2] = z;
    effect->frame = 0;
    effect->duration = 16;
    jitter = (uint32)random_between(0, 30);
    effect->projection = (uint16)((uint32)video_view.projection + jitter);
}

void game_emit_sized_fragment_flash(const VECTOR *position, uint32 size)
{
    FLASH *effect;
    uint32 z;
    FUNCTION_MARKER(0x800BBE0C, "GAME.OVL");
    effect = game_allocate_flash(0);
    if (!effect)
        return;
    effect->position[0] = (uint32)position->vx;
    effect->position[1] = (uint32)position->vy;
    z = (uint32)position->vz;
    effect->color = 0xC0C0C0u;
    effect->first_texture = 384;
    effect->size = (uint16)size;
    effect->frame = 0;
    effect->duration = 16;
    effect->projection = (uint16)video_view.projection;
    effect->position[2] = z;
}

void game_emit_timed_point_effect(const VECTOR *position, uint32 size)
{
    FUNCTION_MARKER(0x800C2468, "GAME.OVL");
    game_emit_sized_fragment_flash(position, size);
}

static void game_draw_mesh_effects_from_camera(FLASH *effect, uint32 camera)
{
    SVECTOR vertex;
    sint32 screen, flags, u, v, palette_x, palette_y, width, height, frame, duration;
    sint64 checked;
    uint32 camera_position[3], position[3], relative[3], magnitude[3], axis, shifts, depth, value;
    uint32 offset, palette, page, u0, v0, u1, v1, product, scale, radius, x, y;
    const ATLAS_ENTRY *texture;
    uint32 left, right, top, bottom, packet, color, base, slot, ordering_depth;
    POLY_FT4 *quad;
    FUNCTION_MARKER(0x800D1240, "GAME.OVL");
    if (!effect)
        return;
    for (axis = 0u; axis < 3u; ++axis)
    {
        camera_position[axis] = r_u32(camera + 8u + axis * 4u);
    }
    do
    {
        for (axis = 0u; axis < 3u; ++axis)
        {
            position[axis] = effect->position[axis];
        }
        for (axis = 0u; axis < 3u; ++axis)
        {
            checked = (sint64)(sint32)position[axis] - (sint32)camera_position[axis];
            if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                xport_mips_overflow_exception(0x800D1298u + axis * 4u);
            relative[axis] = (uint32)checked;
        }
        for (axis = 0u; axis < 3u; ++axis)
        {
            if (relative[axis] == 0x80000000u)
                xport_mips_overflow_exception(0x800D12B8u + axis * 12u);
            magnitude[axis] = (sint32)relative[axis] > 0 ? relative[axis] : 0u - relative[axis];
        }
        if (magnitude[0] > 100000u || magnitude[1] > 100000u || magnitude[2] > 100000u)
            goto age_mesh_effect;
        shifts = 0u;
        while (magnitude[0] > 16383u || magnitude[1] > 16383u || magnitude[2] >= 16383u)
        {
            magnitude[0] >>= 1;
            magnitude[1] >>= 1;
            magnitude[2] >>= 1;
            ++shifts;
        }
        vertex.vx = (sint16)(relative[0] >> (shifts & 31u));
        vertex.vy = (sint16)(relative[1] >> (shifts & 31u));
        vertex.vz = (sint16)(relative[2] >> (shifts & 31u));
        depth = (uint32)gte_project_full_depth(&vertex, &screen, &flags);
        if (((uint32)flags & 0x80460000u) != 0u)
            goto age_mesh_effect;
        depth <<= shifts & 31u;
        if (depth < 10u)
            goto age_mesh_effect;
        value = (uint16)effect->frame;
        offset = effect->first_texture;
        checked = (sint64)(sint32)value + (sint32)offset;
        if (checked < -2147483647LL - 1 || checked > 2147483647LL)
            xport_mips_overflow_exception(0x800D13A8u);
        offset = (uint32)checked << 4;
        // the original address addition traps below the signed lower limit
        if ((sint32)offset < -0x4EB70)
            xport_mips_overflow_exception(0x800D13B0u);
        texture = &texture_atlas[(uint32)checked];
        u = texture->x;
        v = texture->y;
        palette_y = texture->clut_y;
        palette_x = texture->clut_x;
        palette = ((uint32)palette_y << 6) | ((uint32)(palette_x >> 4) & 63u);
        page = (v > 255 ? 48u : 32u) + ((uint32)u >> 6);
        width = texture->width;
        height = texture->height;
        u0 = ((uint32)u & 63u) << 2;
        v0 = (uint32)v & 255u;
        u1 = ((uint32)width << 2) + u0 - 1u;
        v1 = v0 + (uint32)height - 1u;
        scale = effect->projection;
        product = scale * (uint32)width;
        scale = effect->size;
        product *= scale;
        radius = (product >> 2) / depth;
        if (radius > 48u)
            radius = 48u;
        x = (uint32)(sint32)(sint16)screen;
        y = (uint32)(sint32)(sint16)((uint32)screen >> 16);
        left = x - radius;
        right = x + radius;
        top = y - radius;
        bottom = y + radius;
        packet = r_u32(0x80040690u);
        quad = (POLY_FT4 *)psx_addr(packet, sizeof(POLY_FT4));
        quad->p[0].xy.x = (sint16)left;
        quad->p[0].xy.y = (sint16)top;
        quad->p[1].xy.x = (sint16)right;
        quad->p[1].xy.y = (sint16)top;
        quad->p[2].xy.x = (sint16)left;
        quad->p[2].xy.y = (sint16)bottom;
        quad->p[3].xy.x = (sint16)right;
        quad->p[3].xy.y = (sint16)bottom;
        quad->p[0].uv.u = (uint8)u0;
        quad->p[0].uv.v = (uint8)v0;
        quad->p[1].uv.u = (uint8)u1;
        quad->p[1].uv.v = (uint8)v0;
        quad->p[2].uv.u = (uint8)u0;
        quad->p[2].uv.v = (uint8)v1;
        quad->p[3].uv.u = (uint8)u1;
        quad->p[3].uv.v = (uint8)v1;
        color = effect->color;
        quad->rgbc.rgbc = color;
        setcode(quad, 0x2E);
        setlen(quad, 9);
        quad->p[0].attr = (uint16)palette;
        quad->p[1].attr = (uint16)page;
        ordering_depth = depth >= 0x4000u ? depth - 0x4000u : 0u;
        checked = (sint64)(sint32)packet + 40;
        if (checked < -2147483647LL - 1 || checked > 2147483647LL)
            xport_mips_overflow_exception(0x800D1508u);
        w_u32(0x80040690u, (uint32)checked);
        base = r_u32(0x800421ACu);
        if (ordering_depth < 0x4000u)
        {
            offset = ((ordering_depth >> 6) + 64u) * 4u;
            checked = (sint64)(sint32)offset + (sint32)base;
            if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                xport_mips_overflow_exception(0x800D1578u);
        }
        else
        {
            offset = ((ordering_depth >> 11) + 320u) * 4u;
            checked = (sint64)(sint32)offset + (sint32)base;
            if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                xport_mips_overflow_exception(0x800D1554u);
        }
        slot = (uint32)checked;
        AddPrim(psx_addr(slot, 4u), quad);
age_mesh_effect:
        frame = effect->frame;
        duration = effect->duration;
        ++frame;
        effect->frame = (sint16)frame;
        if (duration <= frame)
            game_append_flash_reference(effect);
        effect = effect->next_of_type;
    } while (effect);
}

static void game_draw_mesh_effect_chain(FLASH *effect)
{
    uint32 camera;
    FUNCTION_MARKER(0x800BBCF8, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera = r_u32(0x80040C94u);
    game_draw_mesh_effects_from_camera(effect, camera);
}

void game_draw_scene_mesh_effects(void)
{
    FLASH *effect;
    FUNCTION_MARKER(0x800BBCC0, "GAME.OVL");
    effect = flashes.by_type[0];
    flashes.expired_count = 0;
    game_draw_mesh_effect_chain(effect);
    game_process_mesh_effect_removals();
}
