#include "game_functions.h"
#include "psx_gpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void front_request_options_audio(void)
{
    STREAM_REQUEST *current;
    uint32 root;
    STREAM_REQUEST *buffer;
    uint32 sectors;
    uint32 asset;
    uint32 position;
    uint32 destination;
    uint32 word;
    uint32 shift;
    uint32 mask;
    uint32 result;
    FUNCTION_MARKER(0x800A7C3C, "FRONT.OVL");
    root = r_u32(0x800FB0E8u);
    buffer = stream_slots.next_background;
    sectors = r_u32(root + 0x1C4u);
    asset = r_u32(root + 0x1CCu);
    buffer->state = (uint32)(0u);
    stream_slots.next_background->priority = (uint32)(0u);
    buffer = stream_slots.next_background;
    position = root + 0x1C0u;
    shift = ((position + 3u) & 3u) * 8u;
    word = r_u32((position + 3u) & 0xFFFFFFFCu) << (24u - shift);
    shift = (position & 3u) * 8u;
    mask = 0xFFFFFFFFu >> shift;
    word = (word & ~mask) | (r_u32(position & 0xFFFFFFFCu) >> shift);
    memcpy(&buffer->position, &word, sizeof(word));
    result = (uint32)CdPosToInt((CdlLOC *)psx_addr(position, sizeof(CdlLOC)));
    stream_slots.next_background->sector = (uint32)(result);
    stream_slots.next_background->channel = (uint32)(sectors);
    stream_slots.next_background->target_volume = (const uint16 *)(&audio_settings.voice);
    stream_slots.next_background->fade_ticks = (uint32)(75u);
    stream_slots.next_background->duration = (uint32)(asset);
    stream_slots.next_background->elapsed = (uint32)(0u);
    stream_slots.next_background->remaining = (uint32)(0u);
    stream_slots.next_background->text[0] = (uint8)(0u);
    stream_slots.next_background->carrier = (uint32)(0u);
    buffer = stream_slots.next_background;
    stream_control.stop_background = (uint32)(0u);
    buffer->state = (uint32)(3u);
    current = stream_slots.cur;
    if (current == NULL || current->state == 0u)
        stream_control.state = (uint32)(4u);
}

static const char *front_display_option_string(uint32 text)
{
    uint32 length = 0u;
    while (r_u8(text + length) != 0u)
        ++length;
    return (const char *)psx_addr(text, (size_t)length + 1u);
}

void front_update_display_confirmation(void)
{
    char text[104];
    uint32 layout[5];
    uint32 mode;
    uint32 labels;
    uint32 first;
    uint32 second;
    uint32 width;
    uint32 half_width;
    uint32 current_width;
    uint32 choice;
    uint32 offset;
    const FRONT_NAVIGATION *menu;
    const FRONT_NAV_ACTION *table;
    const FRONT_CALLBACK *callback;
    uint32 value;
    sint32 seconds;
    sint32 screen;
    FUNCTION_MARKER(0x800A76E8, "FRONT.OVL");
    mode = video_standard;
    seconds = r_s32(0x800F6FE0u) / (mode != 0u ? 50 : 60);
    labels = r_u32(0x800F6F98u);
    front_font.bank = 0x53u;
    second = r_u32(labels + 0x34u);
    first = r_u32(labels + 0x30u);
    sprintf(text, "%s%d%s", front_display_option_string(first), seconds, front_display_option_string(second));
    width = r_u32(0x800F6FC8u);
    half_width = (uint32)((sint32)(width + (width >> 31)) >> 1);
    layout[0] = 320u - half_width;
    layout[1] = 200u;
    layout[2] = 0x808080u;
    current_width = front_text_width_native(text);
    layout[3] = r_u32(0x800F6FC8u) - current_width;
    layout[4] = 10u;
    front_draw_justified_text_native(text, layout);
    choice = front_flow.selected_action - 31u;
    offset = (uint32)((sint32)(sint16)choice * 8);
    if ((frame_buttons.pressed & 0x80u) != 0u) {
        sound_play_sample_pitch(11u, 128u);
        sound_play_sample_pitch(11u, 128u);
        menu = front_navigation_current;
        table = menu->actions;
        callback = table[offset / 8].callback;
        if (callback->action != NULL)
            callback->action();
        else
            (void)callback->value();
        front_store_screen_action((sint16)front_flow.selected_screen, (sint16)front_flow.selected_action);
        table = front_navigation_current->actions;
        screen = (sint16)front_flow.selected_screen;
        value = table[offset / 8].next_screen;
        front_flow.screen_changed = (uint16)((uint32)(screen != (sint32)value));
        menu = front_navigation_current;
        front_flow.navigation_enabled = (uint16)(1u);
        front_flow.accept_enabled = (uint16)(1u);
        front_flow.transition_pending = (uint16)(1u);
        value = menu->actions[offset / 8].next_screen;
        front_flow.closing = (uint16)(1u);
        w_u32(0x800F6FE8u, 1u);
        front_flow.selected_screen = (uint16)(value);
    } else if (r_u32(0x800F6FE0u) == 0u) {
        sound_play_sample_pitch(11u, 128u);
        sound_play_sample_pitch(11u, 128u);
        front_store_screen_action((sint16)front_flow.selected_screen, 31);
        menu = front_navigation_current;
        screen = (sint16)front_flow.selected_screen;
        value = menu->back_screen;
        front_flow.screen_changed = (uint16)((uint32)(screen != (sint32)value));
        menu = front_navigation_current;
        front_flow.navigation_enabled = (uint16)(1u);
        front_flow.accept_enabled = (uint16)(1u);
        front_flow.transition_pending = (uint16)(1u);
        value = menu->back_screen;
        front_flow.closing = (uint16)(1u);
        front_flow.selected_screen = (uint16)(value);
    }
    w_u32(0x800F6FE0u, r_u32(0x800F6FE0u) - 1u);
}

