#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

enum { FONT_SPRITE_COUNT = 350 };

GAME_FONT game_font;
static SPRT font_sprites[FONT_SPRITE_COUNT][2];
static uint32 font_sprite_index;
static sint16 font_glyph[256];
static const uint8 font_punctuation[] = ",.?/\"@$()+-=*%[];:<>'";

void game_font_reset(void)
{
    memset(&game_font, 0, sizeof(game_font));
    memset(font_glyph, 0, sizeof(font_glyph));
    memset(font_sprites, 0, sizeof(font_sprites));
    font_sprite_index = 0;
    if (!gpu_register_packet_range(font_sprites, sizeof(font_sprites)))
        abort();
}

sint32 font_init(void)
{
    uint32 character;
    uint32 punctuation;
    uint32 i;
    sint32 glyph;
    SPRT *sprite;
    FUNCTION_MARKER(0x8002E3EC, "SLUS_005.43");
    for (character = 0; character < 255; ++character)
    {
        if (character >= 192 && character < 215)
            glyph = character - 108;
        else if (character >= 216 && character < 222)
            glyph = character - 109;
        else if (character == 223)
            glyph = 143;
        else if (character >= 224 && character < 247)
            glyph = character - 111;
        else if (character >= 248 && character < 254)
            glyph = character - 112;
        else if (character >= 'A' && character <= 'Z')
            glyph = character - 'A';
        else if (character >= 'a' && character <= 'z')
            glyph = character - 71;
        else if (character == ' ')
            glyph = -1;
        else if (character >= '0' && character <= '9')
            glyph = character + 4;
        else
        {
            punctuation = 0;
            while (font_punctuation[punctuation])
            {
                if (character == font_punctuation[punctuation])
                    break;
                ++punctuation;
            }
            glyph = font_punctuation[punctuation] ? (sint32)(punctuation + 62) : -1;
        }
        font_glyph[character] = (sint16)glyph;
    }
    for (i = 0; i < FONT_SPRITE_COUNT; ++i)
    {
        sprite = &font_sprites[i][0];
        setSprt(sprite);
        setSemiTrans(sprite, 1);
        sprite = &font_sprites[i][1];
        setSprt(sprite);
        setSemiTrans(sprite, 1);
    }
    return 0;
}

static void font_emit_packets(uint32 ordering_table, const char *text, uint32 position, uint16 palette)
{
    uint32 color;
    uint32 index;
    uint32 font;
    uint32 page;
    const ATLAS_ENTRY *glyph;
    uint32 shift;
    uint32 character;
    sint32 mapping;
    sint32 format;
    sint32 width;
    sint32 height;
    uint32 u;
    uint32 v;
    FUNCTION_MARKER(0x80030D68, "SLUS_005.43");
    color = 0x66000000u | draw_color.red;
    color |= (uint32)draw_color.green << 8;
    color |= (uint32)draw_color.blue << 16;
    index = font_sprite_index;
    font = game_font.bank;
    page = frame_number & 1;
    for (;;)
    {
        SPRT *sprite = &font_sprites[index][page];
        character = (uint8)*text;
        format = texture_atlas[0].depth;
        if (!character)
            break;
        mapping = font_glyph[character];
        sprite->p[0].xy.xy = position;
        if (mapping < 0)
            position += 4;
        else
        {
            glyph = &texture_atlas[(uint32)mapping + font];
            shift = (2u - (uint32)format) & 31;
            if (font == 84)
                ++position;
            position += (uint32)glyph->advance;
            u = (uint16)glyph->x;
            v = (uint16)glyph->y;
            sprite->p[0].uv.u = (u & 0x3F) << shift;
            width = glyph->width;
            sprite->p[0].uv.v = v;
            width = (sint32)((uint32)width << shift);
            height = glyph->height;
            sprite->w = width;
            sprite->h = height;
            sprite->p[0].attr = palette;
            sprite->rgbc.rgbc = color;
            AddPrim(psx_addr(ordering_table, 4), sprite);
            ++index;
            if (index == FONT_SPRITE_COUNT)
            {
                index = 0;
                page = frame_number & 1;
            }
        }
        ++text;
    }
    game_font.end_x = position & 0xFFFF;
    font_sprite_index = index;
}

