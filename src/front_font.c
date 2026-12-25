#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

FRONT_FONT front_font;

void front_draw_text_native(const char *text, uint32 x, uint32 y, uint32 color, sint32 blend)
{
    uint32 character;
    uint32 glyph;
    uint32 bank;
    const ATLAS_ENTRY *atlas;
    uint32 page = 0;
    uint32 cached_page = 0;
    uint32 packet;
    uint32 table;
    uint32 shift;
    uint32 atlas_x;
    uint32 atlas_y;
    uint32 value;
    sint32 previous;
    sint32 depth;
    sint32 graph_type;
    sint32 clut_x;
    sint32 clut_y;
    uint16 clut;
    FUNCTION_MARKER(0x80097118, "FRONT.OVL");
    character = (uint8)*text;
    if (character & 128)
    {
        front_draw_wide_text_native(text, x, y, color);
        return;
    }
    while (character)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
            x += 4;
        else
        {
            bank = front_font.bank;
            atlas = &texture_atlas[glyph + bank];
            depth = atlas->depth;
            graph_type = GetGraphType();
            shift = (2 - (uint32)depth) & 31;
            if (graph_type == 1 || GetGraphType() == 2)
            {
                atlas_y = (uint16)atlas->y;
                atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 9) | (((uint32)blend & 3) << 7) | ((atlas_y & 0x300) >> 3) | ((atlas_x & 0x3FF) >> 6);
            }
            else
            {
                atlas_y = (uint16)atlas->y;
                atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 7) | (((uint32)blend & 3) << 5) | ((atlas_y >> 4) & 0x10) | ((atlas_x & 0x3FF) >> 6) | ((atlas_y & 0x200) << 2);
            }
            previous = (sint16)cached_page;
            if (!(uint16)cached_page)
            {
                cached_page = page;
                previous = (sint16)cached_page;
            }
            if ((uint32)previous != page)
            {
                packet = r_u32(0x801132B8);
                cached_page = page;
                SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)previous, NULL);
                table = r_u32(0x801132BC);
                AddPrim(psx_addr(table, 4), psx_addr(packet, 12));
                w_u32(0x801132B8, packet + 12);
            }
            packet = r_u32(0x801132B8);
            w_u8(packet + 3, 4);
            w_u8(packet + 7, 0x64);
            w_u16(packet + 8, x);
            w_u16(packet + 10, y);
            value = (uint16)atlas->x;
            w_u8(packet + 12, (value & 63) << shift);
            w_u8(packet + 13, (uint16)atlas->y);
            w_u16(packet + 16, (uint16)atlas->advance);
            w_u16(packet + 18, (uint16)atlas->height);
            clut_x = atlas->clut_x;
            clut_y = atlas->clut_y;
            clut = GetClut(clut_x, clut_y);
            w_u16(packet + 14, clut);
            w_u8(packet + 4, color);
            w_u8(packet + 5, color >> 8);
            w_u8(packet + 6, color >> 16);
            if (blend > 0)
                w_u8(packet + 7, r_u8(packet + 7) | 2);
            table = r_u32(0x801132BC);
            AddPrim(psx_addr(table, 4), psx_addr(packet, 20));
            value = (uint32)atlas->advance;
            w_u32(0x801132B8, packet + 20);
            x += value;
        }
        character = (uint8)*++text;
    }
    packet = r_u32(0x801132B8);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)page, NULL);
    table = r_u32(0x801132BC);
    AddPrim(psx_addr(table, 4), psx_addr(packet, 12));
    w_u32(0x801132B8, packet + 12);
}

uint32 front_wide_text_width(uint32 text)
{
    uint32 width = 0;
    uint32 bank;
    sint32 character;
    sint32 glyph;
    FUNCTION_MARKER(0x80096B84, "FRONT.OVL");
    character = r_s16(text);
    while (character)
    {
        glyph = front_wide_character_glyph((uint32)character);
        if (glyph >= 0)
        {
            bank = front_font.bank;
            width += (uint32)texture_atlas[(uint32)glyph + bank].advance;
        }
        else
            width += glyph == -1 ? 4 : 16;
        text += 2;
        character = r_s16(text);
    }
    return width;
}

void front_draw_single_page_text_native(const char *text, uint32 x, uint32 y, uint32 color)
{
    uint32 character;
    uint32 glyph;
    const ATLAS_ENTRY *atlas;
    uint32 page = 0;
    uint32 cached_page = 0;
    uint32 packet;
    uint32 table;
    uint32 shift;
    uint32 atlas_x;
    uint32 atlas_y;
    uint32 value;
    uint32 opcode;
    sint32 depth;
    sint32 graph_type;
    uint16 clut;
    FUNCTION_MARKER(0x80097440, "FRONT.OVL");
    character = (uint8)*text;
    if (character & 128)
    {
        front_draw_wide_text_native(text, x, y, color);
        return;
    }
    if (character)
    {
        character = (uint8)*text;
        do
        {
            glyph = front_font.glyph[character];
            if ((sint32)glyph < 0)
                x += 4;
            else
            {
                value = front_font.bank;
                atlas = &texture_atlas[glyph + value];
                depth = atlas->depth;
                shift = (2 - (uint32)depth) & 31;
                if (!(uint16)cached_page)
                {
                    graph_type = GetGraphType();
                    if (graph_type == 1 || GetGraphType() == 2)
                    {
                        atlas_y = (uint16)atlas->y;
                        atlas_x = (uint16)atlas->x;
                        page = (((uint32)depth & 3) << 9) | ((atlas_y & 0x300) >> 3) |
                               0x80 | ((atlas_x & 0x3FF) >> 6);
                    }
                    else
                    {
                        atlas_y = (uint16)atlas->y;
                        atlas_x = (uint16)atlas->x;
                        page = (((uint32)depth & 3) << 7) | ((atlas_y >> 4) & 0x10) |
                               0x20 | ((atlas_x & 0x3FF) >> 6) | ((atlas_y & 0x200) << 2);
                    }
                    cached_page = page;
                }
                packet = r_u32(0x801132B8);
                w_u8(packet + 3, 4);
                w_u8(packet + 7, 0x64);
                w_u16(packet + 8, x);
                w_u16(packet + 10, y);
                value = (uint16)atlas->x;
                w_u8(packet + 12, (value & 63) << shift);
                w_u8(packet + 13, (uint16)atlas->y);
                w_u16(packet + 16, (uint16)atlas->advance);
                w_u16(packet + 18, (uint16)atlas->height);
                clut = GetClut(atlas->clut_x, atlas->clut_y);
                w_u16(packet + 14, clut);
                opcode = r_u8(packet + 7);
                w_u8(packet + 4, color);
                w_u8(packet + 5, color >> 8);
                w_u8(packet + 7, opcode | 2);
                w_u8(packet + 6, color >> 16);
                table = r_u32(0x801132BC);
                AddPrim(psx_addr(table, 4), psx_addr(packet, 20));
                value = (uint32)atlas->advance;
                w_u32(0x801132B8, packet + 20);
                x += value;
            }
            character = (uint8)*++text;
        } while (character);
    }
    packet = r_u32(0x801132B8);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)page, NULL);
    table = r_u32(0x801132BC);
    AddPrim(psx_addr(table, 4), psx_addr(packet, 12));
    w_u32(0x801132B8, packet + 12);
}

