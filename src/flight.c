#include "game_functions.h"

GAME_FLIGHT game_flight;

void game_clear_scene_resource_state(void)
{
    FUNCTION_MARKER(0x80091BA4, "GAME.OVL");
    game_flight.thrust = (sint32)(0);
    game_flight.yaw.rate = (sint32)(0);
    game_flight.pitch.rate = (sint32)(0);
    game_flight.roll.rate = (sint32)(0);
    game_flight.reset_only_value = (uint32)(0);
}

static void game_track_control_axis(sint32 *cur, sint32 *accum, uint32 target, uint32 step,
    const uint32 *decay, uint32 accumulator_step, sint32 limit, uint32 third_axis)
{
    uint32 value, accumulator, reduced, reduction;
    if (target == 0) {
        value = (uint32)*cur;
        if (third_axis != 0) {
            accumulator = (uint32)*accum;
            reduction = *decay;
            *accum = (sint32)(accumulator - (uint32)((sint32)accumulator >> 3));
            reduced = (uint32)game_reduce_without_sign_change((sint32)value, reduction);
            *cur = (sint32)(reduced);
        } else {
            reduction = *decay;
            reduced = (uint32)game_reduce_without_sign_change((sint32)value, reduction);
            accumulator = (uint32)*accum;
            *cur = (sint32)(reduced);
            *accum = (sint32)(accumulator - (uint32)((sint32)accumulator >> 4));
        }
        return;
    }
    value = (uint32)*cur;
    if ((sint32)value < (sint32)target) {
        accumulator = (uint32)*accum;
        if ((sint32)accumulator > -limit) {
            accumulator -= accumulator_step;
            *accum = (sint32)(accumulator);
            if ((sint32)accumulator < -limit)
                *accum = (sint32)((uint32)-limit);
        }
        value = (uint32)*cur + step;
        *cur = (sint32)(value);
        if ((sint32)target < (sint32)value)
            *cur = (sint32)(target);
    } else if ((sint32)target < (sint32)value) {
        accumulator = (uint32)*accum;
        if ((sint32)accumulator < limit) {
            accumulator += accumulator_step;
            *accum = (sint32)(accumulator);
            if ((sint32)accumulator > limit)
                *accum = (sint32)((uint32)limit);
        }
        value = (uint32)*cur - step;
        *cur = (sint32)(value);
        if ((sint32)value < (sint32)target)
            *cur = (sint32)(target);
    }
}

