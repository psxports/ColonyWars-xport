#include "game_functions.h"
#include "psx_gpu.h"
#include <stdlib.h>
#include <string.h>

typedef struct CHARACTER_PICKER
{
    const char *characters;
    uint32 texture, selected_color, ordinary_color;
    uint16 length, columns, rows, width, height, x, y;
    uint16 selection, repeat_timer, repeat_interval, repeat_delay;
} CHARACTER_PICKER;

typedef struct PASSWORD_MENU
{
    char input[23], confirmed[23];
    uint16 length, named_index, valid, reviewing, chapter;
} PASSWORD_MENU;

static CHARACTER_PICKER picker;
static PASSWORD_MENU password;

const char front_save_alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz123456789 ";
static const char password_alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789*?";

static const struct
{
    const char *code;
    const char *label;
} named_codes[] =
{
    {"Hestas*Retort", "Infinite Energy"},
    {"Commander*Jeffer", "Select Level"},
    {"Memo*X33RTY", "Infinite Secondary Weapons"},
    {"Tranquillex", "Supercooled Weapons"},
    {"All*cheats*off", "Switch All Cheats Off"},
};

void front_input_reset(void)
{
    memset(&picker, 0, sizeof(picker));
    memset(&password, 0, sizeof(password));
    strcpy(password.confirmed, "HELLO mum 123");
}

uint32 front_initialize_character_picker(uint32 texture, const PSX_RECT *rectangle, const char *characters)
{
    uint32 length;
    const ATLAS_ENTRY *atlas;
    uint32 width;
    sint32 doubled_width;
    sint32 columns;
    sint32 columns16;
    sint32 numerator;
    uint32 rows;
    FUNCTION_MARKER(0x800A5A34, "FRONT.OVL");
    picker.texture = texture;
    picker.selection = 0u;
    picker.characters = characters;
    length = (uint32)strlen(characters);
    picker.length = (uint16)length;
    picker.x = (uint16)rectangle->x;
    picker.y = (uint16)rectangle->y;
    atlas = &texture_atlas[texture];
    width = (uint32)atlas->width << ((2u - (uint32)atlas->depth) & 31u);
    picker.width = (uint16)width;
    picker.height = (uint16)atlas->height;
    doubled_width = (sint32)(sint16)width * 2;
    if (doubled_width == 0)
        abort();
    columns = rectangle->w / doubled_width;
    columns16 = (sint16)columns;
    numerator = (sint32)(sint16)length + columns16 - 1;
    if (columns16 == 0)
        abort();
    rows = (uint32)(numerator / columns16);
    picker.selected_color = 0x808080u;
    picker.repeat_delay = 30u;
    picker.repeat_timer = 30u;
    picker.ordinary_color = 0x404040u;
    picker.repeat_interval = 8u;
    picker.columns = (uint16)columns;
    picker.rows = (uint16)rows;
    return rows;
}