static uint32 front_text_quotient(uint32 numerator, uint32 denominator)
{
    if (!denominator || (numerator == 0x80000000 && denominator == 0xFFFFFFFF))
        abort();
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static uint32 front_text_remainder(uint32 numerator, uint32 denominator)
{
    if (!denominator || (numerator == 0x80000000 && denominator == 0xFFFFFFFF))
        abort();
    return (uint32)((sint32)numerator % (sint32)denominator);
}

static void front_draw_scrolling_text_panel(FRONT_TEXT_PANEL *panel, uint32 right_aligned, uint32 reverse)
{
    uint32 count;
    uint32 spacing;
    uint32 scroll;
    uint32 numerator;
    uint32 denominator;
    uint32 index;
    uint32 row;
    uint32 trim;
    uint32 x;
    uint32 y;
    uint32 color;
    uint32 bottom;
    uint32 next_y;
    uint32 height;
    char **lines;
    const char *text;
    uint32 width;
    if (!panel)
        return;
    count = panel->line_count;
    if (!count)
        return;
    front_font.bank = panel->font;
    if (!reverse || (front_timing.frame_counter & 1))
    {
        index = panel->line_index;
        spacing = panel->line_height;
        scroll = panel->scroll;
        if (index * spacing != scroll)
        {
            count = panel->line_count;
            denominator = count * spacing;
            panel->scroll = (uint32)(front_text_remainder(scroll + 1, denominator));
        }
    }
    if (!reverse)
    {
        scroll = panel->scroll;
        spacing = panel->line_height;
        row = front_text_quotient(scroll, spacing);
        trim = front_text_remainder(scroll, spacing);
        count = panel->line_count;
        index = front_text_remainder(row, count);
        x = panel->x;
        color = panel->color;
        y = panel->y;
        if (right_aligned)
        {
            width = panel->width;
            y -= trim;
            lines = panel->lines;
            text = lines[index];
            x += width;
            width = front_text_width_native(text);
            lines = panel->lines;
            text = lines[index];
            front_draw_text_clip_top(text, x - width, y, color, trim);
        }
        else
        {
            lines = panel->lines;
            y -= trim;
            text = lines[index];
            front_draw_text_clip_top(text, x, y, color, trim);
        }
    }
    else
    {
        count = panel->line_count;
        spacing = panel->line_height;
        scroll = panel->scroll;
        height = panel->height;
        numerator = scroll + (count + 1) * spacing - height;
        trim = front_text_remainder(numerator, spacing);
        numerator = scroll + spacing - trim;
        row = front_text_quotient(numerator, spacing);
        index = front_text_remainder(row, count);
        color = panel->color;
        x = panel->x;
        y = panel->y;
        lines = panel->lines;
        y -= trim;
        text = lines[index];
        front_draw_text_clip_top(text, x, y, color, trim);
    }
    for (;;)
    {
        spacing = panel->line_height;
        bottom = panel->y;
        height = panel->height;
        y += spacing;
        next_y = y + spacing;
        bottom += height;
        ++index;
        if ((sint32)bottom < (sint32)next_y)
            break;
        count = panel->line_count;
        row = front_text_remainder(index, count);
        lines = panel->lines;
        text = lines[row];
        if (right_aligned)
        {
            width = front_text_width_native(text);
            count = panel->line_count;
            row = front_text_remainder(index, count);
            lines = panel->lines;
            text = lines[row];
            front_draw_colored_text_native(text, x - width, y, color);
        }
        else
            front_draw_colored_text_native(text, x, y, color);
    }
    bottom = panel->y;
    height = panel->height;
    bottom += height;
    if ((sint32)y < (sint32)bottom)
    {
        if (right_aligned)
        {
            count = panel->line_count;
            row = front_text_remainder(index, count);
            scroll = panel->scroll;
            spacing = panel->line_height;
            trim = front_text_remainder(scroll + height, spacing);
            lines = panel->lines;
            text = lines[row];
            width = front_text_width_native(text);
            count = panel->line_count;
            row = front_text_remainder(index, count);
            lines = panel->lines;
            text = lines[row];
            front_draw_text_clip_bottom(text, x - width, y, color, trim);
        }
        else
        {
            scroll = panel->scroll;
            spacing = panel->line_height;
            trim = front_text_remainder(reverse ? scroll : scroll + height, spacing);
            count = panel->line_count;
            row = front_text_remainder(index, count);
            lines = panel->lines;
            text = lines[row];
            front_draw_text_clip_bottom(text, x, y, color, trim);
        }
    }
}

void front_scroll_text_left(FRONT_TEXT_PANEL *panel)
{
    FUNCTION_MARKER(0x8009830C, "FRONT.OVL");
    front_draw_scrolling_text_panel(panel, 0, 0);
}

void front_scroll_text_right(FRONT_TEXT_PANEL *panel)
{
    FUNCTION_MARKER(0x800985AC, "FRONT.OVL");
    front_draw_scrolling_text_panel(panel, 1, 0);
}

void front_scroll_text_reverse(FRONT_TEXT_PANEL *panel)
{
    FUNCTION_MARKER(0x80098914, "FRONT.OVL");
    front_draw_scrolling_text_panel(panel, 0, 1);
}

void front_reset_text_emphasis(void)
{
    FUNCTION_MARKER(0x80099360, "FRONT.OVL");
    front_font.emphasis = 0;
}

uint32 front_text_width_without_brackets(uint32 text)
{
    uint32 width = 0;
    uint32 character;
    uint32 glyph;
    uint32 bank;
    FUNCTION_MARKER(0x80099370, "FRONT.OVL");
    character = r_u8(text);
    while (character)
    {
        if (character != '[' && character != ']')
        {
            glyph = front_font.glyph[character];
            if ((sint32)glyph < 0)
                width += 4;
            else
            {
                bank = front_font.bank;
                width += (uint32)texture_atlas[glyph + bank].advance;
            }
        }
        character = r_u8(++text);
    }
    return width;
}

uint32 front_scan_text_emphasis(uint32 text)
{
    uint32 character;
    FUNCTION_MARKER(0x80099408, "FRONT.OVL");
    character = r_u8(text);
    while (character)
    {
        if (character == '[')
            front_font.emphasis = 1;
        else if (character == ']')
            front_font.emphasis = 0;
        character = r_u8(++text);
    }
    return 0;
}

void front_draw_justified_text_native(const char *text, const uint32 *layout)
{
    uint32 x;
    uint32 y;
    uint32 color;
    uint32 remaining;
    uint32 increment;
    uint32 accumulated = 0;
    uint32 previous_accumulated = 0;
    uint32 extra;
    uint32 character;
    uint32 glyph;
    uint32 bank;
    const ATLAS_ENTRY *atlas;
    uint32 page = 0;
    uint32 cached_page = 0;
    uint32 packet;
    uint32 table;
    uint32 shift;
    uint32 atlas_x;
    uint32 atlas_y;
    uint32 value;
    sint32 previous;
    sint32 depth;
    sint32 graph_type;
    sint32 clut_x;
    sint32 clut_y;
    uint16 clut;
    FUNCTION_MARKER(0x80098FB8, "FRONT.OVL");
    x = layout[0];
    remaining = layout[4];
    y = layout[1];
    color = layout[2];
    increment = 0;
    if ((sint32)remaining > 0)
        increment = front_text_quotient(layout[3] << 16, remaining);
    character = (uint8)*text;
    while (character)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
        {
            if (glyph == 0xFFFFFFFF)
            {
                --remaining;
                if (!remaining)
                {
                    extra = layout[3];
                    x += 4 + extra - (uint32)((sint32)accumulated >> 16);
                    accumulated = extra << 16;
                }
                else
                {
                    accumulated += increment;
                    x += 4 + (uint32)((sint32)accumulated >> 16) -
                         (uint32)((sint32)previous_accumulated >> 16);
                    previous_accumulated = accumulated;
                }
            }
            else
                x += 4;
        }
        else
        {
            bank = front_font.bank;
            atlas = &texture_atlas[glyph + bank];
            depth = atlas->depth;
            graph_type = GetGraphType();
            shift = (2 - (uint32)depth) & 31;
            if (graph_type == 1 || GetGraphType() == 2)
            {
                atlas_y = (uint16)atlas->y;
                atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 9) | 0x80 | ((atlas_y & 0x300) >> 3) | ((atlas_x & 0x3FF) >> 6);
            }
            else
            {
                atlas_y = (uint16)atlas->y;
                atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 7) | 0x20 | ((atlas_y >> 4) & 0x10) | ((atlas_x & 0x3FF) >> 6) | ((atlas_y & 0x200) << 2);
            }
            previous = (sint16)cached_page;
            if (!(uint16)cached_page)
            {
                cached_page = page;
                previous = (sint16)cached_page;
            }
            if ((uint32)previous != page)
            {
                packet = r_u32(0x801132B8);
                cached_page = page;
                SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)previous, NULL);
                table = r_u32(0x801132BC);
                AddPrim(psx_addr(table, 4), psx_addr(packet, 12));
                w_u32(0x801132B8, packet + 12);
            }
            packet = r_u32(0x801132B8);
            w_u8(packet + 3, 4);
            w_u8(packet + 7, 0x64);
            w_u16(packet + 8, x);
            w_u16(packet + 10, y);
            value = (uint16)atlas->x;
            w_u8(packet + 12, (value & 63) << shift);
            w_u8(packet + 13, (uint16)atlas->y);
            w_u16(packet + 16, (uint16)atlas->advance);
            w_u16(packet + 18, (uint16)atlas->height);
            clut_x = atlas->clut_x;
            clut_y = atlas->clut_y;
            clut = GetClut(clut_x, clut_y);
            w_u16(packet + 14, clut);
            value = r_u8(packet + 7);
            w_u8(packet + 4, color);
            w_u8(packet + 5, color >> 8);
            w_u8(packet + 7, value | 2);
            w_u8(packet + 6, color >> 16);
            table = r_u32(0x801132BC);
            AddPrim(psx_addr(table, 4), psx_addr(packet, 20));
            value = (uint32)atlas->advance;
            w_u32(0x801132B8, packet + 20);
            x += value;
        }
        character = (uint8)*++text;
    }
    packet = r_u32(0x801132B8);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)page, NULL);
    table = r_u32(0x801132BC);
    AddPrim(psx_addr(table, 4), psx_addr(packet, 12));
    w_u32(0x801132B8, packet + 12);
}

