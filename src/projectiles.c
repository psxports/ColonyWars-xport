#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

void game_destroy_weapon_projectile(GAME_OBJECT *projectile)
{
    GAME_OBJECT *target;
    sint32 count;
    FUNCTION_MARKER(0x8008132C, "GAME.OVL");
    if ((sint32)projectile->action_timer > 0)
    {
        count = random_between(6, 12);
        game_emit_projectile_fragments(&projectile->motion.pos, projectile, (sint16)count, NULL);
        sound_play_distant_at_camera(projectile->motion.coords, 4, 192);
        game_emit_projectile_impact(projectile->motion.coords[0], projectile->motion.coords[1], projectile->motion.coords[2]);
    }
    target = projectile->target.object;
    if (target != NULL)
    {
        if ((uint32)projectile->target.generation == target->generation && target->kind != 0 && target->incoming.object == projectile)
            target->incoming.object = NULL;
    }
    game_detach_object_trails(projectile);
    object_mark_for_removal(projectile);
}

void game_destroy_mission_projectile(GAME_OBJECT *projectile)
{
    FUNCTION_MARKER(0x8008157C, "GAME.OVL");
    game_detach_object_trails(projectile);
    object_mark_for_removal(projectile);
}

void game_emit_projectile_fragments(const VECTOR *pos, GAME_OBJECT *object, sint32 count, VECTOR *incident)
{
    FUNCTION_MARKER(0x800A2E08, "GAME.OVL");
    VECTOR world_n, incident_n, reflected;
    uint32 dx, dy, dz;
    count = (sint16)count;
    if (count != 0)
    {
        if ((object->flags & 0x10) != 0 && incident != NULL)
        {
            ApplyMatrixLV(&object->rot, &col_state.n, &world_n);
            col_state.n.vx = world_n.vx;
            col_state.n.vy = world_n.vy;
            col_state.n.vz = world_n.vz;
            vector_normalize(incident, &incident_n);
            vector_reflect(&incident_n, &col_state.n, &reflected);
            game_emit_reflected_particles(count, pos->vx, pos->vy, pos->vz, reflected.vx, reflected.vy, reflected.vz);
        }
        else
        {
            dx = pos->vx;
            dx -= object->motion.coords[0];
            dy = pos->vy;
            dy -= object->motion.coords[1];
            dz = pos->vz;
            dz -= object->motion.coords[2];
            game_emit_narrow_particles(count, pos->vx, pos->vy, pos->vz, dx, dy, dz);
        }
    }
    game_emit_fragment_flash(pos->vx, pos->vy, pos->vz);
    sound_play_at_listener(pos, 5, camera_state.active);
}

void game_collide_mission_projectile(GAME_OBJECT *projectile)
{
    GAME_OBJECT *target;
    uint32 name_slot;
    FUNCTION_MARKER(0x8008146C, "GAME.OVL");
    target = projectile->target.object;
    if (target->kind != 0 && (target->flags & 0x800000) == 0)
    {
        name_slot = target->name_slot;
        hud_queue_ship_message("%s suffers MOLE MISSILE re-programming", name_slot);
        const VECTOR *impact = &projectile->motion.pos;
        game_emit_sized_fragment_flash(impact, 1000u << (target->render.scale_shift & 31));
        target->flags |= 0x40800000;
        light_attach_pos(target, impact, 0xFFFFFF, 8, 0);
        target->update = (OBJECT_CALLBACK){game_update_reprogrammed_target, NULL, NULL};
    }
    object_invoke(projectile->remove, projectile);
}

