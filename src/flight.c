#include <string.h>

#include "game_functions.h"
#include "hd.h"

static void flight_update_engine_audio(const GAME_FLIGHT *controls);

GAME_FLIGHT game_flight;

void flight_reset_rates(void)
{
    FUNCTION_MARKER(0x80091BA4, "GAME.OVL");
    game_flight.thrust = 0;
    game_flight.yaw.rate = 0;
    game_flight.pitch.rate = 0;
    game_flight.roll.rate = 0;
    game_flight.reset_only_val = 0;
}

static void flight_track_axis(GAME_FLIGHT_AXIS *axis, uint32 target, uint32 step, uint32 view_step, sint32 view_limit, uint32 is_roll)
{
    uint32 cur_rate, cur_offset;
    if (target == 0)
    {
        cur_rate = axis->rate;
        if (is_roll != 0)
        {
            axis->view_offset = (uint32)axis->view_offset - ((sint32)(uint32)axis->view_offset >> 3);
            axis->rate = (uint32)game_reduce_without_sign_change((sint32)cur_rate, axis->decay_step);
        }
        else
        {
            axis->rate = (uint32)game_reduce_without_sign_change((sint32)cur_rate, axis->decay_step);
            axis->view_offset = (uint32)axis->view_offset - ((sint32)(uint32)axis->view_offset >> 4);
        }
        return;
    }
    cur_rate = axis->rate;
    if ((sint32)cur_rate < (sint32)target)
    {
        cur_offset = axis->view_offset;
        if ((sint32)cur_offset > -view_limit)
        {
            cur_offset -= view_step;
            axis->view_offset = cur_offset;
            if ((sint32)cur_offset < -view_limit)
                axis->view_offset = ((uint32)-view_limit);
        }
        cur_rate = axis->rate + step;
        axis->rate = cur_rate;
        if ((sint32)target < (sint32)cur_rate)
            axis->rate = target;
    }
    else if ((sint32)target < (sint32)cur_rate)
    {
        cur_offset = axis->view_offset;
        if ((sint32)cur_offset < view_limit)
        {
            cur_offset += view_step;
            axis->view_offset = cur_offset;
            if ((sint32)cur_offset > view_limit)
                axis->view_offset = ((uint32)view_limit);
        }
        cur_rate = axis->rate - step;
        axis->rate = cur_rate;
        if ((sint32)cur_rate < (sint32)target)
            axis->rate = target;
    }
}