void front_draw_justified_text(uint32 text, uint32 layout)
{
    uint32 length = 0u;
    while (r_u8(text + length) != 0u)
    {
        ++length;
    }
    front_draw_justified_text_native((const char *)psx_addr(text, (size_t)length + 1u), (const uint32 *)psx_addr(layout, 20u));
}

static uint32 front_draw_emphasis_run(uint32 text, uint32 *layout, uint32 clipping, sint32 extent)
{
    uint32 budget;
    uint32 x;
    uint32 y;
    uint32 remaining;
    uint32 color;
    uint32 reference;
    uint32 increment = 0;
    uint32 accumulated = 0;
    uint32 previous_accumulated = 0;
    uint32 extra;
    uint32 red;
    uint32 green;
    uint32 blue;
    uint32 character;
    uint32 glyph;
    const ATLAS_ENTRY *atlas;
    uint32 value;
    uint32 packet;
    uint32 mode_packet;
    uint32 table;
    uint32 page = 0;
    uint16 cached_page = 0;
    sint32 previous;
    sint32 glyph_height;
    sint32 depth;
    sint32 graph_type;
    uint32 shift;
    uint32 atlas_x;
    uint32 atlas_y;
    uint16 clut;
    if (clipping == 1)
    {
        budget = layout[5];
        x = layout[0];
        y = layout[1];
        if (extent < 0)
        {
            y -= (uint32)extent;
            extent = 0;
        }
        reference = front_font.glyph[65];
        value = front_font.bank;
        glyph_height = texture_atlas[reference + value].height;
        if (glyph_height < extent)
            return 0;
        remaining = layout[4];
        color = layout[2];
    }
    else
    {
        if (clipping == 2)
        {
            if (extent <= 0)
                return 0;
            reference = front_font.glyph[65];
            value = front_font.bank;
            glyph_height = texture_atlas[reference + value].height;
            if (glyph_height < extent)
                extent = glyph_height;
        }
        budget = layout[5];
        x = layout[0];
        remaining = layout[4];
        y = layout[1];
        color = layout[2];
    }
    if ((sint32)remaining > 0)
        increment = front_text_quotient(layout[3] << 16, remaining);
    if (front_font.emphasis)
    {
        red = (uint8)(color << 1);
        green = (uint8)((color >> 8) << 1);
        blue = (uint8)((color >> 16) << 1);
    }
    else
    {
        red = (uint8)color;
        green = (uint8)(color >> 8);
        blue = (uint8)(color >> 16);
    }
    character = r_u8(text);
    packet = r_u32(0x801132B8);
    while (character && (sint32)budget > 0)
    {
        if (character == '[')
        {
            red = (uint8)(color << 1);
            green = (uint8)((color >> 8) << 1);
            blue = (uint8)((color >> 16) << 1);
            front_font.emphasis = 1;
        }
        else if (character == ']')
        {
            red = (uint8)color;
            green = (uint8)(color >> 8);
            blue = (uint8)(color >> 16);
            front_font.emphasis = 0;
        }
        else
        {
            character = r_u8(text);
            glyph = front_font.glyph[character];
            if ((sint32)glyph < 0)
            {
                if (glyph == 0xFFFFFFFF)
                {
                    --remaining;
                    if (!remaining)
                    {
                        extra = layout[3];
                        x += 4 + extra - (uint32)((sint32)accumulated >> 16);
                        accumulated = extra << 16;
                    }
                    else
                    {
                        accumulated += increment;
                        x += 4 + (uint32)((sint32)accumulated >> 16) -
                             (uint32)((sint32)previous_accumulated >> 16);
                        previous_accumulated = accumulated;
                    }
                }
                else
                    x += 4;
            }
            else
            {
                value = front_font.bank;
                atlas = &texture_atlas[glyph + value];
                depth = atlas->depth;
                page = 2;
                shift = (2 - (uint32)depth) & 31;
                graph_type = GetGraphType();
                if (graph_type == 1 || GetGraphType() == 2)
                {
                    atlas_y = (uint16)atlas->y;
                    atlas_x = (uint16)atlas->x;
                    page = (((uint32)depth & 3) << 9) | ((atlas_y & 0x300) >> 3) |
                           0x80 | ((atlas_x & 0x3FF) >> 6);
                }
                else
                {
                    atlas_y = (uint16)atlas->y;
                    atlas_x = (uint16)atlas->x;
                    page = (((uint32)depth & 3) << 7) | ((atlas_y >> 4) & 0x10) |
                           0x20 | ((atlas_x & 0x3FF) >> 6) | ((atlas_y & 0x200) << 2);
                }
                if (!cached_page)
                    cached_page = (uint16)page;
                previous = (sint16)cached_page;
                if ((uint32)previous != page)
                {
                    mode_packet = packet;
                    SetDrawMode((DR_MODE *)psx_addr(mode_packet, 12), 0, 1, (uint16)previous, NULL);
                    table = r_u32(0x801132BC);
                    packet += 12;
                    cached_page = (uint16)page;
                    AddPrim(psx_addr(table + 4, 4), psx_addr(mode_packet, 12));
                }
                w_u8(packet + 3, 4);
                w_u8(packet + 7, 0x64);
                w_u16(packet + 8, x);
                w_u16(packet + 10, clipping == 1 ? y + (uint32)extent : y);
                value = (uint16)atlas->x;
                w_u8(packet + 12, (value & 63) << shift);
                if (clipping == 1)
                    w_u8(packet + 13, (uint8)atlas->y + (uint32)extent);
                else
                    w_u8(packet + 13, (uint16)atlas->y);
                value = (uint16)atlas->advance;
                if (clipping == 2)
                {
                    w_u16(packet + 18, (uint32)extent);
                    w_u16(packet + 16, value);
                }
                else
                {
                    w_u16(packet + 16, value);
                    value = (uint16)atlas->height;
                    if (clipping == 1)
                        value -= (uint32)extent;
                    w_u16(packet + 18, value);
                }
                clut = GetClut(atlas->clut_x, atlas->clut_y);
                w_u16(packet + 14, clut);
                w_u8(packet + 4, red);
                w_u8(packet + 5, green);
                w_u8(packet + 6, blue);
                table = r_u32(0x801132BC);
                AddPrim(psx_addr(table + 4, 4), psx_addr(packet, 20));
                value = (uint32)atlas->advance;
                packet += 20;
                x += value;
            }
            --budget;
        }
        character = r_u8(++text);
    }
    mode_packet = packet;
    layout[0] = x;
    SetDrawMode((DR_MODE *)psx_addr(mode_packet, 12), 0, 1, (uint16)page, NULL);
    table = r_u32(0x801132BC);
    AddPrim(psx_addr(table + 4, 4), psx_addr(mode_packet, 12));
    w_u32(0x801132B8, mode_packet + 12);
    return budget;
}

