#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

uint32 game_call_ship_death_callback(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x8009B200, "GAME.OVL");
    return object_invoke(object->on_death, object);
}

void game_handle_ship_hit(GAME_OBJECT *object, VECTOR *hit_pos, VECTOR *hit_vector, GAME_OBJECT *other, EFFECT *projectile, uint32 hit_kind, DAMAGE_SOURCE damage_src)
{
    STREAM_REQUEST *audio_request;
    VECTOR spark_pos, reflected_dir, particle_vel, incident_n, world_n;
    uint32 saved_shield, saved_hull, saved_sensor;
    uint32 spark_seed, hull_left, hull_loss;
    uint32 percent_numerator, penalty_start, damage_limit, hull_capacity;
    uint32 player_generation, owner_kind;
    uint32 shield_product, voice_idx, clip_id, health_term0;
    GAME_OBJECT *owner;
    uint32 shield_damage, hull_damage_amount, sensor_damage, health_term1, flags, sensor_changed;
    GAME_OBJECT *linked, *player;
    uint32 prev_attributed_damage, damage_delta, damage_capacity, damage_percent;
    uint32 warning_limit, attack_limit, warning_fallback, attack_fallback;
    GAME_OBJECT *sel_target;
    static const sint16 hull_clips[4] = {184, 220, 256, 292};
    static const sint16 shield_clips[4] = {177, 213, 249, 285};
    static const sint16 destruction_clips[4] = {203, 239, 275, 311};
    static const sint16 player_kill_clips[4] = {198, 234, 270, 306};
    const sint16 *clip_bases;
    uint8 *reported;
    uint32 warning_clip, clip_offset, name_slot;
    const char *text;
    sint32 fragment_count, player_faction;
    const DAMAGE_PROFILE *profile;
    FUNCTION_MARKER(0x8009FA2C, "GAME.OVL");
    XASSERT((uint32)damage_src < DAMAGE_SOURCE_COUNT);
    profile = &damage_profiles[damage_src];
    if (object->kind == 0)
        return;
    if (other != NULL && other->kind == 0)
        return;
    if (hit_kind != 0xCB)
    {
        owner = object->attacker.object;
        if (owner == object_pool.player)
        {
            object->hit_by_player = 1;
            object->age_start_frame = frame_number;
        }
    }
    saved_shield = object->shield;
    saved_hull = object->hull;
    saved_sensor = object->sensor;
    if (object->kind == 0x6A)
    {
        game_emit_model_fragments(hit_pos, 12, 0);
        game_emit_projectile_fragments(hit_pos, object, 16, hit_vector);
        if (other != NULL)
            return;
        owner = object->attacker.object;
        if (owner != object_pool.player)
            return;
    }
    if ((object->flags & 0x10) != 0 && (sint32)saved_hull <= 0)
    {
        spark_seed = random_streams.scene_seed;
        spark_seed = (sint32)spark_seed >> 1 ^ spark_seed << 3;
        random_streams.scene_seed = spark_seed;
        if ((spark_seed & 15) == 0)
        {
            spark_pos.vx = (uint32)hit_pos->vx + ((other ? (uint32)other->motion.acceleration.vx : 0) << 4);
            spark_pos.vy = (uint32)hit_pos->vy + ((other ? (uint32)other->motion.acceleration.vy : 0) << 4);
            spark_pos.vz = (uint32)hit_pos->vz + ((other ? (uint32)other->motion.acceleration.vz : 0) << 4);
            game_attach_world_spark(object, &spark_pos, 0x104080, 0x400);
        }
    }
    switch (hit_kind)
    {
        case 0x69:
            game_emit_hit_flash(hit_pos->vx, hit_pos->vy, hit_pos->vz);
            sound_play_at_listener(hit_pos, 4, camera_state.active);
            goto destroyed_without_sound;
        case 0x64:
            game_emit_narrow_particles(8, hit_pos->vx, hit_pos->vy, hit_pos->vz, 0u - hit_vector->vx, 0u - hit_vector->vy, 0u - hit_vector->vz);
            if ((object->flags & 0x10) != 0)
            {
                game_emit_vel_fragments(hit_pos, hit_vector, random_between(12, 20));
            }
            else
            {
                game_emit_model_fragments(hit_pos, 12, 0);
            }
            if ((sint32)object->shield > 0)
            {
                shield_damage = random_between(1, 3);
                object->shield -= shield_damage;
            }
            else
            {
                hull_damage_amount = random_between(2, 5);
                object->hull -= hull_damage_amount;
            }
            if ((sint32)object->hull > 0)
                return;
            goto destroyed_without_sound;
        case 0xD6:
            game_emit_impact_flash(hit_pos->vx, hit_pos->vy, hit_pos->vz);
            break;
        case 7:
            game_emit_narrow_particles(8, hit_pos->vx, hit_pos->vy, hit_pos->vz, 0u - hit_vector->vx, 0u - hit_vector->vy, 0u - hit_vector->vz);
            if (other != NULL && (other->flags & 0x10) != 0)
            {
                object->motion.acceleration.vx = 0;
                object->motion.acceleration.vy = 0;
                object->motion.acceleration.vz = 0;
                game_update_object_movement(object);
                game_update_object_movement(object);
                return;
            }
            object->shield -= profile->shield;
            hull_left = object->hull;
            hull_left -= profile->hull;
            object->hull = hull_left;
            if ((sint32)hull_left > 0)
                return;
            goto destroyed_without_sound;
        case 0x6A:
            goto callback_without_sound;
    }
    if (training.active != 0 && damage_src != DAMAGE_PLAYER_ANTI_SHIELD_LASER)
    {
        if ((sint32)object->shield <= 0)
            goto hull_damage;
        if (object->training_hit == 0)
            object->training_hit = 1;
    }
    if ((sint32)object->shield <= 0)
        goto hull_damage;
    shield_damage = profile->shield;
    if ((sint32)shield_damage > 0 && (profile->flags & 1) == 0)
    {
        object->shield -= shield_damage;
        particle_vel.vx = object->motion.vel.x >> 8;
        particle_vel.vy = object->motion.vel.y >> 8;
        particle_vel.vz = object->motion.vel.z >> 8;
        game_emit_camera_particle(hit_pos, &particle_vel, 0xFF0000, 0x800);
        game_emit_camera_particle(hit_pos, &particle_vel, 0xFFFFFF, 0x400);
        if ((sint32)object->shield > 0)
            goto shield_profile;
        if ((object->flags & 0x20000000) != 0)
            ship_begin_allegiance_change(object);
    }
    if ((sint32)object->shield <= 0)
        goto hull_damage;
shield_profile:
    if ((profile->flags & 1) == 0)
        goto collision_attribution;
hull_damage:
    if (training.active != 0 && object->training_hit != 16)
        object->training_hit = 4;
    object->hull -= profile->hull;
    sensor_damage = profile->sensor;
    if ((sint32)sensor_damage > 0)
        game_apply_sensor_damage(object, (sint16)sensor_damage);
    fragment_count = (sint16)(profile->hull << 3);
    if (fragment_count >= 26)
        fragment_count = 25;
    else if (fragment_count < 4)
        fragment_count = 4;
    if (fragment_count < 10)
    {
        if ((object->flags & 0x10) != 0)
        {
            ApplyMatrixLV(&object->rot, &col_state.n, &world_n);
            col_state.n.vx = world_n.vx;
            col_state.n.vy = world_n.vy;
            col_state.n.vz = world_n.vz;
            vector_normalize(hit_vector, &incident_n);
            vector_reflect(&incident_n, &col_state.n, &reflected_dir);
            game_emit_reflected_particles((uint32)fragment_count + 6, hit_pos->vx, hit_pos->vy, hit_pos->vz, reflected_dir.vx, reflected_dir.vy, reflected_dir.vz);
        }
        else
        {
            game_emit_narrow_particles((uint32)fragment_count + 6, hit_pos->vx, hit_pos->vy, hit_pos->vz, hit_pos->vx - object->motion.coords[0], hit_pos->vy - object->motion.coords[1], hit_pos->vz - object->motion.coords[2]);
        }
    }
    else
    {
        flags = object->flags;
        game_emit_projectile_fragments(hit_pos, object, fragment_count, (flags & 0x10) != 0 ? hit_vector : NULL);
        particle_vel.vx = 0;
        particle_vel.vy = 0;
        particle_vel.vz = 0;
        game_emit_camera_particle(hit_pos, &particle_vel, 0x202050, 8000);
    }
collision_attribution:
    if (other != NULL)
    {
        if (object->kind == 1 || object->kind == 3 || object->kind == 0x66)
        {
            if (other->kind == 1 || other->kind == 3 || other->kind == 0x66)
            {
                object->hull = saved_hull;
                object->shield = saved_shield;
            }
        }
        if (object->kind == 7)
            return;
        if (other->kind != 3 && other->kind != 1 && other->kind != 0x6A && other->kind != 0x66)
        {
            object->hit_src.object = other->src.object;
            object->hit_src.generation = other->src.generation;
            object->attacker.object = other->src.object;
            object->attacker.generation = other->src.generation;
            object_invoke(other->on_death, other);
        }
    }
    owner = object->attacker.object;
    sensor_changed = object->sensor != saved_sensor;
    if (owner != object_pool.player)
        goto autonomous_response;
    if (training.active != 0)
        goto shield_response;
    prev_attributed_damage = object->attributed_damage;
    if (object->kind != (uint32)object_pool.player_side)
    {
        scene_state.enemy_hit_frame = frame_number;
    }
    if (sensor_changed == 0)
    {
        hull_loss = object->hull;
        damage_delta = saved_shield - object->shield;
        hull_loss = saved_hull - hull_loss;
        gameplay_scratch = hull_loss;
        if ((sint32)damage_delta < (sint32)hull_loss)
            damage_delta = hull_loss;
        warning_limit = (uint16)mission_limits.fleet_warning;
        attack_limit = (uint16)mission_limits.fleet_attack;
        warning_fallback = warning_limit;
        attack_fallback = attack_limit;
        damage_capacity = script_ships[object->identifier].shield + script_ships[object->identifier].hull;
    }
    else
    {
        warning_limit = 45;
        attack_limit = 85;
        warning_fallback = 50;
        attack_fallback = 90;
        damage_delta = saved_sensor - object->sensor;
        damage_capacity = script_ships[object->identifier].sensor;
    }
    object->attributed_damage += damage_delta;
    if (object->kind != 1 && object->kind != (uint32)object_pool.player_side)
    {
        if (object->identifier != (uint32)mission_state.escape_ship)
            goto clear_attribution;
        if ((campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16) != 0x50006)
            goto clear_attribution;
    }
    if (mission_state.events_locked != 0)
        goto clear_attribution;
    if ((object->flags & 0x10000000) != 0 || hit_kind == 0x66)
        goto clear_attribution;
    if (scene_state.penalty_frame != 0)
        goto clear_attribution;
    if ((sint32)damage_capacity < 36 && sensor_changed != 1)
    {
        if (object->identifier != (uint32)mission_state.escape_ship)
            goto clear_attribution;
    }
    percent_numerator = object->attributed_damage * 100;
    if (damage_capacity == 0)
        trap(7);
    if (damage_capacity == 0xFFFFFFFF && percent_numerator == 0x80000000)
        trap(0x5D);
    damage_percent = (uint32)((sint64)(sint32)percent_numerator / (sint32)damage_capacity);
    if (mission_state.warning_stage == 2)
    {
        if (object->identifier == (uint32)mission_state.escape_ship && (sint32)object->hull > 0)
            goto lesser_warning_state;
        flags = object->flags;
        if ((flags & 0x10) != 0 && (sint32)damage_percent > (sint16)attack_limit || (sint32)damage_percent > (sint16)attack_fallback)
        {
            campaign_progress.result = (uint16)(object_pool.player_side == 1 ? 8 : 1);
            stream_clear_queue();
            message_init();
            player_faction = object_pool.player_side;
            mission_state.warning_stage = ((uint16)3);
            if (player_faction == 3)
            {
                stream_clear_queue();
                message_init();
                char warning[] = "This is imperial navy command. You're pathetic computer override has been defeated. Dissent will not be tolerated. Colonial Navy Fighter Auto Destruct sequence activated...";
                message_add(warning, 0, 15);
                stream_request_voice(stream_clip(&scene_state.mission_sector_idx, 543), &audio_settings.voice, 20001, 0, NULL);
            }
            else
            {
                text = "Your League status has now been lost. All League craft have been ordered to regard this craft as a traitor vessel";
                stream_request_voice(stream_clip(&scene_state.mission_sector_idx, 35), &audio_settings.voice, 30000, 0, text);
            }
            warp_create_gate_behind_player();
            penalty_start = frame_number;
            player_faction = object_pool.player_side;
            object_pool.player_side = (sint16)1;
            scene_state.warning_frame = penalty_start;
            scene_state.penalty_frame = penalty_start;
            scene_state.penalty_side = player_faction;
            linked = object_lookup(1);
            if (linked == NULL)
                goto clear_attribution;
            player = object_pool.player;
            do
            {
                if (linked != player)
                {
                    flags = linked->flags;
                    linked->target.object = player;
                    player_generation = player->generation;
                    flags |= 0x10000000;
                    linked->flags = flags;
                    linked->target.generation = (uint16)player_generation;
                    if ((flags & 0x10) == 0)
                    {
                        linked->on_contact = (OBJECT_CALLBACK){maneuver_handle_contact, NULL, NULL};
                        linked->update = (OBJECT_CALLBACK){maneuver_begin_alternate_tracking, NULL, NULL};
                    }
                }
                linked = linked->category_next;
            } while (linked != NULL);
            goto clear_attribution;
        }
    lesser_warning_state:;
    }
    if (mission_state.warning_stage == 1)
    {
        if ((object->flags & 0x10) != 0 && (sint32)damage_percent > (sint16)warning_limit || (sint32)damage_percent > (sint16)warning_fallback)
        {
            audio_request = stream_slots.active;
            mission_state.warning_stage = ((uint16)2);
            if (audio_request->state != 0)
                goto clear_attribution;
            if (object_pool.player_side != 1)
                goto clear_attribution;
            if (scene_state.enemy_hit_frame + 120 >= frame_number)
                goto clear_attribution;
            if (((uint32)random_between(0, 1)) == 0)
            {
                text = "Be aware: You are continuing to target friendly craft. Desist immediately or your intentions will be assumed to be treacherous.";
                warning_clip = 28;
            }
            else
            {
                text = "Be aware: Continued attacks against friendly craft may result in the assumption that this craft is a NAVY Clone. Proceed with caution.";
                warning_clip = 27;
            }
            goto radio_warning;
        }
    }
    if ((sint32)(scene_state.warning_frame + 300) >= (sint32)frame_number)
        goto clear_attribution;
    if (mission_state.warning_stage == 0)
        mission_state.warning_stage = ((uint16)1);
    if (stream_slots.active->state != 0)
        goto clear_attribution;
    sel_target = game_flight.targeting.sel;
    if (sel_target != NULL && sel_target->kind == 3)
        goto clear_attribution;
    if (prev_attributed_damage == object->attributed_damage)
        goto clear_attribution;
    text = "You are targeting friendly craft";
    warning_clip = 30;
radio_warning:
    radio_request_message(warning_clip, text);
    scene_state.warning_frame = frame_number;
clear_attribution:
    object->attacker.object = NULL;
autonomous_response:
    if (training.active == 0 && object->kind == 3 && (object->flags & 0x50440010) == 0)
    {
        damage_capacity = script_ships[object->identifier].shield + script_ships[object->identifier].hull;
        percent_numerator = object->attributed_damage * 100;
        if (damage_capacity == 0)
            trap(7);
        if (damage_capacity == 0xFFFFFFFF && percent_numerator == 0x80000000)
            trap(0x5D);
        if ((sint32)((uint32)((sint64)(sint32)percent_numerator / (sint32)damage_capacity)) >= 31)
        {
            player = object_pool.player;
            object->target.object = player;
            player_generation = player->generation;
            object->flags |= 0x10000000;
            object->update = (OBJECT_CALLBACK){maneuver_update_combat, NULL, NULL};
            object->target.generation = (uint16)player_generation;
        }
    }
shield_response:
    if (saved_shield != object->shield)
    {
        if (hit_kind != 1 && hit_kind != 3 && hit_kind != 0x66 && projectile != NULL)
        {
            owner = projectile->owner;
            if (owner != NULL)
            {
                if ((uint32)owner->generation == (uint32)projectile->owner_id)
                {
                    owner_kind = owner->kind;
                    gameplay_scratch = owner_kind;
                    if (owner_kind == 0x66)
                    {
                        gameplay_scratch = object_pool.player_side;
                    }
                    if ((object->flags & 0x210) == 0x10)
                    {
                        if (gameplay_scratch != object->kind && object->kind == 1)
                        {
                            shield_product = object->shield;
                            shield_product = (shield_product << 3) - shield_product;
                            if ((sint32)shield_product >> 3 < (sint32)script_ships[object->identifier].shield)
                            {
                                name_slot = object->name_slot;
                                hud_queue_ship_message("%s  Is under attack", name_slot);
                                object->flags |= 0x200;
                            }
                        }
                    }
                }
            }
        }
        if ((sint32)object->shield <= 0)
        {
            if (training.active == 0)
            {
                if ((object->flags & 0x10) != 0)
                {
                    name_slot = object->name_slot;
                    hud_queue_ship_message("%s  shields down", name_slot);
                    object->shield = 0;
                    goto shield_sound;
                }
                if (script_ships[object->identifier].category == 1 && sound_scene.shield_reported == 0)
                {
                    if (random_between(0, 100) < 25)
                    {
                        if (stream_slots.active->state == 0)
                        {
                            clip_offset = random_between(0, 6);
                            clip_bases = shield_clips;
                            clip_id = clip_bases[object->radio_variant] + clip_offset;
                            gameplay_scratch = clip_id;
                            stream_request_voice(stream_clip(&scene_state.mission_sector_idx, clip_id), &audio_settings.voice, 1, 0, NULL);
                            sound_scene.shield_reported = 1;
                        }
                    }
                }
            }
            object->shield = 0;
        }
    shield_sound:;
        sound_play_at_listener(&object->motion.pos, 3, camera_state.active);
    }
    if (saved_hull == object->hull && saved_shield == object->shield)
        return;
    if (other != NULL && (other->flags & 4) != 0)
    {
        object->hull = saved_hull;
        object->shield = saved_shield;
    }
    owner = object->attacker.object;
    if (owner != NULL && (owner->flags & 0x100) != 0)
    {
        hull_left = object->hull;
        if (saved_hull != hull_left)
        {
            object->damage_taken = (uint16)(object->damage_taken + saved_hull - hull_left);
        }
        if (saved_shield != object->shield)
        {
            object->damage_taken = (uint16)(object->damage_taken + saved_shield - object->shield);
        }
    }
    damage_limit = object->player_damage_limit;
    if ((sint32)damage_limit > 0)
    {
        owner = object->attacker.object;
        player = object_pool.player;
        damage_limit -= profile->shield + profile->hull + profile->sensor;
        object->player_damage_limit = damage_limit;
        if (owner != player)
        {
            health_term0 = object->hull;
            health_term1 = object->shield;
        }
        else
        {
            health_term0 = object->shield;
            health_term1 = object->hull;
        }
        if ((sint32)(health_term0 + health_term1) < (sint32)damage_limit)
        {
            object->hull = saved_hull;
            object->shield = saved_shield;
        }
        return;
    }
    if ((sint32)object->hull > 0)
    {
        if (object->kind == 0x6A)
            goto hull_sound;
        if (object->identifier == (uint32)mining_ship)
        {
            game_emit_vel_fragments(hit_pos, hit_vector, random_between(2, 8));
        }
        flags = object->flags;
        if ((flags & 2) != 0)
            goto hull_sound;
        if ((flags & 0x10) != 0)
        {
            if ((sint32)(object->hull << 3) >= (sint32)script_ships[object->identifier].hull)
                goto hull_sound;
            name_slot = object->name_slot;
            hud_queue_ship_message("%s  Hull Critical", name_slot);
            object->flags |= 2;
            goto hull_sound;
        }
        hull_capacity = script_ships[object->identifier].hull;
        if ((sint32)(hull_capacity << 1) < (sint32)object->hull || (sint32)(hull_capacity << 2) >= (sint32)object->hull)
            goto hull_sound;
        if (script_ships[object->identifier].category != 1 || sound_scene.hull_reported != 0)
            goto hull_sound;
        if (random_between(0, 100) >= 65)
            goto hull_sound;
        if (stream_slots.active->state != 0)
            goto hull_sound;
        clip_offset = random_between(0, 7);
        clip_bases = hull_clips;
        clip_id = clip_bases[object->radio_variant] + clip_offset;
        gameplay_scratch = clip_id;
        stream_request_voice(stream_clip(&scene_state.mission_sector_idx, clip_id), &audio_settings.voice, 1, 0, NULL);
        sound_scene.hull_reported = 1;
        goto hull_sound;
    }
    if ((uint32)campaign_progress.result - 1 < 2 && (object->flags & 0x10) != 0)
        object->hull = saved_hull;
    if (game_flight.sequence.control_mode != 0)
    {
        object->hull = saved_hull;
        goto hull_sound;
    }
    if (script_ships[object->identifier].category != 3)
        goto destroyed_with_sound;
    reported = &sound_scene.destruction_reported;
    if (*reported == 0)
    {
        if (object->hit_src.object != object_pool.player)
        {
            if (random_between(0, 100) < 100)
            {
                if (stream_slots.active->state != 0)
                    goto destroyed_with_sound;
                clip_offset = random_between(0, 2);
                voice_idx = object->radio_variant;
                clip_bases = destruction_clips;
                goto play_destruction_clip;
            }
        }
    }
    reported = &sound_scene.player_kill_reported;
    if (*reported != 0)
        goto destroyed_with_sound;
    if (object->hit_src.object != object_pool.player)
        goto destroyed_with_sound;
    if (game_count_small_league_nonplayers() == 0)
        goto destroyed_with_sound;
    if (random_between(0, 100) >= 35)
        goto destroyed_with_sound;
    if (stream_slots.active->state != 0)
        goto destroyed_with_sound;
    clip_offset = random_between(0, 4);
    voice_idx = sound_scene.radio_voice_variant;
    clip_bases = player_kill_clips;
play_destruction_clip:
    clip_id = clip_bases[voice_idx];
    clip_id += clip_offset;
    gameplay_scratch = clip_id;
    stream_request_voice(stream_clip(&scene_state.mission_sector_idx, clip_id), &audio_settings.voice, 1, 0, NULL);
    *reported = 1;
destroyed_with_sound:
    stats_log_destruction(object, other, projectile);
    object_invoke(object->on_death, object);
hull_sound:;
    sound_play_at_listener(&object->motion.pos, 2, camera_state.active);
    return;
destroyed_without_sound:
    stats_log_destruction(object, other, projectile);
callback_without_sound:
    object_invoke(object->on_death, object);
}