static uint32 game_integrate_projectile(GAME_OBJECT *object)
{
    uint32 vx, vy, vz, pos_x, pos_y;
    FUNCTION_MARKER(0x800805C0, "GAME.OVL");
    object->motion.vel.coords[0] += object->motion.acceleration.vx * 48u;
    object->motion.vel.coords[1] += object->motion.acceleration.vy * 48u;
    vx = object->motion.vel.x;
    object->motion.vel.coords[2] += object->motion.acceleration.vz * 48u;
    vx -= (uint32)((sint32)vx >> 3);
    vy = object->motion.vel.y;
    vz = object->motion.vel.z;
    object->motion.vel.x = vx;
    vy -= (uint32)((sint32)vy >> 3);
    vz -= (uint32)((sint32)vz >> 3);
    object->motion.vel.z = vz;
    pos_x = object->motion.coords[0];
    object->motion.vel.y = vy;
    pos_x += object->motion.vel.x >> 5;
    object->motion.coords[0] = pos_x;
    pos_y = object->motion.coords[1];
    pos_y += object->motion.vel.y >> 5;
    object->motion.coords[1] = pos_y;
    object->motion.coords[2] += object->motion.vel.z >> 5;
    return 0;
}

static void game_update_expiring_projectile(GAME_OBJECT *projectile)
{
    uint32 lifetime;
    FUNCTION_MARKER(0x80081294, "GAME.OVL");
    game_integrate_projectile(projectile);
    lifetime = projectile->action_timer - 1;
    projectile->action_timer = lifetime;
    if ((sint32)lifetime < 0)
    {
        object_invoke(projectile->remove, projectile);
    }
}

static void game_update_homing_projectile(GAME_OBJECT *projectile)
{
    GAME_OBJECT *target;
    uint32 lifetime, target_dx, accel_y, accel_z, axis_delta;
    VECTOR prev_accel, target_dir, side, vertical;
    FUNCTION_MARKER(0x80080B8C, "GAME.OVL");
    lifetime = projectile->action_timer - 1;
    projectile->action_timer = lifetime;
    if ((sint32)lifetime <= 0)
    {
        object_invoke(projectile->remove, projectile);
        return;
    }
    target = projectile->target.object;
    if (target == object_pool.player)
        scene_state.incoming_alert = 1;
    if (target == NULL || target->generation != projectile->target.generation)
    {
        projectile->update = (OBJECT_CALLBACK){game_update_expiring_projectile, NULL, NULL};
        game_update_expiring_projectile(projectile);
        return;
    }
    prev_accel.vx = projectile->motion.acceleration.vx;
    prev_accel.vy = projectile->motion.acceleration.vy;
    prev_accel.vz = projectile->motion.acceleration.vz;
    projectile->motion.acceleration.vx = target->motion.coords[0] - projectile->motion.coords[0];
    projectile->motion.acceleration.vy = target->motion.coords[1] - projectile->motion.coords[1];
    target_dx = projectile->motion.acceleration.vx;
    projectile->motion.acceleration.vz = target->motion.coords[2] - projectile->motion.coords[2];
    target_dir.vx = target_dx;
    target_dir.vy = projectile->motion.acceleration.vy;
    target_dir.vz = projectile->motion.acceleration.vz;
    vector_normalize(&projectile->motion.acceleration, &projectile->motion.acceleration);
    if (projectile->kind == 210)
    {
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 5;
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vz = (sint32)accel_z >> 5;
        projectile->motion.acceleration.vy = (sint32)accel_y >> 5;
        vector_normalize(&prev_accel, &prev_accel);
        vector_normalize(&target_dir, &target_dir);
        axis_delta = prev_accel.vx - (uint32)target_dir.vx;
        if ((sint32)axis_delta < 0)
            axis_delta = 0 - axis_delta;
        if ((sint32)axis_delta >= 129)
        {
            axis_delta = prev_accel.vy - (uint32)target_dir.vy;
            if ((sint32)axis_delta < 0)
                axis_delta = 0 - axis_delta;
            if ((sint32)axis_delta >= 129)
            {
                axis_delta = prev_accel.vz - (uint32)target_dir.vz;
                if ((sint32)axis_delta < 0)
                    axis_delta = 0 - axis_delta;
                if ((sint32)axis_delta >= 129)
                {
                    OuterProduct12(&target_dir, &prev_accel, &side);
                    vector_normalize(&side, &side);
                    OuterProduct12(&target_dir, &side, &vertical);
                    vector_normalize(&vertical, &vertical);
                    projectile->rot.m[0][0] = (sint16)side.vx;
                    projectile->rot.m[1][0] = (sint16)side.vy;
                    projectile->rot.m[2][0] = (sint16)side.vz;
                    projectile->rot.m[0][1] = (sint16)vertical.vx;
                    projectile->rot.m[1][1] = (sint16)vertical.vy;
                    projectile->rot.m[2][1] = (sint16)vertical.vz;
                    projectile->rot.m[0][2] = (sint16)target_dir.vx;
                    projectile->rot.m[1][2] = (sint16)target_dir.vy;
                    projectile->rot.m[2][2] = (sint16)target_dir.vz;
                }
            }
        }
    }
    else
    {
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 3;
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vy = (sint32)accel_y >> 3;
        projectile->motion.acceleration.vz = (sint32)accel_z >> 3;
        if (projectile->kind - 205 < 2)
        {
            accel_z = projectile->motion.acceleration.vz;
            projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 3;
            accel_y = projectile->motion.acceleration.vy;
            projectile->motion.acceleration.vz = (sint32)accel_z >> 3;
            projectile->motion.acceleration.vy = (sint32)accel_y >> 3;
        }
    }
    if (target == object_pool.player)
    {
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 2;
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vz = (sint32)accel_z >> 2;
        projectile->motion.acceleration.vy = (sint32)accel_y >> 2;
        game_integrate_projectile(projectile);
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vx = ((uint32)projectile->motion.acceleration.vx) << 2;
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vz = accel_z << 2;
        projectile->motion.acceleration.vy = accel_y << 2;
    }
    else
    {
        game_integrate_projectile(projectile);
    }
}

