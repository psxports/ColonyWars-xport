#include "game_functions.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

void front_draw_background(void)
{
    uint32 columns, points, phase, packets, colors, shift, row, column;
    const ATLAS_ENTRY *atlas;
    uint32 offset, component, delta_x, delta_y, square, intensity, light, value;
    uint32 base_index, index, color, packet, word, last_color, x0, x1, y0, y1;
    uint32 u0, u1, v0, v1, table, count, old, inactive;
    sint32 top, bottom, divisor, remainder, y_offset, exponent, depth, width, height;
    uint16 page;
    FUNCTION_MARKER(0x8009AF20, "FRONT.OVL");
    columns = r_u32(0x800FB854);
    points = r_u32(0x800FB864);
    bottom = r_s16(points + (columns << 2) + 6);
    top = r_s16(points + 2);
    phase = r_u32(0x800FB820);
    divisor = bottom - top;
    if (!divisor || (divisor == -1 && phase == 0x80000000))
        abort();
    remainder = (sint32)phase % divisor;
    packets = r_u32(0x800FB85C);
    points = r_u32(0x800FB864);
    colors = r_u32(0x800FB868);
    y_offset = divisor - remainder;
    atlas = &texture_atlas[(phase & 15) + 449];
    depth = atlas->depth;
    shift = (2 - (uint32)depth) & 31;
    if (r_s32(0x800FB858) >= 0)
    {
        row = 0;
        do
        {
            top = r_s16(points + 2);
            columns = r_u32(0x800FB854);
            y0 = (uint32)top + (uint32)y_offset;
            if ((sint32)columns >= 0)
            {
                column = 0;
                do
                {
                    x0 = (uint32)r_s16(points);
                    w_u8(colors, 8);
                    w_u8(colors + 1, 20);
                    w_u8(colors + 2, 16);
                    for (offset = 0; offset < 48; offset += 16)
                    {
                        exponent = r_s16(0x800FB828 + offset);
                        if (exponent == -1)
                            continue;
                        value = (uint32)r_s16(0x800FB824 + offset);
                        delta_x = x0 - value;
                        square = delta_x * delta_x;
                        value = (uint32)r_s16(0x800FB826 + offset);
                        delta_y = y0 - value;
                        square += delta_y * delta_y;
                        intensity = 176 - (uint32)((sint32)square >> ((uint32)exponent & 31));
                        if ((sint32)intensity < 0)
                            intensity = 0;
                        for (component = 0; component < 3; ++component)
                        {
                            light = r_u8(0x800FB830 + offset + component);
                            value = r_u8(colors + component);
                            square = intensity * light;
                            value += (uint32)((sint32)square >> 8);
                            w_u8(colors + component, value);
                        }
                    }
                    points += 4;
                    ++column;
                    columns = r_u32(0x800FB854);
                    colors += 4;
                } while ((sint32)column <= (sint32)columns);
            }
            ++row;
        } while ((sint32)row <= r_s32(0x800FB858));
    }
    if (r_s32(0x800FB858) > 0)
    {
        row = 0;
        do
        {
            columns = r_u32(0x800FB854);
            base_index = row * (columns + 1);
            points = r_u32(0x800FB864);
            top = r_s16(points + (base_index << 2) + 2);
            bottom = r_s16(points + ((base_index + columns) << 2) + 6);
            y0 = (uint32)top + (uint32)y_offset;
            y1 = (uint32)bottom + (uint32)y_offset;
            if ((sint32)columns > 0)
            {
                column = 0;
                do
                {
                    packet = packets;
                    index = (base_index + column) << 2;
                    color = r_u32(0x800FB868);
                    points = r_u32(0x800FB864);
                    color += index;
                    points += index;
                    value = r_u8(color);
                    x0 = (uint32)r_s16(points);
                    x1 = (uint32)r_s16(points + 4);
                    w_u8(packet + 4, value);
                    value = r_u8(color + 1);
                    w_u8(packet + 5, value);
                    value = r_u8(color + 2);
                    color += 4;
                    w_u8(packet + 6, value);
                    word = r_u32(color);
                    w_u32(packet + 16, word);
                    columns = r_u32(0x800FB854);
                    color += columns << 2;
                    word = r_u32(color);
                    w_u32(packet + 28, word);
                    last_color = r_u32(color + 4);
                    ++column;
                    w_u16(packet + 8, x0);
                    w_u16(packet + 10, y0);
                    w_u16(packet + 20, x1);
                    w_u16(packet + 22, y0);
                    w_u16(packet + 32, x0);
                    w_u16(packet + 34, y1);
                    w_u16(packet + 44, x1);
                    w_u16(packet + 46, y1);
                    w_u32(packet + 40, last_color);
                    u0 = (uint16)atlas->x;
                    v0 = (uint8)atlas->y;
                    width = atlas->width;
                    height = atlas->height;
                    u0 = (u0 & 63) << shift;
                    u1 = u0 + ((uint32)width << shift) - 1;
                    w_u8(packet + 12, u0);
                    w_u8(packet + 13, v0);
                    w_u8(packet + 24, u1);
                    w_u8(packet + 25, v0);
                    v1 = v0 + (uint32)height;
                    w_u8(packet + 36, u0);
                    w_u8(packet + 37, v1);
                    w_u8(packet + 48, u1);
                    w_u8(packet + 49, v1);
                    top = atlas->x;
                    bottom = atlas->y;
                    page = GetTPage(depth, 1, top, bottom);
                    w_u16(packet + 26, page);
                    count = r_u32(0x801132A8);
                    table = r_u32(0x801132BC);
                    AddPrim(psx_addr(table + (count << 2), 4), psx_addr(packet, 52));
                    columns = r_u32(0x800FB854);
                    packets += 52;
                } while ((sint32)column < (sint32)columns);
            }
            ++row;
        } while ((sint32)row < r_s32(0x800FB858));
    }
    old = r_u32(0x800FB85C);
    phase = r_u32(0x800FB820);
    inactive = r_u32(0x800FB860);
    ++phase;
    w_u32(0x800FB85C, inactive);
    w_u32(0x800FB860, old);
    w_u32(0x800FB820, phase);
}

uint32 front_configure_background_light(uint32 layer, uint32 x, uint32 y, uint32 color, uint32 falloff)
{
    uint32 offset, value;
    FUNCTION_MARKER(0x8009A458, "FRONT.OVL");
    offset = (uint32)((sint32)(layer << 16) >> 12);
    w_u16(0x800FB824 + offset, x);
    w_u16(0x800FB826 + offset, y);
    w_u8(0x800FB82A + offset, color);
    w_u8(0x800FB82B + offset, color >> 8);
    w_u8(0x800FB82C + offset, color >> 16);
    value = (uint32)(((uint64)(color & 255) * 0x4EC4EC4F) >> 34);
    w_u8(0x800FB82D + offset, value);
    value = (uint32)(((uint64)((color >> 8) & 255) * 0x4EC4EC4F) >> 34);
    w_u8(0x800FB82E + offset, value);
    value = (uint32)(((uint64)((color >> 16) & 255) * 0x4EC4EC4F) >> 34);
    w_u16(0x800FB828 + offset, falloff);
    w_u8(0x800FB82F + offset, value);
    return value;
}

