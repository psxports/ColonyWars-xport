#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "psx_gpu.h"

typedef struct CHARACTER_PICKER
{
    const char *characters;
    uint32 tex, sel_color, ordinary_color;
    uint16 len, columns, rows, width, height, x, y;
    uint16 selection, repeat_timer, repeat_interval, repeat_delay;
} CHARACTER_PICKER;

typedef struct PASSWORD_MENU
{
    char input[23], confirmed[23];
    uint16 len, named_idx, valid, reviewing, chapter;
} PASSWORD_MENU;

static CHARACTER_PICKER picker;
static PASSWORD_MENU password;

static const char password_alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789*?";

static const struct
{
    const char *code;
    const char *label;
} named_codes[] = {
    {"Hestas*Retort",    "Infinite Energy"           },
    {"Commander*Jeffer", "Select Level"              },
    {"Memo*X33RTY",      "Infinite Secondary Weapons"},
    {"Tranquillex",      "Supercooled Weapons"       },
    {"All*cheats*off",   "Switch All Cheats Off"     },
};

void front_input_reset(void)
{
    memset(&picker, 0, sizeof(picker));
    memset(&password, 0, sizeof(password));
    strcpy(password.confirmed, "HELLO mum 123");
}

static uint32 front_init_character_picker(uint32 tex, const PSX_RECT *rect, const char *characters)
{
    uint32 len;
    const ATLAS_ENTRY *atlas;
    uint32 width;
    sint32 doubled_width;
    sint32 columns;
    sint32 columns16;
    sint32 numerator;
    uint32 rows;
    FUNCTION_MARKER(0x800A5A34, "FRONT.OVL");
    picker.tex = tex;
    picker.selection = 0;
    picker.characters = characters;
    len = (uint32)strlen(characters);
    picker.len = (uint16)len;
    picker.x = rect->x;
    picker.y = rect->y;
    atlas = &tex_atlas[tex];
    width = (uint32)atlas->width << (2 - (uint32)atlas->depth & 31);
    picker.width = (uint16)width;
    picker.height = atlas->height;
    doubled_width = ((sint16)width) * 2;
    if (doubled_width == 0)
        abort();
    columns = rect->w / doubled_width;
    columns16 = (sint16)columns;
    numerator = ((sint16)len) + columns16 - 1;
    if (columns16 == 0)
        abort();
    rows = numerator / columns16;
    picker.sel_color = 0x808080;
    picker.repeat_delay = 30;
    picker.repeat_timer = 30;
    picker.ordinary_color = 0x404040;
    picker.repeat_interval = 8;
    picker.columns = (uint16)columns;
    picker.rows = (uint16)rows;
    return rows;
}