void front_update_sound_options_menu(void)
{
    PSX_RECT rectangle;
    sint32 option;
    sint32 progress;
    sint32 voice;
    uint32 color;
    uint32 value;
    uint32 counter;
    uint32 base;
    uint32 mode;
    uint32 direction;
    uint32 sample;
    uint32 flags;
    uint32 texture;
    uint32 text_x;
    FUNCTION_MARKER(0x800A7D94, "FRONT.OVL");
    option = (sint16)front_flow.selected_action - 31;
    front_font.bank = 0x154u;
    color = 0x404040u;
    if (option == 0) {
        if (front_sound_options.previous_option != 0u) {
            base = r_u32(0x800FB0E8u);
            stream_request_position(base + 0x160u, r_u32(base + 0x164u), r_u32(base + 0x16Cu));
        }
        color = 0x808080u;
        if ((frame_buttons.held & 0x8000u) != 0u) {
            value = front_sound_options.level[0];
            if ((sint32)value > 0)
                front_sound_options.level[0] = (uint32)(value - 1u);
        }
        if ((frame_buttons.held & 0x2000u) != 0u) {
            value = front_sound_options.level[0];
            if ((sint32)value < 255)
                front_sound_options.level[0] = (uint32)(value + 1u);
        }
    }
    rectangle.x = 40;
    rectangle.y = 115;
    rectangle.w = 350;
    rectangle.h = 0;
    front_draw_colored_text_native(front_sound_options.labels[0], 40u, 100u, color);
    progress = (sint32)(front_sound_options.level[0] * 1000u) / 255;
    front_draw_volume_bar(0x1B5u, &rectangle, color, progress);
    color = 0x404040u;
    if (option == 1) {
        if (front_sound_options.previous_option != 1u)
            stream_cancel_current();
        color = 0x808080u;
        if ((frame_buttons.held & 0x8000u) != 0u) {
            value = front_sound_options.level[1];
            if ((sint32)value > 0) {
                counter = front_sound_options.effects_changes;
                front_sound_options.level[1] = (uint32)(value - 1u);
                front_sound_options.effects_changes = (uint32)(counter + 1u);
            }
        }
        if ((frame_buttons.held & 0x2000u) != 0u) {
            value = front_sound_options.level[1];
            if ((sint32)value < 255) {
                counter = front_sound_options.effects_changes;
                front_sound_options.level[1] = (uint32)(value + 1u);
                front_sound_options.effects_changes = (uint32)(counter + 1u);
            }
        }
        if (front_sound_options.effects_changes == 15u) {
            sound_play_sample_pitch(10u, 128u);
            sound_play_sample_pitch(10u, 128u);
            sound_play_sample_pitch(10u, 128u);
            sound_play_sample_pitch(10u, 128u);
            front_sound_options.effects_changes = (uint32)(0u);
        }
    }
    rectangle.x = 40;
    rectangle.y = 165;
    front_draw_colored_text_native(front_sound_options.labels[1], 40u, 150u, color);
    progress = (sint32)(front_sound_options.level[1] * 1000u) / 255;
    front_draw_volume_bar(0x1B5u, &rectangle, color, progress);
    color = 0x404040u;
    if (option == 2) {
        if (front_sound_options.previous_option != 2u)
            front_request_options_audio();
        color = 0x808080u;
        if ((frame_buttons.held & 0x8000u) != 0u) {
            value = front_sound_options.level[2];
            if ((sint32)value > 0)
                front_sound_options.level[2] = (uint32)(value - 1u);
        }
        if ((frame_buttons.held & 0x2000u) != 0u) {
            value = front_sound_options.level[2];
            if ((sint32)value < 255)
                front_sound_options.level[2] = (uint32)(value + 1u);
        }
    }
    rectangle.x = 40;
    rectangle.y = 215;
    front_draw_colored_text_native(front_sound_options.labels[2], 40u, 200u, color);
    progress = (sint32)(front_sound_options.level[2] * 1000u) / 255;
    front_draw_volume_bar(0x1B5u, &rectangle, color, progress);
    color = 0x404040u;
    if (option == 3) {
        if (front_sound_options.previous_option != 3u)
            stream_cancel_current();
        color = 0x808080u;
        for (direction = 0u; direction < 2u; ++direction) {
            if ((frame_buttons.pressed & (direction == 0u ? 0x8000u : 0x2000u)) == 0u)
                continue;
            value = front_sound_options.output_index;
            if (direction == 0u ? (sint32)value <= 0 : (sint32)value >= 2)
                continue;
            base = sound_frontend.voice[0];
            front_sound_options.output_index = (uint32)(direction == 0u ? value - 1u : value + 1u);
            sound_stop_voice(base);
            sound_tick();
            sound_stop_voice(sound_frontend.voice[1]);
            sound_tick();
            value = front_sound_options.output_index;
            if (value <= 2u) {
                mode = 1u << value;
                audio_settings.output = (uint16)(mode);
                sound_select_mode(mode);
            }
            sample = (uint32)sound_sample_handles[6];
            flags = sound_control.default_flags;
            voice = sound_reserve_voice((sint32)sample, 50u, 15, 15, 0x100u, flags);
            sample = (uint32)sound_sample_handles[6];
            flags = sound_control.default_flags;
            sound_frontend.voice[0] = (uint32)((uint32)voice);
            voice = sound_reserve_voice((sint32)sample, 50u, 15, 15, 0x89u, flags);
            sound_frontend.voice[1] = (uint32)((uint32)voice);
            sound_play_sample_pitch(10u, 128u);
            sound_play_sample_pitch(10u, 128u);
        }
    }
    front_font.bank = 0x154u;
    rectangle.y = 250;
    rectangle.x = 40;
    rectangle.w = 100;
    front_draw_colored_text_native(front_sound_options.labels[3], 40u, 250u, color);
    text_x = front_sound_options.text_x[0];
    front_font.bank = 0xFDu;
    rectangle.y = (sint16)((uint16)rectangle.y + 15u);
    front_draw_colored_text_native(front_sound_options.labels[5], text_x, (uint32)((sint32)rectangle.y + 4), color);
    texture = front_sound_options.output_index == 0u ? 0x1B5u : 0x1B8u;
    front_draw_left_frame(texture, &rectangle, color);
    text_x = front_sound_options.text_x[1];
    rectangle.x = 165;
    front_draw_colored_text_native(front_sound_options.labels[6], text_x, (uint32)((sint32)rectangle.y + 4), color);
    texture = front_sound_options.output_index == 1u ? 0x1AFu : 0x1B2u;
    front_draw_middle_frame(texture, &rectangle, color);
    text_x = front_sound_options.text_x[2];
    rectangle.x = 290;
    front_draw_colored_text_native(front_sound_options.labels[7], text_x, (uint32)((sint32)rectangle.y + 4), color);
    texture = front_sound_options.output_index == 2u ? 0x1AFu : 0x1B2u;
    front_draw_right_frame(texture, &rectangle, color);
    value = front_sound_options.level[0] << 7;
    base = front_sound_options.level[1];
    audio_settings.music = (uint16)(value);
    sound_set_level(base);
    value = front_sound_options.level[2];
    front_sound_options.previous_option = (uint32)((uint32)option);
    audio_settings.voice = (uint16)(value << 7);
}

void front_snapshot_display_options(void)
{
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 mode;
    uint32 selected_mode;
    FUNCTION_MARKER(0x800A7608, "FRONT.OVL");
    first = r_u32(0x800F6F9Cu);
    second = r_u32(0x800F6FACu);
    third = r_u32(0x800F6FB0u);
    mode = video_standard;
    selected_mode = r_u32(0x800F6FBCu);
    display_options.view_mode = (uint16)first;
    display_options.messages = (uint16)second;
    display_options.chapter_movies = (uint16)third;
    w_u32(0x800F6FE4u, mode);
    if (selected_mode != 0u)
        front_select_pal_display();
    else
        front_select_ntsc_display();
    w_u32(0x800F6FE8u, 0u);
}

void front_initialize_display_confirmation(void)
{
    char text[104];
    uint32 mode;
    uint32 labels;
    uint32 first;
    uint32 second;
    uint32 width;
    FUNCTION_MARKER(0x800A7670, "FRONT.OVL");
    mode = video_standard;
    front_flow.navigation_enabled = (uint16)(0u);
    w_u32(0x800F6FE0u, mode != 0u ? 750u : 900u);
    labels = r_u32(0x800F6F98u);
    front_font.bank = 0x53u;
    first = r_u32(labels + 0x30u);
    second = r_u32(labels + 0x34u);
    sprintf(text, "%s000%s", front_display_option_string(first), front_display_option_string(second));
    width = front_text_width_native(text);
    w_u32(0x800F6FC8u, width);
}

void front_restore_display_options(void)
{
    FUNCTION_MARKER(0x800A79D8, "FRONT.OVL");
    front_configure_layer(0u, 0u, 0xA9u);
    if (r_u32(0x800F6FE8u) == 0u) {
        if (r_u32(0x800F6FE4u) != 0u)
            front_select_pal_display();
        else
            front_select_ntsc_display();
    }
}

void front_initialize_sound_options_menu(void)
{
    sint32 music;
    sint32 effects;
    sint32 voice;
    sint32 output;
    const char *const *labels;
    uint32 width;
    uint32 half_width;
    uint32 base;
    sint32 screen;
    FUNCTION_MARKER(0x800A7A40, "FRONT.OVL");
    front_configure_layer(1u, 1u, 0xA8u);
    stream_clear_queue();
    front_sound_options.labels = front_sound_option_text;
    music = (sint16)audio_settings.music;
    effects = (sint16)audio_settings.effects;
    voice = (sint16)audio_settings.voice;
    output = (sint16)audio_settings.output;
    front_sound_options.saved[0] = (uint32)((uint32)music);
    front_sound_options.saved[1] = (uint32)((uint32)effects);
    front_sound_options.saved[2] = (uint32)((uint32)voice);
    front_sound_options.saved[3] = (uint32)((uint32)output);
    front_sound_options.level[0] = (uint32)((uint32)(music / 128));
    front_sound_options.level[1] = (uint32)((uint32)effects);
    front_sound_options.level[2] = (uint32)((uint32)(voice / 128));
    if (output == 1)
        front_sound_options.output_index = (uint32)(0u);
    else if (output == 2)
        front_sound_options.output_index = (uint32)(1u);
    else if (output == 4)
        front_sound_options.output_index = (uint32)(2u);
    labels = front_sound_options.labels;
    front_font.bank = 0xFDu;
    width = front_text_width_native(labels[5]);
    half_width = (uint32)((sint32)(width + (width >> 31)) >> 1);
    labels = front_sound_options.labels;
    front_sound_options.text_x[0] = (uint32)(90u - half_width);
    width = front_text_width_native(labels[6]);
    half_width = (uint32)((sint32)(width + (width >> 31)) >> 1);
    labels = front_sound_options.labels;
    front_sound_options.text_x[1] = (uint32)(215u - half_width);
    width = front_text_width_native(labels[7]);
    half_width = (uint32)((sint32)(width + (width >> 31)) >> 1);
    front_sound_options.text_x[2] = (uint32)(340u - half_width);
    disc_wait_stream();
    screen = (sint16)front_flow.selected_action;
    if (screen == 31) {
        base = r_u32(0x800FB0E8u);
        stream_request_position(base + 0x160u, r_u32(base + 0x164u), r_u32(base + 0x16Cu));
    } else if (screen == 33) {
        front_request_options_audio();
    }
}

void front_noop_5700(void)
{
    FUNCTION_MARKER(0x800A5700, "FRONT.OVL");
}

void front_noop_68a0(void)
{
    FUNCTION_MARKER(0x800A68A0, "FRONT.OVL");
}

void front_noop_6bb0(void)
{
    FUNCTION_MARKER(0x800A6BB0, "FRONT.OVL");
}

void front_clear_password_confirmation(void)
{
    FUNCTION_MARKER(0x800A6BB8, "FRONT.OVL");
    front_flow.navigation_enabled = (uint16)(0u);
}

void front_commit_screen_position(void)
{
    uint32 x;
    uint32 y;
    uint32 mode;
    FUNCTION_MARKER(0x800A6C04, "FRONT.OVL");
    x = r_u32(0x800F6FCCu);
    y = r_u32(0x800F6FD0u);
    mode = video_standard;
    video_origin.x = (sint32)(x);
    video_origin.y = (sint32)(y);
    if (mode != 0u) {
        video_saved_origin[VIDEO_PAL].x = (sint32)(x);
        video_saved_origin[VIDEO_PAL].y = (sint32)(y);
    } else {
        video_saved_origin[VIDEO_NTSC].x = (sint32)(x);
        video_saved_origin[VIDEO_NTSC].y = (sint32)(y);
    }
}

