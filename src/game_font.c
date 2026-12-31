#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

enum
{
    FONT_SPRITE_COUNT = 350
};

GAME_FONT game_font;
static SPRT font_sprs[FONT_SPRITE_COUNT][2];
static uint32 font_spr_idx;
static sint16 font_glyph[256];
static const uint8 font_punctuation[] = ",.?/\"@$()+-=*%[];:<>'";

void font_register_sprs(void)
{
    if (!gpu_register_packet_range(font_sprs, sizeof(font_sprs)))
        abort();
}

sint32 font_init(void)
{
    uint32 character;
    uint32 punctuation_idx;
    uint32 i;
    sint32 glyph;
    SPRT *spr;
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
            punctuation_idx = 0;
            while (font_punctuation[punctuation_idx])
            {
                if (character == font_punctuation[punctuation_idx])
                    break;
                ++punctuation_idx;
            }
            glyph = font_punctuation[punctuation_idx] ? (sint32)(punctuation_idx + 62) : -1;
        }
        font_glyph[character] = (sint16)glyph;
    }
    for (i = 0; i < FONT_SPRITE_COUNT; ++i)
    {
        spr = &font_sprs[i][0];
        setSprt(spr);
        setSemiTrans(spr, 1);
        spr = &font_sprs[i][1];
        setSprt(spr);
        setSemiTrans(spr, 1);
    }
    return 0;
}

static void font_emit_packets(uint32 *ot_entry, const char *text, uint32 xy, uint16 clut)
{
    uint32 color;
    uint32 spr_idx;
    uint32 bank;
    uint32 frame_bank;
    const ATLAS_ENTRY *glyph;
    uint32 u_shift;
    uint32 character;
    sint32 glyph_idx;
    sint32 tex_depth;
    sint32 width;
    sint32 height;
    uint32 u;
    uint32 v;
    FUNCTION_MARKER(0x80030D68, "SLUS_005.43");
    color = 0x66000000 | draw_color.r;
    color |= (uint32)draw_color.g << 8;
    color |= (uint32)draw_color.b << 16;
    spr_idx = font_spr_idx;
    bank = game_font.bank;
    frame_bank = frame_number & 1;
    for (;;)
    {
        SPRT *spr = &font_sprs[spr_idx][frame_bank];
        character = (uint8)*text;
        tex_depth = tex_atlas[0].depth;
        if (!character)
            break;
        glyph_idx = font_glyph[character];
        spr->p[0].xy.xy = xy;
        if (glyph_idx < 0)
            xy += 4;
        else
        {
            glyph = &tex_atlas[glyph_idx + bank];
            u_shift = 2u - tex_depth & 31;
            if (bank == 84)
                ++xy;
            xy += glyph->advance;
            u = (uint16)glyph->x;
            v = (uint16)glyph->y;
            spr->p[0].uv.u = (u & 0x3F) << u_shift;
            width = glyph->width;
            spr->p[0].uv.v = v;
            width = (uint32)width << u_shift;
            height = glyph->height;
            spr->w = width;
            spr->h = height;
            spr->p[0].attr = clut;
            spr->rgbc.rgbc = color;
            render_enqueue(ot_entry, spr, LAYER_TEXT);
            ++spr_idx;
            if (spr_idx == FONT_SPRITE_COUNT)
            {
                spr_idx = 0;
                frame_bank = frame_number & 1;
            }
        }
        ++text;
    }
    game_font.end_x = xy & 0xFFFF;
    font_spr_idx = spr_idx;
}

