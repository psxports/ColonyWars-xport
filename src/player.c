#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static uint32 player_copy_view_pose(void)
{
    GAME_OBJECT *player, *view;
    uint32 player_z;
    player = object_pool.player;
    view = object_pool.player_view;
    view->rot.m[0][0] = (sint16)((uint32)((uint16)player->rot.m[0][0]));
    view->rot.m[0][1] = (sint16)((uint32)((uint16)player->rot.m[1][0]));
    view->rot.m[0][2] = (sint16)((uint32)((uint16)player->rot.m[2][0]));
    view->rot.m[1][0] = (sint16)((uint32)((uint16)player->rot.m[0][1]));
    view->rot.m[1][1] = (sint16)((uint32)((uint16)player->rot.m[1][1]));
    view->rot.m[1][2] = (sint16)((uint32)((uint16)player->rot.m[2][1]));
    view->rot.m[2][0] = (sint16)((uint32)((uint16)player->rot.m[0][2]));
    view->rot.m[2][1] = (sint16)((uint32)((uint16)player->rot.m[1][2]));
    view->rot.m[2][2] = (sint16)((uint32)((uint16)player->rot.m[2][2]));
    view->motion.coords[0] = player->motion.coords[0];
    view->motion.coords[1] = player->motion.coords[1];
    player_z = player->motion.coords[2];
    view->motion.coords[2] = player_z;
    return player_z;
}

uint32 player_sync_view(void)
{
    FUNCTION_MARKER(0x80078C00, "GAME.OVL");
    return player_copy_view_pose();
}

static uint32 player_draw_view(GAME_OBJECT *unused_object)
{
    const MODEL_GEOMETRY *mesh;
    GAME_OBJECT *player, *view;
    uint32 craft_idx, model_idx, draw_result;
    FUNCTION_MARKER(0x80078A2C, "GAME.OVL");
    if ((sint32)camera_state.mode < 4 || game_flight.sequence.player_hidden != 0)
        return 1;
    if (game_flight.sequence.control_mode == 0)
    {
        player_copy_view_pose();
    }
    craft_idx = game_flight.craft_idx;
    view = object_pool.player_view;
    view->model_idx = game_flight.craft_models[craft_idx];
    model_idx = game_flight.craft_models[craft_idx];
    XASSERT(model_idx < MODEL_CAPACITY);
    mesh = &model_table.recs[model_idx].mesh;
    view->draw_prims = (OBJECT_CALLBACK){object_draw_prims, NULL, NULL};
    view->mesh = mesh;
    draw_result = object_draw_visible(view);
    if (mission_state.controls_enabled != 0)
    {
        player = object_pool.player;
        if (player->update.run != game_update_boundary_autopilot)
        {
            view = object_pool.player_view;
            view->motion.speed = player->motion.speed;
        }
    }
    engine_draw_player(object_pool.player_view);
    return draw_result;
}

static void player_free_view(void)
{
    GAME_OBJECT *view;
    uint32 reservation;
    FUNCTION_MARKER(0x80078ED4, "GAME.OVL");
    reservation = object_pool.player_view->engines[0].reservation;
    if (reservation != 0)
        heap_free(reservation);
    view = object_pool.player_view;
    reservation = view->engines[1].reservation;
    view->engines[0].reservation = 0;
    if (reservation != 0)
        heap_free(reservation);
    view = object_pool.player_view;
    reservation = view->engines[2].reservation;
    view->engines[1].reservation = 0;
    if (reservation != 0)
        heap_free(reservation);
    view = object_pool.player_view;
    view->engines[2].reservation = 0;
    object_mark_for_removal(view);
}