void front_configure_background(uint32 columns, uint32 rows)
{
    uint32 count, first, second, points, colors, red, green, blue;
    FUNCTION_MARKER(0x8009A550, "FRONT.OVL");
    count = (columns + 1) * (rows + 1);
    w_u32(0x800FB854, columns);
    w_u32(0x800FB858, rows);
    first = heap_alloc_back(count * 52);
    columns = r_u32(0x800FB854);
    rows = r_u32(0x800FB858);
    count = (columns + 1) * (rows + 1);
    w_u32(0x800FB85C, first);
    second = heap_alloc_back(count * 52);
    columns = r_u32(0x800FB854);
    rows = r_u32(0x800FB858);
    count = (columns + 1) * (rows + 1);
    w_u32(0x800FB860, second);
    points = heap_alloc_back(count << 2);
    columns = r_u32(0x800FB854);
    rows = r_u32(0x800FB858);
    count = (columns + 1) * (rows + 1);
    w_u32(0x800FB864, points);
    colors = heap_alloc_back(count << 2);
    w_u32(0x800FB868, colors);
    front_configure_background_light(0, 320, 240, 0, 9);
    red = r_u8(0x800FB82A);
    green = r_u8(0x800FB82B);
    blue = r_u8(0x800FB82C);
    w_u8(0x800FB830, red);
    w_u8(0x800FB831, green);
    w_u8(0x800FB832, blue);
    front_configure_background_light(1, 40, 40, 0x105010, 9);
    red = r_u8(0x800FB83A);
    green = r_u8(0x800FB83B);
    blue = r_u8(0x800FB83C);
    w_u8(0x800FB840, red);
    w_u8(0x800FB841, green);
    w_u8(0x800FB842, blue);
    front_configure_background_light(2, 600, 440, 0x501010, 9);
    red = r_u8(0x800FB84A);
    green = r_u8(0x800FB84B);
    blue = r_u8(0x800FB84C);
    w_u8(0x800FB850, red);
    w_u8(0x800FB851, green);
    w_u8(0x800FB852, blue);
}

void front_initialize_background(void)
{
    uint32 first, second, pal, span, rows, columns, phase, points, colors;
    const ATLAS_ENTRY *atlas;
    uint32 step, shift, row, column, y_numerator, x_numerator, y, x, y_offset;
    uint32 offset, component, dx, dy, square, intensity, light, value, index, base_index;
    uint32 top, bottom, x0, x1, p0, p1, color, vertex, vertex_offset, u0, u1, v0, v1;
    sint32 exponent, depth, width, height, clut_x, clut_y;
    uint16 clut, page;
    FUNCTION_MARKER(0x8009A89C, "FRONT.OVL");
    first = r_u32(0x800FB85C);
    pal = video_standard;
    second = r_u32(0x800FB860);
    span = pal ? 480 : 448;
    rows = r_u32(0x800FB858);
    if (!rows)
        abort();
    step = (uint32)((sint32)span / (sint32)rows);
    phase = r_u32(0x800FB820);
    if (!step || (step == 0xFFFFFFFF && phase == 0x80000000))
        abort();
    y_offset = step - (uint32)((sint32)phase % (sint32)step);
    points = r_u32(0x800FB864);
    colors = r_u32(0x800FB868);
    atlas = &texture_atlas[(phase & 15) + 449];
    depth = atlas->depth;
    shift = (2 - (uint32)depth) & 31;
    if ((sint32)rows >= 0)
    {
        row = 0;
        y_numerator = 0;
        do
        {
            rows = r_u32(0x800FB858);
            if (!rows || (rows == 0xFFFFFFFF && y_numerator == 0x80000000))
                abort();
            y = (uint32)((sint32)y_numerator / (sint32)rows) + 2;
            columns = r_u32(0x800FB854);
            if ((sint32)columns >= 0)
            {
                column = 0;
                x_numerator = 0;
                do
                {
                    columns = r_u32(0x800FB854);
                    if (!columns || (columns == 0xFFFFFFFF && x_numerator == 0x80000000))
                        abort();
                    x = (uint32)((sint32)x_numerator / (sint32)columns);
                    w_u16(points + 2, y);
                    w_u16(points, x);
                    w_u8(colors, 8);
                    w_u8(colors + 1, 20);
                    w_u8(colors + 2, 16);
                    for (offset = 0; offset < 48; offset += 16)
                    {
                        exponent = r_s16(0x800FB828 + offset);
                        if (exponent == -1)
                            continue;
                        value = (uint32)r_s16(0x800FB824 + offset);
                        dx = x - value;
                        square = dx * dx;
                        value = (uint32)r_s16(0x800FB826 + offset);
                        dy = y - value;
                        square += dy * dy;
                        intensity = 176 - (uint32)((sint32)square >> ((uint32)exponent & 31));
                        if ((sint32)intensity < 0)
                            intensity = 0;
                        for (component = 0; component < 3; ++component)
                        {
                            light = r_u8(0x800FB830 + offset + component);
                            value = r_u8(colors + component);
                            square = intensity * light;
                            value += (uint32)((sint32)square >> 8);
                            w_u8(colors + component, value);
                        }
                    }
                    points += 4;
                    colors += 4;
                    columns = r_u32(0x800FB854);
                    ++column;
                    x_numerator += 640;
                } while ((sint32)column <= (sint32)columns);
            }
            rows = r_u32(0x800FB858);
            ++row;
            y_numerator += span;
        } while ((sint32)row <= (sint32)rows);
    }
    if (r_s32(0x800FB858) <= 0)
        return;
    row = 0;
    do
    {
        columns = r_u32(0x800FB854);
        base_index = row * (columns + 1);
        points = r_u32(0x800FB864);
        top = (uint32)r_s16(points + (base_index << 2) + 2);
        bottom = (uint32)r_s16(points + ((base_index + columns) << 2) + 6);
        if ((sint32)columns > 0)
        {
            top += y_offset;
            bottom += y_offset;
            column = 0;
            do
            {
                index = (base_index + column) << 2;
                points = r_u32(0x800FB864);
                x0 = (uint32)r_s16(points + index);
                x1 = (uint32)r_s16(points + index + 4);
                p0 = first;
                p1 = second;
                w_u8(p0 + 3, 12);
                w_u8(p0 + 7, 0x3C);
                w_u8(p1 + 3, 12);
                w_u8(p1 + 7, 0x3C);
                colors = r_u32(0x800FB868);
                color = colors + index;
                for (vertex = 0; vertex < 4; ++vertex)
                {
                    if (vertex == 2)
                    {
                        columns = r_u32(0x800FB854);
                        color += columns << 2;
                    }
                    else if (vertex)
                        color += 4;
                    vertex_offset = 4 + vertex * 12;
                    for (component = 0; component < 3; ++component)
                    {
                        value = r_u8(color + component);
                        w_u8(p0 + vertex_offset + component, value);
                    }
                    for (component = 0; component < 3; ++component)
                    {
                        value = r_u8(color + component);
                        w_u8(p1 + vertex_offset + component, value);
                    }
                }
                clut_x = atlas->clut_x;
                clut_y = atlas->clut_y;
                first += 52;
                clut = GetClut(clut_x, clut_y);
                w_u16(p0 + 14, clut);
                clut_x = atlas->clut_x;
                clut_y = atlas->clut_y;
                second += 52;
                clut = GetClut(clut_x, clut_y);
                w_u16(p1 + 14, clut);
                w_u16(p0 + 8, x0);
                w_u16(p0 + 10, top);
                w_u16(p0 + 20, x1);
                w_u16(p0 + 22, top);
                w_u16(p0 + 32, x0);
                w_u16(p0 + 34, bottom);
                w_u16(p0 + 44, x1);
                w_u16(p0 + 46, bottom);
                w_u16(p1 + 8, x0);
                w_u16(p1 + 10, top);
                w_u16(p1 + 20, x1);
                w_u16(p1 + 22, top);
                w_u16(p1 + 32, x0);
                w_u16(p1 + 34, bottom);
                w_u16(p1 + 44, x1);
                w_u16(p1 + 46, bottom);
                clut_x = atlas->x;
                clut_y = atlas->y;
                page = GetTPage(depth, 1, clut_x, clut_y);
                ++column;
                w_u16(p0 + 26, page);
                w_u16(p1 + 26, page);
                u0 = (uint16)atlas->x;
                v0 = (uint8)atlas->y;
                width = atlas->width;
                height = atlas->height;
                u0 = (u0 & 63) << shift;
                u1 = u0 + ((uint32)width << shift) - 1;
                v1 = v0 + (uint32)height;
                w_u8(p0 + 12, u0);
                w_u8(p0 + 13, v0);
                w_u8(p0 + 24, u1);
                w_u8(p0 + 25, v0);
                w_u8(p0 + 36, u0);
                w_u8(p0 + 37, v1);
                w_u8(p0 + 48, u1);
                w_u8(p0 + 49, v1);
                w_u8(p1 + 12, u0);
                w_u8(p1 + 13, v0);
                w_u8(p1 + 24, u1);
                w_u8(p1 + 25, v0);
                w_u8(p1 + 36, u0);
                w_u8(p1 + 37, v1);
                w_u8(p1 + 48, u1);
                w_u8(p1 + 49, v1);
                columns = r_u32(0x800FB854);
            } while ((sint32)column < (sint32)columns);
        }
        rows = r_u32(0x800FB858);
        ++row;
    } while ((sint32)row < (sint32)rows);
}