static uint32 font_draw(const char *text, uint32 x, uint32 y)
{
    SPRT *spr;
    const ATLAS_ENTRY *font_entry;
    uint32 start_idx;
    uint32 packet_offset;
    uint32 *ot_entry;
    uint32 draw_result;
    uint32 xy;
    uint16 clut;
    uint16 tpage;
    FUNCTION_MARKER(0x8002E5D8, "SLUS_005.43");
    font_entry = &tex_atlas[game_font.bank];
    start_idx = font_spr_idx;
    xy = (y << 16) + x;
    spr = &font_sprs[start_idx][frame_number & 1];
    clut = GetClut(font_entry->clut_x, font_entry->clut_y);
    ot_entry = hd_active() ? NULL : render_state.active->ot;
    spr->p[0].attr = clut;
    font_emit_packets(ot_entry, text, xy, clut);
    draw_result = font_spr_idx;
    if ((uint32)(sint32)(sint16)start_idx != draw_result)
    {
        DR_MODE *mode;
        tpage = GetTPage(font_entry->depth, 1, (uint16)font_entry->x & 0xFFC0, (uint16)font_entry->y & 0xFF00);
        packet_offset = render_state.list->used;
        mode = (DR_MODE *)render_packet_at(render_state.list, packet_offset, sizeof(DR_MODE));
        SetDrawMode(mode, 0, 1, (sint16)tpage, NULL);
        ot_entry = hd_active() ? NULL : render_state.active->ot;
        render_enqueue(ot_entry, mode, LAYER_TEXT);
        draw_result = hd_active() ? 0 : *ot_entry;
        render_state.list->used = packet_offset + 12;
    }
    return draw_result;
}

static sint32 font_center_x(const char *text)
{
    uint32 width = 0;
    uint32 character;
    uint32 atlas_idx;
    sint32 glyph_idx;
    FUNCTION_MARKER(0x8002EE70, "SLUS_005.43");
    while ((character = (uint8)*text++) != 0)
    {
        glyph_idx = font_glyph[character];
        atlas_idx = glyph_idx < 0 ? 0xFFFFFFFF : glyph_idx + game_font.bank;
        if (game_font.bank == 84)
            ++width;
        // glyph -1 reads the high half of the preceding camera flag
        width += (uint32)(atlas_idx == 0xFFFFFFFF ? (sint16)(camera_state.snap_requested >> 16) : tex_atlas[atlas_idx].advance);
    }
    return (sint32)((uint32)((sint32)video_view.width >> 1) - (uint32)((sint32)width >> 1) - 14);
}

uint32 font_draw_cur(const char *text)
{
    FUNCTION_MARKER(0x8002ED70, "SLUS_005.43");
    return font_draw(text, game_font.x, game_font.y);
}

static void font_set_glyph_tex(SPRT *spr, const ATLAS_ENTRY *glyph, uint32 base_x, uint32 base_y, uint32 u_shift)
{
    uint16 clut;
    uint32 b;

    spr->p[0].uv.u = ((uint32)glyph->x - base_x) << u_shift;
    spr->p[0].uv.v = ((uint8)glyph->y) - base_y;
    spr->w = (uint32)glyph->width << u_shift;
    spr->h = glyph->height;
    clut = GetClut(glyph->clut_x, glyph->clut_y);
    spr->rgbc.r = draw_color.r;
    spr->rgbc.g = draw_color.g;
    b = draw_color.b;
    spr->p[0].attr = clut;
    spr->rgbc.b = b;
}