void flight_update_controls(GAME_OBJECT *object)
{
    uint32 mode, intensity, axis_limit, turn_penalty, yaw, pitch, roll, yaw_step, pitch_step, roll_step;
    uint32 thrust_limit, thrust_target, thrust_step, bound, cur_thrust, axis_rate, chord1;
    sint32 yaw_angle, pitch_angle, roll_angle;
    mode = camera_state.mode;
    FUNCTION_MARKER(0x80091BDC, "GAME.OVL");
    if ((sint32)mode < 4)
        camera_state.mode = 3;
    if (camera_state.alternate_follow == 0)
    {
        if ((pads.output[0].pressed[CONTROL_CAMERA_CHORD0] != 0 || game_flight.prev_chord[0] != 0) && (pads.output[0].pressed[CONTROL_CAMERA_CHORD1] != 0 || game_flight.prev_chord[1] != 0))
        {
            pads.output[0].pressed[CONTROL_CAMERA_CHORD0] = 0;
            pads.output[0].pressed[CONTROL_CAMERA_CHORD1] = 0;
            camera_state.alternate_follow = 1;
        }
    }
    else if (pads.output[0].held[CONTROL_CAMERA_CHORD0] == 0 || pads.output[0].held[CONTROL_CAMERA_CHORD1] == 0)
    {
        camera_state.alternate_follow = 0;
    }
    if (game_flight.sequence.control_mode == 0)
    {
        intensity = pads.output[0].motion[CONTROL_YAW_NEGATIVE];
        if (intensity != 0)
        {
            yaw = (sint32)(0 - game_flight.yaw.limit * intensity) >> 7;
            yaw_step = (sint32)(game_flight.yaw.step * intensity) >> 7;
            if ((sint32)((uint32)game_flight.yaw.rate) > 0)
            {
                yaw_step += (uint32)((sint32)(game_flight.yaw.decay_step * intensity) >> 8);
            }
        }
        else
        {
            intensity = pads.output[0].motion[CONTROL_YAW_POSITIVE];
            yaw = yaw_step = 0;
            if (intensity != 0)
            {
                yaw = (sint32)(game_flight.yaw.limit * intensity) >> 7;
                yaw_step = (sint32)(game_flight.yaw.step * intensity) >> 7;
                if ((sint32)((uint32)game_flight.yaw.rate) < 0)
                {
                    yaw_step += (uint32)((sint32)(game_flight.yaw.decay_step * intensity) >> 8);
                }
            }
        }
        intensity = pads.output[0].motion[CONTROL_PITCH_NEGATIVE];
        if (intensity != 0)
        {
            pitch = (sint32)(game_flight.pitch.limit * intensity) >> 7;
            pitch_step = (sint32)(game_flight.pitch.step * intensity) >> 7;
            if ((sint32)((uint32)game_flight.pitch.rate) < 0)
            {
                pitch_step += (uint32)((sint32)(game_flight.pitch.decay_step * intensity) >> 8);
            }
        }
        else
        {
            intensity = pads.output[0].motion[CONTROL_PITCH_POSITIVE];
            pitch = pitch_step = 0;
            if (intensity != 0)
            {
                pitch = (sint32)(0 - game_flight.pitch.limit * intensity) >> 7;
                pitch_step = (sint32)(game_flight.pitch.step * intensity) >> 7;
                if ((sint32)((uint32)game_flight.pitch.rate) > 0)
                {
                    pitch_step += (uint32)((sint32)(game_flight.pitch.decay_step * intensity) >> 8);
                }
            }
        }
        intensity = pads.output[0].motion[CONTROL_ROLL_NEGATIVE];
        if (intensity != 0 && camera_state.alternate_follow == 0)
        {
            roll = (sint32)(0 - game_flight.roll.limit * intensity) >> 7;
            roll_step = (sint32)(game_flight.roll.step * intensity) >> 7;
            if ((sint32)((uint32)game_flight.roll.rate) > 0)
            {
                roll_step += (uint32)((sint32)(game_flight.roll.decay_step * intensity) >> 8);
            }
        }
        else
        {
            intensity = pads.output[0].motion[CONTROL_ROLL_POSITIVE];
            roll = roll_step = 0;
            if (intensity != 0 && camera_state.alternate_follow == 0)
            {
                roll = (sint32)(game_flight.roll.limit * intensity) >> 7;
                roll_step = (sint32)(game_flight.roll.step * intensity) >> 7;
                if ((sint32)((uint32)game_flight.roll.rate) < 0)
                {
                    roll_step += (uint32)((sint32)(game_flight.roll.decay_step * intensity) >> 8);
                }
            }
        }
        thrust_limit = game_flight.thrust_limit;
        if (game_flight.targeting.linked)
            thrust_limit = (sint32)thrust_limit >> 1;
        intensity = pads.output[0].motion[CONTROL_THRUST_NEGATIVE];
        if (intensity != 0)
        {
            thrust_target = (sint32)(thrust_limit * intensity) >> 7;
            thrust_step = (sint32)(game_flight.thrust_step * intensity) >> 7;
        }
        else
        {
            intensity = pads.output[0].motion[CONTROL_THRUST_POSITIVE];
            thrust_target = thrust_step = 0;
            if (intensity != 0)
            {
                thrust_target = (sint32)(0 - ((sint32)((thrust_limit << 1) + thrust_limit) >> 2) * intensity) >> 7;
                thrust_step = (sint32)(game_flight.thrust_step * intensity) >> 7;
            }
        }
        flight_track_axis(&game_flight.yaw, yaw, yaw_step, 0x400, 0x2000, 0);
        flight_track_axis(&game_flight.pitch, pitch, pitch_step, 0x300, 0x1800, 0);
        if (roll != 0 && pads.output[0].motion[CONTROL_ROLL_NEGATIVE] != 0 && pads.output[0].motion[CONTROL_ROLL_POSITIVE] != 0)
            roll = 0;
        flight_track_axis(&game_flight.roll, roll, roll_step, 0x1000, 0x8000, 1);
        if (thrust_target == 0)
        {
            game_flight.thrust = 0;
        }
        else
        {
            cur_thrust = game_flight.thrust;
            if ((sint32)thrust_target >= (sint32)cur_thrust)
            {
                cur_thrust += thrust_step;
                game_flight.thrust = cur_thrust;
                if ((sint32)thrust_target < (sint32)cur_thrust)
                    game_flight.thrust = thrust_target;
            }
            else if ((sint32)thrust_target < 0)
            {
                if ((sint32)cur_thrust > 0)
                    game_flight.thrust = 0;
                cur_thrust = game_flight.thrust;
                if ((sint32)thrust_target < (sint32)cur_thrust)
                    game_flight.thrust = cur_thrust - thrust_step;
            }
        }
        axis_limit = game_flight.yaw.limit;
        axis_rate = game_flight.yaw.rate;
        game_flight.view_thrust = (sint32)(uint32)game_flight.thrust >> 11;
        turn_penalty = (sint32)(uint32)game_flight.thrust >> 5;
        bound = axis_limit - turn_penalty;
        if ((sint32)bound < (sint32)axis_rate)
            game_flight.yaw.rate = bound;
        else
        {
            bound = turn_penalty - axis_limit;
            if ((sint32)axis_rate < (sint32)bound)
                game_flight.yaw.rate = bound;
        }
        axis_limit = game_flight.pitch.limit;
        axis_rate = game_flight.pitch.rate;
        turn_penalty = (sint32)((uint32)game_flight.thrust) >> 5;
        bound = axis_limit - turn_penalty;
        if ((sint32)bound < (sint32)axis_rate)
            game_flight.pitch.rate = bound;
        else
        {
            bound = turn_penalty - axis_limit;
            if ((sint32)axis_rate < (sint32)bound)
                game_flight.pitch.rate = bound;
        }
    }
    yaw_angle = integer_shift_away(game_flight.yaw.rate, 8);
    pitch_angle = integer_shift_away(game_flight.pitch.rate, 8);
    roll_angle = integer_shift_away(game_flight.roll.rate, 8);
    flight_apply_rot(&object->rot, yaw_angle, pitch_angle, roll_angle);
    if ((uint32)game_flight.yaw.rate != 0 || (uint32)game_flight.pitch.rate != 0 || (uint32)game_flight.roll.rate != 0)
        matrix_normalize(&object->rot, 1);
    object_extract_angles(object, object);
    if ((sint32)camera_state.mode < 4)
    {
        if (camera_state.alternate_follow != 0)
        {
            matrix_rotate_y_before(&camera_state.view, &object->rot, 0x800);
        }
        else
        {
            matrix_copy_rot(&camera_state.view, &object->rot);
        }
    }
    matrix_copy_rot(&camera_state.unscaled_view, &camera_state.view);
    camera_state.view.m[0][0] = (sint16)(camera_state.view.m[0][0] * 8 / 5);
    camera_state.view.m[0][1] = (sint16)(camera_state.view.m[0][1] * 8 / 5);
    camera_state.view.m[0][2] = (sint16)(camera_state.view.m[0][2] * 8 / 5);
    object->motion.acceleration.vx = (sint32)(((uint32)object->rot.m[2][0]) * ((sint32)((uint32)game_flight.thrust) >> 8)) >> 12;
    object->motion.acceleration.vy = (sint32)(((uint32)object->rot.m[2][1]) * ((sint32)((uint32)game_flight.thrust) >> 8)) >> 12;
    object->motion.acceleration.vz = (sint32)(((uint32)object->rot.m[2][2]) * ((sint32)((uint32)game_flight.thrust) >> 8)) >> 12;
    object->motion.speed = game_flight.thrust;
    game_update_object_movement(object);
    if ((sint32)camera_state.mode >= 4)
        camera_state.active = camera_state.follow_camera;
    else
        camera_state.active = &object->motion;
    flight_update_engine_audio(&game_flight);
    camera_dispatch();
    chord1 = pads.output[0].pressed[CONTROL_CAMERA_CHORD1];
    game_flight.prev_chord[0] = pads.output[0].pressed[CONTROL_CAMERA_CHORD0];
    game_flight.prev_chord[1] = chord1;
}

static void flight_update_engine_audio(const GAME_FLIGHT *controls)
{
    uint32 boost_level, main_level, numerator, divisor, thrust_mag;
    uint32 adjust_volume;
    FUNCTION_MARKER(0x800E0090, "GAME.OVL");
    adjust_volume = 0;
    if ((sint32)controls->thrust_limit < (sint32)((uint32)controls->thrust))
    {
        boost_level = sound_scene.engine_level[1];
        if ((sint32)boost_level < 0x50)
        {
            boost_level += 0x10;
            sound_scene.engine_level[1] = boost_level;
            if ((sint32)boost_level > 0x50)
                sound_scene.engine_level[1] = 0x50;
            adjust_volume = 1;
        }
    }
    else
    {
        boost_level = sound_scene.engine_level[1];
        if ((sint32)boost_level > 0)
        {
            boost_level -= 0x10;
            sound_scene.engine_level[1] = boost_level;
            if ((sint32)boost_level < 0)
                sound_scene.engine_level[1] = 0;
            adjust_volume = 1;
        }
    }
    if (adjust_volume != 0)
    {
        if (game_flight.sequence.control_mode != 0 || game_flight.sequence.player_hidden != 0)
            sound_scene.engine_level[1] = 0;
        sound_set_voice_volume(sound_scene.engine_voice[1], (uint32)((sint32)(sound_scene.engine_level[1] * ((uint32)(sint16)audio_settings.effects)) >> 8) & 0xFF);
    }
    divisor = controls->thrust_limit;
    if (divisor == 0)
        divisor = 1;
    thrust_mag = (sint32)(uint32)controls->thrust < 0 ? 0 - (uint32)controls->thrust : (uint32)controls->thrust;
    if ((sint32)controls->thrust_limit < (sint32)thrust_mag)
        thrust_mag = controls->thrust_limit;
    numerator = ((((thrust_mag << 1) + thrust_mag) << 3) + thrust_mag) << 2;
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        xport_mips_break(0x5D);
    main_level = (uint32)((sint32)numerator / (sint32)divisor) + 0x50;
    if ((sint32)main_level >= 0x100)
        main_level = 0xFF;
    if (game_flight.sequence.control_mode != 0 || game_flight.sequence.player_hidden != 0)
        main_level = 0;
    if (main_level != sound_scene.engine_level[0])
    {
        sound_set_voice_pitch(sound_scene.engine_voice[0], main_level + 0x64);
        sound_set_voice_volume(sound_scene.engine_voice[0], (uint32)((sint32)(main_level * ((uint32)(sint16)audio_settings.effects)) >> 8) & 0xFF);
        sound_scene.engine_level[0] = main_level;
    }
}

