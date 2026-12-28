#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static void front_draw_wide_text(const char *text, uint32 x, uint32 y, uint32 color);
static sint32 front_wide_character_glyph(uint32 character);
static void front_draw_text_clip_bottom(const char *text, uint32 x, uint32 y, uint32 color, uint32 height);
static void front_draw_text_clip_top(const char *text, uint32 x, uint32 y, uint32 color, uint32 trim);

FRONT_FONT front_font;

static void front_emit_font_mode(uint32 packet_offset, uint32 bucket, uint16 page)
{
    DR_MODE *mode = render_packet_at(&front_render.active->list, packet_offset, sizeof(*mode));
    SetDrawMode(mode, 0, 1, page, NULL);
    AddPrim(front_render.active->ot + bucket, mode);
}

static void front_emit_glyph(uint32 packet_offset, uint32 bucket, const ATLAS_ENTRY *atlas, uint32 x, uint32 y, uint32 texel_shift, uint32 top, uint32 height, uint32 color, sint32 semi)
{
    SPRT *spr = render_packet_at(&front_render.active->list, packet_offset, sizeof(*spr));
    setSprt(spr);
    spr->p[0].xy.x = (sint16)x;
    spr->p[0].xy.y = (sint16)y;
    spr->p[0].uv.u = (uint8)(((uint16)atlas->x & 63u) << texel_shift);
    spr->p[0].uv.v = (uint8)(atlas->y + top);
    spr->w = atlas->advance;
    spr->h = (sint16)height;
    spr->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
    spr->rgbc.r = (uint8)color;
    spr->rgbc.g = (uint8)(color >> 8);
    spr->rgbc.b = (uint8)(color >> 16);
    if (semi)
        spr->rgbc.code |= 2;
    AddPrim(front_render.active->ot + bucket, spr);
}

void front_draw_text_with_blend(const char *text, uint32 x, uint32 y, uint32 color, sint32 blend)
{
    uint32 character;
    uint32 glyph;
    uint32 bank;
    const ATLAS_ENTRY *atlas;
    uint32 page = 0;
    uint32 cached_page = 0;
    uint32 packet_offset;
    uint32 atlas_y;
    uint32 glyph_advance;
    sint32 prev_page;
    sint32 depth;
    sint32 graph_type;
    FUNCTION_MARKER(0x80097118, "FRONT.OVL");
    character = (uint8)*text;
    if (character & 128)
    {
        front_draw_wide_text(text, x, y, color);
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
            atlas = &tex_atlas[glyph + bank];
            depth = atlas->depth;
            graph_type = GetGraphType();
            if (graph_type == 1 || GetGraphType() == 2)
            {
                page = ((uint32)depth & 3) << 9 | ((uint32)blend & 3) << 7 | ((uint32)((uint16)atlas->y) & 0x300) >> 3 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6;
            }
            else
            {
                atlas_y = (uint16)atlas->y;
                page = ((uint32)depth & 3) << 7 | ((uint32)blend & 3) << 5 | atlas_y >> 4 & 0x10 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6 | (atlas_y & 0x200) << 2;
            }
            prev_page = (sint16)cached_page;
            if (!(uint16)cached_page)
            {
                cached_page = page;
                prev_page = (sint16)cached_page;
            }
            if ((uint32)prev_page != page)
            {
                packet_offset = front_render.active->list.used;
                cached_page = page;
                front_emit_font_mode(packet_offset, 0, (uint16)prev_page);
                front_render.active->list.used = packet_offset + 12;
            }
            packet_offset = front_render.active->list.used;
            front_emit_glyph(packet_offset, 0, atlas, x, y, 2 - (uint32)depth & 31, 0, (uint16)atlas->height, color, blend > 0);
            glyph_advance = atlas->advance;
            front_render.active->list.used = packet_offset + 20;
            x += glyph_advance;
        }
        character = (uint8) * ++text;
    }
    packet_offset = front_render.active->list.used;
    front_emit_font_mode(packet_offset, 0, (uint16)page);
    front_render.active->list.used = packet_offset + 12;
}

static uint32 front_text_quotient(uint32 numerator, uint32 denominator)
{
    if (!denominator || numerator == 0x80000000 && denominator == 0xFFFFFFFF)
        abort();
    return (uint32)((sint32)numerator / (sint32)denominator);
}

void front_reset_text_emphasis(void)
{
    FUNCTION_MARKER(0x80099360, "FRONT.OVL");
    front_font.emphasis = 0;
}

uint32 front_text_width_without_brackets(const char *text)
{
    uint32 width = 0;
    uint32 character;
    uint32 glyph;
    FUNCTION_MARKER(0x80099370, "FRONT.OVL");
    character = (uint8)*text;
    while (character)
    {
        if (character != '[' && character != ']')
        {
            glyph = front_font.glyph[character];
            if ((sint32)glyph < 0)
                width += 4;
            else
            {
                width += tex_atlas[glyph + front_font.bank].advance;
            }
        }
        character = (uint8) * ++text;
    }
    return width;
}

uint32 front_scan_text_emphasis(const char *text)
{
    uint32 character;
    FUNCTION_MARKER(0x80099408, "FRONT.OVL");
    character = (uint8)*text;
    while (character)
    {
        if (character == '[')
            front_font.emphasis = 1;
        else if (character == ']')
            front_font.emphasis = 0;
        character = (uint8) * ++text;
    }
    return 0;
}