void game_update_weapon_projectile(GAME_OBJECT *projectile)
{
    GAME_OBJECT *target;
    uint32 accel_y, accel_z, frame;
    OBJECT_CALLBACK next_update;
    FUNCTION_MARKER(0x8008068C, "GAME.OVL");
    target = projectile->target.object;
    if (target == object_pool.player)
    {
        frame = frame_number;
        scene_state.incoming_alert = 1;
        if ((frame & 1) != 0)
            projectile->action_timer -= 1;
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 2;
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vz = (sint32)accel_z >> 2;
        projectile->motion.acceleration.vy = (sint32)accel_y >> 2;
        game_integrate_projectile(projectile);
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vx = ((uint32)projectile->motion.acceleration.vx) << 2;
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vz = accel_z << 2;
        projectile->motion.acceleration.vy = accel_y << 2;
    }
    else
    {
        projectile->action_timer -= 1;
        game_integrate_projectile(projectile);
    }
    if ((sint32)projectile->action_timer > 0)
        return;
    if (projectile->kind == 211)
    {
        object_invoke(projectile->remove, projectile);
        return;
    }
    next_update = (OBJECT_CALLBACK){game_update_expiring_projectile, NULL, NULL};
    if (target != NULL)
    {
        if ((uint32)target->generation == projectile->target.generation)
            next_update = (OBJECT_CALLBACK){game_update_homing_projectile, NULL, NULL};
    }
    projectile->update = next_update;
    projectile->action_timer = 120;
}

void projectile_update_burst_torpedo(GAME_OBJECT *projectile)
{
    uint32 lifetime;
    FUNCTION_MARKER(0x800807D8, "GAME.OVL");
    game_integrate_projectile(projectile);
    lifetime = projectile->action_timer - 1;
    projectile->action_timer = lifetime;
    if ((sint32)lifetime <= 0)
    {
        projectile->update = (OBJECT_CALLBACK){game_split_projectile, NULL, NULL};
        projectile->action_timer = 16;
    }
}

void game_update_auxiliary_projectile(GAME_OBJECT *projectile)
{
    uint32 lifetime;
    FUNCTION_MARKER(0x800812E0, "GAME.OVL");
    game_integrate_projectile(projectile);
    lifetime = projectile->action_timer - 1;
    projectile->action_timer = lifetime;
    if ((sint32)lifetime < 0)
    {
        object_invoke(projectile->remove, projectile);
    }
}

