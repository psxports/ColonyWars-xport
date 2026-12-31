#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

enum
{
    PARTICLE_CAPACITY = 450
};

typedef struct PARTICLE
{
    sint8 type, has_prev_scr;
    LOCAL_VECTOR vel;
    WORLD_VECTOR pos;
    uint32 prev_scr_xy, lifetime;
} PARTICLE;

typedef struct OBJECT_SPARK
{
    GAME_OBJECT *object;
    WORLD_VECTOR offset, vel;
    uint32 size, color, timer;
} OBJECT_SPARK;

typedef struct WORLD_SPARK
{
    GAME_OBJECT *object;
    VECTOR offset;
    uint32 color, size;
} WORLD_SPARK;

typedef struct CAMERA_PARTICLE
{
    uint32 x, y, z;
    uint32 life, decay, size;
    uint32 r, g, b;
    uint32 vx, vy, vz;
} CAMERA_PARTICLE;

typedef struct BLOB_TEXTURE
{
    UV corners[4];
    sint16 page_x, page_y, pal_x, pal_y;
    uint16 clut, page;
} BLOB_TEXTURE;

typedef struct TRAIL_POINT
{
    uint32 x, y, z;
    uint32 active, brightness;
} TRAIL_POINT;

typedef struct OBJECT_TRAIL
{
    TRAIL_POINT points[10];
    uint32 type, write_idx;
    GAME_OBJECT *owner;
    uint32 brightness, phase;
} OBJECT_TRAIL;

static OBJECT_TRAIL trails[20];
static uint32 trail_frames;

static BLOB_TEXTURE blob_tex;
static CAMERA_PARTICLE camera_particles[128];
static uint32 next_camera_particle;

static OBJECT_SPARK object_sparks[64];
static WORLD_SPARK attached_sparks[16];
static uint32 next_spark, next_attached_spark;

static PARTICLE particle_pool[PARTICLE_CAPACITY];
static PARTICLE *particles;
static uint32 next_particle;

static PARTICLE *particles_get_pool(void)
{
    FUNCTION_MARKER(0x800AF6DC, "GAME.OVL");
    return particle_pool;
}

void particles_reset(void)
{
    trail_frames = 0;
    memset(trails, 0, sizeof(trails));
    next_camera_particle = 0;
    memset(camera_particles, 0, sizeof(camera_particles));
    memset(&blob_tex, 0, sizeof(blob_tex));
    next_spark = 0;
    next_attached_spark = 0;
    memset(object_sparks, 0, sizeof(object_sparks));
    memset(attached_sparks, 0, sizeof(attached_sparks));
    next_particle = 0;
    particles = NULL;
    memset(particle_pool, 0, sizeof(particle_pool));
}

void particles_clear(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x800AFEA0, "GAME.OVL");
    for (slot = 0; slot < PARTICLE_CAPACITY; ++slot)
    {
        PARTICLE *particle = &particles[slot];
        particle->type = 0;
        particle->has_prev_scr = 0;
        particle->pos.x = 0;
        particle->pos.y = 0;
        particle->pos.z = 0;
        particle->vel.x = 0;
        particle->vel.y = 0;
        particle->vel.z = 0;
        particle->lifetime = 0;
    }
}

void particles_init(void)
{
    FUNCTION_MARKER(0x800AF6EC, "GAME.OVL");
    particles = particles_get_pool();
    particles_clear();
#ifndef NDEBUG
    printf("\ninit particle table done\n");
#endif
}

static void particles_emit_with_vel(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz, uint32 shift, uint32 jitter_mask, uint32 jitter_bias)
{
    PARTICLE *particle;
    uint32 slot, seed, next_seed, axis_vel;
    if ((sint32)count <= 0)
        return;
    do
    {
        --count;
        slot = next_particle;
        seed = random_streams.scene_seed;
        particle = &particles[slot];
        next_seed = game_effect_next_seed(seed);
        axis_vel = ((sint32)vx >> shift) + (next_seed & jitter_mask) - jitter_bias;
        random_streams.scene_seed = next_seed;
        seed = game_effect_next_seed(next_seed);
        particle->vel.x = (sint16)(uint16)axis_vel;
        axis_vel = ((sint32)vy >> shift) + (seed & jitter_mask) - jitter_bias;
        ++slot;
        random_streams.scene_seed = seed;
        next_seed = game_effect_next_seed(seed);
        particle->vel.y = (sint16)(uint16)axis_vel;
        axis_vel = ((sint32)vz >> shift) + (next_seed & jitter_mask) - jitter_bias;
        random_streams.scene_seed = next_seed;
        seed = game_effect_next_seed(next_seed);
        particle->vel.z = (sint16)(uint16)axis_vel;
        random_streams.scene_seed = seed;
        slot = (sint32)slot % PARTICLE_CAPACITY;
        next_particle = slot;
        particle->type = 2;
        particle->pos.x = x;
        particle->pos.y = y;
        particle->pos.z = z;
        particle->lifetime = seed & 63;
        particle->has_prev_scr = 0;
    } while ((sint32)count > 0);
}

void game_emit_wide_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz)
{
    FUNCTION_MARKER(0x800AFD4C, "GAME.OVL");
    particles_emit_with_vel(count, x, y, z, vx, vy, vz, 6, 511, 256);
}

void game_emit_narrow_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz)
{
    FUNCTION_MARKER(0x800AF964, "GAME.OVL");
    particles_emit_with_vel(count, x, y, z, vx, vy, vz, 6, 127, 64);
}

void game_emit_reflected_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz)
{
    FUNCTION_MARKER(0x800AFAB8, "GAME.OVL");
    particles_emit_with_vel(count, x, y, z, vx, vy, vz, 4, 127, 64);
}

void game_emit_drifting_particles(sint32 count, uint32 x, uint32 y, uint32 z)
{
    PARTICLE *particle;
    uint32 slot, seed, seed_x, seed_y, seed_z, next_slot;
    FUNCTION_MARKER(0x800AF848, "GAME.OVL");
    while (count > 0)
    {
        --count;
        slot = next_particle;
        seed = random_streams.scene_seed;
        particle = &particles[slot];
        seed_x = game_effect_next_seed(seed);
        next_slot = slot + 1;
        random_streams.scene_seed = seed_x;
        seed_y = game_effect_next_seed(seed_x);
        particle->vel.x = (sint16)(uint16)((seed_x & 127) - 64);
        seed_z = game_effect_next_seed(seed_y);
        random_streams.scene_seed = seed_y;
        particle->vel.y = (sint16)(uint16)((seed_y & 127) - 64);
        random_streams.scene_seed = seed_z;
        next_slot = (sint32)next_slot % PARTICLE_CAPACITY;
        next_particle = next_slot;
        particle->type = 3;
        particle->pos.x = x;
        particle->pos.y = y;
        particle->pos.z = z;
        particle->vel.z = (sint16)(uint16)((seed_z & 127) - 64);
        particle->lifetime = 64;
        particle->has_prev_scr = 0;
    }
}