void front_draw_justified_text(const char *text, const FRONT_TEXT_LAYOUT *layout)
{
    uint32 x;
    uint32 y;
    uint32 color;
    uint32 spaces_left;
    uint32 space_step;
    uint32 extra_spacing = 0;
    uint32 prev_spacing = 0;
    uint32 character;
    uint32 glyph;
    uint32 bank;
    const ATLAS_ENTRY *atlas;
    uint32 page = 0;
    uint32 cached_page = 0;
    uint32 packet_offset;
    uint32 atlas_y;
    uint32 glyph_advance;
    sint32 prev_page;
    sint32 depth;
    sint32 graph_type;
    FUNCTION_MARKER(0x80098FB8, "FRONT.OVL");
    x = layout->x;
    spaces_left = layout->spaces;
    y = layout->y;
    color = layout->color;
    space_step = 0;
    if ((sint32)spaces_left > 0)
        space_step = front_text_quotient(layout->extra_width << 16, spaces_left);
    character = (uint8)*text;
    while (character)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
        {
            if (glyph == 0xFFFFFFFF)
            {
                --spaces_left;
                if (!spaces_left)
                {
                    x += 4 + layout->extra_width - ((sint32)extra_spacing >> 16);
                    extra_spacing = layout->extra_width << 16;
                }
                else
                {
                    extra_spacing += space_step;
                    x += 4 + (uint32)((sint32)extra_spacing >> 16) - (uint32)((sint32)prev_spacing >> 16);
                    prev_spacing = extra_spacing;
                }
            }
            else
                x += 4;
        }
        else
        {
            bank = front_font.bank;
            atlas = &tex_atlas[glyph + bank];
            depth = atlas->depth;
            graph_type = GetGraphType();
            if (graph_type == 1 || GetGraphType() == 2)
            {
                page = ((uint32)depth & 3) << 9 | 0x80 | ((uint32)((uint16)atlas->y) & 0x300) >> 3 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6;
            }
            else
            {
                atlas_y = (uint16)atlas->y;
                page = ((uint32)depth & 3) << 7 | 0x20 | atlas_y >> 4 & 0x10 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6 | (atlas_y & 0x200) << 2;
            }
            prev_page = (sint16)cached_page;
            if (!(uint16)cached_page)
            {
                cached_page = page;
                prev_page = (sint16)cached_page;
            }
            if ((uint32)prev_page != page)
            {
                packet_offset = front_render.active->list.used;
                cached_page = page;
                front_emit_font_mode(packet_offset, 0, (uint16)prev_page);
                front_render.active->list.used = packet_offset + 12;
            }
            packet_offset = front_render.active->list.used;
            front_emit_glyph(packet_offset, 0, atlas, x, y, 2 - (uint32)depth & 31, 0, (uint16)atlas->height, color, 1);
            glyph_advance = atlas->advance;
            front_render.active->list.used = packet_offset + 20;
            x += glyph_advance;
        }
        character = (uint8) * ++text;
    }
    packet_offset = front_render.active->list.used;
    front_emit_font_mode(packet_offset, 0, (uint16)page);
    front_render.active->list.used = packet_offset + 12;
}