void game_split_projectile(GAME_OBJECT *projectile)
{
    SVECTOR offset;
    GAME_OBJECT *owner;
    uint32 projectile_x, shot_idx, seed, sub_seed_x, sub_seed_y, sub_seed_z, owner_generation;
    EFFECT *effect;
    uint32 x, y, z, len_sq, pos_z, streak_scale;
    sint32 len;
    FUNCTION_MARKER(0x80080828, "GAME.OVL");
    offset = (SVECTOR){0};
    projectile_x = projectile->motion.coords[0];
    game_emit_wide_particles(32, projectile_x, projectile_x, projectile_x, 0, 0, 0);
    projectile_x = projectile->motion.coords[0];
    game_emit_narrow_particles(32, projectile_x, projectile_x, projectile_x, 0, 0, 0);
    for (shot_idx = 0; shot_idx < 32; ++shot_idx)
    {
        effect = weapons_create_shot(projectile, projectile, offset, &combat_settings.shots.split);
        if (effect == NULL)
            continue;
        seed = random_streams.scene_seed;
        effect->pal = &streak_colors[STREAK_SCATTER];
        seed = (sint32)seed >> 1 ^ seed << 3;
        x = seed & 32767;
        sub_seed_x = (sint32)seed >> 1 ^ seed << 3;
        x -= sub_seed_x & 32767;
        len_sq = x * x;
        seed = (sint32)sub_seed_x >> 1 ^ sub_seed_x << 3;
        y = seed & 32767;
        sub_seed_y = (sint32)seed >> 1 ^ seed << 3;
        y -= sub_seed_y & 32767;
        len_sq += y * y;
        effect->maximum_shift = 3;
        effect->lifetime = 16;
        seed = (sint32)sub_seed_y >> 1 ^ sub_seed_y << 3;
        z = seed & 32767;
        sub_seed_z = (sint32)seed >> 1 ^ seed << 3;
        z -= sub_seed_z & 32767;
        owner = projectile->src.object;
        len_sq += z * z;
        effect->owner = owner;
        owner_generation = projectile->src.generation;
        random_streams.scene_seed = sub_seed_x;
        random_streams.scene_seed = sub_seed_y;
        random_streams.scene_seed = sub_seed_z;
        effect->owner_id = (uint16)owner_generation;
        len = SquareRoot0((sint32)len_sq);
        if (len == 0)
            len = 1;
        effect->vel.vx = ((uint32)((sint32)(x * 2000) / len));
        effect->vel.vy = ((uint32)((sint32)(y * 2000) / len));
        effect->vel.vz = ((uint32)((sint32)(z * 2000) / len));
        effect->streak.x = (sint16)(uint16)(effect->vel.vx * combat_settings.shots.hull.streak_scale);
        pos_z = effect->pos.vz;
        effect->streak.y = (sint16)(uint16)(effect->vel.vy * combat_settings.shots.hull.streak_scale);
        streak_scale = combat_settings.shots.hull.streak_scale;
        effect->pos.vx = ((uint32)effect->pos.vx) + ((uint32)effect->vel.vx);
        effect->pos.vy = ((uint32)effect->pos.vy) + ((uint32)effect->vel.vy);
        effect->damage_src = DAMAGE_PLAYER_BURST_BOLT;
        effect->pos.vz = pos_z + effect->vel.vz;
        effect->category = (uint16)214;
        effect->streak.z = (sint16)(uint16)(effect->vel.vz * streak_scale);
    }
    object_invoke(projectile->remove, projectile);
}

