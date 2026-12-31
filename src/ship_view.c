#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

void front_build_model_bounds(MODEL_RECORD *model, FRONT_MODEL_BOUNDS *bounds)
{
    sint32 minimum[3] = {0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF};
    sint32 maximum[3] = {0, 0, 0};
    sint32 radius_candidates[4];
    sint32 vertex_count;
    sint32 vertex_idx, candidate_idx;
    uint32 axis;
    sint32 coord, abs_min_y, radius_candidate, span_y, span_z, depth, ship_len;
    sint32 abs_min_x, span_x;
    sint32 max_z;
    uint32 negated_sum, max_span, radius;
    FRONT_SHIP *ship;
    FUNCTION_MARKER(0x8008F56C, "FRONT.OVL");
    vertex_count = model->mesh.vertex_count;
    for (vertex_idx = 0; vertex_idx < vertex_count; ++vertex_idx)
    {
        const SVECTOR *vertex = &model->mesh.vertices[vertex_idx];
        for (axis = 0; axis < 3; ++axis)
        {
            coord = axis == 0 ? vertex->vx : axis == 1 ? vertex->vy : vertex->vz;
            if (coord < minimum[axis])
                minimum[axis] = coord;
            if (coord > maximum[axis])
                maximum[axis] = coord;
        }
    }
    abs_min_x = minimum[0] < 0 ? -minimum[0] : minimum[0];
    abs_min_y = minimum[1] < 0 ? -minimum[1] : minimum[1];
    bounds->minimum[0] = (sint16)minimum[0];
    bounds->minimum[1] = (sint16)minimum[1];
    bounds->minimum[2] = (sint16)minimum[2];
    model->radius = abs_min_x;
    model->extent_x = (sint16)maximum[0];
    model->extent_y = (sint16)maximum[1];
    model->extent_z = (sint16)maximum[2];
    if (abs_min_x < abs_min_y)
        model->radius = abs_min_y;
    radius_candidates[0] = minimum[2];
    radius_candidates[1] = maximum[0];
    radius_candidates[2] = maximum[1];
    radius_candidates[3] = maximum[2];
    for (candidate_idx = 0; candidate_idx < 4; ++candidate_idx)
    {
        radius_candidate = radius_candidates[candidate_idx] < 0 ? -radius_candidates[candidate_idx] : radius_candidates[candidate_idx];
        if (((sint32)model->radius) < radius_candidate)
            model->radius = radius_candidate;
    }
    negated_sum = 0 - (minimum[0] + (uint32)maximum[0]);
    negated_sum += negated_sum >> 31;
    bounds->center.vx = (sint16)((sint32)negated_sum >> 1);
    negated_sum = 0 - (minimum[1] + (uint32)maximum[1]);
    negated_sum += negated_sum >> 31;
    bounds->center.vy = (sint16)((sint32)negated_sum >> 1);
    negated_sum = 0 - (minimum[2] + (uint32)maximum[2]);
    negated_sum += negated_sum >> 31;
    bounds->center.vz = (sint16)((sint32)negated_sum >> 1);
    span_x = model->extent_x - bounds->minimum[0];
    if (span_x < 0)
        span_x = -span_x;
    bounds->half_extent = span_x;
    span_y = model->extent_y - bounds->minimum[1];
    if (span_y < 0)
        span_y = -span_y;
    if (span_x < span_y)
        bounds->half_extent = span_y;
    span_z = model->extent_z - bounds->minimum[2];
    if (span_z < 0)
        span_z = -span_z;
    if ((sint32)bounds->half_extent < span_z)
        bounds->half_extent = span_z;
    max_span = bounds->half_extent;
    max_span += max_span >> 31;
    bounds->half_extent = (sint32)max_span >> 1;
    max_z = model->extent_z;
    bounds->scale_shift = (sint16)-2;
    radius = bounds->half_extent;
    depth = max_z - bounds->minimum[2];
    if (depth < 0)
        depth = -depth;
    bounds->radius = (sint16)radius;
    bounds->depth = depth;
    if ((sint16)radius >= 10001)
    {
        do
        {
            radius = bounds->radius;
            radius += radius >> 31;
            bounds->radius = (sint16)((sint32)radius >> 1);
            bounds->scale_shift = (sint16)((uint32)((uint16)bounds->scale_shift) - 1);
        } while (bounds->radius >= 10001);
    }
    bounds->center.vx = (sint16)(bounds->center.vx >> ((0 - (uint32)(sint32)bounds->scale_shift) & 31));
    bounds->center.vy = (sint16)(bounds->center.vy >> ((0 - (uint32)(sint32)bounds->scale_shift) & 31));
    bounds->center.vz = (sint16)(bounds->center.vz >> ((0 - (uint32)(sint32)bounds->scale_shift) & 31));
    if (!front_preview.ship_count)
        return;
    ship = front_preview_ship(front_preview.loaded_ship);
    ship_len = ship->len;
    bounds->spin_step = (sint16)30;
    while (ship_len > 0)
    {
        ship_len >>= 1;
        bounds->spin_step = (sint16)((uint32)((uint16)bounds->spin_step) - 3);
    }
}

uint32 front_init_model_lighting(void)
{
    MATRIX light_matrix = {0};
    FUNCTION_MARKER(0x8008FDF8, "FRONT.OVL");
    light_matrix.m[0][0] = ONE;
    light_matrix.m[1][1] = ONE;
    light_matrix.m[2][2] = ONE;
    SetLightMatrix(&light_matrix);
    SetBackColor(96, 96, 96);
    light_set_color(0, 0, 0, 0);
    light_set_dir(0, 0, 1000, 1000);
    light_set_color(1, 128, 128, 128);
    light_set_dir(1, 1000, (uint32)-1000, 1000);
    light_set_color(2, 0, 0, 0);
    return light_set_dir(2, 0, 1000, 1000);
}

static uint32 front_rotate_preview_model(GAME_OBJECT *object)
{
    uint32 slot;
    uint32 spin_step;
    uint32 half_step;
    uint32 yaw;
    uint32 pitch;
    uint32 roll;
    FUNCTION_MARKER(0x80090274, "FRONT.OVL");
    slot = object->action.preview.slot;
    object->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    object->normalization_ticks = 0;
    spin_step = front_preview.slots[slot].spin_step;
    if (!spin_step)
        return 1;
    yaw = object->motion.angles[OBJECT_YAW];
    slot = object->action.preview.slot;
    object->motion.angles[OBJECT_YAW] = yaw + spin_step;
    pitch = object->motion.angles[OBJECT_PITCH];
    spin_step = front_preview.slots[slot].spin_step;
    slot = object->action.preview.slot;
    roll = object->motion.angles[OBJECT_ROLL];
    object->motion.angles[OBJECT_PITCH] = pitch + spin_step;
    half_step = front_preview.slots[slot].spin_step;
    half_step += half_step >> 31;
    half_step = (sint32)half_step >> 1;
    object->motion.angles[OBJECT_ROLL] = roll + 1 + half_step;
    return half_step;
}

static uint32 front_init_model_preview(void)
{
    GAME_OBJECT *camera_object, *preview_model;
    uint32 slot;
    sint32 model_idx;
    uint32 ship_idx;
    FRONT_SHIP *ship;
    FRONT_MODEL_BOUNDS *bounds;
    GAME_OBJECT *active_camera;
    uint32 preview_depth, accel_component;
    uint32 center_z;
    FUNCTION_MARKER(0x8008FEC8, "FRONT.OVL");
    object_remove_all();
    object_init_pool();
    front_init_model_lighting();
    camera_object = front_create_model_object(1, 0, 0, 0, 0);
    matrix_set_identity(&camera_object->rot);
    object_pool.player = camera_object;
    camera_object->update = (OBJECT_CALLBACK){NULL, front_update_preview_camera, NULL};
    camera_object->motion.coords[0] = 0;
    camera_object->motion.coords[1] = 0;
    camera_object->motion.coords[2] = 0;
    camera_state.active = &camera_object->motion;
    for (slot = 0; slot < 2; ++slot)
    {
        FRONT_PREVIEW_SLOT *preview = &front_preview.slots[slot];
        model_idx = preview->model_idx;
        if (model_idx < 0)
            continue;
        ship_idx = preview->ship_idx;
        preview_model = front_create_model_object(model_idx, 0, 0, 0, 0);
        preview_model->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
        preview_model->draw_prims = (OBJECT_CALLBACK){front_draw_preview_model, NULL, NULL};
        matrix_set_identity(&preview_model->rot);
        ship = front_preview_ship(ship_idx);
        XASSERT((uint32)model_idx < FRONT_MODEL_CAPACITY);
        bounds = &front_preview.bounds[model_idx];
        preview_model->motion.coords[0] = ship->pos.coords[0] + bounds->center.vx;
        preview_model->motion.coords[1] = ship->pos.coords[1] + bounds->center.vy;
        preview_depth = bounds->radius;
        preview_depth = (sint32)((preview_depth << 1) + preview_depth) >> 1;
        ship->pos.z = preview_depth;
        center_z = bounds->center.vz;
        active_camera = object_pool.player;
        preview_model->motion.angles[OBJECT_YAW] = 2300;
        preview_model->motion.angles[OBJECT_PITCH] = 4000;
        preview_model->motion.coords[2] = preview_depth + center_z;
        accel_component = active_camera->rot.m[2][0];
        accel_component = (accel_component << 2) + accel_component;
        accel_component -= accel_component << 4;
        preview_model->motion.acceleration.vx = (sint32)accel_component >> 12;
        accel_component = active_camera->rot.m[2][1];
        accel_component = (accel_component << 2) + accel_component;
        accel_component -= accel_component << 4;
        preview_model->motion.acceleration.vy = (sint32)accel_component >> 12;
        accel_component = active_camera->rot.m[2][2];
        preview_model->update = (OBJECT_CALLBACK){NULL, front_rotate_preview_model, NULL};
        accel_component = (accel_component << 2) + accel_component;
        accel_component -= accel_component << 4;
        preview_model->motion.acceleration.vz = (sint32)accel_component >> 12;
        preview_model->render.scale_shift = bounds->scale_shift;
        preview_model->action.preview.model_offset = 0;
        preview_model->action.preview.rot = 0;
        preview_model->action.preview.slot = slot;
        preview_model->normalization_ticks = 360;
        preview->object = preview_model;
    }
    return 0;
}

