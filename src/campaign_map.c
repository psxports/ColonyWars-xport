#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static const char front_map_label_storage[9][45] = {
    "Gallonigher System",
    "Diomedes System",
    "Draco System",
    "Alpha System",
    "Sol System",
    "There are so many ways a war can turn;",
    "just one mission can make a difference.",
    "Please select the act from which you wish to",
    "resume the struggle .",
};
static const char *const front_map_label_text[9] = {
    front_map_label_storage[0],
    front_map_label_storage[1],
    front_map_label_storage[2],
    front_map_label_storage[3],
    front_map_label_storage[4],
    front_map_label_storage[5],
    front_map_label_storage[6],
    front_map_label_storage[7],
    front_map_label_storage[8],
};

static void front_parse_campaign_filename(const char *mission_path)
{
    char filename[24];
    char *separator;
    char *mission_digits;
    sint32 chapter_number;
    FUNCTION_MARKER(0x8009A354, "FRONT.OVL");
    strcpy(filename, mission_path);
    campaign_progress.next.chapter = (uint16)0;
    campaign_progress.cur.chapter = (uint16)0;
    campaign_progress.next.mission = (uint16)0;
    campaign_progress.cur.mission = (uint16)0;
    separator = strchr(filename, '_');
    if (separator)
    {
        *separator = 0;
        chapter_number = atoi(filename);
        mission_digits = separator + 1;
        campaign_progress.next.chapter = (uint16)chapter_number;
        campaign_progress.cur.chapter = (uint16)chapter_number;
        separator = strchr(mission_digits, '.');
        if (separator)
        {
            *separator = 0;
            sint32 mission_number = atoi(mission_digits);
            campaign_progress.next.mission = (uint16)mission_number;
            campaign_progress.cur.mission = (uint16)mission_number;
        }
    }
    if (campaign_progress.cur.chapter >= 19)
    {
        campaign_progress.next.chapter = (uint16)0;
        campaign_progress.cur.chapter = (uint16)0;
    }
    if (campaign_progress.cur.mission >= 7)
    {
        campaign_progress.next.mission = (uint16)0;
        campaign_progress.cur.mission = (uint16)0;
    }
}

uint32 front_update_campaign_access_flags(void)
{
    uint32 chapter3_flags;
    FUNCTION_MARKER(0x800AE208, "FRONT.OVL");
    chapter3_flags = campaign_progress.mission_flags[3][1];
    front_celestial_catalog.accessible[0] = (uint8)1;
    front_celestial_catalog.accessible[1] = (uint8)(chapter3_flags != 0 || (sint16)campaign_progress.cur.chapter == 3);
    front_celestial_catalog.accessible[2] = (uint8)(campaign_progress.mission_flags[9][1] != 0 || (sint16)campaign_progress.cur.chapter == 9);
    front_celestial_catalog.accessible[3] = (uint8)(campaign_progress.mission_flags[5][1] != 0 || (sint16)campaign_progress.cur.chapter == 5);
    front_celestial_catalog.accessible[4] = (uint8)(campaign_progress.mission_flags[13][1] != 0 || (sint16)campaign_progress.cur.chapter == 13);
    return 1;
}