uint32 font_draw(const char *text, uint32 x, uint32 y)
{
    SPRT *sprite;
    const ATLAS_ENTRY *font_record;
    uint32 initial;
    uint32 packet;
    uint32 owner;
    uint32 result;
    uint32 position;
    uint16 palette;
    uint16 page;
    FUNCTION_MARKER(0x8002E5D8, "SLUS_005.43");
    font_record = &texture_atlas[game_font.bank];
    initial = font_sprite_index;
    position = (y << 16) + x;
    sprite = &font_sprites[initial][frame_number & 1];
    palette = GetClut(font_record->clut_x, font_record->clut_y);
    owner = r_u32(0x8004608C);
    sprite->p[0].attr = palette;
    font_emit_packets(owner + 112, text, position, palette);
    result = font_sprite_index;
    if ((uint32)(sint32)(sint16)initial != result)
    {
        DR_MODE *mode;
        page = GetTPage(font_record->depth, 1, (uint16)font_record->x & 0xFFC0, (uint16)font_record->y & 0xFF00);
        packet = r_u32(0x80040690);
        mode = (DR_MODE *)psx_addr(packet, sizeof(DR_MODE));
        SetDrawMode(mode, 0, 1, (sint16)page, NULL);
        owner = r_u32(0x8004608C);
        AddPrim(psx_addr(owner + 112, 4), mode);
        result = r_u32(owner + 112);
        w_u32(0x80040690, packet + 12);
    }
    return result;
}

sint32 font_center_x(const char *text)
{
    uint32 width = 0;
    uint32 character;
    uint32 font;
    uint32 glyph;
    sint32 mapping;
    FUNCTION_MARKER(0x8002EE70, "SLUS_005.43");
    while ((character = (uint8)*text++) != 0)
    {
        mapping = font_glyph[character];
        font = game_font.bank;
        glyph = mapping < 0 ? 0xFFFFFFFFu : (uint32)mapping + font;
        if (font == 84)
            ++width;
        // glyph -1 reads the high half of the preceding camera flag
        width += (uint32)(glyph == 0xFFFFFFFFu ? (sint16)(camera_state.snap_requested >> 16) : texture_atlas[glyph].advance);
    }
    return (sint32)((uint32)((sint32)video_view.width >> 1) - (uint32)((sint32)width >> 1) - 14);
}

uint32 font_draw_current(const char *text)
{
    uint32 x;
    uint32 y;
    FUNCTION_MARKER(0x8002ED70, "SLUS_005.43");
    x = game_font.x;
    y = game_font.y;
    return font_draw(text, x, y);
}

uint32 font_draw_centered(const char *text, uint32 y)
{
    uint32 x;
    FUNCTION_MARKER(0x8002EDA0, "SLUS_005.43");
    x = (uint32)font_center_x(text);
    game_font.x = x;
    game_font.y = y;
    return font_draw(text, x, y);
}

uint32 font_draw_integer(sint32 value)
{
    char text[24];
    FUNCTION_MARKER(0x8002F064, "SLUS_005.43");
    if (value < 0)
        sprintf(text, "-%d", (sint32)(0u - (uint32)value));
    else
        sprintf(text, "%d", value);
    return font_draw_current(text);
}

