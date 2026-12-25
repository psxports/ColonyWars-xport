#include "game_functions.h"
#include <stdlib.h>
#include <string.h>

static const uint32 front_descriptor_colors[8] = {
    0x00808080, 0x00002070, 0x00808080, 0x00402000, 0x00800000, 0x00362100, 0x00682100, 0x00002070
};

void front_vsync(void)
{
    STREAM_REQUEST *audio_request;
    uint32 timer, state, pointer, voice, product, level;
    sint32 volume, wave;
    FUNCTION_MARKER(0x8008DA54, "FRONT.OVL");
    if (front_flow.vsync_active != 1 || stream_control.device_status != 12)
        return;
    if (!front_flow.attract_requested)
    {
        audio_request = stream_slots.active;
        if (!audio_request->state && !(sint16)front_flow.selected_screen)
        {
            timer = front_attract.idle_frames;
            state = front_attract.cycle;
            ++timer;
            front_attract.idle_frames = (uint32)(timer);
            if ((sint32)state > 0 && (sint32)timer >= 601)
                front_flow.attract_requested = (uint32)(1);
            else if ((sint32)front_attract.idle_frames >= 1801)
            {
                front_flow.attract_requested = (uint32)(1);
                front_attract.cycle = (uint32)(1);
            }
        }
    }
    sound_tick();
    volume = (sint16)audio_settings.effects;
    if (volume < 0)
        volume += 3;
    level = ((uint32)volume >> 2) & 0xFF;
    voice = sound_frontend.voice[0];
    sound_set_voice_volume(voice, level);
    volume = (sint16)audio_settings.effects;
    if (volume < 0)
        volume += 3;
    level = ((uint32)volume >> 2) & 0xFF;
    voice = sound_frontend.voice[1];
    sound_set_voice_volume(voice, level);
    wave = rsin((sint32)(front_timing.frame_counter << 5));
    product = (uint32)wave * 15;
    level = (((sint32)product >> 12) + 15) & 0xFF;
    voice = sound_frontend.voice[0];
    sound_set_voice_right(voice, level);
    wave = rcos((sint32)(front_timing.frame_counter << 5));
    product = (uint32)wave * 15;
    level = (((sint32)product >> 12) + 15) & 0xFF;
    voice = sound_frontend.voice[0];
    sound_set_voice_left(voice, level);
    wave = rcos((sint32)(front_timing.frame_counter << 6));
    product = (uint32)wave * 15;
    level = (((sint32)product >> 12) + 15) & 0xFF;
    voice = sound_frontend.voice[1];
    sound_set_voice_right(voice, level);
    wave = rsin((sint32)(front_timing.frame_counter << 6));
    product = (uint32)wave * 15;
    level = (((sint32)product >> 12) + 15) & 0xFF;
    voice = sound_frontend.voice[1];
    sound_set_voice_left(voice, level);
}

void front_select_screen(sint32 screen)
{
    uint32 index, type, kind, in_pane;
    const FRONT_DESCRIPTOR *descriptor;
    sint32 signed_type;
    FUNCTION_MARKER(0x8008B85C, "FRONT.OVL");
    screen = game_frontend_route_screen(screen);
    front_flow.selected_screen = (uint16)((uint16)screen);
    for (index = 0; index < 15; ++index)
        front_menu.action_state[14 - index] = (uint8)(0);
    front_links.last_pane = (FRONT_LINK *)(0);
    screen = (sint16)screen;
    front_flow.init_reserved = (uint16)(0);
    descriptor = front_screen_descriptors[(uint32)screen];
    front_links.panes = (FRONT_LINK *)(0);
    front_links.last_link = (FRONT_LINK *)(0);
    front_links.last_type = (uint16)(27);
    front_menu.has_actions = (uint8)(0);
    front_menu.has_strings = (uint8)(0);
    front_menu.in_pane = (uint8)(0);
    front_callbacks.has_idle = (uint8)(0);
    front_callbacks.has_update = (uint8)(0);
    front_callbacks.has_enter = (uint8)(0);
    front_load_screen_action(screen);
    for (;;)
    {
        signed_type = (sint16)descriptor->opcode;
        type = descriptor->opcode;
        if (signed_type == 65)
            break;
        in_pane = front_menu.in_pane;
        if (in_pane)
            type = descriptor->opcode;
        kind = (uint32)(sint32)(sint16)(type - 12);
        if (!in_pane)
        {
            switch (kind)
            {
            case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 16:
                break;
            case 17:
                diagnostic_report(100, 0x80086378, 0);
                /* Fall through */
            case 18:
                diagnostic_report(100, 0x80086394, 0);
                /* Fall through */
            case 7:
                diagnostic_report(100, 0x800863AC, 0);
                /* Fall through */
            case 8:
                diagnostic_report(100, 0x800863C4, 0);
                /* Fall through */
            case 13:
                diagnostic_report(100, 0x800863E0, 0);
                /* Fall through */
            case 14:
                diagnostic_report(100, 0x800863FC, 0);
                /* Fall through */
            case 9:
                diagnostic_report(100, 0x80086418, 0);
                /* Fall through */
            case 10:
                diagnostic_report(100, 0x80086430, 0);
                /* Fall through */
            case 11:
                diagnostic_report(100, 0x8008644C, 0);
                /* Fall through */
            case 12:
                diagnostic_report(100, 0x80086464, 0);
                kind = 5;
                break;
            default:
                diagnostic_report(100, 0x80086480, 0);
                continue;
            }
        }
        else if (kind == 16)
        {
            diagnostic_report(100, 0x8008649C, 0);
            kind = 17;
        }
        switch (kind)
        {
        case 0: descriptor = front_descriptor_enter(descriptor); break;
        case 1: descriptor = front_descriptor_idle(descriptor); break;
        case 2: descriptor = front_descriptor_update(descriptor); break;
        case 3: descriptor = front_descriptor_leave(descriptor); break;
        case 4: descriptor = front_descriptor_skip(descriptor); break;
        case 5: descriptor = front_descriptor_strings(descriptor); break;
        case 6: descriptor = front_descriptor_actions(descriptor); break;
        case 7: descriptor = front_descriptor_sprite(descriptor); break;
        case 8: descriptor = front_descriptor_highlight_sprite(descriptor); break;
        case 9: descriptor = front_descriptor_string(descriptor); break;
        case 10: descriptor = front_descriptor_highlight_string(descriptor); break;
        case 11: descriptor = front_descriptor_button(descriptor); break;
        case 12: descriptor = front_descriptor_highlight_button(descriptor); break;
        case 13: descriptor = front_descriptor_rectangle(descriptor); break;
        case 14: descriptor = front_descriptor_highlight_rectangle(descriptor); break;
        case 16: descriptor = front_descriptor_begin_pane(descriptor); break;
        case 17: descriptor = front_descriptor_end_pane(descriptor); break;
        case 18: descriptor = front_descriptor_font(descriptor); break;
        default:
            diagnostic_report(100, 0x800864B0, 0);
            break;
        }
    }
    if (!front_menu.has_strings)
        diagnostic_report(100, 0x800864CC, 0);
    if (!front_menu.has_actions)
        diagnostic_report(100, 0x800864E8, 0);
}

uint32 front_load_screen_action(sint32 screen)
{
    uint32 action;
    FUNCTION_MARKER(0x8008D508, "FRONT.OVL");
    action = front_menu.screen_action[(uint32)(sint32)(sint16)screen];
    front_flow.selected_action = (uint16)(action);
    return action;
}