static void front_link_campaign_node(FRONT_MAP_NODE *node)
{
    uint32 level, node_id, next_id0, next_id1;
    FRONT_MAP_NODE *candidate, *neighbors[2];
    uint32 branch_idx, parent_count, parent_idx;
    FRONT_MAP_NODE *neighbor;
    FUNCTION_MARKER(0x800B4C98, "FRONT.OVL");
    if (node == NULL)
        return;
    if (node->visits == 0)
        return;
    level = node->level;
    node->visits += 1;
    node_id = node->kind;
    if ((sint32)front_campaign_map.maximum_level < (sint32)level)
        front_campaign_map.maximum_level = level;
    next_id0 = front_map_data[node_id].next[0];
    if (next_id0 >= 90)
        next_id0 -= 70;
    next_id1 = front_map_data[node_id].next[1];
    if (next_id1 >= 90)
        next_id1 -= 70;
    neighbors[0] = NULL;
    if (next_id0 - 1 < 99)
    {
        candidate = &front_map_nodes[next_id0];
        if (candidate->visits != 0)
            neighbors[0] = candidate;
        else if (node_id == 18 && front_map_nodes[26].visits != 0)
            neighbors[0] = &front_map_nodes[26];
    }
    neighbors[1] = NULL;
    if (next_id1 - 1 < 99)
    {
        candidate = &front_map_nodes[next_id1];
        if (candidate->visits != 0)
            neighbors[1] = candidate;
    }
    for (branch_idx = 0; branch_idx < 2; ++branch_idx)
    {
        neighbor = neighbors[branch_idx];
        node->child[branch_idx == 0 ? 1 : 0] = neighbor;
        if (neighbor != NULL)
        {
            parent_count = neighbor->parent_count;
            for (parent_idx = 0; parent_idx < parent_count; ++parent_idx)
            {
                if (neighbor->parents[parent_idx] == node)
                    break;
            }
            if (parent_idx == parent_count)
            {
                neighbor->parents[parent_count] = node;
                neighbor->parent_count = parent_count + 1;
            }
            level = node->level + 1;
            if ((sint32)neighbor->level < (sint32)level)
                neighbor->level = level;
        }
    }
    front_link_campaign_node(neighbors[0]);
    front_link_campaign_node(neighbors[1]);
}

void front_request_complete_campaign_map(void)
{
    FUNCTION_MARKER(0x800B4EDC, "FRONT.OVL");
    front_campaign_map.complete_requested = (uint8)1;
    front_init_campaign_map();
}