uint32 player_init_objects(void)
{
    GAME_OBJECT *player, *view, *identity_player;
    uint32 shield, reservation;
    sint32 view_mode;
    FUNCTION_MARKER(0x80078CA0, "GAME.OVL");
    object_pool.player_side = (sint16)(((uint32)campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16) == 0x30007 ? 3 : 1);
    player = object_create(1, 0, 0, 0, object_pool.player_side);
    god_mode = 0;
    object_pool.player = player;
    view = object_create(0, 0, 0, 0, 0);
    object_pool.player_view = view;
    view->next_part = NULL;
    view->render.scale_shift = -3;
    player->kind = 102;
    player->identifier = 102;
    identity_player = object_pool.player;
    player->flags = 8192;
    player->on_hit = game_handle_player_projectile_hit;
    player->update = (OBJECT_CALLBACK){player_update, NULL, NULL};
    player->draw = (OBJECT_CALLBACK){NULL, player_draw_view, NULL};
    player->render.scale_shift = 0;
    player->col_mode = 1;
    player->motion.acceleration.vx = 0;
    player->motion.acceleration.vy = 0;
    player->motion.acceleration.vz = 0;
    player->render.camera_x = 0;
    player->render.camera_y = 0;
    player->render.camera_z = 0;
    player->stationary_ticks = 0;
    player->link_cooldown = 0;
    player->remove = (OBJECT_CALLBACK){NULL, NULL, player_free_view};
    player->hull = player_defaults.hull;
    shield = player_defaults.shield;
    player->damage_src = DAMAGE_SMALL_SHIP;
    player->shield = shield;
    matrix_set_identity(&identity_player->rot);
    player = object_pool.player;
    player->motion.angles[OBJECT_YAW] = 0;
    player->motion.angles[OBJECT_PITCH] = 0;
    player->motion.angles[OBJECT_ROLL] = 0;
    matrix_copy_rot(&camera_state.view, &player->rot);
    view_mode = (sint16)disp_options.view_mode;
    if (view_mode == 0)
    {
        camera_state.mode = 3;
        game_flight.cockpit_enabled = 1;
    }
    else if (view_mode == 1)
    {
        camera_state.mode = 3;
        game_flight.cockpit_enabled = 0;
    }
    else
    {
        player = object_pool.player;
        camera_state.mode = 4;
        game_flight.cockpit_enabled = 0;
        camera_state.subject.object = player;
        camera_state.subject.loading = NULL;
    }
    reservation = heap_alloc_back(36);
    view = object_pool.player_view;
    view->engines[0].reservation = reservation;
    view->engines[0].intensity = 0;
    reservation = heap_alloc_back(36);
    view = object_pool.player_view;
    view->engines[1].reservation = reservation;
    view->engines[1].intensity = 0;
    reservation = heap_alloc_back(36);
    view = object_pool.player_view;
    view->engines[2].reservation = reservation;
    view->engines[2].intensity = 0;
    return reservation;
}

static uint32 player_target_obstructed(GAME_OBJECT *target)
{
    GAME_OBJECT *player, *object;
    sint32 target_distance;
    FUNCTION_MARKER(0x80079D30, "GAME.OVL");
    if (target == NULL)
        return 0;
    player = object_pool.player;
    target_distance = vector_len_approx((sint32)(target->motion.coords[0] - player->motion.coords[0]), (sint32)(target->motion.coords[1] - player->motion.coords[1]), (sint32)(target->motion.coords[2] - player->motion.coords[2]));
    object = object_lookup(1);
    while (object != NULL)
    {
        if ((object->flags & 0x10) != 0)
        {
            target_measure_angles(object_pool.player, object, 0);
            if ((sint32)target_geometry.distance <= 199999 && (sint32)target_geometry.distance < target_distance && (sint32)target_geometry.yaw_mag < 560 && (sint32)target_geometry.pitch_mag < 560)
            {
                sound_play_sample(17);
                return 1;
            }
        }
        object = object->category_next;
    }
    return 0;
}

static void player_docking_noop(void)
{
    FUNCTION_MARKER(0x8007C724, "GAME.OVL");
    /* Original body is only jr ra and its nop delay */
}

static void player_finish_exit(void)
{
    uint32 follow;
    follow = game_flight.sequence.follow;
    scene_state.exit_code = 3;
    if (follow == 0)
        camera_state.mode = 3;
    if (follow == 1)
        camera_state.mode = 4;
}

