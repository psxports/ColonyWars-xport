#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static const char front_sound_option_storage[8][14] = {
    "MUSIC VOLUME",
    "SFX VOLUME",
    "SPEECH VOLUME",
    "MODE",
    "XA TRACK TEST",
    "Mono",
    "Stereo",
    "Surround",
};
static const char *const front_sound_option_text[8] = {
    front_sound_option_storage[0],
    front_sound_option_storage[1],
    front_sound_option_storage[2],
    front_sound_option_storage[3],
    front_sound_option_storage[4],
    front_sound_option_storage[5],
    front_sound_option_storage[6],
    front_sound_option_storage[7],
};

FRONT_DIAGNOSTIC front_diagnostic;

static const char confirmation_prefix[] = "Press { in ";
static const char confirmation_suffix[] = " seconds to set mode, or press #.";
static const char scr_pos_prompt[] = "Move the screen using the Directional buttons.";

static const char *const disp_rows[] = {"VIEW", "MOVIES", "SUBTITLES", "PAL/NTSC"};
static const char *const disp_choices[] = {"Cockpit", "Internal", "External", "On", "Off", "PAL", "NTSC"};

static void front_request_options_audio(void)
{
    STREAM_REQUEST *cur;
    STREAM_REQUEST *pending;
    uint32 sector;
    FUNCTION_MARKER(0x800A7C3C, "FRONT.OVL");
    STREAM_CLIP clip = stream_clip(&menu_missions, 18);
    pending = stream_slots.next_background;
    pending->state = STREAM_IDLE;
    stream_slots.next_background->priority = 0;
    pending = stream_slots.next_background;
    pending->pos = clip.pos;
    sector = CdPosToInt(&clip.pos);
    stream_slots.next_background->sector = sector;
    stream_slots.next_background->channel = clip.channel;
    stream_slots.next_background->target_volume = (&audio_settings.voice);
    stream_slots.next_background->fade_ticks = 75;
    stream_slots.next_background->duration = clip.duration;
    stream_slots.next_background->elapsed = 0;
    stream_slots.next_background->remaining = 0;
    stream_slots.next_background->text[0] = (uint8)0;
    stream_slots.next_background->request_tag = 0;
    pending = stream_slots.next_background;
    stream_control.stop_background = 0;
    pending->state = STREAM_BACKGROUND;
    cur = stream_slots.cur;
    if (cur == NULL || cur->state == STREAM_IDLE)
        stream_control.state = STREAM_SEEK;
}

void front_update_disp_confirmation(void)
{
    char text[104];
    FRONT_TEXT_LAYOUT layout;
    uint32 cur_width;
    uint32 action_offset;
    const FRONT_NAVIGATION *menu;
    const FRONT_NAV_ACTION *actions;
    const FRONT_CALLBACK *callback;
    uint32 next_scr;
    sint32 seconds;
    FUNCTION_MARKER(0x800A76E8, "FRONT.OVL");
    seconds = (sint32)front_settings.confirmation_ticks / (video_standard != 0 ? 50 : 60);
    front_font.bank = 0x53;
    sprintf(text, "%s%d%s", confirmation_prefix, seconds, confirmation_suffix);
    layout.x = 320u - ((sint32)(front_settings.confirmation_width + (front_settings.confirmation_width >> 31)) >> 1);
    layout.y = 200;
    layout.color = 0x808080;
    cur_width = front_text_width(text);
    layout.extra_width = front_settings.confirmation_width - cur_width;
    layout.spaces = 10;
    front_draw_justified_text(text, &layout);
    action_offset = ((sint16)(front_flow.sel_action - 31u)) * 8;
    if ((frame_buttons.pressed & 0x80) != 0)
    {
        sound_play_sample_pitch(11, 128);
        sound_play_sample_pitch(11, 128);
        menu = front_navigation_cur;
        actions = menu->actions;
        callback = actions[action_offset / 8].callback;
        if (callback->action != NULL)
            callback->action();
        else
            (void)callback->result();
        front_store_scr_action((sint16)front_flow.sel_scr, (sint16)front_flow.sel_action);
        actions = front_navigation_cur->actions;
        front_flow.scr_changed = (uint16)((uint32)(((sint16)front_flow.sel_scr) != (sint32)(uint32)actions[action_offset / 8].next_scr));
        menu = front_navigation_cur;
        front_flow.navigation_enabled = (uint16)1;
        front_flow.accept_enabled = (uint16)1;
        front_flow.transition_pending = (uint16)1;
        next_scr = menu->actions[action_offset / 8].next_scr;
        front_flow.closing = (uint16)1;
        front_settings.mode_accepted = 1;
        front_flow.sel_scr = (uint16)next_scr;
    }
    else if (front_settings.confirmation_ticks == 0)
    {
        sound_play_sample_pitch(11, 128);
        sound_play_sample_pitch(11, 128);
        front_store_scr_action((sint16)front_flow.sel_scr, 31);
        menu = front_navigation_cur;
        front_flow.scr_changed = (uint16)((uint32)(((sint16)front_flow.sel_scr) != (sint32)(uint32)menu->back_scr));
        menu = front_navigation_cur;
        front_flow.navigation_enabled = (uint16)1;
        front_flow.accept_enabled = (uint16)1;
        front_flow.transition_pending = (uint16)1;
        next_scr = menu->back_scr;
        front_flow.closing = (uint16)1;
        front_flow.sel_scr = (uint16)next_scr;
    }
    front_settings.confirmation_ticks -= 1;
}

