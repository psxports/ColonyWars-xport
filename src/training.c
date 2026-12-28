#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

void game_update_flight_training(GAME_OBJECT *lesson)
{
    GAME_OBJECT *category_head, *training_drone, *player, *next_candidate, *warp_trigger;
    uint32 drone_found, warning_id, recovery_id, category_idx, angle_error, warning_delay, lost_frames, loss_count;
    uint32 drone_x, player_x, player_y;
    sint32 drone_step;
    static const uint32 categories[2] = {3, 1};
    FUNCTION_MARKER(0x800E8228, "GAME.OVL");
    drone_found = 0;
    warning_id = 0;
    recovery_id = 0;
    category_head = object_lookup(3);
    col_check_grp(category_head, object_pool.player, 0, 1, 0);
    category_head = object_lookup(1);
    col_check_grp(category_head, object_pool.player, 0, 1, 0);
    game_reset_player_ring_limits();
    warp_refill_ships();
    if (training.pursuit_stopped == 1)
        return;
    if (training.drone == NULL)
    {
        for (category_idx = 0; category_idx < 2; ++category_idx)
        {
            category_head = object_lookup(categories[category_idx]);
            training.drone = category_head;
            if (category_head != NULL)
            {
                for (;;)
                {
                    training_drone = training.drone;
                    if ((sint16)training_drone->intelligence == 3)
                    {
                        drone_found = 1;
                        break;
                    }
                    next_candidate = training_drone->category_next;
                    training.drone = next_candidate;
                    if (next_candidate == NULL)
                        break;
                }
            }
            if (drone_found == 1)
                break;
        }
        training_drone = training.drone;
        if (training_drone != NULL)
            training_drone->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
        training.drone_detached = 0;
        if (training_drone == NULL)
            return;
    }
    training_drone = training.drone;
    if (training_drone->update.run == warp_update_ship_departure)
    {
        radio_request_message(0x153, "Well done. You have passed your flight training. Now move on to combat training missions.");
        training_drone = training.drone;
        training_drone->update = (OBJECT_CALLBACK){warp_update_drone_departure, NULL, NULL};
        training_drone = training.drone;
        training_drone->action_state = 0;
        training_drone = training.drone;

        drone_step = vector_len_approx((sint32)(training_drone->motion.prev_pos.vx - training_drone->motion.coords[0]), (sint32)(training_drone->motion.prev_pos.vy - training_drone->motion.coords[1]), (sint32)(training_drone->motion.prev_pos.vz - training_drone->motion.coords[2]));
        training_drone = training.drone;
        training_drone->motion.speed = drone_step;
        warp_trigger = object_create(0, 0, 0, 0, 0);
        warp_trigger->update = (OBJECT_CALLBACK){warp_reuse_drone_gate, NULL, NULL};
        training.pursuit_stopped = 1;
        goto emit_messages;
    }
    player = object_pool.player;
    drone_x = training_drone->motion.coords[0];
    player_x = player->motion.coords[0];
    player_y = player->motion.coords[1];
    training.warning_delay -= 1;

    target_set_relative_angles(player, drone_x - player_x, training_drone->motion.coords[1] - player_y, training_drone->motion.coords[2] - player->motion.coords[2]);
    angle_error = target_geometry.yaw;
    if ((sint32)angle_error < 0)
        angle_error = 0 - angle_error;
    if ((sint32)angle_error >= 512)
        goto drone_lost;
    angle_error = target_geometry.pitch;
    if ((sint32)angle_error < 0)
        angle_error = 0 - angle_error;
    if ((sint32)angle_error >= 512 || (sint32)target_geometry.distance > 150000)
        goto drone_lost;
    if (lesson->action.training.phase == 2)
    {
        loss_count = lesson->action.training.count;
        if (loss_count == 2)
            recovery_id = 1;
        else if (loss_count == 3)
            recovery_id = 2;
    }
    training.consecutive_lost_frames = 0;
    lesson->action.training.phase = 0;
    goto emit_messages;
drone_lost:
    lost_frames = training.consecutive_lost_frames;
    warning_delay = training.warning_delay;
    ++lost_frames;
    training.consecutive_lost_frames = lost_frames;
    training.lost_frames_since_warning += 1;
    if ((sint32)warning_delay > 0)
        goto emit_messages;
    if (training.warning_phase == 0)
    {
        if (lesson->action.training.phase == 0 && (sint32)lost_frames >= 61)
        {
            loss_count = lesson->action.training.count;
            lesson->action.training.phase = 1;
            lesson->action.training.count = loss_count + 1;
        }
        if (lesson->action.training.phase != 1)
            goto emit_messages;
        loss_count = lesson->action.training.count;
        switch (loss_count)
        {
            case 1:
                warning_id = 1;
                lesson->action.training.phase = 2;
                break;
            case 2:
                warning_id = 2;
                lesson->action.training.phase = 2;
                break;
            case 3:
                warning_id = 3;
                lesson->action.training.phase = 2;
                break;
            case 4:
                warning_id = 5;
                lesson->action.training.phase = 2;
                break;
            default:
                break;
        }
    }
    else if (training.warning_phase == 1 || training.warning_phase == 2)
    {
        if ((sint32)training.warning_frames >= (training.warning_phase == 1 ? 600 : 450))
            warning_id = 4;
        training.warning_frames += 1;
    }
emit_messages:
    switch (warning_id)
    {
        case 1:
            radio_request_message(0x14B, "The drone is moving beyond your visible range. Catch up with it now.");
            training.warning_delay = 240;
            lesson->action.training.phase = 0;
            break;
        case 2:
            radio_request_message(0x14C, "You have lost sight of the drone. The drone will remain stationary until you relocate it.");
            training_drone = training.drone;
            training_drone->update = (OBJECT_CALLBACK){warp_resume_ship_task, NULL, NULL};
            radio_request_message(0x14D, "You have 10 seconds to relocate the drone or this training mission will be aborted.");
            training.warning_delay = 300;
            training.warning_phase = 1;
            training.warning_frames = 0;
            break;
        case 3:
            training_drone = training.drone;
            training_drone->update = (OBJECT_CALLBACK){warp_resume_ship_task, NULL, NULL};
            radio_request_message(0x14D, "You have 10 seconds to relocate the drone or this training mission will be aborted.");
            training.warning_delay = 300;
            training.warning_phase = 2;
            training.warning_frames = 0;
            break;
        case 4:
        case 5:
            radio_request_message(warning_id == 4 ? 0x151 : 0x152, warning_id == 4 ? "Mission aborted." : "Drone lost. Mission aborted.");
            training.pursuit_active = 0;
            training.pursuit_stopped = 1;
            break;
        default:
            break;
    }
    if (warning_id != 0)
        training.lost_frames_since_warning = 0;
    if (recovery_id == 1)
    {
        radio_request_message(0x150, "Well done. Now keep the drone visible and in range as it maneuvers towards the jumpgate.");
        training_drone = training.drone;
        training.warning_phase = 0;
        training.warning_frames = 0;
        training.warning_delay = 300;
        training_drone->action.training.phase = 1;
    }
    else if (recovery_id == 2)
    {
        training_drone = training.drone;
        training_drone->action.training.phase = 1;
        radio_request_message(0x14F, "Drone relocated.");
        training.warning_phase = 0;
        training.warning_frames = 0;
    }
}