void flight_load_models(uint32 craft_idx)
{
    MODEL_RECORD *model_rec;
    char bundle[32];
    const char *name;
    uint32 model_idx, panel_idx;
    MODEL_GEOMETRY imported;
    const CRAFT_HANDLING *handling;
    FUNCTION_MARKER(0x8007A9DC, "GAME.OVL");
    XASSERT(craft_idx < PLAYER_CRAFT_COUNT);
    name = player_craft[craft_idx].name;
    if (cfg_find_model(name) == 0)
    {
        strcpy(bundle, name);
        strcat(bundle, ".BND");
        game_load_bound_bundle(bundle);
    }
    model_idx = cfg_find_model(name);
    game_flight.craft_models[craft_idx] = (sint16)model_idx;
    for (panel_idx = 0; panel_idx < 3; ++panel_idx)
    {
        if (panel_idx == 0)
        {
            name = "GUDHUDA";
            if (cfg_find_model(name) == 0)
                game_load_bound_bundle("GUDHUDA.BND");
        }
        else if (panel_idx == 1)
        {
            name = "GUDHUDB";
            if (cfg_find_model(name) == 0)
                game_load_bound_bundle("GUDHUDB.BND");
        }
        else
        {
            name = player_craft[craft_idx].cockpit;
            strcpy(bundle, name);
            strcat(bundle, ".BND");
            game_load_bound_bundle(bundle);
        }
        model_idx = cfg_find_model(name);
        XASSERT(model_idx < MODEL_CAPACITY);
        model_rec = &model_table.recs[model_idx];
        imported = mesh_import_prims(model_rec);
        model_free_tmd(&model_rec->mesh);
        model_rec->mesh = imported;
        model_rec->imported = 1;
        if (panel_idx == 0)
            game_model_load.hud.player_panel = &model_rec->mesh;
        else if (panel_idx == 1)
            game_model_load.hud.target_panel = &model_rec->mesh;
        else
            game_model_load.hud.cockpit = &model_rec->mesh;
    }
    handling = game_craft_handling(craft_idx);
    game_flight.thrust_limit = handling->thrust.limit;
    game_flight.thrust_step = handling->thrust.step;
    game_flight.thrust_decay = handling->thrust.decay;
    game_flight.afterburner_limit = handling->afterburner.limit;
    game_flight.afterburner_step = handling->afterburner.step;
    game_flight.afterburner_decay = handling->afterburner.decay;
    game_flight.yaw.limit = handling->yaw.limit;
    game_flight.yaw.step = handling->yaw.step;
    game_flight.yaw.decay_step = handling->yaw.decay;
    game_flight.pitch.limit = handling->pitch.limit;
    game_flight.pitch.step = handling->pitch.step;
    game_flight.pitch.decay_step = handling->pitch.decay;
    game_flight.roll.limit = handling->roll.limit;
    game_flight.roll.step = handling->roll.step;
    game_flight.roll.decay_step = handling->roll.decay;
}

void warp_init_grids(void)
{
    SVECTOR angles;
    uint32 bank, sector, ring, frame_bank, angle, radius, radial_component, seed;
    uint32 base_u, base_v, tpage, clut;
    sint32 uv[8];
    uint32 component;
    FUNCTION_MARKER(0x8008EA60, "GAME.OVL");
    angles.vx = 1024;
    angles.vy = 0;
    angles.vz = 0;
    for (bank = 0; bank < 2; ++bank)
    {
        WARP_GRID *grid = &game_flight.warp[bank];
        grid->state = 0;
        grid->timer = 0;
        grid->pos.x = 0;
        grid->pos.y = 0;
        grid->pos.z = 0;
        grid->phase = 0;
        RotMatrixYXZ(&angles, &grid->matrix);
        base_u = mesh_effect_tex[30].u;
        base_v = mesh_effect_tex[30].v;
        for (sector = 0; sector < 16; ++sector)
        {
            angle = sector * 256;
            for (ring = 0; ring < 16; ++ring)
            {
                radius = (ring + 1) * 64;
                radial_component = radius * rsin((sint32)angle);
                SVECTOR *vertex = &grid->vertices[sector][ring];
                vertex->vx = (sint16)((sint32)radial_component >> 12);
                radial_component = radius * rcos((sint32)angle);
                seed = random_streams.scene_seed;
                vertex->vz = 0;
                seed = (sint32)seed >> 1 ^ seed << 3;
                random_streams.scene_seed = seed;
                vertex->vy = (sint16)((sint32)radial_component >> 12);
                grid->vel[sector][ring] = (seed & 0xFF) - 128;
            }
        }
        for (sector = 0; sector < 16; ++sector)
        {
            for (ring = 0; ring < 15; ++ring)
            {
                for (frame_bank = 0; frame_bank < 2; ++frame_bank)
                {
                    const SVECTOR *cur_sector = &grid->vertices[sector][ring];
                    const SVECTOR *next_sector = &grid->vertices[(sector + 1 & 15)][ring];
                    uv[0] = cur_sector[0].vx + 1024;
                    uv[1] = cur_sector[0].vy + 1024;
                    uv[2] = next_sector[0].vx + 1024;
                    uv[3] = next_sector[0].vy + 1024;
                    uv[4] = cur_sector[1].vx + 1024;
                    uv[5] = cur_sector[1].vy + 1024;
                    uv[6] = next_sector[1].vx + 1024;
                    uv[7] = next_sector[1].vy + 1024;
                    for (component = 0; component < 8; ++component)
                    {
                        uv[component] = uv[component] * 191 / 2048;
                    }
                    POLY_FT4 *poly = &game_flight.warp_packets[bank][sector][ring][frame_bank];
                    setPolyFT4(poly);
                    poly->rgbc.r = 128;
                    poly->rgbc.g = 0;
                    poly->rgbc.b = 255;
                    poly->p[0].uv.u = (uint8)(base_u + uv[0]);
                    poly->p[0].uv.v = (uint8)(base_v + uv[1]);
                    poly->p[1].uv.u = (uint8)(base_u + uv[2]);
                    poly->p[1].uv.v = (uint8)(base_v + uv[3]);
                    poly->p[2].uv.u = (uint8)(base_u + uv[4]);
                    poly->p[2].uv.v = (uint8)(base_v + uv[5]);
                    poly->p[3].uv.u = (uint8)(base_u + uv[6]);
                    poly->p[3].uv.v = (uint8)(base_v + uv[7]);
                    tpage = GetTPage(0, 1, (sint32)((uint32)mesh_effect_tex[30].page_x), (sint32)((uint32)mesh_effect_tex[30].page_y));
                    poly->p[1].attr = (uint16)tpage;
                    clut = GetClut((sint32)((uint32)mesh_effect_tex[30].clut_x), (sint32)((uint32)mesh_effect_tex[30].clut_y));
                    poly->p[0].attr = (uint16)clut;
                    SetSemiTrans(poly, 1);
                }
            }
        }
    }
}