void front_update_sound_options_menu(void)
{
    PSX_RECT rect;
    sint32 option;
    sint32 voice_handle;
    uint32 color;
    uint32 level;
    uint32 effects_level;
    uint32 output_mode;
    uint32 dir;
    uint32 sample;
    uint32 flags;
    uint32 text_x;
    FUNCTION_MARKER(0x800A7D94, "FRONT.OVL");
    option = (sint16)front_flow.sel_action - 31;
    front_font.bank = 0x154;
    color = 0x404040;
    if (option == 0)
    {
        if (front_sound_options.prev_option != 0)
        {
            stream_request_music(stream_clip(&menu_missions, 14));
        }
        color = 0x808080;
        if ((frame_buttons.held & 0x8000) != 0)
        {
            level = front_sound_options.level[0];
            if ((sint32)level > 0)
                front_sound_options.level[0] = level - 1;
        }
        if ((frame_buttons.held & 0x2000) != 0)
        {
            level = front_sound_options.level[0];
            if ((sint32)level < 255)
                front_sound_options.level[0] = level + 1;
        }
    }
    rect.x = 40;
    rect.y = 115;
    rect.w = 350;
    rect.h = 0;
    front_draw_colored_text(front_sound_options.labels[0], 40, 100, color);
    front_draw_volume_bar(0x1B5, &rect, color, (sint32)(front_sound_options.level[0] * 1000) / 255);
    color = 0x404040;
    if (option == 1)
    {
        if (front_sound_options.prev_option != 1)
            stream_cancel_background();
        color = 0x808080;
        if ((frame_buttons.held & 0x8000) != 0)
        {
            level = front_sound_options.level[1];
            if ((sint32)level > 0)
            {
                front_sound_options.level[1] = level - 1;
                front_sound_options.effects_changes += 1;
            }
        }
        if ((frame_buttons.held & 0x2000) != 0)
        {
            level = front_sound_options.level[1];
            if ((sint32)level < 255)
            {
                front_sound_options.level[1] = level + 1;
                front_sound_options.effects_changes += 1;
            }
        }
        if (front_sound_options.effects_changes == 15)
        {
            sound_play_sample_pitch(10, 128);
            sound_play_sample_pitch(10, 128);
            sound_play_sample_pitch(10, 128);
            sound_play_sample_pitch(10, 128);
            front_sound_options.effects_changes = 0;
        }
    }
    rect.x = 40;
    rect.y = 165;
    front_draw_colored_text(front_sound_options.labels[1], 40, 150, color);
    front_draw_volume_bar(0x1B5, &rect, color, (sint32)(front_sound_options.level[1] * 1000) / 255);
    color = 0x404040;
    if (option == 2)
    {
        if (front_sound_options.prev_option != 2)
            front_request_options_audio();
        color = 0x808080;
        if ((frame_buttons.held & 0x8000) != 0)
        {
            level = front_sound_options.level[2];
            if ((sint32)level > 0)
                front_sound_options.level[2] = level - 1;
        }
        if ((frame_buttons.held & 0x2000) != 0)
        {
            level = front_sound_options.level[2];
            if ((sint32)level < 255)
                front_sound_options.level[2] = level + 1;
        }
    }
    rect.x = 40;
    rect.y = 215;
    front_draw_colored_text(front_sound_options.labels[2], 40, 200, color);
    front_draw_volume_bar(0x1B5, &rect, color, (sint32)(front_sound_options.level[2] * 1000) / 255);
    color = 0x404040;
    if (option == 3)
    {
        if (front_sound_options.prev_option != 3)
            stream_cancel_background();
        color = 0x808080;
        for (dir = 0; dir < 2; ++dir)
        {
            if ((frame_buttons.pressed & (dir == 0 ? 0x8000 : 0x2000)) == 0)
                continue;
            uint32 output_choice = front_sound_options.output_idx;
            if (dir == 0 ? (sint32)output_choice <= 0 : (sint32)output_choice >= 2)
                continue;
            uint32 prev_voice = sound_frontend.voice[0];
            front_sound_options.output_idx = (dir == 0 ? output_choice - 1 : output_choice + 1);
            sound_stop_voice(prev_voice);
            sound_tick();
            sound_stop_voice(sound_frontend.voice[1]);
            sound_tick();
            output_choice = front_sound_options.output_idx;
            if (output_choice <= 2)
            {
                output_mode = 1u << output_choice;
                audio_settings.output = (uint16)output_mode;
                sound_select_mode(output_mode);
            }
            voice_handle = sound_reserve_voice((sint32)((uint32)sound_sample_handles[6]), 50, 15, 15, 0x100, sound_control.default_flags);
            sample = sound_sample_handles[6];
            flags = sound_control.default_flags;
            sound_frontend.voice[0] = voice_handle;
            voice_handle = sound_reserve_voice((sint32)sample, 50, 15, 15, 0x89, flags);
            sound_frontend.voice[1] = voice_handle;
            sound_play_sample_pitch(10, 128);
            sound_play_sample_pitch(10, 128);
        }
    }
    front_font.bank = 0x154;
    rect.y = 250;
    rect.x = 40;
    rect.w = 100;
    front_draw_colored_text(front_sound_options.labels[3], 40, 250, color);
    text_x = front_sound_options.text_x[0];
    front_font.bank = 0xFD;
    rect.y = (sint16)((uint16)rect.y + 15u);
    front_draw_colored_text(front_sound_options.labels[5], text_x, rect.y + 4, color);
    front_draw_left_frame((front_sound_options.output_idx == 0 ? 0x1B5 : 0x1B8), &rect, color);
    text_x = front_sound_options.text_x[1];
    rect.x = 165;
    front_draw_colored_text(front_sound_options.labels[6], text_x, rect.y + 4, color);
    front_draw_middle_frame((front_sound_options.output_idx == 1 ? 0x1AF : 0x1B2), &rect, color);
    text_x = front_sound_options.text_x[2];
    rect.x = 290;
    front_draw_colored_text(front_sound_options.labels[7], text_x, rect.y + 4, color);
    front_draw_right_frame((front_sound_options.output_idx == 2 ? 0x1AF : 0x1B2), &rect, color);
    effects_level = front_sound_options.level[1];
    audio_settings.music = (uint16)(front_sound_options.level[0] << 7);
    sound_set_level(effects_level);
    front_sound_options.prev_option = option;
    audio_settings.voice = (uint16)(front_sound_options.level[2] << 7);
}

