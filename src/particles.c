#include "game_functions.h"
#include <stdio.h>
#include <string.h>

enum { PARTICLE_CAPACITY = 450 };

typedef struct PARTICLE
{
    sint8 type, initialized;
    sint16 velocity[3];
    uint32 position[3];
    uint32 previous_screen, lifetime;
} PARTICLE;

static PARTICLE particle_pool[PARTICLE_CAPACITY];
static PARTICLE *particles;
static uint32 next_particle;

static PARTICLE *particle_records(void)
{
    FUNCTION_MARKER(0x800AF6DC, "GAME.OVL");
    return particle_pool;
}

void particles_reset(void)
{
    next_particle = 0;
    particles = NULL;
    memset(particle_pool, 0, sizeof(particle_pool));
}

void game_clear_particle_records(void)
{
    uint32 index;
    FUNCTION_MARKER(0x800AFEA0, "GAME.OVL");
    for (index = 0; index < PARTICLE_CAPACITY; ++index)
    {
        PARTICLE *record = &particles[index];
        record->type = 0;
        record->initialized = 0;
        record->position[0] = 0;
        record->position[1] = 0;
        record->position[2] = 0;
        record->velocity[0] = 0;
        record->velocity[1] = 0;
        record->velocity[2] = 0;
        record->lifetime = 0;
    }
}

uint32 game_clear_particle_activity(void)
{
    uint32 index;
    FUNCTION_MARKER(0x800AFF00, "GAME.OVL");
    for (index = 0; index < PARTICLE_CAPACITY; ++index)
    {
        particles[index].initialized = 0;
    }
    return 0;
}

void game_initialize_particle_tables(void)
{
    FUNCTION_MARKER(0x800AF6EC, "GAME.OVL");
    particles = particle_records();
    game_clear_particle_records();
#ifndef NDEBUG
    printf("\ninit particle table done\n");
#endif
}

static void emit_velocity_particles(uint32 count, uint32 x, uint32 y, uint32 z,
    uint32 vx, uint32 vy, uint32 vz, uint32 shift, uint32 mask, uint32 center)
{
    PARTICLE *record;
    uint32 index, random, next, value, step_x, step_y, step_z;
    if ((sint32)count <= 0)
        return;
    step_x = (uint32)((sint32)vx >> shift);
    step_y = (uint32)((sint32)vy >> shift);
    step_z = (uint32)((sint32)vz >> shift);
    do
    {
        --count;
        index = next_particle;
        random = random_streams.scene_seed;
        record = &particles[index];
        next = game_effect_next_seed(random);
        value = step_x + (next & mask) - center;
        random_streams.scene_seed = (uint32)(next);
        random = game_effect_next_seed(next);
        record->velocity[0] = (sint16)(uint16)value;
        value = step_y + (random & mask) - center;
        ++index;
        random_streams.scene_seed = (uint32)(random);
        next = game_effect_next_seed(random);
        record->velocity[1] = (sint16)(uint16)value;
        value = step_z + (next & mask) - center;
        random_streams.scene_seed = (uint32)(next);
        random = game_effect_next_seed(next);
        record->velocity[2] = (sint16)(uint16)value;
        random_streams.scene_seed = (uint32)(random);
        index = (uint32)((sint32)index % PARTICLE_CAPACITY);
        next_particle = index;
        record->type = 2;
        record->position[0] = x;
        record->position[1] = y;
        record->position[2] = z;
        record->lifetime = random & 63u;
        record->initialized = 0;
    } while ((sint32)count > 0);
}

void game_emit_wide_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz)
{
    FUNCTION_MARKER(0x800AFD4C, "GAME.OVL");
    emit_velocity_particles(count, x, y, z, vx, vy, vz, 6, 511, 256);
}

void game_emit_narrow_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz)
{
    FUNCTION_MARKER(0x800AF964, "GAME.OVL");
    emit_velocity_particles(count, x, y, z, vx, vy, vz, 6, 127, 64);
}

void game_emit_reflected_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz)
{
    FUNCTION_MARKER(0x800AFAB8, "GAME.OVL");
    emit_velocity_particles(count, x, y, z, vx, vy, vz, 4, 127, 64);
}

void game_emit_drifting_particles(sint32 count, uint32 x, uint32 y, uint32 z)
{
    PARTICLE *record;
    uint32 index, state, first, second, third, next;
    FUNCTION_MARKER(0x800AF848, "GAME.OVL");
    while (count > 0)
    {
        --count;
        index = next_particle;
        state = random_streams.scene_seed;
        record = &particles[index];
        first = game_effect_next_seed(state);
        next = index + 1u;
        random_streams.scene_seed = (uint32)(first);
        second = game_effect_next_seed(first);
        record->velocity[0] = (sint16)(uint16)((first & 127u) - 64u);
        third = game_effect_next_seed(second);
        random_streams.scene_seed = (uint32)(second);
        record->velocity[1] = (sint16)(uint16)((second & 127u) - 64u);
        random_streams.scene_seed = (uint32)(third);
        next = (uint32)((sint32)next % PARTICLE_CAPACITY);
        next_particle = next;
        record->type = 3;
        record->position[0] = x;
        record->position[1] = y;
        record->position[2] = z;
        record->velocity[2] = (sint16)(uint16)((third & 127u) - 64u);
        record->lifetime = 64u;
        record->initialized = 0;
    }
}