const FRONT_DESCRIPTOR *front_descriptor_end_pane(const FRONT_DESCRIPTOR *descriptor)
{
    FUNCTION_MARKER(0x8008BEB4, "FRONT.OVL");
    front_menu.in_pane = (uint8)(0);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_font(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *link;
    uint32 font;
    FUNCTION_MARKER(0x8008BEC4, "FRONT.OVL");
    link = malloc(sizeof(*link));
    font = descriptor->font;
    link->action = (uint16)(font);
    front_append_screen_link(30, link);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_strings(const FRONT_DESCRIPTOR *descriptor)
{
    uint32 language, table, index, strings;
    FUNCTION_MARKER(0x8008C58C, "FRONT.OVL");
    language = language_index;
    index = (uint32)(sint16)descriptor->table_index;
    table = r_u32(0x800BB8FC + language * 4);
    strings = r_u32(table + index * 4);
    front_menu.has_strings = (uint8)(1);
    w_u32(0x800FB0F4, strings);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_actions(const FRONT_DESCRIPTOR *descriptor)
{
    uint32 index;
    const FRONT_NAVIGATION *actions;
    FUNCTION_MARKER(0x8008C5D4, "FRONT.OVL");
    index = (uint32)(sint16)descriptor->table_index;
    actions = &front_navigation[index];
    front_menu.has_actions = (uint8)(1);
    front_navigation_current = (const FRONT_NAVIGATION *)(actions);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_enter(const FRONT_DESCRIPTOR *descriptor)
{
    uint32 index;
    const FRONT_CALLBACK *callback;
    FUNCTION_MARKER(0x8008C60C, "FRONT.OVL");
    index = (uint32)(sint16)descriptor->callback_index;
    callback = &front_screen_callbacks[0 + index];
    front_callbacks.has_enter = (uint8)(1);
    front_callbacks.enter = callback;
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_update(const FRONT_DESCRIPTOR *descriptor)
{
    uint32 index;
    const FRONT_CALLBACK *callback;
    FUNCTION_MARKER(0x8008C644, "FRONT.OVL");
    index = (uint32)(sint16)descriptor->callback_index;
    callback = &front_screen_callbacks[49 + index];
    front_callbacks.has_update = (uint8)(1);
    front_callbacks.update = callback;
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_idle(const FRONT_DESCRIPTOR *descriptor)
{
    uint32 index;
    const FRONT_CALLBACK *callback;
    FUNCTION_MARKER(0x8008C67C, "FRONT.OVL");
    index = (uint32)(sint16)descriptor->callback_index;
    callback = &front_screen_callbacks[35 + index];
    front_callbacks.has_idle = (uint8)(1);
    front_callbacks.idle = callback;
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_leave(const FRONT_DESCRIPTOR *descriptor)
{
    uint32 index;
    const FRONT_CALLBACK *callback;
    FUNCTION_MARKER(0x8008C6B4, "FRONT.OVL");
    index = (uint32)(sint16)descriptor->callback_index;
    callback = &front_screen_callbacks[83 + index];
    front_callbacks.has_leave = (uint8)(1);
    front_callbacks.leave = callback;
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_skip(const FRONT_DESCRIPTOR *descriptor)
{
    FUNCTION_MARKER(0x8008C6EC, "FRONT.OVL");
    return descriptor + 1;
}

void front_append_screen_link(uint32 type, FRONT_LINK *link)
{
    uint32 previous_type, kind;
    FRONT_LINK *previous, *pane;
    FUNCTION_MARKER(0x8008BC24, "FRONT.OVL");
    previous_type = front_links.last_type;
    kind = (uint32)(sint32)(sint16)(previous_type - 19);
    link->self_type = (uint16)(type);
    switch (kind)
    {
    case 0: case 2: case 5: case 6: case 9: case 11:
        previous = front_links.last_link;
        previous->next = (FRONT_LINK *)(link);
        previous->next_type = (uint16)(type);
        break;
    case 8:
        break;
    default:
        diagnostic_report(100, 0x800865A4, 0);
        break;
    }
    kind = (uint32)(sint32)(sint16)(type - 19);
    switch (kind)
    {
    case 9: case 11:
        previous = front_links.last_link;
        previous_type = front_links.last_type;
        link->next = (FRONT_LINK *)(0);
        link->next_type = (uint16)(27);
        link->previous = (FRONT_LINK *)(previous);
        link->previous_type = (uint16)(previous_type);
        break;
    case 0: case 2: case 5: case 6:
        previous = front_links.last_link;
        previous_type = front_links.last_type;
        pane = front_links.last_pane;
        link->next = (FRONT_LINK *)(0);
        link->next_type = (uint16)(27);
        link->previous = (FRONT_LINK *)(previous);
        link->previous_type = (uint16)(previous_type);
        link->owner_pane = (FRONT_LINK *)(pane);
        break;
    default:
        diagnostic_report(101, 0x800865B8, 0);
        break;
    }
    front_links.last_type = (uint16)(type);
    front_links.last_link = (FRONT_LINK *)(link);
}

const FRONT_DESCRIPTOR *front_descriptor_begin_pane(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *pane, *previous;
    uint32 value, y, pal, index;
    const FRONT_PANE_CALLBACK *callback;
    FUNCTION_MARKER(0x8008BD74, "FRONT.OVL");
    front_menu.in_pane = (uint8)(1);
    pane = malloc(sizeof(*pane));
    previous = front_links.panes;
    if (!previous)
        front_links.panes = (FRONT_LINK *)(pane);
    value = descriptor->x;
    pane->x = (uint16)(value);
    y = descriptor->y;
    pal = video_standard;
    pane->y = (uint16)(y);
    if (pal && (sint16)y >= 401)
        pane->y = (uint16)(y + 32);
    value = descriptor->action;
    pane->action = (uint16)(value);
    index = (uint32)(sint16)descriptor->callback_index;
    callback = &front_pane_callbacks[0 + index];
    pane->enter = (const FRONT_PANE_CALLBACK *)(callback);
    index = (uint32)(sint16)descriptor->callback_index;
    callback = &front_pane_callbacks[5 + index];
    pane->update = (const FRONT_PANE_CALLBACK *)(callback);
    index = (uint32)(sint16)descriptor->callback_index;
    callback = &front_pane_callbacks[10 + index];
    pane->private_state = (void *)(0);
    pane->phase = (uint16)(2);
    pane->leave = (const FRONT_PANE_CALLBACK *)(callback);
    front_append_screen_link(28, pane);
    previous = front_links.last_pane;
    pane->next_pane = (FRONT_LINK *)(0);
    if (previous)
        previous->next_pane = (FRONT_LINK *)(pane);
    front_links.last_pane = (FRONT_LINK *)(pane);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_sprite(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *link;
    uint32 value, color;
    const uint32 *palette;
    FUNCTION_MARKER(0x8008BF08, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = (uint16)(descriptor->x);
    link->y = (uint16)(descriptor->y);
    value = descriptor->texture;
    link->action = (uint16)(0xFFFF);
    link->content.geometry[0] = (uint16)(value);
    link->blend = (uint16)(descriptor->blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->color_id - 2];
    (void)*palette;
    color = *palette;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)(color);
    front_append_screen_link(19, link);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_highlight_sprite(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *palette;
    FUNCTION_MARKER(0x8008BFB0, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = (uint16)(descriptor->x);
    link->y = (uint16)(descriptor->y);
    link->content.geometry[0] = (uint16)(descriptor->texture);
    link->action = (uint16)(descriptor->action);
    link->blend = (uint16)(descriptor->blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->color_id - 2];
    (void)*palette;
    color = *palette;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)(color);
    link->highlight_blend = (uint16)(descriptor->highlight_blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->highlight_color_id - 2];
    (void)*palette;
    color = *palette;
    link->highlight_color = (uint32)(color);
    link->highlight_color = (uint32)(color);
    front_append_screen_link(19, link);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_button(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *link;
    uint32 value, color;
    const uint32 *palette;
    FUNCTION_MARKER(0x8008C084, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = (uint16)(descriptor->x);
    link->y = (uint16)(descriptor->y);
    link->content.geometry[1] = (uint16)(descriptor->width);
    value = descriptor->texture;
    link->action = (uint16)(0xFFFF);
    link->content.geometry[0] = (uint16)(value);
    link->blend = (uint16)(descriptor->blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->color_id - 2];
    (void)*palette;
    color = *palette;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)(color);
    front_append_screen_link(24, link);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_highlight_button(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *palette;
    FUNCTION_MARKER(0x8008C138, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = (uint16)(descriptor->x);
    link->y = (uint16)(descriptor->y);
    link->content.geometry[1] = (uint16)(descriptor->width);
    link->content.geometry[0] = (uint16)(descriptor->texture);
    link->action = (uint16)(descriptor->action);
    link->blend = (uint16)(descriptor->blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->color_id - 2];
    (void)*palette;
    color = *palette;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)(color);
    link->highlight_blend = (uint16)(descriptor->highlight_blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->highlight_color_id - 2];
    (void)*palette;
    color = *palette;
    link->highlight_color = (uint32)(color);
    link->highlight_color = (uint32)(color);
    front_append_screen_link(24, link);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_rectangle(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *link;
    uint32 value, color;
    const uint32 *palette;
    FUNCTION_MARKER(0x8008C218, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = (uint16)(descriptor->x);
    link->y = (uint16)(descriptor->y);
    link->content.geometry[0] = (uint16)(descriptor->height);
    value = descriptor->width;
    link->action = (uint16)(0xFFFF);
    link->content.geometry[1] = (uint16)(value);
    link->blend = (uint16)(descriptor->blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->color_id - 2];
    (void)*palette;
    color = *palette;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)(color);
    front_append_screen_link(25, link);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_highlight_rectangle(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *palette;
    FUNCTION_MARKER(0x8008C2CC, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = (uint16)(descriptor->x);
    link->y = (uint16)(descriptor->y);
    link->content.geometry[0] = (uint16)(descriptor->height);
    link->content.geometry[1] = (uint16)(descriptor->width);
    link->action = (uint16)(descriptor->action);
    link->blend = (uint16)(descriptor->blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->color_id - 2];
    (void)*palette;
    color = *palette;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)(color);
    link->highlight_blend = (uint16)(descriptor->highlight_blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->highlight_color_id - 2];
    (void)*palette;
    color = *palette;
    link->highlight_color = (uint32)(color);
    link->highlight_color = (uint32)(color);
    front_append_screen_link(25, link);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_string(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *link;
    uint32 text, table, color;
    const uint32 *palette;
    sint32 identifier;
    uint32 text_length;
    FUNCTION_MARKER(0x8008C3AC, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = (uint16)(descriptor->x);
    link->y = (uint16)(descriptor->y);
    identifier = (sint16)descriptor->text_id;
    if (identifier == 47)
        text = 0x800B734C;
    else
    {
        table = r_u32(0x800FB0F4);
        text = r_u32(table + (uint32)identifier * 4 - 0xC4);
    }
    text_length = 0;
    while (r_u8(text + text_length) != 0)
        ++text_length;
    link->content.text = (const char *)psx_addr(text, (size_t)text_length + 1);
    link->action = (uint16)(0xFFFF);
    link->blend = (uint16)(descriptor->blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->color_id - 2];
    (void)*palette;
    color = *palette;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)(color);
    front_append_screen_link(21, link);
    return descriptor + 1;
}

const FRONT_DESCRIPTOR *front_descriptor_highlight_string(const FRONT_DESCRIPTOR *descriptor)
{
    FRONT_LINK *link;
    uint32 text, table, color;
    const uint32 *palette;
    sint32 identifier;
    uint32 text_length;
    FUNCTION_MARKER(0x8008C488, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = (uint16)(descriptor->x);
    link->y = (uint16)(descriptor->y);
    identifier = (sint16)descriptor->text_id;
    if (identifier == 47)
        text = 0x800B734C;
    else
    {
        table = r_u32(0x800FB0F4);
        text = r_u32(table + (uint32)identifier * 4 - 0xC4);
    }
    text_length = 0;
    while (r_u8(text + text_length) != 0)
        ++text_length;
    link->content.text = (const char *)psx_addr(text, (size_t)text_length + 1);
    link->action = (uint16)(descriptor->action);
    link->blend = (uint16)(descriptor->blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->color_id - 2];
    (void)*palette;
    color = *palette;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)(color);
    link->highlight_blend = (uint16)(descriptor->highlight_blend);
    palette = &front_descriptor_colors[(uint32)(sint16)descriptor->highlight_color_id - 2];
    (void)*palette;
    color = *palette;
    link->highlight_color = (uint32)(color);
    link->highlight_color = (uint32)(color);
    front_append_screen_link(21, link);
    return descriptor + 1;
}

void front_draw_sprite(uint32 texture, uint32 x, uint32 y, uint32 color)
{
    const ATLAS_ENTRY *atlas = &texture_atlas[texture];
    uint32 packet, shift, value, width, height, ordering_table;
    sint32 depth, clut_x, clut_y, page_x, page_y;
    uint16 clut, page;
    FUNCTION_MARKER(0x800B2458, "FRONT.OVL");
    packet = r_u32(0x801132B8);
    depth = atlas->depth;
    w_u8(packet + 3, 4);
    w_u8(packet + 7, 0x64);
    value = (uint16)atlas->x;
    shift = (2u - (uint32)depth) & 31;
    w_u8(packet + 12, (value & 0x3F) << shift);
    w_u8(packet + 13, (uint16)atlas->y);
    value = (uint32)atlas->width;
    w_u16(packet + 16, value << shift);
    width = r_u16(packet + 16);
    height = (uint16)atlas->height;
    w_u16(packet + 18, height);
    height = r_u16(packet + 18);
    w_u16(packet + 8, x - (uint32)((sint16)width / 2));
    w_u16(packet + 10, y - (uint32)((sint16)height / 2));
    clut_x = atlas->clut_x;
    clut_y = atlas->clut_y;
    clut = GetClut(clut_x, clut_y);
    w_u16(packet + 14, clut);
    w_u8(packet + 4, color);
    w_u8(packet + 5, color >> 8);
    w_u8(packet + 6, color >> 16);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 20));
    packet += 20;
    w_u32(0x801132B8, packet);
    page_x = atlas->x;
    page_y = atlas->y;
    page = GetTPage(depth, 1, page_x, page_y);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, page, NULL);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 12));
    w_u32(0x801132B8, packet + 12);
}

void front_draw_screen_list(FRONT_LINK *list)
{
    FRONT_LINK *node;
    uint32 type, kind;
    FUNCTION_MARKER(0x8008D2E0, "FRONT.OVL");
    node = list->next;
    type = list->next_type;
    while (node)
    {
        kind = (uint32)(sint32)(sint16)(type - 19);
        switch (kind)
        {
        case 11:
            front_font.bank = (uint32)(sint16)node->action;
            break;
        case 9:
            break;
        case 0:
            front_draw_sprite_node(node);
            break;
        case 5:
            front_draw_button_node(node);
            break;
        case 6:
            front_draw_rectangle_node(node);
            break;
        case 2:
            front_draw_string_node(node);
            break;
        case 8:
            diagnostic_report(100, 0x80086628, 0);
            continue;
        default:
            diagnostic_report(102, 0x800865B8, 0);
            continue;
        }
        type = node->next_type;
        node = node->next;
    }
}

void front_draw_rectangle_node(FRONT_LINK *node)
{
    uint32 packet, state, color, high, low, gray = 0;
    uint32 local, origin, ordering_table;
    FRONT_LINK *parent;
    sint32 action, selected, blend;
    FUNCTION_MARKER(0x8008CFB4, "FRONT.OVL");
    action = (sint16)node->action;
    if (action > 0 && front_menu.action_state[(uint32)action - 31] == 2)
        return;
    packet = r_u32(0x801132B8);
    w_u8(packet + 3, 3);
    w_u8(packet + 7, 0x60);
    action = (sint16)node->action;
    if (action > 0)
    {
        state = front_menu.action_state[(uint32)action - 31];
        gray = state == 1;
    }
    if (gray)
    {
        high = (uint32)node->base_color.half[1];
        low = ((uint32)node->blend | ((uint32)node->base_color.half[0] << 16));
        color = (high << 16) | (low >> 16);
        color = (color & 0xFF000000) | 0x141414;
    }
    else
    {
        action = (sint16)node->action;
        selected = (sint16)front_flow.selected_action;
        if (action == selected)
        {
            (void)node->highlight_color;
            color = node->highlight_color;
            blend = (sint16)node->highlight_blend;
        }
        else
        {
            high = (uint32)node->base_color.half[1];
            low = ((uint32)node->blend | ((uint32)node->base_color.half[0] << 16));
            color = (high << 16) | (low >> 16);
            blend = (sint16)node->blend;
        }
        if (blend == 1)
            w_u8(packet + 7, r_u8(packet + 7) | 2);
    }
    w_u8(packet + 4, color);
    w_u8(packet + 5, color >> 8);
    w_u8(packet + 6, color >> 16);
    parent = node->owner_pane;
    local = node->x;
    origin = parent->x;
    w_u16(packet + 8, origin + local);
    parent = node->owner_pane;
    local = node->y;
    origin = parent->y;
    w_u16(packet + 10, origin + local);
    w_u16(packet + 12, node->content.geometry[1]);
    w_u16(packet + 14, node->content.geometry[0]);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table + 4, 4), psx_addr(packet, 16));
    w_u32(0x801132B8, packet + 16);
}

void front_draw_sprite_node(FRONT_LINK *node)
{
    uint32 packet, state, color, high, low, gray = 0;
    const ATLAS_ENTRY *atlas;
    uint32 shift, local, origin, value, ordering_table;
    FRONT_LINK *parent;
    sint32 action, selected, blend, depth, clut_x, clut_y, page_x, page_y;
    uint16 clut, page;
    FUNCTION_MARKER(0x8008CD3C, "FRONT.OVL");
    action = (sint16)node->action;
    if (action > 0 && front_menu.action_state[(uint32)action - 31] == 2)
        return;
    value = (uint32)(sint16)node->content.geometry[0];
    packet = r_u32(0x801132B8);
    atlas = &texture_atlas[value];
    depth = atlas->depth;
    w_u8(packet + 3, 4);
    w_u8(packet + 7, 0x64);
    action = (sint16)node->action;
    shift = (2u - (uint32)depth) & 31;
    if (action > 0)
    {
        state = front_menu.action_state[(uint32)action - 31];
        if (state == 1)
            gray = 1;
        else
            action = (sint16)node->action;
    }
    if (gray)
    {
        high = (uint32)node->base_color.half[1];
        low = ((uint32)node->blend | ((uint32)node->base_color.half[0] << 16));
        color = (high << 16) | (low >> 16);
        color = (color & 0xFF000000) | 0x141414;
    }
    else
    {
        selected = (sint16)front_flow.selected_action;
        if (action == selected)
        {
            (void)node->highlight_color;
            color = node->highlight_color;
            blend = (sint16)node->highlight_blend;
        }
        else
        {
            high = (uint32)node->base_color.half[1];
            low = ((uint32)node->blend | ((uint32)node->base_color.half[0] << 16));
            color = (high << 16) | (low >> 16);
            blend = (sint16)node->blend;
        }
        if (blend == 1)
            w_u8(packet + 7, r_u8(packet + 7) | 2);
    }
    parent = node->owner_pane;
    local = node->x;
    origin = parent->x;
    w_u16(packet + 8, origin + local);
    parent = node->owner_pane;
    local = node->y;
    origin = parent->y;
    w_u16(packet + 10, origin + local);
    value = (uint16)atlas->x;
    w_u8(packet + 12, (value & 0x3F) << shift);
    w_u8(packet + 13, (uint16)atlas->y);
    value = (uint32)atlas->width;
    w_u16(packet + 16, value << shift);
    w_u16(packet + 18, (uint16)atlas->height);
    clut_x = atlas->clut_x;
    clut_y = atlas->clut_y;
    clut = GetClut(clut_x, clut_y);
    w_u8(packet + 6, color >> 16);
    w_u16(packet + 14, clut);
    w_u8(packet + 4, color);
    w_u8(packet + 5, color >> 8);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table + 4, 4), psx_addr(packet, 20));
    packet += 20;
    w_u32(0x801132B8, packet);
    page_x = atlas->x;
    page_y = atlas->y;
    page = GetTPage(depth, 1, page_x, page_y);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, page, NULL);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table + 4, 4), psx_addr(packet, 12));
    w_u32(0x801132B8, packet + 12);
}

void front_draw_string_node(FRONT_LINK *node)
{
    uint32 state, color, high, low, bank;
    const char *text;
    FRONT_LINK *parent;
    uint32 gray = 0, smaller = 0;
    sint32 action, selected, local_x, local_y, parent_x, parent_y;
    const uint8 *native_text;
    FUNCTION_MARKER(0x8008D170, "FRONT.OVL");
    action = (sint16)node->action;
    if (action > 0)
    {
        state = front_menu.action_state[(uint32)action - 31];
        if (state == 2)
            return;
        gray = state == 1;
    }
    if (gray)
    {
        high = (uint32)node->base_color.half[1];
        low = ((uint32)node->blend | ((uint32)node->base_color.half[0] << 16));
        color = ((high << 16) | (low >> 16)) & 0xFF000000;
        color |= 0x141414;
    }
    else
    {
        action = (sint16)node->action;
        selected = (sint16)front_flow.selected_action;
        if (action == selected)
        {
            (void)node->highlight_color;
            color = node->highlight_color;
        }
        else
        {
            high = (uint32)node->base_color.half[1];
            low = ((uint32)node->blend | ((uint32)node->base_color.half[0] << 16));
            color = (high << 16) | (low >> 16);
        }
    }
    bank = front_font.bank;
    if (bank == 340)
    {
        text = node->content.text;
        native_text = (const uint8 *)text;
        if (strlen((const char *)native_text) >= 16)
        {
            front_font.bank = 170;
            smaller = 1;
        }
    }
    text = node->content.text;
    parent = node->owner_pane;
    local_x = (sint16)node->x;
    local_y = (sint16)node->y;
    parent_x = (sint16)parent->x;
    parent_y = (sint16)parent->y;
    front_draw_colored_text_native(text, (uint32)(parent_x + local_x), (uint32)(parent_y + local_y), color);
    if (smaller)
        front_font.bank = bank;
}

void front_draw_button_node(FRONT_LINK *node)
{
    uint32 left, right, middle;
    const ATLAS_ENTRY *left_atlas, *right_atlas, *middle_atlas, *atlas_base;
    uint32 color, high, low, gray = 0, flag_offset, state, shift, value, other;
    uint32 origin, local, ordering_table, mode_packet, next_packet;
    FRONT_LINK *parent;
    sint32 action, selected, blend, second_blend, depth, clut_x, clut_y, page_x, page_y;
    uint16 clut, page;
    FUNCTION_MARKER(0x8008C6F4, "FRONT.OVL");
    action = (sint16)node->action;
    if (action > 0 && front_menu.action_state[(uint32)action - 31] == 2)
        return;
    left = r_u32(0x801132B8);
    right = left + 20;
    middle = left + 40;
    w_u8(left + 7, 0x64);
    w_u8(right + 7, 0x64);
    w_u8(middle + 3, 9);
    w_u8(left + 3, 4);
    w_u8(right + 3, 4);
    w_u8(middle + 7, 0x2C);
    action = (sint16)node->action;
    if (action > 0)
    {
        state = front_menu.action_state[(uint32)action - 31];
        gray = state == 1;
    }
    if (gray)
    {
        high = (uint32)node->base_color.half[1];
        low = ((uint32)node->blend | ((uint32)node->base_color.half[0] << 16));
        color = (((high << 16) | (low >> 16)) & 0xFF000000) | 0x141414;
        atlas_base = &texture_atlas[3];
    }
    else
    {
        action = (sint16)node->action;
        selected = (sint16)front_flow.selected_action;
        if (action == selected)
        {
            (void)node->highlight_color;
            color = node->highlight_color;
            flag_offset = 0x22;
            atlas_base = texture_atlas;
        }
        else
        {
            high = (uint32)node->base_color.half[1];
            low = ((uint32)node->blend | ((uint32)node->base_color.half[0] << 16));
            color = (high << 16) | (low >> 16);
            flag_offset = 0x1C;
            atlas_base = action == -1 ? texture_atlas : &texture_atlas[3];
        }
        blend = (sint16)(flag_offset == 0x22 ? node->highlight_blend : node->blend);
        if (blend == 1)
        {
            w_u8(left + 7, r_u8(left + 7) | 2);
            second_blend = (sint16)(flag_offset == 0x22 ? node->highlight_blend : node->blend);
            if (second_blend == blend)
            {
                w_u8(right + 7, r_u8(right + 7) | 2);
                blend = (sint16)(flag_offset == 0x22 ? node->highlight_blend : node->blend);
                if (blend == second_blend)
                    w_u8(middle + 7, r_u8(middle + 7) | 2);
            }
        }
    }
    value = (uint32)(sint16)node->content.geometry[0];
    left_atlas = atlas_base + value;
    middle_atlas = left_atlas + 1;
    right_atlas = left_atlas + 2;
    depth = left_atlas->depth;
    parent = node->owner_pane;
    origin = parent->x;
    local = node->x;
    w_u16(left + 8, origin + local);
    parent = node->owner_pane;
    local = node->y;
    origin = parent->y;
    w_u16(left + 10, origin + local);
    value = (uint16)left_atlas->x;
    shift = (2u - (uint32)depth) & 31;
    w_u8(left + 12, (value & 0x3F) << shift);
    w_u8(left + 13, (uint16)left_atlas->y);
    value = (uint32)left_atlas->width;
    w_u16(left + 16, value << shift);
    w_u16(left + 18, (uint16)left_atlas->height);
    clut_x = left_atlas->clut_x;
    clut_y = left_atlas->clut_y;
    clut = GetClut(clut_x, clut_y);
    w_u16(left + 14, clut);
    value = (uint16)right_atlas->x;
    w_u8(right + 12, (value & 0x3F) << shift);
    w_u8(right + 13, (uint16)right_atlas->y);
    value = (uint32)right_atlas->width;
    w_u16(right + 16, value << shift);
    w_u16(right + 18, (uint16)right_atlas->height);
    value = r_u16(left + 8);
    other = node->content.geometry[1];
    local = r_u16(right + 16);
    w_u16(right + 8, value + other - local);
    w_u16(right + 10, r_u16(left + 10));
    clut_x = right_atlas->clut_x;
    clut_y = right_atlas->clut_y;
    clut = GetClut(clut_x, clut_y);
    w_u16(right + 14, clut);
    value = r_u16(left + 8);
    other = r_u16(left + 16);
    w_u16(middle + 8, value + other);
    w_u16(middle + 10, r_u16(left + 10));
    w_u16(middle + 16, r_u16(right + 8));
    value = r_u16(middle + 8);
    other = r_u16(right + 10);
    w_u16(middle + 24, value);
    value = r_u16(middle + 10);
    w_u16(middle + 18, other);
    other = (uint16)middle_atlas->height;
    w_u16(middle + 26, value + other);
    value = r_u16(middle + 16);
    other = r_u16(middle + 26);
    w_u16(middle + 32, value);
    w_u16(middle + 34, other);
    value = (uint16)middle_atlas->x;
    w_u8(middle + 12, (value & 0x3F) << shift);
    value = r_u8(middle + 12);
    other = (uint16)middle_atlas->y;
    ++value;
    w_u8(middle + 20, value);
    w_u8(middle + 13, other);
    if (!(value & 0xFF))
        w_u8(middle + 20, 0xFF);
    value = r_u8(middle + 13);
    other = r_u8(middle + 12);
    w_u8(middle + 21, value);
    value = r_u8(middle + 13);
    w_u8(middle + 28, other);
    other = (uint8)middle_atlas->height;
    w_u8(middle + 29, value + other);
    value = r_u8(middle + 20);
    other = r_u8(middle + 29);
    w_u8(middle + 36, value);
    w_u8(middle + 37, other);
    clut_x = middle_atlas->clut_x;
    clut_y = middle_atlas->clut_y;
    clut = GetClut(clut_x, clut_y);
    w_u16(middle + 14, clut);
    page_x = middle_atlas->x;
    page_y = middle_atlas->y;
    page = GetTPage(depth, 1, page_x, page_y);
    w_u16(middle + 22, page);
    w_u8(left + 4, color);
    w_u8(left + 6, color >> 16);
    w_u8(left + 5, color >> 8);
    w_u8(right + 4, color);
    w_u8(right + 6, color >> 16);
    w_u8(right + 5, color >> 8);
    w_u8(middle + 4, color);
    w_u8(middle + 5, color >> 8);
    w_u8(middle + 6, color >> 16);
    ordering_table = r_u32(0x801132BC);
    w_u32(0x801132B8, middle + 40);
    AddPrim(psx_addr(ordering_table + 4, 4), psx_addr(left, 20));
    page_x = left_atlas->x;
    page_y = left_atlas->y;
    mode_packet = r_u32(0x801132B8);
    page = GetTPage(depth, 1, page_x, page_y);
    SetDrawMode((DR_MODE *)psx_addr(mode_packet, 12), 0, 1, page, NULL);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table + 4, 4), psx_addr(mode_packet, 12));
    next_packet = mode_packet + 12;
    ordering_table = r_u32(0x801132BC);
    w_u32(0x801132B8, next_packet);
    AddPrim(psx_addr(ordering_table + 4, 4), psx_addr(right, 20));
    page_x = right_atlas->x;
    page_y = right_atlas->y;
    mode_packet = r_u32(0x801132B8);
    page = GetTPage(depth, 1, page_x, page_y);
    SetDrawMode((DR_MODE *)psx_addr(mode_packet, 12), 0, 1, page, NULL);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table + 4, 4), psx_addr(mode_packet, 12));
    next_packet = mode_packet + 12;
    ordering_table = r_u32(0x801132BC);
    w_u32(0x801132B8, next_packet);
    AddPrim(psx_addr(ordering_table + 4, 4), psx_addr(middle, 40));
}