static void warp_copy_basis(WARP_GRID *grid, const MATRIX *matrix)
{
    uint32 column, row, basis_component;
    for (column = 0; column < 3; ++column)
    {
        for (row = 0; row < 3; ++row)
        {
            if (column * 2 + row * 6 == 16)
                continue;
            basis_component = (uint16)matrix->m[row][column];
            grid->matrix.m[row][column] = (sint16)basis_component;
        }
    }
    grid->matrix.m[2][2] = (sint16)(uint32)((uint16)matrix->m[2][2]);
}

static void warp_reset_waves(WARP_GRID *grid)
{
    uint32 row, column;
    for (row = 0; row < 16; ++row)
    {
        for (column = 0; column < 16; ++column)
        {
            grid->vertices[row][column].vz = 0;
            grid->vel[row][column] = 0;
        }
    }
}

static sint32 warp_reserve_departure_grid(const uint32 pos[3], const MATRIX *matrix, GAME_OBJECT *object, uint32 slot)
{
    uint32 axis, coord;
    for (; slot < 2; ++slot)
    {
        WARP_GRID *grid = &game_flight.warp[slot];
        if (grid->state != 0)
            continue;
        for (axis = 0; axis < 3; ++axis)
        {
            coord = pos[axis];
            grid->pos.coords[axis] = coord;
        }
        warp_copy_basis(grid, matrix);
        hd_reset_warp(slot);
        grid->state = 2;
        grid->object = object;
        grid->scale_shift = 0;
        grid->active = 0;
        grid->timer = 32;
        warp_reset_waves(grid);
        return (sint32)slot;
    }
    return -1;
}

sint32 warp_alloc_departure(const uint32 pos[3], const MATRIX *matrix, GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x80090160, "GAME.OVL");
    return warp_reserve_departure_grid(pos, matrix, object, (object == object_pool.player || object == object_pool.player_view ? 0 : 1));
}

static sint32 warp_reserve_arrival_grid(const VECTOR *pos, const MATRIX *matrix, GAME_OBJECT *object, uint32 slot)
{
    uint32 axis, coord;
    for (; slot < 2; ++slot)
    {
        WARP_GRID *grid = &game_flight.warp[slot];
        if (grid->state != 0)
            continue;
        for (axis = 0; axis < 3; ++axis)
        {
            coord = (axis == 0 ? pos->vx : axis == 1 ? pos->vy : pos->vz);
            grid->pos.coords[axis] = coord;
        }
        warp_copy_basis(grid, matrix);
        hd_reset_warp(slot);
        grid->state = 1;
        grid->object = object;
        grid->active = 0;
        grid->scale_shift = 0;
        grid->timer = 32;
        warp_reset_waves(grid);
        return (sint32)slot;
    }
    return -1;
}

sint32 warp_alloc_arrival(const VECTOR *pos, const MATRIX *matrix, GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x8008FEF0, "GAME.OVL");
    return warp_reserve_arrival_grid(pos, matrix, object, (object == object_pool.player || object == object_pool.player_view ? 0 : 1));
}

