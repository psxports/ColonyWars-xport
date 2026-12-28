#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static void game_draw_fading_object(GAME_OBJECT *object)
{
    uint32 brightness;
    FUNCTION_MARKER(0x800A5264, "GAME.OVL");
    brightness = object->action.fade.brightness;
    if ((sint32)brightness >= 256)
        brightness = 255;
    render_set_semi_trans(1);
    light_scale_scene(brightness);
    game_draw_scene_object(object);
    light_scale_scene(255);
    render_set_semi_trans(0);
}

void game_update_object_fade_out(GAME_OBJECT *fade_task)
{
    GAME_OBJECT *object;
    uint32 flags, brightness, remaining, arc_idx;
    FUNCTION_MARKER(0x800A5138, "GAME.OVL");
    object = fade_task->task_target.object;
    if (object->kind == 0)
        goto finish_object_fade_out;
    flags = object->flags;
    object->draw = (OBJECT_CALLBACK){game_draw_fading_object, NULL, NULL};
    object->flags = flags | 0x20;
    object->action.fade.brightness = fade_task->action.fade.brightness;
    remaining = fade_task->action_timer - 1;
    fade_task->action_timer = remaining;
    if ((sint32)remaining > 0)
        return;
    for (arc_idx = 0; arc_idx < 3; ++arc_idx)
    {
        uint32 *pair = &fade_task->action.fade.vertices[arc_idx * 2];
        beam_draw_model_arcs(object, pair, pair + 1);
    }
    brightness = fade_task->action.fade.brightness;
    brightness -= fade_task->action.fade.step;
    fade_task->action.fade.brightness = brightness;
    if ((sint32)brightness > 0)
        return;
    if (game_flight.targeting.sel == object)
        game_flight.targeting.sel = NULL;
    flags = object->flags;
    if ((flags & 0x20) != 0)
        object->flags = flags ^ 0x20;
    flags = object->flags;
    object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->flags = flags | 0x8000;
finish_object_fade_out:
    object_invoke(fade_task->remove, fade_task);
}

void game_update_object_fade_in(GAME_OBJECT *object)
{
    uint32 arc_idx, brightness;
    FUNCTION_MARKER(0x800A52D0, "GAME.OVL");
    for (arc_idx = 0; arc_idx < 3; ++arc_idx)
    {
        uint32 *pair = &object->action.fade.vertices[arc_idx * 2];
        beam_draw_model_arcs(object, pair, pair + 1);
    }
    object->draw = (OBJECT_CALLBACK){game_draw_fading_object, NULL, NULL};
    brightness = object->action.fade.brightness;
    brightness += object->action.fade.step;
    object->action.fade.brightness = brightness;
    object->flags |= 0x20;
    if ((sint32)brightness >= 255)
    {
        if ((object->flags & 0x20) != 0)
            object->flags ^= 0x20;
        object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
        object->draw = (OBJECT_CALLBACK){game_draw_scene_object, NULL, NULL};
    }
}

static sint32 scene_targeting_mode(void)
{
    return player_weapons.slots[player_weapons.secondary.disp_slot].targeting;
}