void game_emit_slow_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz)
{
    PARTICLE *record;
    uint32 base_x, base_y, base_z, index, next;
    uint32 seed, first, second, third, value, quotient;
    FUNCTION_MARKER(0x800AFC0C, "GAME.OVL");
    if ((sint32)count <= 0)
        return;
    base_x = (uint32)((sint32)vx >> 5) - 16;
    base_y = (uint32)((sint32)vy >> 5) - 16;
    base_z = (uint32)((sint32)vz >> 5) - 16;
    do
    {
        --count;
        index = next_particle;
        seed = random_streams.scene_seed;
        record = &particles[index];
        first = game_effect_next_seed(seed);
        value = (first & 31) + base_x;
        next = index + 1;
        second = game_effect_next_seed(first);
        random_streams.scene_seed = (uint32)(first);
        record->velocity[0] = (sint16)(uint16)value;
        value = (second & 31) + base_y;
        record->velocity[1] = (sint16)(uint16)value;
        third = game_effect_next_seed(second);
        random_streams.scene_seed = (uint32)(second);
        random_streams.scene_seed = (uint32)(third);
        value = (third & 31) + base_z;
        record->velocity[2] = (sint16)(uint16)value;
        record->position[0] = x;
        record->position[1] = y;
        record->position[2] = z;
        quotient = (uint32)((sint32)next / PARTICLE_CAPACITY);
        next_particle = next - quotient * PARTICLE_CAPACITY;
        record->type = 2;
        record->lifetime = 32;
        record->initialized = 0;
    } while ((sint32)count > 0);
}

void game_emit_point_sparks(uint32 count, uint32 x, uint32 y, uint32 z)
{
    PARTICLE *record;
    uint32 slot, seed, value, next_slot;
    FUNCTION_MARKER(0x800AF72C, "GAME.OVL");
    if ((sint32)count <= 0)
        return;
    do
    {
        --count;
        slot = next_particle;
        seed = random_streams.scene_seed;
        record = &particles[slot];
        seed = game_effect_next_seed(seed);
        value = (seed & 127u) - 64u;
        next_slot = slot + 1u;
        random_streams.scene_seed = (uint32)(seed);
        record->velocity[0] = (sint16)(uint16)value;
        seed = game_effect_next_seed(seed);
        value = (seed & 127u) - 64u;
        random_streams.scene_seed = (uint32)(seed);
        record->velocity[1] = (sint16)(uint16)value;
        seed = game_effect_next_seed(seed);
        random_streams.scene_seed = (uint32)(seed);
        value = (seed & 127u) - 64u;
        next_slot = (uint32)((sint32)next_slot % PARTICLE_CAPACITY);
        next_particle = next_slot;
        record->type = 1;
        record->position[0] = x;
        record->position[1] = y;
        record->position[2] = z;
        record->velocity[2] = (sint16)(uint16)value;
        record->lifetime = 64u;
        record->initialized = 0;
    } while ((sint32)count > 0);
}