void game_update_speed_gated_projectile(GAME_OBJECT *projectile)
{
    GAME_OBJECT *target;
    uint32 lifetime, target_dx, accel_y, accel_z, axis_delta;
    VECTOR prev_accel, target_dir, side, vertical;
    FUNCTION_MARKER(0x80080EF4, "GAME.OVL");
    lifetime = projectile->action_timer - 1;
    projectile->action_timer = lifetime;
    if ((sint32)lifetime <= 0)
    {
        object_invoke(projectile->remove, projectile);
        return;
    }
    target = projectile->target.object;
    if (target != NULL)
    {
        if (vector_len_approx(target->motion.vel.x >> 8, target->motion.vel.y >> 8, target->motion.vel.z >> 8) < 256)
            projectile->update = (OBJECT_CALLBACK){game_update_expiring_projectile, NULL, NULL};
    }
    if (target == object_pool.player)
        scene_state.incoming_alert = 1;
    if (target == NULL || target->generation != projectile->target.generation)
    {
        projectile->update = (OBJECT_CALLBACK){game_update_expiring_projectile, NULL, NULL};
        game_update_expiring_projectile(projectile);
        return;
    }
    prev_accel.vx = projectile->motion.acceleration.vx;
    prev_accel.vy = projectile->motion.acceleration.vy;
    prev_accel.vz = projectile->motion.acceleration.vz;
    projectile->motion.acceleration.vx = target->motion.coords[0] - projectile->motion.coords[0];
    projectile->motion.acceleration.vy = target->motion.coords[1] - projectile->motion.coords[1];
    target_dx = projectile->motion.acceleration.vx;
    projectile->motion.acceleration.vz = target->motion.coords[2] - projectile->motion.coords[2];
    target_dir.vx = target_dx;
    target_dir.vy = projectile->motion.acceleration.vy;
    target_dir.vz = projectile->motion.acceleration.vz;
    vector_normalize(&projectile->motion.acceleration, &projectile->motion.acceleration);
    if (projectile->kind == 210)
    {
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 5;
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vz = (sint32)accel_z >> 5;
        projectile->motion.acceleration.vy = (sint32)accel_y >> 5;
        vector_normalize(&prev_accel, &prev_accel);
        vector_normalize(&target_dir, &target_dir);
        axis_delta = prev_accel.vx - (uint32)target_dir.vx;
        if ((sint32)axis_delta < 0)
            axis_delta = 0 - axis_delta;
        if ((sint32)axis_delta >= 129)
        {
            axis_delta = prev_accel.vy - (uint32)target_dir.vy;
            if ((sint32)axis_delta < 0)
                axis_delta = 0 - axis_delta;
            if ((sint32)axis_delta >= 129)
            {
                axis_delta = prev_accel.vz - (uint32)target_dir.vz;
                if ((sint32)axis_delta < 0)
                    axis_delta = 0 - axis_delta;
                if ((sint32)axis_delta >= 129)
                {
                    OuterProduct12(&target_dir, &prev_accel, &side);
                    vector_normalize(&side, &side);
                    OuterProduct12(&target_dir, &side, &vertical);
                    vector_normalize(&vertical, &vertical);
                    projectile->rot.m[0][0] = (sint16)side.vx;
                    projectile->rot.m[1][0] = (sint16)side.vy;
                    projectile->rot.m[2][0] = (sint16)side.vz;
                    projectile->rot.m[0][1] = (sint16)vertical.vx;
                    projectile->rot.m[1][1] = (sint16)vertical.vy;
                    projectile->rot.m[2][1] = (sint16)vertical.vz;
                    projectile->rot.m[0][2] = (sint16)target_dir.vx;
                    projectile->rot.m[1][2] = (sint16)target_dir.vy;
                    projectile->rot.m[2][2] = (sint16)target_dir.vz;
                }
            }
        }
    }
    else
    {
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 3;
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vy = (sint32)accel_y >> 3;
        projectile->motion.acceleration.vz = (sint32)accel_z >> 3;
        if (projectile->kind - 205 < 2)
        {
            accel_z = projectile->motion.acceleration.vz;
            projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 3;
            accel_y = projectile->motion.acceleration.vy;
            projectile->motion.acceleration.vz = (sint32)accel_z >> 3;
            projectile->motion.acceleration.vy = (sint32)accel_y >> 3;
        }
    }
    if (target == object_pool.player)
    {
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vx = (sint32)((uint32)projectile->motion.acceleration.vx) >> 2;
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vz = (sint32)accel_z >> 2;
        projectile->motion.acceleration.vy = (sint32)accel_y >> 2;
        game_integrate_projectile(projectile);
        accel_z = projectile->motion.acceleration.vz;
        projectile->motion.acceleration.vx = ((uint32)projectile->motion.acceleration.vx) << 2;
        accel_y = projectile->motion.acceleration.vy;
        projectile->motion.acceleration.vz = accel_z << 2;
        projectile->motion.acceleration.vy = accel_y << 2;
    }
    else
    {
        game_integrate_projectile(projectile);
    }
}