static void player_update_radial_exit(void)
{
    VECTOR up, translation;
    GAME_OBJECT *view;
    uint32 speed, view_x, view_z, product_y, product_z, frames;
    sint32 speed_inc;
    FUNCTION_MARKER(0x8007C2D4, "GAME.OVL");
    view = object_pool.player_view;
    up.vx = view->rot.m[0][1];
    up.vy = view->rot.m[1][1];
    up.vz = view->rot.m[2][1];
    object_basis_from_vectors(&game_flight.sequence.dir, &up, view);
    speed = game_flight.sequence.speed;
    view_x = (uint32)game_flight.sequence.view_pos.vx + (uint32)((sint32)(game_flight.sequence.dir.vx * speed) >> 12);
    game_flight.sequence.view_pos.vx = view_x;
    game_flight.sequence.view_pos.vy = (uint32)game_flight.sequence.view_pos.vy + (uint32)((sint32)(game_flight.sequence.dir.vy * speed) >> 12);
    view_z = game_flight.sequence.view_pos.vz;
    view = object_pool.player_view;
    view_z += (uint32)((sint32)(game_flight.sequence.dir.vz * speed) >> 12);
    game_flight.sequence.view_pos.vz = view_z;
    view->motion.coords[0] = view_x;
    view->motion.coords[1] = game_flight.sequence.view_pos.vy;
    view->motion.coords[2] = game_flight.sequence.view_pos.vz;
    product_y = game_flight.sequence.dir.vy * speed;
    product_z = game_flight.sequence.dir.vz * speed;
    translation.vx = (sint32)(game_flight.sequence.dir.vx * speed) >> 13;
    translation.vy = (sint32)product_y >> 13;
    translation.vz = (sint32)product_z >> 13;
    camera_apply_translation(&translation);
    camera_set_up(0u - up.vx, 0u - up.vy, 0u - up.vz);
    frames = game_flight.sequence.frames - 1;
    game_flight.sequence.frames = frames;
    if (frames == 75)
        game_attach_object_trail(object_pool.player_view, 2);
    if ((sint32)game_flight.sequence.frames <= 0)
    {
        player_finish_exit();
    }
    speed = game_flight.sequence.speed;
    speed_inc = (sint32)speed >> 2;
    if (speed_inc <= 0)
        speed_inc = 1;
    speed += speed_inc;
    game_flight.sequence.speed = speed;
    if ((sint32)speed >= 2049)
        game_flight.sequence.speed = 2048;
}

static void player_update_warp_exit(void)
{
    VECTOR up;
    uint32 dir_x, dir_y, dir_z, speed, lateral_speed;
    GAME_OBJECT *view;
    uint32 view_x, frames;
    FUNCTION_MARKER(0x8007C504, "GAME.OVL");
    dir_x = game_flight.sequence.dir.vx;
    speed = game_flight.sequence.speed;
    dir_y = game_flight.sequence.dir.vy;
    dir_z = game_flight.sequence.dir.vz;
    lateral_speed = game_flight.sequence.lateral_speed;
    view = object_pool.player_view;
    up.vx = view->rot.m[0][1];
    up.vy = view->rot.m[1][1];
    up.vz = view->rot.m[2][1];
    view_x = (uint32)game_flight.sequence.view_pos.vx + (uint32)((sint32)(dir_x * speed) >> 12);
    game_flight.sequence.view_pos.vx = view_x;
    game_flight.sequence.view_pos.vy = (uint32)game_flight.sequence.view_pos.vy + (uint32)((sint32)(dir_y * speed) >> 12);
    game_flight.sequence.view_pos.vz = (uint32)game_flight.sequence.view_pos.vz + (uint32)((sint32)(dir_z * speed) >> 12);
    game_flight.sequence.focus.vx = (uint32)game_flight.sequence.focus.vx + (uint32)((sint32)(dir_x * lateral_speed) >> 12);
    game_flight.sequence.focus.vy = (uint32)game_flight.sequence.focus.vy + (uint32)((sint32)(dir_y * lateral_speed) >> 12);
    game_flight.sequence.focus.vz = (uint32)game_flight.sequence.focus.vz + (uint32)((sint32)(dir_z * lateral_speed) >> 12);
    view->motion.coords[0] = view_x;
    game_flight.sequence.speed = speed + 5;
    view->motion.coords[1] = game_flight.sequence.view_pos.vy;
    frames = game_flight.sequence.frames;
    view->motion.coords[2] = game_flight.sequence.view_pos.vz;
    if ((sint32)frames >= 361)
    {
        game_flight.sequence.lateral_speed = lateral_speed + 5;
    }
    else if (video_standard != 0)
    {
        if ((sint32)lateral_speed > 0)
            game_flight.sequence.lateral_speed = lateral_speed - 3;
    }
    else if ((sint32)lateral_speed > 0)
    {
        game_flight.sequence.lateral_speed = lateral_speed - 5;
    }
    game_flight.sequence.frames -= 1;
    camera_set_up(0u - up.vx, 0u - up.vy, 0u - up.vz);
    if ((sint32)game_flight.sequence.frames <= 0)
    {
        player_finish_exit();
    }
}