static uint32 front_start_model_preview(void)
{
    FUNCTION_MARKER(0x80090124, "FRONT.OVL");
    return front_init_model_preview();
}

void front_draw_preview_model(GAME_OBJECT *object)
{
    MODEL_RECORD *model;
    uint32 proj_x;
    uint32 proj_y;
    uint32 model_idx;
    FUNCTION_MARKER(0x80090144, "FRONT.OVL");
    proj_x = front_preview.slots[object->action.preview.slot].scr_x;
    proj_y = front_preview.slots[object->action.preview.slot].scr_y;
    video_view.geom_x = proj_x;
    video_view.geom_y = proj_y;
    system_set_proj_offset((sint32)proj_x, (sint32)proj_y);
    system_set_proj_distance((sint32)front_proj_distance);
    model_idx = object->model_idx;
    model_idx += object->action.preview.model_offset;
    XASSERT(model_idx < MODEL_CAPACITY);
    model = &model_table.recs[model_idx];
    object->mesh = &model->mesh;
    object->imported = 0;
    if (!model->mesh.vertices)
    {
        model_idx = object->model_idx;
        object->action.preview.model_offset = 0;
        XASSERT(model_idx < MODEL_CAPACITY);
        model = &model_table.recs[model_idx];
        object->mesh = &model->mesh;
    }
    object_draw_prims(object);
    proj_x = video_view.center_x;
    proj_y = video_view.center_y;
    video_view.geom_x = proj_x;
    video_view.geom_y = proj_y;
    system_set_proj_offset((sint32)proj_x, (sint32)proj_y);
    system_set_proj_distance(video_view.proj);
}

uint32 front_update_preview_camera(GAME_OBJECT *object)
{
    GAME_OBJECT *camera;
    uint32 scaled_x;
    uint32 scaled_y;
    uint32 scaled_z;
    uint32 vertical_scale;
    uint32 accel_component;
    FUNCTION_MARKER(0x8008FC10, "FRONT.OVL");
    camera = object_pool.player;
    camera_state.mode = 3;
    matrix_copy_rot(&camera_state.view, &camera->rot);
    if (video_view.width == 512)
    {
        camera_state.view.m[0][0] = (sint16)((uint32)(camera_state.view.m[0][0] * 8 / 5));
        camera_state.view.m[0][1] = (sint16)((uint32)(camera_state.view.m[0][1] * 8 / 5));
        camera_state.view.m[0][2] = (sint16)((uint32)(camera_state.view.m[0][2] * 8 / 5));
    }
    vertical_scale = front_preview.vertical_scale;
    if ((sint32)vertical_scale < 8)
    {
        scaled_x = camera_state.view.m[1][0] * vertical_scale;
        if ((sint32)scaled_x < 0)
            scaled_x += 7;
        scaled_y = camera_state.view.m[1][1] * vertical_scale;
        camera_state.view.m[1][0] = (sint16)((sint32)scaled_x >> 3);
        if ((sint32)scaled_y < 0)
            scaled_y += 7;
        scaled_z = camera_state.view.m[1][2] * vertical_scale;
        camera_state.view.m[1][1] = (sint16)((sint32)scaled_y >> 3);
        if ((sint32)scaled_z < 0)
            scaled_z += 7;
        camera_state.view.m[1][2] = (sint16)((sint32)scaled_z >> 3);
    }
    camera = object_pool.player;
    accel_component = camera->rot.m[2][0];
    accel_component = (accel_component << 2) + accel_component;
    accel_component -= accel_component << 4;
    object->motion.acceleration.vx = (sint32)accel_component >> 12;
    accel_component = camera->rot.m[2][1];
    accel_component = (accel_component << 2) + accel_component;
    accel_component -= accel_component << 4;
    object->motion.acceleration.vy = (sint32)accel_component >> 12;
    accel_component = camera->rot.m[2][2];
    camera_state.active = &object->motion;
    accel_component = (accel_component << 2) + accel_component;
    accel_component -= accel_component << 4;
    accel_component = (sint32)accel_component >> 12;
    object->motion.acceleration.vz = accel_component;
    return accel_component;
}

void front_reset_viewer_controls(void)
{
    uint32 trail_idx;
    FUNCTION_MARKER(0x800ADD28, "FRONT.OVL");
    front_preview.control_speed = 0;
    for (trail_idx = 0; trail_idx < 5; ++trail_idx)
    {
        front_preview.control_angles[trail_idx] = front_preview.control_phase;
    }
}

static void front_dispatch_view_command(const FRONT_VIEW_COMMAND *command, const char *const *arguments, uint32 command_idx, sint32 arg_count)
{
    if (command->no_arguments)
        command->no_arguments();
    else if (command->arguments_only)
        command->arguments_only(arguments, command_idx);
    else if (command->arguments_count)
        command->arguments_count(arguments, command_idx, arg_count);
    else
        abort();
}

static uint32 front_parse_view_cfg(const char *src, uint32 file_size)
{
    const char *end;
    uint32 parser_reservation;
    char line[CONFIG_LINE_SIZE];
    const char *arguments[20];
    const FRONT_VIEW_COMMAND *handler;
    sint32 arg_count;
    sint32 command_idx;
    char detail[128];
    FUNCTION_MARKER(0x8008FA94, "FRONT.OVL");
    end = src + file_size;
    parser_reservation = heap_alloc_back(3000);
    if (!parser_reservation)
        diagnostic_report(900, 0x800868FC, (intptr)0x8008690C);
    do
    {
        src = cfg_read_line(src, end, line);
        front_replace_text_byte(line, 9, ' ');
        if (*line != ';')
        {
            arg_count = cfg_split_arguments(line, arguments, 20);
            if (arg_count > 0)
            {
                command_idx = string_table_find(arguments[0], front_view_keywords);
                if (command_idx == -1)
                {
                    strcpy(detail, "ERROR PARSING : ");
                    strcat(detail, front_preview.cfg_path);
                    diagnostic_report(1000, (intptr)detail, (intptr)arguments[0]);
                }
                else
                {
                    handler = &front_view_commands[(uint32)command_idx];
                    front_dispatch_view_command(handler, arguments, 0, arg_count);
                }
            }
        }
    } while (src < end);
    heap_free(parser_reservation);
    return 1;
}

static uint32 front_load_preview_models(uint32 slot)
{
    uint32 model_idx;
    uint32 first_model;
    uint32 ship_idx, mesh_idx;
    FUNCTION_MARKER(0x80091864, "FRONT.OVL");
    front_preview.slots[1].model_idx = 0xFFFFFFFF;
    front_preview.slots[0].model_idx = 0xFFFFFFFF;
    front_reset_tex_regions();
    front_allocate_model_tables();
    for (model_idx = 0; model_idx < FRONT_MODEL_CAPACITY; ++model_idx)
    {
        MODEL_RECORD *model = &model_table.recs[model_idx];
        model->mesh = (MODEL_GEOMETRY){0};
        model->imported = 0;
    }
    first_model = front_load_slot_bundle(slot);
    ship_idx = front_preview.slots[0].ship_idx;
    front_preview.first_model = first_model;
    mesh_idx = front_ship_rule(ship_idx)->model_offset;
    XASSERT(mesh_idx < MODEL_CAPACITY);
    model_discard_arrays(&front_preview.preview_mesh);
    front_preview.preview_mesh = mesh_import_prims(&model_table.recs[mesh_idx]);
    return 0;
}