void game_draw_scene_object(GAME_OBJECT *object)
{
    const uint32 *camera_coords;
    VECTOR particle_vel;
    SVECTOR vertex;
    OBJECT_MOTION *camera;
    uint32 draw_result, sound_offset[3], relative_x, relative_y, relative_z, sound_distance, seed, axis_idx, vertex_idx, audio_intensity;
    GAME_OBJECT *target;
    uint32 secondary_state, secondary_tracking, depth, weapon_slot, dx, dy, distance_sq, candidate_distance, cur_distance;
    uint32 dx_sq;
    sint32 scr_xy, proj, gte_flags;
    FUNCTION_MARKER(0x800D1C3C, "GAME.OVL");
    draw_result = object_draw_visible(object);
    if ((object->flags & 16) == 0)
    {
        camera_coords = (camera_state.active)->coords;
        sound_offset[0] = (sint32)(object->motion.coords[0] - camera_coords[0]) >> 2;
        sound_offset[1] = (sint32)(object->motion.coords[1] - camera_coords[1]) >> 2;
        sound_offset[2] = (sint32)(object->motion.coords[2] - camera_coords[2]) >> 2;
        for (axis_idx = 0; axis_idx < 3; ++axis_idx)
        {
            if ((sint32)((sint32)sound_offset[axis_idx] < 0 ? 0 - sound_offset[axis_idx] : sound_offset[axis_idx]) >= 0x4180)
                goto scene_nearest_done;
        }
        sound_distance = (uint32)vector_len_approx((sint32)sound_offset[0], (sint32)sound_offset[1], (sint32)sound_offset[2]) << 2;
        if ((sint32)sound_distance < sound_scene.nearby[0].distance)
        {
            sound_scene.nearby[0].distance = sound_distance;
            sound_scene.nearby[0].object = object;
        }
        else if ((sint32)sound_distance < sound_scene.nearby[1].distance)
        {
            sound_scene.nearby[1].distance = sound_distance;
            sound_scene.nearby[1].object = object;
        }
    }
scene_nearest_done:
    if ((sint32)object->hull < 20)
    {
        if ((object->flags & 16) != 0)
            goto scene_object_audio;
        seed = random_streams.scene_seed;
        seed = game_effect_next_seed(seed);
        particle_vel.vx = (seed & 127) - 63;
        random_streams.scene_seed = seed;
        seed = game_effect_next_seed(seed);
        particle_vel.vy = (seed & 127) - 63;
        random_streams.scene_seed = seed;
        seed = game_effect_next_seed(seed);
        random_streams.scene_seed = seed;
        particle_vel.vz = (seed & 127) - 63;
        game_emit_camera_particle(&object->motion.pos, &particle_vel, 0x104080, 1024);
    }
    if ((object->flags & 16) == 0)
        goto scene_audio_done;
scene_object_audio:
    audio_intensity = object->motion.speed;
    if ((sint32)audio_intensity > 0)
        sound_accumulate_effect(object->motion.coords, audio_intensity);
scene_audio_done:
    if (draw_result == 0)
        engine_draw_ship(object);
    secondary_tracking = 0;
    if ((sint32)draw_result > 0)
        goto scene_reject_target;
    secondary_tracking = player_weapons.secondary.state - 4 < 2;
    if (secondary_tracking != 0)
    {
        if (object->kind != 3 && scene_targeting_mode() != 3)
            goto scene_enforce_target_mode;
        if ((object->flags & 16) != 0 || scene_targeting_mode() != 1)
        {
            if (scene_targeting_mode() != 3)
                goto scene_enforce_target_mode;
        }
    }
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera = camera_state.active;
    relative_x = object->motion.coords[0] - camera->coords[0];
    if ((sint32)((sint32)relative_x < 0 ? 0u - relative_x : relative_x) >> 4 >= 32000)
        goto scene_reject_target;
    relative_y = object->motion.coords[1] - camera->coords[1];
    if ((sint32)((sint32)relative_y < 0 ? 0u - relative_y : relative_y) >> 4 >= 32000)
        goto scene_reject_target;
    relative_z = object->motion.coords[2] - camera->coords[2];
    if ((sint32)((sint32)relative_z < 0 ? 0u - relative_z : relative_z) >> 4 >= 32000)
        goto scene_reject_target;
    vertex.vx = (sint16)((sint32)relative_x >> 4);
    vertex.vy = (sint16)((sint32)(object->motion.coords[1] - camera->coords[1]) >> 4);
    vertex.vz = (sint16)((sint32)(object->motion.coords[2] - camera->coords[2]) >> 4);
    depth = RotTransPers(&vertex, &scr_xy, &proj, &gte_flags);
    object->scr_x = (sint16)(uint16)scr_xy;
    weapon_slot = 0;
    if (secondary_tracking != 0)
        weapon_slot = player_weapons.secondary.disp_slot;
    object->scr_depth = depth;
    object->scr_y = (sint16)(uint16)((uint32)scr_xy >> 16);
    if (secondary_tracking == 0)
    {
        if (depth - 1 >= 3999)
            goto scene_reject_target;
    }
    else
    {
        if ((sint32)depth >= (sint32)(((uint32)(sint32)player_weapons.slots[weapon_slot].targeting) == 3 ? 1000 : 4000u) || (sint32)depth <= 0)
            goto scene_reject_target;
        if (player_weapons.secondary.state == 5)
            goto scene_target_done;
    }
    target = game_flight.targeting.sel;
    if (target == NULL)
    {
        game_flight.targeting.sel = object;
        if (secondary_tracking != 0)
            game_flight.targeting.lock_radius = 512;
        goto scene_target_done;
    }
    dx = (uint32)(sint32)(sint16)scr_xy - ((uint32)video_view.center_x);
    if ((sint32)dx < 0)
        dx = 0 - dx;
    dx_sq = dx * dx;
    dy = (uint32)(sint32)(sint16)((uint32)scr_xy >> 16) - ((uint32)video_view.center_y);
    if ((sint32)dy < 0)
        dy = 0 - dy;
    distance_sq = dx_sq + dy * dy;
    candidate_distance = distance_sq;
    if ((sint32)distance_sq > 0)
        candidate_distance = SquareRoot0((sint32)distance_sq);
    target = game_flight.targeting.sel;
    dx = target->scr_x - ((uint32)video_view.center_x);
    if ((sint32)dx < 0)
        dx = 0 - dx;
    dx_sq = dx * dx;
    dy = target->scr_y - ((uint32)video_view.center_y);
    if ((sint32)dy < 0)
        dy = 0 - dy;
    distance_sq = dx_sq + dy * dy;
    cur_distance = distance_sq;
    if ((sint32)distance_sq > 0)
        cur_distance = SquareRoot0((sint32)distance_sq);
    if ((sint32)candidate_distance < (sint32)cur_distance)
    {
        if (secondary_tracking != 0 && game_flight.targeting.sel != object)
            game_flight.targeting.lock_radius = 512;
        game_flight.targeting.sel = object;
    }
    goto scene_target_done;
scene_reject_target:
    if (game_flight.targeting.sel == object)
    {
        if (secondary_tracking != 0)
        {
            secondary_state = player_weapons.secondary.state;
            game_flight.targeting.sel = NULL;
            if (secondary_state == 5)
                player_weapons.secondary.state = 4;
            game_flight.targeting.lock_radius = 512;
        }
        else
        {
            game_flight.targeting.sel = NULL;
        }
    }
scene_target_done:
    if (scene_targeting_mode() == 3)
        goto scene_object_arcs;
scene_enforce_target_mode:
    if (game_flight.targeting.sel == object)
    {
        if (player_weapons.secondary.state - 4 < 2)
        {
            if (object->kind == 1 || (object->flags & 16) != 0)
                game_flight.targeting.sel = NULL;
        }
    }
scene_object_arcs:;
    if ((object->flags & 0x80000) != 0)
    {
        seed = random_streams.scene_seed;
        for (vertex_idx = 0; vertex_idx < 3; ++vertex_idx)
        {
            seed = game_effect_next_seed(seed);
            object->action.fade.vertices[vertex_idx] = seed & 0x7FFF;
            random_streams.scene_seed = seed;
        }
        seed = game_effect_next_seed(seed);
        random_streams.scene_seed = seed;
        object->action.fade.vertices[3] = seed & 0x7FFF;
        uint32 *vertices = object->action.fade.vertices;
        beam_draw_model_arcs(object, &vertices[0], &vertices[1]);
        beam_draw_model_arcs(object, &vertices[2], &vertices[3]);
    }
}