static void game_announce_training_targets(sint32 target_count)
{
    uint32 voice_id;
    char count_text[32];
    const char *caption;
    FUNCTION_MARKER(0x800E88F8, "GAME.OVL");
    if (target_count >= 2)
    {
        sprintf(count_text, "%d targets remaining", target_count);
        caption = count_text;
        switch (target_count)
        {
            case 2:
                voice_id = 0x16A;
                break;
            case 3:
                voice_id = 0x16B;
                break;
            case 4:
                voice_id = 0x16C;
                break;
            case 5:
                voice_id = 0x16D;
                break;
            default:
                return;
        }
    }
    else
    {
        if (target_count != 1)
            return;
        caption = "1 target remaining.";
        voice_id = 0x169;
    }
    radio_request_message(voice_id, caption);
}

void game_update_shield_target_training(GAME_OBJECT *lesson)
{
    const uint32 categories[2] = {3, 1};
    GAME_OBJECT *target;
    uint32 category_idx, target_count, targets_left;
    FUNCTION_MARKER(0x800E89D0, "GAME.OVL");
    game_reset_player_ring_limits();
    warp_refill_category(1);
    if ((sint32)training.completion > 0)
        return;
    if (training.shield_targets_initialized == 0)
    {
        for (category_idx = 0; category_idx < 2; ++category_idx)
        {
            target = object_lookup(categories[category_idx]);
            while (target != NULL)
            {
                if ((sint16)target->intelligence == 3 && (sint32)target->shield <= 0)
                    target->training_hit = 0x10;
                target = target->category_next;
            }
        }
        training.shield_targets_initialized = 1;
    }
    for (category_idx = 0; category_idx < 2; ++category_idx)
    {
        target = object_lookup(categories[category_idx]);
        while (target != NULL)
        {
            if ((sint16)target->intelligence == 3)
            {
                if ((uint32)target->training_hit == 1)
                {
                    radio_request_message(0x155, "That target has shields, use your anti-shield laser to remove them.");
                    target->training_hit = 2;
                }
                if ((uint32)target->training_hit == 4)
                {
                    radio_request_message(0x156, "Now change back to conventional lasers to destroy target.");
                    target->training_hit = 0x10;
                }
            }
            target = target->category_next;
        }
    }
    target_count = 0;
    target = object_lookup(3);
    while (target != NULL)
    {
        target = target->category_next;
        ++target_count;
    }
    if (training.prev_target_count == 0xFFFFFFFF || (sint32)training.prev_target_count < (sint32)target_count)
        training.prev_target_count = target_count;
    if ((sint32)target_count < (sint32)training.prev_target_count)
    {
        targets_left = lesson->action.training.count - 1;
        lesson->action.training.count = targets_left;
        if (targets_left == 0)
        {
            radio_request_message(0x159, "All targets destroyed. Head towards jumpgate to conclude the mission.");
            training.completion = 2;
        }
        else if ((sint32)targets_left > 0)
        {
            game_announce_training_targets((sint32)targets_left);
        }
        training.prev_target_count = target_count;
    }
}