static void player_update_sequence(void)
{
    FUNCTION_MARKER(0x8007CCD4, "GAME.OVL");
    switch ((game_flight.sequence.control_mode))
    {
        case FLIGHT_RADIAL_EXIT:
            player_update_radial_exit();
            break;
        case FLIGHT_DOCKING:
            player_docking_noop();
            break;
        case FLIGHT_WARP_EXIT:
            player_update_warp_exit();
            break;
        case FLIGHT_BEAM_IMPACT:
            mission_state.planet_destroyed = 1;
            flight_update_beam_impact();
            break;
        case FLIGHT_PLANET_EFFECT:
            mission_state.planet_destroyed = 1;
            flight_update_planet_effect();
            break;
        default:
            break;
    }
    scene_update_exit_request();
}

static void player_cycle_weapons(void)
{
    uint32 count, first_slot, sel_slot, next_slot, secondary_state;
    GAME_OBJECT *target;
    do
    {
        if (pads.output[0].pressed[CONTROL_NEXT_PRIMARY] != 0)
        {
            count = player_weapons.primary.count;
            if ((sint32)count > 0)
            {
                sel_slot = player_weapons.primary.sel_slot + 1;
                player_weapons.primary.sel_slot = sel_slot;
                if (player_weapons.primary.state != 2)
                    player_weapons.primary.state = 2;
                first_slot = player_weapons.primary.first_slot;
                if ((sint32)sel_slot >= (sint32)(first_slot + count))
                    player_weapons.primary.sel_slot = first_slot;
                sound_play_sample(18);
                player_weapons.primary_delay = 15;
            }
        }
        sel_slot = player_weapons.primary.sel_slot;
    } while (sel_slot == player_weapons.alternate_primary && sel_slot != 0);
    if (pads.output[0].pressed[CONTROL_NEXT_SECONDARY] != 0)
    {
        count = player_weapons.secondary.count;
        if (count != 0)
        {
            secondary_state = player_weapons.secondary.state;
            game_flight.targeting.sel = NULL;
            if (secondary_state - 4 < 2 || secondary_state == 6 || game_flight.targeting.linked != NULL)
            {
                target = game_flight.targeting.linked;
                player_weapons.secondary.state = 3;
                player_weapons.charge_frames = 0;
                if (target != NULL)
                {
                    if ((target->flags & 0x40000) != 0)
                        target->flags ^= 0x40000;
                    game_flight.targeting.linked = NULL;
                }
            }
            else
            {
                first_slot = player_weapons.secondary.first_slot;
                sel_slot = player_weapons.secondary.sel_slot;
                do
                {
                    next_slot = player_weapons.secondary.sel_slot + 1;
                    player_weapons.secondary.sel_slot = next_slot;
                    if ((sint32)next_slot >= (sint32)(first_slot + count))
                        player_weapons.secondary.sel_slot = first_slot;
                    if (player_weapons.slots[player_weapons.secondary.sel_slot].ammunition != 0)
                    {
                        sound_play_sample(18);
                        player_weapons.secondary.state = 2;
                        break;
                    }
                } while (sel_slot != player_weapons.secondary.sel_slot);
            }
        }
    }
}

