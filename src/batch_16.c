#include "game_functions.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

uint32 front_request_complete_campaign_map(void)
{
    FUNCTION_MARKER(0x800B4EDC, "FRONT.OVL");
    front_campaign_map.complete_requested = (uint8)(1u);
    return front_initialize_campaign_map();
}

uint32 front_initialize_campaign_map(void)
{
    uint32 value, index, active, destination, source, length, table, neighbor, ordinate, level, selected;
    FRONT_MAP_NODE *record;
    sint32 divisor, spacing;
    FUNCTION_MARKER(0x800B4F08, "FRONT.OVL");
    front_configure_layer(1u, 3u, 0xA8u);
    front_campaign_map.pending_movie = (uint32)(0u);
    front_campaign_map.repeat_interval = (uint8)(8u);
    front_campaign_map.initial_repeat = (uint8)(30u);
    front_campaign_map.repeat_ticks = (uint8)(30u);
    front_map_labels = front_map_label_text;
    if (campaign_progress.unlock_flags[6] == 1u || front_campaign_map.complete_requested == 1u) {
        front_campaign_map.all_visible = (uint32)(1u);
        front_campaign_map.selectable = (uint32)(1u);
    } else {
        front_campaign_map.all_visible = (uint32)(0u);
        front_campaign_map.selectable = (uint32)(0u);
    }
    front_campaign_map.selected = (uint32)(1u);
    front_campaign_map.maximum_level = (uint32)(1u);
    front_map_nodes[1].visits = 1u;
    front_map_nodes[1].kind = 1u;
    front_map_nodes[1].child[0] = NULL;
    front_map_nodes[1].child[1] = NULL;
    front_map_nodes[1].parents[0] = NULL;
    front_map_nodes[1].parents[1] = NULL;
    front_map_nodes[1].parents[2] = NULL;
    front_map_nodes[1].parents[3] = NULL;
    front_map_nodes[1].parent_count = 0u;
    front_map_nodes[1].level = 0u;
    front_map_positions[1].x = 0xFFFFu;
    front_map_positions[1].y = 0xFFFFu;
    for (index = 2u; index < 27u; ++index) {
        active = 0u;
        if (index < 19u) {
            if (campaign_progress.chapter_flags[index] != 0u || front_campaign_map.all_visible == 1u)
                active = 1u;
        } else if (index >= 21u) {
            if (campaign_progress.unlock_flags[index - 20u] == 1u || front_campaign_map.all_visible == 1u) {
                active = 1u;
                front_map_nodes[index].visits = active;
                front_campaign_map.selectable = (uint32)(1u);
            }
        }
        if (!(index >= 21u && active == 1u))
            front_map_nodes[index].visits = active;
        record = &front_map_nodes[index];
        record->kind = (uint32)(index);
        record->child[0] = NULL;
        record->child[1] = NULL;
        record->parents[0] = NULL;
        record->parents[1] = NULL;
        record->parents[2] = NULL;
        record->parents[3] = NULL;
        record->parent_count = (uint32)(0u);
        record->level = (uint32)(0u);
        front_map_positions[index].x = (uint16)(0xFFFFu);
        front_map_positions[index].y = (uint16)(0xFFFFu);
    }
    front_link_campaign_node(&front_map_nodes[1]);
    divisor = (sint32)front_campaign_map.maximum_level;
    if (divisor == 0)
        abort();
    spacing = 450 / divisor;
    if (spacing >= 151)
        spacing = 150;
    for (index = 0u; index < 27u; ++index) {
        record = &front_map_nodes[index];
        if ((sint32)record->visits >= 2) {
            ordinate = front_map_data[index].ordinate + 246u;
            front_map_positions[index].y = (uint16)(ordinate);
            level = record->level;
            front_map_positions[index].x = (uint16)(level * (uint32)spacing + 36u);
            if (index < 20u) {
                if (record->child[1] == 0u) {
                    neighbor = front_map_data[index].next[0];
                    if (neighbor >= 91u)
                        neighbor -= 70u;
                    ordinate = front_map_data[neighbor].ordinate + 246u;
                    front_map_positions[neighbor].y = (uint16)(ordinate);
                    level = record->level + 1u;
                    front_map_positions[neighbor].x = (uint16)(level * (uint32)spacing + 36u);
                }
                if (record->child[0] == 0u) {
                    neighbor = front_map_data[index].next[1];
                    if (neighbor >= 90u)
                        neighbor -= 70u;
                    ordinate = front_map_data[neighbor].missing_second_ordinate + 246u;
                    front_map_positions[neighbor].y = (uint16)(ordinate);
                    level = front_map_nodes[neighbor].level + 1u;
                    front_map_positions[neighbor].x = (uint16)(level * (uint32)spacing + 36u);
                }
            }
        }
    }
    front_menu.action_state[1] = (uint8)(2u);
    front_menu.action_state[2] = (uint8)(2u);
    front_menu.action_state[3] = (uint8)(2u);
    front_menu.action_state[4] = (uint8)(2u);
    front_menu.action_state[5] = (uint8)(2u);
    front_menu.action_state[6] = (uint8)(2u);
    if (front_campaign_map.all_visible == 1u) {
        index = 0u;
        selected = front_campaign_map.selected;
        value = front_map_data[selected].mission_count;
        while ((sint32)index < (sint32)value) {
            front_menu.action_state[1 + index] = (uint8)(0u);
            selected = front_campaign_map.selected;
            value = front_map_data[selected].mission_count;
            ++index;
        }
        for (index = 0u; index < 6u; ++index) {
            table = r_u32(0x800FB0F4u);
            destination = r_u32(table + 8u + index * 4u);
            source = r_u32(table + 36u + index * 4u);
            length = 0u;
            while (r_u8(source + length) != 0u)
                ++length;
            strcpy((char *)psx_addr(destination, (size_t)length + 1u), (const char *)psx_addr(source, (size_t)length + 1u));
        }
    } else if (front_campaign_map.selectable == 1u) {
        table = r_u32(0x800FB0F4u);
        destination = r_u32(table + 8u);
        source = r_u32(table + 32u);
        length = 0u;
        while (r_u8(source + length) != 0u)
            ++length;
        strcpy((char *)psx_addr(destination, (size_t)length + 1u), (const char *)psx_addr(source, (size_t)length + 1u));
        front_menu.action_state[1] = (uint8)(0u);
    }
    selected = front_campaign_map.selected;
    table = r_u32(0x800FB0F4u);
    destination = r_u32(table + 4u);
    source = r_u32(table + ((sint32)selected >= 21 ? 64u : 60u));
    length = 0u;
    while (r_u8(source + length) != 0u)
        ++length;
    strcpy((char *)psx_addr(destination, (size_t)length + 1u), (const char *)psx_addr(source, (size_t)length + 1u));
    return destination;
}