static void game_update_sensor_recovery(GAME_OBJECT *recovery_task)
{
    GAME_OBJECT *object;
    uint32 recovery_progress;
    FUNCTION_MARKER(0x8009F944, "GAME.OVL");
    object = recovery_task->task_target.object;
    if (object->kind == 0 || (sint32)object->sensor <= 0)
        goto recovery_remove;
    recovery_progress = recovery_task->action.sensor.accumulated;
    recovery_progress += recovery_task->action.sensor.recovery_inc;
    recovery_task->action.sensor.accumulated = recovery_progress;
    if ((recovery_progress & 0xFF00) != 0)
    {
        recovery_task->action.sensor.accumulated = recovery_progress & 255;
        object->sensor += 1;
    }
    if ((sint32)object->sensor < (sint32)script_ships[object->identifier].sensor)
        return;
recovery_remove:
    object_mark_for_removal(recovery_task);
}

static void game_update_tmp_sensor_damage(GAME_OBJECT *object)
{
    GAME_OBJECT *recovery_task;
    uint32 flags, ticks_left;
    FUNCTION_MARKER(0x8009F84C, "GAME.OVL");
    game_update_object_state(object);
    game_update_object_movement(object);
    if ((object->flags & 0x40010) == 0x40010)
        return;
    ticks_left = object->action_timer - 1;
    object->action_timer = ticks_left;
    if ((sint32)ticks_left > 0)
        return;
    object->sensor = 1;
    object->on_contact = (OBJECT_CALLBACK){maneuver_handle_contact, NULL, NULL};
    flags = object->flags;
    object->sensor_damage_ticks = 0;
    object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
    if ((flags & 0x00400000) != 0)
        object->flags = flags ^ 0x00400000;
    flags = object->flags;
    if ((flags & 0x00080000) != 0)
        object->flags = flags ^ 0x00080000;
    recovery_task = object_create(0, 0, 0, 0, 0);
    recovery_task->update = (OBJECT_CALLBACK){game_update_sensor_recovery, NULL, NULL};
    recovery_task->task_target.object = object;
    recovery_task->task_target.generation = object->generation;
    recovery_task->action.sensor.recovery_inc = 50;
    recovery_task->action.sensor.accumulated = 0;
    recovery_task->kind = 0x74CBB1;
}