void front_init_campaign_map(void)
{
    uint32 mission_count, node_idx, unlocked, neighbor_id, node_y, level, sel_node;
    FRONT_MAP_NODE *node;
    sint32 level_count, level_spacing;
    FUNCTION_MARKER(0x800B4F08, "FRONT.OVL");
    front_configure_layer(1, 3, 0xA8);
    front_campaign_map.pending_movie = 0;
    front_campaign_map.repeat_interval = (uint8)8;
    front_campaign_map.initial_repeat = (uint8)30;
    front_campaign_map.repeat_ticks = (uint8)30;
    front_map_labels = front_map_label_text;
    if (campaign_progress.unlock_flags[6] == 1 || front_campaign_map.complete_requested == 1)
    {
        front_campaign_map.all_visible = 1;
        front_campaign_map.selectable = 1;
    }
    else
    {
        front_campaign_map.all_visible = 0;
        front_campaign_map.selectable = 0;
    }
    front_campaign_map.sel_node = 1;
    front_campaign_map.maximum_level = 1;
    front_map_nodes[1].visits = 1;
    front_map_nodes[1].kind = 1;
    front_map_nodes[1].child[0] = NULL;
    front_map_nodes[1].child[1] = NULL;
    front_map_nodes[1].parents[0] = NULL;
    front_map_nodes[1].parents[1] = NULL;
    front_map_nodes[1].parents[2] = NULL;
    front_map_nodes[1].parents[3] = NULL;
    front_map_nodes[1].parent_count = 0;
    front_map_nodes[1].level = 0;
    front_map_node_pos[1].x = 0xFFFF;
    front_map_node_pos[1].y = 0xFFFF;
    for (node_idx = 2; node_idx < 27; ++node_idx)
    {
        unlocked = 0;
        if (node_idx < 19)
        {
            if (campaign_progress.chapter_flags[node_idx] != 0 || front_campaign_map.all_visible == 1)
                unlocked = 1;
        }
        else if (node_idx >= 21)
        {
            if (campaign_progress.unlock_flags[node_idx - 20] == 1 || front_campaign_map.all_visible == 1)
            {
                unlocked = 1;
                front_map_nodes[node_idx].visits = unlocked;
                front_campaign_map.selectable = 1;
            }
        }
        if (!(node_idx >= 21 && unlocked == 1))
            front_map_nodes[node_idx].visits = unlocked;
        node = &front_map_nodes[node_idx];
        node->kind = node_idx;
        node->child[0] = NULL;
        node->child[1] = NULL;
        node->parents[0] = NULL;
        node->parents[1] = NULL;
        node->parents[2] = NULL;
        node->parents[3] = NULL;
        node->parent_count = 0;
        node->level = 0;
        front_map_node_pos[node_idx].x = (uint16)0xFFFF;
        front_map_node_pos[node_idx].y = (uint16)0xFFFF;
    }
    front_link_campaign_node(&front_map_nodes[1]);
    level_count = front_campaign_map.maximum_level;
    if (level_count == 0)
        abort();
    level_spacing = 450 / level_count;
    if (level_spacing >= 151)
        level_spacing = 150;
    for (node_idx = 0; node_idx < 27; ++node_idx)
    {
        node = &front_map_nodes[node_idx];
        if ((sint32)node->visits >= 2)
        {
            node_y = front_map_data[node_idx].ordinate + 246;
            front_map_node_pos[node_idx].y = (uint16)node_y;
            level = node->level;
            front_map_node_pos[node_idx].x = (uint16)(level * level_spacing + 36);
            if (node_idx < 20)
            {
                if (node->child[1] == 0)
                {
                    neighbor_id = front_map_data[node_idx].next[0];
                    if (neighbor_id >= 91)
                        neighbor_id -= 70;
                    node_y = front_map_data[neighbor_id].ordinate + 246;
                    front_map_node_pos[neighbor_id].y = (uint16)node_y;
                    level = node->level + 1;
                    front_map_node_pos[neighbor_id].x = (uint16)(level * level_spacing + 36);
                }
                if (node->child[0] == 0)
                {
                    neighbor_id = front_map_data[node_idx].next[1];
                    if (neighbor_id >= 90)
                        neighbor_id -= 70;
                    node_y = front_map_data[neighbor_id].missing_child0_y_offset + 246;
                    front_map_node_pos[neighbor_id].y = (uint16)node_y;
                    level = front_map_nodes[neighbor_id].level + 1;
                    front_map_node_pos[neighbor_id].x = (uint16)(level * level_spacing + 36);
                }
            }
        }
    }
    front_menu.action_state[1] = (uint8)2;
    front_menu.action_state[2] = (uint8)2;
    front_menu.action_state[3] = (uint8)2;
    front_menu.action_state[4] = (uint8)2;
    front_menu.action_state[5] = (uint8)2;
    front_menu.action_state[6] = (uint8)2;
    if (front_campaign_map.all_visible == 1)
    {
        uint32 mission_idx = 0;
        mission_count = front_map_data[front_campaign_map.sel_node].mission_count;
        while ((sint32)mission_idx < (sint32)mission_count)
        {
            front_menu.action_state[1 + mission_idx] = (uint8)0;
            mission_count = front_map_data[front_campaign_map.sel_node].mission_count;
            ++mission_idx;
        }
        for (mission_idx = 0; mission_idx < 6; ++mission_idx)
        {
            strcpy(front_menu.strings[2 + mission_idx], front_menu.strings[9 + mission_idx]);
        }
    }
    else if (front_campaign_map.selectable == 1)
    {
        strcpy(front_menu.strings[2], front_menu.strings[8]);
        front_menu.action_state[1] = (uint8)0;
    }
    sel_node = front_campaign_map.sel_node;
    strcpy(front_menu.strings[1], front_menu.strings[(sint32)sel_node >= 21 ? 16 : 15]);
}