static void front_load_preview_cfg(void)
{
    uint32 reuse_cfg;
    uint32 file_size;
    uint32 bytes_read;
    uint32 file_reservation;
    char *file_data;
    FRONT_SHIP *ship;
    uint32 ship_count;
    uint32 ship_idx, model_idx;
    uint32 required_chapter;
    FRONT_MODEL_BOUNDS *bounds;
    FRONT_MODEL_BOUNDS *model_bounds;
    uint32 depth_product, scale_numerator;
    uint32 extent_divisor, ship_len;
    uint32 proj_depth;
    uint32 target_scale;
    uint32 scale_delta;
    uint32 scale_step;
    uint32 spin_step;
    uint32 step_mag;
    sint32 checkpoint_chapter;
    FUNCTION_MARKER(0x80090C2C, "FRONT.OVL");
    reuse_cfg = front_preview.reuse_cfg;
    front_proj_distance = 250;
    video_view.width = 320;
    front_preview.vertical_scale = 8;
    front_preview.slots[0].scale_x = 20;
    front_preview.slots[0].scale_y = 265;
    front_preview.slots[1].scale_x = 460;
    front_preview.slots[1].scale_y = 390;
    front_preview.ship_dir = 0;
    front_preview.reuse_cfg = (uint8)0;
    if (reuse_cfg != 1)
    {
        front_preview.loaded_ship = 0;
        front_preview.sel_ship = 0;
        front_preview.decoding = 0;
        file_size = disc_file_size(front_preview.cfg_path);
        if (!file_size)
        {
            diagnostic_report(666, 0x8008693C, (intptr)0x8008690C);
            return;
        }
        file_reservation = heap_alloc_back(file_size);
        if (!file_reservation)
        {
            diagnostic_report(666, 0x80086954, (intptr)0x8008690C);
            return;
        }
        file_data = malloc(file_size);
        if (!file_data)
            abort();
        bytes_read = res_load_into(front_preview.cfg_path, file_data, file_size);
        if (bytes_read != file_size)
        {
            free(file_data);
            diagnostic_report(666, 0x80086980, (intptr)0x8008690C);
            return;
        }
        front_preview.ship_count = 0;
        front_parse_view_cfg(file_data, bytes_read);
        ship_count = front_preview.ship_count;
        front_preview.ship_reservation = heap_alloc_back(ship_count * 1148);
        if (!front_preview.ship_reservation)
        {
            free(file_data);
            diagnostic_report(666, 0x800869A4, (intptr)0x8008690C);
            return;
        }
        for (ship_idx = 0; ship_idx < ship_count; ++ship_idx)
        {
            front_preview.ships[ship_idx] = (FRONT_SHIP){0};
            front_preview.ships[ship_idx].len = 1;
        }
        front_preview.ship_count = 0;
        front_preview.write_idx = 0;
        front_preview.decoding = 1;
        front_parse_view_cfg(file_data, bytes_read);
        front_preview.decoding = 0;
        free(file_data);
        heap_free(file_reservation);
        ship_idx = front_preview.sel_ship;
        checkpoint_chapter = (sint16)campaign_progress.checkpoint.chapter;
        if (front_ship_rule(ship_idx)->chapter >= checkpoint_chapter)
        {
            for (;;)
            {
                ship_idx = front_preview.sel_ship;
                const FRONT_SHIP_RULE *rule = front_ship_rule(ship_idx);
                required_chapter = rule->chapter;
                if ((sint32)required_chapter == checkpoint_chapter && rule->mission < (sint16)campaign_progress.checkpoint.mission)
                    break;
                if (!required_chapter && !rule->mission)
                    break;
                if ((sint32)required_chapter == checkpoint_chapter && rule->mission == (sint16)campaign_progress.checkpoint.mission && !rule->after_mission)
                    break;
                if (cheat_enabled[1] == 1)
                    break;
                ship_idx = front_preview.sel_ship + 1;
                front_preview.sel_ship = ship_idx;
                required_chapter = front_ship_rule(ship_idx)->chapter;
                if ((sint32)required_chapter < (sint16)campaign_progress.checkpoint.chapter)
                    break;
            }
        }
        ship_idx = front_preview.sel_ship;
        front_preview.loaded_ship = ship_idx;
        front_preview.slots[0].ship_idx = ship_idx;
        front_load_preview_models(0);
        front_preview.slots[0].model_idx = 0;
        front_start_model_preview();
        front_preview.slots[0].scale = 4096;
        front_preview.ship_dir = 1;
        front_preview.phase = 1;
        front_preview.light_fade = 11;
    }
    bounds = &front_preview.bounds[0];
    depth_product = bounds->depth;
    depth_product *= 250;
    extent_divisor = bounds->half_extent << 2;
    if (!extent_divisor || depth_product == 0x80000000 && extent_divisor == 0xFFFFFFFF)
        abort();
    proj_depth = (sint32)depth_product / (sint32)extent_divisor;
    ship = front_preview_ship(front_preview.slots[0].ship_idx);
    ship_len = ship->len;
    scale_numerator = proj_depth << 13;
    if (!ship_len || scale_numerator == 0x80000000 && ship_len == 0xFFFFFFFF)
        abort();
    target_scale = (sint32)scale_numerator / (sint32)ship_len;
    scale_delta = target_scale - front_preview.slots[0].scale;
    model_idx = front_preview.slots[0].model_idx;
    front_preview.slots[0].target_scale = target_scale;
    XASSERT(model_idx < FRONT_MODEL_CAPACITY);
    model_bounds = &front_preview.bounds[model_idx];
    scale_step = (uint32)((sint32)(((uint32)(((sint64)(sint32)scale_delta * (sint32)0x88888889) >> 32)) + scale_delta) >> 5) - (uint32)((sint32)scale_delta >> 31);
    front_preview.slots[0].scale_step = scale_step;
    spin_step = model_bounds->spin_step;
    front_preview.slots[0].height = 0;
    front_preview.slots[0].width = 0;
    front_preview.slots[1].model_idx = 0xFFFFFFFE;
    front_preview.slots[0].spin_step = spin_step;
    ship_len = ship->len;
    if (!ship_len || scale_numerator == 0x80000000 && ship_len == 0xFFFFFFFF)
        abort();
    target_scale = (sint32)scale_numerator / (sint32)ship_len;
    front_preview.slots[1].scale_step = scale_step;
    front_preview.slots[1].target_scale = target_scale;
    spin_step = model_bounds->spin_step;
    step_mag = (sint32)scale_step < 0 ? 0 - scale_step : scale_step;
    front_preview.slots[1].height = 0;
    front_preview.slots[1].width = 0;
    front_preview.slots[1].spin_step = spin_step;
    if ((sint32)step_mag > 0)
        sound_play_sample(8);
    front_flow.accept_enabled = (uint16)0;
}

uint32 front_init_ship_view(void)
{
    uint32 label_idx;
    static const char *const detail_labels[8] = {"Length -", "Cruise Speed -", "Shields -", "Afterburner -", "Hull -", "Acceleration -", "Sensor -", "Turn Rate -"};
    static const char *const comparison_labels[7] = {"Length -", "Shields -", "Hull -", "Sensor -", "Speed -", "Grids -", "Bays -"};
    const char *label;
    uint32 width;
    uint32 x;
    uint32 y;
    uint32 label_id;
    uint32 right_column_width;
    FUNCTION_MARKER(0x80090338, "FRONT.OVL");
    front_configure_layer(0, 0xFFFFFFFF, 169);
    front_reset_viewer_controls();
    label = detail_labels[0];
    front_font.bank = 83;
    width = front_text_width(label);
    front_preview.detail_width[0] = width;
    for (label_idx = 1; label_idx < 4; ++label_idx)
    {
        label = detail_labels[label_idx * 2];
        width = front_text_width(label);
        if ((sint32)front_preview.detail_width[0] < (sint32)width)
            front_preview.detail_width[0] = width;
    }
    label = detail_labels[1];
    width = front_text_width(label);
    front_preview.detail_width[1] = width;
    for (label_idx = 1; label_idx < 4; ++label_idx)
    {
        label = detail_labels[label_idx * 2 + 1];
        width = front_text_width(label);
        if ((sint32)front_preview.detail_width[1] < (sint32)width)
            front_preview.detail_width[1] = width;
    }
    front_allocate_cached_text(300, 30);
    y = SHIP_DETAILS_Y;
    x = SHIP_DETAILS_X;
    y += (uint32)SHIP_LABEL_SPACING * 4;
    for (label_idx = 0; label_idx < 8; ++label_idx)
    {
        if (label_idx && !(label_idx & 1))
            y += SHIP_LABEL_SPACING;
        label = detail_labels[label_idx];
        label_id = front_create_cached_text(label, x + (label_idx & 1) * 170, y, 0x808080);
        front_preview.detail_labels[label_idx] = label_id;
    }
    y = 105;
    for (label_idx = 0; label_idx < 7; ++label_idx)
    {
        if (label_idx)
            y += SHIP_LABEL_SPACING;
        label = comparison_labels[label_idx];
        width = front_text_width(label);
        if (!label_idx || (sint32)front_preview.comparison_width < (sint32)width)
            front_preview.comparison_width = width;
        label_id = front_create_cached_text(label, 195, y, 0x808080);
        front_preview.comparison_labels[0][label_idx] = label_id;
    }
    y = 256;
    for (label_idx = 0; label_idx < 7; ++label_idx)
    {
        if (label_idx)
            y += SHIP_LABEL_SPACING;
        label = comparison_labels[label_idx];
        label_id = front_create_cached_text(label, 265, y, 0x808080);
        front_preview.comparison_labels[1][label_idx] = label_id;
    }
    front_flow.accept_enabled = (uint16)0;
    front_configure_background_light(0, 446, 262, 0x403020, 9);
    front_configure_background_light(1, 40, 40, 0x105010, 9);
    front_configure_background_light(2, 600, 440, 0x501010, 9);
    front_preview.cfg_path = "SHIPS.VUE";
    front_render.background.lights[1].falloff = -1;
    front_render.background.lights[2].falloff = -1;
    front_load_preview_cfg();
    front_preview.light_fade = 11;
    front_preview.reuse_cfg = (uint8)1;
#ifndef CW_EXTRACTED_XA
    while (!CdRead2(456))
    {
    }
#endif
    front_preview.detail_width[0] += 4;
    right_column_width = front_preview.detail_width[1];
    front_preview.comparison_width += 4;
    right_column_width += 4;
    front_preview.detail_width[1] = right_column_width;
    return right_column_width;
}