uint32 front_draw_emphasized_text_native(uint32 text, uint32 *layout)
{
    FUNCTION_MARKER(0x80099470, "FRONT.OVL");
    return front_draw_emphasis_run(text, layout, 0, 0);
}

uint32 front_draw_emphasized_text_clip_top_native(uint32 text, uint32 *layout, sint32 trim)
{
    FUNCTION_MARKER(0x80099928, "FRONT.OVL");
    return front_draw_emphasis_run(text, layout, 1, trim);
}

uint32 front_draw_emphasized_text_clip_bottom_native(uint32 text, uint32 *layout, sint32 height)
{
    FUNCTION_MARKER(0x80099E38, "FRONT.OVL");
    return front_draw_emphasis_run(text, layout, 2, height);
}

uint32 front_draw_emphasized_text(uint32 text, uint32 layout)
{
    return front_draw_emphasized_text_native(text, (uint32 *)psx_addr(layout, 24u));
}

uint32 front_draw_emphasized_text_clip_top(uint32 text, uint32 layout, sint32 trim)
{
    return front_draw_emphasized_text_clip_top_native(text, (uint32 *)psx_addr(layout, 24u), trim);
}

uint32 front_draw_emphasized_text_clip_bottom(uint32 text, uint32 layout, sint32 height)
{
    return front_draw_emphasized_text_clip_bottom_native(text,
        height > 0 ? (uint32 *)psx_addr(layout, 24u) : NULL, height);
}

void front_texture_cache_idle(void)
{
    FUNCTION_MARKER(0x8009B3A0, "FRONT.OVL");
    /* Original function only returns */
}

enum
{
    FRONT_CACHE_SIZE = 256,
    FRONT_CACHE_ROWS = 52,
    FRONT_CACHE_SPRITES = 512
};

typedef struct FRONT_TEXT_CACHE
{
    uint32 x, y;
    uint32 width, height;
    sint32 rows;
    uint32 row_height;
    uint32 row_end[FRONT_CACHE_ROWS];
    uint32 capacity, used;
    SPRT sprites[FRONT_CACHE_SPRITES];
    uint32 ordering_table;
} FRONT_TEXT_CACHE;

static FRONT_TEXT_CACHE text_cache;

void front_font_reset(void)
{
    memset(&front_font, 0, sizeof(front_font));
    memset(&text_cache, 0, sizeof(text_cache));
    if (!gpu_register_packet_range(text_cache.sprites, sizeof(text_cache.sprites)) ||
        !gpu_register_packet_range(&text_cache.ordering_table, sizeof(text_cache.ordering_table)))
        abort();
}

void front_initialize_text_texture_cache(uint32 x, uint32 y, sint32 row_height)
{
    sint32 rows;
    sint32 index;
    FUNCTION_MARKER(0x8009B3A8, "FRONT.OVL");
    rows = (sint32)front_text_quotient(FRONT_CACHE_SIZE, (uint32)row_height);
    text_cache.x = x;
    text_cache.y = y;
    text_cache.width = FRONT_CACHE_SIZE;
    text_cache.height = FRONT_CACHE_SIZE;
    text_cache.row_height = (uint32)row_height;
    text_cache.capacity = FRONT_CACHE_SPRITES;
    text_cache.used = 0;
    // a shorter row must not let the clear loop overrun the row table
    text_cache.rows = rows > FRONT_CACHE_ROWS ? 0 : rows;
    for (index = 0; index < text_cache.rows; ++index)
    {
        text_cache.row_end[index] = 0;
    }
    ClearOTagR(&text_cache.ordering_table, 1);
}

void front_render_text_texture_cache(void)
{
    DRAWENV saved;
    DRAWENV target;
    uint32 x;
    uint32 y;
    uint32 width;
    uint32 height;
    uint32 reference;
    uint32 bank;
    const ATLAS_ENTRY *atlas;
    sint32 depth;
    FUNCTION_MARKER(0x8009B478, "FRONT.OVL");
    GetDrawEnv(&saved);
    x = text_cache.x;
    y = text_cache.y;
    width = text_cache.width;
    height = text_cache.height;
    SetDefDrawEnv(&target, (sint32)x, (sint32)y, (sint32)width, (sint32)height);
    reference = front_font.glyph[65];
    bank = front_font.bank;
    target.isbg = 1;
    target.dfe = 1;
    target.dtd = 0;
    atlas = &texture_atlas[reference + bank];
    depth = atlas->depth;
    target.tpage = GetTPage(depth, 1, atlas->x, atlas->y);
    target.r0 = 0;
    target.g0 = 0;
    target.b0 = 0;
    PutDrawEnv(&target);
    DrawOTag(&text_cache.ordering_table);
    DrawSync(0);
    PutDrawEnv(&saved);
}