void front_init_disp_confirmation(void)
{
    char text[104];
    uint32 mode;
    uint32 width;
    FUNCTION_MARKER(0x800A7670, "FRONT.OVL");
    mode = video_standard;
    front_flow.navigation_enabled = (uint16)0;
    front_settings.confirmation_ticks = mode != 0 ? 750 : 900;
    front_font.bank = 0x53;
    sprintf(text, "%s000%s", confirmation_prefix, confirmation_suffix);
    width = front_text_width(text);
    front_settings.confirmation_width = width;
}

void front_restore_disp_options(void)
{
    FUNCTION_MARKER(0x800A79D8, "FRONT.OVL");
    front_configure_layer(0, 0, 0xA9);
    if (front_settings.mode_accepted == 0)
    {
        if (front_preview.slots[1].saved_video_mode != 0)
            front_select_pal_disp();
        else
            front_select_ntsc_disp();
    }
}

void front_init_sound_options_menu(void)
{
    sint32 music;
    sint32 effects;
    sint32 voice;
    sint32 output;
    const char *const *labels;
    uint32 width;
    sint32 action;
    FUNCTION_MARKER(0x800A7A40, "FRONT.OVL");
    front_configure_layer(1, 1, 0xA8);
    stream_clear_queue();
    front_sound_options.labels = front_sound_option_text;
    music = (sint16)audio_settings.music;
    effects = (sint16)audio_settings.effects;
    voice = (sint16)audio_settings.voice;
    output = (sint16)audio_settings.output;
    front_sound_options.saved[0] = music;
    front_sound_options.saved[1] = effects;
    front_sound_options.saved[2] = voice;
    front_sound_options.saved[3] = output;
    front_sound_options.level[0] = music / 128;
    front_sound_options.level[1] = effects;
    front_sound_options.level[2] = voice / 128;
    if (output == 1)
        front_sound_options.output_idx = 0;
    else if (output == 2)
        front_sound_options.output_idx = 1;
    else if (output == 4)
        front_sound_options.output_idx = 2;
    labels = front_sound_options.labels;
    front_font.bank = 0xFD;
    width = front_text_width(labels[5]);
    labels = front_sound_options.labels;
    front_sound_options.text_x[0] = 90u - ((sint32)(width + (width >> 31)) >> 1);
    width = front_text_width(labels[6]);
    labels = front_sound_options.labels;
    front_sound_options.text_x[1] = 215u - ((sint32)(width + (width >> 31)) >> 1);
    width = front_text_width(labels[7]);
    front_sound_options.text_x[2] = 340u - ((sint32)(width + (width >> 31)) >> 1);
    disc_wait_stream();
    action = (sint16)front_flow.sel_action;
    if (action == 31)
    {
        stream_request_music(stream_clip(&menu_missions, 14));
    }
    else if (action == 33)
    {
        front_request_options_audio();
    }
}