static void warp_update_grid(uint32 slot)
{
    uint32 state, phase, scale, fade_in, scr_coord, restoring_force, injected_height, scaled_basis, damped_vel, row, column;
    OBJECT_MOTION *camera;
    uint32 r, g = 0, b;
    SVECTOR *point;
    uint32 vertex_idx, frame_bank, last_y, grid_depth, vel;
    GAME_OBJECT *object;
    uint32 next_row_base, next_row_idx, prev_row, neighbors, sum, height, ticks;
    sint32 scr, proj, flags, depth, tx, ty, tz, distance, avg_delta;
    MATRIX scaled_matrix, spin_matrix;
    SVECTOR spin_angles, origin;
    VECTOR relative;
    const uint32 injection_shifts[6] = {4, 4, 5, 6, 7, 8};
    FUNCTION_MARKER(0x8008F03C, "GAME.OVL");
    WARP_GRID *grid = &game_flight.warp[slot];
    if (grid->state == 0)
        return;
    phase = grid->phase;
    state = grid->state;
    phase += 8;
    grid->phase = phase;
    if (state - 3 < 2)
    {
        fade_in = 64 - grid->timer;
        r = (uint8)(fade_in << 1);
        b = (uint8)(fade_in << 2);
        scale = fade_in << (grid->scale_shift & 31);
        grid->phase = phase + (grid->timer << 2);
    }
    else if (state == 7)
    {
        r = (uint8)(grid->timer << 1);
        b = (uint8)(grid->timer << 2);
        scale = grid->timer << (grid->scale_shift & 31);
        grid->phase = phase + ((64 - grid->timer) << 2);
    }
    else
    {
        r = 128;
        b = 255;
        scale = (uint32)64 << (grid->scale_shift & 31);
    }
    camera = camera_state.active;
    relative.vx = grid->pos.x - camera->coords[0];
    relative.vy = grid->pos.y - camera->coords[1];
    relative.vz = grid->pos.z - camera->coords[2];
    ApplyMatrixLV(&camera_state.view, &relative, &relative);
    tx = relative.vx >> 4;
    camera_state.render.t[0] = tx;
    ty = relative.vy >> 4;
    tz = relative.vz >> 4;
    camera_state.render.t[1] = ty;
    camera_state.render.t[2] = tz;
    if (hd_active())
    {
        if (state - 3 < 5 || state == 9)
            hd_capture_warp(slot, scale, r, b);
    }
    else if ((tx < 0 ? -tx : tx) < 32000 && (ty < 0 ? -ty : ty) < 32000 && (tz < 0 ? -tz : tz) < 32000)
    {
        for (column = 0; column < 3; ++column)
        {
            for (row = 0; row < 3; ++row)
            {
                scaled_basis = grid->matrix.m[row][column] * scale;
                scaled_matrix.m[row][column] = (sint16)((sint32)scaled_basis >> 6);
            }
        }
        MulMatrix0(&camera_state.view, &scaled_matrix, &scaled_matrix);
        phase = grid->phase;
        spin_angles.vx = 0;
        spin_angles.vy = 0;
        spin_angles.vz = (sint16)phase;
        RotMatrixYXZ(&spin_angles, &spin_matrix);
        MulMatrix0(&scaled_matrix, &spin_matrix, &scaled_matrix);
        SetRotMatrix(&scaled_matrix);
        SetTransMatrix(&camera_state.render);
        origin.vx = 0;
        origin.vy = 0;
        origin.vz = 0;
        depth = RotTransPers(&origin, &scr, &proj, &flags);
        if (!(depth < 33 && (flags & 0xFFFF0000) != 0))
        {
            if (grid->state - 3 < 2 || grid->state - 5 < 2 || grid->state == 9 || grid->state == 7)
            {
                for (row = 0; row < 16; ++row)
                {
                    for (column = 0; column < 16; ++column)
                    {
                        vertex_idx = row * 16 + column;
                        point = &grid->vertices[row][column];
                        depth = RotTransPers(point, &scr, &proj, &flags);
                        geometry_workspace.scr[vertex_idx] = scr;
                        proj_workspace.depth[vertex_idx] = depth;
                    }
                }
                for (row = 0; row < 16; ++row)
                {
                    next_row_base = (row + 1 & 15) * 16;
                    for (column = 0; column < 15; ++column)
                    {
                        frame_bank = frame_number & 1;
                        POLY_FT4 *poly = &game_flight.warp_packets[slot][row][column][frame_bank];
                        grid_depth = proj_workspace.depth[255];
                        vertex_idx = row * 16 + column;
                        scr_coord = (uint16)geometry_workspace.points[vertex_idx].x;
                        poly->p[0].xy.x = (sint16)scr_coord;
                        scr_coord = (uint16)geometry_workspace.points[vertex_idx].y;
                        poly->p[0].xy.y = (sint16)scr_coord;
                        vertex_idx = next_row_base + column;
                        scr_coord = (uint16)geometry_workspace.points[vertex_idx].x;
                        poly->p[1].xy.x = (sint16)scr_coord;
                        scr_coord = (uint16)geometry_workspace.points[vertex_idx].y;
                        poly->p[1].xy.y = (sint16)scr_coord;
                        vertex_idx = row * 16 + column + 1;
                        scr_coord = (uint16)geometry_workspace.points[vertex_idx].x;
                        poly->p[2].xy.x = (sint16)scr_coord;
                        scr_coord = (uint16)geometry_workspace.points[vertex_idx].y;
                        poly->p[2].xy.y = (sint16)scr_coord;
                        vertex_idx = next_row_base + column + 1;
                        scr_coord = (uint16)geometry_workspace.points[vertex_idx].x;
                        poly->p[3].xy.x = (sint16)scr_coord;
                        last_y = (uint16)geometry_workspace.points[vertex_idx].y;
                        grid_depth <<= 6;
                        poly->rgbc.r = (uint8)r;
                        frame_bank = frame_number & 1;
                        poly->p[3].xy.y = (sint16)last_y;
                        game_flight.warp_packets[slot][row][column][frame_bank].rgbc.g = (uint8)g;
                        frame_bank = frame_number & 1;
                        game_flight.warp_packets[slot][row][column][frame_bank].rgbc.b = (uint8)b;
                        frame_bank = frame_number & 1;
                        poly = &game_flight.warp_packets[slot][row][column][frame_bank];
                        render_insert_prim((sint32)grid_depth, poly);
                    }
                }
            }
        }
    }
    for (row = 0; row < 16; ++row)
    {
        next_row_idx = row + 1 & 15;
        prev_row = row - 1 & 15;
        for (column = 0; column < 16; ++column)
        {
            point = &grid->vertices[row][column];
            height = point->vz;
            neighbors = 0;
            sum = 0;
            if (column < 15)
            {
                neighbors = 3;
                sum = grid->vertices[row][column + 1].vz - height + (grid->vertices[next_row_idx][column + 1].vz - height) + (grid->vertices[prev_row][column + 1].vz - height);
            }
            if (column > 0)
            {
                neighbors += 3;
                sum += grid->vertices[row][column - 1].vz - height;
                sum += grid->vertices[next_row_idx][column - 1].vz - height;
                sum += grid->vertices[prev_row][column - 1].vz - height;
            }
            neighbors += 2;
            sum += grid->vertices[prev_row][column].vz - height;
            sum += grid->vertices[next_row_idx][column].vz - height;
            avg_delta = (sint32)sum / (sint32)neighbors;
            point = &grid->vertices[row][column];
            restoring_force = point->vz;
            vel = grid->vel[row][column];
            restoring_force = (sint32)(0 - restoring_force) >> 2;
            vel += restoring_force + avg_delta;
            damped_vel = vel * 15;
            grid->vel[row][column] = (sint32)damped_vel >> 4;
            point->vz = (sint16)((uint32)((uint16)point->vz) + ((sint32)damped_vel >> 8));
        }
    }
    state = grid->state;
    if (state == 6)
    {
        object = grid->object;
        distance = vector_len_approx((sint32)(grid->pos.x - object->motion.coords[0]), (sint32)(grid->pos.y - object->motion.coords[1]), (sint32)(grid->pos.z - object->motion.coords[2]));
        for (row = 0; row < 16; ++row)
        {
            for (column = 0; column < 6; ++column)
            {
                injected_height = distance >> (grid->scale_shift + injection_shifts[column] & 31);
                grid->vertices[row][column].vz = (sint16)injected_height;
            }
        }
        if (grid->timer == 0)
            sound_play_distant_at_camera(grid->pos.coords, 24, 256);
    }
    else if (state - 1 < 2 || state == 8)
    {
        glow_draw_star(grid->pos.coords, 0x808080, grid->timer * 300);
    }
    grid->timer -= 1;
    if ((sint32)grid->timer > 0)
        return;
    state = grid->state;
    switch (state)
    {
        case 8:
            grid->state = 0;
            return;
        case 7:
            grid->state = 8;
            ticks = 32;
            break;
        case 3:
        case 4:
        case 5:
        case 6:
            grid->state = 9;
            ticks = 160;
            break;
        case 1:
            grid->state = 3;
            ticks = 64;
            break;
        case 2:
            grid->state = 4;
            ticks = 64;
            break;
        case 9:
            grid->state = 7;
            ticks = 63;
            break;
        default:
            return;
    }
    grid->timer = ticks;
}

void warp_update_active_grids(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x800903D0, "GAME.OVL");
    for (slot = 0; slot < 2; ++slot)
    {
        if (game_flight.warp[slot].active != 0)
            warp_update_grid(slot);
    }
}

static void engine_set_anchor_pos(ENGINE_EFFECT *engine, const MODEL_GEOMETRY *mesh, const ENGINE_ANCHOR *anchor)
{
    const SVECTOR *v0, *v1;
    XASSERT(mesh && anchor->vertex0 < mesh->vertex_count && anchor->vertex1 < mesh->vertex_count);
    v0 = &mesh->vertices[anchor->vertex0];
    v1 = &mesh->vertices[anchor->vertex1];
    engine->pos.vx = (sint16)((v0->vx + v1->vx) / 2);
    engine->pos.vy = (sint16)((v0->vy + v1->vy) / 2);
    engine->pos.vz = (sint16)((v0->vz + v1->vz) / 2);
    engine->width = anchor->width;
    engine->len = anchor->len;
}

static void engine_init_effect(ENGINE_EFFECT *engine, const MODEL_GEOMETRY *mesh, const ENGINE_PROFILE *profile)
{
    if (profile->anchor.vertex0 == 0xFFFFFFFF)
    {
        engine->reservation = 0;
        return;
    }
    engine->reservation = heap_alloc_back(36);
    if (!engine->reservation)
        return;
    engine_set_anchor_pos(engine, mesh, &profile->anchor);
    engine->intensity = 0;
    engine->secondary_color = profile->secondary_color;
    engine->primary_color = profile->primary_color;
    engine->offset = profile->offset;
}

void engine_init_four(GAME_OBJECT *object, ENGINE_PROFILE profile0, ENGINE_PROFILE profile1, ENGINE_PROFILE profile2, ENGINE_PROFILE profile3)
{
    GAME_OBJECT *ship;
    FUNCTION_MARKER(0x800D39D8, "GAME.OVL");
    ship = object;
    engine_init_effect(&ship->engines[0], ship->mesh, &profile0);
    engine_init_effect(&ship->engines[1], ship->mesh, &profile1);
    engine_init_effect(&ship->engines[2], ship->mesh, &profile2);
    engine_init_effect(&ship->engines[3], ship->mesh, &profile3);
}

static const ENGINE_PROFILE absent_engine = {
    {0xFFFFFFFF, 0, 0, 0},
    0,
    0,
    0
};