void front_cache_text_texture(uint32 record)
{
    uint32 text;
    uint32 length;
    uint32 width;
    uint32 selected;
    uint32 *row;
    uint32 packet;
    uint32 character;
    uint32 glyph;
    const ATLAS_ENTRY *atlas;
    uint32 shift;
    uint32 value;
    FUNCTION_MARKER(0x8009B56C, "FRONT.OVL");
    text = r_u32(record);
    length = 0;
    while (r_u8(text + length))
    {
        if (length >= text_cache.capacity - text_cache.used)
            goto unavailable;
        ++length;
    }

    width = front_text_width(r_u32(record));
    for (selected = 0; (sint32)selected < text_cache.rows; ++selected)
    {
        if ((sint32)(text_cache.row_end[selected] + width) < (sint32)text_cache.width)
            break;
    }
    if ((sint32)selected >= text_cache.rows)
        goto unavailable;

    row = &text_cache.row_end[selected];
    w_u32(record + 12, *row + text_cache.x);
    text = r_u32(record);
    w_u32(record + 20, width);
    w_u32(record + 16, text_cache.row_height * selected + text_cache.y);
    w_u32(record + 24, text_cache.row_height);
    packet = text_cache.used;
    length = 0;
    while (r_u8(text + length))
    {
        if (length >= text_cache.capacity - text_cache.used)
            goto unavailable;
        ++length;
    }
    text_cache.used += length;
    while (length)
    {
        character = r_u8(text++);
        --length;
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
            *row += 4;
        else
        {
            SPRT *sprite = &text_cache.sprites[packet];
            atlas = &texture_atlas[glyph + front_font.bank];
            shift = (2u - (uint32)atlas->depth) & 31;
            setSprt(sprite);
            sprite->p[0].xy.x = *row;
            sprite->p[0].xy.y = text_cache.row_height * selected;
            sprite->p[0].uv.u = ((uint16)atlas->x & 63u) << shift;
            sprite->p[0].uv.v = (uint16)atlas->y;
            sprite->w = (uint32)atlas->width << shift;
            sprite->h = atlas->height;
            sprite->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
            sprite->rgbc.r = 128;
            sprite->rgbc.g = 128;
            sprite->rgbc.b = 128;
            setSemiTrans(sprite, 1);
            AddPrim(&text_cache.ordering_table, sprite);
            value = (uint32)atlas->advance;
            ++packet;
            *row += value;
        }
    }
    *row = (*row + 1) & 0xFFFE;
    return;

unavailable:
    w_u32(record + 12, 0xFFFFFFFFu);
    w_u32(record + 16, 0xFFFFFFFFu);
}

void front_draw_surface_sprite(uint32 sprite)
{
    uint32 packet, color, ordering_table;
    SPRT *output;
    FUNCTION_MARKER(0x8009B884, "FRONT.OVL");
    if (r_s32(sprite + 12) <= 0)
        return;
    packet = r_u32(0x801132B8);
    output = (SPRT *)psx_addr(packet, sizeof(SPRT));
    setSprt(output);
    output->p[0].xy.x = r_u32(sprite + 4);
    output->p[0].xy.y = r_u32(sprite + 8);
    output->p[0].uv.u = r_u32(sprite + 12) - text_cache.x;
    output->p[0].uv.v = r_u32(sprite + 16) - text_cache.y;
    output->w = r_u32(sprite + 20);
    output->h = r_u32(sprite + 24);
    color = r_u32(sprite + 28);
    output->rgbc.r = color;
    output->rgbc.g = color >> 8;
    output->rgbc.b = color >> 16;
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table, 4), output);
    w_u32(0x801132B8, packet + 20);
}

void front_set_surface_texture_page(void)
{
    uint32 packet, ordering_table;
    uint16 page;
    DR_MODE *mode;
    FUNCTION_MARKER(0x8009B96C, "FRONT.OVL");
    packet = r_u32(0x801132B8);
    page = GetTPage(2, 1, (sint32)text_cache.x, (sint32)text_cache.y);
    mode = (DR_MODE *)psx_addr(packet, sizeof(DR_MODE));
    SetDrawMode(mode, 0, 0, page, NULL);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table, 4), mode);
    w_u32(0x801132B8, packet + 12);
}

void front_draw_scaled_text_native(const char *text, const PSX_RECT *rectangle, uint32 color, uint32 blend)
{
    sint32 measured;
    sint32 depth;
    sint32 page_x;
    sint32 page_y;
    sint32 product;
    sint32 scaled;
    uint32 advance = 0u;
    uint32 character;
    uint32 glyph;
    const ATLAS_ENTRY *atlas;
    uint32 packet;
    uint32 shift;
    uint32 span;
    uint32 u;
    uint32 v;
    uint32 first;
    uint32 second;
    uint32 right;
    uint32 bottom;
    uint32 height;
    uint32 opcode;
    uint16 page;
    uint16 clut;
    FUNCTION_MARKER(0x800A9BB0, "FRONT.OVL");
    measured = (sint16)front_text_width_native(text);
    character = (uint8)*text;
    while (character != 0u) {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0) {
            product = (sint32)rectangle->w * 4;
            if (measured == 0)
                abort();
            advance += (uint32)(product / measured);
        } else {
            atlas = &texture_atlas[glyph + front_font.bank];
            depth = atlas->depth;
            page_x = (atlas->x / 64) * 64;
            shift = (2u - (uint32)depth) & 31u;
            page_y = (atlas->y / 256) * 256;
            page = GetTPage(depth, (sint16)blend, page_x, page_y);
            packet = r_u32(0x801132B8u);
            SetPolyFT4((POLY_FT4 *)psx_addr(packet, 40u));
            w_u16(packet + 22u, page);
            w_u16(packet + 8u, (uint16)rectangle->x + advance);
            w_u16(packet + 10u, (uint16)rectangle->y);
            w_u8(packet + 12u, ((uint32)atlas->x - (uint32)page_x) << shift);
            w_u8(packet + 13u, (uint8)atlas->y - (uint32)page_y);
            span = ((uint32)atlas->width << shift) - 1u;
            product = (sint32)rectangle->w * (sint32)(sint16)span;
            if (measured == 0)
                abort();
            scaled = product / measured;
            u = r_u8(packet + 12u);
            height = (uint16)atlas->height;
            first = r_u16(packet + 10u);
            second = r_u16(packet + 8u);
            w_u16(packet + 18u, first);
            w_u16(packet + 24u, second);
            second = r_u16(packet + 8u);
            first = r_u16(packet + 10u);
            w_u16(packet + 16u, second + (uint32)scaled);
            bottom = (uint16)rectangle->h;
            second = r_u8(packet + 12u);
            v = r_u8(packet + 13u);
            height -= 1u;
            w_u8(packet + 28u, u);
            w_u8(packet + 21u, v);
            right = r_u16(packet + 16u);
            w_u16(packet + 26u, first + bottom);
            bottom = r_u16(packet + 26u);
            w_u8(packet + 20u, second + span);
            first = r_u8(packet + 13u);
            second = r_u8(packet + 20u);
            w_u8(packet + 29u, first + height);
            w_u16(packet + 32u, right);
            w_u16(packet + 34u, bottom);
            w_u8(packet + 36u, second);
            w_u8(packet + 37u, r_u8(packet + 29u));
            clut = GetClut(atlas->clut_x, atlas->clut_y);
            w_u16(packet + 14u, clut);
            opcode = r_u8(packet + 7u);
            w_u8(packet + 4u, color);
            w_u8(packet + 5u, color >> 8);
            w_u8(packet + 7u, opcode | 2u);
            w_u8(packet + 6u, color >> 16);
            AddPrim(psx_addr(r_u32(0x801132BCu) + 4u, 4u), psx_addr(packet, 40u));
            product = (sint32)rectangle->w * atlas->advance;
            if (measured == 0)
                abort();
            scaled = product / measured;
            w_u32(0x801132B8u, packet + 40u);
            advance += (uint32)scaled;
        }
        character = (uint8)*++text;
    }
}

void front_draw_scaled_text(uint32 text, uint32 rectangle, uint32 color, uint32 blend)
{
    uint32 length = 0u;
    while (r_u8(text + length) != 0u)
    {
        ++length;
    }
    front_draw_scaled_text_native((const char *)psx_addr(text, (size_t)length + 1u), (const PSX_RECT *)psx_addr(rectangle, 8u), color, blend);
}