static uint32 front_draw_emphasis_run(const char *text, FRONT_TEXT_LAYOUT *layout, uint32 clipping, sint32 extent)
{
    uint32 chars_left;
    uint32 x;
    uint32 y;
    uint32 spaces_left;
    uint32 color;
    uint32 space_step = 0;
    uint32 extra_spacing = 0;
    uint32 prev_spacing = 0;
    uint32 r;
    uint32 g;
    uint32 b;
    uint32 character;
    uint32 glyph;
    const ATLAS_ENTRY *atlas;
    uint32 bank;
    uint32 packet_offset;
    uint32 mode_offset;
    uint32 page = 0;
    uint16 cached_page = 0;
    sint32 prev_page;
    sint32 glyph_height;
    sint32 depth;
    sint32 graph_type;
    uint32 atlas_y;
    if (clipping == 1)
    {
        chars_left = layout->char_limit;
        x = layout->x;
        y = layout->y;
        if (extent < 0)
        {
            y -= extent;
            extent = 0;
        }
        if (tex_atlas[front_font.glyph[65] + front_font.bank].height < extent)
            return 0;
        spaces_left = layout->spaces;
        color = layout->color;
    }
    else
    {
        if (clipping == 2)
        {
            if (extent <= 0)
                return 0;
            glyph_height = tex_atlas[front_font.glyph[65] + front_font.bank].height;
            if (glyph_height < extent)
                extent = glyph_height;
        }
        chars_left = layout->char_limit;
        x = layout->x;
        spaces_left = layout->spaces;
        y = layout->y;
        color = layout->color;
    }
    if ((sint32)spaces_left > 0)
        space_step = front_text_quotient(layout->extra_width << 16, spaces_left);
    if (front_font.emphasis)
    {
        r = (uint8)(color << 1);
        g = (uint8)((color >> 8) << 1);
        b = (uint8)((color >> 16) << 1);
    }
    else
    {
        r = (uint8)color;
        g = (uint8)(color >> 8);
        b = (uint8)(color >> 16);
    }
    character = (uint8)*text;
    packet_offset = front_render.active->list.used;
    while (character && (sint32)chars_left > 0)
    {
        if (character == '[')
        {
            r = (uint8)(color << 1);
            g = (uint8)((color >> 8) << 1);
            b = (uint8)((color >> 16) << 1);
            front_font.emphasis = 1;
        }
        else if (character == ']')
        {
            r = (uint8)color;
            g = (uint8)(color >> 8);
            b = (uint8)(color >> 16);
            front_font.emphasis = 0;
        }
        else
        {
            character = (uint8)*text;
            glyph = front_font.glyph[character];
            if ((sint32)glyph < 0)
            {
                if (glyph == 0xFFFFFFFF)
                {
                    --spaces_left;
                    if (!spaces_left)
                    {
                        x += 4 + layout->extra_width - ((sint32)extra_spacing >> 16);
                        extra_spacing = layout->extra_width << 16;
                    }
                    else
                    {
                        extra_spacing += space_step;
                        x += 4 + (uint32)((sint32)extra_spacing >> 16) - (uint32)((sint32)prev_spacing >> 16);
                        prev_spacing = extra_spacing;
                    }
                }
                else
                    x += 4;
            }
            else
            {
                bank = front_font.bank;
                atlas = &tex_atlas[glyph + bank];
                depth = atlas->depth;
                page = 2;
                graph_type = GetGraphType();
                if (graph_type == 1 || GetGraphType() == 2)
                {
                    page = ((uint32)depth & 3) << 9 | ((uint32)((uint16)atlas->y) & 0x300) >> 3 | 0x80 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6;
                }
                else
                {
                    atlas_y = (uint16)atlas->y;
                    page = ((uint32)depth & 3) << 7 | atlas_y >> 4 & 0x10 | 0x20 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6 | (atlas_y & 0x200) << 2;
                }
                if (!cached_page)
                    cached_page = (uint16)page;
                prev_page = (sint16)cached_page;
                if ((uint32)prev_page != page)
                {
                    front_emit_font_mode(packet_offset, 1, (uint16)prev_page);
                    packet_offset += 12;
                    cached_page = (uint16)page;
                }
                uint32 top = clipping == 1 ? (uint32)extent : 0;
                front_emit_glyph(packet_offset, 1, atlas, x, y + top, 2 - (uint32)depth & 31, top, (clipping == 2 ? (uint32)extent : (uint16)atlas->height - top), r | g << 8 | b << 16, 0);
                packet_offset += 20;
                x += atlas->advance;
            }
            --chars_left;
        }
        character = (uint8) * ++text;
    }
    mode_offset = packet_offset;
    layout->x = x;
    front_emit_font_mode(mode_offset, 1, (uint16)page);
    front_render.active->list.used = mode_offset + 12;
    return chars_left;
}

uint32 front_draw_emphasized_text(const char *text, FRONT_TEXT_LAYOUT *layout)
{
    FUNCTION_MARKER(0x80099470, "FRONT.OVL");
    return front_draw_emphasis_run(text, layout, 0, 0);
}

uint32 front_draw_emphasized_text_clip_top(const char *text, FRONT_TEXT_LAYOUT *layout, sint32 trim)
{
    FUNCTION_MARKER(0x80099928, "FRONT.OVL");
    return front_draw_emphasis_run(text, layout, 1, trim);
}

uint32 front_draw_emphasized_text_clip_bottom(const char *text, FRONT_TEXT_LAYOUT *layout, sint32 height)
{
    FUNCTION_MARKER(0x80099E38, "FRONT.OVL");
    return front_draw_emphasis_run(text, layout, 2, height);
}

void front_font_reset(void)
{
    memset(&front_font, 0, sizeof(front_font));
}

