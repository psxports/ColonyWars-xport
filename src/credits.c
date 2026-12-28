#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static void credits_fill_lines(void)
{
    CREDITS *credits = &scene_state.credits;
    char input_line[CONFIG_LINE_SIZE];
    const char *style_args[4];
    FUNCTION_MARKER(0x800E9BD8, "GAME.OVL");
    while (credits->end - credits->cursor > 2 && credits->count < 30)
    {
        CREDIT_LINE *credit_line = &credits->lines[credits->tail];
        CREDIT_LINE *prev_line = &credits->lines[credits->prev_line_idx];
        credits->cursor = cfg_read_line(credits->cursor, credits->end, input_line);
        if (strlen(input_line) >= sizeof(credit_line->text))
            abort();
        strcpy(credit_line->text, input_line);
        credits->cursor = cfg_read_line(credits->cursor, credits->end, input_line);
        if (cfg_split_arguments(input_line, style_args, 4) != 3)
            abort();
        credit_line->font = (uint8)string_to_integer(style_args[0]);
        credit_line->style = (uint8)string_to_integer(style_args[1]);
        credit_line->spacing = (uint8)string_to_integer(style_args[2]);
        credit_line->phase = 0;
        credit_line->y = credits->started ? (sint16)((uint16)prev_line->y + prev_line->spacing) : 250;
        credits->started = 1;
        credit_line->active = 1;
        credits->prev_line_idx = credits->tail;
        if (++credits->tail >= 30)
            credits->tail = 0;
        ++credits->count;
    }
}

static void credits_set_fade(const CREDIT_LINE *credit_line, sint32 intensity)
{
    if ((uint32)credit_line->style == 0)
    {
        draw_color.r = 0;
        draw_color.g = intensity;
    }
    else
    {
        draw_color.g = (uint32)((intensity * 5) >> 1);
        draw_color.r = 0;
    }
    draw_color.b = (uint32)((intensity * 7) >> 1);
}

static uint32 credits_scroll_and_draw(void)
{
    CREDITS *credits = &scene_state.credits;
    uint32 line_idx, scanned, active_count, next_head;
    sint32 fade_step;
    FUNCTION_MARKER(0x800E9E1C, "GAME.OVL");
    line_idx = credits->head;
    for (scanned = 0; scanned < 30; ++scanned)
    {
        CREDIT_LINE *credit_line = &credits->lines[line_idx];
        if (credit_line->active == 0)
            goto next_credits_record;
        if (frame_number & 1)
            credit_line->y = (sint16)((uint16)credit_line->y - 1u);
        if (credit_line->y < -30)
        {
            credit_line->active = 0;
            active_count = credits->count - 1;
            credits->count = active_count;
            if (active_count == 0)
                return 1;
            next_head = credits->head + 1;
            credits->head = next_head;
            if ((sint32)next_head >= 30)
                credits->head = 0;
        }
        else if ((uint16)(credit_line->y - 21) < 139)
        {
            if (credit_line->phase == 0)
            {
                credit_line->fade_in = 31;
                credit_line->phase = 1;
            }
            fade_step = credit_line->fade_in;
            credits_set_fade(credit_line, fade_step > 0 ? 32 - fade_step : 32);
            game_font.bank = (uint32)credit_line->font == 0 ? 0 : 84;
            font_draw_centered_outline(credit_line->text, credit_line->y, credit_line->fade_in);
            fade_step = credit_line->fade_in;
            if (fade_step > 0)
                credit_line->fade_in = (sint16)(fade_step - 1);
        }
        else if (credit_line->y < 21)
        {
            if (credit_line->phase == 1)
            {
                credit_line->fade_out = 1;
                credit_line->phase = 2;
            }
            fade_step = credit_line->fade_out;
            if (fade_step < 31)
            {
                credits_set_fade(credit_line, 32 - fade_step);
                game_font.bank = (uint32)credit_line->font == 0 ? 0 : 84;
                font_draw_centered_outline(credit_line->text, credit_line->y, 0);
                credit_line->fade_out = (sint16)((uint32)((uint16)credit_line->fade_out) + 1);
            }
        }
    next_credits_record:
        ++line_idx;
        if ((sint32)line_idx >= 30)
            line_idx = 0;
    }
    return 0;
}

static void credits_tick(GAME_OBJECT *camera_object)
{
    MATRIX *matrix;
    uint32 pressed_buttons = frame_buttons.pressed;
    FUNCTION_MARKER(0x800EA418, "GAME.OVL");
    if (pressed_buttons != 0)
    {
        scene_state.exit_code = 3;
        return;
    }
    matrix = &camera_object->rot;
    flight_apply_rot(matrix, 2, 2, 3);
    matrix_normalize(matrix, 1);
    object_extract_angles(camera_object, camera_object);
    matrix_copy_rot(&camera_state.view, matrix);
    camera_state.view.m[0][0] = (sint16)(camera_state.view.m[0][0] * 8 / 5);
    camera_state.view.m[0][1] = (sint16)(camera_state.view.m[0][1] * 8 / 5);
    camera_state.view.m[0][2] = (sint16)(camera_state.view.m[0][2] * 8 / 5);
    camera_object->motion.acceleration.vx = (sint32)((uint32)camera_object->rot.m[2][0] * 80) >> 12;
    camera_object->motion.acceleration.vy = (sint32)((uint32)camera_object->rot.m[2][1] * 80) >> 12;
    camera_object->motion.acceleration.vz = (sint32)((uint32)camera_object->rot.m[2][2] * 80) >> 12;
    game_update_object_movement(camera_object);
    camera_state.active = &camera_object->motion;
    camera_dispatch();
    credits_fill_lines();
    if (credits_scroll_and_draw() != 0)
        scene_state.exit_code = 3;
}

void credits_init(void)
{
    const char *filename = "CREDITS.HMM";
    GAME_OBJECT *player;
    CREDITS *credits = &scene_state.credits;
    uint32 file_size, bytes_read;
    FUNCTION_MARKER(0x800EA1FC, "GAME.OVL");
    if (campaign_progress.credits_active == 0)
        return;
    credits->count = credits->head = credits->tail = credits->prev_line_idx = 0;
    credits->line_reservation = heap_alloc_front(3000);
    file_size = disc_file_size(filename);
    if (file_size == 0)
        diagnostic_report(0, 0x80076B9C, 0x80076BBC);
    credits->src_reservation = heap_alloc_front(file_size);
    free(credits->src);
    credits->src = malloc(file_size);
    if (!credits->src)
        abort();
    bytes_read = res_load_into(filename, credits->src, file_size);
    credits->lines_reservation = heap_alloc_front(2160);
    memset(credits->lines, 0, sizeof(credits->lines));
    credits->cursor = credits->src;
    credits->end = credits->src + bytes_read;
    credits_fill_lines();
    player = object_pool.player;
    player->update = (OBJECT_CALLBACK){credits_tick, NULL, NULL};
    player->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    render_set_reduced_height(512);
    light_refresh_scene();
}