void front_initialize_screen_position_menu(void)
{
    uint32 x;
    uint32 y;
    uint32 labels;
    uint32 width;
    uint32 half_width;
    FUNCTION_MARKER(0x800A6C64, "FRONT.OVL");
    front_configure_layer(0u, 4u, 0xA9u);
    front_configure_layer(1u, 1u, 0xA8u);
    w_u16(0x800F6FD8u, 30u);
    w_u16(0x800F6FD4u, 30u);
    x = (uint32)video_origin.x;
    y = (uint32)video_origin.y;
    labels = r_u32(0x800F6F98u);
    w_u16(0x800F6FD6u, 8u);
    front_font.bank = 0x53u;
    w_u32(0x800F6FCCu, x);
    w_u32(0x800F6FD0u, y);
    width = front_text_width(r_u32(labels + 0x38u));
    half_width = (uint32)((sint32)(width + (width >> 31)) >> 1);
    w_u32(0x800F6FC8u, 320u - half_width);
}

void front_update_screen_position_menu(void)
{
    DISPENV environment;
    uint32 labels;
    uint32 text_x;
    uint32 buttons;
    uint32 repeat;
    uint32 value;
    FUNCTION_MARKER(0x800A6D18, "FRONT.OVL");
    if (!gpu_get_display_env(&environment))
        abort();
    labels = r_u32(0x800F6F98u);
    text_x = r_u32(0x800F6FC8u);
    front_font.bank = 0x53u;
    front_draw_colored_text(r_u32(labels + 0x38u), text_x, 200u, 0x808080u);
    buttons = frame_buttons.pressed;
    repeat = buttons;
    if (buttons == 0u) {
        value = r_u16(0x800F6FD4u) - 1u;
        w_u16(0x800F6FD4u, value);
        repeat = 0u;
        if ((uint16)value == 0u) {
            value = r_u16(0x800F6FD6u);
            repeat = frame_buttons.held;
            w_u16(0x800F6FD4u, value);
        }
    } else {
        w_u16(0x800F6FD4u, r_u16(0x800F6FD8u));
    }
    if ((repeat & 0x8000u) != 0u) {
        value = r_u32(0x800F6FCCu);
        if ((sint32)value > 0)
            w_u32(0x800F6FCCu, value - 1u);
    }
    if ((repeat & 0x2000u) != 0u) {
        value = r_u32(0x800F6FCCu);
        if ((sint32)value < 40)
            w_u32(0x800F6FCCu, value + 1u);
    }
    if ((repeat & 0x1000u) != 0u) {
        value = r_u32(0x800F6FD0u);
        if ((sint32)value > 0)
            w_u32(0x800F6FD0u, value - 1u);
    }
    if ((repeat & 0x4000u) != 0u) {
        value = r_u32(0x800F6FD0u);
        if ((sint32)value < 32)
            w_u32(0x800F6FD0u, value + 1u);
    }
    environment.screen.x = (sint16)r_u32(0x800F6FCCu);
    environment.screen.y = (sint16)r_u32(0x800F6FD0u);
    PutDispEnv(&environment);
}

void front_draw_mission_briefing(void)
{
    uint32 packet;
    uint32 next;
    uint32 size;
    uint32 height;
    uint32 width;
    uint32 remaining;
    uint32 table;
    uint32 step;
    sint32 current;
    sint32 maximum;
    uint16 clut;
    uint16 page;
    FUNCTION_MARKER(0x800A5718, "FRONT.OVL");
    packet = r_u32(0x801132B8u);
    SetSprt((SPRT *)psx_addr(packet, 20u));
    w_u16(packet + 8u, 20u);
    size = r_u16(0x800F3160u);
    w_u8(packet + 12u, 64u);
    w_u16(packet + 10u, size + 120u);
    w_u8(packet + 13u, r_u16(0x800F3160u));
    width = r_u16(0x800F3100u) << 2;
    w_u16(packet + 16u, width > 191u ? 191u : width);
    size = r_u16(0x800F3160u);
    height = r_u16(0x800F3102u);
    w_u16(packet + 18u, height - size * 2u);
    clut = GetClut(896, 506);
    w_u16(packet + 14u, clut);
    SetShadeTex((SPRT *)psx_addr(packet, 20u), 1);
    next = packet + 20u;
    table = r_u32(0x801132BCu);
    AddPrim(psx_addr(table, 4u), psx_addr(packet, 20u));
    w_u32(0x801132B8u, next);
    page = GetTPage(0, 1, 912, 256);
    SetDrawMode((DR_MODE *)psx_addr(next, 12u), 0, 1, page, NULL);
    table = r_u32(0x801132BCu);
    AddPrim(psx_addr(table, 4u), psx_addr(next, 12u));
    next += 12u;
    w_u32(0x801132B8u, next);
    if (width > 191u) {
        packet = next;
        SetSprt((SPRT *)psx_addr(packet, 20u));
        w_u16(packet + 8u, 211u);
        size = r_u16(0x800F3160u);
        w_u8(packet + 12u, 0u);
        w_u16(packet + 10u, size + 120u);
        remaining = width - 192u;
        w_u8(packet + 13u, r_u16(0x800F3160u));
        w_u16(packet + 16u, remaining < 256u ? remaining : 255u);
        size = r_u16(0x800F3160u);
        height = r_u16(0x800F3102u);
        w_u16(packet + 18u, height - size * 2u);
        clut = GetClut(896, 506);
        w_u16(packet + 14u, clut);
        SetShadeTex((SPRT *)psx_addr(packet, 20u), 1);
        next = packet + 20u;
        table = r_u32(0x801132BCu);
        AddPrim(psx_addr(table, 4u), psx_addr(packet, 20u));
        w_u32(0x801132B8u, next);
        page = GetTPage(0, 1, 960, 256);
        SetDrawMode((DR_MODE *)psx_addr(next, 12u), 0, 1, page, NULL);
        table = r_u32(0x801132BCu);
        AddPrim(psx_addr(table, 4u), psx_addr(next, 12u));
        next += 12u;
        w_u32(0x801132B8u, next);
    }
    if ((sint16)front_flow.menu_transition == 1) {
        current = r_s16(0x800F3160u);
        if (current > 0) {
            step = r_u16(0x800F3162u);
            w_u16(0x800F3160u, (uint32)current - step);
            current = r_s16(0x800F3160u);
        }
        if (current < 0)
            w_u16(0x800F3160u, 0u);
    } else {
        current = r_s16(0x800F3160u);
        maximum = r_u16(0x800F3102u) >> 1;
        if (current < maximum) {
            step = r_u16(0x800F3164u);
            w_u16(0x800F3160u, (uint32)current + step);
        }
        current = r_s16(0x800F3160u);
        if (maximum < current)
            w_u16(0x800F3160u, (uint32)maximum);
    }
}

void front_commit_control_axis_calibration(void)
{
    FUNCTION_MARKER(0x800A52C8, "FRONT.OVL");
    front_apply_control_axis_calibration();
}

uint32 front_retain_control_viewer(void)
{
    FUNCTION_MARKER(0x800A52E8, "FRONT.OVL");
    w_u8(0x800BC810u, 1u);
    return 1u;
}

void front_reset_mission_briefing(void)
{
    uint32 state;
    uint32 size;
    sint32 transition;
    FUNCTION_MARKER(0x800A5638, "FRONT.OVL");
    state = r_u32(0x800BD374u);
    if (state == 0u)
        front_configure_layer(1u, 3u, 0xA8u);
    else
        w_u32(0x800BD374u, 0u);
    front_configure_layer(0u, 0u, 0xA9u);
    transition = (sint16)front_flow.menu_transition;
    w_u32(0x800BD370u, 1u);
    if (transition == 0) {
        size = r_u16(0x800F3102u);
        front_flow.menu_transition = (uint16)(1u);
        w_u16(0x800F3160u, size >> 1);
        w_u16(0x800F3162u, size / 40u);
        w_u16(0x800F3164u, size / 15u);
    }
}

void front_initialize_mission_briefing(void)
{
    uint32 state;
    uint32 record;
    uint32 base;
    FUNCTION_MARKER(0x800A5380, "FRONT.OVL");
    front_flow.transition_pending = (uint16)(0u);
    front_configure_layer(1u, 0xFFFFFFFFu, 0xA8u);
    state = r_u32(0x800BD370u);
    w_u32(0x800BD374u, 1u);
    w_u32(0x80113218u, state);
    if (state == 0u) {
        w_u32(0x800FB0F8u, video_standard != 0u ? 550u : 660u);
        if ((sint16)campaign_progress.checkpoint.chapter < 2 && (sint16)campaign_progress.checkpoint.mission < 2)
            record = 0x1C0u;
        else
            record = 0x610u;
        base = r_u32(0x800FB0E8u);
        stream_request_segments(base + record, r_u32(base + record + 4u), r_u32(base + record + 12u), &audio_settings.voice, 1, 0u, NULL);
    }
    if (campaign_stats.ticks == 0u)
        front_menu.action_state[3] = (uint8)(1u);
    if (cheat_enabled[1] == 0u)
        front_menu.action_state[4] = (uint8)(2u);
    front_reset_mission_briefing();
}