void front_draw_scaled_text(const char *text, const PSX_RECT *rect, uint32 color, uint32 blend)
{
    sint32 text_width;
    sint32 depth;
    sint32 page_x;
    sint32 page_y;
    sint32 width_product, advance_product, space_product;
    sint32 scaled_width, scaled_advance;
    uint32 pen_offset = 0;
    uint32 character;
    uint32 glyph;
    const ATLAS_ENTRY *atlas;
    uint32 packet_offset;
    uint32 texel_shift;
    uint32 texel_span;
    POLY_FT4 *poly;
    uint16 page;
    FUNCTION_MARKER(0x800A9BB0, "FRONT.OVL");
    text_width = (sint16)front_text_width(text);
    character = (uint8)*text;
    while (character != 0)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
        {
            space_product = rect->w * 4;
            if (text_width == 0)
                abort();
            pen_offset += (uint32)(space_product / text_width);
        }
        else
        {
            atlas = &tex_atlas[glyph + front_font.bank];
            depth = atlas->depth;
            page_x = atlas->x / 64 * 64;
            texel_shift = 2u - depth & 31;
            page_y = atlas->y / 256 * 256;
            page = GetTPage(depth, (sint16)blend, page_x, page_y);
            packet_offset = front_render.active->list.used;
            poly = render_packet_at(&front_render.active->list, packet_offset, sizeof(*poly));
            setPolyFT4(poly);
            poly->p[1].attr = page;
            poly->p[0].xy.x = (sint16)((uint16)rect->x + pen_offset);
            poly->p[0].xy.y = rect->y;
            poly->p[0].uv.u = (uint8)(((uint32)atlas->x - page_x) << texel_shift);
            poly->p[0].uv.v = (uint8)((uint8)atlas->y - (uint32)page_y);
            texel_span = ((uint32)atlas->width << texel_shift) - 1u;
            width_product = rect->w * ((sint16)texel_span);
            if (text_width == 0)
                abort();
            scaled_width = width_product / text_width;
            poly->p[1].xy.x = (sint16)((uint16)poly->p[0].xy.x + (uint32)scaled_width);
            poly->p[1].xy.y = rect->y;
            poly->p[2].xy.x = poly->p[0].xy.x;
            poly->p[2].xy.y = (sint16)((uint16)rect->y + (uint16)rect->h);
            poly->p[3].xy.x = poly->p[1].xy.x;
            poly->p[3].xy.y = poly->p[2].xy.y;
            poly->p[1].uv.u = (uint8)(poly->p[0].uv.u + texel_span);
            poly->p[1].uv.v = poly->p[0].uv.v;
            poly->p[2].uv.u = poly->p[0].uv.u;
            poly->p[2].uv.v = (uint8)(poly->p[0].uv.v + atlas->height - 1);
            poly->p[3].uv.u = poly->p[1].uv.u;
            poly->p[3].uv.v = poly->p[2].uv.v;
            poly->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
            poly->rgbc.r = (uint8)color;
            poly->rgbc.g = (uint8)(color >> 8);
            poly->rgbc.b = (uint8)(color >> 16);
            poly->rgbc.code |= 2;
            AddPrim(front_render.active->ot + 1, poly);
            advance_product = rect->w * atlas->advance;
            if (text_width == 0)
                abort();
            scaled_advance = advance_product / text_width;
            front_render.active->list.used = packet_offset + 40;
            pen_offset += scaled_advance;
        }
        character = (uint8) * ++text;
    }
}

static void front_draw_wide_text(const char *text, uint32 x, uint32 y, uint32 color)
{
    uint32 character, bank, page, cached_page, packet_offset, glyph_advance;
    const ATLAS_ENTRY *atlas;
    uint32 atlas_y, next_packet;
    sint32 glyph, depth, graph_type, vertical_bias, prev_page;
    FUNCTION_MARKER(0x80096C3C, "FRONT.OVL");
    page = 0;
    cached_page = 0;
    if ((((uint8)text[0] | (uint32)(uint8)text[1] << 8) & 0x80) == 0)
    {
        front_draw_colored_text(text, x, y, color);
        return;
    }
    vertical_bias = (16 - tex_atlas[front_font.glyph[65] + front_font.bank].height) / 2;
    do
    {
        glyph = front_wide_character_glyph(((uint32)(sint32)(sint16)((uint8)text[0] | (uint32)(uint8)text[1] << 8)));
        if (glyph == -1)
        {
            x += 4;
        }
        else if (glyph >= 0)
        {
            bank = front_font.bank;
            atlas = &tex_atlas[bank + glyph];
            depth = atlas->depth;
            graph_type = GetGraphType();
            if (graph_type == 1 || GetGraphType() == 2)
            {
                page = ((uint32)depth & 3) << 9 | ((uint32)((uint16)atlas->y) & 0x300) >> 3 | 0x80 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6;
            }
            else
            {
                atlas_y = (uint16)atlas->y;
                page = ((uint32)depth & 3) << 7 | atlas_y >> 4 & 0x10 | 0x20 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6 | (atlas_y & 0x200) << 2;
            }
            if ((uint16)cached_page == 0)
                cached_page = (uint16)page;
            prev_page = (sint16)cached_page;
            if ((uint32)prev_page != page)
            {
                packet_offset = front_render.active->list.used;
                cached_page = (uint16)page;
                front_emit_font_mode(packet_offset, 0, (uint16)prev_page);
                next_packet = packet_offset + 12;
                front_render.active->list.used = next_packet;
            }
            packet_offset = front_render.active->list.used;
            front_emit_glyph(packet_offset, 0, atlas, x, vertical_bias > 0 ? y + vertical_bias : y, 2u - depth & 31, 0, (uint16)atlas->height, color, 1);
            glyph_advance = atlas->advance;
            front_render.active->list.used = packet_offset + 20;
            x += glyph_advance;
        }
        text += 2;
        character = (uint8)text[0] | (uint32)(uint8)text[1] << 8;
    } while (character != 0);
    packet_offset = front_render.active->list.used;
    front_emit_font_mode(packet_offset, 0, (uint16)page);
    next_packet = packet_offset + 12;
    front_render.active->list.used = next_packet;
}

static sint32 front_character_glyph(uint32 character)
{
    static const uint8 punctuation[26] = {44, 46, 63, 47, 34, 64, 36, 40, 41, 43, 45, 61, 42, 37, 91, 93, 59, 58, 60, 62, 39, 125, 123, 35, 126, 0};
    const uint8 *entry;
    uint32 punctuation_idx, candidate;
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
    entry = punctuation;
    candidate = *entry;
    if (!candidate)
        return -2;
    punctuation_idx = 0;
    while (character != candidate)
    {
        ++entry;
        candidate = *entry;
        ++punctuation_idx;
        if (!candidate)
            break;
    }
    if (*entry)
        return punctuation_idx + 0x3E;
    return -2;
}