void front_draw_wide_text_native(const char *text, uint32 x, uint32 y, uint32 color)
{
    uint32 character, bank, page, cached_page, shift, packet, table, value, opcode;
    const ATLAS_ENTRY *atlas;
    uint32 atlas_x, atlas_y, next_packet;
    uint32 red, green, blue;
    sint32 glyph, depth, graph_type, bias, previous_page, character_height;
    uint16 clut;
    FUNCTION_MARKER(0x80096C3C, "FRONT.OVL");
    page = 0; cached_page = 0;
    character = (uint8)text[0] | ((uint32)(uint8)text[1] << 8);
    if ((character & 0x80) == 0) {
        front_draw_colored_text_native(text, x, y, color);
        return;
    }
    bank = front_font.glyph[65];
    value = front_font.bank;
    green = (color >> 8) & 0xFF; blue = (color >> 16) & 0xFF; red = color & 0xFF;
    character_height = texture_atlas[bank + value].height;
    bias = (16 - character_height) / 2;
    do {
        character = (uint32)(sint32)(sint16)((uint8)text[0] | ((uint32)(uint8)text[1] << 8));
        glyph = front_wide_character_glyph(character);
        if (glyph == -1) {
            x += 4;
        } else if (glyph >= 0) {
            bank = front_font.bank;
            atlas = &texture_atlas[bank + (uint32)glyph];
            depth = atlas->depth;
            graph_type = GetGraphType();
            shift = (2u - (uint32)depth) & 31;
            if (graph_type == 1 || GetGraphType() == 2) {
                atlas_y = (uint16)atlas->y; atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 9) | ((atlas_y & 0x300) >> 3) |
                       0x80 | ((atlas_x & 0x3FF) >> 6);
            } else {
                atlas_y = (uint16)atlas->y; atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 7) | ((atlas_y >> 4) & 0x10) |
                       0x20 | ((atlas_x & 0x3FF) >> 6) | ((atlas_y & 0x200) << 2);
            }
            if ((uint16)cached_page == 0) cached_page = (uint16)page;
            previous_page = (sint16)cached_page;
            if ((uint32)previous_page != page) {
                packet = r_u32(0x801132B8);
                cached_page = (uint16)page;
                SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)previous_page, NULL);
                table = r_u32(0x801132BC);
                next_packet = packet + 12;
                AddPrim(psx_addr(table, 4), psx_addr(packet, 12));
                w_u32(0x801132B8, next_packet);
            }
            packet = r_u32(0x801132B8);
            w_u8(packet + 3, 4); w_u8(packet + 7, 0x64);
            w_u16(packet + 8, x); w_u16(packet + 10, y);
            if (bias > 0) w_u16(packet + 10, y + (uint32)bias);
            value = (uint16)atlas->x;
            w_u8(packet + 12, (value & 63) << shift);
            w_u8(packet + 13, (uint16)atlas->y);
            w_u16(packet + 16, (uint16)atlas->advance);
            w_u16(packet + 18, (uint16)atlas->height);
            clut = GetClut(atlas->clut_x, atlas->clut_y);
            w_u16(packet + 14, clut);
            opcode = r_u8(packet + 7);
            w_u8(packet + 4, red); w_u8(packet + 5, green);
            w_u8(packet + 7, opcode | 2); w_u8(packet + 6, blue);
            table = r_u32(0x801132BC);
            AddPrim(psx_addr(table, 4), psx_addr(packet, 20));
            value = (uint32)atlas->advance;
            w_u32(0x801132B8, packet + 20);
            x += value;
        }
        text += 2;
        character = (uint8)text[0] | ((uint32)(uint8)text[1] << 8);
    } while (character != 0);
    packet = r_u32(0x801132B8);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)page, NULL);
    table = r_u32(0x801132BC);
    next_packet = packet + 12;
    AddPrim(psx_addr(table, 4), psx_addr(packet, 12));
    w_u32(0x801132B8, next_packet);
}

void front_draw_wide_text(uint32 text, uint32 x, uint32 y, uint32 color)
{
    uint32 length = 0;
    if ((r_u16(text) & 0x80) != 0) {
        while (r_u16(text + length) != 0)
        {
            length += 2;
        }
        length += 2;
    } else {
        while (r_u8(text + length) != 0)
        {
            ++length;
        }
        ++length;
        if (length < 2) length = 2;
    }
    front_draw_wide_text_native((const char *)psx_addr(text, length), x, y, color);
}

sint32 front_character_glyph(uint32 character)
{
    static const uint8 punctuation[26] = {44, 46, 63, 47, 34, 64, 36, 40, 41, 43, 45, 61, 42, 37, 91, 93, 59, 58, 60, 62, 39, 125, 123, 35, 126, 0};
    const uint8 *table;
    uint32 index, value;
    FUNCTION_MARKER(0x8009683C, "FRONT.OVL");
    character &= 0xFF;
    if (character >= 0xC0 && character <= 0xD6)
        return character - 0x6C;
    if (character >= 0xD8 && character <= 0xDD)
        return character - 0x6D;
    if (character >= 0xE0 && character <= 0xF6)
        return character - 0x6F;
    if (character >= 0xF8 && character <= 0xFD)
        return character - 0x70;
    if (character == 0xFF)
        return 0x8E;
    if (character == 0xDF)
        return 0x8F;
    if (character >= 'A' && character <= 'Z')
        return character - 'A';
    if (character >= 'a' && character <= 'z')
        return character - 0x47;
    if (character >= '0' && character <= '9')
        return character + 4;
    if (character == ' ')
        return -1;
    table = punctuation;
    value = *table;
    if (!value)
        return -2;
    index = 0;
    while (character != value)
    {
        ++table;
        value = *table;
        ++index;
        if (!value)
            break;
    }
    if (*table)
        return index + 0x3E;
    return -2;
}

uint32 front_initialize_character_map(void)
{
    uint32 character;
    FUNCTION_MARKER(0x80096AB4, "FRONT.OVL");
    for (character = 0; character < 256; ++character)
    {
        front_font.glyph[character] = (uint32)front_character_glyph(character);
    }
    return 0;
}

uint32 front_text_width(uint32 text)
{
    uint32 length = 0u;
    while (r_u8(text + length) != 0u)
    {
        ++length;
    }
    return front_text_width_native((const char *)psx_addr(text, (size_t)length + 1u));
}

uint32 front_text_width_native(const char *text)
{
    uint32 character, width = 0, glyph, bank;
    FUNCTION_MARKER(0x80096B04, "FRONT.OVL");
    character = (uint8)*text;
    while (character)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
            width += 4;
        else
        {
            bank = front_font.bank;
            width += (uint32)texture_atlas[bank + glyph].advance;
        }
        character = (uint8)*++text;
    }
    return width;
}

void front_draw_colored_text(uint32 text, uint32 x, uint32 y, uint32 color)
{
    uint32 length = 0;
    if (r_u8(text) & 128)
    {
        while (r_u16(text + length))
        {
            length += 2;
        }
        front_draw_colored_text_native((const char *)psx_addr(text, (size_t)length + 2), x, y, color);
    }
    else
    {
        while (r_u8(text + length))
        {
            ++length;
        }
        front_draw_colored_text_native((const char *)psx_addr(text, (size_t)length + 1), x, y, color);
    }
}