static void player_update_primary(void)
{
    uint32 slot_idx, count, sel_slot, standard, pal_step, heat, first_slot, primary_held;
    WEAPON_SLOT *weapon;
    WEAPON_FIRE fire_weapon;
    slot_idx = player_weapons.primary.first_slot;
    count = player_weapons.primary.count;
    if ((sint32)slot_idx < (sint32)(slot_idx + count))
    {
        weapon = &player_weapons.slots[slot_idx];
        standard = video_standard;
        pal_step = weapon_pal_step;
        sel_slot = player_weapons.primary.sel_slot;
        do
        {
            weapon->cooldown -= 1;
            if (standard != 0)
                weapon->cooldown -= pal_step;
            if ((sint32)weapon->cooldown < 0)
                weapon->cooldown = 0;
            if (slot_idx != sel_slot)
            {
                heat = weapon->heat;
                if ((sint32)heat > 0)
                {
                    heat -= weapon->cool_down;
                    weapon->heat = heat;
                    if (standard != 0 && pal_step != 0)
                        weapon->heat = heat - weapon->cool_down;
                }
                if ((sint32)weapon->heat < 0)
                    weapon->heat = 0;
            }
            first_slot = player_weapons.primary.first_slot;
            count = player_weapons.primary.count;
            ++slot_idx;
            ++weapon;
        } while ((sint32)slot_idx < (sint32)(first_slot + count));
    }
    primary_held = pads.output[0].held[CONTROL_FIRE_PRIMARY];
    if (primary_held == 0)
        player_weapons.primary_delay = 0;
    if ((sint32)player_weapons.primary_delay > 0)
        player_weapons.primary_delay -= 1;
    if ((sint32)player_weapons.primary.count > 0 && player_weapons.primary_delay == 0)
    {
        if (primary_held != 0 && camera_state.alternate_follow != 1)
        {
            sel_slot = player_weapons.primary.sel_slot;
            fire_weapon = player_weapons.slots[sel_slot].fire;
            fire_weapon(sel_slot);
        }
        else
        {
            sel_slot = player_weapons.primary.sel_slot;
            weapon = &player_weapons.slots[sel_slot];
            if (weapon->firing == 1)
            {
                weapon->firing = 0;
                if (weapon->cooldown == 0)
                {
                    weapon->cooldown = weapon->release_delay - weapon_pal_step;
                }
            }
            else
            {
                heat = weapon->heat;
                if ((sint32)heat > 0)
                {
                    standard = video_standard;
                    heat -= weapon->cool_down;
                    weapon->heat = heat;
                    if (standard != 0 && weapon_pal_step != 0)
                        weapon->heat = heat - weapon->cool_down;
                }
                sel_slot = player_weapons.primary.sel_slot;
                weapon = &player_weapons.slots[sel_slot];
                if ((sint32)weapon->heat < 0)
                    weapon->heat = 0;
            }
        }
    }
}

static void player_update_secondary(void)
{
    uint32 sel_slot, charge_ready;
    WEAPON_SLOT *weapon;
    WEAPON_FIRE fire_weapon;
    sint32 lock_mode;
    sel_slot = player_weapons.secondary.sel_slot;
    weapon = &player_weapons.slots[sel_slot];
    if ((sint32)weapon->cooldown > 0)
        weapon->cooldown -= 1;
    if ((sint32)player_weapons.secondary.count <= 0)
        goto secondary_finished;
    if (camera_state.alternate_follow == 1)
    {
        if (pads.output[0].pressed[CONTROL_FIRE_SECONDARY] != 0)
        {
            sel_slot = player_weapons.auxiliary;
            if (player_weapons.slots[sel_slot].ammunition != 0)
            {
                weapons_drop_light_mine(sel_slot);
                if (cheat_enabled[2] == 0)
                {
                    sel_slot = player_weapons.auxiliary;
                    weapon = &player_weapons.slots[sel_slot];
                    weapon->ammunition -= 1;
                }
            }
        }
        if (pads.output[0].pressed[CONTROL_FIRE_PRIMARY] != 0)
            weapons_fire_rear_laser(player_weapons.alternate_primary);
        goto secondary_finished;
    }
    if (pads.output[0].pressed[CONTROL_FIRE_SECONDARY] == 0)
        goto secondary_finished;
    if (player_weapons.secondary.state == 4 || player_weapons.secondary.state - 5 < 2)
        goto charged_secondary;
    sel_slot = player_weapons.secondary.sel_slot;
    weapon = &player_weapons.slots[sel_slot];
    if (weapon->lock_mode == 0 && weapon->cooldown == 0)
    {
        if ((sint32)weapon->ammunition <= 0 || player_target_obstructed(game_flight.targeting.sel) != 0)
            goto secondary_finished;
        sel_slot = player_weapons.secondary.sel_slot;
        fire_weapon = player_weapons.slots[sel_slot].fire;
        fire_weapon(sel_slot);
        if (cheat_enabled[2] == 0)
        {
            sel_slot = player_weapons.secondary.sel_slot;
            weapon = &player_weapons.slots[sel_slot];
            weapon->ammunition -= 1;
        }
        goto secondary_finished;
    }
    sel_slot = player_weapons.secondary.sel_slot;
    weapon = &player_weapons.slots[sel_slot];
    lock_mode = weapon->lock_mode;
    if ((lock_mode == 1 || lock_mode == 2) && (sint32)weapon->ammunition > 0)
    {
        player_weapons.secondary.disp_slot = sel_slot;
        player_weapons.secondary.state = lock_mode == 1 ? 4 : 6;
        sound_play_sample(19);
    }
    goto secondary_finished;

charged_secondary:
    if (pads.output[0].pressed[CONTROL_FIRE_SECONDARY] == 0)
        goto secondary_finished;
    charge_ready = player_weapons.secondary.state == 5;
    if (player_weapons.secondary.state == 6)
    {
        charge_ready = (sint32)player_weapons.charge_limit < (sint32)player_weapons.charge_frames;
    }
    if (charge_ready != 0)
    {
        sel_slot = player_weapons.secondary.sel_slot;
        player_weapons.secondary.state = 3;
        fire_weapon = player_weapons.slots[sel_slot].fire;
        goto fire_charged_secondary;
    }
    if (pads.output[0].pressed[CONTROL_FIRE_SECONDARY] == 0)
        goto secondary_finished;
    if (player_weapons.secondary.state != 4)
        goto secondary_state_captured;
    if (player_weapons.slots[player_weapons.secondary.disp_slot].targeting == 3)
        goto secondary_finished;
    if (player_target_obstructed(game_flight.targeting.sel) != 0)
        goto secondary_finished;
    sel_slot = player_weapons.secondary.sel_slot;
    fire_weapon = player_weapons.slots[sel_slot].fire;
    player_weapons.secondary.state = 3;
    game_flight.targeting.sel = NULL;

fire_charged_secondary:
    fire_weapon(sel_slot);
    if (cheat_enabled[2] == 0)
    {
        sel_slot = player_weapons.secondary.sel_slot;
        weapon = &player_weapons.slots[sel_slot];
        weapon->ammunition -= 1;
    }
    game_flight.targeting.lock_radius = 512;
    player_weapons.charge_frames = 0;

secondary_finished:;
secondary_state_captured:
    if (player_weapons.secondary.state == 6)
        player_weapons.charge_frames += 1;
    else
        player_weapons.charge_frames = 0;
}