uint32 front_swap_render_buffers(void)
{
    uint32 count, active, inactive, next_count, packets;
    FUNCTION_MARKER(0x8009B9EC, "FRONT.OVL");
    count = r_u32(0x801132A8);
    active = r_u32(0x801132BC);
    DrawOTag((uint32 *)psx_addr(active + (count << 2), 4));
    inactive = r_u32(0x801132C0);
    active = r_u32(0x801132BC);
    next_count = r_u32(0x801132AC);
    w_u32(0x801132BC, inactive);
    inactive = r_u32(0x801132BC);
    w_u32(0x801132B4, 0);
    w_u32(0x801132A8, next_count);
    w_u32(0x801132C0, active);
    packets = r_u32(inactive + 0x7CC);
    ++next_count;
    w_u32(0x801132B8, packets);
    ClearOTagR((uint32 *)psx_addr(inactive, (sint32)next_count > 0 ? next_count * 4 : 4), (sint32)next_count);
    return r_u32(0x801132BC);
}

void front_set_ordering_table_size(uint32 entries)
{
    FUNCTION_MARKER(0x8009BA60, "FRONT.OVL");
    w_u32(0x801132AC, entries - 1);
}

sint32 front_allocate_render_buffer(uint32 buffer, uint32 capacity)
{
    uint32 packets;
    FUNCTION_MARKER(0x8009BA74, "FRONT.OVL");
    packets = heap_alloc_back((((capacity << 1) + capacity) * 4 + capacity) * 4);
    w_u32(buffer + 0x7CC, packets);
    return packets != 0;
}