void front_draw_campaign_map(void)
{
    uint32 buttons, visits, sel_node, prev_node, node_idx, mission_count;
    uint32 base_color, link_color, color, neighbor_id, highlight, edge_style;
    FRONT_MAP_NODE *node, *child;
    const char *sel_mission_title;
    uint32 menu_action;
    const char *const *help;
    const char *help_text;
    sint32 step_dir;
    sint16 edge_xy[4];
    FUNCTION_MARKER(0x800B55F0, "FRONT.OVL");
    buttons = frame_buttons.pressed;
    if (buttons == 0)
    {
        uint32 repeat_ticks = front_campaign_map.repeat_ticks - 1;
        front_campaign_map.repeat_ticks = (uint8)repeat_ticks;
        if ((uint8)repeat_ticks == 0)
        {
            buttons = frame_buttons.held;
            front_campaign_map.repeat_ticks = front_campaign_map.repeat_interval;
        }
    }
    else
    {
        front_campaign_map.repeat_ticks = front_campaign_map.initial_repeat;
    }
    step_dir = 0;
    if (front_campaign_map.selectable == 1)
    {
        if ((buttons & 0x8000) != 0)
            step_dir = -1;
        else if ((buttons & 0x2000) != 0)
            step_dir = 1;
    }
    if (step_dir != 0)
    {
        sound_play_sample_pitch(10, 128);
        sound_play_sample_pitch(10, 128);
        prev_node = front_campaign_map.sel_node;
        do
        {
            sel_node = front_campaign_map.sel_node + step_dir;
            front_campaign_map.sel_node = sel_node;
            if (step_dir < 0)
            {
                if ((sint32)sel_node <= 0)
                    front_campaign_map.sel_node = 26;
            }
            else if ((sint32)sel_node >= 27)
            {
                front_campaign_map.sel_node = 1;
            }
            sel_node = front_campaign_map.sel_node;
            visits = front_map_nodes[sel_node].visits;
        } while ((sint32)visits < 2 && sel_node != prev_node);
        if (front_campaign_map.all_visible == 1)
        {
            sel_node = front_campaign_map.sel_node;
            front_menu.action_state[1] = (uint8)2;
            front_menu.action_state[2] = (uint8)2;
            front_menu.action_state[3] = (uint8)2;
            front_menu.action_state[4] = (uint8)2;
            front_menu.action_state[5] = (uint8)2;
            front_menu.action_state[6] = (uint8)2;
            mission_count = front_map_data[sel_node].mission_count;
            uint32 mission_idx = 0;
            while ((sint32)mission_idx < (sint32)mission_count)
            {
                front_menu.action_state[1 + mission_idx] = (uint8)0;
                mission_count = front_map_data[front_campaign_map.sel_node].mission_count;
                ++mission_idx;
            }
        }
        else if (front_campaign_map.selectable == 1)
        {
            front_menu.action_state[1] = (uint8)(front_map_data[front_campaign_map.sel_node].mission_count != 0 ? 0 : 2);
        }
        sel_node = front_campaign_map.sel_node;
        strcpy(front_menu.strings[1], front_menu.strings[(sint32)sel_node >= 21 ? 16 : 15]);
    }
    if (front_campaign_map.selectable == 1)
    {
        base_color = 0x404040;
        link_color = 0x404040;
    }
    else
    {
        base_color = 0x808080;
        link_color = 0xF0F0F0;
    }
    front_font.bank = 83;
    for (node_idx = 1; node_idx < 27; ++node_idx)
    {
        front_font.bank = front_map_banks[node_idx];
        node = &front_map_nodes[node_idx];
        if ((sint32)node->visits < 2)
            continue;
        color = base_color;
        if (front_campaign_map.selectable == 1 && node_idx == front_campaign_map.sel_node)
            color = 0x808080;
        front_draw_text_with_blend("A", (uint32)(sint16)front_map_node_pos[node_idx].x - 12, (uint32)(sint16)front_map_node_pos[node_idx].y - 12, color, 0);
        edge_xy[0] = (sint16)front_map_node_pos[node_idx].x;
        edge_xy[1] = (sint16)front_map_node_pos[node_idx].y;
        highlight = 0;
        if (node_idx != 25 || front_map_nodes[25].child[1] != 0)
        {
            if (node_idx == 25 && campaign_progress.unlock_flags[6] == 1)
                highlight = 1;
            else if (node->child[1] != 0 && ((node_idx == 25 ? campaign_progress.mission_flags[0][1] : campaign_progress.chapter_flags[node_idx]) & 2u) != 0)
                highlight = 1;
        }
        edge_style = 0;
        color = link_color;
        if (highlight != 0)
        {
            edge_style = 1;
            color = 0xF0F0F0;
        }
        else if (front_campaign_map.all_visible == 1 && node->child[1] != 0)
        {
            edge_style = 1;
        }
        else if (node_idx < 20)
        {
            edge_style = 2;
        }
        if (edge_style == 1)
        {
            edge_xy[2] = (sint16)front_map_node_pos[node->child[1]->kind].x;
            edge_xy[3] = (sint16)front_map_node_pos[node->child[1]->kind].y;
            front_draw_embossed_line(edge_xy, color, 1);
        }
        else if (edge_style == 2)
        {
            neighbor_id = front_map_data[node_idx].next[0];
            if (neighbor_id >= 90)
                neighbor_id -= 70;
            edge_xy[2] = (sint16)front_map_node_pos[neighbor_id].x;
            edge_xy[3] = (sint16)front_map_node_pos[neighbor_id].y;
            front_draw_gradient_embossed_line(edge_xy, link_color, 0, 1);
        }
        edge_style = 0;
        color = link_color;
        child = node->child[0];
        if (child != NULL && (campaign_progress.chapter_flags[node_idx] & 1u) != 0)
        {
            edge_style = 1;
            color = 0xF0F0F0;
        }
        else if (front_campaign_map.all_visible == 1 && node->child[0] != 0)
        {
            edge_style = 1;
        }
        else if (node_idx != 1 && node_idx < 20)
        {
            edge_style = 2;
        }
        if (edge_style == 1)
        {
            edge_xy[2] = (sint16)front_map_node_pos[node->child[0]->kind].x;
            edge_xy[3] = (sint16)front_map_node_pos[node->child[0]->kind].y;
            front_draw_embossed_line(edge_xy, color, 1);
        }
        else if (edge_style == 2)
        {
            neighbor_id = front_map_data[node_idx].next[1];
            if (neighbor_id >= 90)
                neighbor_id -= 70;
            edge_xy[2] = (sint16)front_map_node_pos[neighbor_id].x;
            if (edge_xy[2] < edge_xy[0])
                edge_xy[2] = (sint16)(edge_xy[0] + 24u);
            edge_xy[3] = (sint16)(front_map_data[neighbor_id].ordinate + 246);
            front_draw_gradient_embossed_line(edge_xy, link_color, 0, 1);
        }
    }
    sel_node = front_campaign_map.sel_node;
    front_font.bank = 253;
    front_draw_colored_text(front_chapter_caption(sel_node), 46, 64, 0x808080);
    menu_action = (uint32)(sint16)front_flow.sel_action;
    if ((sint32)menu_action >= 32 && front_campaign_map.all_visible == 1)
    {
        sel_node = front_campaign_map.sel_node;
        sel_mission_title = briefing_mission(sel_node, menu_action - 31)->title;
        front_draw_colored_text(sel_mission_title, 46, 90, 0x808080);
    }
    else if (front_campaign_map.selectable == 1 && front_campaign_map.all_visible == 0)
    {
        help = front_map_labels;
        front_draw_colored_text(help[5], 46, 90, 0x808080);
        help = front_map_labels;
        front_draw_colored_text(help[6], 46, 110, 0x808080);
        help = front_map_labels;
        front_font.bank = 83;
        front_draw_colored_text(help[7], 46, 140, 0x808080);
        help = front_map_labels;
        front_draw_colored_text(help[8], 46, 155, 0x808080);
        front_font.bank = 253;
    }
    if ((sint32)front_campaign_map.sel_node < 20)
    {
        help = front_map_labels;
        help_text = help[front_map_banks[front_campaign_map.sel_node] - 465];
        front_draw_colored_text(help_text, 46, 390, 0x808080);
    }
}