void front_store_screen_action(sint32 screen, sint32 action)
{
    uint32 offset;
    FUNCTION_MARKER(0x8008D4E8, "FRONT.OVL");
    offset = (uint32)((sint32)((uint32)screen << 16) >> 15);
    front_menu.screen_action[offset / 2] = (uint16)((uint32)action);
}

sint32 front_next_screen(void)
{
    uint32 buttons, attempts, selection, direction, index, record_offset;
    const FRONT_NAVIGATION *links, *info;
    const uint8 *direction_table;
    const FRONT_NAV_ACTION *table;
    const FRONT_CALLBACK *callback;
    uint32 target, forced, pending;
    sint32 enabled, initial, current, screen;
    FUNCTION_MARKER(0x8008D534, "FRONT.OVL");
    enabled = (sint16)front_flow.navigation_enabled;
    buttons = frame_buttons.pressed;
    attempts = 0;
    if (enabled)
    {
        initial = (sint16)front_flow.selected_action;
        links = front_navigation_current;
        for (;;)
        {
            selection = front_flow.selected_action;
            index = (uint32)(sint32)(sint16)(selection - 31);
            direction = 0xFFFFFFFF;
            if (buttons & 0x1000)
                direction = 0;
            else if (buttons & 0x4000)
                direction = 4;
            else if (buttons & 0x8000)
                direction = 8;
            else if (buttons & 0x2000)
                direction = 12;
            else if ((sint32)attempts > 0)
                direction = 0;
            if (direction != 0xFFFFFFFF)
            {
                direction_table = links->direction[direction / 4];
                selection = direction_table[index];
                front_flow.selected_action = (uint16)(selection);
            }
            current = (sint16)front_flow.selected_action;
            ++attempts;
            enabled = front_menu.action_state[(uint32)current - 31];
            if (!enabled || (initial == current && (sint32)attempts >= 2))
                break;
        }
        index = (uint32)current - 31;
        if (initial != current)
        {
            sound_play_sample_pitch(10, 128);
            sound_play_sample_pitch(10, 128);
        }
        else if ((sint16)front_flow.accept_enabled && (frame_buttons.pressed & 0x40))
        {
            sound_play_sample_pitch(11, 128);
            sound_play_sample_pitch(11, 128);
            info = front_navigation_current;
            table = info->actions;
            record_offset = (uint32)((sint32)(index << 16) >> 13);
            callback = table[record_offset / 8].callback;
            if (callback->action != NULL)
                callback->action();
            else
                (void)callback->value();
            screen = (sint16)front_flow.selected_screen;
            current = (sint16)front_flow.selected_action;
            front_store_screen_action(screen, current);
            info = front_navigation_current;
            table = info->actions;
            screen = (sint16)front_flow.selected_screen;
            target = table[record_offset / 8].next_screen;
            front_flow.screen_changed = (uint16)(screen == (sint32)target ? 0 : 1);
            info = front_navigation_current;
            front_flow.transition_pending = (uint16)(1);
            table = info->actions;
            return (sint32)table[(uint32)((sint32)(index << 16) >> 13) / 8].next_screen;
        }
    }
    pending = (uint32)(sint16)front_flow.transition_pending;
    if (!pending && front_flow.attract_requested != 1)
        return -1;
    forced = front_flow.forced_back;
    front_flow.transition_pending = (uint16)(1);
    if (!forced && !(frame_buttons.pressed & 0x10) && !front_flow.attract_requested)
        return -1;
    front_flow.result = (uint32)(1);
    sound_play_sample_pitch(11, 128);
    sound_play_sample_pitch(11, 128);
    screen = (sint16)front_flow.selected_screen;
    front_store_screen_action(screen, 31);
    info = front_navigation_current;
    screen = (sint16)front_flow.selected_screen;
    target = info->back_screen;
    front_flow.screen_changed = (uint16)(screen == (sint32)target ? 0 : 1);
    info = front_navigation_current;
    front_flow.navigation_enabled = (uint16)(1);
    front_flow.accept_enabled = (uint16)(1);
    front_flow.forced_back = (uint32)(0);
    return (sint32)info->back_screen;
}