void game_update_flight_controls(uint32 object)
{
    uint32 mode, intensity, value, product, boost, yaw, pitch, roll, yaw_step, pitch_step, roll_step;
    uint32 thrust, thrust_target, thrust_step, bound, current, camera, first_input, second_input;
    sint32 first_angle, second_angle, third_angle;
    mode = camera_state.mode;
    FUNCTION_MARKER(0x80091BDC, "GAME.OVL");
    if ((sint32)mode < 4)
        camera_state.mode = 3;
    if (camera_state.alternate_follow == 0) {
        if ((controllers.output[0].pressed[CONTROL_CAMERA_FIRST] != 0 || game_flight.prev_chord[0] != 0) &&
            (controllers.output[0].pressed[CONTROL_CAMERA_SECOND] != 0 || game_flight.prev_chord[1] != 0)) {
            controllers.output[0].pressed[CONTROL_CAMERA_FIRST] = 0;
            controllers.output[0].pressed[CONTROL_CAMERA_SECOND] = 0;
            camera_state.alternate_follow = 1;
        }
    } else if (controllers.output[0].held[CONTROL_CAMERA_FIRST] == 0 || controllers.output[0].held[CONTROL_CAMERA_SECOND] == 0) {
        camera_state.alternate_follow = 0;
    }
    if (r_u32(0x800EC884) == 0) {
        intensity = controllers.output[0].motion[CONTROL_YAW_NEGATIVE];
        if (intensity != 0) {
            product = game_flight.yaw.limit * intensity;
            yaw = (uint32)((sint32)(0 - product) >> 7);
            product = game_flight.yaw.step * intensity;
            value = (uint32)game_flight.yaw.rate;
            yaw_step = (uint32)((sint32)product >> 7);
            if ((sint32)value > 0) {
                boost = game_flight.yaw.decay_step * intensity;
                yaw_step += (uint32)((sint32)boost >> 8);
            }
        } else {
            intensity = controllers.output[0].motion[CONTROL_YAW_POSITIVE];
            yaw = yaw_step = 0;
            if (intensity != 0) {
                product = game_flight.yaw.limit * intensity;
                yaw = (uint32)((sint32)product >> 7);
                product = game_flight.yaw.step * intensity;
                value = (uint32)game_flight.yaw.rate;
                yaw_step = (uint32)((sint32)product >> 7);
                if ((sint32)value < 0) {
                    boost = game_flight.yaw.decay_step * intensity;
                    yaw_step += (uint32)((sint32)boost >> 8);
                }
            }
        }
        intensity = controllers.output[0].motion[CONTROL_PITCH_NEGATIVE];
        if (intensity != 0) {
            product = game_flight.pitch.limit * intensity;
            pitch = (uint32)((sint32)product >> 7);
            product = game_flight.pitch.step * intensity;
            value = (uint32)game_flight.pitch.rate;
            pitch_step = (uint32)((sint32)product >> 7);
            if ((sint32)value < 0) {
                boost = game_flight.pitch.decay_step * intensity;
                pitch_step += (uint32)((sint32)boost >> 8);
            }
        } else {
            intensity = controllers.output[0].motion[CONTROL_PITCH_POSITIVE];
            pitch = pitch_step = 0;
            if (intensity != 0) {
                product = game_flight.pitch.limit * intensity;
                pitch = (uint32)((sint32)(0 - product) >> 7);
                product = game_flight.pitch.step * intensity;
                value = (uint32)game_flight.pitch.rate;
                pitch_step = (uint32)((sint32)product >> 7);
                if ((sint32)value > 0) {
                    boost = game_flight.pitch.decay_step * intensity;
                    pitch_step += (uint32)((sint32)boost >> 8);
                }
            }
        }
        intensity = controllers.output[0].motion[CONTROL_ROLL_NEGATIVE];
        if (intensity != 0 && camera_state.alternate_follow == 0) {
            product = game_flight.roll.limit * intensity;
            roll = (uint32)((sint32)(0 - product) >> 7);
            product = game_flight.roll.step * intensity;
            value = (uint32)game_flight.roll.rate;
            roll_step = (uint32)((sint32)product >> 7);
            if ((sint32)value > 0) {
                boost = game_flight.roll.decay_step * intensity;
                roll_step += (uint32)((sint32)boost >> 8);
            }
        } else {
            intensity = controllers.output[0].motion[CONTROL_ROLL_POSITIVE];
            roll = roll_step = 0;
            if (intensity != 0 && camera_state.alternate_follow == 0) {
                product = game_flight.roll.limit * intensity;
                roll = (uint32)((sint32)product >> 7);
                product = game_flight.roll.step * intensity;
                value = (uint32)game_flight.roll.rate;
                roll_step = (uint32)((sint32)product >> 7);
                if ((sint32)value < 0) {
                    boost = game_flight.roll.decay_step * intensity;
                    roll_step += (uint32)((sint32)boost >> 8);
                }
            }
        }
        value = r_u32(0x800EF4E4);
        thrust = game_flight.thrust_limit;
        if (value != 0)
            thrust = (uint32)((sint32)thrust >> 1);
        intensity = controllers.output[0].motion[CONTROL_THRUST_NEGATIVE];
        if (intensity != 0) {
            product = thrust * intensity;
            boost = game_flight.thrust_step * intensity;
            thrust_target = (uint32)((sint32)product >> 7);
            thrust_step = (uint32)((sint32)boost >> 7);
        } else {
            intensity = controllers.output[0].motion[CONTROL_THRUST_POSITIVE];
            thrust_target = thrust_step = 0;
            if (intensity != 0) {
                value = (uint32)((sint32)((thrust << 1) + thrust) >> 2);
                product = value * intensity;
                boost = game_flight.thrust_step * intensity;
                thrust_target = (uint32)((sint32)(0 - product) >> 7);
                thrust_step = (uint32)((sint32)boost >> 7);
            }
        }
        game_track_control_axis(&game_flight.yaw.rate, &game_flight.yaw.view_offset, yaw, yaw_step, &game_flight.yaw.decay_step, 0x400, 0x2000, 0);
        game_track_control_axis(&game_flight.pitch.rate, &game_flight.pitch.view_offset, pitch, pitch_step, &game_flight.pitch.decay_step, 0x300, 0x1800, 0);
        if (roll != 0 && controllers.output[0].motion[CONTROL_ROLL_NEGATIVE] != 0 && controllers.output[0].motion[CONTROL_ROLL_POSITIVE] != 0)
            roll = 0;
        game_track_control_axis(&game_flight.roll.rate, &game_flight.roll.view_offset, roll, roll_step, &game_flight.roll.decay_step, 0x1000, 0x8000, 1);
        if (thrust_target == 0) {
            game_flight.thrust = (sint32)(0);
        } else {
            current = (uint32)game_flight.thrust;
            if ((sint32)thrust_target >= (sint32)current) {
                current += thrust_step;
                game_flight.thrust = (sint32)(current);
                if ((sint32)thrust_target < (sint32)current)
                    game_flight.thrust = (sint32)(thrust_target);
            } else if ((sint32)thrust_target < 0) {
                if ((sint32)current > 0)
                    game_flight.thrust = (sint32)(0);
                current = (uint32)game_flight.thrust;
                if ((sint32)thrust_target < (sint32)current)
                    game_flight.thrust = (sint32)(current - thrust_step);
            }
        }
        thrust = (uint32)game_flight.thrust;
        value = game_flight.yaw.limit;
        current = (uint32)game_flight.yaw.rate;
        game_flight.view_thrust = (sint32)((sint32)thrust >> 11);
        boost = (uint32)((sint32)thrust >> 5);
        bound = value - boost;
        if ((sint32)bound < (sint32)current)
            game_flight.yaw.rate = (sint32)(bound);
        else {
            bound = boost - value;
            if ((sint32)current < (sint32)bound)
                game_flight.yaw.rate = (sint32)(bound);
        }
        thrust = (uint32)game_flight.thrust;
        value = game_flight.pitch.limit;
        current = (uint32)game_flight.pitch.rate;
        boost = (uint32)((sint32)thrust >> 5);
        bound = value - boost;
        if ((sint32)bound < (sint32)current)
            game_flight.pitch.rate = (sint32)(bound);
        else {
            bound = boost - value;
            if ((sint32)current < (sint32)bound)
                game_flight.pitch.rate = (sint32)(bound);
        }
    }
    first_angle = integer_shift_away(game_flight.yaw.rate, 8);
    second_angle = integer_shift_away(game_flight.pitch.rate, 8);
    third_angle = integer_shift_away(game_flight.roll.rate, 8);
    game_apply_control_rotation(object + 0x11C, first_angle, second_angle, third_angle);
    if ((uint32)game_flight.yaw.rate != 0 || (uint32)game_flight.pitch.rate != 0 || (uint32)game_flight.roll.rate != 0)
        matrix_normalize(object + 0x11C, 1);
    object_extract_angles(object, object);
    if ((sint32)camera_state.mode < 4) {
        if (camera_state.alternate_follow != 0) {
            matrix_rotate_y_before(&camera_state.view, (MATRIX *)psx_addr(object + 0x11C, 20), 0x800);
        } else {
            matrix_copy_rotation_to_native(&camera_state.view, object + 0x11C);
        }
    }
    camera = r_u32(0x80042174);
    matrix_copy_rotation_native(camera + 0x11C, &camera_state.view);
    first_angle = camera_state.view.m[0][0] * 8;
    second_angle = camera_state.view.m[0][1] * 8;
    third_angle = camera_state.view.m[0][2] * 8;
    camera_state.view.m[0][0] = (sint16)(first_angle / 5);
    camera_state.view.m[0][1] = (sint16)(second_angle / 5);
    camera_state.view.m[0][2] = (sint16)(third_angle / 5);
    thrust = (uint32)game_flight.thrust;
    value = (uint32)r_s16(object + 0x128);
    product = value * (uint32)((sint32)thrust >> 8);
    w_u32(object + 0xFC, (sint32)product >> 12);
    thrust = (uint32)game_flight.thrust;
    value = (uint32)r_s16(object + 0x12A);
    product = value * (uint32)((sint32)thrust >> 8);
    w_u32(object + 0x100, (sint32)product >> 12);
    thrust = (uint32)game_flight.thrust;
    value = (uint32)r_s16(object + 0x12C);
    product = value * (uint32)((sint32)thrust >> 8);
    w_u32(object + 0x104, (sint32)product >> 12);
    w_u32(object + 0xEC, (uint32)game_flight.thrust);
    game_update_object_movement(object);
    if ((sint32)camera_state.mode >= 4)
        w_u32(0x80040C94, r_u32(0x80042174));
    else
        w_u32(0x80040C94, object);
    game_update_engine_audio(&game_flight);
    camera_dispatch();
    first_input = controllers.output[0].pressed[CONTROL_CAMERA_FIRST];
    second_input = controllers.output[0].pressed[CONTROL_CAMERA_SECOND];
    game_flight.prev_chord[0] = (uint32)(first_input);
    game_flight.prev_chord[1] = (uint32)(second_input);
}