uint32 front_init_character_map(void)
{
    uint32 character;
    FUNCTION_MARKER(0x80096AB4, "FRONT.OVL");
    for (character = 0; character < 256; ++character)
    {
        front_font.glyph[character] = front_character_glyph(character);
    }
    return 0;
}

uint32 front_text_width(const char *text)
{
    uint32 character, width = 0, glyph;
    FUNCTION_MARKER(0x80096B04, "FRONT.OVL");
    character = (uint8)*text;
    while (character)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
            width += 4;
        else
        {
            width += tex_atlas[front_font.bank + glyph].advance;
        }
        character = (uint8) * ++text;
    }
    return width;
}

void front_draw_colored_text(const char *text, uint32 x, uint32 y, uint32 color)
{
    uint32 character, glyph, bank, page = 0, cached_page = 0;
    const ATLAS_ENTRY *atlas;
    uint32 packet_offset, atlas_y, glyph_advance;
    sint32 depth, graph_type, prev_page;
    FUNCTION_MARKER(0x800976E0, "FRONT.OVL");
    character = (uint8)*text;
    if (character & 0x80)
    {
        front_draw_wide_text(text, x, y, color);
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
                atlas = &tex_atlas[bank + glyph];
                depth = atlas->depth;
                graph_type = GetGraphType();
                if (graph_type == 1 || GetGraphType() == 2)
                {
                    page = ((uint32)depth & 3) << 9 | ((uint32)((uint16)atlas->y) & 0x300) >> 3 | 0x80 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6;
                }
                else
                {
                    atlas_y = (uint16)atlas->y;
                    page = ((uint32)depth & 3) << 7 | atlas_y >> 4 & 0x10 | 0x20 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6 | (atlas_y & 0x200) << 2;
                }
                prev_page = (sint16)cached_page;
                if (!(uint16)cached_page)
                {
                    cached_page = page;
                    prev_page = (sint16)cached_page;
                }
                if ((uint32)prev_page != page)
                {
                    packet_offset = front_render.active->list.used;
                    cached_page = page;
                    front_emit_font_mode(packet_offset, 0, (uint16)prev_page);
                    front_render.active->list.used = packet_offset + 12;
                }
                packet_offset = front_render.active->list.used;
                front_emit_glyph(packet_offset, 0, atlas, x, y, 2u - depth & 31, 0, (uint16)atlas->height, color, 1);
                glyph_advance = atlas->advance;
                front_render.active->list.used = packet_offset + 20;
                x += glyph_advance;
            }
            character = (uint8) * ++text;
        } while (character);
    }
    packet_offset = front_render.active->list.used;
    front_emit_font_mode(packet_offset, 0, (uint16)page);
    front_render.active->list.used = packet_offset + 12;
}

static sint32 front_wide_character_glyph(uint32 character)
{
    uint32 lead = character & 0xFF;
    uint32 trail = character >> 8 & 0xFF;
    static const uint16 punctuation[26] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x4681, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x0000};
    const uint16 *entry;
    uint32 punctuation_idx, candidate;
    sint32 entry_code;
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
    entry = punctuation;
    entry_code = (sint16)*entry;
    candidate = *entry;
    if (!entry_code)
        return -2;
    punctuation_idx = 0;
    while ((sint16)character != (sint16)candidate)
    {
        ++entry;
        entry_code = (sint16)*entry;
        candidate = *entry;
        ++punctuation_idx;
        if (!entry_code)
            break;
    }
    entry_code = (sint16)*entry;
    punctuation_idx += 62;
    return entry_code ? (sint16)punctuation_idx : -2;
}

void front_init_glyph_widths(void)
{
    uint32 atlas_idx;
    FUNCTION_MARKER(0x800967D4, "FRONT.OVL");
    for (atlas_idx = 0; atlas_idx < 484; ++atlas_idx)
    {
        ATLAS_ENTRY *glyph = &tex_atlas[atlas_idx];
        if (!glyph->advance)
        {
            glyph->advance = (sint16)(((uint32)glyph->width) << (2 - (uint32)(sint32)glyph->depth & 31));
        }
    }
}