void game_update_missile_target_training(GAME_OBJECT *lesson)
{
    GAME_OBJECT *target;
    uint32 target_count, fleet_count, drone_count, targets_left;
    FUNCTION_MARKER(0x800E8C6C, "GAME.OVL");
    training.missile_frames += 1;
    game_reset_player_ring_limits();
    warp_refill_category(1);
    if (training.completion == 1)
        return;
    if (player_weapons.secondary.state == 6 || player_weapons.secondary.state == 4)
    {
        if (training.missile_search_message == 0 && (sint32)training.missile_frames >= 601)
        {
            radio_request_message(0x15F, "Target located. Keep it in the center of your HUD to obtain lock.");
            training.missile_search_message = 1;
        }
    }
    if (player_weapons.secondary.state == 5 && training.missile_lock_message == 0 && (sint32)training.missile_frames >= 601)
    {
        radio_request_message(0x160, "Target locked. Fire when ready.");
        training.missile_lock_message = 1;
    }
    target_count = 0;
    fleet_count = 0;
    drone_count = 0;
    target = object_lookup(3);
    while (target != NULL)
    {
        if ((target->flags & 0x10) != 0)
            ++fleet_count;
        else
            ++drone_count;
        target = target->category_next;
        ++target_count;
    }
    if ((sint32)target_count > 0 && fleet_count == 0 && training.fleet_cleared == 0)
    {
        if ((sint32)training.missile_frames >= 601)
        {
            radio_request_message(0x165, "Fleet craft destroyed. Clear vicinity of remaining drone craft.");
        }
        training.fleet_cleared = 1;
    }
    if ((sint32)target_count > 0 && drone_count == 0 && training.drones_cleared == 0)
    {
        if ((sint32)training.missile_frames >= 601)
        {
            radio_request_message(0x166, "All drones destroyed. Now target the fleet craft.");
        }
        training.drones_cleared = 1;
    }
    if (training.prev_target_count == 0xFFFFFFFF || (sint32)training.prev_target_count < (sint32)target_count)
        training.prev_target_count = target_count;
    if ((sint32)target_count < (sint32)training.prev_target_count)
    {
        targets_left = lesson->action.training.count - 1;
        lesson->action.training.count = targets_left;
        if (targets_left == 0)
        {
            radio_request_message(0x167, "All craft destroyed. Mission and training complete. Report for duty.");
            training.completion = 1;
        }
        else if ((sint32)targets_left > 0 && (sint32)training.missile_frames >= 601)
        {
            game_announce_training_targets((sint32)targets_left);
        }
        training.prev_target_count = target_count;
    }
}