static uint32 font_draw_outline(const char *text, uint32 x, uint32 y, uint32 radius)
{
    uint32 start_idx;
    uint32 char_code;
    const ATLAS_ENTRY *glyph;
    uint32 angle;
    uint32 packet_offset;
    uint32 *ot_entry;
    uint32 draw_x;
    uint32 c, spr_y;
    uint32 spr_idx;
    uint32 draw_result;
    uint32 base_x = 0;
    uint32 base_y = 0;
    sint32 tex_depth = 0;
    sint32 glyph_idx;
    uint16 tpage;
    FUNCTION_MARKER(0x8002E718, "SLUS_005.43");
    start_idx = (uint16)font_spr_idx;
    while ((char_code = (uint8)*text) != 0)
    {
        glyph_idx = font_glyph[char_code];
        if (glyph_idx < 0)
            glyph_idx = -1;
        else
            glyph_idx += game_font.bank;
        if (glyph_idx < 0)
            x += 4;
        else
        {
            glyph = &tex_atlas[(uint32)glyph_idx];
            tex_depth = glyph->depth;
            base_x = (uint32)(glyph->x >> 6) << 6;
            base_y = (uint32)(glyph->y >> 8) << 8;
            for (angle = 0; angle < 4096; angle += 256)
            {
                draw_x = x + ((sint32)(radius * rsin((sint32)angle)) >> 9);
                c = rcos((sint32)angle);
                packet_offset = render_state.list->used;
                spr_y = y + ((sint32)(radius * c) >> 12);
                SPRT *spr = (SPRT *)render_packet_at(render_state.list, packet_offset, sizeof(SPRT));
                setSprt(spr);
                setSemiTrans(spr, 1);
                spr->p[0].xy.x = draw_x;
                spr->p[0].xy.y = spr_y;
                font_set_glyph_tex(spr, glyph, base_x, base_y, 2u - tex_depth & 31);
                ot_entry = hd_active() ? NULL : render_state.active->ot;
                render_enqueue(ot_entry, spr, LAYER_TEXT);
                render_state.list->used = packet_offset + 20;
            }
            if (game_font.bank == 84)
                ++x;
            x += glyph->advance;
            spr_idx = font_spr_idx + 1;
            font_spr_idx = spr_idx;
            if (spr_idx == FONT_SPRITE_COUNT)
                font_spr_idx = 0;
        }
        ++text;
    }
    spr_idx = font_spr_idx;
    game_font.end_x = x;
    draw_result = (sint32)(sint16)start_idx;
    if (draw_result != spr_idx)
    {
        DR_MODE *mode;
        tpage = GetTPage(tex_depth, 1, (sint32)base_x, (sint32)base_y);
        packet_offset = render_state.list->used;
        mode = (DR_MODE *)render_packet_at(render_state.list, packet_offset, sizeof(DR_MODE));
        SetDrawMode(mode, 0, 1, (sint16)tpage, NULL);
        ot_entry = hd_active() ? NULL : render_state.active->ot;
        render_enqueue(ot_entry, mode, LAYER_TEXT);
        draw_result = hd_active() ? 0 : *ot_entry;
        render_state.list->used = packet_offset + 12;
    }
    return draw_result;
}

uint32 font_draw_centered_outline(const char *text, uint32 y, sint32 radius)
{
    uint32 x;
    FUNCTION_MARKER(0x8002EDF4, "SLUS_005.43");
    x = font_center_x(text);
    game_font.x = x;
    game_font.y = y;
    if (radius > 0)
        return font_draw_outline(text, x, y, radius);
    return font_draw(text, x, y);
}

sint32 font_draw_justified(const char *text, GAME_TEXT_LAYOUT *layout)
{
    FUNCTION_MARKER(0x8002EA2C, "SLUS_005.43");
    DR_MODE *mode;
    uint32 chars_left;
    uint32 x;
    uint32 y;
    uint32 spaces;
    uint32 space_step;
    uint32 extra_used = 0;
    uint32 prev_extra = 0;
    uint32 base_x = 0;
    uint32 base_y = 0;
    uint32 character;
    const ATLAS_ENTRY *glyph;
    uint32 packet_offset;
    uint32 *ot_entry;
    sint32 tex_depth = 0;
    sint32 glyph_idx;
    uint16 tpage;
    chars_left = layout->characters;
    x = layout->x;
    spaces = layout->spaces;
    y = layout->y;
    if ((sint32)spaces > 0)
        space_step = (sint32)(layout->extra << 16) / (sint32)spaces;
    else
        space_step = 0;
    while ((character = (uint8)*text) != 0)
    {
        if ((sint32)chars_left <= 0)
            break;
        if (character != '[' && character != ']')
        {
            glyph_idx = font_glyph[(uint8)*text];
            if (glyph_idx < 0)
                glyph_idx = -1;
            else
                glyph_idx += game_font.bank;
            if (glyph_idx >= 0)
            {
                glyph = &tex_atlas[(uint32)glyph_idx];
                base_x = (uint32)(glyph->x >> 6) << 6;
                tex_depth = glyph->depth;
                packet_offset = render_state.list->used;
                base_y = (uint32)(glyph->y >> 8) << 8;
                SPRT *spr = (SPRT *)render_packet_at(render_state.list, packet_offset, sizeof(SPRT));
                setSprt(spr);
                spr->p[0].xy.x = x;
                spr->p[0].xy.y = y;
                font_set_glyph_tex(spr, glyph, base_x, base_y, 2u - tex_depth & 31);
                setSemiTrans(spr, 0);
                ot_entry = hd_active() ? NULL : render_state.active->ot;
                render_enqueue(ot_entry, spr, LAYER_TEXT);
                x += glyph->advance;
                render_state.list->used += 20;
            }
            else if (glyph_idx == -1)
            {
                --spaces;
                if (spaces)
                {
                    extra_used += space_step;
                    x += 4 + (uint32)((sint32)extra_used >> 16) - (uint32)((sint32)prev_extra >> 16);
                    prev_extra = extra_used;
                }
                else
                {
                    x += 4 + layout->extra - ((sint32)extra_used >> 16);
                    extra_used = layout->extra << 16;
                }
            }
            else
                x += 4;
            --chars_left;
        }
        ++text;
    }
    layout->x = x;
    game_font.end_x = x;
    tpage = GetTPage(tex_depth, 1, (sint32)base_x, (sint32)base_y);
    packet_offset = render_state.list->used;
    mode = (DR_MODE *)render_packet_at(render_state.list, packet_offset, sizeof(DR_MODE));
    SetDrawMode(mode, 0, 1, (sint16)tpage, NULL);
    ot_entry = hd_active() ? NULL : render_state.active->ot;
    render_enqueue(ot_entry, mode, LAYER_TEXT);
    render_state.list->used = packet_offset + 12;
    return (sint32)chars_left;
}