void front_initialize_render_buffers(uint32 entries, uint32 capacity)
{
    uint32 count, buffer;
    FUNCTION_MARKER(0x8009BAB8, "FRONT.OVL");
    w_u32(0x801132B0, capacity);
    w_u32(0x801132A8, entries - 1);
    w_u32(0x801132AC, entries - 1);
    if (!front_allocate_render_buffer(0x801132C4, capacity))
        diagnostic_report(501, 0x80086AD0, 0);
    if (!front_allocate_render_buffer(0x80113A94, capacity))
        diagnostic_report(501, 0x80086AD0, 0);
    count = r_u32(0x801132A8);
    w_u32(0x801132BC, 0x801132C4);
    w_u32(0x801132C0, 0x80113A94);
    ++count;
    ClearOTagR((uint32 *)psx_addr(0x801132C4, (sint32)count > 0 ? count * 4 : 4), (sint32)count);
    count = r_u32(0x801132A8);
    buffer = r_u32(0x801132C0);
    ++count;
    ClearOTagR((uint32 *)psx_addr(buffer, (sint32)count > 0 ? count * 4 : 4), (sint32)count);
    front_swap_render_buffers();
    front_swap_render_buffers();
}

void front_free_render_buffer(uint32 buffer)
{
    FUNCTION_MARKER(0x8009BBA4, "FRONT.OVL");
    heap_free(r_u32(buffer + 0x7CC));
    w_u32(buffer + 0x7CC, 0);
}