void front_draw_text_panel(FRONT_TEXT_PANEL *panel)
{
    uint32 line_idx, line_height, scroll, line_count, ring_height, top_trim;
    uint32 next_scroll, clip_offset, line_offset, start_line, bottom_height;
    uint32 color, y, x, right, width, bottom_line_idx, line_bottom, panel_bottom;
    const char *text;
    FUNCTION_MARKER(0x80098C10, "FRONT.OVL");
    if (!panel)
        return;
    if (!panel->line_count)
        return;
    front_font.bank = panel->font;
    line_height = panel->line_height;
    scroll = panel->scroll;
    if (panel->line_idx * line_height != scroll)
    {
        ring_height = panel->line_count * line_height;
        next_scroll = scroll + 1;
        if (!ring_height || ring_height == 0xFFFFFFFF && next_scroll == 0x80000000)
            abort();
        panel->scroll = (sint32)next_scroll % (sint32)ring_height;
    }
    line_count = panel->line_count;
    line_height = panel->line_height;
    scroll = panel->scroll;
    clip_offset = scroll + (line_count + 1) * line_height - panel->height;
    if (!line_height || line_height == 0xFFFFFFFF && clip_offset == 0x80000000)
        abort();
    top_trim = (sint32)clip_offset % (sint32)line_height;
    line_offset = scroll + line_height - top_trim;
    if (!line_height || line_height == 0xFFFFFFFF && line_offset == 0x80000000)
        abort();
    start_line = (sint32)line_offset / (sint32)line_height;
    if (!line_count || line_count == 0xFFFFFFFF && start_line == 0x80000000)
        abort();
    line_idx = (sint32)start_line % (sint32)line_count;
    color = panel->color;
    y = panel->y - top_trim;
    text = panel->lines[line_idx];
    right = panel->x + panel->width;
    x = right - front_text_width(text);
    text = panel->lines[line_idx];
    front_draw_text_clip_top(text, x, y, color, top_trim);
    for (;;)
    {
        y += panel->line_height;
        panel_bottom = panel->y + panel->height;
        line_bottom = y + panel->line_height;
        ++line_idx;
        if ((sint32)panel_bottom < (sint32)line_bottom)
            break;
        line_count = panel->line_count;
        if (!line_count || line_count == 0xFFFFFFFF && line_idx == 0x80000000)
            abort();
        text = panel->lines[((uint32)((sint32)line_idx % (sint32)line_count))];
        width = front_text_width(text);
        line_count = panel->line_count;
        if (!line_count || line_count == 0xFFFFFFFF && line_idx == 0x80000000)
            abort();
        text = panel->lines[((uint32)((sint32)line_idx % (sint32)line_count))];
        front_draw_colored_text(text, right - width, y, color);
    }
    if ((sint32)y >= (sint32)(panel->y + panel->height))
        return;
    line_count = panel->line_count;
    if (!line_count || line_count == 0xFFFFFFFF && line_idx == 0x80000000)
        abort();
    bottom_line_idx = (sint32)line_idx % (sint32)line_count;
    line_height = panel->line_height;
    scroll = panel->scroll;
    if (!line_height || line_height == 0xFFFFFFFF && scroll == 0x80000000)
        abort();
    bottom_height = (sint32)scroll % (sint32)line_height;
    text = panel->lines[bottom_line_idx];
    width = front_text_width(text);
    line_count = panel->line_count;
    if (!line_count || line_count == 0xFFFFFFFF && line_idx == 0x80000000)
        abort();
    text = panel->lines[((uint32)((sint32)line_idx % (sint32)line_count))];
    front_draw_text_clip_bottom(text, right - width, y, color, bottom_height);
}

static void front_draw_text_clip_bottom(const char *text, uint32 x, uint32 y, uint32 color, uint32 height)
{
    uint32 glyph, bank, character, packet_offset, page = 0, cached_page = 0;
    const ATLAS_ENTRY *atlas;
    uint32 graph_type, atlas_y, glyph_advance;
    sint32 metric_height, depth, prev_page;
    FUNCTION_MARKER(0x800979CC, "FRONT.OVL");
    if ((sint32)height <= 0)
        return;
    metric_height = tex_atlas[front_font.glyph[65] + front_font.bank].height;
    if (metric_height < (sint32)height)
        height = metric_height;
    character = (uint8)*text;
    while (character)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
            x += 4;
        else
        {
            bank = front_font.bank;
            atlas = &tex_atlas[glyph + bank];
            depth = atlas->depth;
            graph_type = GetGraphType();
            if (graph_type == 1 || GetGraphType() == 2)
            {
                page = ((uint32)depth & 3) << 9 | ((uint32)((uint16)atlas->y) & 0x300) >> 3 | 0x80 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6;
            }
            else
            {
                atlas_y = (uint16)atlas->y;
                page = ((uint32)depth & 3) << 7 | atlas_y >> 4 & 0x10 | 0x20 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6 | (atlas_y & 0x200) << 2;
            }
            prev_page = (sint16)cached_page;
            if (!(uint16)cached_page)
            {
                cached_page = page;
                prev_page = (sint16)cached_page;
            }
            if ((uint32)prev_page != page)
            {
                packet_offset = front_render.active->list.used;
                cached_page = page;
                front_emit_font_mode(packet_offset, 0, (uint16)prev_page);
                front_render.active->list.used = packet_offset + 12;
            }
            packet_offset = front_render.active->list.used;
            front_emit_glyph(packet_offset, 0, atlas, x, y, 2 - (uint32)depth & 31, 0, height, color, 1);
            glyph_advance = atlas->advance;
            front_render.active->list.used = packet_offset + 20;
            x += glyph_advance;
        }
        character = (uint8) * ++text;
    }
    packet_offset = front_render.active->list.used;
    front_emit_font_mode(packet_offset, 0, (uint16)page);
    front_render.active->list.used = packet_offset + 12;
}