uint32 front_update_character_picker(void)
{
    uint32 buttons;
    uint32 value;
    uint32 columns;
    uint32 moved = 0u;
    uint32 x;
    uint32 y;
    uint32 start_x;
    uint32 right;
    uint32 step_x;
    uint32 step_y;
    const char *characters;
    SPRT *sprite;
    uint32 character;
    uint32 index = 0u;
    uint32 glyph;
    const ATLAS_ENTRY *atlas;
    uint32 shift;
    uint32 packet;
    uint32 table;
    uint32 color;
    uint32 selected_color;
    uint32 ordinary_color;
    uint32 selected_character;
    uint32 clut;
    uint16 page = 0u;
    uint16 previous_page = 0u;
    sint16 space_index = -1;
    sint16 space_x = 0;
    sint16 space_y = 0;
    sint32 page_x;
    sint32 page_y;
    sint32 depth;
    FUNCTION_MARKER(0x800A5BA4, "FRONT.OVL");
    buttons = frame_buttons.pressed;
    if (buttons == 0u)
    {
        value = picker.repeat_timer - 1u;
        picker.repeat_timer = (uint16)value;
        if ((uint16)value == 0u)
        {
            buttons = frame_buttons.held;
            picker.repeat_timer = (uint16)(picker.repeat_interval);
        }
    }
    else
    {
        picker.repeat_timer = (uint16)(picker.repeat_delay);
    }
    if ((buttons & 0x8000u) != 0u)
    {
        value = picker.selection - 1u;
        picker.selection = (uint16)value;
        moved = 1u;
        if ((sint16)value < 0)
            picker.selection = (uint16)(picker.length + 1u);
    }
    if ((buttons & 0x2000u) != 0u)
    {
        value = picker.selection + 1u;
        picker.selection = (uint16)value;
        moved = 1u;
        if ((sint32)(sint16)value >= (sint16)picker.length + 2)
            picker.selection = 0u;
    }
    if ((buttons & 0x1000u) != 0u)
    {
        value = picker.selection;
        columns = picker.columns;
        value -= columns;
        picker.selection = (uint16)value;
        moved = 1u;
        if ((sint16)value < 0)
        {
            value += (uint32)((sint32)(sint16)columns * (sint16)picker.rows);
            picker.selection = (uint16)value;
            if ((sint32)(sint16)value >= (sint16)picker.length + 2)
                picker.selection = (uint16)(value - columns);
        }
    }
    if ((buttons & 0x4000u) != 0u)
    {
        value = picker.selection;
        columns = picker.columns;
        value += columns;
        picker.selection = (uint16)value;
        moved = 1u;
        if ((sint32)(sint16)value >= (sint16)picker.length + 2)
        {
            value -= (uint32)((sint32)(sint16)columns * ((sint16)picker.rows - 1));
            picker.selection = (uint16)value;
            if ((sint16)value >= (sint16)columns)
                picker.selection = (uint16)(value - columns);
        }
    }
    if (moved != 0u)
    {
        sound_play_sample_pitch(10u, 128u);
        sound_play_sample_pitch(10u, 128u);
    }
    x = (uint32)(sint16)picker.x;
    y = (uint32)(sint16)picker.y;
    selected_color = picker.selected_color;
    step_x = (uint32)(sint16)picker.width << 1;
    columns = (uint32)(sint16)picker.columns;
    characters = picker.characters;
    ordinary_color = picker.ordinary_color;
    value = picker.texture;
    step_y = (uint32)(sint16)picker.height * 3u;
    front_font.bank = value;
    character = (uint8)*characters;
    step_y = (uint32)((sint32)step_y >> 1);
    start_x = x;
    right = x + columns * step_x - 1u;
    while (character != 0u)
    {
        glyph = front_font.glyph[character];
        if ((sint32)glyph >= 0)
        {
            atlas = &texture_atlas[glyph + front_font.bank];
            depth = atlas->depth;
            shift = (2u - (uint32)depth) & 31u;
            page_x = (atlas->x / 64) * 64;
            page_y = (atlas->y / 256) * 256;
            page = GetTPage(depth, 1, page_x, page_y);
            if (previous_page == 0u)
                previous_page = page;
            if (previous_page != page)
            {
                packet = r_u32(0x801132B8u);
                value = previous_page;
                previous_page = page;
                SetDrawMode((DR_MODE *)psx_addr(packet, 12u), 0, 1, (uint16)value, NULL);
                table = r_u32(0x801132BCu);
                AddPrim(psx_addr(table, 4u), psx_addr(packet, 12u));
                w_u32(0x801132B8u, packet + 12u);
            }
            packet = r_u32(0x801132B8u);
            sprite = (SPRT *)psx_addr(packet, sizeof(SPRT));
            setSprt(sprite);
            sprite->p[0].xy.x = (sint16)x;
            sprite->p[0].xy.y = (sint16)y;
            sprite->p[0].uv.u = (uint8)(((uint32)atlas->x - (uint32)page_x) << shift);
            sprite->p[0].uv.v = (uint8)((uint8)atlas->y - (uint32)page_y);
            sprite->w = (uint16)((uint32)atlas->width << shift);
            sprite->h = (uint16)atlas->height;
            clut = GetClut(atlas->clut_x, atlas->clut_y);
            sprite->p[0].attr = clut;
            color = (uint32)(sint16)picker.selection == index ? selected_color : ordinary_color;
            sprite->rgbc.r = (uint8)color;
            sprite->rgbc.g = (uint8)(color >> 8);
            sprite->rgbc.b = (uint8)(color >> 16);
            setSemiTrans(sprite, 1);
            table = r_u32(0x801132BCu);
            x += step_x;
            AddPrim(psx_addr(table, 4u), sprite);
            if ((sint32)right < (sint32)x)
            {
                x = start_x;
                y += step_y;
            }
            w_u32(0x801132B8u, packet + 20u);
        }
        else if (glyph == 0xFFFFFFFFu)
        {
            space_index = (sint16)index;
            space_x = (sint16)(x + (uint32)(((sint16)picker.width - 15) >> 1));
            space_y = (sint16)(y + (uint32)(((sint16)picker.height - 5) >> 1));
            x += step_x;
            if ((sint32)right < (sint32)x)
            {
                x = start_x;
                y += step_y;
            }
        }
        ++characters;
        character = (uint8)*characters;
        ++index;
    }
    packet = r_u32(0x801132B8u);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12u), 0, 1, page, NULL);
    table = r_u32(0x801132BCu);
    AddPrim(psx_addr(table, 4u), psx_addr(packet, 12u));
    value = (uint32)(sint16)picker.width;
    w_u32(0x801132B8u, packet + 12u);
    columns = (uint32)(sint16)picker.selection;
    characters = picker.characters;
    x += (uint32)((sint32)(value - 15u) >> 1);
    value = (uint32)(sint16)picker.height;
    XASSERT(columns < index + 2u);
    selected_character = columns < index ? (uint8)characters[columns] : 0u;
    front_font.bank = 0u;
    y += (uint32)((sint32)(value - 5u) >> 1);
    if (space_index != -1)
    {
        if (columns == (uint32)(sint32)space_index)
        {
            front_draw_colored_text_native("spc", (uint32)(sint32)space_x, (uint32)(sint32)space_y, selected_color);
            selected_character = 32u;
        }
        else
        {
            front_draw_colored_text_native("spc", (uint32)(sint32)space_x, (uint32)(sint32)space_y, ordinary_color);
        }
    }
    if ((uint32)(sint16)picker.selection == index)
    {
        front_draw_colored_text_native("del", x, y, selected_color);
        selected_character = 8u;
    }
    else
    {
        front_draw_colored_text_native("del", x, y, ordinary_color);
    }
    x += step_x;
    ++index;
    if ((sint32)right < (sint32)x)
    {
        x = start_x;
        y += step_y;
    }
    if ((uint32)(sint16)picker.selection == index)
    {
        front_draw_colored_text_native("end", x, y, selected_color);
        selected_character = 13u;
    }
    else
    {
        front_draw_colored_text_native("end", x, y, ordinary_color);
    }
    if ((buttons & 0x40u) == 0u)
        return 0u;
    sound_play_sample_pitch(11u, 128u);
    sound_play_sample_pitch(11u, 128u);
    return selected_character;
}