void front_commit_scr_pos(void)
{
    uint32 x;
    uint32 y;
    uint32 mode;
    FUNCTION_MARKER(0x800A6C04, "FRONT.OVL");
    x = front_settings.scr_x;
    y = front_settings.scr_y;
    mode = video_standard;
    video_origin.x = x;
    video_origin.y = y;
    if (mode != 0)
    {
        video_saved_origin[VIDEO_PAL].x = x;
        video_saved_origin[VIDEO_PAL].y = y;
    }
    else
    {
        video_saved_origin[VIDEO_NTSC].x = x;
        video_saved_origin[VIDEO_NTSC].y = y;
    }
}

void front_init_scr_pos_menu(void)
{
    uint32 x;
    uint32 y;
    uint32 width;
    FUNCTION_MARKER(0x800A6C64, "FRONT.OVL");
    front_configure_layer(0, 4, 0xA9);
    front_configure_layer(1, 1, 0xA8);
    front_settings.repeat_delay = (uint16)30;
    front_settings.repeat_ticks = (uint16)30;
    x = video_origin.x;
    y = video_origin.y;
    front_settings.repeat_interval = (uint16)8;
    front_font.bank = 0x53;
    front_settings.scr_x = x;
    front_settings.scr_y = y;
    width = front_text_width(scr_pos_prompt);
    front_settings.prompt_x = 320u - ((sint32)(width + (width >> 31)) >> 1);
}

void front_update_scr_pos_menu(void)
{
    DISPENV environment;
    uint32 text_x;
    uint32 buttons;
    uint32 scr_coord;
    FUNCTION_MARKER(0x800A6D18, "FRONT.OVL");
    if (!gpu_get_display_env(&environment))
        abort();
    text_x = front_settings.prompt_x;
    front_font.bank = 0x53;
    front_draw_colored_text(scr_pos_prompt, text_x, 200, 0x808080);
    buttons = frame_buttons.pressed;
    if (frame_buttons.pressed == 0)
    {
        uint32 repeat_ticks = front_settings.repeat_ticks - 1;
        front_settings.repeat_ticks = (uint16)repeat_ticks;
        buttons = 0;
        if ((uint16)repeat_ticks == 0)
        {
            buttons = frame_buttons.held;
            front_settings.repeat_ticks = front_settings.repeat_interval;
        }
    }
    else
    {
        front_settings.repeat_ticks = front_settings.repeat_delay;
    }
    if ((buttons & 0x8000) != 0)
    {
        scr_coord = front_settings.scr_x;
        if ((sint32)scr_coord > 0)
            front_settings.scr_x = scr_coord - 1;
    }
    if ((buttons & 0x2000) != 0)
    {
        scr_coord = front_settings.scr_x;
        if ((sint32)scr_coord < 40)
            front_settings.scr_x = scr_coord + 1;
    }
    if ((buttons & 0x1000) != 0)
    {
        scr_coord = front_settings.scr_y;
        if ((sint32)scr_coord > 0)
            front_settings.scr_y = scr_coord - 1;
    }
    if ((buttons & 0x4000) != 0)
    {
        scr_coord = front_settings.scr_y;
        if ((sint32)scr_coord < 32)
            front_settings.scr_y = scr_coord + 1;
    }
    environment.screen.x = (sint16)front_settings.scr_x;
    environment.screen.y = (sint16)front_settings.scr_y;
    PutDispEnv(&environment);
}