void front_update_mission_briefing(void)
{
    uint32 timer;
    uint32 base;
    FUNCTION_MARKER(0x800A54CC, "FRONT.OVL");
    if (r_u32(0x80113218u) == 0u) {
        timer = r_u32(0x800FB0F8u);
        if ((sint32)timer > 0) {
            --timer;
            w_u32(0x800FB0F8u, timer);
            if (timer == 0u) {
                base = r_u32(0x800FB0E8u);
                stream_request_segments(base + 0x5F8u, r_u32(base + 0x5FCu), r_u32(base + 0x604u), &audio_settings.voice, 1, 0u, NULL);
            }
        }
    }
    front_draw_mission_briefing();
}

void front_select_mission_briefing_text(void)
{
    uint32 table;
    uint32 source;
    uint32 destination;
    uint32 length;
    uint32 offset;
    sint32 mode;
    FUNCTION_MARKER(0x800A5548, "FRONT.OVL");
    if ((sint16)campaign_progress.checkpoint.chapter >= 91)
        w_u32(0x800F3150u, 1u);
    if (r_u32(0x800F3150u) == 1u) {
        offset = 0x24u;
    } else {
        mode = (sint16)campaign_progress.current.chapter;
        if (mode >= 2 || (mode == 1 && (sint16)campaign_progress.current.mission >= 2))
            offset = 0x20u;
        else
            offset = 0x1Cu;
    }
    table = r_u32(0x800FB0F4u);
    destination = r_u32(table + 4u);
    source = r_u32(table + offset);
    length = 0u;
    while (r_u8(source + length) != 0u)
        ++length;
    strcpy((char *)psx_addr(destination, (size_t)length + 1u), (const char *)psx_addr(source, (size_t)length + 1u));
    front_reset_mission_briefing();
    if (campaign_stats.ticks == 0u)
        front_menu.action_state[1] = (uint8)(1u);
}

void front_draw_control_axis_marker(const CONTROL_AXIS_MARKER *marker, uint32 phase)
{
    uint32 factor;
    uint32 red;
    uint32 green;
    uint32 blue;
    uint32 packet;
    POLY_FT4 *quad;
    const ATLAS_ENTRY *atlas;
    uint32 shift;
    uint32 width;
    uint32 height;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 fourth;
    uint32 table;
    sint32 depth;
    uint16 clut;
    uint16 page;
    FUNCTION_MARKER(0x800A4734, "FRONT.OVL");
    if (front_control_view.device_changed == 1u)
        return;
    factor = phase & 63u;
    if (factor > 32u)
        factor = 64u - factor;
    red = (marker->red * factor) >> 5;
    green = (marker->green * factor) >> 5;
    blue = (marker->blue * factor) >> 5;
    packet = r_u32(0x801132B8u);
    atlas = &texture_atlas[marker->texture];
    depth = atlas->depth;
    width = (uint32)atlas->width;
    height = (uint32)atlas->height - 1u;
    shift = (2u - (uint32)depth) & 31u;
    width = (width << shift) - 1u;
    quad = (POLY_FT4 *)psx_addr(packet, sizeof(POLY_FT4));
    SetPolyFT4(quad);
    SetSemiTrans(quad, 1);
    quad->p[0].xy.x = (sint16)(marker->x);
    quad->p[0].xy.y = (sint16)(marker->y);
    quad->p[1].xy.x = (sint16)((marker->x) + width);
    quad->p[1].xy.y = (sint16)(marker->y);
    quad->p[2].xy.x = (sint16)(marker->x);
    quad->p[2].xy.y = (sint16)((marker->y) + height);
    quad->p[3].xy.x = (sint16)((marker->x) + width);
    quad->p[3].xy.y = (sint16)((marker->y) + height);
    quad->p[0].uv.u = (uint8)(((uint16)atlas->x & 63u) << shift);
    quad->p[0].uv.v = (uint8)((uint16)atlas->y);
    first = quad->p[0].uv.u;
    second = quad->p[0].uv.v;
    quad->p[1].uv.u = (uint8)(first + width);
    first = quad->p[0].uv.u;
    quad->p[2].uv.v = (uint8)(second + height);
    second = quad->p[0].uv.v;
    third = quad->p[1].uv.u;
    fourth = quad->p[2].uv.v;
    quad->p[2].uv.u = (uint8)(first);
    quad->p[1].uv.v = (uint8)(second);
    quad->p[3].uv.u = (uint8)(third);
    quad->p[3].uv.v = (uint8)(fourth);
    if (marker->flip_x != 0u) {
        first = quad->p[0].uv.u;
        second = quad->p[1].uv.u;
        third = quad->p[3].uv.u;
        quad->p[1].uv.u = (uint8)(first);
        fourth = quad->p[2].uv.u;
        quad->p[0].uv.u = (uint8)(second);
        quad->p[2].uv.u = (uint8)(third);
        quad->p[3].uv.u = (uint8)(fourth);
    }
    if (marker->flip_y != 0u) {
        first = quad->p[0].uv.v;
        second = quad->p[2].uv.v;
        third = quad->p[3].uv.v;
        quad->p[2].uv.v = (uint8)(first);
        fourth = quad->p[1].uv.v;
        quad->p[0].uv.v = (uint8)(second);
        quad->p[1].uv.v = (uint8)(third);
        quad->p[3].uv.v = (uint8)(fourth);
    }
    clut = GetClut(atlas->clut_x, atlas->clut_y);
    quad->p[0].attr = (uint16)(clut);
    page = GetTPage(depth, 1, atlas->x, atlas->y);
    quad->p[1].attr = (uint16)(page);
    quad->rgbc.r = (uint8)(red);
    quad->rgbc.g = (uint8)(green);
    quad->rgbc.b = (uint8)(blue);
    table = r_u32(0x801132BCu);
    w_u32(0x801132B8u, packet + 40u);
    AddPrim(psx_addr(table, 4u), quad);
}

uint32 front_prepare_control_axis_marker(CONTROL_AXIS_MARKER *marker, uint32 index)
{
    uint32 mode;
    uint32 type;
    uint32 table = 0u;
    uint32 source = 0u;
    uint32 offset = 0u;
    uint32 value;
    FUNCTION_MARKER(0x800A49FC, "FRONT.OVL");
    mode = front_control_view.calibration_step;
    if (mode <= 2u) {
        type = controllers.current[0].type;
        if (mode == 0u) {
            if (type == 0x53u)
                table = 0x800BD304u;
            else if (type == 0x73u)
                table = 0x800BD2FCu;
        } else if (mode == 1u) {
            if (type == 0x53u)
                table = 0x800BD32Cu;
            else if (type == 0x73u)
                table = 0x800BD30Cu;
        } else {
            if (type == 0x53u)
                table = 0x800BD354u;
            else if (type == 0x73u)
                table = 0x800BD34Cu;
        }
        if (table != 0u)
            source = table + (index & 255u) * 8u;
    }
    if (front_control_view.axis_pair == 1u)
        offset = r_u16(source + 4u);
    marker->blue = 128u;
    marker->green = 128u;
    marker->red = 0u;
    marker->texture = 483;
    value = r_u16(source) + offset;
    marker->x = (uint16)value;
    marker->y = r_u16(source + 2u);
    marker->flip_x = r_u8(source + 6u);
    marker->flip_y = r_u8(source + 7u);
    return marker->flip_y;
}

void front_draw_control_axis_mode(void)
{
    uint32 type;
    uint32 mode;
    uint32 offset;
    FUNCTION_MARKER(0x800A4B64, "FRONT.OVL");
    type = controllers.current[0].type;
    front_font.bank = 0xFDu;
    if (type != 0x53u && type != 0x73u)
        return;
    mode = front_control_view.axis_pair;
    if (mode > 1u)
        return;
    offset = type == 0x53u ? 0x44u : 0x3Cu;
    front_draw_colored_text_native(front_control_labels[offset / 4u + mode], 46u, 100u, 0x808080u);
}

void front_draw_centered_control_label(uint32 y, uint32 index, uint32 color)
{
    uint32 offset;
    const char *text;
    uint32 width;
    uint32 half_width;
    FUNCTION_MARKER(0x800A4C6C, "FRONT.OVL");
    offset = (uint32)((sint32)(sint16)index * 4);
    front_font.bank = 0xFDu;
    text = front_control_labels[offset / 4u];
    width = front_text_width_native(text);
    text = front_control_labels[offset / 4u];
    half_width = (uint32)((sint32)(width + (width >> 31)) >> 1);
    front_draw_colored_text_native(text, 320u - half_width, (uint32)(sint32)(sint16)y, (uint32)(sint32)(sint16)color);
}

uint32 front_control_calibration_buttons(void)
{
    uint32 type;
    FUNCTION_MARKER(0x800A4D04, "FRONT.OVL");
    type = controllers.current[0].type;
    if (type == 0x73u)
        return frame_buttons.pressed & 15u;
    if (type == 0x53u)
        return frame_buttons.pressed & 0x40u;
    return 0u;
}