sint32 text_measure_width(const char *text)
{
    uint32 character;
    sint32 glyph_idx;
    uint32 atlas_idx;
    sint32 advance;
    uint32 width_sum = 0;
    FUNCTION_MARKER(0x8002EF24, "SLUS_005.43");
    for (;;)
    {
        character = (uint8)*text++;
        if (!character)
            break;
        glyph_idx = font_glyph[character];
        if (glyph_idx >= 0)
            atlas_idx = glyph_idx + game_font.bank;
        else
            atlas_idx = 0xFFFFFFFF;
        advance = atlas_idx == 0xFFFFFFFF ? (sint16)(camera_state.snap_requested >> 16) : tex_atlas[atlas_idx].advance;
        if (game_font.bank == 0x54)
            ++width_sum;
        width_sum += advance;
    }
    return (sint32)width_sum;
}

sint32 text_measure_width_without_brackets(const char *text)
{
    uint32 character;
    sint32 glyph_idx;
    uint32 atlas_idx;
    uint32 width_sum = 0;
    FUNCTION_MARKER(0x8002EFC4, "SLUS_005.43");
    character = (uint8)*text;
    while (character)
    {
        if (character != '[' && character != ']')
        {
            glyph_idx = font_glyph[character];
            if (glyph_idx < 0)
                atlas_idx = 0xFFFFFFFF;
            else
                atlas_idx = glyph_idx + game_font.bank;
            if ((sint32)atlas_idx < 0)
                width_sum += 4;
            else
                width_sum += tex_atlas[atlas_idx].advance;
        }
        ++text;
        character = (uint8)*text;
    }
    return (sint32)width_sum;
}

typedef struct RADIO_MESSAGE
{
    char text[76];
    uint32 color;
    uint16 age, len, revealed;
    uint32 rate, phase;
} RADIO_MESSAGE;

typedef struct RADIO_QUEUE
{
    RADIO_MESSAGE entries[4];
    uint16 write, head, count;
} RADIO_QUEUE;

static RADIO_QUEUE messages;
uint32 message_baseline = 56;

sint32 message_init(void)
{
    FUNCTION_MARKER(0x80014FB0, "SLUS_005.43");
    messages.write = 0;
    messages.head = 0;
    messages.count = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        RADIO_MESSAGE *message = &messages.entries[i];
        strcpy(message->text, " ");
        message->color = 0xFF8020;
        message->revealed = 0;
        message->age = 0;
        message->len = 0;
    }
    return 0;
}