static uint32 front_update_character_picker(void)
{
    DR_MODE *draw_mode;
    uint32 buttons;
    uint32 next_cell;
    uint32 columns;
    uint32 moved = 0;
    uint32 x;
    uint32 y;
    uint32 start_x;
    uint32 right;
    uint32 step_x;
    uint32 step_y;
    const char *characters;
    SPRT *spr;
    uint32 character;
    uint32 cell_idx = 0;
    uint32 glyph;
    const ATLAS_ENTRY *atlas;
    uint32 texel_shift;
    uint32 packet_offset;
    uint32 *ot;
    uint32 color;
    uint32 sel_color;
    uint32 ordinary_color;
    uint32 sel_character;
    uint32 clut;
    uint16 page = 0;
    uint16 prev_page = 0;
    sint16 space_idx = -1;
    sint16 space_x = 0;
    sint16 space_y = 0;
    sint32 page_x;
    sint32 page_y;
    sint32 depth;
    FUNCTION_MARKER(0x800A5BA4, "FRONT.OVL");
    buttons = frame_buttons.pressed;
    if (buttons == 0)
    {
        uint32 repeat_ticks = picker.repeat_timer - 1;
        picker.repeat_timer = (uint16)repeat_ticks;
        if ((uint16)repeat_ticks == 0)
        {
            buttons = frame_buttons.held;
            picker.repeat_timer = picker.repeat_interval;
        }
    }
    else
    {
        picker.repeat_timer = picker.repeat_delay;
    }
    if ((buttons & 0x8000) != 0)
    {
        next_cell = picker.selection - 1;
        picker.selection = (uint16)next_cell;
        moved = 1;
        if ((sint16)next_cell < 0)
            picker.selection = (uint16)(picker.len + 1);
    }
    if ((buttons & 0x2000) != 0)
    {
        next_cell = picker.selection + 1;
        picker.selection = (uint16)next_cell;
        moved = 1;
        if (((sint16)next_cell) >= (sint16)picker.len + 2)
            picker.selection = 0;
    }
    if ((buttons & 0x1000) != 0)
    {
        next_cell = picker.selection;
        columns = picker.columns;
        next_cell -= columns;
        picker.selection = (uint16)next_cell;
        moved = 1;
        if ((sint16)next_cell < 0)
        {
            next_cell += (uint32)(((sint16)columns) * (sint16)picker.rows);
            picker.selection = (uint16)next_cell;
            if (((sint16)next_cell) >= (sint16)picker.len + 2)
                picker.selection = (uint16)(next_cell - columns);
        }
    }
    if ((buttons & 0x4000) != 0)
    {
        next_cell = picker.selection;
        columns = picker.columns;
        next_cell += columns;
        picker.selection = (uint16)next_cell;
        moved = 1;
        if (((sint16)next_cell) >= (sint16)picker.len + 2)
        {
            next_cell -= (uint32)(((sint16)columns) * ((sint16)picker.rows - 1));
            picker.selection = (uint16)next_cell;
            if ((sint16)next_cell >= (sint16)columns)
                picker.selection = (uint16)(next_cell - columns);
        }
    }
    if (moved != 0)
    {
        sound_play_sample_pitch(10, 128);
        sound_play_sample_pitch(10, 128);
    }
    x = (uint32)(sint16)picker.x;
    y = (uint32)(sint16)picker.y;
    sel_color = picker.sel_color;
    step_x = (uint32)(sint16)picker.width << 1;
    columns = (uint32)(sint16)picker.columns;
    characters = picker.characters;
    ordinary_color = picker.ordinary_color;
    step_y = (uint32)(sint16)picker.height * 3;
    front_font.bank = picker.tex;
    character = (uint8)*characters;
    step_y = (sint32)step_y >> 1;
    start_x = x;
    right = x + columns * step_x - 1;
    while (character != 0)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph >= 0)
        {
            atlas = &tex_atlas[glyph + front_font.bank];
            depth = atlas->depth;
            texel_shift = 2u - depth & 31;
            page_x = atlas->x / 64 * 64;
            page_y = atlas->y / 256 * 256;
            page = GetTPage(depth, 1, page_x, page_y);
            if (prev_page == 0)
                prev_page = page;
            if (prev_page != page)
            {
                packet_offset = front_render.active->list.used;
                uint32 draw_page = prev_page;
                prev_page = page;
                draw_mode = render_packet_at(&front_render.active->list, packet_offset, sizeof(*draw_mode));
                SetDrawMode(draw_mode, 0, 1, (uint16)draw_page, NULL);
                ot = front_render.active->ot;
                AddPrim(ot, draw_mode);
                front_render.active->list.used = packet_offset + 12;
            }
            packet_offset = front_render.active->list.used;
            spr = (SPRT *)render_packet_at(&front_render.active->list, packet_offset, sizeof(SPRT));
            setSprt(spr);
            spr->p[0].xy.x = (sint16)x;
            spr->p[0].xy.y = (sint16)y;
            spr->p[0].uv.u = (uint8)(((uint32)atlas->x - page_x) << texel_shift);
            spr->p[0].uv.v = (uint8)((uint8)atlas->y - (uint32)page_y);
            spr->w = (uint16)((uint32)atlas->width << texel_shift);
            spr->h = (uint16)atlas->height;
            clut = GetClut(atlas->clut_x, atlas->clut_y);
            spr->p[0].attr = clut;
            color = (uint32)(sint16)picker.selection == cell_idx ? sel_color : ordinary_color;
            spr->rgbc.r = (uint8)color;
            spr->rgbc.g = (uint8)(color >> 8);
            spr->rgbc.b = (uint8)(color >> 16);
            setSemiTrans(spr, 1);
            ot = front_render.active->ot;
            x += step_x;
            AddPrim(ot, spr);
            if ((sint32)right < (sint32)x)
            {
                x = start_x;
                y += step_y;
            }
            front_render.active->list.used = packet_offset + 20;
        }
        else if (glyph == 0xFFFFFFFF)
        {
            space_idx = (sint16)cell_idx;
            space_x = (sint16)(x + (((sint16)picker.width - 15) >> 1));
            space_y = (sint16)(y + (((sint16)picker.height - 5) >> 1));
            x += step_x;
            if ((sint32)right < (sint32)x)
            {
                x = start_x;
                y += step_y;
            }
        }
        ++characters;
        character = (uint8)*characters;
        ++cell_idx;
    }
    packet_offset = front_render.active->list.used;
    draw_mode = render_packet_at(&front_render.active->list, packet_offset, sizeof(*draw_mode));
    SetDrawMode(draw_mode, 0, 1, page, NULL);
    ot = front_render.active->ot;
    AddPrim(ot, draw_mode);
    uint32 cell_width = (uint32)(sint16)picker.width;
    front_render.active->list.used = packet_offset + 12;
    uint32 sel_cell = (uint32)(sint16)picker.selection;
    characters = picker.characters;
    x += (uint32)((sint32)(cell_width - 15) >> 1);
    uint32 cell_height = (uint32)(sint16)picker.height;
    XASSERT(sel_cell < cell_idx + 2u);
    sel_character = sel_cell < cell_idx ? (uint8)characters[sel_cell] : 0u;
    front_font.bank = 0;
    y += (uint32)((sint32)(cell_height - 5) >> 1);
    if (space_idx != -1)
    {
        if (sel_cell == (uint32)space_idx)
        {
            front_draw_colored_text("spc", space_x, space_y, sel_color);
            sel_character = 32;
        }
        else
        {
            front_draw_colored_text("spc", space_x, space_y, ordinary_color);
        }
    }
    if ((uint32)(sint16)picker.selection == cell_idx)
    {
        front_draw_colored_text("del", x, y, sel_color);
        sel_character = 8;
    }
    else
    {
        front_draw_colored_text("del", x, y, ordinary_color);
    }
    x += step_x;
    ++cell_idx;
    if ((sint32)right < (sint32)x)
    {
        x = start_x;
        y += step_y;
    }
    if ((uint32)(sint16)picker.selection == cell_idx)
    {
        front_draw_colored_text("end", x, y, sel_color);
        sel_character = 13;
    }
    else
    {
        front_draw_colored_text("end", x, y, ordinary_color);
    }
    if ((buttons & 0x40) == 0)
        return 0;
    sound_play_sample_pitch(11, 128);
    sound_play_sample_pitch(11, 128);
    return sel_character;
}