void front_initialize_control_axis_calibration(void)
{
    const CONTROLLER_BINDINGS *bindings;
    uint32 type;
    sint32 preset;
    FUNCTION_MARKER(0x800A4440, "FRONT.OVL");
    front_configure_layer(0u, 0xFFFFFFFFu, 0xA9u);
    front_configure_layer(1u, 1u, 0xA8u);
    bindings = controllers.active;
    type = controllers.current[0].type;
    front_flow.accept_enabled = (uint16)(0u);
    front_control_view.device_changed = 0u;
    front_control_view.calibration_step = 1u;
    front_control_view.samples[0].captured = 0u;
    front_control_view.samples[1].captured = 0u;
    front_control_view.axis_pair = 0u;
    front_control_view.calibrating = bindings;
    if (type == 0x53u) {
        XASSERT(bindings != NULL);
        preset = (sint16)bindings->preset;
        if (preset == 0 || preset == 2)
            front_control_view.axis_pair = 1u;
    }
}

void front_apply_control_axis_calibration(void)
{
    uint32 limit;
    uint32 group;
    const CALIBRATION_PAIR *record;
    CONTROLLER_AXIS *axes;
    uint32 x;
    uint32 y;
    sint32 span_x;
    sint32 span_y;
    sint32 extent;
    FUNCTION_MARKER(0x800A44F0, "FRONT.OVL");
    limit = controllers.current[0].type == 0x53u ? 16u : 25u;
    for (group = 0u; group < 2u; ++group) {
        record = &front_control_view.samples[group];
        if (record->captured == 0u)
            continue;
        x = record->center_x;
        y = record->center_y;
        extent = (sint32)record->last_x - (sint32)x;
        if (extent < 0)
            extent = -extent;
        span_x = (sint32)limit - (sint32)x;
        if (span_x < 0)
            span_x = -span_x;
        if ((uint8)extent < (uint8)span_x)
            span_x = extent;
        span_y = (sint32)limit - (sint32)y;
        extent = (sint32)record->last_y - (sint32)y;
        if (span_y < 0)
            span_y = -span_y;
        if (extent < 0)
            extent = -extent;
        if ((uint8)extent < (uint8)span_y)
            span_y = extent;
        XASSERT(controllers.active != NULL);
        axes = &controllers.active->axis[group == 0 ? 2 : 0];
        axes[0].dead_zone = (uint8)limit;
        axes[0].center = (uint8)x;
        axes[0].limit = (uint8)span_x;
        axes[1].dead_zone = (uint8)limit;
        axes[1].center = (uint8)y;
        axes[1].limit = (uint8)span_y;
    }
}

void front_initialize_control_preset_menu(void)
{
    const CONTROLLER_BINDINGS *bindings;
    uint32 preset;
    FUNCTION_MARKER(0x800A3AE0, "FRONT.OVL");
    front_configure_layer(0u, 4u, 0xA9u);
    front_configure_layer(1u, 1u, 0xA8u);
    bindings = controllers.active;
    front_control_view.preset_motion = 0u;
    front_control_view.device_changed = 0u;
    XASSERT(bindings != NULL);
    preset = bindings->preset;
    controllers.disconnected = 0u;
    front_control_view.preset = (uint16)(preset);
}

void front_enable_control_model_draw(uint32 object)
{
    FUNCTION_MARKER(0x800A3B44, "FRONT.OVL");
    w_u32(object + 0x3Cu, 0x8002D2BCu);
    w_u16(object + 0x24Cu, 0u);
}

void front_create_control_viewer_objects(void)
{
    uint32 object;
    uint32 camera;
    uint32 value;
    uint32 z;
    FUNCTION_MARKER(0x800A3B58, "FRONT.OVL");
    object_update_all();
    object_initialize_pool();
    front_init_model_lighting();
    object = front_create_model_object(1, 0u, 0u, 0u, 0u);
    matrix_set_identity(object + 0x11Cu);
    w_u32(0x80040FDCu, object);
    w_u32(object + 0x40u, 0x8008FC10u);
    w_u32(object + 8u, 0u);
    w_u32(object + 0xCu, 0u);
    w_u32(object + 0x10u, 0u);
    w_u32(0x80040C94u, object);
    object = front_create_model_object(0, 0u, 0u, 0u, 0u);
    value = frame_number;
    w_u32(object + 0x3Cu, 0x8002493Cu);
    w_u32(object + 0x68u, 0u);
    w_u32(0x800BC6CCu, 0u);
    w_u32(object + 0x38u, 0x80090144u);
    w_u32(0x800FB80Cu, value);
    matrix_set_identity(object + 0x11Cu);
    camera = r_u32(0x80040FDCu);
    w_u32(object + 0x10u, 7500u);
    w_u32(object + 8u, 0u);
    w_u32(object + 0xCu, 0u);
    w_u32(object + 0x20u, 0u);
    w_u32(object + 0x24u, 0x200u);
    value = (uint32)r_s16(camera + 0x128u) * 75u;
    w_u32(object + 0xFCu, (uint32)((sint32)value >> 12));
    value = (uint32)r_s16(camera + 0x12Au) * 75u;
    w_u32(object + 0x100u, (uint32)((sint32)value >> 12));
    z = (uint32)r_s16(camera + 0x12Cu);
    w_u32(object + 0x40u, 0x800A3B44u);
    w_u32(object + 0x84u, 0xFFFFFFFCu);
    w_u32(object + 0xA8u, 0u);
    w_u32(object + 0xACu, 0u);
    w_u32(object + 0xB0u, 0u);
    w_u16(object + 0x24Cu, 360u);
    value = z * 75u;
    w_u32(object + 0x104u, (uint32)((sint32)value >> 12));
    w_u32(0x800F6F9Cu, object);
}

uint32 front_prepare_control_model_bundle(const char *name)
{
    uint32 row;
    sint32 column;
    uint32 result;
    FUNCTION_MARKER(0x800AE4E0, "FRONT.OVL");
    w_u32(0x80031454u, 0u);
    for (row = 0u; row < 64u; ++row) {
        for (column = 31; column >= 0; --column)
        {
            w_u16(0x80057B50u + row * 64u + (uint32)column * 2u, 0u);
        }
    }
    for (column = 0; column < 6; ++column)
    {
        w_u16(0x80042946u + (uint32)column * 2u, 640u);
    }
    for (column = 0; column < 10; ++column) {
        table_clear_column((uint32)column);
        table_clear_column((uint32)column + 16u);
    }
    for (column = 21; column <= 27; ++column)
    {
        table_clear_column((uint32)column);
    }
    front_allocate_model_tables();
    for (column = FRONT_MODEL_CAPACITY - 1; column >= 0; --column)
    {
        model_table.records[(uint32)column].mesh = 0;
    }
    result = front_load_model_bundle(name);
    front_preview.first_model = result;
    return result;
}

void front_initialize_control_viewer(void)
{
    uint32 type;
    FUNCTION_MARKER(0x800A3CE0, "FRONT.OVL");
    front_configure_layer(0u, 0u, 0xA9u);
    front_configure_layer(1u, 3u, 0xA8u);
    if (r_u8(0x800BC810u) == 0u) {
        video_view.width = (uint32)(320u);
        w_u32(0x800F6F98u, 8u);
        front_prepare_control_model_bundle("PADS.BND");
        front_create_control_viewer_objects();
        w_u32(0x800F6FD0u, 300u);
        front_control_view.diagram_offset = 400u;
        w_u32(0x800F6FCCu, 320u);
        front_control_view.selected = NULL;
        front_projection_distance = 1000u;
    }
    type = controllers.current[0].type;
    w_u8(0x800BC810u, 0u);
    front_menu.action_state[1] = (uint8)(type == 0x53u || type == 0x73u ? 0u : 1u);
    front_control_labels = front_control_label_text;
    front_select_control_viewer_device();
}

void front_release_control_viewer(void)
{
    uint32 retained;
    FUNCTION_MARKER(0x800A3E08, "FRONT.OVL");
    retained = r_u8(0x800BC810u);
    if (retained == 0u) {
        object_update_all();
        object_initialize_pool();
        front_free_preview_models();
    }
}

uint32 front_update_control_viewer_objects(void)
{
    uint32 object;
    uint32 value;
    uint32 rotated;
    uint32 callback;
    FUNCTION_MARKER(0x800A3E3C, "FRONT.OVL");
    object = object_pool.active_head;
    while (object != 0u) {
        value = r_u8(object + 0x26Cu) - 1u;
        w_u8(object + 0x26Cu, value);
        if ((value & 255u) == 0u) {
            rotated = 0u;
            callback = r_u32(object + 0x40u);
            psx_dispatch_guest_call(callback, 1u, object, 0u, 0u);
            w_u8(object + 0x26Cu, r_u8(object + 0x26Bu));
            if ((r_u32(object + 0x70u) & 0x100000u) != 0u) {
                if (r_u32(object + 0x20u) != 0u || r_u32(object + 0x24u) != 0u || r_u32(object + 0x28u) != 0u) {
                    front_apply_object_rotation(object);
                    rotated = 1u;
                    w_u32(object + 0x28u, 0u);
                    w_u32(object + 0x24u, 0u);
                    w_u32(object + 0x20u, 0u);
                }
                value = r_u16(object + 0x24Cu) - 1u;
                w_u16(object + 0x24Cu, value);
                if ((sint16)value <= 0 && rotated == 1u) {
                    matrix_normalize(object + 0x11Cu, 1u);
                    value = (uint32)random_between(30, 40);
                    w_u16(object + 0x24Cu, value);
                }
            } else if (r_u32(object + 0x20u) != r_u32(object + 0x2Cu) || r_u32(object + 0x24u) != r_u32(object + 0x30u) || r_u32(object + 0x28u) != r_u32(object + 0x34u)) {
                matrix_set_identity(object + 0x11Cu);
                front_apply_object_rotation(object);
            }
        }
        object = r_u32(object + 0x1D4u);
    }
    return object_flush_removed();
}