void front_update_diagnostic_overlay(void)
{
    FRONT_DIAGNOSTIC *effect = &front_diagnostic;
    PSX_RECT rect, strip;
    sint32 phase, tick, duration, r, g, b, r_numerator;
    sint32 noise_r, noise_g, noise_b;
    sint32 color_delta[3], start_rect[4], rect_delta[4], wipe_step, wipe_x, intensity, column;
    uint32 color, bucket, text_height;
    FUNCTION_MARKER(0x800AA298, "FRONT.OVL");
    phase = effect->phase;
    front_font.bank = 0x154;
    switch (phase)
    {
        case 0:
            r = effect->start_color.r;
            tick = effect->tick;
            r_numerator = tick * (effect->end_color.r - r);
            duration = effect->duration;
            if (duration == 0)
                abort();
            color_delta[0] = r_numerator / duration;
            g = effect->start_color.g;
            color_delta[1] = tick * (effect->end_color.g - g) / duration;
            b = effect->start_color.b;
            color_delta[2] = tick * (effect->end_color.b - b) / duration;
            bucket = front_render.last_bucket;
            r += color_delta[0];
            g += color_delta[1];
            b += color_delta[2];
            effect->color.r = (uint8)r;
            effect->color.g = (uint8)g;
            effect->color.b = (uint8)b;
            front_draw_blended_rect(&effect->rect, (uint8)r | (uint32)(uint8)g << 8 | (uint32)(uint8)b << 16, 1, bucket);
            color = effect->color.r;
            color |= (uint32)effect->color.g << 8;
            color |= (uint32)effect->color.b << 16;
            front_draw_blended_rect(&effect->rect, color, 2, front_render.last_bucket);
            if (effect->duration == effect->tick)
            {
                effect->phase = 1;
                effect->tick = 0;
                effect->origin = effect->rect;
                sint32 text_inset = effect->rect.w;
                text_height = (uint16)effect->text_height;
                text_inset = (text_inset - effect->text_width) / 2;
                effect->target.w = effect->text_width;
                effect->target.h = (sint16)text_height;
                effect->target.x = (sint16)((uint32)((uint16)effect->rect.x) + text_inset);
                effect->target.y = (sint16)((uint32)((uint16)effect->rect.y) - (sint16)text_height / 2);
            }
            break;
        case 1:
            tick = effect->tick;
            duration = effect->duration;
            if (duration == 0)
                abort();
            start_rect[0] = effect->origin.x;
            start_rect[1] = effect->origin.y;
            start_rect[2] = effect->origin.w;
            start_rect[3] = effect->origin.h;
            rect_delta[0] = tick * (effect->target.x - start_rect[0]) / duration;
            rect_delta[1] = tick * (effect->target.y - start_rect[1]) / duration;
            rect_delta[2] = tick * (effect->target.w - start_rect[2]) / duration;
            rect_delta[3] = tick * (effect->target.h - start_rect[3]) / duration;
            effect->rect.x = (sint16)(start_rect[0] + rect_delta[0]);
            effect->rect.y = (sint16)(start_rect[1] + rect_delta[1]);
            effect->rect.w = (sint16)(start_rect[2] + rect_delta[2]);
            effect->rect.h = (sint16)(start_rect[3] + rect_delta[3]);
            if (duration == tick)
                effect->phase = 2;
            /* fall through to the text and noise pass */
        case 2:
            color = effect->color.r;
            color |= (uint32)effect->color.g << 8;
            color |= (uint32)effect->color.b << 16;
            front_draw_scaled_text(effect->text, &effect->rect, color, 1);
            color = effect->color.r;
            color |= (uint32)effect->color.g << 8;
            color |= (uint32)effect->color.b << 16;
            front_draw_scaled_text(effect->text, &effect->rect, color, 2);
            intensity = effect->intensity;
            noise_r = (uint8)random_between(intensity, intensity * 3);
            noise_g = (uint8)random_between(intensity, intensity * 3);
            noise_b = (uint8)random_between(intensity, intensity * 3);
            bucket = front_render.last_bucket;
            rect.w = 640;
            rect.x = 0;
            rect.y = effect->rect.y;
            rect.h = effect->rect.h;
            front_draw_blended_rect(&rect, noise_r | (uint32)noise_g << 8 | (uint32)noise_b << 16, 2, bucket);
            break;
        case 4:
            duration = effect->duration;
            if (duration == 0)
                abort();
            wipe_step = 1280 / duration;
            wipe_x = effect->tick * 640 / duration;
            rect.h = (sint16)(uint32)((uint16)effect->text_height);
            rect.y = effect->target.y;
            wipe_x += wipe_step + 1;
            rect.x = (sint16)wipe_x;
            rect.w = (sint16)(640u - wipe_x);
            front_draw_blended_rect(&rect, 0xFFFFFF, 2, 0);
            rect.w = 1;
            rect.x = (sint16)((uint32)((uint16)rect.x) - 1);
            color = effect->end_color.r;
            color |= (uint32)effect->end_color.g << 8;
            color |= (uint32)effect->end_color.b << 16;
            front_draw_scaled_text(effect->text, &effect->target, color, 1);
            color = effect->end_color.r;
            color |= (uint32)effect->end_color.g << 8;
            color |= (uint32)effect->end_color.b << 16;
            front_draw_scaled_text(effect->text, &effect->target, color, 2);
            strip.x = 0;
            strip.y = effect->target.y;
            strip.w = rect.x;
            strip.h = effect->target.h;
            for (column = 0; column <= wipe_step; ++column)
            {
                intensity = effect->intensity;
                noise_r = (uint8)random_between(intensity, intensity * 3);
                intensity = effect->intensity;
                noise_g = (uint8)random_between(intensity, intensity * 3);
                intensity = effect->intensity;
                noise_b = (uint8)random_between(intensity, intensity * 3);
                front_draw_blended_rect(&strip, noise_r | (uint32)noise_g << 8 | (uint32)noise_b << 16, 2, front_render.last_bucket);
                front_draw_blended_rect(&rect, 0xFFFFFF, 1, front_render.last_bucket);
                rect.x = (sint16)((uint16)rect.x - 1u);
            }
            if (effect->tick == effect->duration)
            {
                effect->phase = 2;
                effect->rect = effect->target;
                effect->color = effect->end_color;
                effect->intensity = (sint16)((uint32)(effect->intensity * wipe_step));
            }
            break;
        case 5:
            color = effect->color.r;
            color |= (uint32)effect->color.g << 8;
            color |= (uint32)effect->color.b << 16;
            front_draw_scaled_text(effect->text, &effect->rect, color, 1);
            color = effect->color.r;
            color |= (uint32)effect->color.g << 8;
            color |= (uint32)effect->color.b << 16;
            front_draw_scaled_text(effect->text, &effect->rect, color, 2);
            break;
        default:
            break;
    }
    front_draw_diagnostic_footer();
    effect->tick = (sint16)((uint32)((uint16)effect->tick) + 1);
}