EFFECT *game_create_aimed_projectile(GAME_OBJECT *src, GAME_OBJECT *target, uint32 clear_flags)
{
    SVECTOR vertex;
    VECTOR origin, target_offset, dir;
    GAME_OBJECT *player;
    uint32 scale_shift, dx, dy, dz, distance, flight_ticks, aim_jitter, src_kind, lead_z, speed;
    EFFECT *effect;
    uint32 model_idx, shot_range;
    sint32 laser_speed;
    FUNCTION_MARKER(0x800AED2C, "GAME.OVL");
    weapons_choose_mount_vertex(src, target, &vertex);
    ApplyMatrix(&src->rot, &vertex, &origin);
    scale_shift = src->render.scale_shift;
    if ((sint32)scale_shift < 0)
    {
        scale_shift = 0 - scale_shift;
        origin.vx >>= scale_shift & 31;
        origin.vz >>= scale_shift & 31;
        origin.vy >>= scale_shift & 31;
    }
    else if ((sint32)scale_shift > 0)
    {
        origin.vx = (uint32)origin.vx << (scale_shift & 31);
        origin.vz = (uint32)origin.vz << (scale_shift & 31);
        origin.vy = (uint32)origin.vy << (scale_shift & 31);
    }
    origin.vx += src->motion.coords[0];
    origin.vy += src->motion.coords[1];
    origin.vz += src->motion.coords[2];
    dx = target->motion.coords[0] - origin.vx;
    target_offset.vx = dx;
    dy = target->motion.coords[1] - origin.vy;
    target_offset.vy = dy;
    dz = target->motion.coords[2] - origin.vz;
    player = object_pool.player;
    target_offset.vz = dz;
    if (target == player)
    {
        distance = vector_len_approx((sint32)dx, (sint32)dy, (sint32)dz);
        laser_speed = combat_settings.turret_laser_speed;
        if (laser_speed == 0)
            xport_mips_break(7);
        if (distance == 0x80000000 && laser_speed == -1)
            xport_mips_break(0x5D);
        flight_ticks = (sint32)distance / laser_speed;
        target_offset.vx += (target->motion.vel.x >> 8) * flight_ticks;
        target_offset.vy += (target->motion.vel.y >> 8) * flight_ticks;
        lead_z = (target->motion.vel.z >> 8) * flight_ticks;
        target_geometry.distance = distance;
        target_offset.vz += lead_z;
    }
    else
    {
        aim_jitter = random_between(0, 0xA28);
        target_offset.vx += aim_jitter;
        aim_jitter = random_between(0, 0xA28);
        target_offset.vy += aim_jitter;
        aim_jitter = random_between(0, 0xA28);
        target_offset.vz += aim_jitter;
    }
    vector_normalize_dir(&dir, &target_offset);
    effect = effects_alloc(combat_settings.shots.turret.type, src);
    speed = combat_settings.turret_laser_speed;
    effect->vel.vx = ((uint32)((sint32)(dir.vx * speed) >> 12));
    effect->vel.vy = ((uint32)((sint32)(dir.vy * speed) >> 12));
    effect->vel.vz = ((uint32)((sint32)(dir.vz * speed) >> 12));
    effect->pos.vx = ((uint32)origin.vx);
    effect->pos.vy = ((uint32)origin.vy);
    effect->pos.vz = ((uint32)origin.vz);
    effect->category = (uint16)combat_settings.shots.turret.category;
    if (clear_flags != 0)
        effect->flags = (uint16)0;
    else
    {
        effect->flags = (uint16)(effect->flags | 1);
    }
    model_idx = src->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    shot_range = (model_table.recs[model_idx].radius << (src->render.scale_shift & 31)) + 0x320C8u;
    laser_speed = combat_settings.turret_laser_speed;
    if (laser_speed == 0)
        xport_mips_break(7);
    if (shot_range == 0x80000000 && laser_speed == -1)
        xport_mips_break(0x5D);
    effect->lifetime = shot_range;
    effect->lifetime = (sint32)shot_range / laser_speed;
    effect->streak.x = (sint16)(uint16)(effect->vel.vx * combat_settings.shots.turret.streak_scale);
    effect->streak.y = (sint16)(uint16)(effect->vel.vy * combat_settings.shots.turret.streak_scale);
    effect->streak.z = (sint16)(uint16)(effect->vel.vz * combat_settings.shots.turret.streak_scale);
    src_kind = src->kind;
    effect->pal = src_kind == 3 ? &streak_colors[STREAK_TURRET_BLUE] : &streak_colors[STREAK_TURRET_GREEN];
    effect->maximum_shift = 4;
    effect->damage_src = DAMAGE_TURRET_BOLT;
    weapons_draw_muzzle_glow(&origin);
    return effect;
}