void front_draw_campaign_map(void)
{
    uint32 input, value, selected, previous, index, table, destination, source, length, count;
    uint32 normal_color, link_color, color, neighbor, type, bright, draw;
    FRONT_MAP_NODE *record, *linked;
    uint32 text, bank, menu;
    const char *const *help;
    const char *help_text;
    sint32 direction;
    sint16 points[4];
    FUNCTION_MARKER(0x800B55F0, "FRONT.OVL");
    input = frame_buttons.pressed;
    if (input == 0u) {
        value = front_campaign_map.repeat_ticks - 1u;
        front_campaign_map.repeat_ticks = (uint8)(value);
        if ((uint8)value == 0u) {
            value = front_campaign_map.repeat_interval;
            input = frame_buttons.held;
            front_campaign_map.repeat_ticks = (uint8)(value);
        }
    } else {
        value = front_campaign_map.initial_repeat;
        front_campaign_map.repeat_ticks = (uint8)(value);
    }
    direction = 0;
    if (front_campaign_map.selectable == 1u) {
        if ((input & 0x8000u) != 0u)
            direction = -1;
        else if ((input & 0x2000u) != 0u)
            direction = 1;
    }
    if (direction != 0) {
        sound_play_sample_pitch(10u, 128u);
        sound_play_sample_pitch(10u, 128u);
        previous = front_campaign_map.selected;
        do {
            selected = front_campaign_map.selected + (uint32)direction;
            front_campaign_map.selected = (uint32)(selected);
            if (direction < 0) {
                if ((sint32)selected <= 0)
                    front_campaign_map.selected = (uint32)(26u);
            } else if ((sint32)selected >= 27) {
                front_campaign_map.selected = (uint32)(1u);
            }
            selected = front_campaign_map.selected;
            value = front_map_nodes[selected].visits;
        } while ((sint32)value < 2 && selected != previous);
        if (front_campaign_map.all_visible == 1u) {
            selected = front_campaign_map.selected;
            front_menu.action_state[1] = (uint8)(2u);
            front_menu.action_state[2] = (uint8)(2u);
            front_menu.action_state[3] = (uint8)(2u);
            front_menu.action_state[4] = (uint8)(2u);
            front_menu.action_state[5] = (uint8)(2u);
            front_menu.action_state[6] = (uint8)(2u);
            count = front_map_data[selected].mission_count;
            index = 0u;
            while ((sint32)index < (sint32)count) {
                front_menu.action_state[1 + index] = (uint8)(0u);
                selected = front_campaign_map.selected;
                count = front_map_data[selected].mission_count;
                ++index;
            }
        } else if (front_campaign_map.selectable == 1u) {
            selected = front_campaign_map.selected;
            value = front_map_data[selected].mission_count;
            front_menu.action_state[1] = (uint8)(value != 0u ? 0u : 2u);
        }
        selected = front_campaign_map.selected;
        table = r_u32(0x800FB0F4u);
        destination = r_u32(table + 4u);
        source = r_u32(table + ((sint32)selected >= 21 ? 64u : 60u));
        length = 0u;
        while (r_u8(source + length) != 0u)
            ++length;
        strcpy((char *)psx_addr(destination, (size_t)length + 1u), (const char *)psx_addr(source, (size_t)length + 1u));
    }
    if (front_campaign_map.selectable == 1u) {
        normal_color = 0x404040u;
        link_color = 0x404040u;
    } else {
        normal_color = 0x808080u;
        link_color = 0xF0F0F0u;
    }
    front_font.bank = 83u;
    for (index = 1u; index < 27u; ++index) {
        bank = front_map_banks[index];
        front_font.bank = bank;
        record = &front_map_nodes[index];
        if ((sint32)record->visits < 2)
            continue;
        color = normal_color;
        if (front_campaign_map.selectable == 1u && index == front_campaign_map.selected)
            color = 0x808080u;
        front_draw_text_native("A", (uint32)(sint16)front_map_positions[index].x - 12u, (uint32)(sint16)front_map_positions[index].y - 12u, color, 0);
        points[0] = (sint16)front_map_positions[index].x;
        points[1] = (sint16)front_map_positions[index].y;
        bright = 0u;
        if (index != 25u || front_map_nodes[25].child[1] != 0u) {
            if (index == 25u && campaign_progress.unlock_flags[6] == 1u)
                bright = 1u;
            else if (record->child[1] != 0u && ((index == 25u ? campaign_progress.mission_flags[0][1] : campaign_progress.chapter_flags[index]) & 2u) != 0u)
                bright = 1u;
        }
        draw = 0u;
        color = link_color;
        if (bright != 0u) {
            draw = 1u;
            color = 0xF0F0F0u;
        } else if (front_campaign_map.all_visible == 1u && record->child[1] != 0u) {
            draw = 1u;
        } else if (index < 20u) {
            draw = 2u;
        }
        if (draw == 1u) {
            linked = record->child[1];
            type = linked->kind;
            points[2] = (sint16)front_map_positions[type].x;
            linked = record->child[1];
            type = linked->kind;
            points[3] = (sint16)front_map_positions[type].y;
            front_draw_embossed_line(points, color, 1u);
        } else if (draw == 2u) {
            neighbor = front_map_data[index].next[0];
            if (neighbor >= 90u)
                neighbor -= 70u;
            points[2] = (sint16)front_map_positions[neighbor].x;
            points[3] = (sint16)front_map_positions[neighbor].y;
            front_draw_gradient_embossed_line(points, link_color, 0u, 1u);
        }
        draw = 0u;
        color = link_color;
        linked = record->child[0];
        if (linked != NULL && (campaign_progress.chapter_flags[index] & 1u) != 0u) {
            draw = 1u;
            color = 0xF0F0F0u;
        } else if (front_campaign_map.all_visible == 1u && record->child[0] != 0u) {
            draw = 1u;
        } else if (index != 1u && index < 20u) {
            draw = 2u;
        }
        if (draw == 1u) {
            linked = record->child[0];
            type = linked->kind;
            points[2] = (sint16)front_map_positions[type].x;
            linked = record->child[0];
            type = linked->kind;
            points[3] = (sint16)front_map_positions[type].y;
            front_draw_embossed_line(points, color, 1u);
        } else if (draw == 2u) {
            neighbor = front_map_data[index].next[1];
            if (neighbor >= 90u)
                neighbor -= 70u;
            points[2] = (sint16)front_map_positions[neighbor].x;
            if (points[2] < points[0])
                points[2] = (sint16)((uint32)(sint32)points[0] + 24u);
            points[3] = (sint16)(front_map_data[neighbor].ordinate + 246u);
            front_draw_gradient_embossed_line(points, link_color, 0u, 1u);
        }
    }
    selected = front_campaign_map.selected;
    front_font.bank = 253u;
    front_draw_colored_text(r_u32(0x800F2468u + (selected << 2)), 46u, 64u, 0x808080u);
    menu = (uint32)(sint16)front_flow.selected_action;
    if ((sint32)menu >= 32 && front_campaign_map.all_visible == 1u) {
        selected = front_campaign_map.selected;
        text = r_u32(0x800F24BCu + selected * 24u + (menu << 2) - 128u);
        front_draw_colored_text(text, 46u, 90u, 0x808080u);
    } else if (front_campaign_map.selectable == 1u && front_campaign_map.all_visible == 0u) {
        help = front_map_labels;
        front_draw_colored_text_native(help[5], 46u, 90u, 0x808080u);
        help = front_map_labels;
        front_draw_colored_text_native(help[6], 46u, 110u, 0x808080u);
        help = front_map_labels;
        front_font.bank = 83u;
        front_draw_colored_text_native(help[7], 46u, 140u, 0x808080u);
        help = front_map_labels;
        front_draw_colored_text_native(help[8], 46u, 155u, 0x808080u);
        front_font.bank = 253u;
    }
    selected = front_campaign_map.selected;
    if ((sint32)selected < 20) {
        selected = front_campaign_map.selected;
        bank = front_map_banks[selected];
        help = front_map_labels;
        help_text = help[bank - 465u];
        front_draw_colored_text_native(help_text, 46u, 390u, 0x808080u);
    }
}

void front_select_campaign_mission(void)
{
    uint32 selected, mission, saved, state;
    char name[24];
    FUNCTION_MARKER(0x800B62E0, "FRONT.OVL");
    selected = front_campaign_map.selected;
    mission = front_flow.selected_action - 31u;
    campaign_progress.next.chapter = (uint16)(selected);
    campaign_progress.checkpoint.chapter = (uint16)(selected);
    campaign_progress.current.chapter = (uint16)(selected);
    campaign_progress.next.mission = (uint16)(mission);
    campaign_progress.checkpoint.mission = (uint16)(mission);
    campaign_progress.current.mission = (uint16)(mission);
    sprintf(name, "%d_%d.CW", (sint32)(sint16)selected, (sint32)(sint16)mission);
    memcpy(campaign_progress.filename, name, strlen(name) + 1u);
    if (resource_exists(name) == 0) {
        campaign_progress.next.chapter = (uint16)(1u);
        campaign_progress.checkpoint.chapter = (uint16)(1u);
        campaign_progress.current.chapter = (uint16)(1u);
        campaign_progress.next.mission = (uint16)(1u);
        campaign_progress.checkpoint.mission = (uint16)(1u);
        campaign_progress.current.mission = (uint16)(1u);
        sprintf(name, "%d_%d.CW", 1, 1);
        memcpy(campaign_progress.filename, name, strlen(name) + 1u);
    }
    selected = front_campaign_map.selected;
    saved = front_campaign_map.pending_movie;
    w_u32(0x800F3150u, 0u);
    front_flow.chapter_movie_done = (uint32)(selected == saved ? 1u : 0u);
    state = ((uint32)campaign_progress.current.chapter | ((uint32)campaign_progress.current.mission << 16));
    front_campaign_map.pending_movie = (uint32)(0u);
    if (state == 0x10001u)
        campaign_reset();
}

void front_finish_campaign_map(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x800B643C, "FRONT.OVL");
    selected = (sint32)front_campaign_map.pending_movie;
    if (selected > 0) {
        front_play_numbered_movie(selected);
        front_campaign_map.pending_movie = (uint32)(0u);
    } else {
        front_campaign_map.complete_requested = (uint8)(0u);
    }
}

void front_play_selected_campaign_movie(void)
{
    sint32 selected;
    FUNCTION_MARKER(0x800B648C, "FRONT.OVL");
    selected = (sint32)front_campaign_map.pending_movie;
    if (selected > 0)
        front_play_numbered_movie(selected);
    front_campaign_map.pending_movie = (uint32)(0u);
}

uint32 front_save_campaign_selection(void)
{
    uint32 selected;
    FUNCTION_MARKER(0x800B64D0, "FRONT.OVL");
    selected = front_campaign_map.selected;
    front_campaign_map.pending_movie = (uint32)(selected);
    return selected;
}

void front_initialize_mission_results(void)
{
    uint32 table, destination, source, length, clear_secondary, mesh, rank;
    FUNCTION_MARKER(0x800B6BEC, "FRONT.OVL");
    front_configure_layer(0u, 5u, 0xA9u);
    front_configure_layer(1u, 3u, 0xA8u);
    front_menu.action_state[1] = (uint8)((sint16)campaign_progress.current.chapter >= 2 && (sint16)campaign_progress.current.mission == 1 ? 0u : 2u);
    clear_secondary = 0u;
    if (r_u32(0x800F3150u) == 1u) {
        table = r_u32(0x800FB0F4u);
        destination = r_u32(table + 4u);
        source = r_u32(table + 12u);
    } else if (r_u32(0x800F3154u) == 1u) {
        table = r_u32(0x800FB0F4u);
        destination = r_u32(table + 4u);
        source = r_u32(table + 20u);
        clear_secondary = 1u;
    } else {
        table = r_u32(0x800FB0F4u);
        destination = r_u32(table + 4u);
        source = r_u32(table + 16u);
    }
    length = 0u;
    while (r_u8(source + length) != 0u)
        ++length;
    strcpy((char *)psx_addr(destination, (size_t)length + 1u), (const char *)psx_addr(source, (size_t)length + 1u));
    if (clear_secondary != 0u)
        w_u32(0x800F3154u, 0u);
    video_view.width = (uint32)(320u);
    w_u32(0x800F6F98u, 8u);
    front_prepare_control_model_bundle("RANKING.BND");
    mesh = mesh_import_primitives(model_table.records[0].mesh);
    w_u32(0x800FB120u, mesh);
    mesh = mesh_import_primitives(model_table.records[1].mesh);
    w_u32(0x800FB12Cu, mesh);
    mesh = mesh_import_primitives(model_table.records[2].mesh);
    w_u32(0x800FB130u, mesh);
    mesh = mesh_import_primitives(model_table.records[3].mesh);
    w_u32(0x800FB124u, mesh);
    mesh = mesh_import_primitives(model_table.records[4].mesh);
    w_u32(0x800FB128u, mesh);
    rank = front_campaign_rank();
    front_initialize_rank_models(rank);
    front_projection_distance = 250u;
    front_initialize_rank_lighting();
    front_initialize_mission_statistics();
}