void front_init_diagnostic_overlay(void)
{
    FRONT_DIAGNOSTIC *effect = &front_diagnostic;
    PSX_RECT rect;
    uint32 stutter, timeouts, width, remaining_width;
    uint16 text_height;
    FUNCTION_MARKER(0x800A9F64, "FRONT.OVL");
    front_push_text_line(front_text_panel, front_menu.strings[0]);
    rect.x = 0;
    rect.y = 0;
    rect.w = 640;
    rect.h = 480;
    front_render.saved_bucket = (sint16)front_render.last_bucket;
    front_set_ot_size(10);
    DrawSync(0);
    front_draw_blended_rect(&rect, 0xFFFFFF, 2, 0);
    PutDrawEnv(&front_render.draw);
    front_swap_render_buffers();
    DrawSync(0);
    front_draw_blended_rect(&rect, 0xFFFFFF, 2, 0);
    PutDrawEnv(&front_render.draw);
    front_swap_render_buffers();
    DrawSync(0);
    front_render.saved_draw = front_render.draw;
    stutter = front_movie.stutter;
    timeouts = front_movie.timeouts;
    front_render.draw.isbg = 0;
    front_font.bank = 0x154;
    sprintf(effect->text, "stutter %d timeouts %d", (sint32)stutter, (sint32)timeouts);
    width = front_text_width(effect->text);
    remaining_width = 640u - ((sint16)width);
    remaining_width += remaining_width >> 31;
    effect->target.x = (sint16)(remaining_width >> 1);
    text_height = tex_atlas[340].height;
    effect->rect.w = 640;
    effect->rect.h = 2;
    effect->text_width = (sint16)width;
    effect->target.w = (sint16)width;
    effect->start_color.g = 64;
    effect->start_color.b = 64;
    effect->end_color.r = 64;
    effect->end_color.g = 64;
    effect->end_color.b = 128;
    effect->duration = 60;
    effect->phase = 0;
    effect->rect.x = 0;
    effect->target.y = 220;
    effect->color.r = 0;
    effect->color.g = 0;
    effect->color.b = 0;
    effect->start_color.r = 0;
    effect->tick = 0;
    effect->intensity = 4;
    effect->text_height = (sint16)text_height;
    effect->rect.y = (sint16)(((((sint16)text_height) + (text_height >> 15)) >> 1) + 219u);
    effect->target.h = (sint16)text_height;
}