void front_close_render_buffers(void)
{
    FUNCTION_MARKER(0x8009BBD8, "FRONT.OVL");
    w_u32(0x801132B0, 0);
    w_u32(0x801132A8, 0);
    front_free_render_buffer(0x801132C4);
    front_free_render_buffer(0x80113A94);
}

void front_close_background(void)
{
    FUNCTION_MARKER(0x8009A844, "FRONT.OVL");
    heap_free(r_u32(0x800FB85C));
    heap_free(r_u32(0x800FB860));
    heap_free(r_u32(0x800FB864));
    heap_free(r_u32(0x800FB868));
}

uint32 front_screen_bounds(FRONT_LINK *screen, PSX_RECT *bounds)
{
    FRONT_LINK *node;
    uint32 width, height;
    sint32 value;
    FUNCTION_MARKER(0x8009BC1C, "FRONT.OVL");
    bounds->x = 10000;
    bounds->y = 10000;
    bounds->w = -10000;
    bounds->h = -10000;
    node = screen->next;
    while (node)
    {
        if ((sint16)node->self_type == 28)
            break;
        if ((sint16)node->action != -1)
        {
            value = (sint16)node->x;
            if (value < bounds->x)
                bounds->x = (sint16)value;
            value = (sint16)node->y;
            if (value < bounds->y)
                bounds->y = (sint16)value;
            value = (sint16)node->x;
            if (bounds->w < value)
                bounds->w = (sint16)value;
            value = (sint16)node->y;
            if (bounds->h < value)
                bounds->h = (sint16)value;
        }
        node = node->next;
    }
    width = (uint32)(uint16)bounds->w - (uint32)(uint16)bounds->x;
    height = (uint32)(uint16)bounds->h - (uint32)(uint16)bounds->y;
    bounds->w = (sint16)width;
    bounds->h = (sint16)height;
    return width;
}