void game_update_engine_audio(const GAME_FLIGHT *controls)
{
    uint32 thrust, limit, level, value, product, voice, numerator, divisor, magnitude;
    uint32 adjust_volume;
    FUNCTION_MARKER(0x800E0090, "GAME.OVL");
    thrust = (uint32)controls->thrust;
    limit = controls->thrust_limit;
    adjust_volume = 0;
    if ((sint32)limit < (sint32)thrust) {
        level = sound_scene.engine_level[1];
        if ((sint32)level < 0x50) {
            level += 0x10;
            sound_scene.engine_level[1] = (uint32)(level);
            if ((sint32)level > 0x50)
                sound_scene.engine_level[1] = (uint32)(0x50);
            adjust_volume = 1;
        }
    } else {
        level = sound_scene.engine_level[1];
        if ((sint32)level > 0) {
            level -= 0x10;
            sound_scene.engine_level[1] = (uint32)(level);
            if ((sint32)level < 0)
                sound_scene.engine_level[1] = (uint32)(0);
            adjust_volume = 1;
        }
    }
    if (adjust_volume != 0) {
        if (r_u32(0x800EC884) != 0 || r_u32(0x800EC868) != 0)
            sound_scene.engine_level[1] = (uint32)(0);
        value = (uint32)(sint16)audio_settings.effects;
        level = sound_scene.engine_level[1];
        product = level * value;
        voice = sound_scene.engine_voice[1];
        sound_set_voice_volume(voice, (uint32)((sint32)product >> 8) & 0xFF);
    }
    divisor = controls->thrust_limit;
    if (divisor == 0)
        divisor = 1;
    thrust = (uint32)controls->thrust;
    limit = controls->thrust_limit;
    magnitude = (sint32)thrust < 0 ? 0 - thrust : thrust;
    if ((sint32)limit < (sint32)magnitude)
        magnitude = limit;
    numerator = ((((magnitude << 1) + magnitude) << 3) + magnitude) << 2;
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        xport_mips_break(0x5D);
    level = (uint32)((sint32)numerator / (sint32)divisor) + 0x50;
    if ((sint32)level >= 0x100)
        level = 0xFF;
    if (r_u32(0x800EC884) != 0 || r_u32(0x800EC868) != 0)
        level = 0;
    if (level != sound_scene.engine_level[0]) {
        voice = sound_scene.engine_voice[0];
        sound_set_voice_pitch(voice, level + 0x64);
        value = (uint32)(sint16)audio_settings.effects;
        product = level * value;
        voice = sound_scene.engine_voice[0];
        sound_set_voice_volume(voice, (uint32)((sint32)product >> 8) & 0xFF);
        sound_scene.engine_level[0] = (uint32)(level);
    }
}