static void front_draw_text_clip_top(const char *text, uint32 x, uint32 y, uint32 color, uint32 trim)
{
    uint32 glyph, bank, character, packet_offset, page = 0, cached_page = 0;
    const ATLAS_ENTRY *atlas;
    uint32 graph_type, atlas_y, glyph_advance;
    sint32 depth, prev_page;
    FUNCTION_MARKER(0x80097CD4, "FRONT.OVL");
    if ((sint32)trim < 0)
    {
        y -= trim;
        trim = 0;
    }
    if (tex_atlas[front_font.glyph[65] + front_font.bank].height < (sint32)trim)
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
            atlas = &tex_atlas[glyph + bank];
            depth = atlas->depth;
            graph_type = GetGraphType();
            if (graph_type == 1 || GetGraphType() == 2)
            {
                page = ((uint32)depth & 3) << 9 | ((uint32)((uint16)atlas->y) & 0x300) >> 3 | 0x80 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6;
            }
            else
            {
                atlas_y = (uint16)atlas->y;
                page = ((uint32)depth & 3) << 7 | atlas_y >> 4 & 0x10 | 0x20 | ((uint32)((uint16)atlas->x) & 0x3FF) >> 6 | (atlas_y & 0x200) << 2;
            }
            prev_page = (sint16)cached_page;
            if (!(uint16)cached_page)
            {
                cached_page = page;
                prev_page = (sint16)cached_page;
            }
            if ((uint32)prev_page != page)
            {
                packet_offset = front_render.active->list.used;
                cached_page = page;
                front_emit_font_mode(packet_offset, 0, (uint16)prev_page);
                front_render.active->list.used = packet_offset + 12;
            }
            packet_offset = front_render.active->list.used;
            front_emit_glyph(packet_offset, 0, atlas, x, y + trim, 2 - (uint32)depth & 31, 0, (uint16)atlas->height - trim, color, 1);
            glyph_advance = atlas->advance;
            front_render.active->list.used = packet_offset + 20;
            x += glyph_advance;
        }
        character = (uint8) * ++text;
    }
    packet_offset = front_render.active->list.used;
    front_emit_font_mode(packet_offset, 0, (uint16)page);
    front_render.active->list.used = packet_offset + 12;
}

enum
{
    SHIP_TEXT_PACKETS = 300,
    SHIP_TEXT_LABELS = 30
};

// page changes occupy a full sprite slot in both banks
typedef union SHIP_TEXT_PACKET
{
    SPRT spr;
    DR_MODE mode;
} SHIP_TEXT_PACKET;

typedef struct SHIP_LABEL
{
    uint32 first_packet, count;
} SHIP_LABEL;

static struct
{
    SHIP_TEXT_PACKET packets[2][SHIP_TEXT_PACKETS];
    SHIP_LABEL labels[SHIP_TEXT_LABELS];
    uint32 bank, used, count;
    uint32 reservations[2], label_reservation;
} ship_text;

static void ship_text_set_page(uint32 packet_idx, uint16 page)
{
    if (packet_idx >= SHIP_TEXT_PACKETS)
        abort();
    SetDrawMode(&ship_text.packets[0][packet_idx].mode, 0, 1, page, NULL);
    SetDrawMode(&ship_text.packets[1][packet_idx].mode, 0, 1, page, NULL);
}

uint32 front_allocate_cached_text(uint32 packet_capacity, uint32 text_capacity)
{
    FUNCTION_MARKER(0x800B64EC, "FRONT.OVL");
    if (packet_capacity != SHIP_TEXT_PACKETS || text_capacity != SHIP_TEXT_LABELS)
        abort();
    if (!gpu_register_packet_range(ship_text.packets, sizeof(ship_text.packets)))
        abort();
    ship_text.bank = 0;
    ship_text.used = 0;
    ship_text.count = 0;
    ship_text.reservations[0] = heap_alloc_back(sizeof(ship_text.packets[0]));
    ship_text.reservations[1] = heap_alloc_back(sizeof(ship_text.packets[1]));
    ship_text.label_reservation = heap_alloc_back(sizeof(ship_text.labels));
    return ship_text.label_reservation;
}

uint32 front_create_cached_text(const char *text, uint32 x, uint32 y, uint32 color)
{
    uint32 label_idx, packet_idx, character;
    uint16 page = 0, prev_page = 0;
    SHIP_LABEL *label;
    FUNCTION_MARKER(0x800B65E8, "FRONT.OVL");
    if ((uint8)*text & 128)
        return ship_text.count;
    if (ship_text.count >= SHIP_TEXT_LABELS)
        abort();
    label_idx = ship_text.count++;
    label = &ship_text.labels[label_idx];
    packet_idx = ship_text.used;
    label->first_packet = packet_idx;
    character = (uint8)*text;
    while (character)
    {
        uint32 glyph = front_font.glyph[character];
        if ((sint32)glyph < 0)
            x += 4;
        else
        {
            const ATLAS_ENTRY *atlas = &tex_atlas[glyph + front_font.bank];
            uint32 texel_shift = 2 - atlas->depth & 31;
            uint32 bank;
            page = GetTPage(atlas->depth, 1, atlas->x, atlas->y);
            if (!prev_page)
                prev_page = page;
            if (prev_page != page)
            {
                ship_text_set_page(packet_idx++, prev_page);
                prev_page = page;
            }
            if (packet_idx >= SHIP_TEXT_PACKETS)
                abort();
            for (bank = 0; bank < 2; ++bank)
            {
                SPRT *spr = &ship_text.packets[bank][packet_idx].spr;
                setSprt(spr);
                spr->p[0].xy.x = (sint16)x;
                spr->p[0].xy.y = (sint16)y;
                spr->p[0].uv.u = (uint8)(((uint16)atlas->x & 63u) << texel_shift);
                spr->p[0].uv.v = (uint8)atlas->y;
                spr->w = atlas->advance;
                spr->h = atlas->height;
                spr->p[0].attr = GetClut(atlas->clut_x, atlas->clut_y);
                spr->rgbc.r = (uint8)color;
                spr->rgbc.g = (uint8)(color >> 8);
                spr->rgbc.b = (uint8)(color >> 16);
            }
            ++packet_idx;
            x += atlas->advance;
        }
        character = (uint8) * ++text;
    }
    ship_text_set_page(packet_idx++, page);
    label->count = packet_idx - label->first_packet;
    ship_text.used = packet_idx;
    return label_idx;
}