uint32 font_draw_outline(const char *text, uint32 x, uint32 y, uint32 radius)
{
    uint32 initial;
    uint32 character;
    const ATLAS_ENTRY *glyph;
    uint32 shift;
    uint32 angle;
    uint32 packet;
    uint32 owner;
    uint32 draw_x;
    uint32 draw_y;
    uint32 index;
    uint32 result;
    uint32 base_x = 0;
    uint32 base_y = 0;
    sint32 format = 0;
    sint32 mapping;
    uint16 palette;
    uint16 page;
    FUNCTION_MARKER(0x8002E718, "SLUS_005.43");
    initial = (uint16)font_sprite_index;
    while ((character = (uint8)*text) != 0)
    {
        mapping = font_glyph[character];
        if (mapping < 0)
            mapping = -1;
        else
            mapping = (sint32)((uint32)mapping + game_font.bank);
        if (mapping < 0)
            x += 4;
        else
        {
            glyph = &texture_atlas[(uint32)mapping];
            format = glyph->depth;
            shift = (2u - (uint32)format) & 31;
            base_x = (uint32)(glyph->x >> 6) << 6;
            base_y = (uint32)(glyph->y >> 8) << 8;
            for (angle = 0; angle < 4096; angle += 256)
            {
                draw_x = x + (uint32)((sint32)(radius * (uint32)rsin((sint32)angle)) >> 9);
                draw_y = (uint32)rcos((sint32)angle);
                packet = r_u32(0x80040690);
                draw_y = y + (uint32)((sint32)(radius * draw_y) >> 12);
                SPRT *sprite = (SPRT *)psx_addr(packet, sizeof(SPRT));
                setSprt(sprite);
                setSemiTrans(sprite, 1);
                sprite->p[0].xy.x = draw_x;
                sprite->p[0].xy.y = draw_y;
                sprite->p[0].uv.u = ((uint32)glyph->x - base_x) << shift;
                sprite->p[0].uv.v = (uint32)(uint8)glyph->y - base_y;
                sprite->w = (uint32)glyph->width << shift;
                sprite->h = glyph->height;
                palette = GetClut(glyph->clut_x, glyph->clut_y);
                sprite->rgbc.r = draw_color.red;
                sprite->rgbc.g = draw_color.green;
                character = draw_color.blue;
                sprite->p[0].attr = palette;
                sprite->rgbc.b = character;
                owner = r_u32(0x8004608C);
                AddPrim(psx_addr(owner + 112, 4), sprite);
                w_u32(0x80040690, packet + 20);
            }
            if (game_font.bank == 84)
                ++x;
            x += (uint32)glyph->advance;
            index = font_sprite_index + 1;
            font_sprite_index = index;
            if (index == FONT_SPRITE_COUNT)
                font_sprite_index = 0;
        }
        ++text;
    }
    index = font_sprite_index;
    game_font.end_x = x;
    result = (uint32)(sint32)(sint16)initial;
    if (result != index)
    {
        DR_MODE *mode;
        page = GetTPage(format, 1, (sint32)base_x, (sint32)base_y);
        packet = r_u32(0x80040690);
        mode = (DR_MODE *)psx_addr(packet, sizeof(DR_MODE));
        SetDrawMode(mode, 0, 1, (sint16)page, NULL);
        owner = r_u32(0x8004608C);
        AddPrim(psx_addr(owner + 112, 4), mode);
        result = r_u32(owner + 112);
        w_u32(0x80040690, packet + 12);
    }
    return result;
}

uint32 font_draw_centered_outline(const char *text, uint32 y, sint32 radius)
{
    uint32 x;
    FUNCTION_MARKER(0x8002EDF4, "SLUS_005.43");
    x = (uint32)font_center_x(text);
    game_font.x = x;
    game_font.y = y;
    if (radius > 0)
        return font_draw_outline(text, x, y, (uint32)radius);
    return font_draw(text, x, y);
}