void front_update_connection_label(void)
{
    uint32 state, format_address;
    const char *format;
    char *destination;
    size_t offset, span;
    FUNCTION_MARKER(0x800A52FC, "FRONT.OVL");
    if (!front_flow.running)
        w_u32(0x800F3080, 2);
    state = r_u32(0x800F3080);
    if ((sint32)state < 3)
    {
        state = r_u32(0x800F3080);
        format_address = r_u32(0x800BD364 + (state << 2));
    }
    else
        format_address = r_u32(0x800BD370);
    format = (const char *)psx_addr(format_address, 1);
    offset = (size_t)((uintptr_t)format - (uintptr_t)DRAM);
    if (offset >= PSX_DRAM_SIZE)
        abort();
    span = PSX_DRAM_SIZE - offset;
    format = (const char *)psx_addr(format_address, span);
    destination = (char *)psx_addr(0x800F3084, 1);
    offset = (size_t)((uintptr_t)destination - (uintptr_t)DRAM);
    if (offset >= PSX_DRAM_SIZE)
        abort();
    span = PSX_DRAM_SIZE - offset;
    destination = (char *)psx_addr(0x800F3084, span);
    sprintf(destination, format);
}

void front_present_still(uint32 *bitstream, uint32 format)
{
    PSX_RECT rectangle;
    DISPENV display;
    uint32 pal, x, y;
    FUNCTION_MARKER(0x8008DED0, "FRONT.OVL");
    VSync(0);
    SetDispMask(0);
    rectangle.x = 0;
    rectangle.y = 0;
    rectangle.w = 640;
    rectangle.h = 480;
    front_decode_still(bitstream, &rectangle, format);
    pal = video_standard;
    if (pal)
    {
        SetDefDispEnv(&display, 0, 0, 640, 512);
        w_u16(0x800FB8E6, 256);
    }
    else
        SetDefDispEnv(&display, 0, 0, 640, 480);
    pal = video_standard;
    display.isinter = 1;
    display.pad0 = (uint8)pal;
    display.isrgb24 = format != 0;
    x = (uint32)video_origin.x;
    y = (uint32)video_origin.y;
    display.screen.x = (sint16)x;
    display.screen.y = (sint16)y;
    PutDispEnv(&display);
    VSync(0);
    SetDispMask(1);
}

void front_show_startup_image(void)
{
    FUNCTION_MARKER(0x8008E034, "FRONT.OVL");
    front_present_still((uint32 *)psx_addr(0x800E15B8, 0x32CB0), 0);
}

void front_intro(void)
{
    FUNCTION_MARKER(0x8008E05C, "FRONT.OVL");
    SetDispMask(0);
    psx_bios_vsync_callback(NULL);
    front_flow.vsync_active = (uint32)(0);
    sound_tick();
    sound_tick();
    sound_tick();
    sound_tick();
    if (scene_files.intro_pending)
    {
        w_u32(0x800B7274, 1);
        w_u32(0x800B7270, 0);
        front_play_movie_with_sound_reset("\\INTRO.STR;1", 30);
        VSync(0);
        SetDispMask(0);
        w_u32(0x800B7274, 0);
        w_u32(0x800B7270, 1);
    }
    scene_files.intro_pending = 0;
}

void front_play_menu_movie(const char *path, uint32 parameter)
{
    DISPENV display;
    DRAWENV draw;
    PSX_RECT rectangle;
    uint32 words[23], index, x, y, sample, flags;
    sint32 voice;
    FUNCTION_MARKER(0x800A93B8, "FRONT.OVL");
    VSync(0);
    ResetGraph(1);
    PutDrawEnv((DRAWENV *)psx_addr(0x800FB878, 92));
    front_swap_render_buffers();
    front_update_screen();
    stream_stop();
    stream_cancel_current();
    for (index = 0; index < 20; ++index)
    {
        VSync(0);
        front_update_screen();
    }
    psx_bios_vsync_callback(NULL);
    sound_stop_voice(sound_frontend.voice[0]);
    sound_tick();
    sound_stop_voice(sound_frontend.voice[1]);
    sound_tick();
    sound_tick();
    sound_tick();
    front_play_movie_with_sound_reset(path, parameter);
    DrawSync(0);
    SetDispMask(0);
    for (index = 0; index < 5; ++index)
    {
        (void)r_u32(0x800FB8D8 + index * 4);
        words[index] = r_u32(0x800FB8D8 + index * 4);
    }
    memcpy(&display, words, 20);
    for (index = 0; index < 23; ++index)
        words[index] = r_u32(0x800FB878 + index * 4);
    memcpy(&draw, words, 92);
    x = (uint32)video_origin.x;
    y = (uint32)video_origin.y;
    display.screen.h = 240;
    draw.dfe = 0;
    display.screen.x = (sint16)x;
    display.screen.y = (sint16)y;
    PutDrawEnv(&draw);
    PutDispEnv(&display);
    VSync(0);
    rectangle.x = 0;
    rectangle.y = 0;
    rectangle.w = 640;
    rectangle.h = 256;
    ClearImage(&rectangle, 0, 0, 0);
    DrawSync(0);
    VSync(0);
    rectangle.x = 0;
    rectangle.y = 256;
    rectangle.w = 640;
    rectangle.h = 256;
    ClearImage(&rectangle, 0, 0, 0);
    DrawSync(0);
    PutDispEnv((DISPENV *)psx_addr(0x800FB8D8, 20));
    VSync(0);
    SetDispMask(1);
    sample = (uint32)sound_sample_handles[6];
    flags = sound_control.default_flags;
    voice = sound_reserve_voice((sint32)sample, 50, 15, 15, 256, flags);
    sample = (uint32)sound_sample_handles[6];
    flags = sound_control.default_flags;
    sound_frontend.voice[0] = (uint32)((uint32)voice);
    voice = sound_reserve_voice((sint32)sample, 50, 15, 15, 137, flags);
    sound_frontend.voice[1] = (uint32)((uint32)voice);
    VSync(0);
    psx_bios_vsync_callback(front_vsync);
}

void front_play_intro_from_menu(void)
{
    FUNCTION_MARKER(0x800A96B4, "FRONT.OVL");
    front_play_menu_movie("\\INTRO.STR;1", 30);
}

void front_show_still_beea8(void)
{
    FUNCTION_MARKER(0x8008DFE4, "FRONT.OVL");
    front_present_still((uint32 *)psx_addr(0x800BEEA8, 0x553C0), 1);
}

void front_show_still_eac00(void)
{
    FUNCTION_MARKER(0x8008E00C, "FRONT.OVL");
    front_present_still((uint32 *)psx_addr(0x800EAC00, 0x29668), 0);
}

sint32 front_prompt_movie_disc(const char *path)
{
    FUNCTION_MARKER(0x8008A020, "FRONT.OVL");
    return game_validate_data_disc() ? 0 : -1;
}

void front_noop_b838(void)
{
    FUNCTION_MARKER(0x8008B838, "FRONT.OVL");
    /* Original body only returns */
}

void front_noop_b840(void)
{
    FUNCTION_MARKER(0x8008B840, "FRONT.OVL");
    /* Original body only returns */
}

uint32 front_reset_action_word(void)
{
    FUNCTION_MARKER(0x8008B848, "FRONT.OVL");
    front_menu.screen_action[43] = (uint16)(31);
    return 31;
}