void engine_init_three(GAME_OBJECT *object, ENGINE_PROFILE profile0, ENGINE_PROFILE profile1, ENGINE_PROFILE profile2)
{
    FUNCTION_MARKER(0x800D3E00, "GAME.OVL");
    engine_init_four(object, profile0, profile1, profile2, absent_engine);
}

void engine_init_pair(GAME_OBJECT *object, ENGINE_PROFILE profile0, ENGINE_PROFILE profile1)
{
    FUNCTION_MARKER(0x800D3F0C, "GAME.OVL");
    engine_init_four(object, profile0, profile1, absent_engine, absent_engine);
}

void engine_init_single(GAME_OBJECT *object, ENGINE_PROFILE profile)
{
    FUNCTION_MARKER(0x800D3FCC, "GAME.OVL");
    engine_init_four(object, profile, absent_engine, absent_engine, absent_engine);
}

static void engine_blend_intensity(ENGINE_EFFECT *engine, uint32 ratio)
{
    uint32 reverse, next_intensity, target;
    reverse = (sint32)ratio < 0;
    if (ratio == 0)
    {
        reverse = (sint32)engine->intensity < 0;
    }
    if (reverse != 0)
    {
        if ((sint32)ratio < (sint32)engine->intensity)
            next_intensity = ratio;
        else
        {
            next_intensity = (sint32)(engine->intensity + 16) < (sint32)ratio ? engine->intensity + 8 : ratio;
        }
        engine->intensity = next_intensity;
        return;
    }
    target = ratio;
    if (player_craft[game_flight.craft_idx].engines[1].vertex0 != 0xFFFFFFFF)
    {
        if ((sint32)(game_flight.yaw.rate * ((uint32)engine->pos.vx)) > 0)
            target = (sint32)(ratio * 3) / 4;
    }
    if ((sint32)target >= (sint32)engine->intensity)
        next_intensity = target;
    else
        next_intensity = (sint32)engine->intensity < 17 ? 16 : engine->intensity - 8;
    engine->intensity = next_intensity;
}

void engine_draw_player(GAME_OBJECT *object)
{
    const MODEL_GEOMETRY *geometry;
    ENGINE_EFFECT *engine;
    uint32 ratio, color;
    const ENGINE_ANCHOR *anchor;
    uint32 slot;
    FUNCTION_MARKER(0x800C5E0C, "GAME.OVL");
    ratio = math_divide_mips(object->motion.speed * 255, script_ships[object->identifier].speed + 1);
    geometry = object->mesh;
    if ((sint32)((sint32)ratio < 0 ? 0 - ratio : ratio) >= 256)
        ratio = (sint32)ratio < 0 ? (uint32)-255 : 255;
    for (slot = 0; slot < 3; ++slot)
    {
        engine = &object->engines[slot];
        if ((sint32)engine->intensity >= 256)
            engine->intensity = 255;
        else if ((sint32)engine->intensity < -255)
            engine->intensity = -255;
    }
    if ((sint32)ratio > 0)
        color = 0xFF8040;
    else if (ratio != 0)
        color = 0x2040FF;
    else
    {
        engine = &object->engines[0];
        color = (sint32)engine->intensity > 0 ? 0xFF8040 : 0x2040FF;
    }
    for (slot = 0; slot < 3; ++slot)
    {
        engine = &object->engines[slot];
        anchor = &player_craft[game_flight.craft_idx].engines[slot];
        if (anchor->vertex0 == 0xFFFFFFFF)
            continue;
        engine_set_anchor_pos(engine, geometry, anchor);
        engine_blend_intensity(engine, ratio);
        engine->offset = 0;
        if (slot == 0 && anchor->vertex0 == 0x51)
            engine->offset = -100;
        else if (slot == 0 && anchor->vertex0 == 0x25)
            engine->offset = 100;
        engine->secondary_color = 0xFFFFFF;
        engine->primary_color = color;
        plume_draw(object, engine, (uint32)(slot == 0 && anchor->vertex0 == 0x2B ? 0 : 1));
    }
}

void engine_draw_ship(GAME_OBJECT *object)
{
    ENGINE_EFFECT *engines, *engine;
    uint32 intensity, slot;
    FUNCTION_MARKER(0x800C5C20, "GAME.OVL");
    intensity = object->motion.speed;
    if (intensity == 0 && (object->flags & 16) != 0)
        return;
    intensity = math_divide_mips((intensity << 8) - intensity, script_ships[object->identifier].speed + 1);
    engines = object->engines;
    if (engines[0].reservation)
    {
        if ((sint32)(engines[0].intensity - intensity) >= 17)
            intensity = engines[0].intensity - 16;
    }
    if ((sint32)intensity < 16)
        intensity = 16;
    if ((sint32)intensity >= 256)
        intensity = 255;
    for (slot = 0; slot < 4; ++slot)
    {
        engine = &engines[slot];
        if (!engine->reservation)
            continue;
        engine->intensity = intensity;
        if (slot < 3 && (slot != 0 || engines[1].reservation))
        {
            if ((sint32)(((uint32)(sint32)(sint16)object->motion.last_turn[0]) * ((uint32)(sint32)engine->pos.vx)) > 0)
                engine->intensity = (sint32)intensity >> 1;
        }
        plume_draw(object, engine, 1);
    }
}

static void flight_focus_dir(VECTOR *dir, uint32 dx, uint32 dy, uint32 dz)
{
    for (;;)
    {
        if ((sint32)((sint32)dx < 0 ? 0 - dx : dx) < 16384 && (sint32)((sint32)dy < 0 ? 0 - dy : dy) < 16384 && (sint32)((sint32)dz < 0 ? 0 - dz : dz) < 16384)
            break;
        dx = (sint32)dx >> 1;
        dy = (sint32)dy >> 1;
        dz = (sint32)dz >> 1;
    }
    dir->vx = dx;
    dir->vy = dy;
    dir->vz = dz;
    vector_normalize(dir, dir);
}

void flight_update_beam_impact(void)
{
    VECTOR dir;
    GAME_OBJECT *subject, *target;
    uint32 focus_x, target_delta_y, focus_step_y, dir_z, impact_ticks;
    FUNCTION_MARKER(0x8007C72C, "GAME.OVL");
    subject = game_flight.sequence.subject;
    subject->shield = 255;
    game_flight.sequence.pos.vx = subject->motion.coords[0] - 20000;
    game_flight.sequence.pos.vy = subject->motion.coords[1] - 20000;
    target = game_flight.sequence.target;
    game_flight.sequence.pos.vz = subject->motion.coords[2] - 20000;
    target_delta_y = target->motion.coords[1];
    target_delta_y -= subject->motion.coords[1];
    flight_focus_dir(&dir, target->motion.coords[0] - subject->motion.coords[0], target_delta_y, target->motion.coords[2] - subject->motion.coords[2]);
    focus_x = game_flight.sequence.focus.vx;
    focus_step_y = dir.vy;
    focus_x += dir.vx >> 5;
    game_flight.sequence.focus.vx = focus_x;
    focus_step_y = (sint32)focus_step_y >> 5;
    dir_z = dir.vz;
    impact_ticks = game_flight.sequence.effect_ticks;
    game_flight.sequence.focus.vy += focus_step_y;
    game_flight.sequence.focus.vz = (uint32)game_flight.sequence.focus.vz + (uint32)((sint32)dir_z >> 5);
    if ((sint32)impact_ticks > 0)
    {
        ++impact_ticks;
        game_flight.sequence.effect_ticks = impact_ticks;
        camera_draw_impact(&game_flight.sequence.impact, impact_ticks);
        if ((sint32)(game_flight.sequence.effect_ticks << 5) >= 20001)
            scene_state.exit_code = 3;
    }
    camera_set_pos(&game_flight.sequence.pos);
    camera_set_up(0, 0xFFFFF000, 0);
}