void front_select_campaign_mission(void)
{
    uint32 chapter, mission, movie_chapter, mission_id;
    char mission_file[24];
    FUNCTION_MARKER(0x800B62E0, "FRONT.OVL");
    chapter = front_campaign_map.sel_node;
    mission = front_flow.sel_action - 31;
    campaign_progress.next.chapter = (uint16)chapter;
    campaign_progress.checkpoint.chapter = (uint16)chapter;
    campaign_progress.cur.chapter = (uint16)chapter;
    campaign_progress.next.mission = (uint16)mission;
    campaign_progress.checkpoint.mission = (uint16)mission;
    campaign_progress.cur.mission = (uint16)mission;
    sprintf(mission_file, "%d_%d.CW", (sint32)(sint16)chapter, (sint32)(sint16)mission);
    memcpy(campaign_progress.filename, mission_file, strlen(mission_file) + 1u);
    if (res_exists(mission_file) == 0)
    {
        campaign_progress.next.chapter = (uint16)1;
        campaign_progress.checkpoint.chapter = (uint16)1;
        campaign_progress.cur.chapter = (uint16)1;
        campaign_progress.next.mission = (uint16)1;
        campaign_progress.checkpoint.mission = (uint16)1;
        campaign_progress.cur.mission = (uint16)1;
        sprintf(mission_file, "%d_%d.CW", 1, 1);
        memcpy(campaign_progress.filename, mission_file, strlen(mission_file) + 1u);
    }
    chapter = front_campaign_map.sel_node;
    movie_chapter = front_campaign_map.pending_movie;
    front_flow.campaign_ended = 0;
    front_flow.chapter_movie_done = (chapter == movie_chapter ? 1 : 0);
    mission_id = campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16;
    front_campaign_map.pending_movie = 0;
    if (mission_id == 0x10001)
        campaign_reset();
}