FRONT_LINK *front_find_pane(sint32 action)
{
    FRONT_LINK *pane;
    sint32 current;
    FUNCTION_MARKER(0x8008D3DC, "FRONT.OVL");
    pane = front_links.panes;
    action = (sint16)action;
    current = (sint16)pane->action;
    while (current != action)
    {
        pane = pane->next_pane;
        current = (sint16)pane->action;
    }
    return pane;
}

uint32 front_update_menu_frame(void)
{
    const FRONT_CALLBACK *screen_callback;
    uint32 gate, active, inactive, count, packets, root;
    FRONT_LINK *pane, *draw_root;
    const FRONT_PANE_CALLBACK *target;
    uint32 ready, done = 0, previous, buttons, delay;
    sint32 next;
    FUNCTION_MARKER(0x8008DC5C, "FRONT.OVL");
    gate = r_u32(0x800B7378);
    if (gate)
        return gate;
    gate = r_u32(0x800B73A8);
    if (gate)
        return gate;
    inactive = r_u32(0x801132C0);
    active = r_u32(0x801132BC);
    w_u32(0x801132BC, inactive);
    root = r_u32(0x801132BC);
    count = r_u32(0x801132A8);
    w_u32(0x801132B4, 0);
    w_u32(0x801132C0, active);
    packets = r_u32(root + 0x7CC);
    w_u32(0x801132B8, packets);
    ++count;
    ClearOTagR((uint32 *)psx_addr(inactive, (sint32)count > 0 ? count * 4 : 4), (sint32)count);
    draw_root = front_links.draw_panes;
    if (draw_root)
        front_draw_screen_list(draw_root);
    delay = 0x251A;
    do
    {
        previous = delay;
        --delay;
    } while ((sint32)previous >= 0);
    if (!r_u32(0x800B73A8))
    {
        PutDrawEnv((DRAWENV *)psx_addr(0x800FB878, 92));
        count = r_u32(0x801132A8);
        inactive = r_u32(0x801132C0);
        DrawOTag((uint32 *)psx_addr(inactive + (count << 2), 4));
    }
    if (!(sint16)front_flow.closing)
    {
        pane = front_links.draw_panes;
        ready = 1;
        while (pane)
        {
            if ((sint16)pane->phase == 1)
                ready = 0;
            pane = pane->next_pane;
        }
        if (ready == 1)
        {
            next = front_next_screen();
            if ((sint16)next != -1)
            {
                front_flow.selected_screen = (uint16)((uint32)next);
                front_flow.closing = (uint16)(1);
            }
        }
    }
    if (front_callbacks.has_previous_update == 1)
    {
        screen_callback = front_callbacks.previous_update;
        if (screen_callback == NULL)
            abort();
        if (screen_callback->action != NULL)
            screen_callback->action();
        else
            (void)screen_callback->value();
    }
    if ((sint16)front_flow.closing == 1 || !front_flow.running)
        done = 1;
    pane = front_links.draw_panes;
    while (pane)
    {
        target = pane->update;
        if (target->action != NULL)
            target->action();
        else if (target->receiver_action != NULL)
            target->receiver_action(pane);
        else
            (void)target->receiver_value(pane);
        if ((sint16)pane->phase != 2)
            done = 0;
        pane = pane->next_pane;
    }
    previous = frame_buttons.held;
    front_flow.all_panes_closed = (uint16)(done);
    frame_buttons.previous = previous;
    buttons = (uint32)pad_update(0);
    previous = frame_buttons.previous;
    frame_buttons.held = buttons;
    frame_buttons.pressed = (buttons ^ previous) & buttons;
    return buttons;
}

void front_noop_f37c(void)
{
    FUNCTION_MARKER(0x8008F37C, "FRONT.OVL");
    /* Original body only returns */
}

uint32 front_leave_menu(void)
{
    uint32 x, y;
    FUNCTION_MARKER(0x8008F384, "FRONT.OVL");
    front_flow.running = (uint8)(0);
    front_clear_menu_transition();
    if (video_standard)
    {
        x = (uint32)video_saved_origin[VIDEO_PAL].x;
        y = (uint32)video_saved_origin[VIDEO_PAL].y;
    }
    else
    {
        x = (uint32)video_saved_origin[VIDEO_NTSC].x;
        y = (uint32)video_saved_origin[VIDEO_NTSC].y;
    }
    video_origin.x = (sint32)(x);
    video_origin.y = (sint32)(y);
    return x;
}



uint32 front_replace_text_byte(uint32 text, uint32 from, uint32 to)
{
    uint32 value;
    FUNCTION_MARKER(0x8008F4DC, "FRONT.OVL");
    value = r_u8(text);
    from &= 255;
    while (value)
    {
        if (value == from)
            w_u8(text, to);
        value = r_u8(++text);
    }
    return 0;
}

void front_uppercase_text(char *text)
{
    uint32 value;
    FUNCTION_MARKER(0x8008F518, "FRONT.OVL");
    value = (uint8)*text;
    while (value)
    {
        value = (uint32)toupper((int)value);
        *(uint8 *)text = (uint8)value;
        value = (uint8)*++text;
    }
}