uint32 front_draw_cached_text(uint32 label_idx)
{
    const SHIP_LABEL *label;
    uint32 packet_idx;
    FUNCTION_MARKER(0x800B69AC, "FRONT.OVL");
    if (label_idx >= ship_text.count)
        abort();
    label = &ship_text.labels[label_idx];
    for (packet_idx = label->first_packet; packet_idx < label->first_packet + label->count; ++packet_idx)
    {
        AddPrim(front_render.active->ot, &ship_text.packets[ship_text.bank][packet_idx]);
    }
    ship_text.bank ^= 1;
    return ship_text.bank;
}

void front_free_cached_text(void)
{
    FUNCTION_MARKER(0x800B6588, "FRONT.OVL");
    ship_text.used = 0;
    ship_text.count = 0;
    heap_free(ship_text.reservations[0]);
    heap_free(ship_text.reservations[1]);
    heap_free(ship_text.label_reservation);
}

void front_free_text_panel(FRONT_TEXT_PANEL *panel)
{
    uint32 line_idx;
    char *line;
    FUNCTION_MARKER(0x80097FF8, "FRONT.OVL");
    if (!panel)
        return;
    if (panel->lines)
    {
        line_idx = 0;
        if ((sint32)panel->line_count > 0)
        {
            do
            {
                line = panel->lines[line_idx];
                if (line)
                    free(line);
                ++line_idx;
            } while ((sint32)line_idx < (sint32)panel->line_count);
        }
        free(panel->lines);
    }
    free(panel);
}

FRONT_TEXT_PANEL *front_create_text_panel(const PSX_RECT *rect, uint32 font_bank, uint32 color)
{
    FRONT_TEXT_PANEL *panel;
    char **lines, **slot;
    char *line;
    uint32 line_idx;
    sint32 height, line_height, visible_lines;
    uint32 failed = 0;
    FUNCTION_MARKER(0x80098094, "FRONT.OVL");
    panel = malloc(sizeof(*panel));
    if (!panel)
        return 0;
    panel->x = rect->x;
    panel->y = rect->y;
    panel->width = rect->w;
    panel->height = rect->h;
    panel->color = color;
    panel->scroll = 0;
    panel->line_idx = 0;
    panel->font = font_bank;
    line_height = tex_atlas[font_bank].height;
    height = panel->height;
    ++line_height;
    if (!line_height)
        abort();
    visible_lines = height / line_height;
    panel->line_height = line_height;
    panel->visible_lines = visible_lines;
    panel->line_count = (uint32)visible_lines << 1;
    lines = malloc((size_t)panel->line_count * sizeof(*lines));
    panel->lines = (char **)lines;
    if (!lines)
        failed = 1;
    else if ((sint32)panel->line_count > 0)
    {
        line_idx = 0;
        do
        {
            line = malloc(52);
            lines = panel->lines;
            slot = &lines[line_idx];
            *slot = (char *)line;
            line = panel->lines[line_idx];
            if (!line)
                failed = 1;
            else
                line[0] = 0;
            ++line_idx;
        } while ((sint32)line_idx < (sint32)panel->line_count);
    }
    if (failed == 1)
    {
        front_free_text_panel(panel);
        return 0;
    }
    return panel;
}

void front_push_text_line(FRONT_TEXT_PANEL *panel, char *text)
{
    uint32 next_line, line_count, next_offset, write_offset, write_idx;
    size_t len;
    FUNCTION_MARKER(0x8009822C, "FRONT.OVL");
    if (!panel)
        return;
    next_offset = panel->line_idx + 1;
    line_count = panel->line_count;
    if (!line_count || line_count == 0xFFFFFFFF && next_offset == 0x80000000)
        abort();
    next_line = (sint32)next_offset % (sint32)line_count;
    line_count = panel->line_count;
    write_offset = panel->visible_lines + next_line;
    if (!line_count || line_count == 0xFFFFFFFF && write_offset == 0x80000000)
        abort();
    write_idx = (sint32)write_offset % (sint32)line_count;
    panel->line_idx = next_line;
    len = strlen(text);
    if (len >= 51)
    {
        text[49] = 0;
        len = 49;
    }
    strcpy(panel->lines[write_idx], text);
}

uint32 front_replace_text_byte(char *text, uint32 from, uint32 to)
{
    uint32 character;
    FUNCTION_MARKER(0x8008F4DC, "FRONT.OVL");
    character = (uint8)*text;
    from &= 255;
    while (character)
    {
        if (character == from)
            *text = (char)to;
        character = (uint8) * ++text;
    }
    return 0;
}

void front_uppercase_text(char *text)
{
    uint32 character;
    FUNCTION_MARKER(0x8008F518, "FRONT.OVL");
    character = (uint8)*text;
    while (character)
    {
        character = toupper((int)character);
        *(uint8 *)text = (uint8)character;
        character = (uint8) * ++text;
    }
}