sint32 message_add(char *text, uint32 style, uint32 duration)
{
    uint32 len;
    uint32 duration_end;
    uint32 chunk_end;
    uint32 split_idx;
    uint32 duration_frames;
    uint32 color;
    sint32 enabled;
    sint32 prev_end;
    sint32 scaled_len;
    sint32 chunk_duration, reveal_rate;
    sint32 next_write;
    uint8 saved_char;
    char *chunk;
    FUNCTION_MARKER(0x8001507C, "SLUS_005.43");
    enabled = (sint16)disp_options.messages;
    if (!enabled)
        return enabled;
    len = (uint32)strlen(text);
    if ((sint16)len >= 76)
    {
        duration_end = 0;
        prev_end = 0;
        for (;;)
        {
            chunk_end = duration_end + 75;
            duration_end = chunk_end;
            split_idx = 75;
            if ((sint16)len < (sint16)chunk_end)
            {
                split_idx = 75 - (chunk_end - len);
                duration_end = len;
            }
            chunk_duration = (sint32)((sint64)(sint32)(duration * ((uint32)(sint32)(sint16)duration_end - (uint32)prev_end)) / (sint16)len);
            if ((sint16)duration_end >= (sint16)len)
                return message_add(text, style, chunk_duration);
            while (split_idx && text[split_idx] != ' ')
            {
                --split_idx;
            }
            // force progress when the first 75 bytes have no usable break
            if (!split_idx)
                split_idx = 75;
            chunk = text;
            saved_char = (uint8)text[(sint16)split_idx];
            text += (sint16)split_idx;
            *text = 0;
            message_add(chunk, style, chunk_duration);
            *text = (char)saved_char;
            prev_end = (sint16)duration_end;
        }
    }
    RADIO_MESSAGE *message = &messages.entries[messages.write];
    if (len >= sizeof(message->text))
        abort();
    memcpy(message->text, text, len + 1);
    message->len = (uint16)len;
    if (style == 1)
        color = 0x80FF;
    else if (style == 2)
        color = 0x20E020;
    else
    {
        color = 0xFF8020;
    }
    message->color = color;
    message->age = 0;
    message->revealed = 0;
    message->phase = 0;
    if (duration)
    {
        scaled_len = (uint32)(sint16)message->len << 8;
        duration_frames = (video_standard ? 25 : 30) * duration;
        if (!duration_frames)
        {
            trap(7);
            reveal_rate = scaled_len < 0 ? 1 : -1;
        }
        else
            reveal_rate = (sint32)((sint64)scaled_len / (sint32)duration_frames);
        message->rate = reveal_rate;
    }
    else
        message->rate = 512;
    if (messages.count < 4)
        ++messages.count;
    else
        messages.head = (uint16)((messages.head + 1) % 4);
    next_write = (messages.write + 1) % 4;
    messages.write = (uint16)next_write;
    return next_write;
}

static void message_draw_cursor(uint32 pos[2], const uint32 dimensions[2], uint32 color)
{
    POLY_F4 *poly;
    uint32 packet_offset, x, y, extent;
    FUNCTION_MARKER(0x80086028, "GAME.OVL");
    packet_offset = render_state.list->used;
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    render_state.list->used = packet_offset + 24;
    poly->rgbc.rgbc = color;
    if (video_standard != 0)
    {
        pos[1] += (uint32)((sint32)pos[1] >> 4);
    }
    x = pos[0];
    poly->p[0].x = (sint16)(uint16)x;
    y = pos[1];
    poly->p[0].y = (sint16)(uint16)y;
    x = pos[0];
    extent = dimensions[0];
    poly->p[1].x = (sint16)((uint16)(x + extent));
    y = pos[1];
    poly->p[1].y = (sint16)(uint16)y;
    x = pos[0];
    poly->p[2].x = (sint16)(uint16)x;
    y = pos[1];
    extent = dimensions[1];
    poly->p[2].y = (sint16)((uint16)(y + extent));
    x = pos[0];
    extent = dimensions[0];
    poly->p[3].x = (sint16)((uint16)(x + extent));
    y = pos[1];
    extent = dimensions[1];
    poly->p[3].y = (sint16)((uint16)(y + extent));
    setPolyF4(poly);
    render_insert_prim(10, poly);
}

static void message_set_line_pos(const RADIO_MESSAGE *message, uint32 line_y)
{
    uint32 line_x, pal_mode;

    line_x = ((sint32)(512u - text_measure_width(message->text)) >> 1) - 18u;
    pal_mode = video_standard;
    game_font.x = line_x;
    game_font.y = line_y;
    if (pal_mode != 0)
        game_font.y = line_y + ((sint32)line_y >> 4);
}