void front_build_model_bounds(MODEL_RECORD *model, FRONT_MODEL_BOUNDS *bounds)
{
    sint32 minimum[3] = {0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF};
    sint32 maximum[3] = {0, 0, 0};
    sint32 candidates[4];
    uint32 descriptor;
    uint32 vertices;
    sint32 count;
    sint32 index;
    uint32 axis;
    sint32 value;
    sint32 extent;
    sint32 min_x;
    sint32 min_y;
    sint32 min_z;
    sint32 max_x;
    sint32 max_z;
    sint32 shift_x;
    sint32 shift_y;
    sint32 shift_z;
    uint32 center;
    uint32 counter;
    uint32 selected;
    uint32 record;
    FUNCTION_MARKER(0x8008F56C, "FRONT.OVL");
    descriptor = model->mesh;
    count = r_s32(descriptor + 4);
    vertices = r_u32(descriptor);
    for (index = 0; index < count; ++index)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            value = r_s16(vertices + axis * 2);
            if (value < minimum[axis])
                minimum[axis] = value;
            if (value > maximum[axis])
                maximum[axis] = value;
        }
        vertices += 8;
    }
    extent = minimum[0] < 0 ? -minimum[0] : minimum[0];
    value = minimum[1] < 0 ? -minimum[1] : minimum[1];
    bounds->minimum[0] = (sint16)(minimum[0]);
    bounds->minimum[1] = (sint16)(minimum[1]);
    bounds->minimum[2] = (sint16)(minimum[2]);
    model->radius = extent;
    model->extent_x = (sint16)maximum[0];
    model->extent_y = (sint16)maximum[1];
    model->extent_z = (sint16)maximum[2];
    if (extent < value)
        model->radius = value;
    candidates[0] = minimum[2];
    candidates[1] = maximum[0];
    candidates[2] = maximum[1];
    candidates[3] = maximum[2];
    for (index = 0; index < 4; ++index)
    {
        extent = (sint32)model->radius;
        value = candidates[index] < 0 ? -candidates[index] : candidates[index];
        if (extent < value)
            model->radius = value;
    }
    center = 0 - ((uint32)minimum[0] + (uint32)maximum[0]);
    center += center >> 31;
    bounds->center.vx = (sint16)((sint32)center >> 1);
    center = 0 - ((uint32)minimum[1] + (uint32)maximum[1]);
    center += center >> 31;
    bounds->center.vy = (sint16)((sint32)center >> 1);
    center = 0 - ((uint32)minimum[2] + (uint32)maximum[2]);
    center += center >> 31;
    bounds->center.vz = (sint16)((sint32)center >> 1);
    max_x = model->extent_x;
    min_x = bounds->minimum[0];
    min_y = bounds->minimum[1];
    extent = max_x - min_x;
    if (extent < 0)
        extent = -extent;
    bounds->half_extent = (uint32)(extent);
    value = model->extent_y - min_y;
    if (value < 0)
        value = -value;
    if (extent < value)
        bounds->half_extent = (uint32)(value);
    max_z = model->extent_z;
    min_z = bounds->minimum[2];
    extent = (sint32)bounds->half_extent;
    value = max_z - min_z;
    if (value < 0)
        value = -value;
    if (extent < value)
        bounds->half_extent = (uint32)(value);
    center = bounds->half_extent;
    min_z = bounds->minimum[2];
    center += center >> 31;
    bounds->half_extent = (uint32)((sint32)center >> 1);
    max_z = model->extent_z;
    bounds->scale_shift = (sint16)(-2);
    center = bounds->half_extent;
    value = max_z - min_z;
    if (value < 0)
        value = -value;
    bounds->radius = (sint16)(center);
    bounds->depth = (uint32)(value);
    if ((sint16)center >= 10001)
    {
        do
        {
            center = (uint32)bounds->radius;
            center += center >> 31;
            counter = (uint16)bounds->scale_shift;
            bounds->radius = (sint16)((sint32)center >> 1);
            value = bounds->radius;
            bounds->scale_shift = (sint16)(counter - 1);
        } while (value >= 10001);
    }
    shift_x = bounds->scale_shift;
    value = bounds->center.vx;
    shift_y = bounds->scale_shift;
    bounds->center.vx = (sint16)(value >> ((0 - (uint32)shift_x) & 31));
    value = bounds->center.vy;
    shift_z = bounds->scale_shift;
    bounds->center.vy = (sint16)(value >> ((0 - (uint32)shift_y) & 31));
    value = bounds->center.vz;
    selected = r_u32(0x8010D0D8);
    bounds->center.vz = (sint16)(value >> ((0 - (uint32)shift_z) & 31));
    record = (((selected << 3) + selected) << 5) - selected;
    record = r_u32(0x800BC6D0) + (record << 2);
    value = r_s32(record + 0x40);
    bounds->spin_step = (sint16)(30);
    while (value > 0)
    {
        counter = (uint16)bounds->spin_step;
        value >>= 1;
        bounds->spin_step = (sint16)(counter - 3);
    }
}



uint32 front_init_model_lighting(void)
{
    MATRIX light = {0};
    FUNCTION_MARKER(0x8008FDF8, "FRONT.OVL");
    light.m[0][0] = 4096;
    light.m[1][1] = 4096;
    light.m[2][2] = 4096;
    SetLightMatrix(&light);
    SetBackColor(96, 96, 96);
    light_set_color(0, 0, 0, 0);
    light_set_direction(0, 0, 1000, 1000);
    light_set_color(1, 128, 128, 128);
    light_set_direction(1, 1000, (uint32)-1000, 1000);
    light_set_color(2, 0, 0, 0);
    return light_set_direction(2, 0, 1000, 1000);
}

uint32 front_init_model_preview(void)
{
    uint32 object;
    uint32 slot;
    uint32 offset;
    sint32 model_index;
    uint32 record_index;
    uint32 record;
    FRONT_MODEL_BOUNDS *bounds;
    uint32 base;
    uint32 camera;
    uint32 value;
    uint32 center;
    sint32 shift;
    FUNCTION_MARKER(0x8008FEC8, "FRONT.OVL");
    object_update_all();
    object_initialize_pool();
    front_init_model_lighting();
    object = front_create_model_object(1, 0, 0, 0, 0);
    matrix_set_identity(object + 0x11C);
    w_u32(0x80040FDC, object);
    w_u32(object + 0x40, 0x8008FC10);
    w_u32(object + 8, 0);
    w_u32(object + 0xC, 0);
    w_u32(object + 0x10, 0);
    w_u32(0x80040C94, object);
    for (slot = 0; slot < 2; ++slot)
    {
        offset = slot * 56;
        model_index = r_s32(0x800F6FA4 + offset);
        if (model_index < 0)
            continue;
        record_index = r_u32(0x800F6FA0 + offset);
        object = front_create_model_object(model_index, 0, 0, 0, 0);
        base = frame_number;
        w_u32(object + 0x3C, 0x8002493C);
        w_u32(0x800BC6CC, 0);
        w_u32(object + 0x38, 0x80090144);
        w_u32(0x800FB80C, base);
        matrix_set_identity(object + 0x11C);
        record = (((record_index << 3) + record_index) << 5) - record_index;
        record = r_u32(0x800BC6D0) + (record << 2);
        XASSERT((uint32)model_index < FRONT_MODEL_CAPACITY);
        bounds = &front_preview.bounds[model_index];
        center = (uint32)bounds->center.vx;
        value = r_u32(record + 0x28);
        w_u32(object + 8, value + center);
        center = (uint32)bounds->center.vy;
        value = r_u32(record + 0x2C);
        w_u32(object + 0xC, value + center);
        value = (uint32)bounds->radius;
        value = (uint32)((sint32)((value << 1) + value) >> 1);
        w_u32(record + 0x30, value);
        center = (uint32)bounds->center.vz;
        camera = r_u32(0x80040FDC);
        w_u32(object + 0x20, 2300);
        w_u32(object + 0x24, 4000);
        w_u32(object + 0x10, value + center);
        value = (uint32)r_s16(camera + 0x128);
        value = (value << 2) + value;
        value -= value << 4;
        w_u32(object + 0xFC, (sint32)value >> 12);
        value = (uint32)r_s16(camera + 0x12A);
        value = (value << 2) + value;
        value -= value << 4;
        w_u32(object + 0x100, (sint32)value >> 12);
        value = (uint32)r_s16(camera + 0x12C);
        w_u32(object + 0x40, 0x80090274);
        value = (value << 2) + value;
        value -= value << 4;
        w_u32(object + 0x104, (sint32)value >> 12);
        shift = bounds->scale_shift;
        w_u32(object + 0xA8, 0);
        w_u32(object + 0xAC, 0);
        w_u32(object + 0xB0, slot);
        w_u16(object + 0x24C, 360);
        w_u32(object + 0x84, shift);
        w_u32(0x800F6F9C + offset, object);
    }
    return 0;
}

uint32 front_start_model_preview(void)
{
    FUNCTION_MARKER(0x80090124, "FRONT.OVL");
    return front_init_model_preview();
}