void flight_update_planet_effect(void)
{
    const uint32 *subject_coords;
    VECTOR dir, spark_dir;
    GAME_OBJECT *subject, *target;
    OBJECT_MOTION *camera;
    uint32 dir_x, dir_y, dir_z, dx, dy, dz, focus_frames, focus_coord, seed_y, seed_x, camera_coord;
    FUNCTION_MARKER(0x8007C938, "GAME.OVL");
    subject = game_flight.sequence.subject;
    subject->shield = 255;
    game_flight.sequence.pos.vx = subject->motion.coords[0] - 100000;
    game_flight.sequence.pos.vy = subject->motion.coords[1] - 100000;
    target = game_flight.sequence.target;
    game_flight.sequence.pos.vz = subject->motion.coords[2] - 100000;
    subject_coords = subject->motion.coords;
    dx = target->motion.coords[0] - subject_coords[0];
    dy = target->motion.coords[1] - subject_coords[1];
    focus_frames = game_flight.sequence.focus_ticks;
    dz = target->motion.coords[2] - subject_coords[2];
    ++focus_frames;
    game_flight.sequence.focus_ticks = focus_frames;
    if ((sint32)focus_frames < 150)
    {
        flight_focus_dir(&dir, dx, dy, dz);
        camera_state.render.t[0] = 0;
        dir_x = dir.vx;
        camera_state.render.t[1] = 0;
        camera_state.render.t[2] = 0;
        dir_y = dir.vy;
        game_flight.sequence.focus.vx += dir_x << 1;
        dir_z = dir.vz;
        game_flight.sequence.focus.vy += dir_y << 1;
        seed_x = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        game_flight.sequence.focus.vz += dir_z << 1;
        spark_dir.vx = (seed_x & 1023) - 512;
        random_streams.scene_seed = seed_x;
        seed_y = (sint32)seed_x >> 1 ^ seed_x << 3;
        spark_dir.vy = (seed_y & 1023) - 512;
        random_streams.scene_seed = seed_y;
        random_streams.scene_seed = (sint32)seed_y >> 1 ^ seed_y << 3;
        spark_dir.vz = (random_streams.scene_seed & 1023) - 512;
        SetRotMatrix(&camera_state.render);
        SetTransMatrix(&camera_state.render);
        game_emit_radial_effect(game_flight.sequence.focus.vx, game_flight.sequence.focus.vy, game_flight.sequence.focus.vz, 10000, 0x80E080);
        game_emit_vector_effect(&game_flight.sequence.focus, &spark_dir, 0x206020, 9000);
    }
    else
    {
        game_flight.sequence.effect_ticks += 1;
    }
    if (game_flight.sequence.focus_ticks == 150)
    {
        sound_play_sample_pitch(4, 128);
        game_set_scr_tint(40, 128, 40);
    }
    camera = camera_state.active;
    focus_coord = game_flight.sequence.focus.vx;
    camera_coord = camera->coords[0];
    (void)((sint32)(focus_coord - camera_coord) >> 2);
    focus_coord = game_flight.sequence.focus.vy;
    camera_coord = camera->coords[1];
    (void)((sint32)(focus_coord - camera_coord) >> 2);
    focus_coord = game_flight.sequence.focus.vz;
    camera_coord = camera->coords[2];
    (void)((sint32)(focus_coord - camera_coord) >> 2);
    if ((sint32)game_flight.sequence.effect_ticks > 0 && (sint32)game_flight.sequence.effect_ticks >= 251)
        scene_state.exit_code = 3;
    camera_set_pos(&game_flight.sequence.pos);
    camera_set_up(0, 0xFFFFF000, 0);
}

static void flight_focus_subject(GAME_OBJECT *object)
{
    uint32 focus_z;
    game_flight.sequence.player_hidden = 1;
    camera_reset_follow();
    camera_set_focus(&game_flight.sequence.focus);
    camera_set_target(object, NULL);
    game_flight.sequence.focus.vx = game_flight.sequence.subject->motion.coords[0];
    game_flight.sequence.focus.vy = game_flight.sequence.subject->motion.coords[1];
    focus_z = game_flight.sequence.subject->motion.coords[2];
    camera_state.mode = 5;
    game_flight.sequence.focus.vz = focus_z;
}

void flight_begin_beam_impact(GAME_OBJECT *object, GAME_OBJECT *target)
{
    uint32 next_chapter, next_mission, start_frame;
    FUNCTION_MARKER(0x8007CD88, "GAME.OVL");
    next_chapter = campaign_progress.on_success.chapter;
    next_mission = campaign_progress.on_success.mission;
    start_frame = frame_number;
    scene_state.scripted_camera = 1;
    campaign_progress.result = (uint16)2;
    game_flight.sequence.subject = object;
    game_flight.sequence.target = target;
    campaign_progress.next.chapter = ((uint16)next_chapter);
    campaign_progress.next.mission = ((uint16)next_mission);
    scene_state.exit_start = start_frame;
    render_set_reduced_height(512);
    light_refresh_scene();
    game_flight.sequence.control_mode = FLIGHT_BEAM_IMPACT;
    object_remove_by_kind(3);
    object_remove_others_by_kind(1, object);
    flight_focus_subject(object);
}

void flight_begin_planet_effect(GAME_OBJECT *object, GAME_OBJECT *target)
{
    uint32 start_frame;
    FUNCTION_MARKER(0x8007CEAC, "GAME.OVL");
    start_frame = frame_number;
    scene_state.scripted_camera = 1;
    game_flight.sequence.subject = object;
    game_flight.sequence.target = target;
    scene_state.exit_start = start_frame;
    render_set_reduced_height(512);
    light_refresh_scene();
    game_flight.sequence.control_mode = FLIGHT_PLANET_EFFECT;
    object_remove_others_by_kind(3, object);
    object_remove_by_kind(1);
    flight_focus_subject(object);
    sound_play_sample_pitch(24, 100);
    sound_play_sample_pitch(24, 100);
    sound_play_sample_pitch(24, 128);
    sound_play_sample_pitch(24, 80);
}

void flight_rotate_player_y(uint32 angle)
{
    MATRIX matrix;
    FUNCTION_MARKER(0x80092778, "GAME.OVL");
    if (angle == 0)
        return;
    matrix_rotate_y_before(&matrix, &object_pool.player->rot, angle);
    matrix_copy_rot(&object_pool.player->rot, &matrix);
}

void flight_rotate_player_x(uint32 angle)
{
    MATRIX matrix;
    FUNCTION_MARKER(0x80092730, "GAME.OVL");
    if (angle == 0)
        return;
    matrix_rotate_x_before(&matrix, &object_pool.player->rot, angle);
    matrix_copy_rot(&object_pool.player->rot, &matrix);
}

void flight_rotate_player_z(uint32 angle)
{
    MATRIX matrix;
    FUNCTION_MARKER(0x800927C0, "GAME.OVL");
    if (angle == 0)
        return;
    matrix_rotate_z_before(&matrix, &object_pool.player->rot, angle);
    matrix_copy_rot(&object_pool.player->rot, &matrix);
}