uint32 front_settings_code_character(uint32 code)
{
    FUNCTION_MARKER(0x800AC3A4, "FRONT.OVL");
    XASSERT(code < sizeof(password_alphabet) - 1);
    return (uint8)password_alphabet[code];
}

uint32 front_settings_code_val(uint32 character)
{
    const char *symbol = password_alphabet;
    uint8 symbol_idx = 0;
    FUNCTION_MARKER(0x800AC3F4, "FRONT.OVL");
    while ((uint8)*symbol)
    {
        if ((uint8)*symbol == (uint8)character)
            return symbol_idx;
        ++symbol;
        ++symbol_idx;
    }
    return 0xFF;
}

static sint32 front_find_named_code(const char *code)
{
    uint32 code_idx;
    FUNCTION_MARKER(0x800AC4B8, "FRONT.OVL");
    for (code_idx = 0; code_idx < sizeof(named_codes) / sizeof(named_codes[0]); ++code_idx)
    {
        if (strcmp(code, named_codes[code_idx].code) == 0)
            return (sint32)code_idx;
    }
    return -1;
}

void front_apply_confirmed_password(void)
{
    sint32 code_idx;
    FUNCTION_MARKER(0x800A6BC8, "FRONT.OVL");
    code_idx = (sint16)password.named_idx;
    if (code_idx >= 0)
        front_apply_named_code(code_idx);
    else
        campaign_apply_code();
}