void front_draw_colored_text_native(const char *text, uint32 x, uint32 y, uint32 color)
{
    uint32 character, glyph, bank, page = 0, last_page = 0;
    const ATLAS_ENTRY *atlas;
    uint32 packet, ordering_table, shift, atlas_x, atlas_y, value, opcode;
    sint32 depth, graph_type, previous_page, clut_x, clut_y;
    uint16 clut;
    FUNCTION_MARKER(0x800976E0, "FRONT.OVL");
    character = (uint8)*text;
    if (character & 0x80)
    {
        front_draw_wide_text_native(text, x, y, color);
        return;
    }
    if (character)
    {
        character = (uint8)*text;
        do
        {
            glyph = front_font.glyph[character];
            if ((sint32)glyph < 0)
                x += 4;
            else
            {
                bank = front_font.bank;
                atlas = &texture_atlas[bank + glyph];
                depth = atlas->depth;
                graph_type = GetGraphType();
                shift = (2u - (uint32)depth) & 31;
                if (graph_type == 1 || GetGraphType() == 2)
                {
                    atlas_y = (uint16)atlas->y;
                    atlas_x = (uint16)atlas->x;
                    page = (((uint32)depth & 3) << 9) | ((atlas_y & 0x300) >> 3) |
                           0x80 | ((atlas_x & 0x3FF) >> 6);
                }
                else
                {
                    atlas_y = (uint16)atlas->y;
                    atlas_x = (uint16)atlas->x;
                    page = (((uint32)depth & 3) << 7) | ((atlas_y >> 4) & 0x10) |
                           0x20 | ((atlas_x & 0x3FF) >> 6) | ((atlas_y & 0x200) << 2);
                }
                previous_page = (sint16)last_page;
                if (!(uint16)last_page)
                {
                    last_page = page;
                    previous_page = (sint16)last_page;
                }
                if ((uint32)previous_page != page)
                {
                    packet = r_u32(0x801132B8);
                    last_page = page;
                    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)previous_page, NULL);
                    ordering_table = r_u32(0x801132BC);
                    AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 12));
                    w_u32(0x801132B8, packet + 12);
                }
                packet = r_u32(0x801132B8);
                w_u8(packet + 3, 4);
                w_u8(packet + 7, 0x64);
                w_u16(packet + 8, x);
                w_u16(packet + 10, y);
                value = (uint16)atlas->x;
                w_u8(packet + 12, (value & 0x3F) << shift);
                w_u8(packet + 13, (uint16)atlas->y);
                w_u16(packet + 16, (uint16)atlas->advance);
                w_u16(packet + 18, (uint16)atlas->height);
                clut_x = atlas->clut_x;
                clut_y = atlas->clut_y;
                clut = GetClut(clut_x, clut_y);
                w_u16(packet + 14, clut);
                opcode = r_u8(packet + 7);
                w_u8(packet + 4, color);
                w_u8(packet + 5, color >> 8);
                w_u8(packet + 7, opcode | 2);
                w_u8(packet + 6, color >> 16);
                ordering_table = r_u32(0x801132BC);
                AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 20));
                value = (uint32)atlas->advance;
                w_u32(0x801132B8, packet + 20);
                x += value;
            }
            character = (uint8)*++text;
        } while (character);
    }
    packet = r_u32(0x801132B8);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)page, NULL);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 12));
    w_u32(0x801132B8, packet + 12);
}

sint32 front_wide_character_glyph(uint32 character)
{
    uint32 lead = character & 0xFF;
    uint32 trail = (character >> 8) & 0xFF;
    static const uint16 punctuation[26] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x4681, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000};
    const uint16 *table;
    uint32 index, value;
    sint32 present;
    FUNCTION_MARKER(0x80096990, "FRONT.OVL");
    if (lead == 0x82)
    {
        if (trail >= 0x60 && trail < 0x7A)
            return trail - 0x60;
        if (trail >= 0x4F && trail < 0x59)
            return trail - 0x1B;
        if (trail >= 0x81 && trail < 0x9B)
            return trail - 0x67;
    }
    else if (lead == 0x81)
    {
        if (trail == 0x40)
            return -1;
    }
    else
        return -2;
    table = punctuation;
    present = (sint16)*table;
    value = *table;
    if (!present)
        return -2;
    index = 0;
    while ((sint16)character != (sint16)value)
    {
        ++table;
        present = (sint16)*table;
        value = *table;
        ++index;
        if (!present)
            break;
    }
    present = (sint16)*table;
    index += 62;
    return present ? (sint16)index : -2;
}

void front_initialize_glyph_widths(void)
{
    uint32 index, width;
    sint32 depth;
    FUNCTION_MARKER(0x800967D4, "FRONT.OVL");
    for (index = 0; index < 484; ++index)
    {
        ATLAS_ENTRY *glyph = &texture_atlas[index];
        if (!glyph->advance)
        {
            depth = glyph->depth;
            width = (uint32)glyph->width;
            glyph->advance = (sint16)(width << ((2 - (uint32)depth) & 31));
        }
    }
}

void front_draw_text_panel(FRONT_TEXT_PANEL *panel)
{
    uint32 bank, index, line_height, scroll, count, numerator, denominator, clip;
    uint32 color, y, origin, x, right, width, remainder, bottom, limit;
    char **lines;
    const char *text;
    FUNCTION_MARKER(0x80098C10, "FRONT.OVL");
    if (!panel)
        return;
    if (!panel->line_count)
        return;
    bank = panel->font;
    front_font.bank = bank;
    index = panel->line_index;
    line_height = panel->line_height;
    numerator = index * line_height;
    scroll = panel->scroll;
    if (numerator != scroll)
    {
        count = panel->line_count;
        denominator = count * line_height;
        numerator = scroll + 1;
        if (!denominator || (denominator == 0xFFFFFFFF && numerator == 0x80000000))
            abort();
        panel->scroll = (uint32)((uint32)((sint32)numerator % (sint32)denominator));
    }
    count = panel->line_count;
    line_height = panel->line_height;
    scroll = panel->scroll;
    bottom = panel->height;
    numerator = scroll + (count + 1) * line_height - bottom;
    if (!line_height || (line_height == 0xFFFFFFFF && numerator == 0x80000000))
        abort();
    clip = (uint32)((sint32)numerator % (sint32)line_height);
    numerator = scroll + line_height - clip;
    if (!line_height || (line_height == 0xFFFFFFFF && numerator == 0x80000000))
        abort();
    numerator = (uint32)((sint32)numerator / (sint32)line_height);
    if (!count || (count == 0xFFFFFFFF && numerator == 0x80000000))
        abort();
    index = (uint32)((sint32)numerator % (sint32)count);
    color = panel->color;
    origin = panel->y;
    x = panel->x;
    y = origin - clip;
    lines = panel->lines;
    width = panel->width;
    text = lines[index];
    right = x + width;
    width = front_text_width_native(text);
    x = right - width;
    lines = panel->lines;
    text = lines[index];
    front_draw_text_clip_top(text, x, y, color, clip);
    for (;;)
    {
        line_height = panel->line_height;
        origin = panel->y;
        bottom = panel->height;
        y += line_height;
        limit = origin + bottom;
        bottom = y + line_height;
        ++index;
        if ((sint32)limit < (sint32)bottom)
            break;
        count = panel->line_count;
        if (!count || (count == 0xFFFFFFFF && index == 0x80000000))
            abort();
        remainder = (uint32)((sint32)index % (sint32)count);
        lines = panel->lines;
        text = lines[remainder];
        width = front_text_width_native(text);
        count = panel->line_count;
        if (!count || (count == 0xFFFFFFFF && index == 0x80000000))
            abort();
        remainder = (uint32)((sint32)index % (sint32)count);
        x = right - width;
        lines = panel->lines;
        text = lines[remainder];
        front_draw_colored_text_native(text, x, y, color);
    }
    origin = panel->y;
    bottom = panel->height;
    if ((sint32)y >= (sint32)(origin + bottom))
        return;
    count = panel->line_count;
    if (!count || (count == 0xFFFFFFFF && index == 0x80000000))
        abort();
    remainder = (uint32)((sint32)index % (sint32)count);
    line_height = panel->line_height;
    scroll = panel->scroll;
    if (!line_height || (line_height == 0xFFFFFFFF && scroll == 0x80000000))
        abort();
    clip = (uint32)((sint32)scroll % (sint32)line_height);
    lines = panel->lines;
    text = lines[remainder];
    width = front_text_width_native(text);
    count = panel->line_count;
    if (!count || (count == 0xFFFFFFFF && index == 0x80000000))
        abort();
    remainder = (uint32)((sint32)index % (sint32)count);
    x = right - width;
    lines = panel->lines;
    text = lines[remainder];
    front_draw_text_clip_bottom(text, x, y, color, clip);
}