uint32 front_allocate_screen_state(FRONT_LINK *screen)
{
    FRONT_MODE_STATE *state;
    uint32 offset, value;
    PSX_RECT bounds;
    FUNCTION_MARKER(0x8009BD1C, "FRONT.OVL");
    state = malloc(sizeof(*state));
    screen->private_state = (void *)(state);
    if (!state)
        return 0;
    offset = 14;
    for (;;)
    {
        state->entry_status[offset] = 0;
        if (offset == 0)
            break;
        --offset;
    }
    front_screen_bounds(screen, &bounds);
    value = (uint32)(sint16)screen->x << 16;
    state->origin_x = (uint32)(value);
    value = (uint32)(sint16)screen->y << 16;
    state->origin_x = (uint32)(value);
    value = (uint32)(sint32)bounds.x << 16;
    state->target[0] = (uint32)(value);
    value = (uint32)(sint32)bounds.y << 16;
    state->target[1] = (uint32)(value);
    return value;
}

uint32 front_initialize_screen_slide(FRONT_LINK *screen)
{
    FRONT_SLIDE_STATE *state;
    uint32 value, start, end, difference, high;
    FRONT_TEXT_PANEL *panel;
    sint64 product;
    FUNCTION_MARKER(0x8009BDC8, "FRONT.OVL");
    front_links.sliding_pane = (FRONT_LINK *)(screen);
    state = malloc(sizeof(*state));
    screen->private_state = (void *)(state);
    if (state)
    {
        value = (uint32)(sint16)screen->x << 16;
        state->target[0] = (uint32)(value);
        value = (uint32)(sint16)screen->y;
        start = state->target[0];
        state->origin[0] = (uint32)(0x02A80000);
        end = state->origin[0];
        difference = start - end;
        value <<= 16;
        product = (sint64)(sint32)difference * (sint64)(sint32)0x88888889;
        state->target[1] = (uint32)(value);
        value = state->target[1];
        state->origin[1] = (uint32)(value);
        value = state->origin[0];
        end = state->origin[1];
        state->step[1] = (uint32)(0);
        state->current[0] = (uint32)(value);
        state->current[1] = (uint32)(end);
        value = (uint32)(sint16)(state->current[0] >> 16);
        high = (uint32)((uint64)product >> 32);
        high += difference;
        high = (uint32)((sint32)high >> 3);
        high -= (uint32)((sint32)difference >> 31);
        state->step[0] = (uint32)(high);
        screen->x = (uint16)(value);
        value = (uint32)(sint16)(state->current[1] >> 16);
        screen->y = (uint16)(value);
    }
    value = 1;
    screen->phase = (uint16)(value);
    panel = front_text_panel;
    if (panel)
    {
        value = (uint32)(sint16)screen->x + 4;
        panel->x = (uint32)(value);
        value = (uint32)(sint16)screen->y;
        panel = front_text_panel;
        value += 2;
        panel->y = (uint32)(value);
    }
    return value;
}

void front_push_text_line(FRONT_TEXT_PANEL *panel, char *text)
{
    uint32 next, count, numerator, visible, slot;
    char **lines;
    char *destination;
    size_t length;
    FUNCTION_MARKER(0x8009822C, "FRONT.OVL");
    if (!panel)
        return;
    numerator = panel->line_index + 1;
    count = panel->line_count;
    if (!count || (count == 0xFFFFFFFF && numerator == 0x80000000))
        abort();
    next = (uint32)((sint32)numerator % (sint32)count);
    visible = panel->visible_lines;
    count = panel->line_count;
    numerator = visible + next;
    if (!count || (count == 0xFFFFFFFF && numerator == 0x80000000))
        abort();
    slot = (uint32)((sint32)numerator % (sint32)count);
    panel->line_index = (uint32)(next);
    length = strlen(text);
    if (length >= 51)
    {
        text[49] = 0;
        length = 49;
    }
    lines = panel->lines;
    destination = lines[slot];
    strcpy(destination, text);
}

void front_update_screen_slide(FRONT_LINK *screen)
{
    FRONT_SLIDE_STATE *state;
    uint32 axis, current, target, step, difference, distance, speed;
    uint32 offset, component, value, amount, limit, strings, text, text_length;
    FRONT_TEXT_PANEL *panel;
    uint32 red, green, blue;
    sint32 previous, phase;
    FUNCTION_MARKER(0x8009BECC, "FRONT.OVL");
    state = screen->private_state;
    if (!state)
        screen->phase = (uint16)((sint16)front_flow.closing == 1 ? 2 : 0);
    else if ((sint16)front_flow.closing == 1)
    {
        screen->phase = (uint16)(2);
        current = state->current[0];
        target = state->target[0];
        if (current == target)
            sound_play_sample(7);
        for (axis = 0; axis < 8; axis += 4)
        {
            current = state->current[axis / 4];
            target = state->origin[axis / 4];
            step = state->step[axis / 4];
            difference = current - target;
            distance = (sint32)difference < 0 ? 0 - difference : difference;
            speed = (sint32)step < 0 ? 0 - step : step;
            if ((sint32)speed < (sint32)distance)
            {
                state->current[axis / 4] = (uint32)(current - step);
                screen->phase = (uint16)(1);
            }
            else
                state->current[axis / 4] = (uint32)(target);
        }
        if ((sint16)screen->phase == 1)
        {
            for (offset = 0; offset < 48; offset += 16)
            {
                if (r_s16(0x800FB828 + offset) == -1)
                    continue;
                for (component = 0; component < 3; ++component)
                {
                    value = r_u8(0x800FB830 + offset + component);
                    amount = r_u8(0x800FB82D + offset + component);
                    difference = value - amount;
                    w_u8(0x800FB830 + offset + component, (sint32)difference < 0 ? 0 : difference);
                }
            }
        }
        value = (uint32)(sint16)(state->current[0] >> 16);
        screen->x = (uint16)(value);
        value = (uint32)(sint16)(state->current[1] >> 16);
        screen->y = (uint16)(value);
    }
    else
    {
        previous = screen->phase;
        screen->phase = (uint16)(0);
        current = state->current[0];
        target = state->origin[0];
        if (current == target)
            sound_play_sample(7);
        for (axis = 0; axis < 8; axis += 4)
        {
            current = state->current[axis / 4];
            target = state->target[axis / 4];
            step = state->step[axis / 4];
            difference = current - target;
            distance = (sint32)difference < 0 ? 0 - difference : difference;
            speed = (sint32)step < 0 ? 0 - step : step;
            if ((sint32)speed < (sint32)distance)
            {
                state->current[axis / 4] = (uint32)(current + step);
                screen->phase = (uint16)(1);
            }
            else
                state->current[axis / 4] = (uint32)(target);
        }
        if ((sint16)screen->phase == 1)
        {
            for (offset = 0; offset < 48; offset += 16)
            {
                if (r_s16(0x800FB828 + offset) == -1)
                    continue;
                for (component = 0; component < 3; ++component)
                {
                    value = r_u8(0x800FB830 + offset + component);
                    amount = r_u8(0x800FB82D + offset + component);
                    limit = r_u8(0x800FB82A + offset + component);
                    value += amount;
                    w_u8(0x800FB830 + offset + component, limit < value ? limit : value);
                }
            }
        }
        value = (uint32)(sint16)(state->current[0] >> 16);
        phase = (sint16)screen->phase;
        screen->x = (uint16)(value);
        value = (uint32)(sint16)(state->current[1] >> 16);
        screen->y = (uint16)(value);
        if ((sint16)previous != phase)
        {
            for (offset = 0; offset < 48; offset += 16)
            {
                if (r_s16(0x800FB828 + offset) == -1)
                    continue;
                red = r_u8(0x800FB82A + offset);
                green = r_u8(0x800FB82B + offset);
                blue = r_u8(0x800FB82C + offset);
                w_u8(0x800FB830 + offset, red);
                w_u8(0x800FB831 + offset, green);
                w_u8(0x800FB832 + offset, blue);
            }
            if ((sint16)front_flow.screen_changed == 1)
            {
                strings = r_u32(0x800FB0F4);
                panel = front_text_panel;
                text = r_u32(strings);
                text_length = 0u;
                if (panel)
                    while (r_u8(text + text_length) != 0u)
                        ++text_length;
                front_push_text_line(panel, panel ? (char *)psx_addr(text, (size_t)text_length + 1u) : NULL);
            }
        }
    }
    panel = front_text_panel;
    if (panel)
    {
        value = (uint32)(sint16)screen->x;
        panel = front_text_panel;
        panel->x = (uint32)(value + 4);
        value = (uint32)(sint16)screen->y;
        panel = front_text_panel;
        panel->y = (uint32)(value + 2);
    }
    if ((sint16)screen->phase == 2)
    {
        for (offset = 0; offset < 48; offset += 16)
        {
            if (r_s16(0x800FB828 + offset) == -1)
                continue;
            w_u8(0x800FB832 + offset, 0);
            w_u8(0x800FB831 + offset, 0);
            w_u8(0x800FB830 + offset, 0);
        }
    }
}