void game_draw_projectile_arcs(GAME_OBJECT *object)
{
    VECTOR points[4];
    sint32 *coord[4][3] = {
        {&points[0].vx, &points[0].vy, &points[0].vz},
        {&points[1].vx, &points[1].vy, &points[1].vz},
        {&points[2].vx, &points[2].vy, &points[2].vz},
        {&points[3].vx, &points[3].vy, &points[3].vz},
    };
    uint32 dir[3], curve, axis, point_idx, seed, noise, object_coord;
    FUNCTION_MARKER(0x800B3EE8, "GAME.OVL");
    game_emit_point_sparks(8, object->motion.coords[0], object->motion.coords[1], object->motion.coords[2]);
    points[0].vx = object->motion.coords[0];
    points[0].vy = object->motion.coords[1];
    points[0].vz = object->motion.coords[2];
    for (curve = 0; curve < 2; ++curve)
    {
        seed = random_streams.scene_seed;
        for (axis = 0; axis < 3; ++axis)
        {
            seed = game_effect_next_seed(seed);
            dir[axis] = (seed & 511) - 256;
            random_streams.scene_seed = seed;
        }
        seed = game_effect_next_seed(seed);
        random_streams.scene_seed = seed;
        for (point_idx = 1; point_idx < 4; ++point_idx)
        {
            for (axis = 0; axis < (point_idx == 3 ? 1 : 3u); ++axis)
            {
                noise = seed & 255;
                seed = game_effect_next_seed(seed);
                object_coord = object->motion.coords[axis];
                random_streams.scene_seed = seed;
                *coord[point_idx][axis] = object_coord + dir[axis] * point_idx + noise - 127;
            }
        }
        object_coord = object->motion.coords[1];
        points[3].vy = object_coord + dir[1] * 3 + (seed & 255) - 127;
        object_coord = object->motion.coords[2];
        seed = game_effect_next_seed(seed);
        random_streams.scene_seed = seed;
        points[3].vz = object_coord + dir[2] * 3 + (seed & 255) - 127;
        beam_draw_arc(points, 0, 0);
    }
}

void game_draw_projectile_sparks(GAME_OBJECT *object)
{
    VECTOR vel;
    FUNCTION_MARKER(0x800B3E14, "GAME.OVL");
    vel.vx = 0;
    vel.vy = 0;
    vel.vz = 0;
    game_emit_point_sparks(8, object->motion.coords[0], object->motion.coords[1], object->motion.coords[2]);
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    game_emit_radial_effect(object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 1200, 0x805090);
    game_emit_radial_effect(object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 2048, 0x801060);
    game_emit_camera_particle(&object->motion.pos, &vel, 0x801060, 1200);
}