void message_draw_queue(void)
{
    uint32 cur, line_offset, slot_idx, line_y, color, r, g, b;
    uint32 saved_char, reveal_phase, head, queue_count;
    uint32 cursor_pos[2], cursor_size[2];
    sint32 len, revealed, view_height, message_age;
    FUNCTION_MARKER(0x800859F4, "GAME.OVL");
    cur = messages.head;
    if (messages.entries[cur].len == 0)
        return;
    game_font.bank = 84;
    line_offset = 0;
    for (slot_idx = 0; slot_idx < 4; ++slot_idx)
    {
        len = (sint16)messages.entries[slot_idx].len;
        if (len != 0)
        {
            if (((sint16)messages.entries[slot_idx].revealed) >= len)
                ++line_offset;
        }
    }
    if (line_offset == messages.count)
        --line_offset;
    view_height = video_view.height;
    gameplay_scratch = message_baseline;
    if (view_height < 200)
    {
        gameplay_scratch = video_standard * 10 + 142;
    }
    line_y = gameplay_scratch - line_offset * 10;
    for (slot_idx = 0; slot_idx < 4; ++slot_idx)
    {
        RADIO_MESSAGE *message = &messages.entries[cur];
        if (((sint16)message->len) == 0)
            return;
        message_age = (sint16)message->age;
        if (message_age < 151)
        {
            b = (uint32)(sint16)(message->color >> 16);
            message_age = (sint16)message->age;
            draw_color.r = message->color;
            color = message->color;
            draw_color.b = b;
            draw_color.g = (sint32)color >> 8;
            if (message_age < 151)
                goto message_reveal;
        }
        color = message->color;
        if (((sint16)message->age) >= 154)
        {
            r = (color & 255) >> 1;
            g = color >> 9 & 127;
            b = color >> 17 & 127;
        }
        else
        {
            r = (color & 255) + 17;
            g = (color >> 8 & 255) + 17;
            b = (color >> 16 & 255) + 17;
            if (r >= 256)
                r = 255;
            if (g >= 256)
                g = 255;
            if (b >= 256)
                b = 255;
        }
        if (r == 0 && g == 0 && b == 0)
        {
            queue_count = messages.count;
            head = messages.head;
            message->len = 0;
            ++head;
            messages.head = (uint16)head;
            messages.count = (uint16)(queue_count - 1);
            if ((sint16)head >= 4)
                messages.head = 0;
            goto message_advance;
        }
        draw_color.r = r;
        draw_color.g = g;
        draw_color.b = b;
        message_set_line_pos(message, line_y);
        font_draw_cur(message->text);
        message->color = r + (g << 8) + (b << 16);
        goto message_advance;
    message_reveal:
        revealed = (sint16)message->revealed;
        if (revealed < ((sint16)message->len))
        {
            message_set_line_pos(message, line_y);
            revealed = (sint16)message->revealed;
            if ((uint32)revealed >= sizeof(message->text))
                abort();
            saved_char = (uint8)message->text[revealed];
            message->text[revealed] = 0;
            font_draw_cur(message->text);
            revealed = (sint16)message->revealed;
            message->text[revealed] = (char)saved_char;
            if (frame_number % 3 != 0)
            {
                cursor_pos[0] = game_font.end_x + 4;
                cursor_pos[1] = line_y + 1;
                cursor_size[0] = 6;
                cursor_size[1] = 8;
                message_draw_cursor(cursor_pos, cursor_size, message->color);
            }
            reveal_phase = message->phase;
            reveal_phase += message->rate;
            message->phase = reveal_phase;
            message->revealed = (uint16)((uint32)message->revealed + ((sint32)reveal_phase >> 8));
            message->phase = ((uint8)message->phase);
            if (((sint16)message->revealed) >= ((sint16)message->len))
                message->age = 0;
            return;
        }
        message_set_line_pos(message, line_y);
        font_draw_cur(message->text);
    message_advance:
        ++message->age;
        cur = (cur + 1) % 4;
        line_y += 10;
    }
}