uint32 front_update_control_viewer_animation(void)
{
    sint32 state;
    uint32 object;
    uint32 value;
    uint32 row;
    uint32 column;
    uint32 element;
    sint32 delta;
    sint32 divisor;
    sint32 numerator;
    FUNCTION_MARKER(0x800A3418, "FRONT.OVL");
    state = (sint16)front_control_view.animation;
    if (state == 2) {
        object = r_u32(0x800F6F9Cu);
        value = r_u32(object + 0x20u);
        delta = (sint32)(0x1199u - value) / 10;
        w_u32(object + 0x20u, value + (uint32)delta);
        object = r_u32(0x800F6F9Cu);
        if (r_s32(object + 0x20u) >= 4096)
            w_u32(object + 0x20u, 4096u);
        value = front_projection_distance;
        delta = (sint32)(0x55Fu - value) / 10;
        value += (uint32)delta;
        front_projection_distance = value;
        if ((sint32)value >= 1250)
            front_projection_distance = 1250u;
        object = r_u32(0x800F6F9Cu);
        if (r_u32(object + 0x20u) == 4096u && front_projection_distance == 1250u) {
            front_control_view.animation = 3u;
            front_control_view.animation_delay = 15u;
        }
    } else if (state == 3) {
        value = front_control_view.animation_delay;
        front_control_view.animation_delay = value - 1u;
        if ((sint32)value <= 0)
            front_control_view.animation = 4u;
    } else if (state == 4) {
        value = front_projection_distance - 16u;
        front_projection_distance = value;
        if ((sint32)value < 1001) {
            front_projection_distance = 1000u;
            front_control_view.animation = 5u;
        }
    } else if (state == 5) {
        value = front_control_view.diagram_offset - 26u;
        front_control_view.diagram_offset = (uint16)(value);
        if ((sint16)value <= 0) {
            front_control_view.diagram_offset = 0u;
            front_control_view.animation = 0u;
        }
    }
    front_update_control_viewer_objects();
    object = r_u32(0x800F6F9Cu);
    if (r_u32(object + 0xA8u) == 0u) {
        matrix_set_identity(r_u32(0x800F6F9Cu) + 0x11Cu);
        front_apply_object_rotation(r_u32(0x800F6F9Cu));
        divisor = front_control_view.rotation_divisor;
        for (row = 0u; row < 3u; ++row) {
            for (column = 0u; column < 3u; ++column) {
                element = r_u32(0x800F6F9Cu) + 0x11Cu + row * 6u + column * 2u;
                numerator = (sint32)((uint32)r_s16(element) << 12);
                if (divisor == 0)
                    abort();
                w_u16(element, (uint32)(numerator / divisor));
            }
        }
    }
    camera_dispatch();
    camera_state.view.m[2][1] = 0;
    camera_state.view.m[2][0] = 0;
    camera_state.view.m[1][2] = 0;
    camera_state.view.m[1][0] = 0;
    camera_state.view.m[0][2] = 0;
    camera_state.view.m[0][1] = 0;
    camera_state.view.m[2][2] = 0x200;
    camera_state.view.m[1][1] = 0x200;
    camera_state.view.m[0][0] = 0x200;
    camera_state.view.t[0] = 0;
    camera_state.view.t[1] = 0;
    camera_state.view.t[2] = 0;
    return front_draw_viewer_objects();
}