static void game_update_permanent_sensor_damage(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x8009F9F8, "GAME.OVL");
    object->motion.desired_speed = 0;
    game_update_object_state(object);
    game_update_object_movement(object);
}

void game_apply_sensor_damage(GAME_OBJECT *object, sint32 damage)
{
    GAME_OBJECT *attacker;
    uint32 flags, sensor_health, name_slot;
    FUNCTION_MARKER(0x8009F5C4, "GAME.OVL");
    flags = object->flags;
    if ((flags & 0x400) != 0)
        return;
    if (object->kind == 0x6A)
        return;
    if ((flags & 16) == 0 && (sint32)object->sensor <= 0)
        return;
    object->sensor_damage_ticks = 180;
    sensor_health = object->sensor;
    flags = object->flags;
    sensor_health -= (uint32)(sint32)(sint16)damage;
    object->sensor = sensor_health;
    if ((flags & 0x40000000) != 0)
        return;
    if ((flags & 0x40800000) != 0)
        return;
    if ((flags & 0x00400000) != 0)
    {
        if ((sint32)script_ships[object->identifier].sensor >= (sint32)((sint32)object->sensor < 0 ? 0 - object->sensor : object->sensor))
            return;
        object->flags = flags | 0x40002000;
        object->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
        name_slot = object->name_slot;
        hud_queue_ship_message("%s- has suffered Permanent Sensor Damage", name_slot);
        object->update = (OBJECT_CALLBACK){game_update_permanent_sensor_damage, NULL, NULL};
        return;
    }
    if ((sint32)object->sensor > 0)
        return;
    object->sensor = 0;
    object->action_timer = ((object->flags & 16) != 0 ? 900 : 600);
    flags = object->flags;
    object->update = (OBJECT_CALLBACK){game_update_tmp_sensor_damage, NULL, NULL};
    if ((flags & 16) != 0)
    {
        object->motion.desired_speed = 0;
    }
    else
    {
        object->motion.desired_speed = (sint32)script_ships[object->identifier].speed >> 2;
    }
    object->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object_reset_task_and_bay(object);
    object->flags |= 0x00482000;
    name_slot = object->name_slot;
    hud_queue_ship_message("%s- Sensor currently offline", name_slot);
    attacker = object->attacker.object;
    if (attacker == object_pool.player && (object->flags & 16) != 0)
        hud_queue_message("Continue EMP attack to disable permanently");
}