void front_finish_campaign_map(void)
{
    sint32 movie_number;
    FUNCTION_MARKER(0x800B643C, "FRONT.OVL");
    movie_number = front_campaign_map.pending_movie;
    if (movie_number > 0)
    {
        front_play_numbered_movie(movie_number);
        front_campaign_map.pending_movie = 0;
    }
    else
    {
        front_campaign_map.complete_requested = (uint8)0;
    }
}

void front_play_sel_campaign_movie(void)
{
    sint32 movie_number;
    FUNCTION_MARKER(0x800B648C, "FRONT.OVL");
    movie_number = front_campaign_map.pending_movie;
    if (movie_number > 0)
        front_play_numbered_movie(movie_number);
    front_campaign_map.pending_movie = 0;
}

uint32 front_save_campaign_selection(void)
{
    uint32 sel_node;
    FUNCTION_MARKER(0x800B64D0, "FRONT.OVL");
    sel_node = front_campaign_map.sel_node;
    front_campaign_map.pending_movie = sel_node;
    return sel_node;
}

void front_select_initial_campaign_file(void)
{
    const char *files[80];
    const char *candidate_file;
    uint32 file_idx;
    sint32 file_count;
    FUNCTION_MARKER(0x8008F1F4, "FRONT.OVL");
    if (campaign_progress.filename[0] != 0)
        return;
    if (res_exists("1_1.CW") == 1)
    {
        strcpy(campaign_progress.filename, "1_1.CW");
        campaign_progress.next.chapter = (uint16)1;
        campaign_progress.cur.chapter = (uint16)1;
        campaign_progress.next.mission = (uint16)1;
        campaign_progress.cur.mission = (uint16)1;
        return;
    }
    if (res_exists("SPACE.CW") == 1)
    {
        strcpy(campaign_progress.filename, "SPACE.CW");
        campaign_progress.next.chapter = (uint16)0;
        campaign_progress.cur.chapter = (uint16)0;
        campaign_progress.next.mission = (uint16)0;
        campaign_progress.cur.mission = (uint16)0;
        return;
    }
    file_count = res_list_files("CW", files, 80);
    file_idx = 0;
    for (;;)
    {
        candidate_file = files[file_idx];
        if (res_exists(candidate_file) == 1)
            break;
        if ((sint32)file_idx >= file_count)
            return;
        if ((sint32)file_idx >= 80)
            break;
        ++file_idx;
    }
    if ((sint32)file_idx >= file_count || (sint32)file_idx >= 80)
        return;
    strcpy(campaign_progress.filename, files[file_idx]);
    front_parse_campaign_filename(campaign_progress.filename);
}