uint32 front_settings_code_character(uint32 code)
{
    FUNCTION_MARKER(0x800AC3A4, "FRONT.OVL");
    XASSERT(code < sizeof(password_alphabet) - 1);
    return (uint8)password_alphabet[code];
}

uint32 front_settings_code_value(uint32 character)
{
    const char *table = password_alphabet;
    uint8 index = 0;
    FUNCTION_MARKER(0x800AC3F4, "FRONT.OVL");
    while ((uint8)*table)
    {
        if ((uint8)*table == (uint8)character)
            return index;
        ++table;
        ++index;
    }
    return 0xFF;
}

sint32 front_find_named_code(const char *code)
{
    uint32 index;
    FUNCTION_MARKER(0x800AC4B8, "FRONT.OVL");
    for (index = 0; index < sizeof(named_codes) / sizeof(named_codes[0]); ++index)
    {
        if (strcmp(code, named_codes[index].code) == 0)
            return (sint32)index;
    }
    return -1;
}

void front_apply_confirmed_password(void)
{
    sint32 index;
    FUNCTION_MARKER(0x800A6BC8, "FRONT.OVL");
    index = (sint16)password.named_index;
    if (index >= 0)
        front_apply_named_code(index);
    else
        campaign_apply_code();
}

void front_initialize_password_menu(void)
{
    PSX_RECT rectangle;
    uint32 length;
    uint32 result;
    uint32 value;
    FUNCTION_MARKER(0x800A6760, "FRONT.OVL");
    front_configure_layer(1u, 1u, 0xA8u);
    if ((sint16)front_flow.navigation_enabled != 0)
    {
        strcpy(password.input, front_settings.code);
    }
    if (strcmp(password.input, "lZaampyIODg?Pt7e") == 0)
        password.input[0] = 0;
    password.named_index = 0xFFFFu;
    length = (uint32)strlen(password.input);
    password.length = (uint16)length;
    rectangle.x = 80;
    rectangle.y = 200;
    rectangle.w = 280;
    rectangle.h = 20;
    front_initialize_character_picker(0xFDu, &rectangle, password_alphabet);
    result = front_decode_settings_code(password.input);
    password.valid = (uint16)result;
    if ((sint16)result == 1)
    {
        value = (uint8)(front_settings.packed[2] >> 8);
        front_menu.action_state[1] = (uint8)(0u);
        password.chapter = (uint16)value;
    }
    else
    {
        front_menu.action_state[1] = (uint8)(1u);
    }
    password.reviewing = (uint16)(front_flow.navigation_enabled);
}