void front_free_screen_slide(FRONT_LINK *screen)
{
    FUNCTION_MARKER(0x8009C518, "FRONT.OVL");
    free(screen->private_state);
    screen->private_state = (void *)(0);
    front_links.sliding_pane = (FRONT_LINK *)(0);
}

uint32 front_initialize_string_fade(FRONT_LINK *screen)
{
    FRONT_FADE_STATE *state;
    FRONT_LINK *node;
    uint32 count, offset, component, value;
    uint8 **table, *color;
    uint8 (*saved)[4];
    sint32 type;
    FUNCTION_MARKER(0x8009C554, "FRONT.OVL");
    state = malloc(sizeof(*state));
    screen->private_state = (void *)(state);
    if (state)
    {
        state->factor = (uint32)((sint16)front_flow.screen_changed == 1 ? 0 : 15);
        state->count = (uint32)(0);
        node = screen->next;
        while (node)
        {
            type = (sint16)node->self_type;
            if (type == 28)
                break;
            if (type == 21)
            {
                count = state->count;
                state->count = (uint32)(count + 1);
            }
            node = node->next;
        }
        count = state->count;
        table = malloc((size_t)count * sizeof(*table));
        count = state->count;
        state->colors = (uint8 **)(table);
        saved = malloc((size_t)count * sizeof(*saved));
        state->saved = (uint8 (*)[4])(saved);
        node = screen->next;
        offset = 0;
        while (node)
        {
            type = (sint16)node->self_type;
            if (type == 28)
                break;
            if (type == 21)
            {
                table = state->colors;
                table[offset / 4] = node->base_color.bytes;
                for (component = 0; component < 3; ++component)
                {
                    table = state->colors;
                    color = table[offset / 4];
                    saved = state->saved;
                    value = color[component];
                    saved[offset / 4][component] = (uint8)(value);
                }
                if ((sint16)front_flow.screen_changed == 1)
                {
                    for (component = 0; component < 3; ++component)
                    {
                        table = state->colors;
                        color = table[offset / 4];
                        color[component] = (uint8)(0);
                    }
                }
                else
                {
                    for (component = 0; component < 3; ++component)
                    {
                        table = state->colors;
                        color = table[offset / 4];
                        value = color[component];
                        color[component] = (uint8)(value);
                    }
                }
                offset += 4;
            }
            node = node->next;
        }
    }
    screen->phase = (uint16)(1);
    return 1;
}

void front_update_string_fade(FRONT_LINK *screen)
{
    FRONT_FADE_STATE *state;
    uint32 factor, index, component, value, low, high;
    uint8 **table, *color;
    uint8 (*saved)[4];
    sint64 product;
    FUNCTION_MARKER(0x8009C7A0, "FRONT.OVL");
    state = screen->private_state;
    if (!state)
    {
        screen->phase = (uint16)((sint16)front_flow.closing == 1 ? 2 : 0);
        return;
    }
    if ((sint16)front_flow.closing == 1 && (sint16)front_flow.screen_changed == 1)
    {
        factor = state->factor;
        if ((sint32)factor > 0)
        {
            state->factor = (uint32)(factor - 1);
            screen->phase = (uint16)(1);
        }
        else
            screen->phase = (uint16)(2);
    }
    else
    {
        factor = state->factor;
        if ((sint32)factor < 15)
        {
            state->factor = (uint32)(factor + 1);
            screen->phase = (uint16)(1);
        }
        else
            screen->phase = (uint16)((sint16)front_flow.closing == 1 ? 2 : 0);
    }
    if ((sint32)state->count <= 0)
        return;
    index = 0;
    do
    {
        for (component = 0; component < 3; ++component)
        {
            saved = state->saved;
            factor = state->factor;
            value = saved[index][component];
            low = factor * value;
            product = (sint64)(sint32)low * (sint64)(sint32)0x88888889;
            table = state->colors;
            color = table[index];
            high = (uint32)((uint64)product >> 32);
            high += low;
            high = (uint32)((sint32)high >> 3);
            high -= (uint32)((sint32)low >> 31);
            color[component] = (uint8)(high);
        }
        ++index;
    } while ((sint32)index < (sint32)state->count);
}

void front_free_string_fade(FRONT_LINK *screen)
{
    FRONT_FADE_STATE *state;
    FUNCTION_MARKER(0x8009C968, "FRONT.OVL");
    state = screen->private_state;
    if (state)
    {
        free(state->colors);
        free(state->saved);
        free(screen->private_state);
    }
    screen->private_state = (void *)(0);
}

void front_prepare_card_icons(void)
{
    TEX_INFO info;
    uint32 image, source, pixels, destination, block, count, index, address, old;
    uint32 words[4];
    FUNCTION_MARKER(0x8009C9CC, "FRONT.OVL");
    w_u8(0x800F2DC0, 3);
    for (image = 0; image < 3; ++image)
    {
        texture_read_info(0x800BEC60 + image * 0xC4, &info);
        if (!image)
        {
            source = info.clut_data;
            pixels = info.pixel_data;
            destination = 0x800F2DC2;
            for (block = 0; block < 8; block += 3)
            {
                count = 8 - block;
                if (count > 3)
                    count = 3;
                for (index = 0; index < count; ++index)
                {
                    (void)r_u32(source + (block + index) * 4);
                    words[index] = r_u32(source + (block + index) * 4);
                }
                for (index = 0; index < count; ++index)
                {
                    address = destination + (block + index) * 4;
                    old = r_u32(address + 2);
                    w_u32(address + 2, (old & 0xFFFF0000) | (words[index] >> 16));
                    old = r_u32(address - 2);
                    w_u32(address - 2, (old & 0xFFFF) | (words[index] << 16));
                }
            }
            source = pixels;
        }
        else
            source = info.pixel_data;
        destination = 0x800F2DE2 + image * 128;
        for (block = 0; block < 128; block += 16)
        {
            for (index = 0; index < 4; ++index)
            {
                (void)r_u32(source + block + index * 4);
                words[index] = r_u32(source + block + index * 4);
            }
            for (index = 0; index < 4; ++index)
            {
                address = destination + block + index * 4;
                old = r_u32(address + 2);
                w_u32(address + 2, (old & 0xFFFF0000) | (words[index] >> 16));
                old = r_u32(address - 2);
                w_u32(address - 2, (old & 0xFFFF) | (words[index] << 16));
            }
        }
    }
}