static void player_update_penalty(void)
{
    uint32 elapsed;
    if (scene_state.penalty_frame == 0)
        return;
    if ((campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16) == 0x30007)
    {
        if (frame_number - scene_state.penalty_frame < 181 || stream_slots.active->state != 0)
            return;
        scene_state.fleet_sequence = 1;
        scene_state.show_sequence = scene_state.penalty_side == 1 ? scene_state.penalty_side : 0;
        (void)object_pool.player;
        mission_fail();
    }
    else
    {
        elapsed = frame_number - scene_state.penalty_frame;
        if (elapsed == 900)
        {
            radio_request_message(36, "This as an automated destruct warning: Remote self destruct sequence initiated by League command. This craft will self-destruct in 30 seconds.");
        }
        else if (elapsed == 1800)
        {
            (void)object_pool.player;
            scene_state.fleet_sequence = 1;
            scene_state.show_sequence = 1;
            mission_fail();
        }
    }
}

void player_update(GAME_OBJECT *object)
{
    GAME_OBJECT *player, *view;
    uint32 destruction_ticks, displacement, stationary, axis;
    const VECTOR *prev_pos;
    FUNCTION_MARKER(0x80078F64, "GAME.OVL");
    if (cheat_enabled[0] != 0)
    {
        player = object_pool.player;
        player->hull = 10000;
        player->shield = 10000;
    }
    destruction_ticks = game_flight.sequence.destruction_delay;
    if ((sint32)destruction_ticks > 0)
    {
        --destruction_ticks;
        game_flight.sequence.destruction_delay = destruction_ticks;
        if (destruction_ticks == 0)
        {
            view = object_pool.player_view;
            game_flight.targeting.linked = NULL;
            game_emit_destruction_debris(view);
            player = object_pool.player;
            game_flight.sequence.player_hidden = 1;
            player->action_timer = 180;
            player->update = (OBJECT_CALLBACK){scene_update_destruction_delay, NULL, NULL};
        }
    }
    if (game_flight.sequence.control_mode != 0)
        player_update_sequence();
    flight_update_controls(object);
    if (game_flight.sequence.player_hidden != 0 || (sint32)game_flight.sequence.destruction_delay > 0 || game_flight.sequence.control_mode != 0)
        return;
    prev_pos = &object->motion.prev_pos;
    stationary = 1;
    for (axis = 0; axis < 3; ++axis)
    {
        displacement = object->motion.coords[axis] - (axis == 0 ? prev_pos->vx : axis == 1 ? prev_pos->vy : prev_pos->vz);
        if ((sint32)displacement < 0)
            displacement = 0 - displacement;
        if ((sint32)displacement >= 61)
        {
            stationary = 0;
            break;
        }
    }
    if (stationary == 0)
        object->stationary_ticks = 0;
    else
        ++object->stationary_ticks;
    if ((sint32)object->link_cooldown > 0)
        object->link_cooldown -= 1;
    player_cycle_weapons();
    player_update_primary();
    player_update_secondary();
    player_update_penalty();
}