void front_update_password_menu(void)
{
    PSX_RECT rectangle;
    uint32 key;
    uint32 value;
    uint32 result;
    uint32 text;
    sint32 length;
    sint32 named;
    sint32 index;
    FUNCTION_MARKER(0x800A68A8, "FRONT.OVL");
    front_font.bank = 0xFDu;
    rectangle.x = 40;
    rectangle.y = 130;
    rectangle.w = 120;
    rectangle.h = 10;
    front_draw_colored_text_native("Password", 48u, 134u, 0x808080u);
    front_draw_colored_text_native(password.input, 164u, 136u, 0x808080u);
    front_draw_text_entry_frame(0x1B8u, &rectangle, 0x808080u);
    if ((sint16)password.reviewing == 0)
    {
        key = front_update_character_picker();
        if ((uint8)key == 8u)
        {
            length = (sint16)password.length;
            if (length <= 0)
                return;
            value = (uint32)length - 1u;
        }
        else if ((uint8)key == 13u)
        {
            front_flow.navigation_enabled = (uint16)1u;
            password.reviewing = 1u;
            strcpy(password.confirmed, password.input);
            named = front_find_named_code(password.input);
            password.named_index = (uint16)named;
            if ((sint16)named == -1)
            {
                result = front_decode_settings_code(password.input);
                value = (uint8)(front_settings.packed[2] >> 8);
                password.valid = (uint16)result;
                password.chapter = (uint16)value;
            }
            else
            {
                password.valid = 1u;
            }
            front_menu.action_state[1] = (uint8)((sint16)password.valid == 1 ? 0u : 1u);
            return;
        }
        else
        {
            if ((uint8)key == 0u)
                return;
            length = (sint16)password.length;
            if (length >= 22)
                return;
            password.input[length] = (char)key;
            value = password.length + 1u;
        }
        password.length = (uint16)value;
        password.input[value] = 0;
        return;
    }
    if ((sint16)password.valid == 1)
    {
        named = (sint16)password.named_index;
        if (named == -1)
        {
            index = (sint16)password.chapter;
            if (index < 90)
                text = r_u32(0x800F2468u + (uint32)index * 4u);
            else
                text = r_u32(0x800F2350u + (uint32)index * 4u);
            front_draw_colored_text(text, 46u, 64u, 0x808080u);
        }
        else
        {
            XASSERT((uint32)named < sizeof(named_codes) / sizeof(named_codes[0]));
            front_draw_colored_text_native(named_codes[named].label, 46u, 64u, 0x808080u);
        }
    }
    else
    {
        front_draw_colored_text_native("Invalid password .", 46u, 64u, 0x808080u);
    }
}