void front_draw_mission_results(void)
{
    uint32 group, mission, text;
    FUNCTION_MARKER(0x800B7168, "FRONT.OVL");
    group = (uint32)(sint16)campaign_progress.last.chapter;
    front_font.bank = 253u;
    mission = (uint32)(sint16)campaign_progress.last.mission;
    text = r_u32(0x800F24BCu + group * 24u + (mission << 2) - 4u);
    front_draw_colored_text(text, 46u, 64u, 0x808080u);
    front_draw_rank_models();
    front_draw_mission_statistics();
}

void front_free_mission_results(void)
{
    FUNCTION_MARKER(0x800B71E4, "FRONT.OVL");
    front_free_preview_models();
    resource_free_bundle(r_u32(0x800FB120u));
    resource_free_bundle(r_u32(0x800FB124u));
    resource_free_bundle(r_u32(0x800FB128u));
    resource_free_bundle(r_u32(0x800FB12Cu));
    resource_free_bundle(r_u32(0x800FB130u));
    heap_free(r_u32(0x800BC6D0u));
    w_u32(0x800BC6D0u, 0u);
}

uint32 game_copy_player_view_transform(void)
{
    uint32 player, view, value;
    FUNCTION_MARKER(0x80078C00, "GAME.OVL");
    player = r_u32(0x80040FDCu);
    view = r_u32(0x8003FE74u);
    value = r_u16(player + 0x11Cu);
    w_u16(view + 0x11Cu, value);
    value = r_u16(player + 0x122u);
    w_u16(view + 0x11Eu, value);
    value = r_u16(player + 0x128u);
    w_u16(view + 0x120u, value);
    value = r_u16(player + 0x11Eu);
    w_u16(view + 0x122u, value);
    value = r_u16(player + 0x124u);
    w_u16(view + 0x124u, value);
    value = r_u16(player + 0x12Au);
    w_u16(view + 0x126u, value);
    value = r_u16(player + 0x120u);
    w_u16(view + 0x128u, value);
    value = r_u16(player + 0x126u);
    w_u16(view + 0x12Au, value);
    value = r_u16(player + 0x12Cu);
    w_u16(view + 0x12Cu, value);
    value = r_u32(player + 8u);
    w_u32(view + 8u, value);
    value = r_u32(player + 12u);
    w_u32(view + 12u, value);
    value = r_u32(player + 16u);
    w_u32(view + 16u, value);
    return value;
}

uint32 game_draw_player_view(void)
{
    uint32 player, view, value, selected, definition, type, mesh, result;
    FUNCTION_MARKER(0x80078A2C, "GAME.OVL");
    if ((sint32)camera_state.mode < 4 || r_u32(0x800EC868u) != 0u)
        return 1u;
    if (r_u32(0x800EC884u) == 0u) {
        player = r_u32(0x80040FDCu);
        view = r_u32(0x8003FE74u);
        value = r_u16(player + 0x11Cu);
        w_u16(view + 0x11Cu, value);
        value = r_u16(player + 0x122u);
        w_u16(view + 0x11Eu, value);
        value = r_u16(player + 0x128u);
        w_u16(view + 0x120u, value);
        value = r_u16(player + 0x11Eu);
        w_u16(view + 0x122u, value);
        value = r_u16(player + 0x124u);
        w_u16(view + 0x124u, value);
        value = r_u16(player + 0x12Au);
        w_u16(view + 0x126u, value);
        value = r_u16(player + 0x120u);
        w_u16(view + 0x128u, value);
        value = r_u16(player + 0x126u);
        w_u16(view + 0x12Au, value);
        value = r_u16(player + 0x12Cu);
        w_u16(view + 0x12Cu, value);
        value = r_u32(player + 8u);
        w_u32(view + 8u, value);
        value = r_u32(player + 12u);
        w_u32(view + 12u, value);
        value = r_u32(player + 16u);
        w_u32(view + 16u, value);
    }
    selected = r_u32(0x800ECBD0u);
    view = r_u32(0x8003FE74u);
    definition = 0x800ECBECu + selected * 44u;
    type = (uint32)r_s16(definition);
    w_u32(view + 0x74u, type);
    type = (uint32)r_s16(definition);
    XASSERT(type < MODEL_CAPACITY);
    mesh = model_table.records[type].mesh;
    w_u32(view + 0x38u, 0x8002B8FCu);
    w_u32(view + 0x64u, mesh);
    result = object_draw_visible(view);
    if (r_s16(0x8005961Cu) != 0) {
        player = r_u32(0x80040FDCu);
        if (r_u32(player + 0x40u) != 0x8007ADB8u) {
            view = r_u32(0x8003FE74u);
            value = r_u32(player + 0xECu);
            w_u32(view + 0xECu, value);
        }
    }
    game_draw_engine_effects(r_u32(0x8003FE74u));
    return result;
}

void game_free_player_view(void)
{
    uint32 view, emitter;
    FUNCTION_MARKER(0x80078ED4, "GAME.OVL");
    view = r_u32(0x8003FE74u);
    emitter = r_u32(view + 0x1E8u);
    if (emitter != 0u)
        heap_free(emitter);
    view = r_u32(0x8003FE74u);
    emitter = r_u32(view + 0x1ECu);
    w_u32(view + 0x1E8u, 0u);
    if (emitter != 0u)
        heap_free(emitter);
    view = r_u32(0x8003FE74u);
    emitter = r_u32(view + 0x1F0u);
    w_u32(view + 0x1ECu, 0u);
    if (emitter != 0u)
        heap_free(emitter);
    view = r_u32(0x8003FE74u);
    w_u32(view + 0x1F0u, 0u);
    game_mark_object_for_removal(view);
}



uint32 game_initialize_player_objects(void)
{
    uint32 state, kind, player, view, identity_player, value, emitter;
    sint32 mode;
    FUNCTION_MARKER(0x80078CA0, "GAME.OVL");
    state = ((uint32)campaign_progress.current.chapter | ((uint32)campaign_progress.current.mission << 16));
    object_pool.player_side = (sint16)(state == 0x30007u ? 3u : 1u);
    kind = (uint32)object_pool.player_side;
    player = game_create_object(1u, 0u, 0u, 0u, kind);
    god_mode = 0u;
    w_u32(0x80040FDCu, player);
    view = game_create_object(0u, 0u, 0u, 0u, 0u);
    w_u32(0x8003FE74u, view);
    w_u32(view + 0x168u, 0u);
    w_u32(view + 0x84u, (uint32)-3);
    w_u32(player, 102u);
    w_u32(player + 4u, 102u);
    identity_player = r_u32(0x80040FDCu);
    w_u32(player + 0x114u, 8192u);
    w_u32(player + 0x44u, 0x80079E5Cu);
    w_u32(player + 0x40u, 0x80078F5Cu);
    w_u32(player + 0x3Cu, 0x80078A24u);
    w_u32(player + 0x84u, 0u);
    w_u32(player + 0xA0u, 1u);
    w_u32(player + 0xFCu, 0u);
    w_u32(player + 0x100u, 0u);
    w_u32(player + 0x104u, 0u);
    w_u32(player + 0x78u, 0u);
    w_u32(player + 0x7Cu, 0u);
    w_u32(player + 0x80u, 0u);
    w_u32(player + 0xD8u, 0u);
    w_u32(player + 0xDCu, 0u);
    w_u32(player + 0x48u, 0x80078ECCu);
    value = player_defaults.hull;
    w_u32(player + 0x238u, value);
    value = player_defaults.shield;
    w_u32(player + 0x1E4u, DAMAGE_SMALL_SHIP);
    w_u32(player + 0x234u, value);
    matrix_set_identity(identity_player + 0x11Cu);
    player = r_u32(0x80040FDCu);
    w_u32(player + 0x20u, 0u);
    w_u32(player + 0x24u, 0u);
    w_u32(player + 0x28u, 0u);
    matrix_copy_rotation_to_native(&camera_state.view, player + 0x11Cu);
    mode = (sint16)display_options.view_mode;
    if (mode == 0) {
        camera_state.mode = 3u;
        w_u32(0x800ECE70u, 1u);
    } else if (mode == 1) {
        camera_state.mode = 3u;
        w_u32(0x800ECE70u, 0u);
    } else {
        player = r_u32(0x80040FDCu);
        camera_state.mode = 4u;
        w_u32(0x800ECE70u, 0u);
        w_u32(0x8004EB1Cu, player);
    }
    emitter = heap_alloc_back(36u);
    view = r_u32(0x8003FE74u);
    w_u32(view + 0x1E8u, emitter);
    emitter = heap_alloc_back(36u);
    view = r_u32(0x8003FE74u);
    w_u32(view + 0x1ECu, emitter);
    emitter = heap_alloc_back(36u);
    view = r_u32(0x8003FE74u);
    w_u32(view + 0x1F0u, emitter);
    return emitter;
}