void game_emit_slow_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz)
{
    PARTICLE *particle;
    uint32 slot, next_slot;
    uint32 seed, seed_x, seed_y, seed_z, vel_x;
    FUNCTION_MARKER(0x800AFC0C, "GAME.OVL");
    if ((sint32)count <= 0)
        return;
    do
    {
        --count;
        slot = next_particle;
        seed = random_streams.scene_seed;
        particle = &particles[slot];
        seed_x = game_effect_next_seed(seed);
        vel_x = (seed_x & 31) + ((uint32)((sint32)vx >> 5) - 16);
        next_slot = slot + 1;
        seed_y = game_effect_next_seed(seed_x);
        random_streams.scene_seed = seed_x;
        particle->vel.x = (sint16)(uint16)vel_x;
        particle->vel.y = (sint16)(uint16)((seed_y & 31) + ((uint32)((sint32)vy >> 5) - 16));
        seed_z = game_effect_next_seed(seed_y);
        random_streams.scene_seed = seed_y;
        random_streams.scene_seed = seed_z;
        particle->vel.z = (sint16)(uint16)((seed_z & 31) + ((uint32)((sint32)vz >> 5) - 16));
        particle->pos.x = x;
        particle->pos.y = y;
        particle->pos.z = z;
        next_particle = next_slot - ((uint32)((sint32)next_slot / PARTICLE_CAPACITY)) * PARTICLE_CAPACITY;
        particle->type = 2;
        particle->lifetime = 32;
        particle->has_prev_scr = 0;
    } while ((sint32)count > 0);
}

void game_emit_point_sparks(uint32 count, uint32 x, uint32 y, uint32 z)
{
    PARTICLE *particle;
    uint32 slot, seed, next_slot;
    FUNCTION_MARKER(0x800AF72C, "GAME.OVL");
    if ((sint32)count <= 0)
        return;
    do
    {
        --count;
        slot = next_particle;
        seed = random_streams.scene_seed;
        particle = &particles[slot];
        seed = game_effect_next_seed(seed);
        next_slot = slot + 1;
        random_streams.scene_seed = seed;
        particle->vel.x = (sint16)(uint16)((seed & 127) - 64);
        seed = game_effect_next_seed(seed);
        random_streams.scene_seed = seed;
        particle->vel.y = (sint16)(uint16)((seed & 127) - 64);
        seed = game_effect_next_seed(seed);
        random_streams.scene_seed = seed;
        next_slot = (sint32)next_slot % PARTICLE_CAPACITY;
        next_particle = next_slot;
        particle->type = 1;
        particle->pos.x = x;
        particle->pos.y = y;
        particle->pos.z = z;
        particle->vel.z = (sint16)(uint16)((seed & 127) - 64);
        particle->lifetime = 64;
        particle->has_prev_scr = 0;
    } while ((sint32)count > 0);
}

