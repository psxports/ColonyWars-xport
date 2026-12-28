#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

typedef struct FRONT_SLIDE_STATE
{
    uint32 origin[2], target[2], cur[2], step[2];
} FRONT_SLIDE_STATE;

typedef struct FRONT_FADE_STATE
{
    uint32 count, factor;
    uint8 **colors;
    uint8 (*saved)[4];
} FRONT_FADE_STATE;

typedef struct FRONT_MODE_STATE
{
    uint32 pane_origin_q16, target[2];
    uint16 entry_status[15];
} FRONT_MODE_STATE;

static const char menu_label_defaults[][32] = {
    "Calibrate",
    "Configure",
    "CONTROLLER",
    "CONFIGURATION",
    "CALIBRATE",
    "Mode",
    "Speech Volume",
    "SFX Volume",
    "Music Volume",
    "AUDIO",
    "Screen Position",
    "PAL/NTSC",
    "Subtitles",
    "Movies",
    "Default View",
    "VIDEO",
    "Accept",
    "SCREEN POSITION",
    "Enter",
    "LEVEL PASSWORD",
    "English",
    "LANGUAGE",
    "PAL/NTSC SWITCH",
    "Select Level",
    "Restart Game",
    "Demo Mode",
    "Options",
    "Log On",
    "COLONY WARS",
    "Enter Training",
    "Continue Campaign",
    "Mission Log",
    "Save",
    "Continue Campaign3",
    "DEBRIEFING",
    "Password",
    "Memory card Options",
    "Controller Options",
    "Video Options",
    "Audio Options",
    "OPTIONS",
    "Begin Campaign",
    "Select Craft",
    "Training Missions",
    "System Database",
    "Craft Database",
    "Pilot Statistics",
    "Continue Campaign2",
    "LEAGUE OF FREE WORLDS",
    "Test Screen",
    "TEST SCREEN",
    "Play End Movie",
    "Play Act Movie",
    "Select Mission 6",
    "Select Mission 5",
    "Select Mission 4",
    "Select Mission 3",
    "Select Mission 2",
    "Select Mission 1",
    "Select Act",
    "Dummy Select Mission 6",
    "Dummy Select Mission 5",
    "Dummy Select Mission 4",
    "Dummy Select Mission 3",
    "Dummy Select Mission 2",
    "Dummy Select Mission 1",
    "Play Act Movie1",
    "LEVEL SELECT",
    "Yes",
    "No",
    "RESTART GAME",
    "Fleet Craft",
    "Fighter Craft",
    "CRAFT DATABASE",
    "Select",
    "SELECT CRAFT",
    "Play End Movie",
    "Play Act Movie",
    "Select Mission 6",
    "Select Mission 5",
    "Select Mission 4",
    "Select Mission 3",
    "Select Mission 2",
    "Select Mission 1",
    "Select Act",
    "Dummy Select Mission 6",
    "Dummy Select Mission 5",
    "Dummy Select Mission 4",
    "Dummy Select Mission 3",
    "Dummy Select Mission 2",
    "Dummy Select Mission 1",
    "Play Act Movie1",
    "MISSION LOG",
    "PILOT STATISTICS",
    "Sol",
    "Draco",
    "Alpha-Centauri",
    "Diomedes",
    "Gallonigher",
    "SYSTEM DATABASE",
    "Planet name 20......",
    "Planet name 19......",
    "Planet name 18......",
    "Planet name 17......",
    "Planet name 16......",
    "Planet name 15......",
    "Planet name 14......",
    "Planet name 13......",
    "Planet name 12......",
    "Planet name 11......",
    "Planet name 10......",
    "Planet name 9.......",
    "Planet name 8.......",
    "Planet name 7.......",
    "Planet name 6.......",
    "Planet name 5.......",
    "Planet name 4.......",
    "Planet name 3.......",
    "Planet name 2.......",
    "Planet name 1.......",
    "SYSTEM DATABASE     ",
    "Planets",
    "Military Data",
    "Historical Data",
    "General Data",
    "SYSTEM INFO         ",
    "Satellites",
    "PLANETARY INFO      ",
    "Weapons\t(advanced)",
    "Weapons (intermediate)",
    "Weapons (beginner)",
    "Flight (advanced)",
    "Flight (intermediate)",
    "Flight (beginner)",
    "TRAINING MISSIONS",
    "Credits",
    "Gameplay",
    "Intro",
    "DEMO MODE",
    "Demo 5",
    "Demo 4",
    "Demo 3",
    "Demo 2",
    "Demo 1",
    "DEMO GAMEPLAY",
    "CREDITS",
    "Review Briefing",
    "Launch Craft",
    "MISSION BRIEFING",
};

static char menu_labels[sizeof(menu_label_defaults) / sizeof(menu_label_defaults[0])][32];