static void draw_particles(PARTICLE *record, uint32 camera, uint32 frozen)
{
    SVECTOR vertex;
    sint32 type, initialized, screen, flags;
    sint64 checked;
    uint32 position[3], velocity[3], relative[3], index, axis, lifetime, before_shift, color;
    uint32 packet, previous, depth, base, offset, slot, value;
    FUNCTION_MARKER(0x800CB68C, "GAME.OVL");
    packet = r_u32(0x80040690u);
    /* the original draw pass skips the last slot */
    for (index = 0u; index < 449u; ++index)
    {
        type = record->type;
        if (type == 0)
            goto next_descriptor;
        for (axis = 0u; axis < 3u; ++axis)
        {
            velocity[axis] = (uint32)record->velocity[axis];
        }
        for (axis = 0u; axis < 3u; ++axis)
        {
            position[axis] = record->position[axis];
        }
        lifetime = record->lifetime;
        if ((sint32)frozen <= 0)
        {
            for (axis = 0u; axis < 3u; ++axis)
            {
                checked = (sint64)(sint32)position[axis] + (sint32)velocity[axis];
                if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                    xport_mips_overflow_exception(0x800CB70Cu + axis * 4u);
                position[axis] = (uint32)checked;
            }
            for (axis = 0u; axis < 3u; ++axis)
            {
                record->position[axis] = position[axis];
            }
            checked = (sint64)(sint32)lifetime - 1;
            if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                xport_mips_overflow_exception(0x800CB724u);
            lifetime = (uint32)checked;
            record->lifetime = lifetime;
            if ((sint32)lifetime <= 0)
                goto clear_descriptor;
        }
        checked = (sint64)(sint32)lifetime - 1;
        if (checked < -2147483647LL - 1 || checked > 2147483647LL)
            xport_mips_overflow_exception(0x800CB73Cu);
        before_shift = (uint32)checked;
        color = before_shift << 2;
        if ((sint32)before_shift > 0)
        {
            checked = (sint64)(sint32)color - 255;
            if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                xport_mips_overflow_exception(0x800CB748u);
        }
        if ((sint32)before_shift <= 0 || checked > 0)
        {
            color = type == 1 ? 0u : 255u;
        }
        if (type == 1)
        {
            w_u8(packet + 6u, (uint8)color);
            color >>= 1;
            w_u8(packet + 5u, (uint8)color);
            w_u8(packet + 4u, (uint8)color);
            w_u8(packet + 14u, (uint8)color);
            color >>= 1;
            w_u8(packet + 13u, (uint8)color);
            w_u8(packet + 12u, (uint8)color);
        }
        else if (type == 2)
        {
            w_u8(packet + 4u, (uint8)color);
            w_u8(packet + 5u, (uint8)color);
            w_u8(packet + 6u, 0u);
            w_u8(packet + 12u, (uint8)color);
            w_u8(packet + 13u, 0u);
            w_u8(packet + 14u, 0u);
        }
        else if (type == 3)
        {
            color >>= 1;
            w_u8(packet + 6u, (uint8)color);
            color >>= 1;
            w_u8(packet + 5u, (uint8)color);
            w_u8(packet + 4u, (uint8)color);
            w_u8(packet + 14u, (uint8)color);
            color >>= 1;
            w_u8(packet + 13u, (uint8)color);
            w_u8(packet + 12u, (uint8)color);
        }
        w_u8(packet + 7u, 0x52u);
        w_u8(packet + 3u, 4u);
        for (axis = 0u; axis < 3u; ++axis)
        {
            value = r_u32(camera + 8u + axis * 4u);
            checked = (sint64)(sint32)position[axis] - (sint32)value;
            if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                xport_mips_overflow_exception(0x800CB810u + axis * 12u);
            relative[axis] = (uint32)((sint32)(uint32)checked >> 4);
        }
        for (axis = 0u; axis < 3u; ++axis)
        {
            if ((sint32)relative[axis] < -32768 || (sint32)relative[axis] > 32767)
                goto clear_descriptor;
        }
        vertex.vx = (sint16)relative[0];
        vertex.vy = (sint16)relative[1];
        vertex.vz = (sint16)relative[2];
        depth = (uint32)gte_project_full_depth(&vertex, &screen, &flags);
        previous = record->previous_screen;
        w_u32(packet + 16u, previous);
        w_u32(packet + 8u, (uint32)screen);
        record->previous_screen = (uint32)screen;
        if (((uint32)flags & 0x80460000u) != 0u)
            goto clear_descriptor;
        initialized = record->initialized;
        record->initialized = 1;
        if (initialized == 0)
            goto next_descriptor;
        depth <<= 4;
        base = r_u32(0x800421ACu);
        if (depth < 0x4000u)
        {
            offset = ((depth >> 6) + 64u) * 4u;
            checked = (sint64)(sint32)offset + (sint32)base;
            if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                xport_mips_overflow_exception(0x800CB958u);
        }
        else
        {
            offset = ((depth >> 11) + 320u) * 4u;
            checked = (sint64)(sint32)offset + (sint32)base;
            if (checked < -2147483647LL - 1 || checked > 2147483647LL)
                xport_mips_overflow_exception(0x800CB934u);
        }
        slot = (uint32)checked;
        AddPrim(psx_addr(slot, 4u), psx_addr(packet, 4u));
        checked = (sint64)(sint32)packet + 20;
        if (checked < -2147483647LL - 1 || checked > 2147483647LL)
            xport_mips_overflow_exception(0x800CB998u);
        packet = (uint32)checked;
        w_u32(0x80040690u, packet);
        goto next_descriptor;
clear_descriptor:
        record->type = 0;
        record->initialized = 0;
next_descriptor:
        ++record;
    }
}

void game_draw_scene_descriptor_chain(void)
{
    uint32 camera;
    FUNCTION_MARKER(0x800AFF30, "GAME.OVL");
    if (r_u32(0x800EC884u) != 0u)
        return;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera = r_u32(0x80040C94u);
    draw_particles(particles, camera, 0u);
}