void front_draw_text_clip_bottom(const char *text, uint32 x, uint32 y, uint32 color, uint32 height)
{
    uint32 glyph, bank, character, packet, page = 0, cached_page = 0;
    const ATLAS_ENTRY *atlas;
    uint32 shift, type, atlas_x, atlas_y, value, width, ordering_table, opcode;
    sint32 metric_height, depth, previous_page, clut_x, clut_y;
    uint16 clut;
    FUNCTION_MARKER(0x800979CC, "FRONT.OVL");
    if ((sint32)height <= 0)
        return;
    glyph = front_font.glyph[65];
    bank = front_font.bank;
    metric_height = texture_atlas[glyph + bank].height;
    if (metric_height < (sint32)height)
        height = (uint32)metric_height;
    character = (uint8)*text;
    while (character)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
            x += 4;
        else
        {
            bank = front_font.bank;
            atlas = &texture_atlas[glyph + bank];
            depth = atlas->depth;
            type = GetGraphType();
            shift = (2 - (uint32)depth) & 31;
            if (type == 1 || GetGraphType() == 2)
            {
                atlas_y = (uint16)atlas->y;
                atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 9) | ((atlas_y & 0x300) >> 3) |
                       0x80 | ((atlas_x & 0x3FF) >> 6);
            }
            else
            {
                atlas_y = (uint16)atlas->y;
                atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 7) | ((atlas_y >> 4) & 0x10) |
                       0x20 | ((atlas_x & 0x3FF) >> 6) | ((atlas_y & 0x200) << 2);
            }
            previous_page = (sint16)cached_page;
            if (!(uint16)cached_page)
            {
                cached_page = page;
                previous_page = (sint16)cached_page;
            }
            if ((uint32)previous_page != page)
            {
                packet = r_u32(0x801132B8);
                cached_page = page;
                SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)previous_page, NULL);
                ordering_table = r_u32(0x801132BC);
                AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 12));
                w_u32(0x801132B8, packet + 12);
            }
            packet = r_u32(0x801132B8);
            w_u8(packet + 3, 4);
            w_u8(packet + 7, 0x64);
            w_u16(packet + 8, x);
            w_u16(packet + 10, y);
            value = (uint16)atlas->x;
            w_u8(packet + 12, (value & 63) << shift);
            value = (uint16)atlas->y;
            w_u8(packet + 13, value);
            width = (uint16)atlas->advance;
            w_u16(packet + 18, height);
            w_u16(packet + 16, width);
            clut_x = atlas->clut_x;
            clut_y = atlas->clut_y;
            clut = GetClut(clut_x, clut_y);
            w_u16(packet + 14, clut);
            opcode = r_u8(packet + 7);
            w_u8(packet + 4, color);
            w_u8(packet + 5, color >> 8);
            w_u8(packet + 7, opcode | 2);
            w_u8(packet + 6, color >> 16);
            ordering_table = r_u32(0x801132BC);
            AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 20));
            value = (uint32)atlas->advance;
            w_u32(0x801132B8, packet + 20);
            x += value;
        }
        character = (uint8)*++text;
    }
    packet = r_u32(0x801132B8);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)page, NULL);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 12));
    w_u32(0x801132B8, packet + 12);
}

void front_draw_text_clip_top(const char *text, uint32 x, uint32 y, uint32 color, uint32 trim)
{
    uint32 glyph, bank, character, packet, page = 0, cached_page = 0;
    const ATLAS_ENTRY *atlas;
    uint32 shift, type, atlas_x, atlas_y, value, ordering_table, opcode;
    sint32 metric_height, depth, previous_page, clut_x, clut_y;
    uint16 clut;
    FUNCTION_MARKER(0x80097CD4, "FRONT.OVL");
    if ((sint32)trim < 0)
    {
        y -= trim;
        trim = 0;
    }
    glyph = front_font.glyph[65];
    bank = front_font.bank;
    metric_height = texture_atlas[glyph + bank].height;
    if (metric_height < (sint32)trim)
        return;
    character = (uint8)*text;
    while (character)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
            x += 4;
        else
        {
            bank = front_font.bank;
            atlas = &texture_atlas[glyph + bank];
            depth = atlas->depth;
            type = GetGraphType();
            shift = (2 - (uint32)depth) & 31;
            if (type == 1 || GetGraphType() == 2)
            {
                atlas_y = (uint16)atlas->y;
                atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 9) | ((atlas_y & 0x300) >> 3) |
                       0x80 | ((atlas_x & 0x3FF) >> 6);
            }
            else
            {
                atlas_y = (uint16)atlas->y;
                atlas_x = (uint16)atlas->x;
                page = (((uint32)depth & 3) << 7) | ((atlas_y >> 4) & 0x10) |
                       0x20 | ((atlas_x & 0x3FF) >> 6) | ((atlas_y & 0x200) << 2);
            }
            previous_page = (sint16)cached_page;
            if (!(uint16)cached_page)
            {
                cached_page = page;
                previous_page = (sint16)cached_page;
            }
            if ((uint32)previous_page != page)
            {
                packet = r_u32(0x801132B8);
                cached_page = page;
                SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)previous_page, NULL);
                ordering_table = r_u32(0x801132BC);
                AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 12));
                w_u32(0x801132B8, packet + 12);
            }
            packet = r_u32(0x801132B8);
            w_u8(packet + 3, 4);
            w_u8(packet + 7, 0x64);
            w_u16(packet + 8, x);
            w_u16(packet + 10, y + trim);
            value = (uint16)atlas->x;
            w_u8(packet + 12, (value & 63) << shift);
            value = (uint16)atlas->y;
            w_u8(packet + 13, value);
            value = (uint16)atlas->advance;
            w_u16(packet + 16, value);
            value = (uint16)atlas->height;
            w_u16(packet + 18, value - trim);
            clut_x = atlas->clut_x;
            clut_y = atlas->clut_y;
            clut = GetClut(clut_x, clut_y);
            w_u16(packet + 14, clut);
            opcode = r_u8(packet + 7);
            w_u8(packet + 4, color);
            w_u8(packet + 5, color >> 8);
            w_u8(packet + 7, opcode | 2);
            w_u8(packet + 6, color >> 16);
            ordering_table = r_u32(0x801132BC);
            AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 20));
            value = (uint32)atlas->advance;
            w_u32(0x801132B8, packet + 20);
            x += value;
        }
        character = (uint8)*++text;
    }
    packet = r_u32(0x801132B8);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12), 0, 1, (uint16)page, NULL);
    ordering_table = r_u32(0x801132BC);
    AddPrim(psx_addr(ordering_table, 4), psx_addr(packet, 12));
    w_u32(0x801132B8, packet + 12);
}