void game_update_model_transition(GAME_OBJECT *object)
{
    uint32 brightness, ticks_left, color, model_idx, flags;
    FUNCTION_MARKER(0x800A2A94, "GAME.OVL");
    uint32 *vertices = object->action.transition.vertices;
    beam_draw_model_arcs(object, &vertices[0], &vertices[1]);
    beam_draw_model_arcs(object, &vertices[2], &vertices[3]);
    beam_draw_model_arcs(object, &vertices[4], &vertices[5]);
    if (object->action_state == 1)
    {
        brightness = object->action.transition.brightness - 3;
        object->action.transition.brightness = brightness;
        if ((sint32)brightness <= 0)
            object->action.transition.brightness = 0;
        color = object->action.transition.brightness + (object->action.transition.brightness << 8) + (object->action.transition.brightness << 16);
        object->render.color = color;
        if (color == 0)
        {
            model_idx = model_indices.nspectra;
            object->action_timer = 45;
            object->action_state = 2;
            object->model_idx = model_idx;
            XASSERT(model_idx < MODEL_CAPACITY);
            object->mesh = &model_table.recs[model_idx].mesh;
        }
    }
    else if (object->action_state == 2)
    {
        ticks_left = object->action_timer - 1;
        object->action_timer = ticks_left;
        if ((sint32)ticks_left <= 0)
            object->action_state = 3;
    }
    else if (object->action_state == 3)
    {
        brightness = object->action.transition.brightness + 3;
        object->action.transition.brightness = brightness;
        if ((sint32)brightness >= 128)
        {
            object->action.transition.brightness = 128;
            flags = object->flags;
            object->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
            if ((flags & 0x20000000) != 0)
                object->flags = flags ^ 0x20000000;
        }
        brightness = object->action.transition.brightness;
        gameplay_scratch = brightness;
        if ((sint32)brightness >= 129)
            gameplay_scratch = 128;
        object->render.color = gameplay_scratch + (gameplay_scratch << 8) + (gameplay_scratch << 16);
    }
    game_update_object_state(object);
    game_update_object_movement(object);
}
