#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static void game_update_pad_damage(GAME_OBJECT *object)
{
    uint32 ticks_left;
    FUNCTION_MARKER(0x8007A644, "GAME.OVL");
    pads.command[0].damage = 1;
    ticks_left = object->action_timer - 1;
    object->action_timer = ticks_left;
    if ((sint32)ticks_left <= 0)
    {
        object_invoke(object->remove, object);
    }
}

static void game_finish_pad_damage(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x8007A68C, "GAME.OVL");
    pads.command[0].damage = 0;
    object_mark_for_removal(object);
    scene_state.damage_task = NULL;
}

static void game_start_pad_damage(void)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x8007A5C8, "GAME.OVL");
    if (pads.command[0].damage != 0)
        return;
    if (scene_state.damage_task == NULL)
    {
        object = object_create(0, 0, 0, 0, 0);
        scene_state.damage_task = object;
    }
    object = scene_state.damage_task;
    object->update = (OBJECT_CALLBACK){game_update_pad_damage, NULL, NULL};
    object->remove = (OBJECT_CALLBACK){game_finish_pad_damage, NULL, NULL};
    object->action_timer = 10;
}

static void game_apply_player_damage_from_state(uint32 damage, const VECTOR *hit_pos, GAME_OBJECT *player)
{
    VECTOR particle_vel;
    uint32 shield_left, hull_left;
    FUNCTION_MARKER(0x8007A3F0, "GAME.OVL");
    if (player->kind != 0x66)
        return;
    if (game_flight.sequence.control_mode != 0)
        return;
    if (game_flight.sequence.player_hidden != 0)
        return;
    if ((sint32)game_flight.sequence.destruction_delay > 0)
        return;
    game_start_pad_damage();
    camera_start_shake(7, 10);
    player = object_pool.player;
    if ((sint32)player->shield > 0)
    {
        sound_play_sample(3);
        player = object_pool.player;
        particle_vel.vx = player->motion.vel.x >> 8;
        particle_vel.vy = player->motion.vel.y >> 8;
        particle_vel.vz = player->motion.vel.z >> 8;
        game_emit_camera_particle(hit_pos, &particle_vel, 0xFF0000, 2048);
        game_emit_camera_particle(hit_pos, &particle_vel, 0xFFFFFF, 1024);
        player = object_pool.player;
        shield_left = player->shield - damage;
        player->shield = shield_left;
        if ((sint32)shield_left < 0)
        {
            player->shield = 0;
            radio_request_message(0x42, "Shields Destroyed");
        }
    }
    else
    {
        sound_play_sample(2);
        player = object_pool.player;
        hull_left = player->hull - damage;
        player->hull = hull_left;
        if (hull_left - 1 < 24 && (player->flags & 2) == 0)
        {
            radio_request_message(0x46, "Hull Status: Critical");
            player = object_pool.player;
            player->flags |= 2;
        }
        player = object_pool.player;
        if ((sint32)player->hull < 0)
            player->hull = 0;
    }
}

void game_apply_player_damage(uint32 damage, const VECTOR *hit_pos)
{
    FUNCTION_MARKER(0x8007A3E8, "GAME.OVL");
    game_apply_player_damage_from_state(damage, hit_pos, object_pool.player);
}