void front_draw_preview_model(uint32 object)
{
    MODEL_RECORD *model;
    uint32 slot_x;
    uint32 slot_y;
    uint32 x;
    uint32 y;
    uint32 index;
    uint32 mesh;
    FUNCTION_MARKER(0x80090144, "FRONT.OVL");
    slot_x = r_u32(object + 0xB0);
    slot_y = r_u32(object + 0xB0);
    x = r_u32(0x800F6FCC + slot_x * 56);
    y = r_u32(0x800F6FD0 + slot_y * 56);
    video_view.geom_x = (sint32)(x);
    video_view.geom_y = (sint32)(y);
    system_set_projection_offset((sint32)x, (sint32)y);
    system_set_projection_distance((sint32)front_projection_distance);
    index = r_u32(object + 0x74);
    index += r_u32(object + 0xA8);
    XASSERT(index < MODEL_CAPACITY);
    model = &model_table.records[index];
    mesh = model->mesh;
    w_u32(object + 0x64, mesh);
    mesh = r_u32(object + 0x64);
    w_u32(object + 0x68, 0);
    if (!mesh)
    {
        index = r_u32(object + 0x74);
        w_u32(object + 0xA8, 0);
        XASSERT(index < MODEL_CAPACITY);
        model = &model_table.records[index];
        w_u32(object + 0x64, model->mesh);
    }
    object_draw_primitives(object);
    x = (uint32)video_view.center_x;
    y = (uint32)video_view.center_y;
    video_view.geom_x = (sint32)(x);
    video_view.geom_y = (sint32)(y);
    system_set_projection_offset((sint32)x, (sint32)y);
    system_set_projection_distance(video_view.projection);
}

uint32 front_rotate_preview_model(uint32 object)
{
    uint32 slot;
    uint32 step;
    uint32 half;
    uint32 x;
    uint32 y;
    uint32 z;
    FUNCTION_MARKER(0x80090274, "FRONT.OVL");
    slot = r_u32(object + 0xB0);
    w_u32(object + 0x3C, 0x8002D2BC);
    w_u16(object + 0x24C, 0);
    step = r_u32(0x800F6FA8 + slot * 56);
    w_u32(0x800BC6CC, 1);
    if (!step)
        return 1;
    x = r_u32(object + 0x20);
    slot = r_u32(object + 0xB0);
    w_u32(object + 0x20, x + step);
    y = r_u32(object + 0x24);
    step = r_u32(0x800F6FA8 + slot * 56);
    slot = r_u32(object + 0xB0);
    z = r_u32(object + 0x28);
    w_u32(object + 0x24, y + step);
    half = r_u32(0x800F6FA8 + slot * 56);
    half += half >> 31;
    half = (uint32)((sint32)half >> 1);
    w_u32(object + 0x28, z + 1 + half);
    return half;
}

uint32 front_update_preview_camera(uint32 object)
{
    uint32 camera;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 factor;
    uint32 value;
    FUNCTION_MARKER(0x8008FC10, "FRONT.OVL");
    camera = r_u32(0x80040FDC);
    camera_state.mode = 3;
    matrix_copy_rotation_to_native(&camera_state.view, camera + 0x11C);
    if (video_view.width == 512)
    {
        x = (uint32)(camera_state.view.m[0][0] * 8 / 5);
        y = (uint32)(camera_state.view.m[0][1] * 8 / 5);
        z = (uint32)(camera_state.view.m[0][2] * 8 / 5);
        camera_state.view.m[0][0] = (sint16)x;
        camera_state.view.m[0][1] = (sint16)y;
        camera_state.view.m[0][2] = (sint16)z;
    }
    factor = r_u32(0x800F6F98);
    if ((sint32)factor < 8)
    {
        x = (uint32)camera_state.view.m[1][0] * factor;
        if ((sint32)x < 0)
            x += 7;
        y = (uint32)camera_state.view.m[1][1] * factor;
        camera_state.view.m[1][0] = (sint16)((sint32)x >> 3);
        if ((sint32)y < 0)
            y += 7;
        z = (uint32)camera_state.view.m[1][2] * factor;
        camera_state.view.m[1][1] = (sint16)((sint32)y >> 3);
        if ((sint32)z < 0)
            z += 7;
        camera_state.view.m[1][2] = (sint16)((sint32)z >> 3);
    }
    camera = r_u32(0x80040FDC);
    value = (uint32)r_s16(camera + 0x128);
    value = (value << 2) + value;
    value -= value << 4;
    w_u32(object + 0xFC, (sint32)value >> 12);
    value = (uint32)r_s16(camera + 0x12A);
    value = (value << 2) + value;
    value -= value << 4;
    w_u32(object + 0x100, (sint32)value >> 12);
    value = (uint32)r_s16(camera + 0x12C);
    w_u32(0x80040C94, object);
    value = (value << 2) + value;
    value -= value << 4;
    value = (uint32)((sint32)value >> 12);
    w_u32(object + 0x104, value);
    return value;
}

uint32 front_reset_menu_packet_lists(void)
{
    uint32 base;
    FUNCTION_MARKER(0x800ADD28, "FRONT.OVL");
    base = r_u32(0x800FB7B0);
    w_u32(0x800FB7B4, 0);
    w_u32(0x800FB7C8, base);
    w_u32(0x800FB7C4, base);
    w_u32(0x800FB7C0, base);
    w_u32(0x800FB7BC, base);
    w_u32(0x800FB7B8, base);
    return base;
}

uint32 front_allocate_cached_text(uint32 packet_capacity, uint32 text_capacity)
{
    uint32 allocation;
    FUNCTION_MARKER(0x800B64EC, "FRONT.OVL");
    w_u32(0x8010D100, 0);
    w_u32(0x8010D110, 0);
    w_u32(0x8010D108, 0);
    w_u32(0x8010D10C, packet_capacity);
    w_u32(0x8010D104, text_capacity);
    allocation = heap_alloc_back(packet_capacity * 20);
    w_u32(0x8010D0F8, allocation);
    allocation = heap_alloc_back(packet_capacity * 20);
    w_u32(0x8010D0FC, allocation);
    allocation = heap_alloc_back(text_capacity << 3);
    w_u32(0x8010D114, allocation);
    return allocation;
}