uint32 front_select_preview_cfg(void)
{
    FUNCTION_MARKER(0x80090BD0, "FRONT.OVL");
    front_preview.cfg_path = "SELECT.VUE";
    front_load_preview_cfg();
    front_preview.reuse_cfg = (uint8)1;
    return 1;
}

uint32 front_allocate_model_tables(void)
{
    uint32 model_reservation;
    uint32 bounds_reservation;
    uint32 model_idx;
    FUNCTION_MARKER(0x800911EC, "FRONT.OVL");
    model_reservation = heap_alloc_back(MODEL_TABLE_HEAP_BYTES);
    if (model_reservation == 0)
        abort();
    model_discard_table_arrays();
    model_table.heap_reservation = model_reservation;
    bounds_reservation = heap_alloc_back(2688);
    if (bounds_reservation == 0)
        abort();
    front_preview.bounds_reservation = bounds_reservation;
    for (model_idx = 0; model_idx < FRONT_MODEL_CAPACITY; ++model_idx)
    {
        MODEL_RECORD *model = &model_table.recs[model_idx];
        model->mesh = (MODEL_GEOMETRY){0};
        model->imported = 0;
        model->col = NULL;
    }
    front_preview.model_count = 0;
    return 0;
}

uint32 front_relocate_tmd_tex(MODEL_GEOMETRY *model, const TEX_INFO *info, uint32 tex_idx)
{
    uint32 format;
    uint32 u_offset;
    uint32 v_offset;
    uint32 clut;
    uint32 page;
    uint32 opcode;
    uint32 prim_idx;
    sint32 prim_count;
    FUNCTION_MARKER(0x800912F0, "FRONT.OVL");
    format = info->mode & 3;
    u_offset = ((uint32)(uint16)info->img_rect.x & 63) << (2 - format & 31);
    v_offset = (uint16)info->img_rect.y & 255;
    clut = ((uint32)info->clut.y << 6) + (info->clut.x >> 4);
    page = info->img_rect.x >> 6;
    page += (uint32)(info->img_rect.y >> 8) << 4;
    page += format << 7;
    page += video_tex_blend << 5;
    prim_count = model->prim_count;
    for (prim_idx = 0; (sint32)prim_idx < prim_count; ++prim_idx)
    {
        TMD_PRIMITIVE *prim = &model->prims[prim_idx];
        opcode = prim->code & 0xFC;
        if ((opcode == 0x24 || opcode == 0x34 || opcode == 0x2C || opcode == 0x3C) && (sint16)prim->tex[1].attribute == ((sint16)(tex_idx | 0x8000)))
        {
            uint32 corners = (opcode & 8) ? 4 : 3;
            prim->tex[0].attribute = (uint16)clut;
            prim->tex[1].attribute = (uint16)page;
            for (uint32 corner = 0; corner < corners; ++corner)
            {
                UV *uv = &prim->tex[corner].uv;
                uv->u = (uint8)(uv->u + u_offset);
                uv->v = (uint8)(uv->v + v_offset);
            }
        }
    }
    return 1;
}

void front_apply_object_rot(GAME_OBJECT *object)
{
    const OBJECT_MOTION *motion;
    MATRIX yaw_matrix, pitch_matrix, roll_matrix;
    MATRIX yaw_pitch_matrix;
    MATRIX *matrix;
    uint32 yaw, pitch, roll;
    FUNCTION_MARKER(0x80092488, "FRONT.OVL");
    motion = &object->motion;
    yaw = motion->angles[OBJECT_YAW];
    matrix = &object->rot;
    if (yaw)
    {
        if (motion->angles[OBJECT_PITCH])
        {
            if (motion->angles[OBJECT_ROLL])
            {
                matrix_rotate_y(&yaw_matrix, matrix, 0 - yaw);
                matrix_rotate_x(&yaw_pitch_matrix, &yaw_matrix, motion->angles[OBJECT_PITCH]);
                matrix_rotate_z(matrix, &yaw_pitch_matrix, 0 - motion->angles[OBJECT_ROLL]);
            }
            else
            {
                matrix_rotate_y(&yaw_matrix, matrix, 0 - yaw);
                matrix_rotate_x(matrix, &yaw_matrix, motion->angles[OBJECT_PITCH]);
            }
        }
        else
        {
            if (motion->angles[OBJECT_ROLL])
            {
                matrix_rotate_y(&yaw_matrix, matrix, 0 - yaw);
                matrix_rotate_z(matrix, &yaw_matrix, 0 - motion->angles[OBJECT_ROLL]);
            }
            else
            {
                matrix_rotate_y(&yaw_matrix, matrix, 0 - yaw);
                matrix_copy_rot(&object->rot, &yaw_matrix);
            }
        }
    }
    else
    {
        pitch = motion->angles[OBJECT_PITCH];
        if (pitch)
        {
            if (motion->angles[OBJECT_ROLL])
            {
                matrix_rotate_x(&pitch_matrix, matrix, pitch);
                matrix_rotate_z(matrix, &pitch_matrix, 0 - motion->angles[OBJECT_ROLL]);
            }
            else
            {
                matrix_rotate_x(&pitch_matrix, matrix, pitch);
                matrix_copy_rot(&object->rot, &pitch_matrix);
            }
        }
        else
        {
            roll = motion->angles[OBJECT_ROLL];
            if (roll)
            {
                matrix_rotate_z(&roll_matrix, matrix, 0 - roll);
                matrix_copy_rot(&object->rot, &roll_matrix);
            }
        }
    }
}

static uint32 front_update_viewer_objects(void)
{
    GAME_OBJECT *object;
    uint32 update_ticks, normalization_ticks, angles_changed;
    OBJECT_CALLBACK callback;
    uint32 rotated;
    uint32 slot;
    FRONT_MODEL_BOUNDS *bounds;
    uint32 ship_idx;
    FRONT_SHIP *ship;
    sint32 model_idx;
    FUNCTION_MARKER(0x80092610, "FRONT.OVL");
    object = object_pool.active_head;
    while (object)
    {
        update_ticks = object->update_ticks - 1;
        object->update_ticks = (uint8)update_ticks;
        if (!(update_ticks & 255))
        {
            rotated = 0;
            callback = object->update;
            object_invoke(callback, object);
            object->update_ticks = object->update_interval;
            if (object->render.flags & 0x100000)
            {
                if (object->motion.angles[OBJECT_YAW] || object->motion.angles[OBJECT_PITCH] || object->motion.angles[OBJECT_ROLL])
                {
                    front_apply_object_rot(object);
                    rotated = 1;
                    object->motion.angles[OBJECT_ROLL] = 0;
                    object->motion.angles[OBJECT_PITCH] = 0;
                    object->motion.angles[OBJECT_YAW] = 0;
                }
                normalization_ticks = object->normalization_ticks - 1;
                object->normalization_ticks = (uint16)normalization_ticks;
                if ((sint16)normalization_ticks <= 0 && rotated == 1)
                {
                    matrix_normalize(&object->rot, 1);
                    object->normalization_ticks = (uint16)random_between(30, 40);
                }
            }
            else
            {
                angles_changed = object->motion.angles[OBJECT_YAW] != object->motion.prev_angles[OBJECT_YAW];
                if (!angles_changed)
                {
                    angles_changed = object->motion.angles[OBJECT_PITCH] != object->motion.prev_angles[OBJECT_PITCH];
                }
                if (!angles_changed)
                {
                    angles_changed = object->motion.angles[OBJECT_ROLL] != object->motion.prev_angles[OBJECT_ROLL];
                }
                if (angles_changed)
                {
                    matrix_set_identity(&object->rot);
                    front_apply_object_rot(object);
                }
            }
        }
        object = object->next;
    }
    for (slot = 0; slot < 2; ++slot)
    {
        FRONT_PREVIEW_SLOT *preview = &front_preview.slots[slot];
        model_idx = preview->model_idx;
        if (model_idx < 0)
            continue;
        XASSERT((uint32)model_idx < FRONT_MODEL_CAPACITY);
        GAME_OBJECT *model = preview->object;
        bounds = &front_preview.bounds[model_idx];
        ship_idx = preview->ship_idx;
        ApplyMatrix(&model->rot, &bounds->center, &bounds->t_center);
        ship = front_preview_ship(ship_idx);
        bounds = &front_preview.bounds[model_idx];
        model->motion.coords[0] = ship->pos.coords[0] + bounds->t_center.vx;
        model->motion.coords[1] = ship->pos.coords[1] + bounds->t_center.vy;
        model->motion.coords[2] = ship->pos.coords[2] + bounds->t_center.vz;
    }
    return object_flush_removed();
}