void game_handle_player_projectile_hit(GAME_OBJECT *object, VECTOR *hit_pos, VECTOR *hit_vector, GAME_OBJECT *other, EFFECT *projectile, uint32 hit_kind, DAMAGE_SOURCE damage_src)
{
    VECTOR particle_vel, push_dir;
    GAME_OBJECT *owner, *player;
    uint32 saved_hull, saved_shield, sensor_tint, shield_damage, hull_damage;
    const DAMAGE_PROFILE *profile;
    FUNCTION_MARKER(0x80079E5C, "GAME.OVL");
    XASSERT((uint32)damage_src < DAMAGE_SOURCE_COUNT);
    profile = &damage_profiles[damage_src];
    saved_hull = object->hull;
    saved_shield = object->shield;
    if (object->kind == 0 || mission_state.events_locked != 0 || game_flight.sequence.control_mode != 0 || mission_state.player_lost != 0)
        return;
    if (projectile != NULL && (sint16)projectile->category == 0xD5)
    {
        owner = projectile->owner;
        if (owner != NULL)
        {
            if ((uint32)owner->generation == projectile->owner_id)
            {
                if (owner->kind == ((uint32)object_pool.player_side) && mission_state.warning_stage != 3)
                    return;
            }
        }
    }
    if (game_flight.sequence.control_mode != 0 || game_flight.sequence.player_hidden != 0 || (sint32)game_flight.sequence.destruction_delay > 0)
        return;
    game_start_pad_damage();
    camera_start_shake(7, 10);
    player = object_pool.player;
    if ((sint32)player->shield > 0)
    {
        if ((sint32)profile->shield > 0 && (profile->flags & 1) == 0)
        {
            sound_play_sample(3);
            player = object_pool.player;
            particle_vel.vx = player->motion.vel.x >> 8;
            particle_vel.vy = player->motion.vel.y >> 8;
            particle_vel.vz = player->motion.vel.z >> 8;
            game_emit_camera_particle(hit_pos, &particle_vel, 0xFF0000, 2048);
            game_emit_camera_particle(hit_pos, &particle_vel, 0xFFFFFF, 1024);
            game_set_scr_tint(0, 0, profile->shield << 4);
            player = object_pool.player;
            shield_damage = profile->shield;
            if (other != NULL && other->kind - 0xCF < 5)
            {
                shield_damage = (sint32)shield_damage >> 1;
            }
            else
            {
            }
            player->shield -= shield_damage;
            player = object_pool.player;
            if ((sint32)player->shield < 0)
            {
                player->shield = 0;
                if (training.active == 0)
                    radio_request_message(0x42, "Shields Destroyed");
            }
            goto hit_complete;
        }
        if ((sint32)object_pool.player->shield > 0 && (profile->flags & 1) == 0)
            goto hit_complete;
    }
    player = object_pool.player;
    hull_damage = profile->hull;
    if (other != NULL && other->kind - 0xCF < 5)
    {
        player->hull -= (uint32)((sint32)hull_damage >> 1);
        player->sensor -= (uint32)((sint32)profile->sensor >> 1);
    }
    else
    {
        player->hull -= hull_damage;
        player->sensor -= profile->sensor;
    }
    game_set_scr_tint(profile->hull << 4, 0, 0);
    sensor_tint = profile->sensor << 4;
    game_set_scr_tint(sensor_tint, 0, sensor_tint);
    player = object_pool.player;
    game_emit_projectile_fragments(hit_pos, player, 12, NULL);
    sound_play_sample(2);
    player = object_pool.player;
    if (player->hull - 1 < 24 && (player->flags & 2) == 0)
    {
        radio_request_message(0x46, "Hull Status: Critical");
        player = object_pool.player;
        player->flags |= 2;
    }
    player = object_pool.player;
    if ((sint32)player->hull < 0)
    {
        player->hull = 0;
        mission_fail();
    }
hit_complete:
    if (other != NULL && (other->flags & 4) != 0)
    {
        object->hull = saved_hull;
        object->shield = saved_shield;
    }
    if (hit_kind == 0x69)
    {
        camera_start_shake(7, 10);
        sound_play_at_listener(hit_pos, 4, camera_state.active);
        game_emit_hit_flash(hit_pos->vx, hit_pos->vy, hit_pos->vz);
    }
    else if (hit_kind == 0x64)
    {
        sound_play_at_listener(hit_pos, 4, camera_state.active);
    }
    if (other == NULL)
        return;
    if ((other->flags & 16) == 0)
    {
        player = object_pool.player;
        push_dir.vx = player->motion.coords[0] - other->motion.coords[0];
        push_dir.vy = player->motion.coords[1] - other->motion.coords[1];
        push_dir.vz = player->motion.coords[2] - other->motion.coords[2];
        vector_normalize(&push_dir, &push_dir);
        player = object_pool.player;
        player->motion.vel.coords[0] += (uint32)push_dir.vx << 3;
        player->motion.vel.coords[1] += (uint32)push_dir.vy << 3;
        player->motion.vel.coords[2] += (uint32)push_dir.vz << 3;
    }
    if (other->kind != 3 && other->kind != 1 && other->kind != 7 && other->kind != 0x6A)
    {
        object_invoke(other->on_death, other);
    }
}