uint32 game_initialize_player_weapon_slots(void)
{
    uint32 selected, definition, slot, count, base, primary, secondary, packed;
    FUNCTION_MARKER(0x80078054, "GAME.OVL");
    selected = r_u32(0x800ECBD0u);
    w_u32(0x80127038u, 0u);
    w_u32(0x8012703Cu, 0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    packed = (uint32)r_s16(definition + 20u);
    w_u32(0x800ECBCCu, 0u);
    if (packed != 0u) {
        game_initialize_weapon_profile_14(0u);
        slot = r_u32(0x80127038u);
        w_u32(0x80119C58u + slot * 52u, 50u);
        count = r_u32(0x80127038u);
        w_u32(0x80127038u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    packed = (uint32)r_s16(definition + 0x12u);
    if (packed != 0u) {
        slot = r_u32(0x80127038u);
        game_initialize_weapon_profile_12(slot);
        slot = r_u32(0x80127038u);
        w_u32(0x80119C58u + slot * 52u, 50u);
        count = r_u32(0x80127038u);
        w_u32(0x80127038u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    packed = (uint32)r_s16(definition + 0x16u);
    if (packed != 0u) {
        slot = r_u32(0x80127038u);
        game_initialize_weapon_profile_16(slot);
        slot = r_u32(0x80127038u);
        w_u32(0x80119C58u + slot * 52u, 50u);
        count = r_u32(0x80127038u);
        w_u32(0x800ECBCCu, slot);
        w_u32(0x80127038u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    packed = (uint32)r_s16(definition + 0x10u);
    if (packed != 0u) {
        slot = r_u32(0x80127038u);
        game_initialize_weapon_profile_10(slot);
        slot = r_u32(0x80127038u);
        w_u32(0x80119C58u + slot * 52u, 50u);
        count = r_u32(0x80127038u);
        w_u32(0x80127038u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    packed = (uint32)r_s16(definition + 0x1Au);
    if (packed != 0u) {
        slot = r_u32(0x80127038u);
        game_initialize_weapon_profile_1a(slot);
        slot = r_u32(0x80127038u);
        w_u32(0x80119C58u + slot * 52u, 50u);
        count = r_u32(0x80127038u);
        w_u32(0x80127038u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    packed = (uint32)r_s16(definition + 0x18u);
    if (packed != 0u) {
        slot = r_u32(0x80127038u);
        game_initialize_weapon_profile_18(slot);
        slot = r_u32(0x80127038u);
        w_u32(0x80119C58u + slot * 52u, 50u);
        count = r_u32(0x80127038u);
        w_u32(0x80127038u, count + 1u);
    }
    primary = r_u32(0x80127038u);
    selected = r_u32(0x800ECBD0u);
    w_u32(0x80127040u, 0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    w_u32(0x80127044u, primary);
    if (r_s16(definition + 0x4u) != 0) {
        game_initialize_weapon_profile_04(primary);
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        slot = base + count;
        w_u32(0x80119C58u + slot * 52u, 2u);
        count = r_u32(0x80127040u);
        w_u32(0x80127040u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    if (r_s16(definition + 0x2u) != 0) {
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        game_initialize_weapon_profile_02(base + count);
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        slot = base + count;
        w_u32(0x80119C58u + slot * 52u, 2u);
        count = r_u32(0x80127040u);
        w_u32(0x80127040u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    if (r_s16(definition + 0x6u) != 0) {
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        game_initialize_weapon_profile_06(base + count);
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        slot = base + count;
        w_u32(0x80119C58u + slot * 52u, 2u);
        count = r_u32(0x80127040u);
        w_u32(0x80127040u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    if (r_s16(definition + 0x0u) != 0) {
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        game_initialize_weapon_profile_00(base + count);
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        slot = base + count;
        w_u32(0x80119C58u + slot * 52u, 2u);
        count = r_u32(0x80127040u);
        w_u32(0x80127040u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    if (r_s16(definition + 0xAu) != 0) {
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        game_initialize_weapon_profile_0a(base + count);
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        slot = base + count;
        w_u32(0x80119C58u + slot * 52u, 1u);
        count = r_u32(0x80127040u);
        w_u32(0x80127040u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    if (r_s16(definition + 0xEu) != 0) {
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        game_initialize_weapon_profile_0e(base + count);
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        slot = base + count;
        w_u32(0x80119C58u + slot * 52u, 1u);
        count = r_u32(0x80127040u);
        w_u32(0x80127040u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    if (r_s16(definition + 0xCu) != 0) {
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        game_initialize_weapon_profile_0c(base + count);
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        slot = base + count;
        w_u32(0x80119C58u + slot * 52u, 1u);
        count = r_u32(0x80127040u);
        w_u32(0x80127040u, count + 1u);
    }
    packed = ((uint32)campaign_progress.current.chapter | ((uint32)campaign_progress.current.mission << 16));
    if (packed == 0x10004u || packed == 0x1000Bu) {
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        game_initialize_mission_weapon_slot(base + count);
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        slot = base + count;
        w_u32(0x80119C58u + slot * 52u, 9999u);
        count = r_u32(0x80127040u);
        w_u32(0x80127040u, count + 1u);
    }
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    if (r_s16(definition + 0x20u) != 0) {
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        game_initialize_weapon_profile_20(base + count);
        base = r_u32(0x80127044u);
        count = r_u32(0x80127040u);
        slot = base + count;
        w_u32(0x80119C58u + slot * 52u, 50u);
        count = r_u32(0x80127040u);
        w_u32(0x80127040u, count + 1u);
    }
    primary = r_u32(0x80127044u);
    selected = r_u32(0x8012703Cu);
    secondary = r_u32(0x80127040u);
    w_u32(0x800EC878u, primary);
    w_u32(0x800EF4CCu, primary);
    slot = primary + secondary;
    w_u32(0x800EC874u, selected);
    w_u32(0x800EF4B8u, selected);
    w_u32(0x800ECBC8u, slot);
    w_u32(0x80119C58u + slot * 52u, 5u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_14(uint32 slot)
{
    uint32 selected, definition, record, value, first_parameter, second_parameter;
    sint32 variant;
    FUNCTION_MARKER(0x8007D8E0, "GAME.OVL");
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    variant = r_s16(definition + 20u);
    first_parameter = variant == 1 ? 15u : variant == 2 ? 20u : 35u;
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    variant = r_s16(definition + 20u);
    second_parameter = variant == 2 ? 30u : 35u;
    record = 0x80119C30u + slot * 52u;
    value = combat_settings.anti_shield_laser.single_speed;
    w_u32(record, value);
    value = combat_settings.anti_shield_laser.repeat;
    w_u32(record + 4u, value);
    value = combat_settings.anti_shield_laser.overheat_repeat;
    w_u32(record + 8u, value);
    if (cheat_enabled[3] != 0u)
        w_u32(record + 12u, 0u);
    else
        w_u32(record + 12u, first_parameter);
    w_u32(record + 20u, 1600u);
    w_u32(record + 44u, 0x8007E8F4u);
    w_u32(record + 16u, second_parameter);
    w_u16(record + 48u, 0u);
    w_u16(record + 50u, 0u);
    w_u32(record + 24u, 0u);
    w_u32(record + 32u, 0u);
    w_u32(record + 28u, 0u);
    w_u32(record + 36u, 2u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_12(uint32 slot)
{
    uint32 selected, definition, record, value, first_parameter, second_parameter;
    sint32 variant;
    FUNCTION_MARKER(0x8007D568, "GAME.OVL");
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    variant = r_s16(definition + 18u);
    first_parameter = variant == 1 ? 15u : variant == 2 ? 20u : 35u;
    selected = r_u32(0x800ECBD0u);
    definition = r_u32(0x800ECBF8u + selected * 44u);
    variant = r_s16(definition + 18u);
    second_parameter = variant == 2 ? 30u : 35u;
    record = 0x80119C30u + slot * 52u;
    value = combat_settings.laser.single_speed;
    w_u32(record, value);
    value = combat_settings.laser.repeat;
    w_u32(record + 4u, value);
    value = combat_settings.laser.overheat_repeat;
    w_u32(record + 8u, value);
    if (cheat_enabled[3] != 0u)
        w_u32(record + 12u, 0u);
    else
        w_u32(record + 12u, first_parameter);
    w_u32(record + 20u, 1600u);
    w_u32(record + 44u, 0x8007E354u);
    w_u32(record + 16u, second_parameter);
    w_u16(record + 48u, 0u);
    w_u16(record + 50u, 0u);
    w_u32(record + 24u, 0u);
    w_u32(record + 32u, 0u);
    w_u32(record + 28u, 0u);
    w_u32(record + 36u, 1u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_16(uint32 slot)
{
    uint32 record, value, parameter;
    FUNCTION_MARKER(0x8007D770, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    value = combat_settings.laser.single_speed;
    w_u32(record, value);
    value = combat_settings.laser.repeat;
    w_u32(record + 4u, value);
    value = combat_settings.laser.overheat_repeat;
    w_u32(record + 8u, value);
    if (cheat_enabled[3] != 0u) {
        w_u32(record + 12u, 0u);
    } else {
        value = combat_settings.laser.heat_up;
        w_u32(record + 12u, value);
    }
    parameter = combat_settings.laser.cool_down;
    w_u32(record + 20u, 1600u);
    w_u32(record + 44u, 0x8007E474u);
    w_u16(record + 48u, 0u);
    w_u16(record + 50u, 0u);
    w_u32(record + 24u, 0u);
    w_u32(record + 32u, 0u);
    w_u32(record + 28u, 0u);
    w_u32(record + 36u, 1u);
    w_u32(record + 16u, parameter);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_10(uint32 slot)
{
    uint32 record, value;
    FUNCTION_MARKER(0x8007DAE8, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    value = combat_settings.laser.single_speed;
    w_u32(record, value);
    value = combat_settings.laser.repeat;
    w_u32(record + 4u, value);
    value = combat_settings.laser.overheat_repeat;
    w_u32(record + 8u, value);
    if (cheat_enabled[3] != 0u)
        w_u32(record + 12u, 0u);
    else
        w_u32(record + 12u, 30u);
    w_u32(record + 16u, 30u);
    w_u32(record + 20u, 1600u);
    w_u32(record + 44u, 0x8007E6B4u);
    w_u16(record + 48u, 0u);
    w_u16(record + 50u, 0u);
    w_u32(record + 24u, 0u);
    w_u32(record + 32u, 0u);
    w_u32(record + 28u, 0u);
    w_u32(record + 36u, 4u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_1a(uint32 slot)
{
    uint32 record, value;
    FUNCTION_MARKER(0x8007DC48, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    value = combat_settings.laser.single_speed;
    w_u32(record, value);
    value = combat_settings.laser.repeat;
    w_u32(record + 4u, value);
    value = combat_settings.laser.overheat_repeat;
    w_u32(record + 8u, value);
    if (cheat_enabled[3] != 0u)
        w_u32(record + 12u, 0u);
    else
        w_u32(record + 12u, 30u);
    w_u32(record + 16u, 30u);
    w_u32(record + 20u, 1600u);
    w_u32(record + 44u, 0x8007E7D4u);
    w_u16(record + 48u, 0u);
    w_u16(record + 50u, 0u);
    w_u32(record + 24u, 0u);
    w_u32(record + 32u, 0u);
    w_u32(record + 28u, 0u);
    w_u32(record + 36u, 3u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_18(uint32 slot)
{
    uint32 record, value;
    FUNCTION_MARKER(0x8007DDA8, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    value = combat_settings.laser.single_speed;
    w_u32(record, value);
    value = (uint32)((sint32)combat_settings.laser.repeat >> 1);
    w_u32(record + 4u, value);
    value = combat_settings.laser.overheat_repeat;
    w_u32(record + 8u, value);
    if (cheat_enabled[3] != 0u)
        w_u32(record + 12u, 0u);
    else
        w_u32(record + 12u, 25u);
    w_u32(record + 16u, 25u);
    w_u32(record + 20u, 1600u);
    w_u32(record + 44u, 0x8007E594u);
    w_u16(record + 48u, 0u);
    w_u16(record + 50u, 0u);
    w_u32(record + 24u, 0u);
    w_u32(record + 32u, 0u);
    w_u32(record + 28u, 0u);
    w_u32(record + 36u, 5u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_02(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x8007DF0C, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    w_u32(record + 44u, 0x8007EA14u);
    w_u16(record + 48u, 1u);
    w_u32(record + 36u, 10u);
    w_u16(record + 50u, 1u);
    return slot * 52u;
}

uint32 game_initialize_mission_weapon_slot(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x8007DF78, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    w_u32(record + 44u, 0x8007EA8Cu);
    w_u16(record + 48u, 2u);
    w_u32(record + 36u, 15u);
    w_u16(record + 50u, 1u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_04(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x8007DFE8, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    w_u32(record + 44u, 0x8007EB80u);
    w_u16(record + 48u, 1u);
    w_u32(record + 36u, 16u);
    w_u16(record + 50u, 1u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_06(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x8007E054, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    w_u32(record + 44u, 0x8007EB08u);
    w_u16(record + 48u, 1u);
    w_u32(record + 36u, 8u);
    w_u16(record + 50u, 1u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_00(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x8007E0C0, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    w_u32(record + 44u, 0x8007EBF8u);
    w_u16(record + 48u, 1u);
    w_u32(record + 36u, 9u);
    w_u16(record + 50u, 1u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_0e(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x8007E12C, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    w_u32(record + 44u, 0x8007ED04u);
    w_u16(record + 48u, 2u);
    w_u32(record + 36u, 11u);
    w_u16(record + 50u, 2u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_0a(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x8007E198, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    w_u32(record + 44u, 0x8007EDE4u);
    w_u16(record + 48u, 2u);
    w_u32(record + 36u, 12u);
    w_u16(record + 50u, 2u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_0c(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x8007E204, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    w_u32(record + 44u, 0x8007EC90u);
    w_u16(record + 48u, 2u);
    w_u32(record + 36u, 13u);
    w_u16(record + 50u, 2u);
    return slot * 52u;
}

uint32 game_initialize_weapon_profile_20(uint32 slot)
{
    uint32 record;
    FUNCTION_MARKER(0x8007E270, "GAME.OVL");
    record = 0x80119C30u + slot * 52u;
    w_u32(record + 44u, 0x8007EEC4u);
    w_u16(record + 48u, 3u);
    w_u32(record + 36u, 6u);
    w_u16(record + 50u, 1u);
    return slot * 52u;
}

void game_update_player(uint32 object)
{
    uint32 value, player, view, callback, difference, previous, index, selected, excluded;
    uint32 count, base, end, record, amount, rate, region, scale, state, target, fire;
    uint32 stationary, offset, elapsed;
    sint32 kind;
    FUNCTION_MARKER(0x80078F64, "GAME.OVL");
    if (cheat_enabled[0] != 0u) {
        player = r_u32(0x80040FDCu);
        w_u32(player + 0x238u, 10000u);
        w_u32(player + 0x234u, 10000u);
    }
    value = r_u32(0x800EC888u);
    if ((sint32)value > 0) {
        --value;
        w_u32(0x800EC888u, value);
        if (value == 0u) {
            view = r_u32(0x8003FE74u);
            w_u32(0x800EF4E4u, 0u);
            game_dispatch_destruction_shape(view);
            player = r_u32(0x80040FDCu);
            w_u32(0x800EC868u, 1u);
            w_u32(player + 0x9Cu, 180u);
            w_u32(player + 0x40u, 0x8007A8E4u);
        }
    }
    if (r_u32(0x800EC884u) != 0u)
        game_update_player_control_mode();
    callback = r_u32(0x800ECEACu);
    psx_dispatch_guest_call(callback, 1, object, 0u, 0u);
    if (r_u32(0x800EC868u) != 0u || r_s32(0x800EC888u) > 0 || r_u32(0x800EC884u) != 0u)
        return;
    stationary = 1u;
    for (offset = 8u; offset <= 16u; offset += 4u) {
        value = r_u32(object + offset);
        previous = r_u32(object + offset + 0x88u);
        difference = value - previous;
        if ((sint32)difference < 0)
            difference = 0u - difference;
        if ((sint32)difference >= 61) {
            stationary = 0u;
            break;
        }
    }
    if (stationary == 0u)
        w_u32(object + 0xD8u, 0u);
    else
        w_u32(object + 0xD8u, r_u32(object + 0xD8u) + 1u);
    value = r_u32(object + 0xDCu);
    if ((sint32)value > 0)
        w_u32(object + 0xDCu, value - 1u);
    do {
        if (controllers.output[0].pressed[CONTROL_NEXT_PRIMARY] != 0u) {
            count = r_u32(0x80127038u);
            if ((sint32)count > 0) {
                value = r_u32(0x800EC874u);
                state = r_u32(0x800EF4A8u);
                selected = value + 1u;
                w_u32(0x800EC874u, selected);
                if (state != 2u)
                    w_u32(0x800EF4A8u, 2u);
                base = r_u32(0x8012703Cu);
                if ((sint32)selected >= (sint32)(base + count))
                    w_u32(0x800EC874u, base);
                sound_play_sample(18u);
                w_u32(0x800EF4DCu, 15u);
            }
        }
        selected = r_u32(0x800EC874u);
        excluded = r_u32(0x800ECBCCu);
    } while (selected == excluded && selected != 0u);
    if (controllers.output[0].pressed[CONTROL_NEXT_SECONDARY] != 0u) {
        count = r_u32(0x80127040u);
        if (count != 0u) {
            state = r_u32(0x800EF4BCu);
            w_u32(0x800EF4E0u, 0u);
            if (state - 4u < 2u || state == 6u || r_u32(0x800EF4E4u) != 0u) {
                target = r_u32(0x800EF4E4u);
                w_u32(0x800EF4BCu, 3u);
                w_u32(0x800EC8A0u, 0u);
                if (target != 0u) {
                    value = r_u32(target + 0x114u);
                    if ((value & 0x40000u) != 0u)
                        w_u32(target + 0x114u, value ^ 0x40000u);
                    w_u32(0x800EF4E4u, 0u);
                }
            } else {
                base = r_u32(0x80127044u);
                selected = r_u32(0x800EC878u);
                end = base + count;
                do {
                    value = r_u32(0x800EC878u) + 1u;
                    w_u32(0x800EC878u, value);
                    if ((sint32)value >= (sint32)end)
                        w_u32(0x800EC878u, base);
                    index = r_u32(0x800EC878u);
                    if (r_u32(0x80119C58u + index * 52u) != 0u) {
                        sound_play_sample(18u);
                        w_u32(0x800EF4BCu, 2u);
                        break;
                    }
                } while (selected != index);
            }
        }
    }
    index = r_u32(0x8012703Cu);
    count = r_u32(0x80127038u);
    if ((sint32)index < (sint32)(index + count)) {
        record = 0x80119C30u + index * 52u;
        region = video_standard;
        scale = r_u32(0x800F2B68u);
        selected = r_u32(0x800EC874u);
        do {
            w_u32(record + 32u, r_u32(record + 32u) - 1u);
            if (region != 0u)
                w_u32(record + 32u, r_u32(record + 32u) - scale);
            if (r_s32(record + 32u) < 0)
                w_u32(record + 32u, 0u);
            if (index != selected) {
                amount = r_u32(record + 28u);
                if ((sint32)amount > 0) {
                    rate = r_u32(record + 16u);
                    amount -= rate;
                    w_u32(record + 28u, amount);
                    if (region != 0u && scale != 0u)
                        w_u32(record + 28u, amount - r_u32(record + 16u));
                }
                if (r_s32(record + 28u) < 0)
                    w_u32(record + 28u, 0u);
            }
            base = r_u32(0x8012703Cu);
            count = r_u32(0x80127038u);
            ++index;
            record += 52u;
        } while ((sint32)index < (sint32)(base + count));
    }
    fire = controllers.output[0].held[CONTROL_FIRE_PRIMARY];
    if (fire == 0u)
        w_u32(0x800EF4DCu, 0u);
    value = r_u32(0x800EF4DCu);
    if ((sint32)value > 0)
        w_u32(0x800EF4DCu, value - 1u);
    if (r_s32(0x80127038u) > 0 && r_u32(0x800EF4DCu) == 0u) {
        if (fire != 0u && camera_state.alternate_follow != 1u) {
            selected = r_u32(0x800EC874u);
            callback = r_u32(0x80119C5Cu + selected * 52u);
            psx_dispatch_guest_call(callback, 1, selected, 0u, 0u);
        } else {
            selected = r_u32(0x800EC874u);
            record = 0x80119C30u + selected * 52u;
            if (r_u32(record + 24u) == 1u) {
                value = r_u32(record + 32u);
                w_u32(record + 24u, 0u);
                if (value == 0u) {
                    value = r_u32(record);
                    scale = r_u32(0x800F2B68u);
                    w_u32(record + 32u, value - scale);
                }
            } else {
                amount = r_u32(record + 28u);
                if ((sint32)amount > 0) {
                    rate = r_u32(record + 16u);
                    region = video_standard;
                    amount -= rate;
                    w_u32(record + 28u, amount);
                    if (region != 0u && r_u32(0x800F2B68u) != 0u)
                        w_u32(record + 28u, amount - r_u32(record + 16u));
                }
                selected = r_u32(0x800EC874u);
                record = 0x80119C30u + selected * 52u;
                if (r_s32(record + 28u) < 0)
                    w_u32(record + 28u, 0u);
            }
        }
    }
    selected = r_u32(0x800EC878u);
    record = 0x80119C30u + selected * 52u;
    value = r_u32(record + 32u);
    if ((sint32)value > 0)
        w_u32(record + 32u, value - 1u);
    if (r_s32(0x80127040u) <= 0)
        goto secondary_finished;
    if (camera_state.alternate_follow == 1u) {
        if (controllers.output[0].pressed[CONTROL_FIRE_SECONDARY] != 0u) {
            selected = r_u32(0x800ECBC8u);
            if (r_u32(0x80119C58u + selected * 52u) != 0u) {
                game_fire_auxiliary_weapon(selected);
                if (cheat_enabled[2] == 0u) {
                    selected = r_u32(0x800ECBC8u);
                    record = 0x80119C30u + selected * 52u;
                    w_u32(record + 40u, r_u32(record + 40u) - 1u);
                }
            }
        }
        if (controllers.output[0].pressed[CONTROL_FIRE_PRIMARY] != 0u)
            game_fire_weapon_profile_16(r_u32(0x800ECBCCu));
        goto secondary_finished;
    }
    if (controllers.output[0].pressed[CONTROL_FIRE_SECONDARY] == 0u)
        goto secondary_finished;
    state = r_u32(0x800EF4BCu);
    if (state == 4u || state - 5u < 2u)
        goto charged_secondary;
    selected = r_u32(0x800EC878u);
    record = 0x80119C30u + selected * 52u;
    if (r_s16(record + 50u) == 0 && r_u32(record + 32u) == 0u) {
        if (r_s32(record + 40u) <= 0 || game_target_obstructed(r_u32(0x800EF4E0u)) != 0u)
            goto secondary_finished;
        selected = r_u32(0x800EC878u);
        callback = r_u32(0x80119C5Cu + selected * 52u);
        psx_dispatch_guest_call(callback, 1, selected, 0u, 0u);
        if (cheat_enabled[2] == 0u) {
            selected = r_u32(0x800EC878u);
            record = 0x80119C30u + selected * 52u;
            w_u32(record + 40u, r_u32(record + 40u) - 1u);
        }
        goto secondary_finished;
    }
    selected = r_u32(0x800EC878u);
    record = 0x80119C30u + selected * 52u;
    kind = r_s16(record + 50u);
    if ((kind == 1 || kind == 2) && r_s32(record + 40u) > 0) {
        w_u32(0x800EF4CCu, selected);
        w_u32(0x800EF4BCu, kind == 1 ? 4u : 6u);
        sound_play_sample(19u);
    }
    goto secondary_finished;

charged_secondary:
    if (controllers.output[0].pressed[CONTROL_FIRE_SECONDARY] == 0u)
        goto secondary_finished;
    state = r_u32(0x800EF4BCu);
    fire = state == 5u;
    if (state == 6u) {
        value = r_u32(0x800EC8A0u);
        count = r_u32(0x800EC89Cu);
        fire = (sint32)count < (sint32)value;
    }
    if (fire != 0u) {
        selected = r_u32(0x800EC878u);
        w_u32(0x800EF4BCu, 3u);
        callback = r_u32(0x80119C5Cu + selected * 52u);
        goto fire_charged_secondary;
    }
    if (controllers.output[0].pressed[CONTROL_FIRE_SECONDARY] == 0u)
        goto secondary_finished;
    state = r_u32(0x800EF4BCu);
    if (state != 4u)
        goto secondary_state_captured;
    selected = r_u32(0x800EF4CCu);
    if (r_s16(0x80119C60u + selected * 52u) == 3)
        goto secondary_finished;
    if (game_target_obstructed(r_u32(0x800EF4E0u)) != 0u)
        goto secondary_finished;
    selected = r_u32(0x800EC878u);
    callback = r_u32(0x80119C5Cu + selected * 52u);
    w_u32(0x800EF4BCu, 3u);
    w_u32(0x800EF4E0u, 0u);

fire_charged_secondary:
    psx_dispatch_guest_call(callback, 1, selected, 0u, 0u);
    if (cheat_enabled[2] == 0u) {
        selected = r_u32(0x800EC878u);
        record = 0x80119C30u + selected * 52u;
        w_u32(record + 40u, r_u32(record + 40u) - 1u);
    }
    w_u32(0x800EF48Cu, 512u);
    w_u32(0x800EC8A0u, 0u);

secondary_finished:
    state = r_u32(0x800EF4BCu);
secondary_state_captured:
    if (state == 6u)
        w_u32(0x800EC8A0u, r_u32(0x800EC8A0u) + 1u);
    else
        w_u32(0x800EC8A0u, 0u);
    value = r_u32(0x800EEB24u);
    if (value == 0u)
        return;
    if (((uint32)campaign_progress.current.chapter | ((uint32)campaign_progress.current.mission << 16)) == 0x30007u) {
        elapsed = frame_number - value;
        if (elapsed < 181u || stream_slots.active->state != 0u)
            return;
        state = r_u32(0x800EEB28u);
        w_u32(0x800EC870u, 1u);
        w_u32(0x800EC86Cu, state == 1u ? state : 0u);
        (void)r_u32(0x80040FDCu);
        game_fail_current_mission();
    } else {
        elapsed = frame_number - value;
        if (elapsed == 900u) {
            game_request_radio_message(36u, r_u32(0x800F23CCu));
        } else if (elapsed == 1800u) {
            (void)r_u32(0x80040FDCu);
            w_u32(0x800EC870u, 1u);
            w_u32(0x800EC86Cu, 1u);
            game_fail_current_mission();
        }
    }
}

uint32 game_target_obstructed(uint32 target)
{
    uint32 player, target_x, target_y, target_z, player_x, player_y, player_z, object, distance;
    sint32 target_distance;
    FUNCTION_MARKER(0x80079D30, "GAME.OVL");
    if (target == 0u)
        return 0u;
    player = r_u32(0x80040FDCu);
    target_x = r_u32(target + 8u);
    target_y = r_u32(target + 12u);
    player_x = r_u32(player + 8u);
    player_y = r_u32(player + 12u);
    target_z = r_u32(target + 16u);
    player_z = r_u32(player + 16u);
    target_distance = vector_length_approx((sint32)(target_x - player_x),
        (sint32)(target_y - player_y), (sint32)(target_z - player_z));
    object = object_lookup(1u);
    while (object != 0u) {
        if ((r_u32(object + 0x114u) & 0x10u) != 0u) {
            player = r_u32(0x80040FDCu);
            game_evaluate_target_occlusion(player, object, 0u);
            distance = target_geometry.distance;
            if ((sint32)distance <= 199999 && (sint32)distance < target_distance
                && (sint32)target_geometry.yaw_magnitude < 560 && (sint32)target_geometry.pitch_magnitude < 560) {
                sound_play_sample(17u);
                return 1u;
            }
        }
        object = r_u32(object + 0x1DCu);
    }
    return 0u;
}

sint32 game_request_radio_message(uint32 asset, uint32 text)
{
    uint32 record, sectors, data, length;
    const char *native_text = NULL;
    FUNCTION_MARKER(0x800877B4, "GAME.OVL");
    record = r_u32(0x800F2B08u) + asset * 24u;
    sectors = r_u32(record + 20u);
    data = r_u32(record + 28u);
    if (text != 0u) {
        length = 0u;
        while (r_u8(text + length) != 0u)
            ++length;
        native_text = (const char *)psx_addr(text, (size_t)length + 1u);
    }
    return stream_enqueue_segments(record + 16u, sectors, data, &audio_settings.voice, 0u, native_text);
}

void game_fail_current_mission(void)
{
    uint32 count, player;
    sint32 group;
    FUNCTION_MARKER(0x8007A7CC, "GAME.OVL");
    if ((sint16)campaign_progress.result != 8)
        campaign_progress.result = (uint16)(4u);
    w_u16(0x800595F6u, 1u);
    count = mission_stats.losses[3];
    group = (sint16)campaign_progress.current.chapter;
    w_u16(0x8005961Cu, 0u);
    w_u32(0x800595C8u, 1u);
    mission_stats.losses[3] = (uint16)((uint16)(count + 1u));
    if (group == 1) {
        count = campaign_stats.failure_streak + 1u;
        campaign_stats.failure_streak = (uint16)((uint16)count);
        if ((sint16)count >= 2)
            w_u32(0x800EC86Cu, (uint32)group);
    }
    player = r_u32(0x80040FDCu);
    if (r_u32(player) == 102u) {
        w_u32(player + 0x44u, 0x8002493Cu);
        count = campaign_stats.ejections + 1u;
        campaign_stats.ejections = (uint32)(count);
        game_remove_objects_by_type(104u);
        stream_clear_queue();
        message_init();
        game_launch_escape_pod_sequence();
        w_u32(0x800EC88Cu, 0u);
    }
}

uint32 game_remove_objects_by_type(uint32 type)
{
    uint32 object, next, object_type, callback;
    FUNCTION_MARKER(0x800ADC78, "GAME.OVL");
    object = object_pool.active_head;
    while (object != 0u) {
        object_type = r_u32(object);
        next = r_u32(object + 0x1D4u);
        if (object_type == type) {
            callback = r_u32(object + 0x48u);
            psx_dispatch_guest_call(callback, 1u, object, 0u, 0u);
        }
        object = next;
    }
    return 0u;
}

void game_update_player_control_mode(void)
{
    uint32 mode;
    FUNCTION_MARKER(0x8007CCD4, "GAME.OVL");
    mode = r_u32(0x800EC884u);
    switch (mode) {
    case 1u:
        game_update_player_control_mode_1();
        break;
    case 2u:
        game_update_player_control_mode_2();
        break;
    case 3u:
        game_update_player_control_mode_3();
        break;
    case 4u:
        w_u16(0x800595F4u, 1u);
        game_update_player_control_mode_4();
        break;
    case 5u:
        w_u16(0x800595F4u, 1u);
        game_update_player_control_mode_5();
        break;
    default:
        break;
    }
    game_update_exit_request();
}

void game_update_player_control_mode_2(void)
{
    FUNCTION_MARKER(0x8007C724, "GAME.OVL");
    /* Original body is only jr ra and its nop delay */
}



VECTOR *game_apply_transposed_matrix_native(const MATRIX *matrix, VECTOR *input, VECTOR *output)
{
    MATRIX transposed;
    FUNCTION_MARKER(0x80097B60, "GAME.OVL");
    transposed.m[0][0] = matrix->m[0][0];
    transposed.m[0][1] = matrix->m[1][0];
    transposed.m[0][2] = matrix->m[2][0];
    transposed.m[1][0] = matrix->m[0][1];
    transposed.m[1][1] = matrix->m[1][1];
    transposed.m[1][2] = matrix->m[2][1];
    transposed.m[2][0] = matrix->m[0][2];
    transposed.m[2][1] = matrix->m[1][2];
    transposed.m[2][2] = matrix->m[2][2];
    return ApplyMatrixLV(&transposed, input, output);
}

void game_evaluate_target_occlusion(uint32 player, uint32 object, uint32 mode)
{
    VECTOR difference, transformed;
    uint32 x, y, z, other_x, other_y, other_z, distance, current, angle, vertical, depth, horizontal;
    FUNCTION_MARKER(0x80083780, "GAME.OVL");
    other_x = r_u32(object + 8u);
    x = r_u32(player + 8u);
    difference.vx = (sint32)(other_x - x);
    other_y = r_u32(object + 12u);
    y = r_u32(player + 12u);
    difference.vy = (sint32)(other_y - y);
    other_z = r_u32(object + 16u);
    z = r_u32(player + 16u);
    difference.vz = (sint32)(other_z - z);
    distance = (uint32)vector_length_approx(difference.vx, difference.vy, difference.vz);
    current = r_u32(0x80040FDCu);
    target_geometry.distance = distance;
    if (player == current)
        ApplyMatrixLV((MATRIX *)psx_addr(player + 0x11Cu, 20u), &difference, &transformed);
    else
        game_apply_transposed_matrix_native((const MATRIX *)psx_addr(player + 0x11Cu, 18u), &difference, &transformed);
    angle = (uint32)ratan2(transformed.vx, transformed.vz);
    vertical = (uint32)transformed.vy;
    depth = (uint32)transformed.vz;
    target_geometry.yaw = angle;
    target_geometry.base_yaw = angle;
    if ((sint32)depth < 0)
        depth = 0u - depth;
    angle = (uint32)ratan2((sint32)(0u - vertical), (sint32)depth);
    target_geometry.pitch = angle;
    target_geometry.base_pitch = angle;
    if ((mode << 16) != 0u) {
        difference.vx = (sint32)(0u - (uint32)difference.vx);
        difference.vy = (sint32)(0u - (uint32)difference.vy);
        current = r_u32(0x80040FDCu);
        difference.vz = (sint32)(0u - (uint32)difference.vz);
        if (object == current)
            ApplyMatrixLV((MATRIX *)psx_addr(object + 0x11Cu, 20u), &difference, &transformed);
        else
            game_apply_transposed_matrix_native((const MATRIX *)psx_addr(object + 0x11Cu, 18u), &difference, &transformed);
        angle = (uint32)ratan2(transformed.vx, transformed.vz);
        vertical = (uint32)transformed.vy;
        depth = (uint32)transformed.vz;
        target_geometry.reverse_yaw = angle;
        if ((sint32)depth < 0)
            depth = 0u - depth;
        angle = (uint32)ratan2((sint32)(0u - vertical), (sint32)depth);
        horizontal = target_geometry.reverse_yaw;
        target_geometry.reverse_pitch = angle;
        if ((sint32)angle < 0)
            angle = 0u - angle;
        target_geometry.reverse_pitch_magnitude = angle;
        if ((sint32)horizontal < 0)
            horizontal = 0u - horizontal;
        target_geometry.reverse_yaw_magnitude = horizontal;
    }
    horizontal = target_geometry.base_yaw;
    vertical = target_geometry.base_pitch;
    if ((sint32)horizontal < 0)
        horizontal = 0u - horizontal;
    if ((sint32)vertical < 0)
        vertical = 0u - vertical;
    target_geometry.yaw_magnitude = horizontal;
    target_geometry.pitch_magnitude = vertical;
}

void game_update_player_control_mode_1(void)
{
    VECTOR up, translation;
    uint32 object, speed, px, py, pz, x, y, z, product_x, product_y, product_z, timer, state;
    sint32 increment;
    FUNCTION_MARKER(0x8007C2D4, "GAME.OVL");
    object = r_u32(0x8003FE74u);
    up.vx = r_s16(object + 0x11Eu);
    up.vy = r_s16(object + 0x124u);
    up.vz = r_s16(object + 0x12Au);
    object_basis_from_vectors((VECTOR *)psx_addr(0x8010AB70u, 12u), &up, object);
    x = r_u32(0x8010AB70u);
    speed = r_u32(0x800EC87Cu);
    product_x = x * speed;
    y = r_u32(0x8010AB74u);
    product_y = y * speed;
    z = r_u32(0x8010AB78u);
    product_z = z * speed;
    px = r_u32(0x800FB410u) + (uint32)((sint32)product_x >> 12);
    w_u32(0x800FB410u, px);
    py = r_u32(0x800FB414u) + (uint32)((sint32)product_y >> 12);
    w_u32(0x800FB414u, py);
    pz = r_u32(0x800FB418u);
    object = r_u32(0x8003FE74u);
    pz += (uint32)((sint32)product_z >> 12);
    w_u32(0x800FB418u, pz);
    w_u32(object + 8u, px);
    w_u32(object + 12u, r_u32(0x800FB414u));
    w_u32(object + 16u, r_u32(0x800FB418u));
    product_x = r_u32(0x8010AB70u) * speed;
    product_y = r_u32(0x8010AB74u) * speed;
    product_z = r_u32(0x8010AB78u) * speed;
    translation.vx = (sint32)product_x >> 13;
    translation.vy = (sint32)product_y >> 13;
    translation.vz = (sint32)product_z >> 13;
    camera_apply_translation_native(&translation);
    camera_set_up(0u - (uint32)up.vx, 0u - (uint32)up.vy, 0u - (uint32)up.vz);
    timer = r_u32(0x80108A40u) - 1u;
    w_u32(0x80108A40u, timer);
    if (timer == 75u)
        game_attach_object_trail(r_u32(0x8003FE74u), 2u);
    if (r_s32(0x80108A40u) <= 0) {
        state = r_u32(0x800F32C8u);
        w_u32(0x800ECEA8u, 3u);
        if (state == 0u)
            camera_state.mode = 3u;
        if (state == 1u)
            camera_state.mode = 4u;
    }
    speed = r_u32(0x800EC87Cu);
    increment = (sint32)speed >> 2;
    if (increment <= 0)
        increment = 1;
    speed += (uint32)increment;
    w_u32(0x800EC87Cu, speed);
    if ((sint32)speed >= 2049)
        w_u32(0x800EC87Cu, 2048u);
}

void game_update_player_control_mode_3(void)
{
    VECTOR up;
    uint32 x, y, z, speed, lateral, product_x, product_y, product_z, lateral_x, lateral_y, lateral_z;
    uint32 object, px, py, pz, timer, state;
    FUNCTION_MARKER(0x8007C504, "GAME.OVL");
    x = r_u32(0x8010AB70u);
    speed = r_u32(0x800EC87Cu);
    product_x = x * speed;
    y = r_u32(0x8010AB74u);
    product_y = y * speed;
    z = r_u32(0x8010AB78u);
    product_z = z * speed;
    lateral = r_u32(0x800EC880u);
    lateral_x = x * lateral;
    object = r_u32(0x8003FE74u);
    up.vx = r_s16(object + 0x11Eu);
    up.vy = r_s16(object + 0x124u);
    up.vz = r_s16(object + 0x12Au);
    lateral_y = y * lateral;
    px = r_u32(0x800FB410u) + (uint32)((sint32)product_x >> 12);
    w_u32(0x800FB410u, px);
    py = r_u32(0x800FB414u) + (uint32)((sint32)product_y >> 12);
    w_u32(0x800FB414u, py);
    pz = r_u32(0x800FB418u) + (uint32)((sint32)product_z >> 12);
    lateral_z = z * lateral;
    w_u32(0x800FB418u, pz);
    x = r_u32(0x8010AB58u) + (uint32)((sint32)lateral_x >> 12);
    w_u32(0x8010AB58u, x);
    y = r_u32(0x8010AB5Cu) + (uint32)((sint32)lateral_y >> 12);
    w_u32(0x8010AB5Cu, y);
    z = r_u32(0x8010AB60u) + (uint32)((sint32)lateral_z >> 12);
    w_u32(0x8010AB60u, z);
    w_u32(object + 8u, px);
    py = r_u32(0x800FB414u);
    w_u32(0x800EC87Cu, speed + 5u);
    w_u32(object + 12u, py);
    timer = r_u32(0x80108A40u);
    pz = r_u32(0x800FB418u);
    w_u32(object + 16u, pz);
    if ((sint32)timer >= 361) {
        w_u32(0x800EC880u, lateral + 5u);
    } else if (video_standard != 0u) {
        if ((sint32)lateral > 0)
            w_u32(0x800EC880u, lateral - 3u);
    } else if ((sint32)lateral > 0) {
        w_u32(0x800EC880u, lateral - 5u);
    }
    timer = r_u32(0x80108A40u) - 1u;
    w_u32(0x80108A40u, timer);
    camera_set_up(0u - (uint32)up.vx, 0u - (uint32)up.vy, 0u - (uint32)up.vz);
    if (r_s32(0x80108A40u) <= 0) {
        state = r_u32(0x800F32C8u);
        w_u32(0x800ECEA8u, 3u);
        if (state == 0u)
            camera_state.mode = 3u;
        if (state == 1u)
            camera_state.mode = 4u;
    }
}

void game_update_player_control_mode_4(void)
{
    VECTOR direction;
    uint32 object, target, x, y, z, dx, dy, dz, ax, ay, az, count, value;
    FUNCTION_MARKER(0x8007C72C, "GAME.OVL");
    object = r_u32(0x80123F44u);
    x = r_u32(object + 8u);
    w_u32(object + 0x234u, 255u);
    w_u32(0x80118A70u, x - 20000u);
    w_u32(0x80118A74u, r_u32(object + 12u) - 20000u);
    z = r_u32(object + 16u);
    target = r_u32(0x80123F68u);
    w_u32(0x80118A78u, z - 20000u);
    x = r_u32(target + 8u);
    dx = x - r_u32(object + 8u);
    y = r_u32(target + 12u);
    y -= r_u32(object + 12u);
    dy = y;
    z = r_u32(target + 16u);
    dz = z - r_u32(object + 16u);
    for (;;) {
        ax = (sint32)dx < 0 ? 0u - dx : dx;
        ay = (sint32)dy < 0 ? 0u - dy : dy;
        az = (sint32)dz < 0 ? 0u - dz : dz;
        if ((sint32)ax < 16384 && (sint32)ay < 16384 && (sint32)az < 16384)
            break;
        dx = (uint32)((sint32)dx >> 1);
        dy = (uint32)((sint32)dy >> 1);
        dz = (uint32)((sint32)dz >> 1);
    }
    direction.vx = (sint32)dx;
    direction.vy = (sint32)dy;
    direction.vz = (sint32)dz;
    vector_normalize(&direction, &direction);
    x = r_u32(0x8010AB58u);
    y = (uint32)direction.vy;
    x += (uint32)(direction.vx >> 5);
    w_u32(0x8010AB58u, x);
    y = (uint32)((sint32)y >> 5);
    value = r_u32(0x8010AB5Cu);
    z = (uint32)direction.vz;
    count = r_u32(0x800ECDB8u);
    w_u32(0x8010AB5Cu, value + y);
    value = r_u32(0x8010AB60u) + (uint32)((sint32)z >> 5);
    w_u32(0x8010AB60u, value);
    if ((sint32)count > 0) {
        ++count;
        w_u32(0x800ECDB8u, count);
        game_process_camera_vector(0x800ECDA8u, count);
        value = r_u32(0x800ECDB8u) << 5;
        if ((sint32)value >= 20001)
            w_u32(0x800ECEA8u, 3u);
    }
    camera_set_position(0x80118A70u);
    camera_set_up(0u, 0xFFFFF000u, 0u);
}

void game_update_player_control_mode_5(void)
{
    VECTOR direction;
    uint32 object, target, x, y, z, dx, dy, dz, ax, ay, az, count, value, random, next, component;
    FUNCTION_MARKER(0x8007C938, "GAME.OVL");
    object = r_u32(0x80123F44u);
    x = r_u32(object + 8u);
    w_u32(object + 0x234u, 255u);
    w_u32(0x80118A70u, x - 100000u);
    w_u32(0x80118A74u, r_u32(object + 12u) - 100000u);
    z = r_u32(object + 16u);
    target = r_u32(0x80123F68u);
    w_u32(0x80118A78u, z - 100000u);
    x = r_u32(target + 8u);
    dx = x - r_u32(object + 8u);
    y = r_u32(target + 12u);
    dy = y - r_u32(object + 12u);
    count = r_u32(0x800ECDBCu);
    z = r_u32(target + 16u);
    dz = z - r_u32(object + 16u);
    ++count;
    w_u32(0x800ECDBCu, count);
    if ((sint32)count < 150) {
        for (;;) {
            ax = (sint32)dx < 0 ? 0u - dx : dx;
            ay = (sint32)dy < 0 ? 0u - dy : dy;
            az = (sint32)dz < 0 ? 0u - dz : dz;
            if ((sint32)ax < 16384 && (sint32)ay < 16384 && (sint32)az < 16384)
                break;
            dx = (uint32)((sint32)dx >> 1);
            dy = (uint32)((sint32)dy >> 1);
            dz = (uint32)((sint32)dz >> 1);
        }
        direction.vx = (sint32)dx;
        direction.vy = (sint32)dy;
        direction.vz = (sint32)dz;
        vector_normalize(&direction, &direction);
        camera_state.render.t[0] = 0;
        x = (uint32)direction.vx;
        camera_state.render.t[1] = 0;
        camera_state.render.t[2] = 0;
        value = r_u32(0x8010AB58u);
        y = (uint32)direction.vy;
        w_u32(0x8010AB58u, value + (x << 1));
        value = r_u32(0x8010AB5Cu);
        z = (uint32)direction.vz;
        w_u32(0x8010AB5Cu, value + (y << 1));
        value = r_u32(0x8010AB60u);
        random = random_streams.scene_seed;
        next = (uint32)((sint32)random >> 1) ^ (random << 3);
        w_u32(0x8010AB60u, value + (z << 1));
        direction.vx = (sint32)((next & 1023u) - 512u);
        random_streams.scene_seed = (uint32)(next);
        random = (uint32)((sint32)next >> 1) ^ (next << 3);
        direction.vy = (sint32)((random & 1023u) - 512u);
        random_streams.scene_seed = (uint32)(random);
        next = (uint32)((sint32)random >> 1) ^ (random << 3);
        random_streams.scene_seed = (uint32)(next);
        direction.vz = (sint32)((next & 1023u) - 512u);
        SetRotMatrix(&camera_state.render);
        SetTransMatrix(&camera_state.render);
        x = r_u32(0x8010AB58u);
        y = r_u32(0x8010AB5Cu);
        z = r_u32(0x8010AB60u);
        game_emit_radial_effect(x, y, z, 10000u, 0x80E080u);
        game_emit_vector_effect_native(0x8010AB58u, &direction, 0x206020u, 9000u);
    } else {
        w_u32(0x800ECDB8u, r_u32(0x800ECDB8u) + 1u);
    }
    if (r_u32(0x800ECDBCu) == 150u) {
        sound_play_sample_pitch(4u, 128u);
        game_set_screen_tint(40u, 128u, 40u);
    }
    object = r_u32(0x80040C94u);
    value = r_u32(0x8010AB58u);
    component = r_u32(object + 8u);
    (void)((sint32)(value - component) >> 2);
    value = r_u32(0x8010AB5Cu);
    component = r_u32(object + 12u);
    (void)((sint32)(value - component) >> 2);
    value = r_u32(0x8010AB60u);
    component = r_u32(object + 16u);
    count = r_u32(0x800ECDB8u);
    (void)((sint32)(value - component) >> 2);
    if ((sint32)count > 0 && (sint32)count >= 251)
        w_u32(0x800ECEA8u, 3u);
    camera_set_position(0x80118A70u);
    camera_set_up(0u, 0xFFFFF000u, 0u);
}