uint32 front_draw_viewer_objects(void)
{
    GAME_OBJECT *object;
    uint32 *active_ot;
    uint32 yaw;
    uint32 pitch;
    uint32 roll;
    FUNCTION_MARKER(0x80092878, "FRONT.OVL");
    object = object_pool.active_head;
    active_ot = hd_active() ? NULL : front_render.active->ot;
    render_state.ot_base = active_ot;
    render_state.ot_count = FRONT_BUCKETS;
    render_state.list = &front_render.active->list;
    while (object)
    {
        object_invoke(object->draw, object);
        yaw = object->motion.angles[OBJECT_YAW];
        pitch = object->motion.angles[OBJECT_PITCH];
        roll = object->motion.angles[OBJECT_ROLL];
        object->motion.prev_angles[OBJECT_YAW] = yaw;
        object->motion.prev_angles[OBJECT_PITCH] = pitch;
        object->motion.prev_angles[OBJECT_ROLL] = roll;
        object = object->next;
    }
    return front_render.active->list.used;
}

static uint32 front_draw_sel_mesh(void)
{
    MATRIX matrix = {0};
    uint32 model_idx;
    FRONT_MODEL_BOUNDS *bounds;
    uint32 *ot;
    uint32 center_x;
    uint32 center_y;
    uint32 center_z;
    uint32 depth_offset;
    FUNCTION_MARKER(0x80092928, "FRONT.OVL");
    if (!front_preview.mesh_color.r)
        return 0;
    model_idx = front_preview.slots[0].model_idx;
    video_view.geom_x = 300;
    video_view.geom_y = 285;
    system_set_proj_offset(300, 285);
    system_set_proj_distance((sint32)front_proj_distance);
    XASSERT(model_idx < FRONT_MODEL_CAPACITY);
    bounds = &front_preview.bounds[model_idx];
    matrix.t[0] = ((uint32)bounds->t_center.vx);
    ot = hd_active() ? NULL : front_render.active->ot;
    matrix.t[1] = ((uint32)bounds->t_center.vy);
    depth_offset = front_preview.mesh_depth_offset;
    center_z = bounds->t_center.vz;
    render_state.ot_base = ot;
    render_state.ot_count = FRONT_BUCKETS;
    render_state.list = &front_render.active->list;
    matrix.t[2] = depth_offset + center_z;
    SetTransMatrix(&matrix);
    mesh_render_wire(&front_preview.preview_mesh, front_preview.mesh_color.rgbc);
    center_x = video_view.center_x;
    center_y = video_view.center_y;
    video_view.geom_x = center_x;
    video_view.geom_y = center_y;
    system_set_proj_offset((sint32)center_x, (sint32)center_y);
    system_set_proj_distance(video_view.proj);
    return front_render.active->list.used;
}

static void front_draw_viewer_string(const char *text, uint32 x, uint32 y)
{
    front_draw_text_with_blend(text, x, y, 0x808080, 0);
}

static void front_draw_ship_specs(const FRONT_SHIP *ship, const uint32 *labels, uint32 x, uint32 y)
{
    static const char *formats[5] = {"%s meters", "%s su", "%s hu", "%s sru", "%s slu"};
    char detail[104];
    uint32 field_idx;
    const char *fields[5] = {ship->len_text, ship->shield, ship->hull, ship->sensor, ship->cruise_speed};
    for (field_idx = 0; field_idx < 5; ++field_idx)
    {
        if (field_idx)
            y += SHIP_LABEL_SPACING;
        front_draw_cached_text(labels[field_idx]);
        sprintf(detail, formats[field_idx], fields[field_idx]);
        front_draw_text_with_blend(detail, x + front_preview.comparison_width, y, 0x808080, 0);
    }
    if (ship->weapons_grids[0])
    {
        y += SHIP_LABEL_SPACING;
        front_draw_cached_text(labels[5]);
        front_draw_viewer_string(ship->weapons_grids, x + front_preview.comparison_width, y);
    }
    if (ship->weapons_bays[0])
    {
        y += SHIP_LABEL_SPACING;
        front_draw_cached_text(labels[6]);
        front_draw_viewer_string(ship->weapons_bays, x + front_preview.comparison_width, y);
    }
}

static void front_draw_ship_statistics(void)
{
    uint32 ship_idx;
    const FRONT_SHIP *ship;
    uint32 y;
    FUNCTION_MARKER(0x80092A8C, "FRONT.OVL");
    if ((sint32)front_preview.vertical_scale < 8 && !front_preview.reuse_cfg)
        return;
    ship_idx = front_preview.sel_ship;
    front_font.bank = 83;
    ship = front_preview_ship(ship_idx);
    front_draw_viewer_string(ship->name, 24, 290);
    if ((front_preview.phase == 0 || front_preview.phase - 5 < 2) && (sint32)front_preview.slots[0].model_idx >= 0)
    {
        front_draw_viewer_string(ship->allegiance, 24, (uint32)(290 + SHIP_LABEL_SPACING));
        front_draw_ship_specs(ship, front_preview.comparison_labels[0], 195, 105);
    }
    else
    {
        if (front_preview.phase == 0 || front_preview.phase - 5 < 2)
        {
            y = 290 + SHIP_LABEL_SPACING;
            front_draw_text_with_blend("No Data Available", 24, y, 0x808080, 0);
        }
    }
    ship = front_preview_ship(front_preview.sel_ship + 1);
    front_draw_viewer_string(ship->name, 464, 192);
    if ((front_preview.phase == 0 || front_preview.phase - 5 < 2) && (sint32)front_preview.slots[1].model_idx >= 0)
    {
        front_draw_viewer_string(ship->allegiance, 464, (uint32)(192 + SHIP_LABEL_SPACING));
        front_draw_ship_specs(ship, front_preview.comparison_labels[1], 265, 256);
    }
    else
    {
        if (front_preview.phase == 0 || front_preview.phase - 5 < 2)
        {
            y = 192 + SHIP_LABEL_SPACING;
            front_draw_text_with_blend("No Data Available", 464, y, 0x808080, 0);
        }
    }
}

static void front_draw_ship_details(void)
{
    static const char *formats[8] = {"%s meters", "%s slu", "%s su", "%s slu", "%s hu", "%s slups", "%s sru", "%s dps"};
    char detail[104];
    uint32 x;
    uint32 y;
    uint32 ship_idx;
    const FRONT_SHIP *ship;
    uint32 field_idx, weapon_idx;
    uint32 val_x;
    FUNCTION_MARKER(0x800931C0, "FRONT.OVL");
    if ((sint32)front_preview.vertical_scale < 8 && !front_preview.reuse_cfg)
        return;
    y = SHIP_DETAILS_Y;
    ship_idx = front_preview.sel_ship;
    x = SHIP_DETAILS_X;
    front_font.bank = 83;
    ship = front_preview_ship(ship_idx);
    front_draw_viewer_string(ship->role, x, y);
    if (front_preview.phase != 0 && front_preview.phase - 5 >= 2)
        return;
    y += SHIP_LABEL_SPACING;
    front_draw_viewer_string(ship->name, x, y);
    y += SHIP_LABEL_SPACING;
    front_draw_viewer_string(ship->allegiance, x, y);
    y += SHIP_LABEL_SPACING << 1;
    const char *fields[8] = {ship->len_text, ship->cruise_speed, ship->shield, ship->drive_speed, ship->hull, ship->acceleration, ship->sensor, ship->turn_rate};
    for (field_idx = 0; field_idx < 8; ++field_idx)
    {
        if (field_idx && !(field_idx & 1))
            y += SHIP_LABEL_SPACING;
        front_draw_cached_text(front_preview.detail_labels[field_idx]);
        sprintf(detail, formats[field_idx], fields[field_idx]);
        if (field_idx & 1)
            val_x = x + front_preview.detail_width[1] + 170;
        else
            val_x = x + front_preview.detail_width[0];
        front_draw_text_with_blend(detail, val_x, y, 0x808080, 0);
    }
    y += SHIP_LABEL_SPACING << 1;
    front_draw_text_with_blend("Weapons -", x, y, 0x808080, 0);
    for (weapon_idx = 0; weapon_idx < 6; ++weapon_idx)
    {
        y += SHIP_LABEL_SPACING;
        front_draw_viewer_string(ship->primary[weapon_idx], x + 42, y);
        front_draw_viewer_string(ship->secondary[weapon_idx], x + 170, y);
    }
}