uint32 front_create_cached_text(uint32 text, uint32 x, uint32 y, uint32 color)
{
    uint32 identifier;
    uint32 index;
    uint32 descriptor;
    uint32 offset;
    uint32 glyph;
    const ATLAS_ENTRY *atlas;
    uint32 bank;
    uint32 shift;
    uint32 first;
    uint32 second;
    uint32 value;
    uint32 character;
    uint32 page = 0;
    sint32 previous_page = 0;
    sint32 depth;
    sint32 atlas_x;
    sint32 atlas_y;
    FUNCTION_MARKER(0x800B65E8, "FRONT.OVL");
    if (r_u8(text) & 128)
        return r_u32(0x8010D108);
    identifier = r_u32(0x8010D108);
    index = r_u32(0x8010D110);
    w_u32(0x8010D108, identifier + 1);
    descriptor = r_u32(0x8010D114) + (identifier << 3);
    w_u32(descriptor, index);
    w_u32(descriptor + 4, 0);
    character = r_u8(text);
    offset = index * 20;
    while (character)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
            x += 4;
        else
        {
            bank = front_font.bank;
            atlas = &texture_atlas[glyph + bank];
            atlas_x = atlas->x;
            depth = atlas->depth;
            atlas_y = atlas->y;
            shift = (2 - (uint32)depth) & 31;
            page = GetTPage(depth, 1, atlas_x, atlas_y);
            if (!previous_page)
                previous_page = (sint16)page;
            if (previous_page != (sint16)page)
            {
                ++index;
                first = r_u32(0x8010D0F8) + offset;
                second = r_u32(0x8010D0FC) + offset;
                SetDrawMode((DR_MODE *)psx_addr(first, 12), 0, 1, (uint16)previous_page, NULL);
                SetDrawMode((DR_MODE *)psx_addr(second, 12), 0, 1, (uint16)previous_page, NULL);
                previous_page = (sint16)page;
                offset += 20;
                w_u32(descriptor + 4, r_u32(descriptor + 4) + 1);
            }
            first = r_u32(0x8010D0F8) + offset;
            second = r_u32(0x8010D0FC) + offset;
            w_u8(first + 3, 4);
            w_u8(first + 7, 0x64);
            w_u8(second + 3, 4);
            w_u8(second + 7, 0x64);
            w_u16(first + 8, x);
            w_u16(second + 8, x);
            w_u16(first + 10, y);
            w_u16(second + 10, y);
            value = (uint16)atlas->x;
            w_u8(first + 12, (value & 63) << shift);
            value = (uint16)atlas->x;
            w_u8(second + 12, (value & 63) << shift);
            w_u8(first + 13, (uint16)atlas->y);
            w_u8(second + 13, (uint16)atlas->y);
            w_u16(first + 16, (uint16)atlas->advance);
            w_u16(second + 16, (uint16)atlas->advance);
            w_u16(first + 18, (uint16)atlas->height);
            w_u16(second + 18, (uint16)atlas->height);
            atlas_x = atlas->clut_x;
            atlas_y = atlas->clut_y;
            ++index;
            w_u16(first + 14, GetClut(atlas_x, atlas_y));
            atlas_x = atlas->clut_x;
            atlas_y = atlas->clut_y;
            offset += 20;
            w_u16(second + 14, GetClut(atlas_x, atlas_y));
            w_u8(first + 4, color);
            w_u8(first + 5, color >> 8);
            w_u8(first + 6, color >> 16);
            w_u8(second + 4, color);
            w_u8(second + 5, color >> 8);
            w_u8(second + 6, color >> 16);
            value = (uint32)atlas->advance;
            x += value;
            w_u32(descriptor + 4, r_u32(descriptor + 4) + 1);
        }
        character = r_u8(++text);
    }
    first = r_u32(0x8010D0F8) + index * 20;
    second = r_u32(0x8010D0FC) + index * 20;
    ++index;
    SetDrawMode((DR_MODE *)psx_addr(first, 12), 0, 1, (uint16)page, NULL);
    SetDrawMode((DR_MODE *)psx_addr(second, 12), 0, 1, (uint16)page, NULL);
    w_u32(descriptor + 4, r_u32(descriptor + 4) + 1);
    w_u32(0x8010D110, index);
    return identifier;
}

uint32 front_initialize_ship_view(void)
{
    uint32 index;
    uint32 label;
    uint32 width;
    uint32 maximum;
    uint32 target;
    uint32 x;
    uint32 y;
    uint32 spacing;
    uint32 text;
    uint32 value;
    FUNCTION_MARKER(0x80090338, "FRONT.OVL");
    front_configure_layer(0, 0xFFFFFFFF, 169);
    front_reset_menu_packet_lists();
    label = r_u32(0x800F26E0);
    front_font.bank = 83;
    width = front_text_width(label);
    w_u32(0x800BC600, width);
    for (index = 1; index < 4; ++index)
    {
        label = r_u32(0x800F26E0 + index * 8);
        width = front_text_width(label);
        maximum = r_u32(0x800BC600);
        if ((sint32)maximum < (sint32)width)
            w_u32(0x800BC600, width);
    }
    label = r_u32(0x800F26E4);
    width = front_text_width(label);
    w_u32(0x800BC604, width);
    for (index = 1; index < 4; ++index)
    {
        label = r_u32(0x800F26E4 + index * 8);
        width = front_text_width(label);
        maximum = r_u32(0x800BC604);
        if ((sint32)maximum < (sint32)width)
            w_u32(0x800BC604, width);
    }
    front_allocate_cached_text(300, 30);
    y = r_u32(0x800BC610);
    spacing = r_u32(0x800BC618);
    x = r_u32(0x800BC60C);
    y += spacing * 4;
    for (index = 0; index < 8; ++index)
    {
        if (index && !(index & 1))
            y += r_u32(0x800BC618);
        label = r_u32(0x800F26E0 + index * 4);
        text = front_create_cached_text(label, x + (index & 1) * 170, y, 0x808080);
        w_u32(0x800F7014 + index * 4, text);
    }
    y = 105;
    for (index = 0; index < 7; ++index)
    {
        if (index)
            y += r_u32(0x800BC618);
        label = r_u32(0x800F26B4 + index * 4);
        width = front_text_width(label);
        if (!index || r_s32(0x800BC608) < (sint32)width)
            w_u32(0x800BC608, width);
        label = r_u32(0x800F26B4 + index * 4);
        text = front_create_cached_text(label, 195, y, 0x808080);
        w_u32(0x800F703C + index * 4, text);
    }
    y = 256;
    for (index = 0; index < 7; ++index)
    {
        if (index)
            y += r_u32(0x800BC618);
        label = r_u32(0x800F26B4 + index * 4);
        text = front_create_cached_text(label, 265, y, 0x808080);
        w_u32(0x800F7064 + index * 4, text);
    }
    front_flow.accept_enabled = (uint16)(0);
    /* The light helper consumes only the three RGB bytes */
    front_configure_background_light(0, 446, 262, 0x403020, 9);
    front_configure_background_light(1, 40, 40, 0x105010, 9);
    front_configure_background_light(2, 600, 440, 0x501010, 9);
    value = r_u32(0x80086924);
    target = r_u32(0x80086928);
    w_u32(0x800BC62C, value);
    w_u32(0x800BC630, target);
    w_u16(0x800BC634, r_u16(0x8008692C));
    w_u16(0x800FB838, 0xFFFF);
    w_u16(0x800FB848, 0xFFFF);
    front_load_preview_configuration();
    front_preview.label_fade = (uint32)(11);
    front_preview.reuse_configuration = (uint8)(1);
#ifndef CW_EXTRACTED_XA
    while (!CdRead2(456))
    {
    }
#endif
    value = r_u32(0x800BC600);
    width = r_u32(0x800BC608);
    w_u32(0x800BC600, value + 4);
    value = r_u32(0x800BC604);
    w_u32(0x800BC608, width + 4);
    value += 4;
    w_u32(0x800BC604, value);
    return value;
}