// several screens share writable titles and choices
static char *const menu_strings[44][21] = {
    {
     menu_labels[28],
     menu_labels[27],
     menu_labels[26],
     menu_labels[25],
     menu_labels[24],
     menu_labels[23],
     },
    {
     menu_labels[40],
     menu_labels[39],
     menu_labels[38],
     menu_labels[37],
     menu_labels[36],
     menu_labels[35],
     },
    {
     menu_labels[9],
     menu_labels[8],
     menu_labels[7],
     menu_labels[6],
     menu_labels[5],
     },
    {
     menu_labels[15],
     menu_labels[14],
     menu_labels[13],
     menu_labels[12],
     menu_labels[11],
     menu_labels[10],
     },
    {
     menu_labels[2],
     menu_labels[1],
     menu_labels[0],
     },
    {
     menu_labels[48],
     menu_labels[47],
     menu_labels[46],
     menu_labels[45],
     menu_labels[44],
     menu_labels[43],
     menu_labels[42],
     menu_labels[41],
     menu_labels[30],
     menu_labels[31],
     },
    {
     menu_labels[73],
     menu_labels[72],
     menu_labels[71],
     },
    {
     menu_labels[67],
     menu_labels[66],
     menu_labels[65],
     menu_labels[64],
     menu_labels[63],
     menu_labels[62],
     menu_labels[61],
     menu_labels[60],
     menu_labels[59],
     menu_labels[58],
     menu_labels[57],
     menu_labels[56],
     menu_labels[55],
     menu_labels[54],
     menu_labels[53],
     menu_labels[52],
     menu_labels[51],
     },
    {NULL},
    {NULL},
    {NULL},
    {NULL},
    {NULL},
    {NULL},
    {NULL},
    {NULL},
    {NULL},
    {
     menu_labels[3],
     },
    {
     menu_labels[4],
     },
    {
     menu_labels[19],
     menu_labels[18],
     menu_labels[16],
     },
    {
     menu_labels[75],
     menu_labels[74],
     },
    {
     menu_labels[17],
     },
    {
     menu_labels[21],
     menu_labels[20],
     },
    {
     menu_labels[138],
     menu_labels[137],
     menu_labels[136],
     menu_labels[135],
     },
    {
     menu_labels[145],
     },
    {
     menu_labels[22],
     },
    {
     menu_labels[148],
     menu_labels[147],
     menu_labels[146],
     },
    {
     menu_labels[148],
     menu_labels[147],
     },
    {NULL},
    {
     menu_labels[125],
     menu_labels[124],
     menu_labels[123],
     menu_labels[122],
     menu_labels[121],
     },
    {
     menu_labels[120], menu_labels[119], menu_labels[118], menu_labels[117], menu_labels[116], menu_labels[115], menu_labels[114], menu_labels[113], menu_labels[112], menu_labels[111], menu_labels[110], menu_labels[109], menu_labels[108], menu_labels[107], menu_labels[106], menu_labels[105], menu_labels[104], menu_labels[103], menu_labels[102], menu_labels[101], menu_labels[100],
     },
    {
     menu_labels[127],
     menu_labels[124],
     menu_labels[123],
     menu_labels[122],
     menu_labels[126],
     },
    {
     menu_labels[120], menu_labels[119], menu_labels[118], menu_labels[117], menu_labels[116], menu_labels[115], menu_labels[114], menu_labels[113], menu_labels[112], menu_labels[111], menu_labels[110], menu_labels[109], menu_labels[108], menu_labels[107], menu_labels[106], menu_labels[105], menu_labels[104], menu_labels[103], menu_labels[102], menu_labels[101], menu_labels[100],
     },
    {
     menu_labels[93],
     menu_labels[99],
     menu_labels[98],
     menu_labels[97],
     },
    {
     menu_labels[50],
     menu_labels[49],
     menu_labels[49],
     menu_labels[49],
     menu_labels[49],
     menu_labels[49],
     menu_labels[49],
     },
    {
     menu_labels[134],
     menu_labels[133],
     menu_labels[132],
     menu_labels[131],
     menu_labels[130],
     menu_labels[129],
     menu_labels[128],
     },
    {
     menu_labels[92],
     menu_labels[91],
     menu_labels[90],
     menu_labels[89],
     menu_labels[88],
     menu_labels[87],
     menu_labels[86],
     menu_labels[85],
     menu_labels[84],
     menu_labels[83],
     menu_labels[82],
     menu_labels[81],
     menu_labels[80],
     menu_labels[79],
     menu_labels[78],
     menu_labels[77],
     menu_labels[76],
     },
    {
     menu_labels[144],
     menu_labels[143],
     menu_labels[142],
     menu_labels[141],
     menu_labels[140],
     menu_labels[139],
     },
    {
     menu_labels[34],
     menu_labels[33],
     menu_labels[32],
     menu_labels[31],
     menu_labels[30],
     menu_labels[29],
     },
    {
     menu_labels[99],
     menu_labels[98],
     menu_labels[97],
     menu_labels[96],
     menu_labels[95],
     menu_labels[94],
     menu_labels[120],
     menu_labels[119],
     menu_labels[118],
     menu_labels[117],
     },
    {NULL},
    {
     menu_labels[34],
     menu_labels[33],
     menu_labels[32],
     menu_labels[31],
     menu_labels[30],
     menu_labels[29],
     },
    {NULL},
    {
     menu_labels[70],
     menu_labels[69],
     menu_labels[68],
     },
};