void front_init_password_menu(void)
{
    PSX_RECT rect;
    uint32 len;
    uint32 valid;
    uint32 chapter;
    FUNCTION_MARKER(0x800A6760, "FRONT.OVL");
    front_configure_layer(1, 1, 0xA8);
    if ((sint16)front_flow.navigation_enabled != 0)
    {
        strcpy(password.input, front_settings.code);
    }
    if (strcmp(password.input, "lZaampyIODg?Pt7e") == 0)
        password.input[0] = 0;
    password.named_idx = 0xFFFF;
    len = (uint32)strlen(password.input);
    password.len = (uint16)len;
    rect.x = 80;
    rect.y = 200;
    rect.w = 280;
    rect.h = 20;
    front_init_character_picker(0xFD, &rect, password_alphabet);
    valid = front_decode_settings_code(password.input);
    password.valid = (uint16)valid;
    if ((sint16)valid == 1)
    {
        chapter = (uint8)(front_settings.packed[2] >> 8);
        front_menu.action_state[1] = (uint8)0;
        password.chapter = (uint16)chapter;
    }
    else
    {
        front_menu.action_state[1] = (uint8)1;
    }
    password.reviewing = front_flow.navigation_enabled;
}

void front_update_password_menu(void)
{
    PSX_RECT rect;
    uint32 key;
    uint32 next_len;
    uint32 valid;
    const char *text;
    sint32 len;
    sint32 code_idx;
    sint32 chapter;
    FUNCTION_MARKER(0x800A68A8, "FRONT.OVL");
    front_font.bank = 0xFD;
    rect.x = 40;
    rect.y = 130;
    rect.w = 120;
    rect.h = 10;
    front_draw_colored_text("Password", 48, 134, 0x808080);
    front_draw_colored_text(password.input, 164, 136, 0x808080);
    front_draw_text_entry_frame(0x1B8, &rect, 0x808080);
    if ((sint16)password.reviewing == 0)
    {
        key = front_update_character_picker();
        if ((uint8)key == 8)
        {
            len = (sint16)password.len;
            if (len <= 0)
                return;
            next_len = len - 1u;
        }
        else if ((uint8)key == 13)
        {
            front_flow.navigation_enabled = (uint16)1;
            password.reviewing = 1;
            strcpy(password.confirmed, password.input);
            code_idx = front_find_named_code(password.input);
            password.named_idx = (uint16)code_idx;
            if ((sint16)code_idx == -1)
            {
                valid = front_decode_settings_code(password.input);
                uint32 chapter_id = (uint8)(front_settings.packed[2] >> 8);
                password.valid = (uint16)valid;
                password.chapter = (uint16)chapter_id;
            }
            else
            {
                password.valid = 1;
            }
            front_menu.action_state[1] = (uint8)((sint16)password.valid == 1 ? 0 : 1);
            return;
        }
        else
        {
            if ((uint8)key == 0)
                return;
            len = (sint16)password.len;
            if (len >= 22)
                return;
            password.input[len] = (char)key;
            next_len = password.len + 1;
        }
        password.len = (uint16)next_len;
        password.input[next_len] = 0;
        return;
    }
    if ((sint16)password.valid == 1)
    {
        code_idx = (sint16)password.named_idx;
        if (code_idx == -1)
        {
            chapter = (sint16)password.chapter;
            text = front_chapter_caption(chapter < 90 ? (uint32)chapter : chapter - 70u);
            if (text)
                front_draw_colored_text(text, 46, 64, 0x808080);
        }
        else
        {
            XASSERT((uint32)code_idx < sizeof(named_codes) / sizeof(named_codes[0]));
            front_draw_colored_text(named_codes[code_idx].label, 46, 64, 0x808080);
        }
    }
    else
    {
        front_draw_colored_text("Invalid password .", 46, 64, 0x808080);
    }
}

void front_clear_password_confirmation(void)
{
    FUNCTION_MARKER(0x800A6BB8, "FRONT.OVL");
    front_flow.navigation_enabled = (uint16)0;
}