static void particles_draw_lines(PARTICLE *particle, OBJECT_MOTION *camera, uint32 frozen)
{
    SVECTOR vertex;
    sint32 type, has_prev_scr, scr_xy, flags;
    sint64 pos_sum, life_left, fade_left, brightness_excess, camera_delta, packet_end;
    uint32 pos[3], vel[3], relative[3], particle_idx, axis, lifetime, fade_ticks, brightness;
    uint32 packet_offset, prev_scr_xy, depth, bucket;
    LINE_G2 *line;
    FUNCTION_MARKER(0x800CB68C, "GAME.OVL");
    packet_offset = render_state.list->used;
    static HD_POINT previous[PARTICLE_CAPACITY];
    /* the original draw pass skips the last slot */
    for (particle_idx = 0; particle_idx < 449; ++particle_idx)
    {
        type = particle->type;
        if (type == 0)
            goto next_particle_slot;
        for (axis = 0; axis < 3; ++axis)
        {
            vel[axis] = particle->vel.coords[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            pos[axis] = particle->pos.coords[axis];
        }
        lifetime = particle->lifetime;
        if ((sint32)frozen <= 0)
        {
            for (axis = 0; axis < 3; ++axis)
            {
                pos_sum = (sint64)(sint32)pos[axis] + (sint32)vel[axis];
                if (pos_sum < -2147483647LL - 1 || pos_sum > 2147483647LL)
                    xport_mips_overflow_exception(0x800CB70C + axis * 4);
                pos[axis] = (uint32)pos_sum;
            }
            for (axis = 0; axis < 3; ++axis)
            {
                particle->pos.coords[axis] = pos[axis];
            }
            life_left = (sint64)(sint32)lifetime - 1;
            if (life_left < -2147483647LL - 1 || life_left > 2147483647LL)
                xport_mips_overflow_exception(0x800CB724);
            lifetime = (uint32)life_left;
            particle->lifetime = lifetime;
            if ((sint32)lifetime <= 0)
                goto clear_particle;
        }
        fade_left = (sint64)(sint32)lifetime - 1;
        if (fade_left < -2147483647LL - 1 || fade_left > 2147483647LL)
            xport_mips_overflow_exception(0x800CB73C);
        fade_ticks = (uint32)fade_left;
        brightness = fade_ticks << 2;
        if ((sint32)fade_ticks > 0)
        {
            brightness_excess = (sint64)(sint32)brightness - 255;
            if (brightness_excess < -2147483647LL - 1 || brightness_excess > 2147483647LL)
                xport_mips_overflow_exception(0x800CB748);
        }
        if ((sint32)fade_ticks <= 0 || brightness_excess > 0)
        {
            brightness = type == 1 ? 0 : 255;
        }
        line = render_packet_at(render_state.list, packet_offset, sizeof(*line));
        if (type == 1)
        {
            line->p[0].rgbc.b = (uint8)brightness;
            brightness >>= 1;
            line->p[0].rgbc.g = (uint8)brightness;
            line->p[0].rgbc.r = (uint8)brightness;
            line->p[1].rgbc.b = (uint8)brightness;
            brightness >>= 1;
            line->p[1].rgbc.g = (uint8)brightness;
            line->p[1].rgbc.r = (uint8)brightness;
        }
        else if (type == 2)
        {
            line->p[0].rgbc.r = (uint8)brightness;
            line->p[0].rgbc.g = (uint8)brightness;
            line->p[0].rgbc.b = 0;
            line->p[1].rgbc.r = (uint8)brightness;
            line->p[1].rgbc.g = 0;
            line->p[1].rgbc.b = 0;
        }
        else if (type == 3)
        {
            brightness >>= 1;
            line->p[0].rgbc.b = (uint8)brightness;
            brightness >>= 1;
            line->p[0].rgbc.g = (uint8)brightness;
            line->p[0].rgbc.r = (uint8)brightness;
            line->p[1].rgbc.b = (uint8)brightness;
            brightness >>= 1;
            line->p[1].rgbc.g = (uint8)brightness;
            line->p[1].rgbc.r = (uint8)brightness;
        }
        setLineG2(line);
        line->p[0].rgbc.code |= 2;
        for (axis = 0; axis < 3; ++axis)
        {
            camera_delta = (sint64)(sint32)pos[axis] - (sint32)camera->coords[axis];
            if (camera_delta < -2147483647LL - 1 || camera_delta > 2147483647LL)
                xport_mips_overflow_exception(0x800CB810 + axis * 12);
            relative[axis] = (sint32)(uint32)camera_delta >> 4;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            if ((sint32)relative[axis] < -32768 || (sint32)relative[axis] > 32767)
                goto clear_particle;
        }
        vertex.vx = (sint16)relative[0];
        vertex.vy = (sint16)relative[1];
        vertex.vz = (sint16)relative[2];
        depth = gte_project_full_depth(&vertex, &scr_xy, &flags);
        prev_scr_xy = particle->prev_scr_xy;
        line->p[1].xy.xy = prev_scr_xy;
        line->p[0].xy.xy = scr_xy;
        particle->prev_scr_xy = scr_xy;
        HD_POINT old = previous[particle_idx];
        if (hd_active())
            previous[particle_idx] = hd_project_xyz((float)(sint32)(pos[0] - camera->coords[0]), (float)(sint32)(pos[1] - camera->coords[1]), (float)(sint32)(pos[2] - camera->coords[2]));
        else
            previous[particle_idx] = (HD_POINT){0};
        if ((flags & 0x80460000) != 0)
            goto clear_particle;
        has_prev_scr = particle->has_prev_scr;
        particle->has_prev_scr = 1;
        if (has_prev_scr == 0)
            goto next_particle_slot;
        depth <<= 4;
        if (depth < 0x4000)
        {
            bucket = (depth >> 6) + 64;
        }
        else
        {
            bucket = (depth >> 11) + 320;
        }
        render_effect(hd_active() ? NULL : render_bucket(bucket), line, (sint32)depth);
        if (hd_active())
        {
            HD_POINT p = previous[particle_idx];
            hd_polygon(LAYER_EFFECT, p, old.z > 0 ? old : p, p, p);
        }
        packet_end = (sint64)(sint32)packet_offset + 20;
        if (packet_end < -2147483647LL - 1 || packet_end > 2147483647LL)
            xport_mips_overflow_exception(0x800CB998);
        packet_offset = (uint32)packet_end;
        render_state.list->used = packet_offset;
        goto next_particle_slot;
    clear_particle:
        particle->type = 0;
        particle->has_prev_scr = 0;
    next_particle_slot:
        ++particle;
    }
}

void game_draw_scene_particles(void)
{
    FUNCTION_MARKER(0x800AFF30, "GAME.OVL");
    if (game_flight.sequence.control_mode != 0)
        return;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    particles_draw_lines(particles, camera_state.active, 0);
}

void game_init_blob_effect_res(void)
{
    uint32 reservation, size, pal_idx, particle_idx, spark_count, component, u, v, right_u, bottom_v, tex_x, tex_y;
    TEX_INFO info;
    PSX_RECT pal_rect;
    uint16 pal[16];
    FUNCTION_MARKER(0x800C6BD8, "GAME.OVL");
    size = disc_file_size("BLOB.TIM");
    reservation = heap_alloc_back(size);
    uint8 *bytes = malloc(size);
    if (!bytes || res_load_into("BLOB.TIM", bytes, size) != size)
        abort();
    if (!tex_read_info(bytes, size, &info))
        abort();
    tex_place(&info, 1);
    tex_upload(&info, 1);
    tex_x = info.img_rect.x;
    tex_y = info.img_rect.y;
    blob_tex.page_x = (sint16)tex_x;
    blob_tex.page_y = (sint16)tex_y;
    u = (tex_x & 63) << 2;
    right_u = u + ((uint32)(uint16)info.img_rect.w << 2) - 1;
    v = tex_y & 255;
    bottom_v = v + (uint16)info.img_rect.h - 1;
    tex_place(&info, 0);
    tex_upload(&info, 0);
    blob_tex.pal_x = info.clut.x;
    blob_tex.pal_y = info.clut.y;
    tex_place(&info, 0);
    tex_upload(&info, 0);
    for (pal_idx = 0; pal_idx < 16; ++pal_idx)
    {
        component = (pal_idx * pal_idx) >> 4;
        pal[pal_idx] = (uint16)(component + (component << 5) + (component << 10) | 0xFFFF8000);
    }
    pal_rect.w = 16;
    pal[15] = 0;
    pal_rect.h = 1;
    pal_rect.x = info.clut.x;
    pal_rect.y = info.clut.y;
    LoadImagePSX(&pal_rect, (uint32 *)pal);
    DrawSync(0);
    free(bytes);
    heap_free(reservation);
    for (particle_idx = 0; particle_idx < 128; ++particle_idx)
    {
        camera_particles[particle_idx].life = 0;
        camera_particles[particle_idx].decay = 0;
    }
    for (spark_count = 16; spark_count > 0; --spark_count)
    {
        attached_sparks[spark_count - 1].color = 0;
    }
    blob_tex.corners[0].u = blob_tex.corners[2].u = (uint8)u;
    blob_tex.corners[1].u = blob_tex.corners[3].u = (uint8)right_u;
    blob_tex.corners[0].v = blob_tex.corners[1].v = (uint8)v;
    blob_tex.corners[2].v = blob_tex.corners[3].v = (uint8)bottom_v;
    blob_tex.clut = (uint16)(((uint32)(sint32)blob_tex.pal_y) << 6 | ((uint32)((sint32)((uint32)(sint32)blob_tex.pal_x) >> 4)) & 63);
    blob_tex.page = GetTPage(0, 1, tex_x, tex_y);
}

void game_emit_object_spark(GAME_OBJECT *object, const VECTOR *offset, uint32 size, uint32 color)
{
    uint32 seed_x, seed_y, seed_z, dx, dy, dz, vel_bias;
    OBJECT_SPARK *spark;
    sint32 divisor;
    FUNCTION_MARKER(0x800C77E0, "GAME.OVL");
    divisor = size << 3;
    seed_x = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
    if (divisor == 0)
        xport_mips_break(7);
    dx = (sint32)(seed_x & 0x7FFF) % divisor;
    seed_y = (sint32)seed_x >> 1 ^ seed_x << 3;
    dy = (sint32)(seed_y & 0x7FFF) % divisor;
    seed_z = (sint32)seed_y >> 1 ^ seed_y << 3;
    dz = (sint32)(seed_z & 0x7FFF) % divisor;
    spark = &object_sparks[next_spark];
    spark->object = object;
    spark->size = size;
    spark->color = color;
    spark->timer = 0;
    spark->offset.x = offset->vx;
    vel_bias = size << 2;
    random_streams.scene_seed = seed_x;
    random_streams.scene_seed = seed_y;
    random_streams.scene_seed = seed_z;
    spark->offset.y = offset->vy;
    spark->offset.z = offset->vz;
    spark->vel.x = dx - vel_bias;
    spark->vel.y = dy - vel_bias;
    spark->vel.z = dz - vel_bias;
    next_spark = (next_spark + 1) % 64;
}

uint32 game_attach_world_spark(GAME_OBJECT *object, const VECTOR *pos, uint32 color, uint32 size)
{
    VECTOR relative, local_offset;
    uint32 slot;
    FUNCTION_MARKER(0x800C76B4, "GAME.OVL");
    relative.vx = pos->vx - object->motion.coords[0];
    relative.vy = pos->vy - object->motion.coords[1];
    relative.vz = pos->vz - object->motion.coords[2];
    matrix_apply_transposed(&object->rot, &relative, &local_offset);
    slot = next_attached_spark;
    attached_sparks[slot].object = object;
    attached_sparks[slot].color = color;
    attached_sparks[slot].size = size;
    attached_sparks[slot].offset.vx = local_offset.vx;
    attached_sparks[slot].offset.vy = local_offset.vy;
    attached_sparks[slot].offset.vz = local_offset.vz;
    next_attached_spark = (slot + 1) % 16;
    return next_attached_spark;
}

sint32 game_expire_attached_effects(GAME_OBJECT *owner)
{
    uint32 slot;
    FUNCTION_MARKER(0x800C79BC, "GAME.OVL");
    for (slot = 0; slot < 16; ++slot)
    {
        if ((sint32)attached_sparks[slot].color > 0 && attached_sparks[slot].object == owner)
            attached_sparks[slot].color = 0;
    }
    return 0;
}

static void game_update_attached_sparks(void)
{
    VECTOR emission_pos, vel;
    GAME_OBJECT *object;
    uint32 slot, len_sq, numerator, seed_x, seed_y, seed_z;
    sint32 len;
    FUNCTION_MARKER(0x800C7A18, "GAME.OVL");
    for (slot = 0; slot < 16; ++slot)
    {
        if ((sint32)attached_sparks[slot].color <= 0)
            continue;
        object = attached_sparks[slot].object;
        ApplyMatrixLV(&object->rot, &attached_sparks[slot].offset, &emission_pos);
        len_sq = emission_pos.vx * (uint32)emission_pos.vx;
        len_sq += emission_pos.vy * (uint32)emission_pos.vy;
        len_sq += emission_pos.vz * (uint32)emission_pos.vz;
        len = SquareRoot0((sint32)len_sq);
        if (len == 0)
            len = 1;
        numerator = (uint32)emission_pos.vx << 7;
        if (len == -1 && numerator == 0x80000000)
            xport_mips_break(0x5D);
        vel.vx = (uint32)((sint64)(sint32)numerator / len);
        numerator = (uint32)emission_pos.vy << 7;
        if (len == -1 && numerator == 0x80000000)
            xport_mips_break(0x5D);
        vel.vy = (uint32)((sint64)(sint32)numerator / len);
        numerator = (uint32)emission_pos.vz << 7;
        if (len == -1 && numerator == 0x80000000)
            xport_mips_break(0x5D);
        vel.vz = (uint32)((sint64)(sint32)numerator / len);
        seed_x = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        vel.vx = vel.vx - 32u + (seed_x & 63);
        seed_y = (sint32)seed_x >> 1 ^ seed_x << 3;
        vel.vy = vel.vy - 32u + (seed_y & 63);
        seed_z = (sint32)seed_y >> 1 ^ seed_y << 3;
        vel.vz = vel.vz - 32u + (seed_z & 63);
        random_streams.scene_seed = seed_x;
        emission_pos.vx += object->motion.coords[0];
        random_streams.scene_seed = seed_y;
        random_streams.scene_seed = seed_z;
        emission_pos.vy += object->motion.coords[1];
        emission_pos.vz += object->motion.coords[2];
        game_emit_camera_particle(&emission_pos, &vel, 0x104080, 600);
        game_emit_narrow_particles(3, emission_pos.vx, emission_pos.vy, emission_pos.vz, vel.vx, vel.vy, vel.vz);
    }
}

static void game_update_object_spark_slots(void)
{
    VECTOR relative, pos;
    GAME_OBJECT *object, *player;
    uint32 slot, x, y, z, scale_shift, color, timer, size;
    FUNCTION_MARKER(0x800C7C98, "GAME.OVL");
    for (slot = 0; slot < 64; ++slot)
    {
        OBJECT_SPARK *spark = &object_sparks[slot];
        if ((sint32)spark->size <= 0)
            continue;
        x = spark->offset.coords[0] + spark->vel.coords[0];
        y = spark->offset.coords[1] + spark->vel.coords[1];
        z = spark->offset.coords[2] + spark->vel.coords[2];
        object = spark->object;
        scale_shift = object->render.scale_shift;
        if ((sint32)scale_shift > 0)
        {
            x <<= scale_shift & 31;
            y <<= scale_shift & 31;
            z <<= scale_shift & 31;
        }
        relative.vx = x;
        relative.vy = y;
        relative.vz = z;
        spark->vel.coords[0] -= spark->vel.x >> 2;
        spark->vel.coords[1] -= spark->vel.y >> 2;
        spark->vel.coords[2] -= spark->vel.z >> 2;
        color = spark->color;
        color = ((uint32)((sint32)((color & 255) * spark->timer) >> 8)) + ((uint32)((sint32)((color >> 8 & 255) * spark->timer) >> 8) << 8) + ((uint32)((sint32)((color >> 16 & 255) * spark->timer) >> 8) << 16);
        player = object_pool.player ? object_pool.player : NULL;
        if (object == player)
            matrix_apply_transposed(&object->rot, &relative, &pos);
        else
            ApplyMatrixLV(&object->rot, &relative, &pos);
        pos.vx += object->motion.coords[0];
        pos.vy += object->motion.coords[1];
        pos.vz += object->motion.coords[2];
        SetRotMatrix(&camera_state.render);
        SetTransMatrix(&camera_state.render);
        size = spark->size;
        if (object != player)
            size <<= 2;
        game_emit_radial_effect(pos.vx, pos.vy, pos.vz, size, color);
        timer = spark->timer + 20;
        spark->timer = timer;
        if ((sint32)timer >= 256)
            spark->size = 0;
    }
}

static uint32 particles_emit_camera_slot(const VECTOR *pos, const VECTOR *vel, uint32 color, uint32 size, uint32 decay, uint32 seed)
{
    uint32 vx;
    CAMERA_PARTICLE *particle = &camera_particles[next_camera_particle];
    particle->life = 200;
    particle->r = color & 255;
    particle->g = color >> 8 & 255;
    particle->b = color >> 16 & 255;
    particle->size = size;
    particle->x = pos->vx;
    particle->y = pos->vy;
    particle->z = pos->vz;
    vx = vel->vx;
    random_streams.scene_seed = seed;
    particle->vx = vx;
    particle->vy = vel->vy;
    particle->vz = vel->vz;
    particle->decay = decay;
    next_camera_particle = (next_camera_particle + 1) % 128;
    return next_camera_particle;
}

uint32 game_emit_vector_effect(const VECTOR *pos, VECTOR *vel, uint32 color, uint32 size)
{
    FUNCTION_MARKER(0x800C734C, "GAME.OVL");
    uint32 seed;
    sint32 divisor;
    seed = random_streams.scene_seed;
    divisor = (sint32)size >> 1;
    seed = (sint32)seed >> 1 ^ seed << 3;
    if (divisor == 0)
        xport_mips_break(7);
    return particles_emit_camera_slot(pos, vel, color, size + (sint32)(seed & 32767) % divisor, 20, seed);
}

void game_emit_camera_particle(const VECTOR *pos, const VECTOR *vel, uint32 color, uint32 size)
{
    uint32 seed;
    sint32 divisor;
    FUNCTION_MARKER(0x800C74E8, "GAME.OVL");
    divisor = (sint32)size >> 1;
    seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
    if (divisor == 0)
        xport_mips_break(7);
    particles_emit_camera_slot(pos, vel, color, size + (sint32)(seed & 0x7FFF) % divisor, 10, seed);
}

static uint32 game_particle_add_checked(uint32 lhs, uint32 rhs, uint32 pc)
{
    uint32 result = lhs + rhs;
    if ((~(lhs ^ rhs) & (lhs ^ result) & 0x80000000) != 0)
        xport_mips_overflow_exception(pc);
    return result;
}

static uint32 game_particle_sub_checked(uint32 lhs, uint32 rhs, uint32 pc)
{
    uint32 result = lhs - rhs;
    if (((lhs ^ rhs) & (lhs ^ result) & 0x80000000) != 0)
        xport_mips_overflow_exception(pc);
    return result;
}

void game_emit_radial_effect(uint32 x, uint32 y, uint32 z, uint32 size, uint32 color)
{
    const uint32 *camera_coords;
    SVECTOR vertex;
    sint32 scr_xy, proj, flags, divisor, half_width, half_height;
    uint32 dx, dy, dz, shifts, depth, packet_offset, numerator;
    uint32 scr_x, scr_y, left, right, top, bottom;
    POLY_FT4 *poly;
    FUNCTION_MARKER(0x800C6E9C, "GAME.OVL");
    camera_coords = (camera_state.active)->coords;
    dx = x - camera_coords[0];
    dy = y - camera_coords[1];
    dz = z - camera_coords[2];
    shifts = 0;
    for (;;)
    {
        if ((sint32)((sint32)dx < 0 ? 0 - dx : dx) < 32001 && (sint32)((sint32)dy < 0 ? 0 - dy : dy) < 32001 && (sint32)((sint32)dz < 0 ? 0 - dz : dz) < 32001)
            break;
        ++shifts;
        dx = (sint32)dx >> 1;
        dy = (sint32)dy >> 1;
        dz = (sint32)dz >> 1;
    }
    vertex.vx = (sint16)dx;
    vertex.vy = (sint16)dy;
    vertex.vz = (sint16)dz;
    depth = RotTransPers(&vertex, &scr_xy, &proj, &flags);
    depth <<= shifts + 2 & 31;
    if ((sint32)depth <= 0)
        return;
    numerator = size * 64000;
    divisor = (sint32)depth >> 1;
    if (divisor == 0)
        xport_mips_break(7);
    half_width = ((sint32)numerator / divisor) >> 9;
    depth -= 8192;
    if ((sint32)depth <= 0)
        depth = 1;
    if (half_width >= 65)
        half_width = 64;
    half_height = half_width >> 1;
    scr_x = (sint32)(sint16)scr_xy;
    packet_offset = render_state.list->used;
    scr_y = (sint32)(sint16)((uint32)scr_xy >> 16);
    left = scr_x - half_width;
    right = scr_x + half_width;
    top = scr_y - half_height;
    bottom = scr_y + half_height;
    poly = (POLY_FT4 *)render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    poly->rgbc.rgbc = color;
    SetPolyFT4(poly);
    SetSemiTrans(poly, 1);
    poly->p[0].uv = blob_tex.corners[0];
    poly->p[1].uv = blob_tex.corners[1];
    poly->p[2].uv = blob_tex.corners[2];
    poly->p[3].uv = blob_tex.corners[3];
    poly->p[0].xy.x = poly->p[2].xy.x = (sint16)left;
    poly->p[1].xy.x = poly->p[3].xy.x = (sint16)right;
    poly->p[0].xy.y = poly->p[1].xy.y = (sint16)top;
    poly->p[2].xy.y = poly->p[3].xy.y = (sint16)bottom;
    poly->p[1].attr = GetTPage(0, 1, blob_tex.page_x, blob_tex.page_y);
    poly->p[0].attr = GetClut(blob_tex.pal_x, blob_tex.pal_y);
    render_insert_prim((sint32)depth, poly);
    if (hd_active())
    {
        HD_POINT p = hd_project_xyz((float)(sint32)(x - camera_coords[0]), (float)(sint32)(y - camera_coords[1]), (float)(sint32)(z - camera_coords[2]));
        float r = 250.0f * size / p.z;
        if (r > 64)
            r = 64;
        hd_sprite(p, r, r * 0.5f);
    }
    render_state.list->used += 40;
}

static void game_process_camera_particle_field(const uint32 camera_coords[3])
{
    SVECTOR vertex;
    POLY_FT4 *poly;
    uint32 slot, life, x, y, z, dx, dy, dz, vy, vz, r, g, b, color;
    uint32 camera_y, camera_z, shifts, check_x, check_y, check_z, world_size, half_width, depth, divisor;
    uint32 numerator, packed_half_height, left_top, right_top, left_bottom, right_bottom, packet_offset;
    uint32 *ot_entry;
    uint32 bucket, list_used;
    sint32 scr_xy;
    FUNCTION_MARKER(0x800CBA0C, "GAME.OVL");
    for (slot = 0; slot < 128; ++slot)
    {
        CAMERA_PARTICLE *particle = &camera_particles[slot];
        life = particle->life;
        life = game_particle_sub_checked(life, particle->decay, 0x800CBA5C);
        particle->life = life;
        if ((sint32)life <= 0)
            continue;
        x = particle->x;
        y = particle->y;
        z = particle->z;
        vy = particle->vy;
        vz = particle->vz;
        x = game_particle_add_checked(x, particle->vx, 0x800CBA84);
        y = game_particle_add_checked(y, vy, 0x800CBA88);
        z = game_particle_add_checked(z, vz, 0x800CBA8C);
        particle->x = x;
        particle->y = y;
        particle->z = z;
        r = particle->r;
        g = particle->g;
        b = particle->b;
        r = (r * life) >> 8;
        g = ((g * life) >> 8) << 8;
        b = ((b * life) >> 8) << 16;
        color = game_particle_add_checked(r, g, 0x800CBAD4);
        color = game_particle_add_checked(color, b, 0x800CBAD8);
        camera_y = camera_coords[1];
        camera_z = camera_coords[2];
        dx = game_particle_sub_checked(x, camera_coords[0], 0x800CBAE8);
        dy = game_particle_sub_checked(y, camera_y, 0x800CBAEC);
        dz = game_particle_sub_checked(z, camera_z, 0x800CBAF0);
        shifts = 0;
        for (;;)
        {
            check_x = game_particle_add_checked(dx, 0xFFFFC000, 0x800CBAF8);
            check_y = game_particle_add_checked(dy, 0xFFFFC000, 0x800CBB00);
            if ((sint32)check_x > 0)
                goto particle_reduce_coords;
            check_z = game_particle_add_checked(dz, 0xFFFFC000, 0x800CBB08);
            if ((sint32)check_y > 0)
                goto particle_reduce_coords;
            check_x = game_particle_add_checked(dx, 16384, 0x800CBB10);
            if ((sint32)check_z > 0)
                goto particle_reduce_coords;
            check_y = game_particle_add_checked(dy, 16384, 0x800CBB18);
            if ((sint32)check_x < 0)
                goto particle_reduce_coords;
            check_z = game_particle_add_checked(dz, 16384, 0x800CBB20);
            if ((sint32)check_y < 0 || (sint32)check_z < 0)
                goto particle_reduce_coords;
            break;
        particle_reduce_coords:
            ++shifts;
            dx = (sint32)dx >> 1;
            dy = (sint32)dy >> 1;
            dz = (sint32)dz >> 1;
        }
        world_size = particle->size;
        vertex.vx = (sint16)dx;
        vertex.vy = (sint16)dy;
        vertex.vz = (sint16)dz;
        depth = (uint32)gte_project_full_depth(&vertex, &scr_xy, NULL) << (shifts & 31);
        if ((sint32)depth <= 0)
            continue;
        numerator = world_size * 64000;
        depth = game_particle_add_checked(depth, 2, 0x800CBB9C);
        divisor = (sint32)depth >> 1;
        if (divisor == 0)
            xport_mips_break(7);
        if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
            xport_mips_break(6);
        half_width = ((sint32)(uint32)((sint64)(sint32)numerator / (sint32)divisor)) >> 9;
        depth = game_particle_add_checked(depth, 0xFFFFE000, 0x800CBBD4);
        if ((sint32)depth <= 0)
            depth = 1;
        if ((sint32)game_particle_add_checked(half_width, 0xFFFFFFC0, 0x800CBBE4) >= 0)
            half_width = 64;
        packed_half_height = (uint32)((sint32)half_width >> 1) << 16;
        left_top = game_particle_sub_checked(scr_xy, half_width, 0x800CBC04);
        left_top = game_particle_sub_checked(left_top, packed_half_height, 0x800CBC08);
        right_top = game_particle_add_checked(scr_xy, half_width, 0x800CBC0C);
        right_top = game_particle_sub_checked(right_top, packed_half_height, 0x800CBC10);
        left_bottom = game_particle_sub_checked(scr_xy, half_width, 0x800CBC14);
        left_bottom = game_particle_add_checked(left_bottom, packed_half_height, 0x800CBC18);
        right_bottom = game_particle_add_checked(scr_xy, half_width, 0x800CBC1C);
        right_bottom = game_particle_add_checked(right_bottom, packed_half_height, 0x800CBC20);
        packet_offset = render_state.list->used;
        poly = (POLY_FT4 *)render_packet_at(render_state.list, packet_offset, sizeof(*poly));
        poly->rgbc.rgbc = color;
        setPolyFT4(poly);
        setSemiTrans(poly, 1);
        poly->p[0].xy.xy = left_top;
        poly->p[1].xy.xy = right_top;
        poly->p[2].xy.xy = left_bottom;
        poly->p[3].xy.xy = right_bottom;
        poly->p[0].uv = blob_tex.corners[0];
        poly->p[1].uv = blob_tex.corners[1];
        poly->p[2].uv = blob_tex.corners[2];
        poly->p[3].uv = blob_tex.corners[3];
        poly->p[0].attr = blob_tex.clut;
        poly->p[1].attr = blob_tex.page;
        if ((sint32)depth >= 16384)
        {
            if ((sint32)game_particle_sub_checked(depth, 0x3FFFFE, 0x800CBCA8) > 0)
                depth = 0x3FFFFE;
            bucket = game_particle_add_checked(depth >> 11, 320, 0x800CBCC0);
            ot_entry = hd_active() ? NULL : render_bucket(bucket);
        }
        else
        {
            if ((sint32)depth < 0)
                depth = 0;
            bucket = game_particle_add_checked(depth >> 6, 64, 0x800CBCE4);
            ot_entry = hd_active() ? NULL : render_bucket(bucket);
        }
        render_effect(ot_entry, poly, (sint32)depth);
        if (hd_active())
        {
            HD_POINT p = hd_project_xyz((float)(sint32)(x - camera_coords[0]), (float)(sint32)(y - camera_coords[1]), (float)(sint32)(z - camera_coords[2]));
            float r = 250.0f * world_size / p.z;
            if (r > 64)
                r = 64;
            hd_sprite(p, r, r * 0.5f);
        }
        list_used = render_state.list->used;
        list_used = game_particle_add_checked(list_used, 40, 0x800CBD34);
        render_state.list->used = list_used;
    }
}

static void game_update_camera_particles(void)
{
    FUNCTION_MARKER(0x800C7684, "GAME.OVL");
    game_process_camera_particle_field((camera_state.active)->coords);
}

void game_clear_trail_slots(void)
{
    sint32 slot;
    FUNCTION_MARKER(0x800B2710, "GAME.OVL");
    for (slot = 19; slot >= 0; --slot)
    {
        trails[slot].type = 0;
    }
}

void game_attach_object_trail(GAME_OBJECT *object, uint32 type)
{
    uint32 slot, sample;
    FUNCTION_MARKER(0x800B2738, "GAME.OVL");
    if (type == 0)
        return;
    for (slot = 0; slot < 20; ++slot)
    {
        OBJECT_TRAIL *trail = &trails[slot];
        if (trail->type != 0)
            continue;
        hd_trail_reset(slot);
        trail->type = type;
        trail->owner = object;
        trail->write_idx = 0;
        trail->phase = 0;
        trail->brightness = 0;
        for (sample = 0; sample < 10; ++sample)
        {
            trail->points[sample].active = 0;
            trail->points[sample].brightness = 0;
        }
        return;
    }
#ifndef NDEBUG
    printf("failed to attatch trail to object\n");
#endif
}

void game_detach_object_trails(GAME_OBJECT *object)
{
    uint32 slot;
    FUNCTION_MARKER(0x800B3764, "GAME.OVL");
    for (slot = 0; slot < 20; ++slot)
    {
        if (trails[slot].owner == object)
            trails[slot].type = 0;
    }
}

static uint32 game_draw_twisted_particle_trail(OBJECT_TRAIL *trail, uint32 color_shift)
{
    uint32 scr_xy[10], depth[10], clip[10], width[10];
    OBJECT_MOTION *camera;
    uint32 prev_phase, phase, reverse_phase, point_idx, next_idx;
    TRAIL_POINT *point;
    GAME_OBJECT *owner;
    POLY_G4 *poly;
    uint32 axis_distance, scaled_depth, write_idx, faded_brightness, delta_x, point_width, color, point_brightness, next_brightness, packet_offset;
    uint32 pass, style, shift, point_angle, next_angle, width_product, scr_coord;
    SVECTOR relative_pos;
    sint32 proj, proj_depth;
    FUNCTION_MARKER(0x800B2820, "GAME.OVL");
    prev_phase = trail->phase;
    trail->phase = prev_phase + 204;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    owner = trail->owner;
    game_emit_radial_effect(owner->motion.coords[0], owner->motion.coords[1], owner->motion.coords[2], 1200, 255u << (color_shift & 31));
    owner = trail->owner;
    game_emit_radial_effect(owner->motion.coords[0], owner->motion.coords[1], owner->motion.coords[2], 600, 0xFFFFFF);
    if (hd_active())
    {
        for (point_idx = 0; point_idx < 10; ++point_idx)
        {
            point = &trail->points[point_idx];
            hd_trail_point((uint32)(trail - trails), trail->write_idx, color_shift / 8, point_idx, point->x, point->y, point->z, point->brightness, prev_phase + point_idx * 204, point->active != 0);
            point->brightness = point->brightness > 28 ? point->brightness - 28 : 0;
        }
        return 0;
    }
    for (point_idx = 0; point_idx < 10; ++point_idx)
    {
        point = &trail->points[point_idx];
        camera = camera_state.active;
        delta_x = point->x - camera->coords[0];
        axis_distance = delta_x;
        if ((sint32)axis_distance < 0)
            axis_distance = 0 - axis_distance;
        if ((sint32)axis_distance > 0x1FFFF)
            goto clipped_trail_point;
        axis_distance = point->y - camera->coords[1];
        if ((sint32)axis_distance < 0)
            axis_distance = 0 - axis_distance;
        if ((sint32)axis_distance > 0x1FFFF)
            goto clipped_trail_point;
        axis_distance = point->z - camera->coords[2];
        if ((sint32)axis_distance < 0)
            axis_distance = 0 - axis_distance;
        if ((sint32)axis_distance > 0x1FFFF)
            goto clipped_trail_point;
        relative_pos.vx = (sint16)((sint32)delta_x >> 3);
        relative_pos.vy = (sint16)((sint32)(point->y - camera->coords[1]) >> 3);
        relative_pos.vz = (sint16)((sint32)(point->z - camera->coords[2]) >> 3);
        proj_depth = RotTransPers(&relative_pos, (sint32 *)&scr_xy[point_idx], &proj, (sint32 *)&clip[point_idx]);
        depth[point_idx] = proj_depth;
        if (depth[point_idx] == 0)
            depth[point_idx] = 1;
        scaled_depth = depth[point_idx] << 2;
        if (scaled_depth == 0)
            trap(7);
        point_width = 32000 / scaled_depth;
        depth[point_idx] = scaled_depth;
        width[point_idx] = point_width;
        continue;
    clipped_trail_point:
        clip[point_idx] = 0xFFFFFFFF;
    }
    phase = prev_phase;
    reverse_phase = 0 - prev_phase;
    for (point_idx = 0; point_idx < 10; ++point_idx)
    {
        next_idx = (point_idx + 1) % 10;
        write_idx = trail->write_idx;
        point = &trail->points[point_idx];
        if (write_idx == next_idx || point_idx == write_idx)
            goto fade_trail_point;
        if (point->active == 0)
            goto fade_trail_point;
        if ((clip[point_idx] & 0xFFFF0000) != 0 || (clip[next_idx] & 0xFFFF0000) != 0)
            goto fade_trail_point;
        for (pass = 0; pass < 8; ++pass)
        {
            style = pass & 3;
            shift = style < 2 ? 16 : 13;
            point_angle = pass < 4 ? phase + 1024 : reverse_phase;
            next_angle = pass < 4 ? phase + 1228 : reverse_phase - 204;
            packet_offset = render_state.list->used;
            if (style == 1 || style == 3)
                point_brightness = point->brightness;
            render_state.list->used = packet_offset + 36;
            poly = (POLY_G4 *)render_packet_at(render_state.list, packet_offset, sizeof(*poly));
            if (style == 0)
            {
                poly->p[0].rgbc.rgbc = 0;
                point_brightness = point->brightness;
                poly->p[2].rgbc.rgbc = 0;
                color = point_brightness | point_brightness << 8 | point_brightness << 16;
                poly->p[1].rgbc.rgbc = color;
                point_brightness = point->brightness;
                color = trail->points[next_idx].brightness | point_brightness << 8 | point_brightness << 16;
                poly->p[3].rgbc.rgbc = color;
            }
            else if (style == 1)
            {
                color = point_brightness | point_brightness << 8 | point_brightness << 16;
                poly->p[0].rgbc.rgbc = color;
                poly->p[1].rgbc.rgbc = 0;
                point_brightness = point->brightness;
                next_brightness = trail->points[next_idx].brightness;
                poly->p[3].rgbc.rgbc = 0;
                color = next_brightness | point_brightness << 8 | point_brightness << 16;
                poly->p[2].rgbc.rgbc = color;
            }
            else if (style == 2)
            {
                poly->p[0].rgbc.rgbc = 0;
                point_brightness = point->brightness;
                poly->p[2].rgbc.rgbc = 0;
                poly->p[1].rgbc.rgbc = point_brightness << (color_shift & 31);
                next_brightness = trail->points[next_idx].brightness;
                poly->p[3].rgbc.rgbc = next_brightness << (color_shift & 31);
            }
            else
            {
                poly->p[0].rgbc.rgbc = point_brightness << (color_shift & 31);
                poly->p[1].rgbc.rgbc = 0;
                next_brightness = trail->points[next_idx].brightness;
                poly->p[3].rgbc.rgbc = 0;
                poly->p[2].rgbc.rgbc = next_brightness << (color_shift & 31);
            }
            if ((pass & 1) == 0)
            {
                width_product = rcos((sint32)point_angle) * width[point_idx];
                scr_coord = (uint16)scr_xy[point_idx];
                poly->p[0].xy.x = (sint16)(scr_coord + ((sint32)width_product >> shift));
                width_product = rsin((sint32)point_angle) * width[point_idx];
                scr_coord = (uint16)(scr_xy[point_idx] >> 16);
                poly->p[0].xy.y = (sint16)(scr_coord + ((sint32)width_product >> shift));
                poly->p[1].xy.x = (sint16)((uint16)scr_xy[point_idx]);
                poly->p[1].xy.y = (sint16)((uint16)(scr_xy[point_idx] >> 16));
                width_product = rcos((sint32)next_angle) * width[next_idx];
                scr_coord = (uint16)scr_xy[next_idx];
                poly->p[2].xy.x = (sint16)(scr_coord + ((sint32)width_product >> shift));
                width_product = rsin((sint32)next_angle) * width[next_idx];
                scr_coord = (uint16)(scr_xy[next_idx] >> 16);
                poly->p[2].xy.y = (sint16)(scr_coord + ((sint32)width_product >> shift));
                poly->p[3].xy.x = (sint16)((uint16)scr_xy[next_idx]);
                poly->p[3].xy.y = (sint16)((uint16)(scr_xy[next_idx] >> 16));
            }
            else
            {
                poly->p[0].xy.x = (sint16)((uint16)scr_xy[point_idx]);
                poly->p[0].xy.y = (sint16)((uint16)(scr_xy[point_idx] >> 16));
                width_product = rcos((sint32)point_angle) * width[point_idx];
                scr_coord = (uint16)scr_xy[point_idx];
                poly->p[1].xy.x = (sint16)(scr_coord - ((sint32)width_product >> shift));
                width_product = rsin((sint32)point_angle) * width[point_idx];
                scr_coord = (uint16)(scr_xy[point_idx] >> 16);
                poly->p[1].xy.y = (sint16)(scr_coord - ((sint32)width_product >> shift));
                poly->p[2].xy.x = (sint16)((uint16)scr_xy[next_idx]);
                poly->p[2].xy.y = (sint16)((uint16)(scr_xy[next_idx] >> 16));
                width_product = rcos((sint32)next_angle) * width[next_idx];
                scr_coord = (uint16)scr_xy[next_idx];
                poly->p[3].xy.x = (sint16)(scr_coord - ((sint32)width_product >> shift));
                width_product = rsin((sint32)next_angle) * width[next_idx];
                scr_coord = (uint16)(scr_xy[next_idx] >> 16);
                poly->p[3].xy.y = (sint16)(scr_coord - ((sint32)width_product >> shift));
            }
            SetPolyG4(poly);
            SetSemiTrans(poly, 1);
            render_insert_prim((sint32)depth[point_idx], poly);
        }
    fade_trail_point:
        faded_brightness = point->brightness - 28;
        point->brightness = faded_brightness;
        if ((sint32)faded_brightness < 0)
            point->brightness = 0;
        reverse_phase -= 204;
        phase += 204;
    }
    return 0;
}

void game_update_object_trails(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x800B34B4, "GAME.OVL");
    for (slot = 0; slot < 20; ++slot)
    {
        OBJECT_TRAIL *trail = &trails[slot];
        TRAIL_POINT *point;
        if ((sint32)trail->type <= 0)
            continue;
        point = &trail->points[trail->write_idx];
        point->x = trail->owner->motion.coords[0];
        point->y = trail->owner->motion.coords[1];
        point->z = trail->owner->motion.coords[2];
        trail->write_idx = (trail->write_idx + 1) % 10;
        if ((sint32)trail->brightness < 255)
            trail->brightness += 128;
        if ((sint32)trail->brightness >= 256)
            trail->brightness = 255;
        trail->points[trail->write_idx].brightness = trail->brightness;
        if (trail->type == 1)
            game_draw_twisted_particle_trail(trail, 0);
        else if (trail->type == 2)
            game_draw_twisted_particle_trail(trail, 16);
        else if (trail->type == 3)
            game_draw_twisted_particle_trail(trail, 8);
        trail->points[trail->write_idx].active = 1;
    }
    ++trail_frames;
}

void game_update_scene_particle_effects(void)
{
    VECTOR offset;
    GAME_OBJECT *player;
    uint32 glow_wave;
    sint32 glow;
    FUNCTION_MARKER(0x800C803C, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    game_update_camera_particles();
    game_update_attached_sparks();
    game_update_object_spark_slots();
    if (game_flight.sequence.control_mode != 0)
        return;
    if (player_weapons.secondary.state == 6)
    {
        if ((sint32)camera_state.mode >= 4)
        {
            player = object_pool.player;
            offset.vx = 0;
            offset.vy = 0;
            offset.vz = 1024;
            game_emit_object_spark(player, &offset, 512, 0xFF2070);
            game_emit_object_spark(object_pool.player, &offset, 512, 0xFF2070);
        }
    }
    if (mission_state.player_lost != 0)
        return;
    if (game_flight.sequence.player_hidden != 0)
        return;
    if ((sint32)object_pool.player->hull >= 20)
        return;
    if ((sint32)camera_state.mode >= 4)
        return;
    glow_wave = (uint32)rsin((sint32)(frame_number << 5)) << 5;
    glow = ((sint32)glow_wave >> 12) + 33u;
    if ((sint32)scr_flash.r < glow)
        scr_flash.r = glow;
}