static const uint32 front_desc_colors[8] = {0x00808080, 0x00002070, 0x00808080, 0x00402000, 0x00800000, 0x00362100, 0x00682100, 0x00002070};

void front_free_scr_list(FRONT_LINK *list)
{
    uint32 type = 28;
    FRONT_LINK *next;
    FUNCTION_MARKER(0x8008D418, "FRONT.OVL");
    while (list)
    {
        switch (((uint32)(sint32)(sint16)(type - 19)))
        {
            case 0:
            case 2:
            case 5:
            case 6:
            case 9:
            case 11:
                type = list->next_type;
                next = list->next;
                free(list);
                list = next;
                break;
            default:
                diagnostic_report(100, 0x80086668, 0);
                break;
        }
    }
}

void front_init_scr_actions(void)
{
    uint32 scr_idx;
    FUNCTION_MARKER(0x8008D4C0, "FRONT.OVL");
    for (scr_idx = 0; scr_idx < 44; ++scr_idx)
    {
        front_menu.scr_action[43 - scr_idx] = (uint16)31;
    }
}

void front_reset_menu_strings(void)
{
    memcpy(menu_labels, menu_label_defaults, sizeof(menu_labels));
}

static uint32 front_load_scr_action(sint32 scr)
{
    uint32 action;
    FUNCTION_MARKER(0x8008D508, "FRONT.OVL");
    action = front_menu.scr_action[(uint32)(sint32)(sint16)scr];
    front_flow.sel_action = (uint16)action;
    return action;
}

static const FRONT_DESCRIPTOR *front_desc_end_pane(const FRONT_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x8008BEB4, "FRONT.OVL");
    front_menu.in_pane = (uint8)0;
    return desc + 1;
}

static void front_append_scr_link(uint32 type, FRONT_LINK *link)
{
    uint32 prev_type, type_offset;
    FRONT_LINK *prev_link, *pane;
    FUNCTION_MARKER(0x8008BC24, "FRONT.OVL");
    type_offset = (sint32)(sint16)((uint32)front_links.last_type - 19);
    link->self_type = (uint16)type;
    switch (type_offset)
    {
        case 0:
        case 2:
        case 5:
        case 6:
        case 9:
        case 11:
            prev_link = front_links.last_link;
            prev_link->next = (FRONT_LINK *)link;
            prev_link->next_type = (uint16)type;
            break;
        case 8:
            break;
        default:
            diagnostic_report(100, 0x800865A4, 0);
            break;
    }
    type_offset = (sint32)(sint16)(type - 19);
    switch (type_offset)
    {
        case 9:
        case 11:
            prev_link = front_links.last_link;
            link->prev_type = front_links.last_type;
            link->next = (FRONT_LINK *)0;
            link->next_type = (uint16)27;
            link->prev = (FRONT_LINK *)prev_link;
            break;
        case 0:
        case 2:
        case 5:
        case 6:
            prev_link = front_links.last_link;
            prev_type = front_links.last_type;
            pane = front_links.last_pane;
            link->next = (FRONT_LINK *)0;
            link->next_type = (uint16)27;
            link->prev = (FRONT_LINK *)prev_link;
            link->prev_type = (uint16)prev_type;
            link->owner_pane = (FRONT_LINK *)pane;
            break;
        default:
            diagnostic_report(101, 0x800865B8, 0);
            break;
    }
    front_links.last_type = (uint16)type;
    front_links.last_link = (FRONT_LINK *)link;
}