void flight_launch_escape_pod(void)
{
    GAME_OBJECT *object, *player, *pod;
    static const uint32 categories[3] = {3, 1, 6};
    uint32 category_idx, x, y, z, player_y, pod_roll, camera_mode, basis_component, player_generation, seed, light_seed;
    uint32 row, column, message_idx, pod_model;
    sint32 nearest_distance, distance;
    FUNCTION_MARKER(0x8007B840, "GAME.OVL");
    for (;;)
    {
        nearest_distance = 0x7FFFFFF;
        for (category_idx = 0; category_idx < 3; ++category_idx)
        {
            object = object_lookup(categories[category_idx]);
            while (object != NULL)
            {
                if ((object->flags & 0x10) != 0)
                {
                    player = object_pool.player;
                    distance = vector_len_approx((sint32)(object->motion.coords[0] - player->motion.coords[0]), (sint32)(object->motion.coords[1] - player->motion.coords[1]), (sint32)(object->motion.coords[2] - player->motion.coords[2]));
                    gameplay_scratch = distance;
                    if (distance < nearest_distance)
                        nearest_distance = distance;
                }
                object = object->category_next;
            }
        }
        if (nearest_distance > 160000)
            break;
        player = object_pool.player;
        player->motion.coords[0] -= (uint32)((sint32)(player->rot.m[2][0] * 625u) >> 8);
        player_y = player->motion.coords[1];
        player_y -= (uint32)((sint32)(player->rot.m[2][1] * 625u) >> 8);
        player->motion.coords[1] = player_y;
        player->motion.coords[2] -= (uint32)((sint32)(player->rot.m[2][2] * 625u) >> 8);
    }
    player = object_pool.player;
    pod_model = model_indices.lescape;
    x = player->motion.coords[0];
    y = player->motion.coords[1];
    z = player->motion.coords[2];
    scene_state.exit_start = frame_number;
    pod = object_create(pod_model, x, y, z, 0);
    pod->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    pod->draw_prims = (OBJECT_CALLBACK){object_draw_prims, NULL, NULL};
    player = object_pool.player;
    pod->identifier = mission_state.escape_ship;
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            basis_component = (uint16)player->rot.m[column][row];
            if (row == 2 && column == 2)
            {
                pod->update = (OBJECT_CALLBACK){scene_update_escape_pod, NULL, NULL};
                pod->action_timer = 1;
                pod->render.scale_shift = 0xFFFFFFFD;
            }
            pod->rot.m[row][column] = (sint16)basis_component;
        }
    }
    pod->action.pod.yaw = random_signed_between(3, 32);
    pod_roll = random_signed_between(3, 32);
    seed = random_streams.scene_seed;
    player = object_pool.player;
    pod->action.pod.roll = pod_roll;
    pod->draw_distance = 200000;
    light_seed = (sint32)seed >> 1 ^ seed << 3;
    seed = (sint32)light_seed >> 1 ^ light_seed << 3;
    pod->task_target.object = player;
    player_generation = player->generation;
    random_streams.scene_seed = seed;
    pod->task_target.generation = (uint16)player_generation;
    light_attach_vertex(pod, 10, 0xBBBBBB, light_seed & 15 | 32, seed & 31);
    player = object_pool.player;
    pod->remove = (OBJECT_CALLBACK){game_finalize_ship_removal, NULL, NULL};
    pod->motion.speed_step = 512;
    pod->motion.coords[0] -= (uint32)(((sint16)(uint32)((uint16)player->rot.m[1][0])) >> 11);
    pod->motion.coords[1] -= (uint32)(((sint16)(uint32)((uint16)player->rot.m[1][1])) >> 11);
    pod->motion.coords[2] -= (uint32)(((sint16)(uint32)((uint16)player->rot.m[1][2])) >> 11);
    pod->motion.coords[0] -= (uint32)(((sint16)(uint32)((uint16)player->rot.m[2][0])) >> 11);
    pod->motion.coords[1] -= (uint32)(((sint16)(uint32)((uint16)player->rot.m[2][1])) >> 11);
    pod->motion.coords[2] -= (uint32)(((sint16)(uint32)((uint16)player->rot.m[2][2])) >> 11);
    game_emit_wide_particles(8, player->motion.coords[0], player->motion.coords[1], player->motion.coords[2], 0, 0, 0);
    player = object_pool.player;
    game_emit_narrow_particles(8, player->motion.coords[0], player->motion.coords[1], player->motion.coords[2], 0, 0, 0);
    game_set_scr_tint(255, 255, 255);
    camera_mode = camera_state.mode;
    game_flight.sequence.pod = pod;
    game_flight.sequence.follow = (sint32)camera_mode >= 4 ? 1 : 0;
    game_flight.sequence.follow = 1;
    game_flight.sequence.distance = 1024;
    camera_state.mode = 5;
    game_flight.sequence.destruction_delay = 60;
    camera_reset_follow();
    if (game_flight.sequence.follow != 0)
    {
        camera_set_target_pair(pod, object_pool.player_view);
        camera_set_follow_distance(game_flight.sequence.distance, 1);
    }
    else
    {
        camera_set_target(object_pool.player, NULL);
        camera_set_eye_object(pod);
    }
    camera_request_snap();
    message_init();
    message_idx = random_between(0, 2);
    gameplay_scratch = message_idx;
    if (message_idx == 0)
        radio_request_message(21, "Successful escape pod separation");
    else if (message_idx == 1)
        radio_request_message(20, "Auto ejection procedure complete");
    else if (message_idx == 2)
        radio_request_message(17, "Auto ejection procedure successful");
}

void flight_apply_rot(MATRIX *matrix, uint32 yaw, uint32 pitch, uint32 roll)
{
    MATRIX axis_matrix, yaw_pitch_matrix;
    FUNCTION_MARKER(0x80092808, "GAME.OVL");
    if (yaw == 0 && pitch == 0 && roll == 0)
        return;
    if (yaw != 0)
    {
        if (pitch != 0)
        {
            matrix_rotate_y_before(&axis_matrix, matrix, yaw);
            if (roll != 0)
            {
                matrix_rotate_x_before(&yaw_pitch_matrix, &axis_matrix, pitch);
                matrix_rotate_z_before(matrix, &yaw_pitch_matrix, roll);
            }
            else
            {
                matrix_rotate_x_before(matrix, &axis_matrix, pitch);
            }
        }
        else
        {
            matrix_rotate_y_before(&axis_matrix, matrix, yaw);
            if (roll != 0)
                matrix_rotate_z_before(matrix, &axis_matrix, roll);
            else
                matrix_copy_rot(matrix, &axis_matrix);
        }
    }
    else if (pitch != 0)
    {
        if (roll != 0)
        {
            matrix_rotate_x_before(&axis_matrix, matrix, pitch);
            matrix_rotate_z_before(matrix, &axis_matrix, roll);
        }
        else
        {
            matrix_rotate_x_before(matrix, matrix, pitch);
        }
    }
    else
    {
        matrix_rotate_z_before(&axis_matrix, matrix, roll);
        matrix_copy_rot(matrix, &axis_matrix);
    }
}

OBJECT_MOTION *camera_get_follow_motion(void)
{
    FUNCTION_MARKER(0x80092B24, "GAME.OVL");
    return &camera_state.follow_motion;
}