static void front_update_ship_view(void)
{
    uint32 model_idx;
    uint32 ship_idx;
    FRONT_MODEL_BOUNDS *bounds;
    FRONT_SHIP *ship;
    uint32 transition_ticks;
    uint32 mesh_channel, voice_id, panel_height;
    uint32 slide_x, slide_y;
    uint32 voice_idx;
    sint32 radius;
    sint32 half_radius;
    FUNCTION_MARKER(0x80094038, "FRONT.OVL");
    model_idx = front_preview.slots[0].model_idx;
    ship_idx = front_preview.slots[0].ship_idx;
    if (front_preview.phase == 1)
    {
        front_preview.slots[0].scr_x = 300;
        front_preview.slots[0].scr_y = 285;
        front_preview.slots[0].width = 360;
        XASSERT(model_idx < FRONT_MODEL_CAPACITY);
        bounds = &front_preview.bounds[model_idx];
        radius = bounds->radius;
        ship = front_preview_ship(ship_idx);
        ship->pos.coords[2] -= (uint32)(sint32)(sint16)(radius / 30);
        radius = bounds->radius;
        front_preview.mesh_color.r = (uint8)0;
        front_preview.mesh_color.g = (uint8)0;
        front_preview.mesh_color.b = (uint8)0;
        half_radius = bounds->radius >> 1;
        front_preview.mesh_depth_offset = radius >> 1;
        if (ship->pos.z < half_radius)
        {
            front_preview.phase = 2;
            front_preview.transition_ticks = 15;
        }
    }
    else if (front_preview.phase == 2)
    {
        transition_ticks = front_preview.transition_ticks - 1;
        front_preview.transition_ticks = transition_ticks;
        if (!transition_ticks)
        {
            front_preview.transition_ticks = 15;
            front_preview.phase = 3;
            front_preview.mesh_color.r = (uint8)255;
            front_preview.mesh_color.g = (uint8)255;
            front_preview.mesh_color.b = (uint8)255;
        }
    }
    else if (front_preview.phase == 3)
    {
        transition_ticks = front_preview.transition_ticks;
        slide_x = (sint32)(transition_ticks * 200) / 15;
        front_preview.slots[0].scr_x = slide_x + 100;
        front_preview.slots[0].width = slide_x + 160;
        slide_y = (sint32)(transition_ticks * 100) / 15;
        front_preview.slots[0].scr_y = slide_y + 185;
        XASSERT(model_idx < FRONT_MODEL_CAPACITY);
        bounds = &front_preview.bounds[model_idx];
        radius = bounds->radius;
        ship = front_preview_ship(ship_idx);
        ship->pos.coords[2] += (uint32)(sint32)(sint16)(radius / 30);
        mesh_channel = front_preview.mesh_color.r;
        front_preview.mesh_depth_offset = bounds->radius >> 1;
        if (mesh_channel >= 32)
            front_preview.mesh_color.r = (uint8)(mesh_channel - 15);
        mesh_channel = front_preview.mesh_color.g;
        if (mesh_channel >= 131)
            front_preview.mesh_color.g = (uint8)(mesh_channel - 15);
        mesh_channel = front_preview.mesh_color.b;
        if (mesh_channel >= 167)
            front_preview.mesh_color.b = (uint8)(mesh_channel - 6);
        if (bounds->radius < ship->pos.z)
        {
            front_preview.phase = 0;
            for (voice_idx = 0; voice_idx < 2; ++voice_idx)
            {
                voice_id = front_ship_rule(ship_idx)->voice[voice_idx];
                stream_enqueue_voice(database_clip(voice_id), &audio_settings.voice, 0, "");
            }
            bounds = &front_preview.bounds[model_idx];
            ship = front_preview_ship(ship_idx);
            ship->pos.z = bounds->radius;
        }
        transition_ticks = front_preview.transition_ticks;
        if ((sint32)transition_ticks > 0)
            front_preview.transition_ticks = transition_ticks - 1;
        panel_height = front_preview.slots[0].height + 11;
        front_preview.slots[0].height = panel_height;
        if ((sint32)panel_height > 160)
            front_preview.slots[0].height = 160;
    }
    if ((sint16)front_flow.closing == 1 || front_preview.phase - 5 < 2)
    {
        panel_height = front_preview.slots[0].height - 12;
        front_preview.slots[0].height = panel_height;
        if ((sint32)panel_height < 0)
            front_preview.slots[0].height = 0;
    }
    if (front_preview.phase < 2 || front_preview.phase - 2 < 2 || front_preview.phase - 5 < 2)
    {
        front_update_viewer_objects();
        camera_dispatch();
        if ((sint32)front_preview.vertical_scale > 0)
        {
            front_draw_viewer_objects();
            if ((sint32)front_preview.vertical_scale > 0)
                front_draw_sel_mesh();
        }
    }
    front_font.bank = 83;
    front_draw_ship_details();
    front_draw_distance_scales();
    front_draw_viewer_backgrounds();
}

static void front_update_ship_comparison(void)
{
    uint32 ship_idx;
    uint32 panel_height, voice_id;
    uint32 voice_idx;
    FUNCTION_MARKER(0x8009456C, "FRONT.OVL");
    ship_idx = front_preview.slots[0].ship_idx;
    if (front_preview.phase == 1)
    {
        panel_height = front_preview.slots[0].height + 11;
        front_preview.slots[0].height = panel_height;
        if ((sint32)panel_height > 160)
            front_preview.slots[0].height = 160;
        panel_height = front_preview.slots[1].height + 11;
        front_preview.slots[1].height = panel_height;
        if ((sint32)panel_height > 160)
            front_preview.slots[1].height = 160;
        if (front_preview.slots[0].height == 160 && front_preview.slots[1].height == front_preview.slots[0].height)
        {
            front_preview.phase = 0;
            for (voice_idx = 0; voice_idx < 2; ++voice_idx)
            {
                voice_id = front_ship_rule(ship_idx)->voice[voice_idx];
                stream_enqueue_voice(database_clip(voice_id), &audio_settings.voice, 0, "");
            }
        }
    }
    if ((sint16)front_flow.closing == 1 || front_preview.phase - 5 < 2)
    {
        panel_height = front_preview.slots[0].height - 12;
        front_preview.slots[0].height = panel_height;
        if ((sint32)panel_height < 0)
            front_preview.slots[0].height = 0;
        panel_height = front_preview.slots[1].height - 12;
        front_preview.slots[1].height = panel_height;
        if ((sint32)panel_height < 0)
            front_preview.slots[1].height = 0;
    }
    if (front_preview.phase < 2 || front_preview.phase - 2 < 2 || front_preview.phase - 5 < 2)
    {
        front_update_viewer_objects();
        camera_dispatch();
        if ((sint32)front_preview.vertical_scale > 0)
            front_draw_viewer_objects();
    }
    front_font.bank = 83;
    front_draw_ship_statistics();
    front_draw_distance_scales();
    front_draw_viewer_backgrounds();
}

void front_free_preview_models(void)
{
    MODEL_RECORD *model;
    uint32 model_idx = 0;
    FUNCTION_MARKER(0x80095A70, "FRONT.OVL");
    if ((sint32)front_preview.model_count > 0)
    {
        do
        {
            XASSERT(model_idx < MODEL_CAPACITY);
            model = &model_table.recs[model_idx];
            model_free_tmd(&model->mesh);
            if (model->col)
                heap_free(model->col->reservation);
            ++model_idx;
        } while ((sint32)model_idx < (sint32)front_preview.model_count);
    }
    front_preview.model_count = 0;
    model_free_converted_mesh(&front_preview.preview_mesh);
    heap_free(model_table.heap_reservation);
    heap_free(front_preview.bounds_reservation);
}

static uint32 front_ship_is_available(uint32 slot)
{
    uint32 ship_idx = front_preview.sel_ship + slot;
    sint32 checkpoint_chapter = (sint16)campaign_progress.checkpoint.chapter;
    const FRONT_SHIP_RULE *rule = front_ship_rule(ship_idx);
    if (rule->chapter < checkpoint_chapter || rule->chapter == checkpoint_chapter && rule->mission < (sint16)campaign_progress.checkpoint.mission || !rule->chapter && !rule->mission || rule->chapter == checkpoint_chapter && rule->mission == (sint16)campaign_progress.checkpoint.mission && !rule->after_mission)
        return 1;
    if (cheat_enabled[1] != 1)
        return 0;
    return rule->chapter < 20;
}