void front_set_card_texture_layout(uint32 x, uint32 y, uint32 clut_x, uint32 clut_y)
{
    FUNCTION_MARKER(0x8009CCD8, "FRONT.OVL");
    w_u32(0x800F2F68, x);
    w_u32(0x800F2F6C, y);
    w_u32(0x800F2F70, clut_x);
    w_u32(0x800F2F74, clut_y);
}

void front_upload_card_icon(uint32 port, uint32 slot)
{
    PSX_RECT rectangle;
    uint32 x, y, source, frame, palette_y, palette_x;
    sint32 frames;
    FUNCTION_MARKER(0x8009CD00, "FRONT.OVL");
    if (!r_u32(0x800F2F64))
        return;
    rectangle.w = 4;
    rectangle.h = 16;
    x = r_u32(0x800F2F68);
    rectangle.x = (sint16)(x + (((port << 1) + port) << 2));
    y = r_u32(0x800F2F6C);
    rectangle.y = (sint16)(y + (slot << 4));
    source = (port << 13) + (slot << 9);
    frames = (sint32)r_u8(0x800F7092 + source) - 16;
    if (frames >= 4)
        frames = 3;
    if (frames > 0)
    {
        source = 0x800F7090 + (slot << 9) + (port << 13);
        for (frame = 0; frame < (uint32)frames; ++frame)
        {
            DrawSync(0);
            LoadImagePSX(&rectangle, (uint32 *)psx_addr(source + 128 + frame * 128, 128));
            rectangle.x = (sint16)((uint16)rectangle.x + 4);
        }
    }
    rectangle.w = 16;
    rectangle.h = 1;
    palette_y = r_u32(0x800F2F74);
    palette_x = r_u32(0x800F2F70);
    rectangle.x = (sint16)palette_x;
    rectangle.y = (sint16)(palette_y + slot + (port << 4) - port);
    DrawSync(0);
    source = 0x800F7090 + (slot << 9) + (port << 13) + 96;
    LoadImagePSX(&rectangle, (uint32 *)psx_addr(source, 32));
}

void front_clear_menu_transition(void)
{
    FUNCTION_MARKER(0x800A5708, "FRONT.OVL");
    front_flow.menu_transition = (uint16)(0);
}

void front_update_screen(void)
{
    STREAM_REQUEST *audio_request;
    uint32 pointer, timer, cycle, level, voice, product;
    sint32 volume, wave;
    FUNCTION_MARKER(0x8008D864, "FRONT.OVL");
    if (!front_flow.attract_requested)
    {
        audio_request = stream_slots.active;
        if (!audio_request->state && !(sint16)front_flow.selected_screen)
        {
            timer = front_attract.idle_frames;
            cycle = front_attract.cycle;
            ++timer;
            front_attract.idle_frames = (uint32)(timer);
            if ((sint32)cycle > 0 && (sint32)timer >= 601)
            {
                front_flow.attract_requested = (uint32)(1);
                front_clear_menu_transition();
            }
            else if ((sint32)front_attract.idle_frames >= 1801)
            {
                front_flow.attract_requested = (uint32)(1);
                front_clear_menu_transition();
                front_attract.cycle = (uint32)(1);
            }
        }
    }
    stream_update();
    sound_tick();
    volume = (sint16)audio_settings.effects;
    if (volume < 0)
        volume += 3;
    level = ((uint32)volume >> 2) & 0xFF;
    voice = sound_frontend.voice[0];
    sound_set_voice_volume(voice, level);
    volume = (sint16)audio_settings.effects;
    if (volume < 0)
        volume += 3;
    level = ((uint32)volume >> 2) & 0xFF;
    voice = sound_frontend.voice[1];
    sound_set_voice_volume(voice, level);
    wave = rsin((sint32)(front_timing.frame_counter << 5));
    product = (uint32)wave * 15;
    level = (((sint32)product >> 12) + 15) & 0xFF;
    voice = sound_frontend.voice[0];
    sound_set_voice_right(voice, level);
    wave = rcos((sint32)(front_timing.frame_counter << 5));
    product = (uint32)wave * 15;
    level = (((sint32)product >> 12) + 15) & 0xFF;
    voice = sound_frontend.voice[0];
    sound_set_voice_left(voice, level);
    wave = rcos((sint32)(front_timing.frame_counter << 6));
    product = (uint32)wave * 15;
    level = (((sint32)product >> 12) + 15) & 0xFF;
    voice = sound_frontend.voice[1];
    sound_set_voice_right(voice, level);
    wave = rsin((sint32)(front_timing.frame_counter << 6));
    product = (uint32)wave * 15;
    level = (((sint32)product >> 12) + 15) & 0xFF;
    voice = sound_frontend.voice[1];
    sound_set_voice_left(voice, level);
}

void front_close_display(void)
{
    uint32 count, table;
    FUNCTION_MARKER(0x8008E480, "FRONT.OVL");
    VSync(0);
    ResetGraph(1);
    PutDrawEnv((DRAWENV *)psx_addr(0x800FB878, 92));
    count = r_u32(0x801132A8);
    table = r_u32(0x801132BC);
    DrawOTag((uint32 *)psx_addr(table + (count << 2), 4));
    front_update_screen();
    DrawSync(0);
    VSync(0);
    front_swap_render_buffers();
    front_update_screen();
    DrawSync(0);
}

void front_initialize_display(void)
{
    uint32 pal, x, y, source, logo, size;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8008E27C, "FRONT.OVL");
    SetDispMask(0);
    SetDefDrawEnv((DRAWENV *)psx_addr(0x800FB878, 92), 0, 0, 640, 512);
    pal = video_standard;
    if (pal)
    {
        SetDefDispEnv((DISPENV *)psx_addr(0x800FB8D8, 20), 0, 0, 640, 512);
        w_u16(0x800FB8E6, 256);
    }
    else
        SetDefDispEnv((DISPENV *)psx_addr(0x800FB8D8, 20), 0, 0, 640, 480);
    w_u8(0x800FB8E8, 1);
    w_u8(0x800FB890, 1);
    w_u8(0x800FB88F, 1);
    pal = video_standard;
    x = (uint32)video_origin.x;
    y = (uint32)video_origin.y;
    w_u8(0x800FB88E, 0);
    w_u8(0x800FB891, 0);
    w_u8(0x800FB892, 0);
    w_u8(0x800FB893, 0);
    w_u8(0x800FB8EA, pal);
    w_u16(0x800FB8E0, x);
    w_u16(0x800FB8E2, y);
    PutDrawEnv((DRAWENV *)psx_addr(0x800FB878, 92));
    PutDispEnv((DISPENV *)psx_addr(0x800FB8D8, 20));
    front_clear_vram_regions(0);
    w_u8(0x800FB88F, 0);
    PutDrawEnv((DRAWENV *)psx_addr(0x800FB878, 92));
    front_initialize_glyph_widths();
    source = r_u32(0x800FB0EC);
    rectangle.x = 640;
    rectangle.y = 256;
    rectangle.w = 272;
    rectangle.h = 256;
    LoadImagePSX(&rectangle, (uint32 *)psx_addr(source, 272 * 256 * 2));
    DrawSync(0);
    heap_free(r_u32(0x800FB0EC));
    size = resource_file_size("CWLOGO.TIM");
    logo = heap_alloc_front(size);
    resource_load_into("CWLOGO.TIM", logo);
    texture_upload_at(logo, 912, 256, 896, 506);
    texture_decode_tim_native(logo + 4, (TEX_INFO *)psx_addr(0x800F30F8, 28));
    heap_free(logo);
    SetDispMask(1);
    VSync(0);
}
