#include <stdio.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

enum
{
    FLASH_CAPACITY = 79,
    FLASH_TYPES = 10
};

typedef struct FLASH
{
    WORLD_VECTOR pos;
    uint32 tex_base;
    struct FLASH *next, *prev;
    struct FLASH *next_of_type, *prev_of_type;
    uint32 color;
    uint16 size;
    sint16 frame, duration;
    uint16 type, proj;
} FLASH;

static struct
{
    FLASH nodes[FLASH_CAPACITY];
    FLASH *free_head, *active_head;
    FLASH *by_type[FLASH_TYPES];
    FLASH *expired[FLASH_CAPACITY];
    uint32 expired_count, allocations, active_count;
} flashes;

enum
{
    BURST_CAPACITY = 10
};

typedef struct BURST
{
    uint32 x, y, z;
    uint32 radius, growth, r, g, b;
    uint32 life, decay, mode;
} BURST;

static struct
{
    BURST impacts[BURST_CAPACITY], hits[BURST_CAPACITY];
    uint32 impact_cursor, hit_cursor;
} bursts;

SCREEN_FLASH scr_flash;

void flashes_reset(void)
{
    memset(&scr_flash, 0, sizeof(scr_flash));
    memset(&flashes, 0, sizeof(flashes));
    memset(&bursts, 0, sizeof(bursts));
}

void flashes_init_pool(void)
{
    uint32 node_idx;
    FLASH *node, *prev = NULL;
    FUNCTION_MARKER(0x800BB944, "GAME.OVL");
    for (node_idx = 0; node_idx < FLASH_CAPACITY - 1; ++node_idx)
    {
        node = &flashes.nodes[node_idx];
        node->prev = prev;
        prev = node;
        node->next_of_type = NULL;
        node->prev_of_type = NULL;
        node->next = node + 1;
    }
    node = &flashes.nodes[node_idx];
    node->prev = prev;
    node->next = NULL;
    flashes.free_head = flashes.nodes;
    flashes.active_head = NULL;
    memset(flashes.by_type, 0, sizeof(flashes.by_type));
    flashes.allocations = 0;
    flashes.active_count = 0;
}

static FLASH *game_allocate_flash(uint32 type)
{
    FLASH *effect, *next_free, *active_head;
    sint32 min_frame = 9999;
    FUNCTION_MARKER(0x800BB9DC, "GAME.OVL");
    effect = flashes.free_head;
    if (effect)
    {
        next_free = effect->next;
        active_head = flashes.active_head;
        flashes.free_head = next_free;
        if (next_free)
            next_free->prev = NULL;
        effect->next = active_head;
        effect->prev = NULL;
        if (active_head)
            active_head->prev = effect;

        effect->type = (uint16)type;
        effect->prev_of_type = NULL;
        effect->next_of_type = flashes.by_type[type];
        flashes.active_head = effect;
        if (effect->next_of_type)
            effect->next_of_type->prev_of_type = effect;
        flashes.by_type[type] = effect;
        ++flashes.allocations;
        ++flashes.active_count;
        return effect;
    }

    // the original scan does not evict an active flash
    for (effect = flashes.by_type[0]; effect; effect = effect->next_of_type)
    {
        if (effect->frame < min_frame)
            min_frame = effect->frame;
    }
    (void)min_frame;
    return NULL;
}

static void flashes_unlink_type(FLASH *effect)
{
    FLASH *prev, *next;
    FUNCTION_MARKER(0x800BBBF0, "GAME.OVL");
    prev = effect->prev_of_type;
    next = effect->next_of_type;
    if (prev)
        prev->next_of_type = next;
    if (next)
        next->prev_of_type = prev;
    if (!prev)
        flashes.by_type[effect->type] = next;
    effect->next_of_type = NULL;
    effect->prev_of_type = NULL;
}

static void flashes_release_expired(void)
{
    uint32 expired_idx;
    FLASH *effect, *next, *prev, *free_head;
    FUNCTION_MARKER(0x800BBAD0, "GAME.OVL");
    for (expired_idx = 0; expired_idx < flashes.expired_count; ++expired_idx)
    {
        effect = flashes.expired[expired_idx];
        prev = effect->prev;
        next = effect->next;
        if (prev)
            prev->next = next;
        if (next)
            next->prev = prev;
        if (!prev)
            flashes.active_head = next;
        --flashes.active_count;
        flashes_unlink_type(effect);
        free_head = flashes.free_head;
        flashes.free_head = effect;
        effect->next = free_head;
        if (free_head)
            free_head->prev = effect;
    }
}

static uint32 flashes_queue_expired(FLASH *effect)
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
    effect->color = 0xC0C0C0;
    effect->size = 500;
    effect->tex_base = 384;
    effect->pos.x = x;
    effect->pos.y = y;
    effect->pos.z = z;
    effect->frame = 0;
    effect->duration = 16;
    jitter = random_between(0, 30);
    effect->proj = (uint16)(video_view.proj + jitter);
}