static void front_select_ship_view(void)
{
    uint32 ship_idx;
    uint32 model_idx;
    GAME_OBJECT *object;
    FRONT_MODEL_BOUNDS *bounds;
    FRONT_SHIP *ship;
    uint32 depth_product, scale_numerator;
    uint32 extent_divisor, ship_len;
    uint32 proj_depth;
    uint32 target_scale;
    uint32 scale_delta;
    uint32 scale_step;
    uint32 first_model, model_offset, spin_step, panel_x, next_ship, vertical_scale;
    FUNCTION_MARKER(0x800947D4, "FRONT.OVL");
    if (front_preview.phase < 2 || front_preview.phase - 2 < 2)
    {
        if (frame_buttons.pressed & 0x8000)
        {
            front_preview.light_fade = 10;
            front_preview.phase = 5;
            stream_clear_queue();
        }
        else if (frame_buttons.pressed & 0x2000 || (sint32)front_preview.loaded_ship >= 13)
        {
            front_preview.light_fade = 10;
            front_preview.phase = 6;
            stream_clear_queue();
        }
    }
    if (front_preview.phase - 7 < 2)
    {
        if ((sint32)front_preview.detail_delay >= 10)
        {
            if (front_ship_is_available(0) && front_preview.detail_delay != 11)
            {
                SsSetSerialVol(0, 0, 0);
                front_free_preview_models();
                ship_idx = front_preview.sel_ship;
                front_preview.loaded_ship = ship_idx;
                front_preview.slots[0].ship_idx = ship_idx;
                front_load_preview_models(0);
                first_model = front_preview.first_model;
                front_preview.slots[1].model_idx = 0xFFFFFFFE;
                front_preview.slots[0].model_idx = first_model;
                front_init_model_preview();
                disc_wait_stream();
                frame_advance(1);
                frame_advance(1);
                ship_idx = front_preview.slots[0].ship_idx;
                object = front_preview.slots[0].object;
                model_idx = front_preview.slots[0].model_idx;
                model_offset = front_ship_rule(ship_idx)->model_offset;
                object->action.preview.model_offset = model_offset;
                XASSERT(model_idx < FRONT_MODEL_CAPACITY);
                bounds = &front_preview.bounds[model_idx];
                depth_product = bounds->depth * 250;
                extent_divisor = bounds->half_extent << 2;
                if (!extent_divisor || depth_product == 0x80000000 && extent_divisor == 0xFFFFFFFF)
                    abort();
                proj_depth = (sint32)depth_product / (sint32)extent_divisor;
                ship = front_preview_ship(ship_idx);
                ship_len = ship->len;
                scale_numerator = proj_depth << 13;
                if (!ship_len || scale_numerator == 0x80000000 && ship_len == 0xFFFFFFFF)
                    abort();
                target_scale = (sint32)scale_numerator / (sint32)ship_len;
                scale_delta = target_scale - front_preview.slots[0].scale;
                front_preview.slots[0].spin_step = 0;
                front_preview.slots[0].target_scale = target_scale;
                scale_step = (sint32)scale_delta / 60;
                front_preview.slots[0].scale_step = scale_step;
                if ((sint32)((sint32)scale_step < 0 ? 0 - scale_step : scale_step) > 0)
                    sound_play_sample(8);
                if ((sint16)front_flow.closing != 1)
                {
                    bounds = &front_preview.bounds[model_idx];
                    spin_step = bounds->spin_step;
                    front_preview.vertical_scale = 8;
                    front_preview.slots[0].spin_step = spin_step;
                }
                front_preview.light_fade = 9;
                front_render.background.lights[0].falloff = 9;
                panel_x = front_preview.slots[0].scr_x;
                front_preview.phase = 1;
                front_preview.mesh_color.b = (uint8)0;
                front_preview.mesh_color.g = (uint8)0;
                front_preview.mesh_color.r = (uint8)0;
                front_preview.ship_dir = 0;
                front_preview.slots[0].height = 0;
                front_render.background.lights[1].falloff = -1;
                front_render.background.lights[2].falloff = -1;
                front_preview.slots[0].width = panel_x + 60;
            }
            else
            {
                next_ship = front_preview.sel_ship + front_preview.ship_dir;
                front_preview.sel_ship = next_ship;
                if ((sint32)next_ship >= 13)
                    front_preview.sel_ship = 0;
                if ((sint32)front_preview.sel_ship < 0)
                    front_preview.sel_ship = 12;
            }
            front_preview.detail_delay = 0;
        }
        front_preview.detail_delay += 1;
    }
    else if ((sint16)front_flow.closing == 1 || front_preview.phase - 5 < 2)
    {
        vertical_scale = front_preview.vertical_scale - 1;
        front_preview.vertical_scale = vertical_scale;
        if (vertical_scale == 0xFFFFFFF6)
        {
            if (front_preview.phase == 5)
            {
                front_preview.phase = 7;
                front_preview.ship_dir = 0xFFFFFFFF;
            }
            if (front_preview.phase == 6)
            {
                front_preview.phase = 8;
                front_preview.ship_dir = 1;
            }
            front_preview.detail_delay = 11;
        }
    }
    else
    {
        vertical_scale = front_preview.vertical_scale;
        if ((sint32)vertical_scale < 8)
            front_preview.vertical_scale = vertical_scale + 1;
    }
    if ((sint16)front_flow.closing == 1)
        front_preview.reuse_cfg = (uint8)0;
}

static void front_select_ship_comparison(void)
{
    uint32 ship_idx;
    uint32 any_loaded = 0;
    uint32 first_model, pair_idx, model_offset, vertical_scale;
    uint32 slot;
    uint32 model_idx;
    GAME_OBJECT *object;
    FRONT_MODEL_BOUNDS *bounds;
    FRONT_SHIP *ship;
    uint32 depth_product, scale_numerator;
    uint32 extent_divisor, ship_len;
    uint32 proj_depth;
    uint32 target_scale;
    FUNCTION_MARKER(0x80094D94, "FRONT.OVL");
    if (front_preview.phase < 2 || front_preview.phase - 2 < 2)
    {
        if (frame_buttons.pressed & 0x8000)
        {
            front_preview.light_fade = 10;
            front_preview.phase = 5;
            stream_clear_queue();
        }
        else if (frame_buttons.pressed & 0x2000 || (sint32)front_preview.loaded_ship < 13)
        {
            front_preview.light_fade = 10;
            front_preview.phase = 6;
            stream_clear_queue();
        }
    }
    if (front_preview.phase - 7 < 2)
    {
        if ((sint32)front_preview.comparison_delay >= 10)
        {
            front_render.background.lights[0].falloff = -1;
            front_render.background.lights[1].falloff = -1;
            front_render.background.lights[2].falloff = -1;
            if (front_ship_is_available(0) && front_preview.comparison_delay != 11)
            {
                ship_idx = front_preview.sel_ship;
                front_preview.loaded_ship = ship_idx;
                front_preview.slots[0].ship_idx = ship_idx;
                front_preview.slots[1].ship_idx = ship_idx + 1;
                any_loaded = 1;
                front_free_preview_models();
                front_load_preview_models(0);
                first_model = front_preview.first_model;
                front_render.background.lights[1].falloff = 9;
                front_preview.slots[0].model_idx = first_model;
            }
            if (front_ship_is_available(1) && front_preview.comparison_delay != 11)
            {
                ship_idx = front_preview.sel_ship;
                front_preview.loaded_ship = ship_idx;
                front_preview.slots[1].ship_idx = ship_idx + 1;
                if (!any_loaded)
                {
                    front_preview.slots[0].ship_idx = ship_idx;
                    front_preview.slots[0].model_idx = 0xFFFFFFFF;
                    front_free_preview_models();
                    front_load_preview_models(1);
                    first_model = front_preview.first_model;
                }
                else
                    first_model = front_load_slot_bundle(1);
                front_preview.slots[1].model_idx = first_model;
                front_render.background.lights[2].falloff = 9;
                any_loaded = 1;
            }
            if (!any_loaded)
            {
                pair_idx = front_preview.sel_ship;
                if ((sint32)pair_idx < 13)
                    pair_idx = 13;
                else
                    pair_idx += front_preview.ship_dir << 1;
                front_preview.sel_ship = pair_idx;
                if ((sint32)front_preview.sel_ship >= (sint32)(front_preview.ship_count - 1))
                    front_preview.sel_ship = 13;
                if ((sint32)front_preview.sel_ship < 13)
                    front_preview.sel_ship = front_preview.ship_count - 2;
            }
            else
            {
                front_init_model_preview();
                disc_wait_stream();
                frame_advance(1);
                frame_advance(1);
                for (slot = 0; slot < 2; ++slot)
                {
                    FRONT_PREVIEW_SLOT *preview = &front_preview.slots[slot];
                    model_idx = preview->model_idx;
                    if ((sint32)model_idx >= 0)
                    {
                        ship_idx = preview->ship_idx;
                        object = preview->object;
                        model_offset = front_ship_rule(ship_idx)->model_offset;
                        object->action.preview.model_offset = model_offset;
                        XASSERT(model_idx < FRONT_MODEL_CAPACITY);
                        bounds = &front_preview.bounds[model_idx];
                        depth_product = bounds->depth * 250;
                        extent_divisor = bounds->half_extent << 2;
                        if (!extent_divisor || depth_product == 0x80000000 && extent_divisor == 0xFFFFFFFF)
                            abort();
                        proj_depth = (sint32)depth_product / (sint32)extent_divisor;
                        ship = front_preview_ship(ship_idx);
                        ship_len = ship->len;
                        scale_numerator = proj_depth << 13;
                        if (!ship_len || scale_numerator == 0x80000000 && ship_len == 0xFFFFFFFF)
                            abort();
                        target_scale = (sint32)scale_numerator / (sint32)ship_len;
                        preview->spin_step = 0;
                        preview->target_scale = target_scale;
                        preview->scale_step = (sint32)(target_scale - preview->scale) / 60;
                        preview->b = 255;
                        preview->g = 255;
                        preview->r = 255;
                        if ((sint32)((sint32)preview->scale_step < 0 ? 0 - preview->scale_step : preview->scale_step) > 0)
                            sound_play_sample(8);
                        if ((sint16)front_flow.closing != 1)
                        {
                            bounds = &front_preview.bounds[model_idx];
                            preview->spin_step = bounds->spin_step;
                            front_preview.vertical_scale = 0;
                        }
                        ship = front_preview_ship(front_preview.loaded_ship + slot);
                        bounds = &front_preview.bounds[model_idx];
                        ship->pos.z = bounds->radius;
                    }
                    preview->height = 0;
                    preview->width = 160;
                }
                front_preview.slots[0].scr_x = 100;
                front_preview.slots[0].scr_y = 185;
                front_preview.slots[1].scr_x = 540;
                front_preview.slots[1].scr_y = 310;
                front_preview.phase = 1;
                front_preview.light_fade = 9;
                front_preview.mesh_color.b = (uint8)0;
                front_preview.mesh_color.g = (uint8)0;
                front_preview.mesh_color.r = (uint8)0;
                front_preview.ship_dir = 0;
            }
            front_preview.comparison_delay = 0;
        }
        front_preview.comparison_delay += 1;
    }
    else if ((sint16)front_flow.closing == 1 || front_preview.phase - 5 < 2)
    {
        vertical_scale = front_preview.vertical_scale - 1;
        front_preview.vertical_scale = vertical_scale;
        if (vertical_scale == 0xFFFFFFF6)
        {
            if (front_preview.phase == 5)
            {
                front_preview.phase = 7;
                front_preview.ship_dir = 0xFFFFFFFF;
            }
            if (front_preview.phase == 6)
            {
                front_preview.phase = 8;
                front_preview.ship_dir = 1;
            }
            front_preview.comparison_delay = 11;
        }
    }
    else
    {
        vertical_scale = front_preview.vertical_scale;
        if ((sint32)vertical_scale < 8)
            front_preview.vertical_scale = vertical_scale + 1;
    }
    if ((sint16)front_flow.closing == 1)
        front_preview.reuse_cfg = (uint8)0;
}