void front_commit_disp_options(void)
{
    uint32 messages;
    uint32 chapter_movies;
    FUNCTION_MARKER(0x800A9364, "FRONT.OVL");
    messages = front_settings.disp_choices[2];
    chapter_movies = front_settings.disp_choices[1];
    disp_options.view_mode = (uint16)front_settings.disp_choices[0];
    disp_options.messages = (uint16)messages;
    disp_options.chapter_movies = (uint16)chapter_movies;
}

uint32 front_confirm_disp_options(void)
{
    FUNCTION_MARKER(0x800A939C, "FRONT.OVL");
    front_flow.navigation_enabled = (uint16)1;
    front_flow.accept_enabled = (uint16)1;
    return 1;
}

void front_update_disp_options_menu(void)
{
    PSX_RECT rect;
    sint32 option;
    uint32 row;
    uint32 choice;
    uint32 choices;
    uint32 color;
    uint32 row_setting;
    uint32 text_x;
    uint32 label_idx;
    uint32 choice_setting;
    uint32 frame_tex;
    FUNCTION_MARKER(0x800A8BF4, "FRONT.OVL");
    option = (sint16)front_flow.sel_action - 31;
    rect.w = 100;
    rect.h = 0;
    for (row = 0; row < 3; ++row)
    {
        color = 0x404040;
        if (option == (sint32)row)
        {
            color = 0x808080;
            if (row == 0)
            {
                if ((frame_buttons.pressed & 0x8000) != 0)
                {
                    row_setting = front_settings.disp_choices[row];
                    if ((sint32)row_setting > 0)
                        front_settings.disp_choices[row] = row_setting - 1;
                }
                if ((frame_buttons.pressed & 0x2000) != 0)
                {
                    row_setting = front_settings.disp_choices[row];
                    if ((sint32)row_setting < 2)
                        front_settings.disp_choices[row] = row_setting + 1;
                }
            }
            else
            {
                if ((frame_buttons.held & 0x8000) != 0)
                    front_settings.disp_choices[row] = 1;
                if ((frame_buttons.held & 0x2000) != 0)
                    front_settings.disp_choices[row] = 0;
            }
        }
        front_font.bank = 0x154;
        rect.x = 40;
        rect.y = (sint16)(100 + row * 50);
        front_draw_colored_text(disp_rows[row], 40, rect.y, color);
        choices = row == 0 ? 3 : 2;
        for (choice = 0; choice < choices; ++choice)
        {
            label_idx = row == 0 ? choice : 3 + choice;
            text_x = front_settings.choice_x[label_idx];
            if (choice == 0)
            {
                front_font.bank = 0xFD;
                rect.y = (sint16)((uint16)rect.y + 15u);
            }
            else
            {
                rect.x = (sint16)(40 + choice * 125);
            }
            front_draw_colored_text(disp_choices[label_idx], text_x, rect.y + 4, color);
            choice_setting = row == 0 ? choice : 1 - choice;
            row_setting = front_settings.disp_choices[row];
            if (choice == 0)
            {
                front_draw_left_frame((row_setting == choice_setting ? 0x1B5 : 0x1B8), &rect, color);
            }
            else
            {
                frame_tex = row_setting == choice_setting ? 0x1AF : 0x1B2;
                if (row == 0 && choice == 1)
                    front_draw_middle_frame(frame_tex, &rect, color);
                else
                    front_draw_right_frame(frame_tex, &rect, color);
            }
        }
    }
}