static const FRONT_DESCRIPTOR *front_desc_font(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *link;
    FUNCTION_MARKER(0x8008BEC4, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->action = desc->font;
    front_append_scr_link(30, link);
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_strings(const FRONT_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x8008C58C, "FRONT.OVL");
    if (language_idx != 0 || desc->table_idx >= 44)
        abort();
    front_menu.strings = menu_strings[desc->table_idx];
    front_menu.has_strings = 1;
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_actions(const FRONT_DESCRIPTOR *desc)
{
    uint32 table_idx;
    const FRONT_NAVIGATION *actions;
    FUNCTION_MARKER(0x8008C5D4, "FRONT.OVL");
    table_idx = (uint32)(sint16)desc->table_idx;
    actions = &front_navigation[table_idx];
    front_menu.has_actions = (uint8)1;
    front_navigation_cur = actions;
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_enter(const FRONT_DESCRIPTOR *desc)
{
    uint32 callback_idx;
    const FRONT_CALLBACK *callback;
    FUNCTION_MARKER(0x8008C60C, "FRONT.OVL");
    callback_idx = (uint32)(sint16)desc->callback_idx;
    callback = &front_scr_callbacks[callback_idx];
    front_callbacks.has_enter = (uint8)1;
    front_callbacks.enter = callback;
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_update(const FRONT_DESCRIPTOR *desc)
{
    uint32 callback_idx;
    const FRONT_CALLBACK *callback;
    FUNCTION_MARKER(0x8008C644, "FRONT.OVL");
    callback_idx = (uint32)(sint16)desc->callback_idx;
    callback = &front_scr_callbacks[49 + callback_idx];
    front_callbacks.has_update = (uint8)1;
    front_callbacks.update = callback;
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_idle(const FRONT_DESCRIPTOR *desc)
{
    uint32 callback_idx;
    const FRONT_CALLBACK *callback;
    FUNCTION_MARKER(0x8008C67C, "FRONT.OVL");
    callback_idx = (uint32)(sint16)desc->callback_idx;
    callback = &front_scr_callbacks[35 + callback_idx];
    front_callbacks.has_idle = (uint8)1;
    front_callbacks.idle = callback;
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_leave(const FRONT_DESCRIPTOR *desc)
{
    uint32 callback_idx;
    const FRONT_CALLBACK *callback;
    FUNCTION_MARKER(0x8008C6B4, "FRONT.OVL");
    callback_idx = (uint32)(sint16)desc->callback_idx;
    callback = &front_scr_callbacks[83 + callback_idx];
    front_callbacks.has_leave = (uint8)1;
    front_callbacks.leave = callback;
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_skip(const FRONT_DESCRIPTOR *desc)
{
    FUNCTION_MARKER(0x8008C6EC, "FRONT.OVL");
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_begin_pane(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *pane, *prev_pane;
    uint32 y, pal, callback_idx;
    const FRONT_PANE_CALLBACK *callback;
    FUNCTION_MARKER(0x8008BD74, "FRONT.OVL");
    front_menu.in_pane = (uint8)1;
    pane = malloc(sizeof(*pane));
    if (!front_links.panes)
        front_links.panes = (FRONT_LINK *)pane;
    pane->x = desc->x;
    y = desc->y;
    pal = video_standard;
    pane->y = (uint16)y;
    if (pal && (sint16)y >= 401)
        pane->y = (uint16)(y + 32);
    pane->action = desc->action;
    callback_idx = (uint32)(sint16)desc->callback_idx;
    callback = &front_pane_callbacks[callback_idx];
    pane->enter = callback;
    callback_idx = (uint32)(sint16)desc->callback_idx;
    callback = &front_pane_callbacks[5 + callback_idx];
    pane->update = callback;
    callback_idx = (uint32)(sint16)desc->callback_idx;
    callback = &front_pane_callbacks[10 + callback_idx];
    pane->private_state = (void *)0;
    pane->phase = (uint16)2;
    pane->leave = callback;
    front_append_scr_link(28, pane);
    prev_pane = front_links.last_pane;
    pane->next_pane = (FRONT_LINK *)0;
    if (prev_pane)
        prev_pane->next_pane = (FRONT_LINK *)pane;
    front_links.last_pane = (FRONT_LINK *)pane;
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_spr(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *color_entry;
    FUNCTION_MARKER(0x8008BF08, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = desc->x;
    link->y = desc->y;
    link->content.spr_tex = desc->tex;
    link->action = (uint16)0xFFFF;
    link->blend = desc->blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)color;
    front_append_scr_link(19, link);
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_highlight_spr(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *color_entry;
    FUNCTION_MARKER(0x8008BFB0, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = desc->x;
    link->y = desc->y;
    link->content.spr_tex = desc->tex;
    link->action = desc->action;
    link->blend = desc->blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)color;
    link->highlight_blend = desc->highlight_blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->highlight_color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->highlight_color = color;
    link->highlight_color = color;
    front_append_scr_link(19, link);
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_button(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *color_entry;
    FUNCTION_MARKER(0x8008C084, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = desc->x;
    link->y = desc->y;
    link->content.button.width = desc->width;
    link->content.button.tex = desc->tex;
    link->action = (uint16)0xFFFF;
    link->blend = desc->blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)color;
    front_append_scr_link(24, link);
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_highlight_button(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *color_entry;
    FUNCTION_MARKER(0x8008C138, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = desc->x;
    link->y = desc->y;
    link->content.button.width = desc->width;
    link->content.button.tex = desc->tex;
    link->action = desc->action;
    link->blend = desc->blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)color;
    link->highlight_blend = desc->highlight_blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->highlight_color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->highlight_color = color;
    link->highlight_color = color;
    front_append_scr_link(24, link);
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_rect(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *color_entry;
    FUNCTION_MARKER(0x8008C218, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = desc->x;
    link->y = desc->y;
    link->content.rect.height = desc->height;
    link->content.rect.width = desc->width;
    link->action = (uint16)0xFFFF;
    link->blend = desc->blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)color;
    front_append_scr_link(25, link);
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_highlight_rect(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *color_entry;
    FUNCTION_MARKER(0x8008C2CC, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = desc->x;
    link->y = desc->y;
    link->content.rect.height = desc->height;
    link->content.rect.width = desc->width;
    link->action = desc->action;
    link->blend = desc->blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)color;
    link->highlight_blend = desc->highlight_blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->highlight_color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->highlight_color = color;
    link->highlight_color = color;
    front_append_scr_link(25, link);
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_string(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *color_entry;
    FUNCTION_MARKER(0x8008C3AC, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = desc->x;
    link->y = desc->y;
    link->content.text = front_menu.strings[((sint16)desc->text_id) - 49];
    link->action = (uint16)0xFFFF;
    link->blend = desc->blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)color;
    front_append_scr_link(21, link);
    return desc + 1;
}

static const FRONT_DESCRIPTOR *front_desc_highlight_string(const FRONT_DESCRIPTOR *desc)
{
    FRONT_LINK *link;
    uint32 color;
    const uint32 *color_entry;
    FUNCTION_MARKER(0x8008C488, "FRONT.OVL");
    link = malloc(sizeof(*link));
    link->x = desc->x;
    link->y = desc->y;
    link->content.text = front_menu.strings[((sint16)desc->text_id) - 49];
    link->action = desc->action;
    link->blend = desc->blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->base_color.half[1] = (uint16)(color >> 16);
    link->base_color.half[0] = (uint16)color;
    link->highlight_blend = desc->highlight_blend;
    color_entry = &front_desc_colors[(uint32)(sint16)desc->highlight_color_id - 2];
    (void)*color_entry;
    color = *color_entry;
    link->highlight_color = color;
    link->highlight_color = color;
    front_append_scr_link(21, link);
    return desc + 1;
}

void front_select_scr(sint32 scr)
{
    uint32 action_idx, opcode, opcode_offset;
    const FRONT_DESCRIPTOR *desc;
    FUNCTION_MARKER(0x8008B85C, "FRONT.OVL");
    scr = front_route_scr(scr);
    front_flow.sel_scr = ((uint16)scr);
    for (action_idx = 0; action_idx < 15; ++action_idx)
    {
        front_menu.action_state[14 - action_idx] = (uint8)0;
    }
    front_links.last_pane = (FRONT_LINK *)0;
    scr = (sint16)scr;
    front_flow.init_reserved = (uint16)0;
    desc = front_scr_descs[(uint32)scr];
    front_links.panes = (FRONT_LINK *)0;
    front_links.last_link = (FRONT_LINK *)0;
    front_links.last_type = (uint16)27;
    front_menu.has_actions = (uint8)0;
    front_menu.has_strings = (uint8)0;
    front_menu.in_pane = (uint8)0;
    front_callbacks.has_idle = (uint8)0;
    front_callbacks.has_update = (uint8)0;
    front_callbacks.has_enter = (uint8)0;
    front_load_scr_action(scr);
    for (;;)
    {
        opcode = desc->opcode;
        if (((sint16)desc->opcode) == 65)
            break;
        if (front_menu.in_pane)
            opcode = desc->opcode;
        opcode_offset = (sint32)(sint16)(opcode - 12);
        if (!front_menu.in_pane)
        {
            switch (opcode_offset)
            {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 16:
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
                    opcode_offset = 5;
                    break;
                default:
                    diagnostic_report(100, 0x80086480, 0);
                    continue;
            }
        }
        else if (opcode_offset == 16)
        {
            diagnostic_report(100, 0x8008649C, 0);
            opcode_offset = 17;
        }
        switch (opcode_offset)
        {
            case 0:
                desc = front_desc_enter(desc);
                break;
            case 1:
                desc = front_desc_idle(desc);
                break;
            case 2:
                desc = front_desc_update(desc);
                break;
            case 3:
                desc = front_desc_leave(desc);
                break;
            case 4:
                desc = front_desc_skip(desc);
                break;
            case 5:
                desc = front_desc_strings(desc);
                break;
            case 6:
                desc = front_desc_actions(desc);
                break;
            case 7:
                desc = front_desc_spr(desc);
                break;
            case 8:
                desc = front_desc_highlight_spr(desc);
                break;
            case 9:
                desc = front_desc_string(desc);
                break;
            case 10:
                desc = front_desc_highlight_string(desc);
                break;
            case 11:
                desc = front_desc_button(desc);
                break;
            case 12:
                desc = front_desc_highlight_button(desc);
                break;
            case 13:
                desc = front_desc_rect(desc);
                break;
            case 14:
                desc = front_desc_highlight_rect(desc);
                break;
            case 16:
                desc = front_desc_begin_pane(desc);
                break;
            case 17:
                desc = front_desc_end_pane(desc);
                break;
            case 18:
                desc = front_desc_font(desc);
                break;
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

static void front_draw_string_node(FRONT_LINK *node)
{
    uint32 state, color, saved_bank;
    const char *text;
    FRONT_LINK *pane;
    uint32 disabled = 0, reduced_font = 0;
    sint32 action;
    const uint8 *native_text;
    FUNCTION_MARKER(0x8008D170, "FRONT.OVL");
    action = (sint16)node->action;
    if (action > 0)
    {
        state = front_menu.action_state[(uint32)action - 31];
        if (state == 2)
            return;
        disabled = state == 1;
    }
    if (disabled)
    {
        color = (((uint32)node->base_color.half[1]) << 16 | (node->blend | (uint32)node->base_color.half[0] << 16) >> 16) & 0xFF000000;
        color |= 0x141414;
    }
    else
    {
        if (((sint16)node->action) == ((sint16)front_flow.sel_action))
        {
            (void)node->highlight_color;
            color = node->highlight_color;
        }
        else
        {
            color = ((uint32)node->base_color.half[1]) << 16 | (node->blend | (uint32)node->base_color.half[0] << 16) >> 16;
        }
    }
    saved_bank = front_font.bank;
    if (saved_bank == 340)
    {
        text = node->content.text;
        native_text = (const uint8 *)text;
        if (strlen((const char *)native_text) >= 16)
        {
            front_font.bank = 170;
            reduced_font = 1;
        }
    }
    text = node->content.text;
    pane = node->owner_pane;
    front_draw_colored_text(text, (uint32)(((sint16)pane->x) + ((sint16)node->x)), (uint32)(((sint16)pane->y) + ((sint16)node->y)), color);
    if (reduced_font)
        front_font.bank = saved_bank;
}

void front_draw_scr_list(FRONT_LINK *list)
{
    FRONT_LINK *node;
    uint32 type;
    FUNCTION_MARKER(0x8008D2E0, "FRONT.OVL");
    node = list->next;
    type = list->next_type;
    while (node)
    {
        switch (((uint32)(sint32)(sint16)(type - 19)))
        {
            case 11:
                front_font.bank = (uint32)(sint16)node->action;
                break;
            case 9:
                break;
            case 0:
                front_draw_spr_node(node);
                break;
            case 5:
                front_draw_button_node(node);
                break;
            case 6:
                front_draw_rect_node(node);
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

static uint32 front_scr_bounds(FRONT_LINK *pane, PSX_RECT *bounds)
{
    FRONT_LINK *node;
    uint32 width;
    sint32 node_coord;
    FUNCTION_MARKER(0x8009BC1C, "FRONT.OVL");
    bounds->x = 10000;
    bounds->y = 10000;
    bounds->w = -10000;
    bounds->h = -10000;
    node = pane->next;
    while (node)
    {
        if ((sint16)node->self_type == 28)
            break;
        if ((sint16)node->action != -1)
        {
            node_coord = (sint16)node->x;
            if (node_coord < bounds->x)
                bounds->x = (sint16)node_coord;
            node_coord = (sint16)node->y;
            if (node_coord < bounds->y)
                bounds->y = (sint16)node_coord;
            node_coord = (sint16)node->x;
            if (bounds->w < node_coord)
                bounds->w = (sint16)node_coord;
            node_coord = (sint16)node->y;
            if (bounds->h < node_coord)
                bounds->h = (sint16)node_coord;
        }
        node = node->next;
    }
    width = ((uint16)bounds->w) - ((uint16)bounds->x);
    bounds->w = (sint16)width;
    bounds->h = (sint16)((uint32)(uint16)bounds->h - (uint32)(uint16)bounds->y);
    return width;
}

uint32 front_allocate_scr_state(FRONT_LINK *pane)
{
    FRONT_MODE_STATE *state;
    uint32 entry_idx, target_y;
    PSX_RECT bounds;
    FUNCTION_MARKER(0x8009BD1C, "FRONT.OVL");
    state = malloc(sizeof(*state));
    pane->private_state = state;
    if (!state)
        return 0;
    entry_idx = 14;
    for (;;)
    {
        state->entry_status[entry_idx] = 0;
        if (entry_idx == 0)
            break;
        --entry_idx;
    }
    front_scr_bounds(pane, &bounds);
    state->pane_origin_q16 = (uint32)(sint16)pane->x << 16;
    state->pane_origin_q16 = (uint32)(sint16)pane->y << 16;
    state->target[0] = (uint32)bounds.x << 16;
    target_y = (uint32)bounds.y << 16;
    state->target[1] = target_y;
    return target_y;
}

uint32 front_init_scr_slide(FRONT_LINK *pane)
{
    FRONT_SLIDE_STATE *state;
    uint32 target_y, slide_result, distance_x, step_x;
    FRONT_TEXT_PANEL *panel;
    FUNCTION_MARKER(0x8009BDC8, "FRONT.OVL");
    front_links.sliding_pane = (FRONT_LINK *)pane;
    state = malloc(sizeof(*state));
    pane->private_state = state;
    if (state)
    {
        state->target[0] = (uint32)(sint16)pane->x << 16;
        target_y = (uint32)(sint16)pane->y;
        state->origin[0] = 0x02A80000;
        distance_x = state->target[0] - state->origin[0];
        target_y <<= 16;
        state->target[1] = target_y;
        state->origin[1] = state->target[1];
        state->step[1] = 0;
        state->cur[0] = state->origin[0];
        state->cur[1] = state->origin[1];
        step_x = (uint32)((uint64)((sint64)(sint32)distance_x * (sint64)(sint32)0x88888889) >> 32);
        step_x += distance_x;
        step_x = (sint32)step_x >> 3;
        step_x -= (uint32)((sint32)distance_x >> 31);
        state->step[0] = step_x;
        pane->x = (uint16)((uint32)(sint16)(state->cur[0] >> 16));
        pane->y = (uint16)((uint32)(sint16)(state->cur[1] >> 16));
    }
    slide_result = 1;
    pane->phase = (uint16)slide_result;
    panel = front_text_panel;
    if (panel)
    {
        panel->x = (uint32)(sint16)pane->x + 4;
        uint32 panel_y = (uint32)(sint16)pane->y;
        panel = front_text_panel;
        panel_y += 2;
        panel->y = panel_y;
        slide_result = panel_y;
    }
    return slide_result;
}

void front_update_scr_slide(FRONT_LINK *pane)
{
    FRONT_SLIDE_STATE *state;
    uint32 axis_offset, cur, target, step, distance;
    uint32 slot, channel, light_level, target_level;
    FRONT_TEXT_PANEL *panel;
    sint32 prev_phase;
    FUNCTION_MARKER(0x8009BECC, "FRONT.OVL");
    state = pane->private_state;
    if (!state)
        pane->phase = (uint16)((sint16)front_flow.closing == 1 ? 2 : 0);
    else if ((sint16)front_flow.closing == 1)
    {
        pane->phase = (uint16)2;
        if (state->cur[0] == state->target[0])
            sound_play_sample(7);
        for (axis_offset = 0; axis_offset < 8; axis_offset += 4)
        {
            cur = state->cur[axis_offset / 4];
            target = state->origin[axis_offset / 4];
            step = state->step[axis_offset / 4];
            distance = cur - target;
            if ((sint32)((sint32)step < 0 ? 0 - step : step) < (sint32)((sint32)distance < 0 ? 0 - distance : distance))
            {
                state->cur[axis_offset / 4] = cur - step;
                pane->phase = (uint16)1;
            }
            else
                state->cur[axis_offset / 4] = target;
        }
        if ((sint16)pane->phase == 1)
        {
            for (slot = 0; slot < BACKGROUND_LIGHTS; ++slot)
            {
                BACKGROUND_LIGHT *light = &front_render.background.lights[slot];
                if (light->falloff == -1)
                    continue;
                for (channel = 0; channel < 3; ++channel)
                {
                    uint32 faded_level = light->cur[channel] - light->step[channel];
                    light->cur[channel] = (uint8)((sint32)faded_level < 0 ? 0 : faded_level);
                }
            }
        }
        pane->x = (uint16)((uint32)(sint16)(state->cur[0] >> 16));
        pane->y = (uint16)((uint32)(sint16)(state->cur[1] >> 16));
    }
    else
    {
        prev_phase = pane->phase;
        pane->phase = (uint16)0;
        if (state->cur[0] == state->origin[0])
            sound_play_sample(7);
        for (axis_offset = 0; axis_offset < 8; axis_offset += 4)
        {
            cur = state->cur[axis_offset / 4];
            target = state->target[axis_offset / 4];
            step = state->step[axis_offset / 4];
            distance = cur - target;
            if ((sint32)((sint32)step < 0 ? 0 - step : step) < (sint32)((sint32)distance < 0 ? 0 - distance : distance))
            {
                state->cur[axis_offset / 4] = cur + step;
                pane->phase = (uint16)1;
            }
            else
                state->cur[axis_offset / 4] = target;
        }
        if ((sint16)pane->phase == 1)
        {
            for (slot = 0; slot < BACKGROUND_LIGHTS; ++slot)
            {
                BACKGROUND_LIGHT *light = &front_render.background.lights[slot];
                if (light->falloff == -1)
                    continue;
                for (channel = 0; channel < 3; ++channel)
                {
                    light_level = light->cur[channel];
                    target_level = light->target[channel];
                    light_level += light->step[channel];
                    light->cur[channel] = (uint8)(target_level < light_level ? target_level : light_level);
                }
            }
        }
        pane->x = (uint16)((uint32)(sint16)(state->cur[0] >> 16));
        pane->y = (uint16)((uint32)(sint16)(state->cur[1] >> 16));
        if ((sint16)prev_phase != ((sint16)pane->phase))
        {
            for (slot = 0; slot < BACKGROUND_LIGHTS; ++slot)
            {
                BACKGROUND_LIGHT *light = &front_render.background.lights[slot];
                if (light->falloff == -1)
                    continue;
                memcpy(light->cur, light->target, sizeof(light->cur));
            }
            if ((sint16)front_flow.scr_changed == 1)
            {
                front_push_text_line(front_text_panel, front_menu.strings[0]);
            }
        }
    }
    panel = front_text_panel;
    if (panel)
    {
        panel = front_text_panel;
        panel->x = ((uint32)(sint16)pane->x) + 4;
        panel = front_text_panel;
        panel->y = ((uint32)(sint16)pane->y) + 2;
    }
    if ((sint16)pane->phase == 2)
    {
        for (slot = 0; slot < BACKGROUND_LIGHTS; ++slot)
        {
            BACKGROUND_LIGHT *light = &front_render.background.lights[slot];
            if (light->falloff == -1)
                continue;
            memset(light->cur, 0, sizeof(light->cur));
        }
    }
}

void front_free_scr_slide(FRONT_LINK *pane)
{
    FUNCTION_MARKER(0x8009C518, "FRONT.OVL");
    free(pane->private_state);
    pane->private_state = (void *)0;
    front_links.sliding_pane = (FRONT_LINK *)0;
}

uint32 front_init_string_fade(FRONT_LINK *pane)
{
    FRONT_FADE_STATE *state;
    FRONT_LINK *node;
    uint32 count, color_offset, channel, channel_level;
    uint8 **colors, *color;
    uint8(*saved)[4];
    sint32 type;
    FUNCTION_MARKER(0x8009C554, "FRONT.OVL");
    state = malloc(sizeof(*state));
    pane->private_state = state;
    if (state)
    {
        state->factor = ((sint16)front_flow.scr_changed == 1 ? 0 : 15);
        state->count = 0;
        node = pane->next;
        while (node)
        {
            type = (sint16)node->self_type;
            if (type == 28)
                break;
            if (type == 21)
            {
                state->count += 1;
            }
            node = node->next;
        }
        count = state->count;
        colors = malloc((size_t)count * sizeof(*colors));
        count = state->count;
        state->colors = (uint8 **)colors;
        saved = malloc((size_t)count * sizeof(*saved));
        state->saved = (uint8(*)[4])saved;
        node = pane->next;
        color_offset = 0;
        while (node)
        {
            type = (sint16)node->self_type;
            if (type == 28)
                break;
            if (type == 21)
            {
                colors = state->colors;
                colors[color_offset / 4] = node->base_color.bytes;
                for (channel = 0; channel < 3; ++channel)
                {
                    saved = state->saved;
                    channel_level = state->colors[color_offset / 4][channel];
                    saved[color_offset / 4][channel] = (uint8)channel_level;
                }
                if ((sint16)front_flow.scr_changed == 1)
                {
                    for (channel = 0; channel < 3; ++channel)
                    {
                        color = state->colors[color_offset / 4];
                        color[channel] = (uint8)0;
                    }
                }
                else
                {
                    for (channel = 0; channel < 3; ++channel)
                    {
                        color = state->colors[color_offset / 4];
                        channel_level = color[channel];
                        color[channel] = (uint8)channel_level;
                    }
                }
                color_offset += 4;
            }
            node = node->next;
        }
    }
    pane->phase = (uint16)1;
    return 1;
}

void front_update_string_fade(FRONT_LINK *pane)
{
    FRONT_FADE_STATE *state;
    uint32 string_idx, channel, scaled_level, channel_level;
    uint8 *color;
    uint8(*saved)[4];
    FUNCTION_MARKER(0x8009C7A0, "FRONT.OVL");
    state = pane->private_state;
    if (!state)
    {
        pane->phase = (uint16)((sint16)front_flow.closing == 1 ? 2 : 0);
        return;
    }
    if ((sint16)front_flow.closing == 1 && (sint16)front_flow.scr_changed == 1)
    {
        if ((sint32)state->factor > 0)
        {
            state->factor -= 1;
            pane->phase = (uint16)1;
        }
        else
            pane->phase = (uint16)2;
    }
    else
    {
        if ((sint32)state->factor < 15)
        {
            state->factor += 1;
            pane->phase = (uint16)1;
        }
        else
            pane->phase = (uint16)((sint16)front_flow.closing == 1 ? 2 : 0);
    }
    if ((sint32)state->count <= 0)
        return;
    string_idx = 0;
    do
    {
        for (channel = 0; channel < 3; ++channel)
        {
            saved = state->saved;
            scaled_level = state->factor * saved[string_idx][channel];
            color = state->colors[string_idx];
            channel_level = (uint32)((uint64)((sint64)(sint32)scaled_level * (sint64)(sint32)0x88888889) >> 32);
            channel_level += scaled_level;
            channel_level = (sint32)channel_level >> 3;
            channel_level -= (uint32)((sint32)scaled_level >> 31);
            color[channel] = (uint8)channel_level;
        }
        ++string_idx;
    } while ((sint32)string_idx < (sint32)state->count);
}

void front_free_string_fade(FRONT_LINK *pane)
{
    FRONT_FADE_STATE *state;
    FUNCTION_MARKER(0x8009C968, "FRONT.OVL");
    state = pane->private_state;
    if (state)
    {
        free(state->colors);
        free(state->saved);
        free(pane->private_state);
    }
    pane->private_state = (void *)0;
}

void front_store_scr_action(sint32 scr, sint32 action)
{
    uint32 action_offset;
    FUNCTION_MARKER(0x8008D4E8, "FRONT.OVL");
    action_offset = (sint32)((uint32)scr << 16) >> 15;
    front_menu.scr_action[action_offset / 2] = (uint16)action;
}

void front_scr_slide_idle(void)
{
    FUNCTION_MARKER(0x8009BDC0, "FRONT.OVL");
    /* Original function only returns */
}