static const CONTROLLER_BINDINGS digital_presets[PAD_PRESET_COUNT] = {
    {
        {0x8000, 0x2000, 0x1000, 0x4000, 1, 2, 4, 8, 128, 64, 16, 32, 1, 2, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
    {
        {0x8000, 0x2000, 0x1000, 0x4000, 4, 8, 1, 2, 128, 64, 16, 32, 4, 8, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
    {
        {0x8000, 0x2000, 0x1000, 0x4000, 4, 1, 8, 2, 128, 64, 16, 32, 4, 1, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
    {
        {0x8000, 0x2000, 0x1000, 0x4000, 1, 2, 4, 8, 32, 64, 16, 128, 1, 2, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
    {
        {0x8000, 0x2000, 0x1000, 0x4000, 128, 32, 64, 16, 2, 8, 1, 4, 128, 64, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0x1000, 0x4000, 0x8000, 0x2000, 4, 1, 128, 64, 16, 32, 8, 2, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
};

static const CONTROLLER_BINDINGS dual_analog_presets[PAD_PRESET_COUNT] = {
    {
        {0, 0, 0, 0, 1, 2, 4, 8, 32, 64, 16, 128, 1, 2, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 4, 8, 1, 2, 32, 64, 16, 128, 4, 8, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 4, 1, 8, 2, 32, 64, 16, 128, 4, 1, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 0, 0, 0, 0, 2, 8, 1, 4, 0x200, 0x400, 0},
        {{3, 0, 0, 0}, {4, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 1, 2, 0, 0, 0x200, 8, 0x400, 4, 1, 2, 0},
        {{0, 0, 0, 0}, {4, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 0, 0, 0, 0, 2, 8, 1, 4, 0x200, 0x400, 0},
        {{2, 0, 0, 0}, {1, 0, 0, 0}, {3, 0, 0, 0}, {4, 0, 0, 0}}, 0
    },
};

static const CONTROLLER_BINDINGS flight_stick_presets[PAD_PRESET_COUNT] = {
    {
        {0, 0, 0, 0, 0x8000, 0x2000, 2, 8, 16, 128, 32, 64, 0x5000, 0x5000, 0},
        {{2, 0, 0, 0}, {1, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 64, 32, 16, 128, 2, 1, 8, 4, 64, 32, 0},
        {{0, 0, 0, 0}, {0, 0, 0, 0}, {2, 0, 0, 0}, {1, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 0x8000, 0x2000, 0x4000, 0x1000, 8, 128, 2, 64, 16, 32, 0},
        {{2, 0, 0, 0}, {1, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 0, 0, 0, 0, 64, 128, 8, 1, 0x5000, 0x5000, 0},
        {{2, 0, 0, 0}, {1, 0, 0, 0}, {3, 0, 0, 0}, {4, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 0, 0, 4, 1, 16, 128, 32, 64, 0x5000, 0x5000, 0},
        {{2, 0, 0, 0}, {1, 0, 0, 0}, {3, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
    {
        {0, 0, 0, 0, 0, 0, 4, 8, 16, 128, 32, 64, 0x5000, 0x5000, 0},
        {{2, 0, 0, 0}, {1, 0, 0, 0}, {3, 0, 0, 0}, {0, 0, 0, 0}}, 0
    },
};

void front_select_control_viewer_device(void)
{
    uint32 object;
    CONTROLLER_BINDINGS *active;
    uint32 type;
    FUNCTION_MARKER(0x800A31A8, "FRONT.OVL");
    if (controllers.current[0].status != 0u) {
        object = r_u32(0x800F6F9Cu);
        front_control_view.device_type = 0xFFFFu;
        front_control_view.animation = 1u;
        front_control_view.selected = NULL;
        w_u32(object + 0xA8u, 0xFFFFFFFFu);
        front_control_view.diagram_offset = 400u;
        return;
    }
    active = controllers.active;
    if (front_control_view.selected == active)
        return;
    front_control_view.selected = active;
    type = controllers.current[0].type;
    front_control_view.animation = 2u;
    front_projection_distance = 250u;
    front_control_view.diagram_offset = 400u;
    front_control_view.device_type = (uint16)(type);
    if (active != NULL)
        front_control_view.preset = active->preset;
    w_u32(r_u32(0x800F6F9Cu) + 0x20u, 0u);
    type = controllers.current[0].type;
    if (type == 0x41u) {
        w_u32(r_u32(0x800F6F9Cu) + 0xA8u, 1u);
        w_u32(r_u32(0x800F6F9Cu) + 0x24u, 0x500u);
        w_u32(r_u32(0x800F6F9Cu) + 0x10u, 0x1E37u);
        w_u32(r_u32(0x800F6F9Cu) + 0x0Cu, 0u);
        front_control_view.presets = digital_presets;
        front_control_diagram = front_control_diagrams[0];
    } else if (type == 0x53u) {
        w_u32(r_u32(0x800F6F9Cu) + 0xA8u, 0u);
        w_u32(r_u32(0x800F6F9Cu) + 0x24u, 0x200u);
        w_u32(r_u32(0x800F6F9Cu) + 0x10u, 0x2AF8u);
        w_u32(r_u32(0x800F6F9Cu) + 0x0Cu, 20u);
        front_control_view.presets = flight_stick_presets;
        front_control_diagram = front_control_diagrams[2];
    } else if (type == 0x73u) {
        w_u32(r_u32(0x800F6F9Cu) + 0xA8u, 2u);
        w_u32(r_u32(0x800F6F9Cu) + 0x24u, 0x500u);
        w_u32(r_u32(0x800F6F9Cu) + 0x10u, 0x1E37u);
        w_u32(r_u32(0x800F6F9Cu) + 0x0Cu, 0u);
        front_control_view.presets = dual_analog_presets;
        front_control_diagram = front_control_diagrams[1];
    } else {
        object = r_u32(0x800F6F9Cu);
        front_control_view.presets = NULL;
        front_control_diagram = NULL;
        w_u32(object + 0xA8u, 0xFFFFFFFFu);
    }
}

uint32 front_copy_selected_card_file(void)
{
    FUNCTION_MARKER(0x800A27F0, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

void front_reset_card_action(void)
{
    uint32 first_changes;
    uint32 second_changes;
    FUNCTION_MARKER(0x800A1EE0, "FRONT.OVL");
    front_configure_layer(1u, 1u, 0xA8u);
    first_changes = r_u32(0x800F2D98u);
    second_changes = r_u32(0x800F2D9Cu);
    w_u32(0x8010D130u, 0u);
    front_flow.navigation_enabled = (uint16)(0u);
    w_u32(0x8010D148u, first_changes);
    w_u32(0x8010D14Cu, second_changes);
}

void front_update_card_selection_for_copy(void)
{
    FUNCTION_MARKER(0x800A25D4, "FRONT.OVL");
    w_u32(0x8010D118u, 3u);
    front_update_card_selection();
    w_u32(0x8010D118u, 0u);
}

void front_update_card_selection_for_browse(void)
{
    FUNCTION_MARKER(0x800A260C, "FRONT.OVL");
    w_u32(0x8010D118u, 4u);
    front_update_card_selection();
    w_u32(0x8010D118u, 0u);
}

void front_commit_loaded_settings(void)
{
    FUNCTION_MARKER(0x800A2644, "FRONT.OVL");
    if (r_u32(0x8010D124u) != 0u) {
        front_restore_settings(&front_settings.loaded);
        front_snapshot_settings();
    }
    w_u32(0x8010D124u, 0u);
}

sint32 front_erase_selected_card_file(void)
{
    FUNCTION_MARKER(0x800A296C, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

void front_update_card_delete_menu(void)
{
    uint32 state;
    uint32 port;
    uint32 slot;
    uint32 timer;
    uint32 labels;
    uint32 buttons;
    uint32 first_changes;
    uint32 second_changes;
    FUNCTION_MARKER(0x800A1F38, "FRONT.OVL");
    if (r_u32(0x8010D130u) != 0u) {
        port = r_u32(0x8010D11Cu);
        if (r_u8(0x800F2D8Cu + port) == 2u || r_u32(0x8010D148u + port * 4u) != r_u32(0x800F2D98u + port * 4u)) {
            front_flow.transition_pending = (uint16)(1u);
            w_u32(0x8010D130u, 0xFFFFFFFFu);
            w_u32(0x800F2D48u, 120u);
        }
    }
    second_changes = r_u32(0x800F2D9Cu);
    first_changes = r_u32(0x800F2D98u);
    w_u32(0x8010D14Cu, second_changes);
    state = r_u32(0x8010D130u);
    w_u32(0x8010D148u, first_changes);
    if (state == 0xFFFFFFFFu) {
        front_configure_layer(0u, 5u, 0xA9u);
        front_configure_layer(1u, 1u, 0xA8u);
        timer = r_u32(0x800F2D48u);
        front_font.bank = 0xFDu;
        timer -= 1u;
        w_u32(0x800F2D48u, timer);
        if (timer == 0u || (frame_buttons.pressed & 0x40u) != 0u) {
            sound_play_sample_pitch(11u, 128u);
            sound_play_sample_pitch(11u, 128u);
            buttons = frame_buttons.pressed;
            w_u32(0x8010D130u, 0u);
            frame_buttons.pressed = buttons & ~0x40u;
        } else {
            port = r_u32(0x8010D11Cu);
            labels = r_u32(0x8010D15Cu);
            front_draw_colored_text(r_u32(labels + (port == 0u ? 0x40u : 0x44u)), 44u, 136u, 0x808080u);
        }
    }
    state = r_u32(0x8010D130u);
    if (state == 0u) {
        front_configure_layer(0u, 0u, 0xA9u);
        front_configure_layer(1u, 1u, 0xA8u);
        w_u32(0x8010D118u, 3u);
        front_update_card_selection();
        buttons = frame_buttons.pressed;
        w_u32(0x8010D118u, 0u);
        if ((buttons & 0x40u) == 0u)
            return;
        port = r_u32(0x8010D11Cu);
        if (r_u8(0x800F2D8Cu + port) != 3u)
            return;
        slot = r_u32(0x8010D120u);
        port = r_u32(0x8010D11Cu);
        if (r_u8(0x800F7090u + (port << 13) + (slot << 9)) == 'E')
            return;
        sound_play_sample_pitch(11u, 128u);
        sound_play_sample_pitch(11u, 128u);
        front_flow.transition_pending = (uint16)(0u);
        w_u32(0x8010D130u, 1u);
        w_u32(0x800F2D48u, 18u);
    } else if (state == 1u) {
        front_configure_layer(0u, 0u, 0xA7u);
        front_configure_layer(1u, 1u, 0xA8u);
        labels = r_u32(0x8010D15Cu);
        front_font.bank = 0xFDu;
        front_draw_colored_text(r_u32(labels + 0x88u), 44u, 136u, 0x808080u);
        front_draw_card_entry(r_u32(0x8010D11Cu), r_u32(0x8010D120u), 52u, 166u);
        port = r_u32(0x8010D11Cu);
        front_font.bank = 0xFDu;
        labels = r_u32(0x8010D15Cu);
        front_draw_colored_text(r_u32(labels + (port == 0u ? 0x90u : 0x94u)), 44u, 194u, 0x808080u);
        buttons = frame_buttons.pressed;
        if ((buttons & 0x80u) != 0u) {
            sound_play_sample_pitch(11u, 128u);
            sound_play_sample_pitch(11u, 128u);
            w_u32(0x8010D130u, 2u);
            w_u32(0x800F2D48u, 18u);
        } else if ((buttons & 0x10u) != 0u) {
            sound_play_sample_pitch(11u, 128u);
            sound_play_sample_pitch(11u, 128u);
            front_flow.transition_pending = (uint16)(1u);
            w_u32(0x8010D130u, 0u);
        }
    } else if (state == 2u) {
        front_configure_layer(0u, 0xFFFFFFFFu, 0xA9u);
        front_configure_layer(1u, 0xFFFFFFFFu, 0xA8u);
        labels = r_u32(0x8010D15Cu);
        front_font.bank = 0xFDu;
        front_draw_colored_text(r_u32(labels + 0x8Cu), 44u, 136u, 0x808080u);
        front_draw_card_entry(r_u32(0x8010D11Cu), r_u32(0x8010D120u), 52u, 166u);
        port = r_u32(0x8010D11Cu);
        front_font.bank = 0xFDu;
        labels = r_u32(0x8010D15Cu);
        front_draw_colored_text(r_u32(labels + (port == 0u ? 0x98u : 0x9Cu)), 44u, 194u, 0x808080u);
        timer = r_u32(0x800F2D48u);
        if (timer != 0u) {
            w_u32(0x800F2D48u, timer - 1u);
            return;
        }
        front_refresh_card_status(r_u32(0x8010D11Cu));
        port = r_u32(0x8010D11Cu);
        if (r_u8(0x800F2D8Cu + port) == 2u || r_u32(0x8010D148u + port * 4u) != r_u32(0x800F2D98u + port * 4u)) {
            first_changes = r_u32(0x800F2D98u);
            second_changes = r_u32(0x800F2D9Cu);
            front_flow.transition_pending = (uint16)(1u);
            w_u32(0x8010D130u, 0xFFFFFFFFu);
            w_u32(0x800F2D48u, 120u);
            w_u32(0x8010D148u, first_changes);
            w_u32(0x8010D14Cu, second_changes);
        } else {
            front_erase_selected_card_file();
            w_u32(0x8010D130u, 3u);
            front_menu.action_state[0] = (uint8)(0u);
            w_u32(0x800F2D48u, 18u);
        }
        w_u32(0x800F2D48u, r_u32(0x800F2D48u) - 1u);
    } else if (state == 3u) {
        front_configure_layer(0u, 5u, 0xA9u);
        front_configure_layer(1u, 3u, 0xA8u);
        labels = r_u32(0x8010D15Cu);
        front_font.bank = 0xFDu;
        front_draw_colored_text(r_u32(labels + 0xA0u), 44u, 136u, 0x808080u);
        timer = r_u32(0x800F2D48u);
        if (timer == 0u) {
            port = r_u32(0x8010D11Cu);
            w_u8(0x800F2D8Cu + port, 0u);
            port = r_u32(0x8010D11Cu);
            w_u8(0x800F2D8Au + port, 1u);
            front_flow.transition_pending = (uint16)(1u);
            timer = r_u32(0x800F2D48u);
        }
        if ((sint32)timer <= 0 && (frame_buttons.pressed & 0x40u) != 0u) {
            sound_play_sample_pitch(11u, 128u);
            sound_play_sample_pitch(11u, 128u);
            buttons = frame_buttons.pressed;
            w_u32(0x8010D130u, 0u);
            frame_buttons.pressed = buttons & ~0x40u;
        }
        timer = r_u32(0x800F2D48u);
        if ((sint32)timer >= 0)
            w_u32(0x800F2D48u, timer - 1u);
    }
}

uint32 front_erase_selected_card_media(void)
{
    FUNCTION_MARKER(0x800A2A8C, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    w_u8(0x800F2D8C + r_u32(0x8010D11C), 2);
    return 2;
}

uint32 front_probe_selected_card_media(void)
{
    FUNCTION_MARKER(0x800A2AD0, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    w_u8(0x800F2D8C + r_u32(0x8010D11C), 2);
    return 2;
}

void front_draw_embossed_line(const sint16 *points, uint32 color, uint32 depth)
{
    uint32 packet;
    uint32 table;
    uint32 line;
    uint32 x_offset;
    uint32 y_offset;
    uint32 red;
    uint32 green;
    uint32 blue;
    FUNCTION_MARKER(0x800AE600, "FRONT.OVL");
    x_offset = points[1] == points[3] ? 0u : 1u;
    y_offset = points[1] == points[3] ? 1u : 0u;
    packet = r_u32(0x801132B8u);
    for (line = 0u; line < 3u; ++line) {
        w_u8(packet + 3u, 3u);
        w_u8(packet + 7u, 0x40u);
        red = (uint8)color;
        green = (uint8)(color >> 8);
        blue = (uint8)(color >> 16);
        if (line != 0u) {
            red >>= 1;
            green >>= 1;
            blue >>= 1;
        }
        w_u8(packet + 4u, red);
        w_u8(packet + 5u, green);
        w_u8(packet + 6u, blue);
        if (line == 0u) {
            w_u16(packet + 8u, (uint16)points[0]);
            w_u16(packet + 10u, (uint16)points[1]);
            w_u16(packet + 12u, (uint16)points[2]);
            w_u16(packet + 14u, (uint16)points[3]);
        } else if (line == 1u) {
            w_u16(packet + 8u, (uint16)points[0] - x_offset);
            w_u16(packet + 10u, (uint16)points[1] - y_offset);
            w_u16(packet + 12u, (uint16)points[2] - x_offset);
            w_u16(packet + 14u, (uint16)points[3] - y_offset);
        } else {
            w_u16(packet + 8u, (uint16)points[0] + x_offset);
            w_u16(packet + 10u, (uint16)points[1] + y_offset);
            w_u16(packet + 12u, (uint16)points[2] + x_offset);
            w_u16(packet + 14u, (uint16)points[3] + y_offset);
        }
        table = r_u32(0x801132BCu) + (depth << 2);
        AddPrim(psx_addr(table, 4u), psx_addr(packet, 16u));
        packet += 16u;
    }
    w_u32(0x801132B8u, packet);
}

void front_assign_control_button_labels(FRONT_CONTROL_GUIDE *diagram, uint32 buttons, uint32 action)
{
    FRONT_CONTROL_GUIDE *record = diagram;
    uint32 index = 0u;
    const char *label;
    uint32 alternate;
    FUNCTION_MARKER(0x800A3FAC, "FRONT.OVL");
    buttons &= 0xFFFFu;
    if (buttons == 0u)
        return;
    alternate = (uint16)(action - 12u) < 2u;
    label = front_control_action_text[(sint16)action];
    do {
        if ((buttons & 1u) != 0u) {
            if (index < 8u && alternate != 0u) {
                record += 16;
                index += 16u;
            }
            record->label = label;
        }
        buttons = (buttons & 0xFFFFu) >> 1;
        ++record;
        ++index;
    } while (buttons != 0u);
}

void front_assign_control_axis_labels(FRONT_CONTROL_GUIDE *diagram, uint32 mode, uint32 index)
{
    uint32 label_index;
    FRONT_CONTROL_GUIDE *record;
    FUNCTION_MARKER(0x800A4030, "FRONT.OVL");
    switch (mode) {
    case 1u:
        label_index = 2;
        break;
    case 2u:
        label_index = 0;
        break;
    case 3u:
        label_index = 4;
        break;
    case 4u:
        record = diagram + index;
        record->label = front_control_action_text[7];
        record[1].label = front_control_action_text[6];
        return;
    default:
        return;
    }
    record = diagram + index;
    record->label = front_control_action_text[label_index];
    record[1].label = front_control_action_text[label_index + 1];
}

void front_prepare_control_diagram(FRONT_CONTROL_GUIDE *diagram, const CONTROLLER_BINDINGS *bindings)
{
    sint32 index;
    uint32 mode;
    FUNCTION_MARKER(0x800A4120, "FRONT.OVL");
    for (index = 31; index >= 0; --index)
    {
        diagram[index].label = NULL;
    }
    for (index = 0; index < 15; ++index)
    {
        front_assign_control_button_labels(diagram, bindings->mask[index], (uint32)index);
    }
    front_assign_control_button_labels(diagram, 0x100u, 15u);
    front_assign_control_button_labels(diagram, 0x800u, 16u);
    for (index = 0; index < 4; ++index) {
        mode = bindings->axis[index].direction;
        if (mode != 0u)
            front_assign_control_axis_labels(diagram, mode, 24u + (uint32)index * 2u);
    }
}

void front_draw_control_diagram(FRONT_CONTROL_GUIDE *diagram, const CONTROLLER_BINDINGS *bindings)
{
    sint16 points[6];
    sint32 index;
    FRONT_CONTROL_GUIDE *record;
    const char *text;
    uint32 alignment;
    uint32 width;
    uint32 half_width;
    uint32 x = 0u;
    uint32 y = 0u;
    uint32 offset;
    FUNCTION_MARKER(0x800A2B0C, "FRONT.OVL");
    front_prepare_control_diagram(diagram, bindings);
    for (index = 31; index >= 0; --index) {
        record = diagram + index;
        text = record->label;
        if (text == 0u)
            continue;
        alignment = record->alignment;
        if (alignment == 0u) {
            x = (uint32)(sint32)record->points[4];
            y = (uint32)(sint32)record->points[5] - 5u;
        } else if (alignment == 1u) {
            width = front_text_width_native(text);
            x = (uint32)(sint32)record->points[4] - width;
            y = (uint32)(sint32)record->points[5] - 5u;
        } else if (alignment < 6u) {
            width = front_text_width_native(text);
            half_width = (uint32)((sint32)(width + (width >> 31)) >> 1);
            if (alignment == 5u) {
                x = 320u - half_width;
                y = 171u;
            } else {
                x = (uint32)(sint32)record->points[4] - half_width;
                y = (uint32)(sint32)record->points[5];
                if (alignment == 2u)
                    y -= 5u;
                else if (alignment == 3u)
                    y += 5u;
                else
                    y -= 10u;
            }
        }
        points[1] = (sint16)(uint32)(uint16)record->points[1];
        points[3] = (sint16)(uint32)(uint16)record->points[3];
        points[5] = (sint16)(uint32)(uint16)record->points[5];
        if ((sint32)record->points[0] >= 320) {
            offset = (uint32)(sint16)front_control_view.diagram_offset;
            points[0] = (sint16)((uint32)(sint32)record->points[0] + offset);
            points[2] = (sint16)((uint32)(uint16)record->points[2] + offset);
            x += offset;
            points[4] = (sint16)((uint32)(uint16)record->points[4] + offset);
        } else {
            offset = (uint32)(sint16)front_control_view.diagram_offset;
            points[0] = (sint16)((uint32)(sint32)record->points[0] - offset);
            points[2] = (sint16)((uint32)(uint16)record->points[2] - offset);
            x -= offset;
            points[4] = (sint16)((uint32)(uint16)record->points[4] - offset);
        }
        front_draw_embossed_line(points + 2, 0xFF8080u, 1u);
        front_draw_embossed_line(points, 0xFF8080u, 1u);
        front_draw_colored_text_native(record->label, x, y, 0x808080u);
    }
}

void front_apply_control_preset(void)
{
    const CONTROLLER_BINDINGS *table;
    const CONTROLLER_BINDINGS *preset;
    CONTROLLER_BINDINGS *bindings;
    uint32 type;
    uint32 index;
    FUNCTION_MARKER(0x800A2E28, "FRONT.OVL");
    bindings = controllers.active;
    if (bindings != front_control_view.selected)
        return;
    if (controllers.current[0].status != 0u)
        return;
    type = controllers.current[0].type;
    if (type == 0x41u)
        table = digital_presets;
    else if (type == 0x53u)
        table = flight_stick_presets;
    else if (type == 0x73u)
        table = dual_analog_presets;
    else
        return;
    XASSERT(bindings != NULL && front_control_view.preset < PAD_PRESET_COUNT);
    bindings->preset = front_control_view.preset;
    preset = &table[bindings->preset];
    memcpy(bindings->mask, preset->mask, sizeof(bindings->mask));
    for (index = 0; index < PAD_AXIS_COUNT; ++index)
    {
        bindings->axis[index].direction = preset->axis[index].direction;
    }
}