void game_emit_sized_fragment_flash(const VECTOR *pos, uint32 size)
{
    FLASH *effect;
    uint32 z;
    FUNCTION_MARKER(0x800BBE0C, "GAME.OVL");
    effect = game_allocate_flash(0);
    if (!effect)
        return;
    effect->pos.x = pos->vx;
    effect->pos.y = pos->vy;
    z = pos->vz;
    effect->color = 0xC0C0C0;
    effect->tex_base = 384;
    effect->size = (uint16)size;
    effect->frame = 0;
    effect->duration = 16;
    effect->proj = (uint16)video_view.proj;
    effect->pos.z = z;
}

void game_emit_timed_point_effect(const VECTOR *pos, uint32 size)
{
    FUNCTION_MARKER(0x800C2468, "GAME.OVL");
    game_emit_sized_fragment_flash(pos, size);
}

static void flashes_draw_from_camera(FLASH *effect, OBJECT_MOTION *camera)
{
    SVECTOR vertex;
    sint32 scr_xy, flags, frame, duration;
    sint64 camera_delta, tex_idx, packet_end;
    uint32 camera_pos[3], pos[3], relative[3], mag[3], axis, shifts, depth;
    uint32 bucket, clut, page, u0, v0, u1, v1, radius_product, radius, x, y;
    const ATLAS_ENTRY *tex;
    uint32 left, right, top, bottom, packet_offset, ordering_depth;
    POLY_FT4 *poly;
    FUNCTION_MARKER(0x800D1240, "GAME.OVL");
    if (!effect)
        return;
    for (axis = 0; axis < 3; ++axis)
    {
        camera_pos[axis] = camera->coords[axis];
    }
    do
    {
        for (axis = 0; axis < 3; ++axis)
        {
            pos[axis] = effect->pos.coords[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            camera_delta = (sint64)(sint32)pos[axis] - (sint32)camera_pos[axis];
            if (camera_delta < -2147483647LL - 1 || camera_delta > 2147483647LL)
                xport_mips_overflow_exception(0x800D1298 + axis * 4);
            relative[axis] = (uint32)camera_delta;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            if (relative[axis] == 0x80000000)
                xport_mips_overflow_exception(0x800D12B8 + axis * 12);
            mag[axis] = (sint32)relative[axis] > 0 ? relative[axis] : 0 - relative[axis];
        }
        if (mag[0] > 100000 || mag[1] > 100000 || mag[2] > 100000)
            goto age_flash;
        shifts = 0;
        while (mag[0] > 16383 || mag[1] > 16383 || mag[2] >= 16383)
        {
            mag[0] >>= 1;
            mag[1] >>= 1;
            mag[2] >>= 1;
            ++shifts;
        }
        vertex.vx = (sint16)(relative[0] >> (shifts & 31));
        vertex.vy = (sint16)(relative[1] >> (shifts & 31));
        vertex.vz = (sint16)(relative[2] >> (shifts & 31));
        depth = gte_project_full_depth(&vertex, &scr_xy, &flags);
        if ((flags & 0x80460000) != 0)
            goto age_flash;
        depth <<= shifts & 31;
        if (depth < 10)
            goto age_flash;
        tex_idx = (sint64)(sint32)(uint32)((uint16)effect->frame) + (sint32)effect->tex_base;
        if (tex_idx < -2147483647LL - 1 || tex_idx > 2147483647LL)
            xport_mips_overflow_exception(0x800D13A8);
        // the original address addition traps below the signed lower limit
        if ((sint32)((uint32)tex_idx << 4) < -0x4EB70)
            xport_mips_overflow_exception(0x800D13B0);
        tex = &tex_atlas[(uint32)tex_idx];
        clut = (uint32)tex->clut_y << 6 | tex->clut_x >> 4 & 63;
        page = (tex->y > 255 ? 48 : 32) + ((uint32)tex->x >> 6);
        u0 = (tex->x & 63u) << 2;
        v0 = tex->y & 255;
        u1 = ((uint32)tex->width << 2) + u0 - 1;
        v1 = v0 + tex->height - 1;
        radius_product = effect->proj * tex->width;
        radius_product *= effect->size;
        radius = (radius_product >> 2) / depth;
        if (radius > 48)
            radius = 48;
        x = (sint32)(sint16)scr_xy;
        y = (sint32)(sint16)((uint32)scr_xy >> 16);
        left = x - radius;
        right = x + radius;
        top = y - radius;
        bottom = y + radius;
        packet_offset = render_state.list->used;
        poly = (POLY_FT4 *)render_packet_at(render_state.list, packet_offset, sizeof(POLY_FT4));
        poly->p[0].xy.x = (sint16)left;
        poly->p[0].xy.y = (sint16)top;
        poly->p[1].xy.x = (sint16)right;
        poly->p[1].xy.y = (sint16)top;
        poly->p[2].xy.x = (sint16)left;
        poly->p[2].xy.y = (sint16)bottom;
        poly->p[3].xy.x = (sint16)right;
        poly->p[3].xy.y = (sint16)bottom;
        poly->p[0].uv.u = (uint8)u0;
        poly->p[0].uv.v = (uint8)v0;
        poly->p[1].uv.u = (uint8)u1;
        poly->p[1].uv.v = (uint8)v0;
        poly->p[2].uv.u = (uint8)u0;
        poly->p[2].uv.v = (uint8)v1;
        poly->p[3].uv.u = (uint8)u1;
        poly->p[3].uv.v = (uint8)v1;
        poly->rgbc.rgbc = effect->color;
        setcode(poly, 0x2E);
        setlen(poly, 9);
        poly->p[0].attr = (uint16)clut;
        poly->p[1].attr = (uint16)page;
        ordering_depth = depth >= 0x4000 ? depth - 0x4000 : 0;
        packet_end = (sint64)(sint32)packet_offset + 40;
        if (packet_end < -2147483647LL - 1 || packet_end > 2147483647LL)
            xport_mips_overflow_exception(0x800D1508);
        render_state.list->used = (uint32)packet_end;
        if (ordering_depth < 0x4000)
        {
            bucket = (ordering_depth >> 6) + 64;
        }
        else
        {
            bucket = (ordering_depth >> 11) + 320;
        }
        render_effect(hd_active() ? NULL : render_bucket(bucket), poly, hd_active() ? hd_flash_depth((float)depth, 16384.0f) : (sint32)depth);
        if (hd_active())
        {
            HD_POINT p = hd_project_xyz((float)(sint32)(pos[0] - camera_pos[0]), (float)(sint32)(pos[1] - camera_pos[1]), (float)(sint32)(pos[2] - camera_pos[2]));
            float r = (float)effect->proj * tex->width * effect->size * 0.25f / p.z;
            if (r > 48)
                r = 48;
            hd_sprite(p, r, r);
        }
    age_flash:
        frame = effect->frame;
        duration = effect->duration;
        ++frame;
        effect->frame = (sint16)frame;
        if (duration <= frame)
            flashes_queue_expired(effect);
        effect = effect->next_of_type;
    } while (effect);
}

static void flashes_draw_chain(FLASH *effect)
{
    FUNCTION_MARKER(0x800BBCF8, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    flashes_draw_from_camera(effect, camera_state.active);
}

void game_draw_scene_flashes(void)
{
    FLASH *effect;
    FUNCTION_MARKER(0x800BBCC0, "GAME.OVL");
    effect = flashes.by_type[0];
    flashes.expired_count = 0;
    flashes_draw_chain(effect);
    flashes_release_expired();
}

void game_clear_bursts(void)
{
    sint32 slot;
    FUNCTION_MARKER(0x800BC9F0, "GAME.OVL");
    for (slot = BURST_CAPACITY - 1; slot >= 0; --slot)
    {
        bursts.impacts[slot].life = 0;
    }
    for (slot = BURST_CAPACITY - 1; slot >= 0; --slot)
    {
        bursts.hits[slot].life = 0;
    }
}

void game_emit_projectile_impact(uint32 x, uint32 y, uint32 z)
{
    uint32 slot;
    BURST *impact;
    FUNCTION_MARKER(0x800BCB48, "GAME.OVL");
    slot = bursts.impact_cursor;
    impact = &bursts.impacts[slot];
    ++slot;
    impact->x = x;
    impact->decay = 13;
    impact->growth = 128;
    impact->y = y;
    impact->z = z;
    impact->radius = 0;
    impact->life = 255;
    impact->r = 255;
    impact->g = 255;
    impact->b = 255;
    impact->mode = 3;
    bursts.impact_cursor = (sint32)slot % 10;
}

uint32 game_emit_impact_flash(uint32 x, uint32 y, uint32 z)
{
    uint32 slot, next_slot, wrap_offset;
    BURST *impact;
    FUNCTION_MARKER(0x800BCA38, "GAME.OVL");
    slot = bursts.impact_cursor;
    impact = &bursts.impacts[slot];
    next_slot = slot + 1;
    impact->x = x;
    impact->decay = 13;
    impact->y = y;
    impact->z = z;
    impact->radius = 0;
    impact->life = 255;
    impact->r = 255;
    impact->g = 255;
    impact->b = 255;
    impact->growth = 128;
    impact->mode = 0;
    wrap_offset = (uint32)((sint32)next_slot / 10) * 10;
    bursts.impact_cursor = next_slot - wrap_offset;
    return wrap_offset;
}

void game_emit_hit_flash(uint32 x, uint32 y, uint32 z)
{
    BURST *hit;
    uint32 next_hit_slot;
    FUNCTION_MARKER(0x800BCC5C, "GAME.OVL");
    /* hits use the impact slot but advance their own cursor */
    hit = &bursts.hits[bursts.impact_cursor];
    next_hit_slot = bursts.hit_cursor + 1;
    hit->x = x;
    hit->radius = 64;
    hit->decay = 4;
    hit->y = y;
    hit->z = z;
    hit->life = 255;
    hit->r = 255;
    hit->g = 255;
    hit->b = 255;
    hit->growth = 32;
    bursts.hit_cursor = (sint32)next_hit_slot % 10;
}

static void game_draw_burst_core(uint32 x, uint32 y, uint32 size, uint32 depth)
{
    uint32 half, quarter, seed_y, seed_x, offset_y, long_x, diagonal_step, thin_x, thin_y, short_y;
    uint32 triangle, packet_offset;
    POLY_G3 *poly;
    FUNCTION_MARKER(0x800BBE9C, "GAME.OVL");
    if ((sint32)size < 2)
        size = 2;
    half = (sint32)size >> 1;
    if (depth != 0x114F)
    {
        seed_x = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        seed_y = (sint32)seed_x >> 1 ^ seed_x << 3;
        offset_y = (seed_y & 32767) % half;
        quarter = (sint32)size >> 2;
        random_streams.scene_seed = seed_y;
        x += (seed_x & 32767) % half - quarter;
        y += offset_y - quarter;
    }
    if (hd_active())
        depth = (uint32)hd_flash_depth((float)depth, 128.0f + (float)size * depth / (float)(video_view.proj > 0 ? video_view.proj : 1));
    long_x = (sint32)size >> 3;
    diagonal_step = (sint32)size >> 4;
    thin_y = (sint32)size >> 7;
    thin_x = (sint32)size >> 6;
    short_y = (sint32)size >> 5;
    for (triangle = 0; triangle < 8; ++triangle)
    {
        packet_offset = render_state.list->used;
        render_state.list->used = packet_offset + 28;
        poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
        if (triangle == 0)
            poly->p[2].rgbc.rgbc = 0x00204080;
        poly->p[0].rgbc.rgbc = 0;
        poly->p[1].rgbc.rgbc = 0;
        switch (triangle)
        {
            case 0u:
                poly->p[0].xy.x = (sint16)(x + long_x);
                poly->p[0].xy.y = (sint16)(y - diagonal_step);
                poly->p[1].xy.x = (sint16)x;
                poly->p[2].xy.x = (sint16)x;
                poly->p[2].xy.y = (sint16)y;
                poly->p[1].xy.y = (sint16)(y - thin_y);
                break;
            case 1u:
                poly->p[2].rgbc.rgbc = 0x00204080;
                poly->p[0].xy.y = (sint16)(y - diagonal_step);
                poly->p[0].xy.x = (sint16)(x + long_x);
                poly->p[1].xy.y = (sint16)y;
                poly->p[2].xy.x = (sint16)x;
                poly->p[2].xy.y = (sint16)y;
                poly->p[1].xy.x = (sint16)(x + thin_x);
                break;
            case 2u:
                poly->p[0].xy.x = (sint16)(x - long_x);
                poly->p[2].rgbc.rgbc = 0x00204080;
                poly->p[0].xy.y = (sint16)(y + diagonal_step);
                poly->p[1].xy.y = (sint16)y;
                poly->p[2].xy.x = (sint16)x;
                poly->p[2].xy.y = (sint16)y;
                poly->p[1].xy.x = (sint16)(x - thin_x);
                break;
            case 3u:
                poly->p[0].xy.x = (sint16)(x - long_x);
                poly->p[0].xy.y = (sint16)(y + diagonal_step);
                poly->p[1].xy.x = (sint16)x;
                poly->p[2].rgbc.rgbc = 0x00204080;
                poly->p[2].xy.x = (sint16)x;
                poly->p[2].xy.y = (sint16)y;
                poly->p[1].xy.y = (sint16)(y + thin_y);
                break;
            case 4u:
                poly->p[2].rgbc.rgbc = 0x00204080;
                poly->p[0].xy.y = (sint16)(y - short_y);
                poly->p[1].xy.x = (sint16)x;
                poly->p[0].xy.x = (sint16)(x - diagonal_step);
                poly->p[2].xy.x = (sint16)x;
                poly->p[2].xy.y = (sint16)y;
                poly->p[1].xy.y = (sint16)(y - thin_y);
                break;
            case 5u:
                poly->p[0].xy.x = (sint16)(x - diagonal_step);
                poly->p[0].xy.y = (sint16)(y - short_y);
                poly->p[2].rgbc.rgbc = 0x00204080;
                poly->p[1].xy.y = (sint16)y;
                poly->p[2].xy.x = (sint16)x;
                poly->p[2].xy.y = (sint16)y;
                poly->p[1].xy.x = (sint16)(x - thin_x);
                break;
            case 6u:
                poly->p[2].rgbc.rgbc = 0x00204080;
                poly->p[0].xy.y = (sint16)(y + short_y);
                poly->p[1].xy.x = (sint16)x;
                poly->p[0].xy.x = (sint16)(x + diagonal_step);
                poly->p[2].xy.x = (sint16)x;
                poly->p[2].xy.y = (sint16)y;
                poly->p[1].xy.y = (sint16)(y + thin_y);
                break;
            case 7u:
                poly->p[2].rgbc.rgbc = 0x00204080;
                poly->p[0].xy.y = (sint16)(y + short_y);
                poly->p[0].xy.x = (sint16)(x + diagonal_step);
                poly->p[1].xy.y = (sint16)y;
                poly->p[2].xy.x = (sint16)x;
                poly->p[2].xy.y = (sint16)y;
                poly->p[1].xy.x = (sint16)(x + thin_x);
                break;
        }
        SetPolyG3(poly);
        SetSemiTrans(poly, 1);
        render_insert_prim((sint32)depth, poly);
    }
}

void game_draw_expanding_bursts(void)
{
    const uint32 *camera_coords;
    SVECTOR point;
    sint32 scr_xy, proj, flags, depth;
    BURST *impact, *hit;
    uint32 slot, x, y, z, relative_x, relative_y, relative_z;
    uint32 seed, vel[3], shift, scaled_depth, radius, hit_brightness;
    uint32 r, g, b, color, draw_depth, center_x, center_y, angle, next_angle, packet_offset, wave;
    uint32 fan0_radius_x, fan1_radius_x;
    POLY_G3 *poly0;
    POLY_G4 *poly1;
    FUNCTION_MARKER(0x800BCD68, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    for (slot = 0; slot < BURST_CAPACITY; ++slot)
    {
        impact = &bursts.impacts[slot];
        hit = &bursts.hits[slot];
        if ((sint32)impact->life > 0)
        {
            camera_coords = (camera_state.active)->coords;
            relative_x = impact->x - camera_coords[0];
            relative_y = impact->y - camera_coords[1];
            relative_z = impact->z - camera_coords[2];
            if (impact->mode != 0)
            {
                x = impact->x;
                y = impact->y;
                seed = random_streams.scene_seed;
                z = impact->z;
                seed = (sint32)seed >> 1 ^ seed << 3;
                random_streams.scene_seed = seed;
                vel[0] = (seed & 8191) - 4096;
                seed = (sint32)seed >> 1 ^ seed << 3;
                random_streams.scene_seed = seed;
                vel[1] = (seed & 8191) - 4096;
                seed = (sint32)seed >> 1 ^ seed << 3;
                random_streams.scene_seed = seed;
                vel[2] = (seed & 8191) - 4096;
                game_emit_wide_particles(8, x, y, z, vel[0], vel[1], vel[2]);
                x = impact->x;
                y = impact->y;
                seed = random_streams.scene_seed;
                z = impact->z;
                seed = (sint32)seed >> 1 ^ seed << 3;
                random_streams.scene_seed = seed;
                vel[0] = (seed & 8191) - 4096;
                seed = (sint32)seed >> 1 ^ seed << 3;
                random_streams.scene_seed = seed;
                vel[1] = (seed & 8191) - 4096;
                seed = (sint32)seed >> 1 ^ seed << 3;
                random_streams.scene_seed = seed;
                vel[2] = (seed & 8191) - 4096;
                game_emit_narrow_particles(8, x, y, z, vel[0], vel[1], vel[2]);
            }
            else
            {
                game_emit_wide_particles(8, impact->x, impact->y, impact->z, 0, 0, 0);
                game_emit_narrow_particles(8, impact->x, impact->y, impact->z, 0, 0, 0);
            }
            shift = 0;
            for (;;)
            {
                if ((sint32)((sint32)relative_x < 0 ? 0 - relative_x : relative_x) < 0x3FFD && (sint32)((sint32)relative_y < 0 ? 0 - relative_y : relative_y) < 0x3FFD && (sint32)((sint32)relative_z < 0 ? 0 - relative_z : relative_z) < 0x3FFD)
                    break;
                ++shift;
                relative_x = (sint32)relative_x >> 1;
                relative_y = (sint32)relative_y >> 1;
                relative_z = (sint32)relative_z >> 1;
            }
            point.vx = (sint16)relative_x;
            point.vy = (sint16)relative_y;
            point.vz = (sint16)relative_z;
            scaled_depth = (uint32)RotTransPers(&point, &scr_xy, &proj, &flags) << (shift & 31);
            if (scaled_depth >= 33)
            {
                radius = 64000 / scaled_depth;
                if (radius == 0)
                    radius = 1;
                radius *= impact->radius;
                radius >>= 8 - impact->mode & 31;
                draw_depth = (scaled_depth - 32) << 2;
                if (radius >= 361)
                    radius = 360;
                r = impact->r;
                r = (sint32)(r * impact->life) >> 8;
                g = impact->g;
                g = (sint32)(g * impact->life) >> 8;
                b = impact->b;
                b = (sint32)(b * impact->life) >> 8;
                color = r + (g << 8) + (b << 16);
                center_x = scr_xy & 65535;
                center_y = (uint32)scr_xy >> 16;
                game_draw_burst_core((uint32)(sint32)(sint16)center_x, (uint32)(sint32)(sint16)center_y, radius, draw_depth);
                if (hd_active())
                {
                    HD_POINT p = hd_project_xyz((float)(sint32)(impact->x - camera_coords[0]), (float)(sint32)(impact->y - camera_coords[1]), (float)(sint32)(impact->z - camera_coords[2]));
                    if (p.z > 0)
                        hd_burst(p, 256000.0f * impact->radius / (p.z * (float)(1u << ((8 - impact->mode) & 31))), color, 1);
                }
                else
                    for (angle = 0; angle < 4096; angle += 128)
                    {
                        next_angle = angle + 128;
                        packet_offset = render_state.list->used;
                        render_state.list->used = packet_offset + 36;
                        poly1 = render_packet_at(render_state.list, packet_offset, sizeof(*poly1));
                        poly1->p[0].rgbc.rgbc = 0;
                        poly1->p[1].rgbc.rgbc = 0;
                        poly1->p[2].rgbc.rgbc = color;
                        poly1->p[3].rgbc.rgbc = color;
                        wave = rsin((sint32)angle);
                        poly1->p[0].xy.x = (sint16)(center_x + ((radius * wave) >> 13));
                        wave = rcos((sint32)angle);
                        poly1->p[0].xy.y = (sint16)(center_y + ((radius * wave) >> 14));
                        wave = rsin((sint32)next_angle);
                        poly1->p[1].xy.x = (sint16)(center_x + ((radius * wave) >> 13));
                        wave = rcos((sint32)next_angle);
                        poly1->p[1].xy.y = (sint16)(center_y + ((radius * wave) >> 14));
                        wave = rsin((sint32)angle);
                        poly1->p[2].xy.x = (sint16)(center_x + ((radius * wave) >> 12));
                        wave = rcos((sint32)angle);
                        poly1->p[2].xy.y = (sint16)(center_y + ((radius * wave) >> 13));
                        wave = rsin((sint32)next_angle);
                        poly1->p[3].xy.x = (sint16)(center_x + ((radius * wave) >> 12));
                        wave = rcos((sint32)next_angle);
                        poly1->p[3].xy.y = (sint16)(center_y + ((radius * wave) >> 13));
                        SetPolyG4(poly1);
                        SetSemiTrans(poly1, 1);
                        render_insert_prim((sint32)draw_depth, poly1);
                    }
            }
            impact->radius += impact->growth;
            impact->life -= impact->decay;
        }
        if ((sint32)hit->life > 0)
        {
            camera_coords = (camera_state.active)->coords;
            relative_y = (sint32)(hit->y - camera_coords[1]) >> 4;
            relative_z = (sint32)(hit->z - camera_coords[2]) >> 4;
            point.vx = (sint16)((uint32)((sint32)(hit->x - camera_coords[0]) >> 4));
            point.vy = (sint16)relative_y;
            point.vz = (sint16)relative_z;
            depth = RotTransPers(&point, &scr_xy, &proj, &flags);
            scaled_depth = (uint32)depth << 4;
            if (scaled_depth >= 33)
            {
                radius = 64000 / scaled_depth;
                if (radius == 0)
                    radius = 1;
                radius = (radius * hit->radius) >> 8;
                if (radius >= 361)
                    radius = 360;
                draw_depth = (uint32)depth << 6;
                hit_brightness = hit->life << 1;
                fan0_radius_x = radius + (radius >> 1);
                fan1_radius_x = radius << 1;
                if (hit_brightness >= 256)
                    hit_brightness = 255;
                r = hit->r;
                r = (r * hit_brightness) >> 8;
                g = hit->g;
                g = (g * hit_brightness) >> 8;
                b = hit->b;
                b = (b * hit_brightness) >> 8;
                color = r + (g << 8) + (b << 16);
                center_x = scr_xy & 65535;
                center_y = (uint32)scr_xy >> 16;
                if (hd_active())
                {
                    HD_POINT p = hd_project_xyz((float)(sint32)(hit->x - camera_coords[0]), (float)(sint32)(hit->y - camera_coords[1]), (float)(sint32)(hit->z - camera_coords[2]));
                    if (p.z > 0)
                        hd_burst(p, 1000.0f * hit->radius / p.z, color, 0);
                }
                else
                    for (angle = 0; angle < 4096; angle += 128)
                    {
                        next_angle = angle + 128;
                        packet_offset = render_state.list->used;
                        render_state.list->used = packet_offset + 28;
                        poly0 = render_packet_at(render_state.list, packet_offset, sizeof(*poly0));
                        poly0->p[0].rgbc.rgbc = 0;
                        poly0->p[1].rgbc.rgbc = 0;
                        poly0->p[2].rgbc.rgbc = color;
                        wave = rsin((sint32)angle);
                        poly0->p[0].xy.x = (sint16)(center_x + ((fan0_radius_x * wave) >> 12));
                        wave = rcos((sint32)angle);
                        poly0->p[0].xy.y = (sint16)(center_y + ((fan0_radius_x * wave) >> 13));
                        wave = rsin((sint32)next_angle);
                        poly0->p[1].xy.x = (sint16)(center_x + ((fan0_radius_x * wave) >> 12));
                        wave = rcos((sint32)next_angle);
                        poly0->p[1].xy.y = (sint16)(center_y + ((fan0_radius_x * wave) >> 13));
                        poly0->p[2].xy.x = (sint16)center_x;
                        poly0->p[2].xy.y = (sint16)center_y;
                        SetPolyG3(poly0);
                        SetSemiTrans(poly0, 1);
                        render_insert_prim((sint32)draw_depth, poly0);
                        packet_offset = render_state.list->used;
                        render_state.list->used = packet_offset + 28;
                        poly0 = render_packet_at(render_state.list, packet_offset, sizeof(*poly0));
                        poly0->p[0].rgbc.rgbc = 0;
                        poly0->p[1].rgbc.rgbc = 0;
                        poly0->p[2].rgbc.rgbc = color;
                        wave = rsin((sint32)angle);
                        poly0->p[0].xy.x = (sint16)(center_x + ((fan1_radius_x * wave) >> 12));
                        wave = rcos((sint32)angle);
                        poly0->p[0].xy.y = (sint16)(center_y + ((radius * wave) >> 13));
                        wave = rsin((sint32)next_angle);
                        poly0->p[1].xy.x = (sint16)(center_x + ((fan1_radius_x * wave) >> 12));
                        wave = rcos((sint32)next_angle);
                        poly0->p[1].xy.y = (sint16)(center_y + ((radius * wave) >> 13));
                        poly0->p[2].xy.x = (sint16)center_x;
                        poly0->p[2].xy.y = (sint16)center_y;
                        SetPolyG3(poly0);
                        SetSemiTrans(poly0, 1);
                        render_insert_prim((sint32)draw_depth, poly0);
                    }
            }
            hit->radius += hit->growth;
            hit->life -= hit->decay;
        }
    }
}

uint32 game_set_scr_tint(uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x8008281C, "GAME.OVL");
    scr_flash.r = r;
    scr_flash.g = g;
    scr_flash.b = b;
    if ((sint32)r >= 256)
        scr_flash.r = 255;
    if ((sint32)g >= 256)
        scr_flash.g = 255;
    if ((sint32)b >= 256)
        scr_flash.b = 255;
    return 255;
}

static void flashes_decay_scr_tint(void)
{
    uint32 r, g, b;
    r = scr_flash.r - 5;
    g = scr_flash.g - 5;
    b = scr_flash.b - 5;
    scr_flash.r = r;
    scr_flash.g = g;
    scr_flash.b = b;
    if ((sint32)r < 0)
        scr_flash.r = 0;
    if ((sint32)g < 0)
        scr_flash.g = 0;
    if ((sint32)b < 0)
        scr_flash.b = 0;
}

void game_draw_scr_flash(void)
{
    TILE *tile;
    DR_MODE *mode;
    uint32 b, packet_offset, width, height, page, fade_left;
    uint32 *ot;
    FUNCTION_MARKER(0x800825DC, "GAME.OVL");
    if (scr_flash.r + scr_flash.g + scr_flash.b == 0 && (sint32)scene_loading.fade <= 0)
        return;
    packet_offset = render_state.list->used;
    render_state.list->used = packet_offset + 16;
    tile = (TILE *)render_packet_at(render_state.list, packet_offset, sizeof(*tile));
    setTile(tile);
    setSemiTrans(tile, 1);
    width = video_view.width;
    height = video_view.height;
    tile->rgbc.r = (uint8)scr_flash.r;
    tile->rgbc.g = (uint8)scr_flash.g;
    b = scr_flash.b;
    tile->p[0].x = 0;
    tile->p[0].y = 0;
    tile->w = (sint16)width;
    tile->h = (sint16)height;
    tile->rgbc.b = (uint8)b;
    flashes_decay_scr_tint();
    ot = hd_active() ? NULL : render_state.active->ot;
    render_enqueue(ot, tile, LAYER_TEXT);
    if ((sint32)scene_loading.fade <= 0)
        return;
    packet_offset = render_state.list->used;
    page = GetTPage(0, 2, 0, 0);
    mode = (DR_MODE *)render_packet_at(render_state.list, packet_offset, sizeof(*mode));
    SetDrawMode(mode, 1, 1, (uint16)page, NULL);
    ot = hd_active() ? NULL : render_state.active->ot;
    render_enqueue(ot, mode, LAYER_TEXT);
    fade_left = scene_loading.fade - 10;
    render_state.list->used = packet_offset + 12;
    scene_loading.fade = fade_left;
    if ((sint32)fade_left < 0)
        scene_loading.fade = 0;
    flashes_decay_scr_tint();
}

static uint32 game_pack_pal_color(sint32 r, sint32 g, sint32 b)
{
    uint32 packed_color;
    FUNCTION_MARKER(0x800B5E30, "GAME.OVL");
    packed_color = r >> 3;
    packed_color += ((uint32)(g >> 3) << 5) + 0xFFFF8000;
    packed_color += (uint32)(b >> 3) << 10;
    return packed_color & 0xFFFF;
}

static sint32 game_upload_pal_row(uint32 x, uint32 y, const uint16 *pix)
{
    PSX_RECT rect;
    FUNCTION_MARKER(0x800B5E5C, "GAME.OVL");
    rect.x = (sint16)x;
    rect.y = (sint16)y;
    rect.w = 16;
    rect.h = 1;
    LoadImagePSX(&rect, (uint32 *)pix);
    return DrawSync(0);
}

void game_init_hud_models_and_pals(void)
{
    char bundle_name[32], model_name[32];
    uint16 pal[16];
    HUD_MODELS *hud = &game_model_load.hud;
    uint32 weapon_type, bundle_start, model_idx, panel_idx, clut_idx, pal_idx, pair_idx, has_weapon, clut_x, row, pal_slot;
    sint32 weapon_end, weapon_slot, clear_idx, width, height, gray;
    FUNCTION_MARKER(0x800B5EA0, "GAME.OVL");
    width = video_view.width;
    height = video_view.height;
    game_flight.targeting.hud_frames = 0;
    width >>= 1;
    height >>= 1;
    game_flight.targeting.center_x = width;
    game_flight.targeting.center_y = height;
    for (weapon_type = 1; weapon_type < 17; ++weapon_type)
    {
        hud->weapon_icons[weapon_type - 1] = NULL;
        if (weapon_type == 7)
            continue;
        weapon_end = player_weapons.secondary.first_slot + player_weapons.secondary.count;
        has_weapon = 0;
        for (weapon_slot = 0; weapon_slot < weapon_end; ++weapon_slot)
        {
            if (player_weapons.slots[(uint32)weapon_slot].type == weapon_type)
                has_weapon = 1;
        }
        if (has_weapon == 0)
            continue;
        sprintf(bundle_name, "W_%d_HD.BND", (int)weapon_type);
        game_model_load.sel_count = 1;
        bundle_start = model_load_game_bundle(bundle_name);
        game_model_load.first_model = bundle_start;
        cfg_bind_model(bundle_name, bundle_start);
        sprintf(model_name, "W_%d_HD", (int)weapon_type);
        model_idx = cfg_find_model(model_name);
        XASSERT(model_idx < MODEL_CAPACITY);
        MODEL_RECORD *model_rec = &model_table.recs[model_idx];
        MODEL_GEOMETRY model = mesh_import_prims(model_rec);
        hud->weapon_icons[weapon_type - 1] = &model_rec->mesh;
        model_free_tmd(&model_rec->mesh);
        model_rec->mesh = model;
        model_rec->imported = 1;
    }
    if (!campaign_progress.credits_active)
    {
        MODEL_GEOMETRY *panels[2] = {hud->player_panel, hud->target_panel};
        for (panel_idx = 0; panel_idx < 2; ++panel_idx)
        {
            MODEL_GEOMETRY *panel = panels[panel_idx];
            XASSERT(panel && panel->face_count > 76);
            panel->faces[68].color = 0xFF808080;
            panel->faces[71].color = 0xFF808080;
            panel->faces[63].color = 0xFF808080;
            panel->faces[76].color = 0xFF808080;
            panel->faces[67].color = 0xFF808080;
        }
    }
    for (clut_idx = 0; clut_idx < 16; ++clut_idx)
    {
        clut_x = (0x200 + clut_idx * 16) >> 4 & 0x3F;
        hud->meter_clut[clut_idx] = (uint16)(clut_x | 0x7E80);
        hud->weapon_clut[clut_idx] = (uint16)(clut_x | 0x7EC0);
    }
    for (row = 0; row < 15; ++row)
    {
        for (clear_idx = 14; clear_idx >= 0; --clear_idx)
        {
            pal[clear_idx] = 0x8000;
        }
        pal[15] = (uint16)game_pack_pal_color(20, 20, 20);
        for (pal_idx = 1; pal_idx <= row; ++pal_idx)
        {
            pal[pal_idx] = (uint16)game_pack_pal_color((15 - pal_idx) * 10 + 100, 100 + pal_idx * 10, 100 + pal_idx * 10);
        }
        game_upload_pal_row(0x200 + row * 16, 0x1FA, pal);
    }
    for (row = 0; row < 7; ++row)
    {
        for (clear_idx = 15; clear_idx >= 0; --clear_idx)
        {
            pal[clear_idx] = 0x8000;
        }
        for (pair_idx = 0; pair_idx < row; ++pair_idx)
        {
            pal_slot = (5 - pair_idx) * 2 + 1;
            pal[pal_slot] = (uint16)game_pack_pal_color(255, 255, 0);
            pal[pal_slot + 1] = (uint16)game_pack_pal_color(255, 0, 0);
        }
        game_upload_pal_row(0x200 + row * 16, 0x1FB, pal);
    }
    for (clear_idx = 15; clear_idx >= 0; --clear_idx)
    {
        pal[clear_idx] = 0x8000;
    }
    for (pal_idx = 1; pal_idx < 8; ++pal_idx)
    {
        gray = (7 - pal_idx) * 255 / 7;
        pal[pal_idx] = (uint16)game_pack_pal_color(gray, gray, gray);
    }
    for (pal_idx = 0; pal_idx < 8; ++pal_idx)
    {
        gray = (7 - pal_idx) * 255 / 7;
        pal[pal_idx + 8] = (uint16)game_pack_pal_color(gray, gray, gray);
    }
    game_upload_pal_row(0x2E0, 0x1FB, pal);
    for (clear_idx = 15; clear_idx >= 0; --clear_idx)
    {
        pal[clear_idx] = 0x8000;
    }
    for (pal_idx = 0; pal_idx < 8; ++pal_idx)
    {
        gray = (7 - pal_idx) * 255 / 7;
        pal[pal_idx + 8] = (uint16)game_pack_pal_color(gray, gray, gray);
    }
    game_upload_pal_row(0x2F0, 0x1FB, pal);
}

void game_begin_warpgate_mesh(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x80083B38, "GAME.OVL");
    object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->on_death = (OBJECT_CALLBACK){NULL, object_finish_action, NULL};
    object->remove = (OBJECT_CALLBACK){object_release, NULL, NULL};
    object->kind = 0x29B;
    object->hull = 0x29B;
    sky_init_radial_mesh(0x12C, 0x64, 0x400);
    sky_mesh.warphole_ticks = 0xF;
    radial_mesh_active = 1;
}