static sint32 font_draw_justified_body(const char *text, uint32 layout, uint32 *native_layout)
{
    DR_MODE *mode;
    uint32 remaining;
    uint32 x;
    uint32 y;
    uint32 spaces;
    uint32 step;
    uint32 accumulated = 0;
    uint32 previous = 0;
    uint32 base_x = 0;
    uint32 base_y = 0;
    uint32 extra;
    uint32 character;
    const ATLAS_ENTRY *glyph;
    uint32 shift;
    uint32 packet;
    uint32 owner;
    uint32 blue;
    sint32 format = 0;
    sint32 mapping;
    uint16 palette;
    uint16 page;
    remaining = (native_layout != NULL ? native_layout[5] : r_u32(layout + 20));
    x = (native_layout != NULL ? native_layout[0] : r_u32(layout));
    spaces = (native_layout != NULL ? native_layout[4] : r_u32(layout + 16));
    y = (native_layout != NULL ? native_layout[1] : r_u32(layout + 4));
    if ((sint32)spaces > 0)
        step = (uint32)((sint32)((native_layout != NULL ? native_layout[3] : r_u32(layout + 12)) << 16) / (sint32)spaces);
    else
        step = 0;
    while ((character = (uint8)*text) != 0)
    {
        if ((sint32)remaining <= 0)
            break;
        if (character != '[' && character != ']')
        {
            mapping = font_glyph[(uint8)*text];
            if (mapping < 0)
                mapping = -1;
            else
                mapping = (sint32)((uint32)mapping + game_font.bank);
            if (mapping >= 0)
            {
                glyph = &texture_atlas[(uint32)mapping];
                base_x = (uint32)(glyph->x >> 6) << 6;
                format = glyph->depth;
                packet = r_u32(0x80040690);
                shift = (2u - (uint32)format) & 31;
                base_y = (uint32)(glyph->y >> 8) << 8;
                SPRT *sprite = (SPRT *)psx_addr(packet, sizeof(SPRT));
                setSprt(sprite);
                sprite->p[0].xy.x = x;
                sprite->p[0].xy.y = y;
                sprite->p[0].uv.u = ((uint32)glyph->x - base_x) << shift;
                sprite->p[0].uv.v = (uint32)(uint8)glyph->y - base_y;
                sprite->w = (uint32)glyph->width << shift;
                sprite->h = glyph->height;
                palette = GetClut(glyph->clut_x, glyph->clut_y);
                sprite->rgbc.r = draw_color.red;
                sprite->rgbc.g = draw_color.green;
                blue = draw_color.blue;
                sprite->p[0].attr = palette;
                sprite->rgbc.b = blue;
                setSemiTrans(sprite, 0);
                owner = r_u32(0x8004608C);
                AddPrim(psx_addr(owner + 112, 4), sprite);
                x += (uint32)glyph->advance;
                w_u32(0x80040690, r_u32(0x80040690) + 20);
            }
            else if (mapping == -1)
            {
                --spaces;
                if (spaces)
                {
                    accumulated += step;
                    x += 4 + (uint32)((sint32)accumulated >> 16) - (uint32)((sint32)previous >> 16);
                    previous = accumulated;
                }
                else
                {
                    extra = (native_layout != NULL ? native_layout[3] : r_u32(layout + 12));
                    x += 4 + extra - (uint32)((sint32)accumulated >> 16);
                    accumulated = extra << 16;
                }
            }
            else
                x += 4;
            --remaining;
        }
        ++text;
    }
    if (native_layout != NULL)
        native_layout[0] = x;
    else
        w_u32(layout, x);
    game_font.end_x = x;
    page = GetTPage(format, 1, (sint32)base_x, (sint32)base_y);
    packet = r_u32(0x80040690);
    mode = (DR_MODE *)psx_addr(packet, sizeof(DR_MODE));
    SetDrawMode(mode, 0, 1, (sint16)page, NULL);
    owner = r_u32(0x8004608C);
    AddPrim(psx_addr(owner + 112, 4), mode);
    w_u32(0x80040690, packet + 12);
    return (sint32)remaining;
}

sint32 font_draw_justified(const char *text, uint32 layout)
{
    FUNCTION_MARKER(0x8002EA2C, "SLUS_005.43");
    return font_draw_justified_body(text, layout, NULL);
}

sint32 font_draw_justified_native(const char *text, uint32 layout[6])
{
    return font_draw_justified_body(text, 0, layout);
}

sint32 text_measure_width(uint32 text)
{
    uint32 character;
    sint32 glyph;
    uint32 index;
    uint32 font;
    sint32 width;
    uint32 result = 0;
    FUNCTION_MARKER(0x8002EF24, "SLUS_005.43");
    for (;;)
    {
        character = r_u8(text++);
        if (!character)
            break;
        glyph = font_glyph[character];
        font = game_font.bank;
        if (glyph >= 0)
            index = (uint32)glyph + font;
        else
            index = 0xFFFFFFFF;
        width = index == 0xFFFFFFFFu ? (sint16)(camera_state.snap_requested >> 16) : texture_atlas[index].advance;
        if (font == 0x54)
            ++result;
        result += (uint32)width;
    }
    return (sint32)result;
}

sint32 text_measure_width_without_brackets(uint32 text)
{
    uint32 character;
    sint32 glyph;
    uint32 index;
    uint32 result = 0;
    FUNCTION_MARKER(0x8002EFC4, "SLUS_005.43");
    character = r_u8(text);
    while (character)
    {
        if (character != '[' && character != ']')
        {
            glyph = font_glyph[character];
            if (glyph < 0)
                index = 0xFFFFFFFF;
            else
                index = (uint32)glyph + game_font.bank;
            if ((sint32)index < 0)
                result += 4;
            else
                result += (uint32)texture_atlas[index].advance;
        }
        ++text;
        character = r_u8(text);
    }
    return (sint32)result;
}