void front_update_ship_scr(void)
{
    uint32 view_phase;
    uint32 light_idx;
    uint32 channel;
    uint32 channel_level;
    uint32 target_level;
    FUNCTION_MARKER(0x8009565C, "FRONT.OVL");
    if ((sint16)front_flow.closing)
        front_preview.light_fade = 11;
    else
    {
        if (front_preview.light_fade == 9)
        {
            for (light_idx = 0; light_idx < BACKGROUND_LIGHTS; ++light_idx)
            {
                BACKGROUND_LIGHT *light = &front_render.background.lights[light_idx];
                if (light->falloff == -1)
                    continue;
                for (channel = 0; channel < 3; ++channel)
                {
                    channel_level = light->cur[channel];
                    target_level = light->target[channel];
                    channel_level += light->step[channel];
                    light->cur[channel] = (uint8)(channel_level > target_level ? target_level : channel_level);
                }
            }
            if (memcmp(front_render.background.lights[0].cur, front_render.background.lights[0].target, 3) == 0)
                front_preview.light_fade = 11;
        }
        else if (front_preview.light_fade == 10)
        {
            for (light_idx = 0; light_idx < BACKGROUND_LIGHTS; ++light_idx)
            {
                BACKGROUND_LIGHT *light = &front_render.background.lights[light_idx];
                if (light->falloff == -1)
                    continue;
                for (channel = 0; channel < 3; ++channel)
                {
                    channel_level = light->cur[channel];
                    channel_level -= light->step[channel];
                    light->cur[channel] = (uint8)((sint32)channel_level < 0 ? 0 : channel_level);
                }
            }
        }
    }
    if ((sint32)front_preview.sel_ship < 13)
        front_update_ship_view();
    else
        front_update_ship_comparison();
    if ((sint16)front_flow.sel_action == 31)
        front_select_ship_view();
    else
        front_select_ship_comparison();
    front_draw_viewer_controls();
    view_phase = front_preview.phase;
    front_draw_prev_ship_arrow(90, 364, view_phase == 7 || view_phase == 5);
    view_phase = front_preview.phase;
    front_draw_next_ship_arrow(158, 364, view_phase == 8 || view_phase == 6);
}

void front_close_ship_scr(void)
{
    FUNCTION_MARKER(0x80095B88, "FRONT.OVL");
    front_free_cached_text();
    front_flow.accept_enabled = (uint16)1;
    front_preview.reuse_cfg = (uint8)0;
    object_remove_all();
    object_init_pool();
    front_free_preview_models();
    heap_free(front_preview.ship_reservation);
    front_preview.ship_reservation = 0;
    front_preview.ship_count = 0;
    front_configure_background_light(0, 320, 240, 0, 9);
    front_configure_background_light(1, 40, 40, 0x105010, 9);
    front_configure_background_light(2, 600, 440, 0x501010, 9);
    stream_clear_queue();
}

void front_draw_viewer_controls(void)
{
    uint32 trail_idx;
    uint32 speed;
    uint32 phase;
    uint32 history[4];
    FUNCTION_MARKER(0x800ADD68, "FRONT.OVL");
    for (trail_idx = 0; trail_idx < 4; ++trail_idx)
    {
        front_draw_control_seg(50, 380, front_preview.control_angles[trail_idx], 1);
        front_draw_control_seg(50, 380, front_preview.control_angles[trail_idx] + 2048, 1);
    }
    front_draw_control_seg(50, 380, front_preview.control_angles[4], 0);
    front_draw_control_seg(50, 380, front_preview.control_angles[4] + 2048, 0);
    if (stream_control.state == STREAM_FADE_IN || stream_control.state == STREAM_VOICE)
    {
        speed = front_preview.control_speed;
        if ((sint32)speed < 70)
            front_preview.control_speed = speed + 1;
    }
    else
    {
        speed = front_preview.control_speed;
        if ((sint32)speed > 0)
            front_preview.control_speed = speed - 1;
    }
    phase = front_preview.control_phase;
    speed = front_preview.control_speed;
    for (trail_idx = 0; trail_idx < 4; ++trail_idx)
    {
        history[trail_idx] = front_preview.control_angles[trail_idx + 1];
    }
    phase += speed;
    front_preview.control_phase = phase;
    for (trail_idx = 0; trail_idx < 4; ++trail_idx)
    {
        front_preview.control_angles[trail_idx] = history[trail_idx];
    }
    front_preview.control_angles[4] = phase;
}

uint32 front_configure_preview_lighting(GAME_OBJECT *object, uint32 bright)
{
    MATRIX light_matrix;
    FUNCTION_MARKER(0x800AE318, "FRONT.OVL");
    light_matrix.m[0][0] = ONE;
    light_matrix.m[1][0] = 0;
    light_matrix.m[2][0] = 0;
    light_matrix.m[0][1] = 0;
    light_matrix.m[1][1] = ONE;
    light_matrix.m[2][1] = 0;
    light_matrix.m[0][2] = 0;
    light_matrix.m[1][2] = 0;
    light_matrix.m[2][2] = ONE;
    SetLightMatrix(&light_matrix);
    if (bright == 0)
        SetBackColor(48, 48, 48);
    else
        SetBackColor(128, 128, 128);
    light_set_color(0, 255, 255, 255);
    light_set_color(1, 0, 0, 0);
    light_set_color(2, 0, 0, 0);
    return light_set_dir(0, object->motion.coords[0], 0, object->motion.coords[2]);
}

void front_draw_preview_prims(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800AE3F0, "FRONT.OVL");
    object_draw_prims(object);
}

GAME_OBJECT *front_create_preview_camera(void)
{
    GAME_OBJECT *object;
    uint32 system_z;
    FUNCTION_MARKER(0x800AE410, "FRONT.OVL");
    object_remove_all();
    object_init_pool();
    object = front_create_model_object(1, 0, 0, 0, 0);
    object->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->motion.coords[0] = 0u - front_celestial_matrix.t[0];
    object->motion.coords[1] = 0u - front_celestial_matrix.t[1];
    system_z = front_celestial_matrix.t[2];
    object_pool.player = object;
    object->motion.acceleration.vx = 0;
    object->motion.acceleration.vy = 0;
    object->motion.acceleration.vz = 0;
    object->motion.angles[OBJECT_YAW] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.angles[OBJECT_ROLL] = 0;
    object->motion.coords[2] = 0 - system_z;
    matrix_set_identity(&object->rot);
    front_apply_object_rot(object);
    object = object_pool.player;
    camera_state.active = &object->motion;
    return object;
}