uint32 game_draw_laser_projectile(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800B37B0, "GAME.OVL");
    return object_draw_visible(object);
}

static sint32 game_project_orbit_point(uint32 radius, uint32 angle, sint32 *scr_xy)
{
    SVECTOR vertex;
    uint32 product;
    sint32 proj, flags;
    product = radius * rsin(angle);
    vertex.vy = 0;
    vertex.vx = (sint16)((sint32)product >> 12);
    product = radius * rcos(angle);
    vertex.vz = (sint16)((sint32)product >> 12);
    vertex.pad = 0;
    return RotTransPers(&vertex, scr_xy, &proj, &flags);
}

static void game_emit_orbit_triangle(sint32 v0, sint32 v1, sint32 v2, sint32 depth)
{
    POLY_G3 *poly;
    uint32 packet_offset;
    packet_offset = render_state.list->used;
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    render_state.list->used = packet_offset + 0x1C;
    poly->p[0].xy.xy = v0;
    poly->p[1].xy.xy = v1;
    poly->p[0].rgbc.rgbc = 0;
    poly->p[1].rgbc.rgbc = 0xFF9040;
    poly->p[2].rgbc.rgbc = 0;
    poly->p[2].xy.xy = v2;
    setPolyG3(poly);
    SetSemiTrans(poly, 1);
    render_insert_prim(depth, poly);
}

static HD_POINT orbit_point(float radius, uint32 angle)
{
    float a = (float)(angle & 4095) * RAD12;
    return hd_project_xyz(radius * sinf(a), 0, radius * cosf(a));
}

void game_draw_orbiting_projectile_effect(GAME_OBJECT *object)
{
    SVECTOR origin = {0};
    sint32 inner, outer, center, trailing, leading, depth, proj, flags;
    uint32 ring, quarter, radius, outer_radius, angle;
    FUNCTION_MARKER(0x800B37D0, "GAME.OVL");
    radius = 0x200;
    outer_radius = 0x400;
    for (ring = 0; ring < 3; ++ring)
    {
        angle = (ring + frame_number) << 8;
        for (quarter = 0; quarter < 4; ++quarter)
        {
            game_project_orbit_point(radius, angle, &inner);
            game_project_orbit_point(outer_radius, angle - 0x100, &outer);
            RotTransPers(&origin, &center, &proj, &flags);
            game_project_orbit_point(radius, angle - 0x140, &trailing);
            depth = game_project_orbit_point(radius + (radius >> 1), angle + 0x100, &leading);
            HD_POINT c = {0}, i = {0}, o = {0}, l = {0}, t = {0};
            if (hd_active())
            {
                c = hd_project_xyz(0, 0, 0);
                i = orbit_point((float)radius, angle);
                o = orbit_point((float)outer_radius, angle - 256);
                l = orbit_point(1.5f * radius, angle + 256);
                t = orbit_point((float)radius, angle - 320);
            }
            game_emit_orbit_triangle(center, inner, leading, depth);
            if (hd_active())
                hd_polygon(LAYER_EFFECT, c, i, l, l);
            game_emit_orbit_triangle(outer, inner, leading, depth);
            if (hd_active())
                hd_polygon(LAYER_EFFECT, o, i, l, l);
            angle += 0x400;
            game_emit_orbit_triangle(outer, inner, trailing, depth);
            if (hd_active())
                hd_polygon(LAYER_EFFECT, o, i, t, t);
            game_emit_orbit_triangle(center, inner, trailing, depth);
            if (hd_active())
                hd_polygon(LAYER_EFFECT, c, i, t, t);
        }
        outer_radius += 0x100;
        radius += 0x80;
    }
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    game_emit_radial_effect(object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 0x800, 0xFF0000);
    game_emit_radial_effect(object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 0x400, 0x404040);
    game_emit_radial_effect(object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 0x200, 0xFFFFFF);
}