void front_snapshot_sound_options(void)
{
    uint32 effects;
    uint32 voice;
    uint32 output;
    FUNCTION_MARKER(0x800A8860, "FRONT.OVL");
    effects = (uint32)(sint16)audio_settings.effects;
    voice = (uint32)(sint16)audio_settings.voice;
    output = (uint32)(sint16)audio_settings.output;
    front_sound_options.saved[0] = ((uint32)(sint16)audio_settings.music);
    front_sound_options.saved[1] = effects;
    front_sound_options.saved[2] = voice;
    front_sound_options.saved[3] = output;
}

void front_restore_sound_options(void)
{
    uint32 effects;
    uint32 voice;
    uint32 output;
    uint32 sample;
    uint32 flags;
    sint32 voice_handle;
    FUNCTION_MARKER(0x800A88A8, "FRONT.OVL");
    stream_cancel_background();
    effects = front_sound_options.saved[1];
    voice = front_sound_options.saved[2];
    output = front_sound_options.saved[3];
    audio_settings.music = (uint16)front_sound_options.saved[0];
    audio_settings.effects = (uint16)effects;
    audio_settings.voice = (uint16)voice;
    if (((uint32)(sint16)audio_settings.output) == output)
        return;
    sound_stop_voice(sound_frontend.voice[0]);
    sound_tick();
    sound_stop_voice(sound_frontend.voice[1]);
    sound_tick();
    output = front_sound_options.saved[3];
    audio_settings.output = (uint16)output;
    sound_select_mode(output & 255);
    voice_handle = sound_reserve_voice((sint32)((uint32)sound_sample_handles[6]), 50, 15, 15, 0x100, sound_control.default_flags);
    sample = sound_sample_handles[6];
    flags = sound_control.default_flags;
    sound_frontend.voice[0] = voice_handle;
    voice_handle = sound_reserve_voice((sint32)sample, 50, 15, 15, 0x89, flags);
    sound_frontend.voice[1] = voice_handle;
}

void front_init_disp_options_menu(void)
{
    static const uint32 centers[7] = {90, 215, 340, 90, 215, 90, 215};
    uint32 view_mode;
    uint32 messages;
    uint32 chapter_movies;
    uint32 mode;
    uint32 width;
    uint32 half_width;
    uint32 label_idx;
    FUNCTION_MARKER(0x800A89D0, "FRONT.OVL");
    front_configure_layer(0, 0, 0xA9);
    front_configure_layer(1, 1, 0xA8);
    view_mode = (uint32)(sint16)disp_options.view_mode;
    messages = (uint32)(sint16)disp_options.messages;
    chapter_movies = (uint32)(sint16)disp_options.chapter_movies;
    mode = video_standard;
    front_font.bank = 0xFD;
    front_settings.disp_choices[0] = view_mode;
    front_settings.disp_choices[2] = messages;
    front_settings.disp_choices[1] = chapter_movies;
    front_settings.video_mode = mode;
    for (label_idx = 0; label_idx < 7; ++label_idx)
    {
        width = front_text_width(disp_choices[label_idx]);
        half_width = (sint32)(width + (width >> 31)) >> 1;
        front_settings.choice_x[label_idx] = centers[label_idx] - half_width;
    }
    front_font.bank = 0x53;
    width = front_text_width("Press ~ to test and set mode, or press #.");
    front_settings.prompt_x = 215u - ((sint32)(width + (width >> 31)) >> 1);
}

void front_restore_diagnostic_overlay(void)
{
    uint32 pass;
    FUNCTION_MARKER(0x800AADE0, "FRONT.OVL");
    front_set_ot_size(front_render.saved_bucket);
    front_render.draw = front_render.saved_draw;
    for (pass = 0; pass < 3; ++pass)
    {
        DrawSync(0);
        PutDrawEnv(&front_render.draw);
        front_swap_render_buffers();
    }
}