void mission_fail(void)
{
    GAME_OBJECT *player;
    uint32 loss_count, streak;
    sint32 chapter;
    FUNCTION_MARKER(0x8007A7CC, "GAME.OVL");
    if ((sint16)campaign_progress.result != 8)
        campaign_progress.result = (uint16)4;
    mission_state.player_lost = ((uint16)1);
    loss_count = mission_stats.losses[3];
    chapter = (sint16)campaign_progress.cur.chapter;
    mission_state.controls_enabled = ((uint16)0);
    mission_state.events_locked = 1;
    mission_stats.losses[3] = ((uint16)(loss_count + 1));
    if (chapter == 1)
    {
        streak = campaign_stats.failure_streak + 1;
        campaign_stats.failure_streak = ((uint16)streak);
        if ((sint16)streak >= 2)
            scene_state.show_sequence = chapter;
    }
    player = object_pool.player;
    if (player->kind == 102)
    {
        player->on_hit = NULL;
        campaign_stats.ejections += 1;
        object_remove_by_kind(104);
        stream_clear_queue();
        message_init();
        flight_launch_escape_pod();
        scene_state.pod_phase = 0;
    }
}

void target_measure_angles(GAME_OBJECT *observer, GAME_OBJECT *target, uint32 include_reverse)
{
    VECTOR relative, t;
    GAME_OBJECT *player_ship;
    uint32 distance, angle, ty, pitch_abs, tz, reverse_yaw_abs, yaw_abs;
    FUNCTION_MARKER(0x80083780, "GAME.OVL");
    relative.vx = target->motion.coords[0] - observer->motion.coords[0];
    relative.vy = target->motion.coords[1] - observer->motion.coords[1];
    relative.vz = target->motion.coords[2] - observer->motion.coords[2];
    distance = vector_len_approx(relative.vx, relative.vy, relative.vz);
    player_ship = object_pool.player;
    target_geometry.distance = distance;
    if (observer == player_ship)
        ApplyMatrixLV(&observer->rot, &relative, &t);
    else
        matrix_apply_transposed(&observer->rot, &relative, &t);
    angle = ratan2(t.vx, t.vz);
    ty = t.vy;
    tz = t.vz;
    target_geometry.yaw = angle;
    target_geometry.base_yaw = angle;
    if ((sint32)tz < 0)
        tz = 0 - tz;
    angle = ratan2((sint32)(0 - ty), (sint32)tz);
    target_geometry.pitch = angle;
    target_geometry.base_pitch = angle;
    if (include_reverse << 16 != 0)
    {
        relative.vx = 0u - relative.vx;
        relative.vy = 0u - relative.vy;
        player_ship = object_pool.player;
        relative.vz = 0u - relative.vz;
        if (target == player_ship)
            ApplyMatrixLV(&target->rot, &relative, &t);
        else
            matrix_apply_transposed(&target->rot, &relative, &t);
        angle = ratan2(t.vx, t.vz);
        ty = t.vy;
        tz = t.vz;
        target_geometry.reverse_yaw = angle;
        if ((sint32)tz < 0)
            tz = 0 - tz;
        angle = ratan2((sint32)(0 - ty), (sint32)tz);
        reverse_yaw_abs = target_geometry.reverse_yaw;
        target_geometry.reverse_pitch = angle;
        if ((sint32)angle < 0)
            angle = 0 - angle;
        target_geometry.reverse_pitch_mag = angle;
        if ((sint32)reverse_yaw_abs < 0)
            reverse_yaw_abs = 0 - reverse_yaw_abs;
        target_geometry.reverse_yaw_mag = reverse_yaw_abs;
    }
    yaw_abs = target_geometry.base_yaw;
    pitch_abs = target_geometry.base_pitch;
    if ((sint32)yaw_abs < 0)
        yaw_abs = 0 - yaw_abs;
    if ((sint32)pitch_abs < 0)
        pitch_abs = 0 - pitch_abs;
    target_geometry.yaw_mag = yaw_abs;
    target_geometry.pitch_mag = pitch_abs;
}
