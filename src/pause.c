#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

typedef void (*PAUSE_CALLBACK)(void);
typedef struct PAUSE_MENU PAUSE_MENU;

typedef struct PAUSE_ENTRY
{
    PAUSE_CALLBACK confirm, cancel;
    PAUSE_MENU *next, *back;
    const char *title, *setting;
    uint8 enabled;
} PAUSE_ENTRY;

struct PAUSE_MENU
{
    uint32 sel, count, transition;
    uint8 mode, depth;
    const char *title;
    PAUSE_CALLBACK enter, input, draw, leave;
    PAUSE_ENTRY entries[5];
};

typedef struct PAUSE_SLIDE
{
    uint32 start_x, start_y, end_x, end_y;
    uint32 x, y, from_x, from_y, to_x, to_y;
} PAUSE_SLIDE;

enum
{
    PAUSE_GRID_ROWS = 18,
    PAUSE_GRID_COLUMNS = 11,
    PAUSE_GRID_COUNT = PAUSE_GRID_ROWS * PAUSE_GRID_COLUMNS
};

typedef struct PAUSE_VERTEX
{
    uint32 x, y;
    uint8 r, g, b;
} PAUSE_VERTEX;

typedef struct PAUSE_STATE
{
    PAUSE_MENU main_menu, exit_menu, audio_menu, briefing_menu;
    PAUSE_MENU *cur, *next;
    PAUSE_SLIDE panel, heading, options;
    uint32 flags, input_enabled, frame, audio_result, adjust_count, wait_frames;
    uint32 voices[2], confirmed, option_color[3];
    PAUSE_VERTEX grid[PAUSE_GRID_COUNT];
    uint32 grid_fade;
    uint32 grid_start[3], grid_end[3], grid_steps;
} PAUSE_STATE;

typedef struct PAUSE_PREVIEW
{
    MATRIX view, rot;
    VECTOR camera, pos;
    SVECTOR vertices[256];
    XY scr[256];
    sint16 depth[256];
    uint16 flags[85];
} PAUSE_PREVIEW;

static PAUSE_PREVIEW pause_preview;

static void pause_prepare_scene(void);
static void pause_draw_grid_background(void);
static void pause_draw_ship_preview(void);
static void pause_init_grid(void);
static void pause_render_warp_grid(uint32 fade, uint32 base_r, uint32 tex_depth);
static void pause_draw_warp_grid(void);
static void pause_draw_option(uint32 x, uint32 y, uint32 sel, const PAUSE_ENTRY *entry);
static void pause_draw_options_for_menu(PAUSE_MENU *menu);
static void pause_draw_heading_for_menu(PAUSE_MENU *menu);
static void pause_draw_panel_for_menu(PAUSE_MENU *menu);
static void pause_draw_setting_row(uint32 idx, uint32 x, uint32 y, uint32 sel);
static uint32 pause_count_menu_entries(void);
static void pause_init_selection(PAUSE_MENU *menu);
static void pause_run_menu(void);
static void pause_draw_frame(uint32 mode);
static void pause_leave_main(void);
static void pause_begin_menu_transition(void);
static void pause_enter_main(void);
static void pause_move_selection(uint32 input, PAUSE_MENU *menu);
static void pause_update_selection(void);
static void pause_handle_menu_input(void);
static void pause_swap_menu_geometry(void);
static void pause_swap_menu_return_geometry(void);
static void pause_request_mission_exit(void);
static void pause_draw_heading(void);
static void pause_draw_menu(void);
static void pause_draw_options(void);
static void pause_draw_panel(void);
static void pause_leave_audio(void);
static void pause_draw_settings(void);
static void pause_start_options_slide(void);
static void pause_enter_quit(void);
static void pause_enter_audio(void);
static void pause_update_settings(void);
static void pause_draw_briefing(void);
static void pause_enter_briefing(void);
static void pause_leave_briefing(void);

static const uint8 pause_panel_colors[2][3] = {
    {0, 32, 64},
    {0, 32, 96},
};
static PAUSE_STATE pause_state;

static void pause_leave_quit_noop(void)
{
    FUNCTION_MARKER(0x80087F44, "GAME.OVL");
    /* Original body returns without an operation */
}

void pause_reset(void)
{
    memset(&pause_state, 0, sizeof(pause_state));
    pause_state.option_color[0] = 144;
    pause_state.option_color[1] = 144;
    pause_state.option_color[2] = 144;
    pause_state.panel = (PAUSE_SLIDE){0, 258, 0, 206};
    pause_state.heading = (PAUSE_SLIDE){0, (uint32)-10, 0, 42};
    pause_state.options = (PAUSE_SLIDE){528, 53, 368, 53};
    pause_state.main_menu = (PAUSE_MENU){
        0,
        0,
        0,
        60,
        0,
        "PAUSE",
        pause_enter_main,
        pause_handle_menu_input,
        pause_draw_menu,
        pause_leave_main,
        {
          {pause_swap_menu_geometry, pause_swap_menu_geometry, NULL, &pause_state.main_menu, "Continue", NULL, 1},
          {pause_swap_menu_geometry, pause_swap_menu_return_geometry, &pause_state.briefing_menu, &pause_state.main_menu, "Mission Brief", NULL, 1},
          {pause_swap_menu_return_geometry, pause_swap_menu_return_geometry, &pause_state.audio_menu, &pause_state.main_menu, "Audio", NULL, 1},
          {pause_swap_menu_geometry, pause_swap_menu_return_geometry, &pause_state.exit_menu, &pause_state.main_menu, "Quit", NULL, 1},
          }
    };
    pause_state.exit_menu = (PAUSE_MENU){
        0,
        0,
        0,
        60,
        1,
        "QUIT",
        pause_enter_quit,
        pause_handle_menu_input,
        pause_draw_menu,
        pause_leave_quit_noop,
        {
          {pause_swap_menu_geometry, pause_swap_menu_return_geometry, &pause_state.main_menu, &pause_state.main_menu, "No", NULL, 1},
          {pause_request_mission_exit, pause_swap_menu_return_geometry, NULL, &pause_state.main_menu, "Yes", NULL, 1},
          }
    };
    pause_state.audio_menu = (PAUSE_MENU){
        0,
        0,
        0,
        60,
        1,
        "AUDIO",
        pause_enter_audio,
        pause_update_settings,
        pause_draw_settings,
        pause_leave_audio,
        {
          {pause_swap_menu_return_geometry, pause_swap_menu_return_geometry, &pause_state.main_menu, &pause_state.main_menu, "Music Volume", "MUSIC VOLUME", 1},
          {pause_swap_menu_return_geometry, pause_swap_menu_return_geometry, &pause_state.main_menu, &pause_state.main_menu, "SFX Volume", "SFX VOLUME", 1},
          {pause_swap_menu_return_geometry, pause_swap_menu_return_geometry, &pause_state.main_menu, &pause_state.main_menu, "Speech Volume", "SPEECH VOLUME", 1},
          }
    };
    pause_state.briefing_menu = (PAUSE_MENU){
        0,
        0,
        0,
        60,
        1,
        "MISSION BRIEF",
        pause_enter_briefing,
        pause_handle_menu_input,
        pause_draw_briefing,
        pause_leave_briefing,
        {
          {pause_swap_menu_return_geometry, pause_swap_menu_return_geometry, &pause_state.main_menu, &pause_state.briefing_menu, "Continue", NULL, 1},
          }
    };
    memset(&pause_preview, 0, sizeof(pause_preview));
}

static void pause_prepare_scene(void)
{
    uint32 radius, row, column, latitude, longitude, latitude_c, longitude_s, longitude_c, product, ring_radius;
    SVECTOR *vertex;
    FUNCTION_MARKER(0x8008B874, "GAME.OVL");
    pause_preview.camera.vx = 0;
    pause_preview.camera.vy = 0;
    pause_preview.camera.vz = 0;
    matrix_set_identity(&pause_preview.view);
    radius = 0x3624;
    pause_preview.pos.vx = -9000;
    pause_preview.pos.vy = 0;
    pause_preview.pos.vz = 0xA7F8;
    matrix_set_identity(&pause_preview.rot);
    light_set_dir(0, pause_preview.view.m[2][0], pause_preview.view.m[2][1], pause_preview.view.m[2][2]);
    if (video_standard != 0)
        radius = 0x2F60;
    latitude = 0 - 1024u;
    for (row = 0; row < 16; ++row)
    {
        longitude = 0;
        for (column = 0; column < 16; ++column)
        {
            latitude_c = rcos((sint32)latitude);
            longitude_s = rsin((sint32)longitude);
            product = radius * latitude_c;
            ring_radius = (sint32)product >> 12;
            product = ring_radius * longitude_s;
            vertex = &pause_preview.vertices[row * 16 + column];
            vertex->vx = (sint16)((sint32)product >> 12);
            product = radius * rsin((sint32)latitude);
            vertex->vy = (sint16)((sint32)product >> 12);
            latitude_c = rcos((sint32)latitude);
            longitude_c = rcos((sint32)longitude);
            product = radius * latitude_c;
            ring_radius = (sint32)product >> 12;
            product = ring_radius * longitude_c;
            vertex->vz = (sint16)((sint32)product >> 12);
            longitude += 256;
        }
        latitude += 136;
    }
}

static void pause_draw_grid_background(void)
{
    DR_MODE *draw_mode;
    VECTOR pos;
    SVECTOR angles;
    MATRIX step_rot, rotated = {0}, scaled = {0};
    sint32 scr[3], depths[3], flags, proj, last_depth;
    uint32 camera_y, camera_z, z;
    uint32 shift, batch, batch_idx, row, column, vertex, neighbor, packet, coord;
    uint32 *ot;
    uint16 page;
    LINE_F2 *line;
    FUNCTION_MARKER(0x8008BA28, "GAME.OVL");
    camera_y = pause_preview.camera.vy;
    camera_z = pause_preview.camera.vz;
    pos.vx = ((uint32)pause_preview.pos.vx) - ((uint32)pause_preview.camera.vx);
    z = pause_preview.pos.vz;
    pos.vy = pause_preview.pos.vy - camera_y;
    pos.vz = z - camera_z;
    ApplyMatrixLV(&pause_preview.view, &pos, &pos);
    shift = 0;
    for (;;)
    {
        if ((sint32)((sint32)(uint32)pos.vx < 0 ? 0u - pos.vx : (uint32)pos.vx) < 16385 && (sint32)((sint32)(uint32)pos.vy < 0 ? 0u - pos.vy : (uint32)pos.vy) < 16385 && (sint32)((sint32)(uint32)pos.vz < 0 ? 0u - pos.vz : (uint32)pos.vz) < 16385)
            break;
        ++shift;
        pos.vx >>= 1;
        pos.vy >>= 1;
        pos.vz >>= 1;
    }
    memcpy(camera_state.view.m, pause_preview.view.m, sizeof(camera_state.view.m));
    camera_state.view.m[0][0] = (sint16)(camera_state.view.m[0][0] * 8 / 5);
    camera_state.view.m[0][1] = (sint16)(camera_state.view.m[0][1] * 8 / 5);
    camera_state.view.m[0][2] = (sint16)(camera_state.view.m[0][2] * 8 / 5);
    angles.vx = 4;
    angles.vy = 0;
    angles.vz = 4;
    RotMatrix(&angles, &step_rot);
    MulMatrix0(&pause_preview.rot, &step_rot, &rotated);
    memcpy(pause_preview.rot.m, rotated.m, sizeof(rotated.m));
    matrix_normalize_rot(&pause_preview.rot);
    matrix_shift(&rotated, &scaled, shift);
    MulMatrix0(&camera_state.view, &scaled, &rotated);
    step_rot.t[0] = pos.vx;
    step_rot.t[1] = pos.vy;
    step_rot.t[2] = pos.vz;
    SetRotMatrix(&rotated);
    SetTransMatrix(&step_rot);
    for (batch = 0; batch < 85; ++batch)
    {
        gte_project3_full_depth(&pause_preview.vertices[batch * 3], scr, depths, &flags);
        for (batch_idx = 0; batch_idx < 3; ++batch_idx)
        {
            pause_preview.scr[batch * 3 + batch_idx].xy = scr[batch_idx];
        }
        for (batch_idx = 0; batch_idx < 3; ++batch_idx)
        {
            pause_preview.depth[batch * 3 + batch_idx] = (sint16)depths[batch_idx];
        }
        pause_preview.flags[batch] = (uint16)((uint32)flags >> 12);
    }
    last_depth = RotTransPers(&pause_preview.vertices[255], &scr[0], &proj, &flags);
    pause_preview.scr[255].xy = scr[0];
    pause_preview.depth[255] = (sint16)((uint32)last_depth << 2);
    for (row = 0; row < 16; ++row)
    {
        for (column = 0; column < 16; ++column)
        {
            vertex = row * 16 + column;
            if (pause_preview.depth[vertex] < 101)
                continue;
            packet = render_state.list->used;
            line = render_packet_at(render_state.list, packet, sizeof(*line));
            line->rgbc.rgbc = 0x2000;
            coord = (uint16)pause_preview.scr[vertex].x;
            line->p[0].x = (sint16)coord;
            coord = (uint16)pause_preview.scr[vertex].y;
            line->p[0].y = (sint16)coord;
            neighbor = row * 16 + (column + 1 & 15);
            coord = (uint16)pause_preview.scr[neighbor].x;
            line->p[1].x = (sint16)coord;
            coord = (uint16)pause_preview.scr[neighbor].y;
            line->p[1].y = (sint16)coord;
            setLineF2(line);
            SetSemiTrans(line, 1);
            ot = hd_active() ? NULL : render_state.active->ot;
            render_enqueue(hd_active() ? NULL : ot + 3, line, LAYER_INTERFACE);
            if (hd_active())
                hd_polygon(LAYER_INTERFACE, hd_project_vector(&pause_preview.vertices[vertex]), hd_project_vector(&pause_preview.vertices[neighbor]), (HD_POINT){0}, (HD_POINT){0});
            packet += 64;
            render_state.list->used = packet;
            if (row + 1 >= 16)
                continue;
            line = render_packet_at(render_state.list, packet, sizeof(*line));
            line->rgbc.rgbc = 0x2000;
            coord = (uint16)pause_preview.scr[vertex].x;
            line->p[0].x = (sint16)coord;
            coord = (uint16)pause_preview.scr[vertex].y;
            line->p[0].y = (sint16)coord;
            neighbor = (row + 1) * 16 + column;
            coord = (uint16)pause_preview.scr[neighbor].x;
            line->p[1].x = (sint16)coord;
            coord = (uint16)pause_preview.scr[neighbor].y;
            line->p[1].y = (sint16)coord;
            setLineF2(line);
            SetSemiTrans(line, 1);
            ot = hd_active() ? NULL : render_state.active->ot;
            render_enqueue(hd_active() ? NULL : ot + 3, line, LAYER_INTERFACE);
            if (hd_active())
                hd_polygon(LAYER_INTERFACE, hd_project_vector(&pause_preview.vertices[vertex]), hd_project_vector(&pause_preview.vertices[neighbor]), (HD_POINT){0}, (HD_POINT){0});
            render_state.list->used = packet + 64;
        }
    }
    page = GetTPage(tex_atlas[409].depth, 1, tex_atlas[409].x, tex_atlas[409].y);
    packet = render_state.list->used;
    draw_mode = render_packet_at(render_state.list, packet, sizeof(*draw_mode));
    SetDrawMode(draw_mode, 0, 1, page, NULL);
    ot = hd_active() ? NULL : render_state.active->ot;
    render_enqueue(hd_active() ? NULL : ot + 3, draw_mode, LAYER_INTERFACE);
    render_state.list->used = packet + 12;
    pause_draw_ship_preview();
}

static void pause_draw_ship_preview(void)
{
    const MODEL_GEOMETRY *mesh;
    VECTOR offset = {0}, pos;
    MATRIX translation, scaled = {0}, combined = {0}, object_light = {0};
    uint32 craft_idx, scale;
    GAME_OBJECT *preview;
    uint32 shift, products[9], matrix_idx, flags, prev_flags;
    sint32 model_idx;
    FUNCTION_MARKER(0x8008BF84, "GAME.OVL");
    craft_idx = game_flight.craft_idx;
    scale = 0;
    switch (craft_idx)
    {
        case 0u:
        case 6u:
            scale = 0xB00;
            break;
        case 1u:
        case 2u:
            scale = 0x1300;
            break;
        case 3u:
            scale = 0xC00;
            break;
        case 4u:
            scale = 0xD00;
            break;
        case 5u:
            offset.vz = -7000;
            scale = 0xE00;
            break;
        case 7u:
        case 8u:
        case 9u:
            scale = 0x1500;
            break;
    }
    if (video_standard != 0)
        scale -= (uint32)((sint32)scale >> 3);
    ApplyMatrixLV(&pause_preview.rot, &offset, &offset);
    pos.vx = ((uint32)pause_preview.pos.vx) - ((uint32)pause_preview.camera.vx) + (uint32)offset.vx;
    pos.vy = ((uint32)pause_preview.pos.vy) - ((uint32)pause_preview.camera.vy) + (uint32)offset.vy;
    pos.vz = ((uint32)pause_preview.pos.vz) - ((uint32)pause_preview.camera.vz) + (uint32)offset.vz;
    ApplyMatrixLV(&pause_preview.view, &pos, &pos);
    shift = 0;
    for (;;)
    {
        if ((sint32)((sint32)(uint32)pos.vx < 0 ? 0u - pos.vx : (uint32)pos.vx) < 16385 && (sint32)((sint32)(uint32)pos.vy < 0 ? 0u - pos.vy : (uint32)pos.vy) < 16385 && (sint32)((sint32)(uint32)pos.vz < 0 ? 0u - pos.vz : (uint32)pos.vz) < 16385)
            break;
        ++shift;
        pos.vx >>= 1;
        pos.vy >>= 1;
        pos.vz >>= 1;
    }
    translation.t[0] = pos.vx;
    translation.t[1] = pos.vy;
    translation.t[2] = pos.vz;
    matrix_shift(&pause_preview.rot, &scaled, shift);
    for (matrix_idx = 0; matrix_idx < 8; ++matrix_idx)
    {
        products[matrix_idx] = scaled.m[matrix_idx / 3][matrix_idx % 3] * scale;
    }
    scaled.m[0][0] = (sint16)((sint32)products[0] >> 12);
    scaled.m[0][1] = (sint16)((sint32)products[1] >> 12);
    products[8] = scaled.m[2][2] * scale;
    for (matrix_idx = 2; matrix_idx < 9; ++matrix_idx)
    {
        scaled.m[matrix_idx / 3][matrix_idx % 3] = (sint16)((sint32)products[matrix_idx] >> 12);
    }
    MulMatrix0(&camera_state.view, &scaled, &combined);
    MulMatrix0(&lighting.dir_matrix, &pause_preview.rot, &object_light);
    SetRotMatrix(&combined);
    SetLightMatrix(&object_light);
    SetTransMatrix(&translation);
    flags = object_pool.player->render.flags;
    mesh_draw_state.depth_mode = 0xFFFFFFFF;
    mesh_draw_state.prim_flags = (flags & 4) != 0 ? 0x01000000 : 0;
    if (mesh_draw_state.next_semitransparency != 0)
    {
        mesh_draw_state.prim_flags |= 0x02000000;
    }
    preview = object_pool.player_view;
    craft_idx = game_flight.craft_idx;
    prev_flags = object_pool.player->render.flags;
    model_idx = game_flight.craft_models[craft_idx];
    mesh_draw_state.cull_backfaces = object_pool.player->render.flags & 2;
    preview->model_idx = model_idx;
    model_idx = game_flight.craft_models[craft_idx];
    XASSERT((uint32)model_idx < MODEL_CAPACITY);
    mesh = &model_table.recs[(uint32)model_idx].mesh;
    mesh_draw_state.next_semitransparency = prev_flags >> 12 & 2;
    preview->mesh = mesh;
    if (hd_active())
        hd_preview(mesh, &pause_preview.rot, &pos, scale >> shift, preview->render.color);
    else
        object_draw_prims(preview);
}

static void pause_init_grid(void)
{
    uint32 row, column;
    FUNCTION_MARKER(0x8008A2A4, "GAME.OVL");
    for (row = 0; row < PAUSE_GRID_ROWS; ++row)
    {
        for (column = 0; column < PAUSE_GRID_COLUMNS; ++column)
        {
            PAUSE_VERTEX *vertex = &pause_state.grid[row * PAUSE_GRID_COLUMNS + column];
            vertex->y = column * 32 - 42;
            vertex->x = row * 32 - 32;
        }
    }
}

static void pause_render_warp_grid(uint32 fade, uint32 base_r, uint32 tex_depth)
{
    uint32 base[3], start_color[3], end_color[3], product, row, column, channel, corner_idx, grid_y;
    uint32 scaled_x, shifted_x, end_dist_sq, start_falloff, end_falloff;
    uint32 packet, shifted_y, tex_x, packet_offset, next_fade, width;
    uint32 cell_x, cell_y;
    uint32 *ot;
    uint16 clut, page;
    FUNCTION_MARKER(0x8008A324, "GAME.OVL");
    base[0] = (sint32)(fade * base_r) / 32;
    base[1] = (sint32)(fade * 16) / 32;
    base[2] = (sint32)(fade * 16) / 32;
    for (column = 0; column < PAUSE_GRID_COLUMNS; ++column)
    {
        for (row = 0; row < PAUSE_GRID_ROWS; ++row)
        {
            PAUSE_VERTEX *vertex = &pause_state.grid[row * PAUSE_GRID_COLUMNS + column];
            scaled_x = (sint32)(vertex->x * 160) >> 8;
            grid_y = vertex->y;
            start_falloff = 176u - ((sint32)(scaled_x * scaled_x + grid_y * grid_y) >> 8);
            if ((sint32)start_falloff < 0)
                start_falloff = 0;
            shifted_x = (sint32)((vertex->x - 512) * 160) >> 8;
            end_dist_sq = shifted_x * shifted_x;
            for (channel = 0; channel < 3; ++channel)
            {
                product = pause_state.grid_start[channel] * start_falloff;
                start_color[channel] = (sint32)product >> 8;
            }
            shifted_y = grid_y - 245;
            end_dist_sq += shifted_y * shifted_y;
            end_falloff = 176u - ((sint32)end_dist_sq >> 8);
            if ((sint32)end_falloff < 0)
                end_falloff = 0;
            for (channel = 0; channel < 3; ++channel)
            {
                product = pause_state.grid_end[channel] * end_falloff;
                end_color[channel] = (sint32)product >> 8;
            }
            vertex->r = (uint8)(base[0] + start_color[0] + end_color[0]);
            vertex->g = (uint8)(base[1] + start_color[1] + end_color[1]);
            vertex->b = (uint8)(base[2] + start_color[2] + end_color[2]);
        }
    }
    for (column = 0; column < PAUSE_GRID_COLUMNS; ++column)
    {
        for (row = 0; row < PAUSE_GRID_ROWS; ++row)
        {
            uint32 cell = row * PAUSE_GRID_COLUMNS + column;
            PAUSE_VERTEX *vertex = &pause_state.grid[cell];
            POLY_GT4 *poly;

            packet = render_state.list->used;
            poly = (POLY_GT4 *)render_packet_at(render_state.list, packet, sizeof(*poly));
            setPolyGT4(poly);
            tex_x = (uint16)tex_atlas[241].x;
            poly->p[0].uv.u = (uint8)((tex_x & 63) << (2 - tex_depth & 31));
            poly->p[0].uv.v = (uint8)tex_atlas[241].y;
            poly->p[2].uv.u = poly->p[0].uv.u;
            width = (uint8)tex_atlas[241].width;
            poly->p[1].uv.u = (uint8)(poly->p[0].uv.u + width * 2 - 1);
            poly->p[1].uv.v = poly->p[0].uv.v;
            poly->p[2].uv.v = (uint8)(poly->p[0].uv.v + (uint8)tex_atlas[241].height);
            poly->p[3].uv.u = poly->p[1].uv.u;
            poly->p[3].uv.v = poly->p[2].uv.v;
            clut = GetClut((sint32)((uint32)tex_atlas[241].clut_x), (sint32)((uint32)tex_atlas[241].clut_y));
            poly->p[0].attr = clut;
            page = GetTPage((sint32)((uint32)tex_atlas[241].depth), 0, (sint32)((uint32)tex_atlas[241].x), (sint32)((uint32)tex_atlas[241].y));
            poly->p[1].attr = page;
            cell_x = vertex->x;
            cell_y = vertex->y;
            if ((pause_state.frame & 1) != 0)
            {
                vertex->y = cell_y - 1;
                if ((sint32)(column * 32) >= (sint32)vertex->y)
                    vertex->y = (column + 1) * 32;
            }
            // keep the packet reservation when a corner lies beyond the color table
            if (cell + PAUSE_GRID_COLUMNS + 1 < PAUSE_GRID_COUNT)
            {
                const PAUSE_VERTEX *corners[4] = {vertex, vertex + PAUSE_GRID_COLUMNS, vertex + 1, vertex + PAUSE_GRID_COLUMNS + 1};
                for (corner_idx = 0; corner_idx < 4; ++corner_idx)
                {
                    POINT_CT *point = &poly->p[corner_idx];
                    const PAUSE_VERTEX *corner = corners[corner_idx];
                    point->xy.x = (sint16)(cell_x + (corner_idx & 1) * 32);
                    point->xy.y = (sint16)(cell_y + (corner_idx >> 1) * 32);
                    point->rgbc.r = corner->r;
                    point->rgbc.g = corner->g;
                    point->rgbc.b = corner->b;
                }
                ot = hd_active() ? NULL : render_state.active->ot;
                render_enqueue(hd_active() ? NULL : ot + 4000, poly, LAYER_SKY);
            }
            packet_offset = render_state.list->used;
            render_state.list->used = packet_offset + 52;
        }
    }
    next_fade = pause_state.grid_fade + 1;
    pause_state.grid_fade = next_fade;
    if ((sint32)next_fade >= 23)
        pause_state.grid_fade = 22;
}

static void pause_draw_warp_grid(void)
{
    FUNCTION_MARKER(0x8008A30C, "GAME.OVL");
    pause_render_warp_grid(pause_state.grid_fade, 16, tex_atlas[241].depth);
}

static void pause_draw_spr(uint32 packet, uint32 bucket, const ATLAS_ENTRY *tex, uint32 x, uint32 y, sint32 width, uint8 shade)
{
    SPRT *spr = render_packet_at(render_state.list, packet, sizeof(*spr));
    uint32 shift = 2 - tex->depth & 31;
    setSprt(spr);
    spr->p[0].xy.x = (sint16)x;
    spr->p[0].xy.y = (sint16)y;
    spr->p[0].uv.u = (uint8)(((uint16)tex->x & 63u) << shift);
    spr->p[0].uv.v = (uint8)tex->y;
    spr->w = (sint16)width;
    spr->h = tex->height;
    spr->p[0].attr = GetClut(tex->clut_x, tex->clut_y);
    spr->rgbc.r = shade;
    spr->rgbc.g = shade;
    spr->rgbc.b = shade;
    render_enqueue(hd_active() ? NULL : render_state.active->ot + bucket, spr, LAYER_TEXT);
}

static void pause_draw_tile(uint32 packet, uint32 x, uint32 y, uint32 width, uint32 height, const uint8 color[3])
{
    TILE *tile = render_packet_at(render_state.list, packet, sizeof(*tile));
    setTile(tile);
    tile->rgbc.r = color[0];
    tile->rgbc.g = color[1];
    tile->rgbc.b = color[2];
    tile->p[0].x = (sint16)x;
    tile->p[0].y = (sint16)y;
    tile->w = (sint16)width;
    tile->h = (sint16)height;
    render_enqueue(hd_active() ? NULL : render_state.active->ot + 5, tile, LAYER_INTERFACE);
}

static void pause_set_tex_mode(uint32 packet, uint32 bucket, const ATLAS_ENTRY *tex)
{
    DR_MODE *mode = render_packet_at(render_state.list, packet, sizeof(*mode));
    uint16 page = GetTPage(tex->depth, 1, tex->x, tex->y);
    SetDrawMode(mode, 0, 1, page, NULL);
    render_enqueue(hd_active() ? NULL : render_state.active->ot + bucket, mode, LAYER_TEXT);
}

static void pause_draw_strip(uint32 packet, const ATLAS_ENTRY *tex, sint16 spr_depth, uint32 x, uint32 y, uint32 width, uint8 r, uint8 g, uint8 b)
{
    POLY_FT4 *poly = render_packet_at(render_state.list, packet, sizeof(*poly));
    // the strip inherits the preceding sprite's UV shift
    uint8 u = (uint8)(((uint16)tex->x & 63u) << (2 - (uint32)spr_depth & 31));
    uint8 v = (uint8)tex->y;
    uint8 right = (uint8)(u + (uint8)tex->advance - 1);
    uint8 bottom = (uint8)(v + (uint8)tex->height);
    setPolyFT4(poly);
    poly->p[0].uv.u = u;
    poly->p[0].uv.v = v;
    poly->p[1].uv.u = right;
    poly->p[1].uv.v = v;
    poly->p[2].uv.u = u;
    poly->p[2].uv.v = bottom;
    poly->p[3].uv.u = right;
    poly->p[3].uv.v = bottom;
    poly->p[0].xy.x = (sint16)x;
    poly->p[0].xy.y = (sint16)y;
    poly->p[1].xy.x = (sint16)(x + width);
    poly->p[1].xy.y = (sint16)y;
    poly->p[2].xy.x = (sint16)x;
    poly->p[2].xy.y = (sint16)(y + (uint16)tex->height);
    poly->p[3].xy.x = poly->p[1].xy.x;
    poly->p[3].xy.y = poly->p[2].xy.y;
    poly->p[0].attr = GetClut(tex->clut_x, tex->clut_y);
    poly->p[1].attr = GetTPage(tex->depth, 0, tex->x, tex->y);
    poly->rgbc.r = r;
    poly->rgbc.g = g;
    poly->rgbc.b = b;
    render_enqueue(hd_active() ? NULL : render_state.active->ot, poly, LAYER_TEXT);
}

static void pause_draw_button(uint32 packet, uint32 x, uint32 y, const ATLAS_ENTRY *left, const ATLAS_ENTRY *middle, const ATLAS_ENTRY *right, uint8 shade, uint32 set_pages)
{
    uint32 left_width = (uint16)left->advance;
    uint32 right_width = (uint16)right->advance;
    pause_draw_spr(packet, 0, left, x, y, left->advance, shade);
    if (set_pages)
    {
        pause_set_tex_mode(render_state.list->used, 0, left);
        render_state.list->used += (uint32)sizeof(DR_MODE);
    }
    pause_draw_spr(packet + (uint32)sizeof(SPRT), 0, right, x + 131 - right_width, y, right->advance, shade);
    if (set_pages)
    {
        pause_set_tex_mode(render_state.list->used, 0, right);
        render_state.list->used += (uint32)sizeof(DR_MODE);
    }
    pause_draw_strip(packet + 2 * (uint32)sizeof(SPRT), middle, right->depth, x + left_width, y, 131 - left_width - right_width, (uint8)pause_state.option_color[0], (uint8)pause_state.option_color[1], (uint8)pause_state.option_color[2]);
}

static void pause_draw_option(uint32 x, uint32 y, uint32 sel, const PAUSE_ENTRY *entry)
{
    uint32 packet;
    uint8 shade = 128;
    const ATLAS_ENTRY *left_tex, *middle_tex, *right_tex;
    FUNCTION_MARKER(0x80088550, "GAME.OVL");
    if (sel != 0)
    {
        left_tex = &tex_atlas[232];
        middle_tex = left_tex + 1;
        right_tex = left_tex + 4;
        draw_color.r = 128;
        draw_color.g = 128;
        draw_color.b = 128;
    }
    else
    {
        left_tex = &tex_atlas[229];
        middle_tex = left_tex + 1;
        right_tex = left_tex + 6;
        draw_color.r = 112;
        draw_color.g = 32;
        draw_color.b = 0;
    }
    if (!entry->enabled)
    {
        shade = 18;
        draw_color.r = 18;
        draw_color.g = 18;
        draw_color.b = 18;
        pause_state.option_color[0] = 18;
        pause_state.option_color[1] = 18;
        pause_state.option_color[2] = 18;
    }
    packet = render_state.list->used;
    game_font.x = x + 4;
    game_font.y = y + 1;
    // reserve the button before the font advances the same cursor
    render_state.list->used += 2 * (uint32)sizeof(SPRT) + (uint32)sizeof(POLY_FT4);
    font_draw_cur(entry->title);
    pause_draw_button(packet, x, y, left_tex, middle_tex, right_tex, shade, 0);
    pause_state.option_color[0] = 144;
    pause_state.option_color[1] = 144;
    pause_state.option_color[2] = 144;
}

static void pause_draw_options_for_menu(PAUSE_MENU *menu)
{
    PAUSE_SLIDE *geometry;
    const PAUSE_ENTRY *entry;
    uint32 count, packet, anchor_x;
    uint32 idx, row_offset, target, delta, mag, prev_x, prev_y, remaining;
    FUNCTION_MARKER(0x8008895C, "GAME.OVL");
    geometry = &pause_state.options;
    if (menu->count == 0)
        return;
    packet = render_state.list->used;
    anchor_x = geometry->x;
    render_state.list->used += 2 * (uint32)sizeof(SPRT) + (uint32)sizeof(POLY_FT4);
    pause_draw_button(packet, anchor_x, 26, &tex_atlas[409], &tex_atlas[410], &tex_atlas[411], 128, 1);
    draw_color.r = 64;
    draw_color.g = 64;
    draw_color.b = 64;
    game_font.bank = 242;
    game_font.x = anchor_x + 74;
    game_font.y = 34;
    font_draw_cur("Colony Wars");
    menu = pause_state.cur;
    game_font.bank = 84;
    count = menu->count;
    entry = menu->entries;
    idx = 0;
    row_offset = 0;
    if ((sint32)count > 0)
    {
        do
        {
            menu = pause_state.cur;
            pause_draw_option(anchor_x, 62 + row_offset, idx == menu->sel, entry);
            menu = pause_state.cur;
            count = menu->count;
            ++idx;
            ++entry;
            row_offset += 16;
        } while ((sint32)idx < (sint32)count);
    }
    menu = pause_state.cur;
    if ((menu->transition & 4) == 0)
        return;
    target = geometry->to_x;
    delta = target - geometry->from_x;
    mag = (sint32)delta < 0 ? 0 - delta : delta;
    prev_x = geometry->x;
    prev_y = geometry->y;
    remaining = target - prev_x;
    if ((sint32)remaining < 0)
        remaining = 0 - remaining;
    if ((sint32)remaining < (sint32)mag / 15)
        geometry->x = target;
    else
        geometry->x = prev_x + (sint32)delta / 15;
    target = geometry->to_y;
    delta = target - geometry->from_y;
    mag = (sint32)delta < 0 ? 0 - delta : delta;
    remaining = target - geometry->y;
    if ((sint32)remaining < 0)
        remaining = 0 - remaining;
    if ((sint32)remaining < (sint32)mag / 15)
        geometry->y = target;
    else
        geometry->y += (uint32)((sint32)delta / 15);
    if (geometry->x != prev_x)
        return;
    if (geometry->y != prev_y)
        return;
    menu = pause_state.cur;
    menu->transition ^= 4;
}

static void pause_advance_panel_slide(PAUSE_SLIDE *geometry, uint32 transition_bit)
{
    PAUSE_MENU *menu;
    uint32 target, delta, prev_x, prev_y, mag, remaining;
    target = geometry->end_x;
    delta = target - geometry->start_x;
    mag = (sint32)delta < 0 ? 0 - delta : delta;
    prev_x = geometry->x;
    prev_y = geometry->y;
    remaining = geometry->to_x - prev_x;
    if ((sint32)remaining < 0)
        remaining = 0 - remaining;
    if ((sint32)remaining < (sint32)mag / 15)
        geometry->x = target;
    else
        geometry->x = prev_x + (sint32)delta / 15;
    target = geometry->end_y;
    delta = target - geometry->start_y;
    mag = (sint32)delta < 0 ? 0 - delta : delta;
    remaining = geometry->to_y - geometry->y;
    if ((sint32)remaining < 0)
        remaining = 0 - remaining;
    if ((sint32)remaining < (sint32)mag / 15)
        geometry->y = target;
    else
        geometry->y += (uint32)((sint32)delta / 15);
    if (geometry->x != prev_x)
        return;
    if (geometry->y != prev_y)
        return;
    menu = pause_state.cur;
    menu->transition ^= transition_bit;
}

static void pause_draw_heading_for_menu(PAUSE_MENU *menu)
{
    PAUSE_SLIDE *geometry;
    uint32 anchor_x, anchor_y, packet;
    const ATLAS_ENTRY *edge = &tex_atlas[408];
    FUNCTION_MARKER(0x80089918, "GAME.OVL");
    geometry = &pause_state.heading;
    anchor_y = geometry->y;
    anchor_x = geometry->x;
    if (video_standard != 0)
        anchor_y += (uint32)((sint32)anchor_y >> 4);
    draw_color.r = 112;
    draw_color.g = 32;
    game_font.bank = 0;
    game_font.x = 40;
    draw_color.b = 0;
    game_font.y = anchor_y - 25;
    font_draw_cur(menu->title);
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(SPRT) + (uint32)sizeof(TILE);
    pause_draw_spr(packet, 5, edge, 267, anchor_y - 25, edge->advance, 128);
    pause_set_tex_mode(render_state.list->used, 5, edge);
    render_state.list->used += (uint32)sizeof(DR_MODE);
    pause_draw_tile(packet + (uint32)sizeof(SPRT), 33, anchor_y - 25, 234, 24, pause_panel_colors[1]);
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(TILE);
    pause_draw_tile(packet, 0, anchor_y - 64, anchor_x + 512, 64, pause_panel_colors[0]);
    menu = pause_state.cur;
    if ((menu->transition & 1) == 0)
        return;
    pause_advance_panel_slide(geometry, 1);
}

static void pause_draw_panel_for_menu(PAUSE_MENU *menu)
{
    PAUSE_SLIDE *geometry;
    uint32 anchor_x, anchor_y, left_end, right_start, packet, transition, width, height;
    const ATLAS_ENTRY *left = &tex_atlas[412], *right = &tex_atlas[413];
    const ATLAS_ENTRY *select_icon = &tex_atlas[417], *back_icon = &tex_atlas[416];
    FUNCTION_MARKER(0x80088F98, "GAME.OVL");
    geometry = &pause_state.panel;
    anchor_y = geometry->y;
    anchor_x = geometry->x;
    if (video_standard != 0)
        anchor_y += (uint32)((sint32)anchor_y >> 4);
    width = (uint16)left->advance;
    height = (uint16)left->height;
    left_end = anchor_x + 151;
    right_start = anchor_x + width * 2 + 372;
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(TILE);
    pause_draw_tile(packet, anchor_x, anchor_y, left_end, height, pause_panel_colors[0]);
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(SPRT);
    pause_draw_spr(packet, 5, left, left_end, anchor_y, left->advance, 128);
    packet = render_state.list->used;
    pause_set_tex_mode(packet, 5, left);
    render_state.list->used += (uint32)sizeof(DR_MODE) + (uint32)sizeof(TILE);
    pause_draw_tile(packet + (uint32)sizeof(DR_MODE), left_end + width, anchor_y, 103, 11, pause_panel_colors[1]);
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(TILE);
    pause_draw_tile(packet, anchor_x + width + 269, anchor_y, 103, 11, pause_panel_colors[1]);
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(SPRT);
    pause_draw_spr(packet, 5, right, anchor_x + width + 372, anchor_y, right->advance, 128);
    packet = render_state.list->used;
    pause_set_tex_mode(packet, 5, right);
    render_state.list->used += (uint32)sizeof(DR_MODE) + (uint32)sizeof(TILE);
    pause_draw_tile(packet + (uint32)sizeof(DR_MODE), right_start, anchor_y, 512 - right_start, height, pause_panel_colors[0]);
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(TILE);
    pause_draw_tile(packet, anchor_x, anchor_y + height - 1, anchor_x + 512, 66, pause_panel_colors[0]);
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(SPRT);
    pause_draw_spr(packet, 4, select_icon, anchor_x + 167, anchor_y + 2, select_icon->advance, 128);
    game_font.bank = 84;
    draw_color.r = 128;
    draw_color.g = 128;
    draw_color.b = 128;
    game_font.x = anchor_x + 205;
    game_font.y = anchor_y;
    font_draw_cur("SELECT");
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(SPRT);
    menu = pause_state.cur;
    pause_draw_spr(packet, 4, back_icon, width + left_end + 208, anchor_y + 1, back_icon->advance, menu == &pause_state.main_menu ? 0 : 128);
    menu = pause_state.cur;
    game_font.bank = 84;
    draw_color.r = 128;
    draw_color.g = 128;
    draw_color.b = 128;
    if (menu != &pause_state.main_menu)
    {
        game_font.x = anchor_x + 310;
        game_font.y = anchor_y;
        font_draw_cur("BACK");
    }
    pause_set_tex_mode(render_state.list->used, 4, back_icon);
    menu = pause_state.cur;
    transition = menu->transition;
    render_state.list->used += (uint32)sizeof(DR_MODE);
    if ((transition & 2) == 0)
        return;
    pause_advance_panel_slide(geometry, 2);
}

static void pause_draw_setting_row(uint32 option_idx, uint32 x, uint32 y, uint32 sel)
{
    const ATLAS_ENTRY *fill_cap = &tex_atlas[240], *left = &tex_atlas[238], *right = &tex_atlas[237];
    uint32 packet, left_width, right_width;
    uint8 color;
    sint32 level, maximum, numerator, fill, cap_width;
    FUNCTION_MARKER(0x8008B16C, "GAME.OVL");
    if (video_standard != 0)
        y += (uint32)((sint32)y >> 4);
    color = sel == 1 ? 128 : 64;
    level = (sint16)*pause_audio_options[option_idx].level;
    game_font.bank = 0;
    draw_color.r = color;
    draw_color.g = color;
    draw_color.b = color;
    game_font.y = y - 12;
    game_font.x = x + 8;
    font_draw_cur(pause_state.cur->entries[option_idx].setting);
    maximum = pause_audio_options[option_idx].limit;
    numerator = (uint32)level * 1000;
    if (maximum == 0)
        trap(7);
    if (maximum == -1 && numerator == (sint32)0x80000000)
        trap(0x5D);
    fill = (sint32)((uint32)((sint32)((sint64)numerator / maximum)) * 209) / 1000;
    packet = render_state.list->used;
    render_state.list->used += 2 * (uint32)sizeof(SPRT);
    cap_width = fill_cap->advance;
    pause_draw_spr(packet, 0, fill_cap, x, y, cap_width < fill ? cap_width : fill, color);
    pause_draw_spr(packet + (uint32)sizeof(SPRT), 0, left, x, y, left->advance, color);
    if (cap_width < fill)
    {
        packet = render_state.list->used;
        render_state.list->used += (uint32)sizeof(POLY_FT4);
        pause_draw_strip(packet, &tex_atlas[233], left->depth, x + (uint16)cap_width, y, (uint32)fill - (uint16)cap_width, color, color, color);
    }
    left_width = (uint16)left->advance;
    right_width = (uint16)right->advance;
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(POLY_FT4);
    pause_draw_strip(packet, &tex_atlas[230], left->depth, x + left_width, y, 210 - left_width - right_width, color, color, color);
    packet = render_state.list->used;
    render_state.list->used += (uint32)sizeof(SPRT);
    pause_draw_spr(packet, 0, right, x + 210 - right_width, y, right->advance, color);
    pause_set_tex_mode(render_state.list->used, 0, right);
    render_state.list->used += (uint32)sizeof(DR_MODE);
}

void pause_process_request(void)
{
    STREAM_CONTROL saved_stream_control;
    static STREAM_SLOTS saved_slots;
    static STREAM_REQUEST saved_requests[4], saved_queue[STREAM_QUEUE_SIZE];
    OBJECT_MOTION *camera;
    GAME_OBJECT *player_view;
    uint32 saved_scale_shift, sample_flags;
    uint32 saved_vel_x, saved_vel_y, saved_vel_z, exit_code;
    sint32 sample, voice0, voice1;
    FUNCTION_MARKER(0x800879FC, "GAME.OVL");
    if ((demo_input.mode & 3) != 0 || scene_state.scripted_camera != 0)
        return;
    if (pads.disconnected == 0 && stream_control.device_status == 12 && (frame_buttons.pressed & 0x800) == 0)
        return;
    sound_mute_effect_voices();
    sound_suspend_engines();
    sound_reset_voices();
    disc_wait_valid();
    light_set_scaled_color(0, 128, 128, 128);
    light_set_scaled_color(1, 128, 128, 128);
    light_set_scaled_color(2, 128, 128, 128);
    player_view = object_pool.player_view;
    saved_scale_shift = player_view->render.scale_shift;
    pause_state.frame = 0;
    frame_set_service(FIELD_STREAM);
    hd_reseed();
    mission_state.paused = 1;
    frame_buttons.pressed = 0;
    player_view->render.scale_shift = 0xFFFFFFFE;
    stream_control.paused = 1;
    while (stream_control.state != STREAM_PAUSED)
    {
        frame_advance(1);
    }
    saved_stream_control = stream_control;
    saved_slots = stream_slots;
    memcpy(saved_requests, stream_requests, sizeof(saved_requests));
    memcpy(saved_queue, stream_queue, sizeof(saved_queue));
    stream_clear_queue();
    stream_cancel_background();
    stream_control.paused = 0;
    while (stream_control.state == STREAM_PAUSED)
    {
        frame_advance(1);
    }
    voice0 = sound_reserve_voice(sound_sample_handles[6], 50, 15, 15, 256, sound_control.default_flags);
    sample = sound_sample_handles[6];
    sample_flags = sound_control.default_flags;
    pause_state.voices[0] = voice0;
    voice1 = sound_reserve_voice(sample, 50, 15, 15, 137, sample_flags);
    camera = camera_state.active;
    saved_vel_x = camera->vel.x;
    saved_vel_y = camera->vel.y;
    pause_state.voices[1] = voice1;
    saved_vel_z = camera->vel.z;
    camera->vel.x = 0;
    camera->vel.y = 0;
    camera->vel.z = 0;
    pause_prepare_scene();
    pause_init_grid();
    pause_run_menu();
    sound_stop_voice(pause_state.voices[0]);
    sound_tick();
    sound_stop_voice(pause_state.voices[1]);
    sound_init_scene_voices();
    exit_code = scene_state.exit_code;
    frame_set_service(FIELD_STREAM);
    hd_reseed();
    mission_state.paused = 0;
    if (exit_code == 0)
    {
        camera = camera_state.active;
        player_view = object_pool.player_view;
        camera->vel.x = saved_vel_x;
        camera->vel.y = saved_vel_y;
        camera->vel.z = saved_vel_z;
        player_view->render.scale_shift = saved_scale_shift;
        light_set_color(0, 0, 0, 0);
        light_set_color(1, 0, 0, 0);
        light_set_color(2, 0, 0, 0);
        light_refresh_scene();
    }
    stream_control.paused = 1;
    while (stream_control.state != STREAM_PAUSED)
    {
        frame_advance(1);
    }
    memcpy(stream_requests, saved_requests, sizeof(saved_requests));
    memcpy(stream_queue, saved_queue, sizeof(saved_queue));
    stream_slots = saved_slots;
    /* The original pause snapshot excludes the readiness timeout */
    saved_stream_control.ready_timeout = stream_control.ready_timeout;
    stream_control = saved_stream_control;
    pads.disconnected = 0;
    stream_control.paused = 0;
}

static uint32 pause_count_menu_entries(void)
{
    PAUSE_MENU *menu;
    uint32 count;
    FUNCTION_MARKER(0x80087F4C, "GAME.OVL");
    menu = pause_state.cur;
    count = 0;
    while (menu->entries[count].confirm != NULL)
    {
        ++count;
    }
    menu->count = count;
    return count;
}

static void pause_init_selection(PAUSE_MENU *menu)
{
    uint32 next;
    FUNCTION_MARKER(0x80087F9C, "GAME.OVL");
    menu->sel = 0;
    for (;;)
    {
        if (menu->entries[menu->sel].enabled == 1)
            return;
        next = menu->sel + 1;
        menu->sel = next;
        if ((sint32)(menu->count - 1) < (sint32)next)
            diagnostic_report(666, 0x80074678, 0x80074690);
    }
}

static void pause_run_menu(void)
{
    PAUSE_MENU *next;
    PAUSE_CALLBACK callback;
    uint32 flags, standard, sample_flags, buttons;
    uint32 transition_sound_played;
    sint32 sample, voice0, voice1;
    FUNCTION_MARKER(0x80088044, "GAME.OVL");
    pause_state.cur = &pause_state.main_menu;
    pause_state.flags = 32;
    pause_state.input_enabled = 0;
    pause_init_selection(&pause_state.main_menu);
    for (;;)
    {
        pause_state.frame = 0;
        pause_state.next = NULL;
        transition_sound_played = 0;
        pause_count_menu_entries();
        callback = pause_state.cur->enter;
        callback();
        pause_state.audio_result = 0;
        pause_state.confirmed = 0;
        pause_state.flags ^= 4;
        sound_play_sample(7);
        flags = pause_state.flags;
        while ((flags & 4) != 0)
        {
            if (stream_control.device_status != 12)
            {
                sound_stop_voice(pause_state.voices[0]);
                sound_tick();
                sound_stop_voice(pause_state.voices[1]);
                disc_prompt();
                voice0 = sound_reserve_voice(sound_sample_handles[6], 50, 15, 15, 256, sound_control.default_flags);
                sample = sound_sample_handles[6];
                sample_flags = sound_control.default_flags;
                pause_state.voices[0] = voice0;
                voice1 = sound_reserve_voice(sample, 50, 15, 15, 137, sample_flags);
                pause_state.voices[1] = voice1;
            }
            light_set_dir(0, pause_preview.view.m[2][0], pause_preview.view.m[2][1], pause_preview.view.m[2][2]);
            frame_buttons.prev = frame_buttons.held;
            buttons = pad_update(0);
            frame_buttons.held = buttons;
            frame_buttons.pressed = (frame_buttons.prev ^ buttons) & buttons;
            frame_select_renderer();
            if (hd_selected())
                hd_begin_step();
            render_select_buffer(0x1160);
            if (pads.cur[0].status != 0)
            {
                if ((pause_state.frame >> 5 & 1) != 0)
                {
                    standard = video_standard;
                    game_font.x = 39;
                    game_font.y = 31;
                    if (standard != 0)
                        game_font.y = 32;
                    draw_color.r = 128;
                    draw_color.g = 128;
                    draw_color.b = 128;
                    game_font.bank = 0;
                    font_draw_cur("CONTROLLER REMOVED");
                }
            }
            callback = pause_state.cur->draw;
            callback();
            pause_draw_frame(pause_state.cur->mode);
            if (pause_state.input_enabled != 0)
            {
                callback = pause_state.cur->input;
                callback();
            }
            if (pause_state.cur->transition == 0)
            {
                flags = pause_state.flags;
                if ((flags & 8) != 0)
                {
                    pause_state.input_enabled = 1;
                    pause_state.flags = flags ^ 12;
                    flags = pause_state.flags;
                }
                if ((flags & 16) != 0)
                {
                    pause_state.input_enabled = 1;
                    pause_state.flags = flags ^ 16;
                }
            }
            else
            {
                if ((pause_state.flags & 8) != 0)
                {
                    if (transition_sound_played == 0)
                    {
                        next = pause_state.next;
                        if (next != &pause_state.main_menu || next->sel != 0 || scene_state.exit_code != 0)
                        {
                            sound_play_sample(7);
                            ++transition_sound_played;
                        }
                    }
                    if ((pause_state.flags & 8) != 0)
                    {
                        if ((sint32)pause_state.grid_steps > 0)
                        {
                            pause_state.grid_steps = (sint32)pause_state.grid_steps - 1u;
                            pause_state.grid_start[1] -= 4;
                            pause_state.grid_end[1] -= 4;
                        }
                        goto pause_frame_done;
                    }
                }
                if ((sint32)pause_state.grid_steps < 20)
                {
                    pause_state.grid_steps = (sint32)pause_state.grid_steps + 1u;
                    pause_state.grid_start[1] += 4;
                    pause_state.grid_end[1] += 4;
                }
            }
        pause_frame_done:;
            flags = pause_state.flags;
            pause_state.frame += 1;
        }
        callback = pause_state.cur->leave;
        callback();
        next = pause_state.next;
        if (next == NULL)
        {
            save_options_if_changed();
            return;
        }
        if ((uint32)next->depth >= (uint32)pause_state.cur->depth)
            pause_init_selection(next);
        pause_state.cur = pause_state.next;
    }
}

static void pause_draw_frame(uint32 mode)
{
    uint32 volume, voice, wave, packet, last_bucket;
    uint32 *ot;
    DR_MODE *draw_mode;
    uint16 page;
    FUNCTION_MARKER(0x80089D90, "GAME.OVL");
    render_check_lists();
    sound_tick();
    volume = (uint32)(sint16)audio_settings.effects;
    voice = pause_state.voices[0];
    if ((sint32)volume < 0)
        volume += 3;
    sound_set_voice_volume(voice, volume >> 2 & 255);
    volume = (uint32)(sint16)audio_settings.effects;
    voice = pause_state.voices[1];
    if ((sint32)volume < 0)
        volume += 3;
    sound_set_voice_volume(voice, volume >> 2 & 255);
    wave = rsin((sint32)(pause_state.frame << 5));
    sound_set_voice_depth(pause_state.voices[0], ((sint32)(wave * 15) >> 12) + 15u & 255u);
    wave = rcos((sint32)(pause_state.frame << 5));
    sound_set_voice_pan(pause_state.voices[0], ((sint32)(wave * 15) >> 12) + 15u & 255u);
    wave = rcos((sint32)(pause_state.frame << 6));
    sound_set_voice_depth(pause_state.voices[1], ((sint32)(wave * 15) >> 12) + 15u & 255u);
    wave = rsin((sint32)(pause_state.frame << 6));
    sound_set_voice_pan(pause_state.voices[1], ((sint32)(wave * 15) >> 12) + 15u & 255u);
    DrawSync(0);

    PutDrawEnv(&render_state.active->draw);
    PutDispEnv(&render_state.active->disp);
    packet = render_state.list->used;
    page = GetTPage(0, 1, 0, 0);
    draw_mode = render_packet_at(render_state.list, packet, sizeof(*draw_mode));
    SetDrawMode(draw_mode, 1, 1, page, NULL);
    ot = hd_active() ? NULL : render_state.active->ot;
    render_enqueue(hd_active() ? NULL : ot + 4430, draw_mode, LAYER_SKY);
    last_bucket = render_state.last_bucket;
    ot = hd_active() ? NULL : render_state.active->ot;
    render_state.list->used = packet + 12;
    if (hd_active())
    {
        hd_submit_screen(&render_state.active->draw);
        hd_end_step();
    }
    else
        DrawOTag(ot + last_bucket);
    frame_advance(mode == 30 ? 2 : 1);
}

static void pause_leave_main(void)
{
    FUNCTION_MARKER(0x80087F3C, "GAME.OVL");
}

static void pause_begin_menu_transition(void)
{
    PAUSE_SLIDE *geometry;
    PAUSE_MENU *menu;
    uint32 flags, slide_coords[8];
    FUNCTION_MARKER(0x8008ADBC, "GAME.OVL");
    menu = pause_state.cur;
    pause_state.input_enabled = 0;
    menu->transition = 7;
    geometry = &pause_state.options;
    flags = pause_state.flags | 16;
    slide_coords[0] = geometry->start_x;
    slide_coords[1] = geometry->start_y;
    slide_coords[2] = geometry->end_x;
    slide_coords[3] = geometry->end_y;
    slide_coords[4] = geometry->start_x;
    slide_coords[5] = geometry->start_y;
    pause_state.flags = flags;
    geometry->from_x = slide_coords[0];
    geometry->from_y = slide_coords[1];
    geometry->to_x = slide_coords[2];
    geometry->to_y = slide_coords[3];
    geometry->x = slide_coords[4];
    geometry->y = slide_coords[5];
    if ((flags & 32) == 0)
        return;
    slide_coords[0] = pause_state.panel.start_x;
    slide_coords[1] = pause_state.panel.start_y;
    slide_coords[2] = pause_state.panel.end_x;
    slide_coords[3] = pause_state.panel.end_y;
    slide_coords[4] = pause_state.heading.start_x;
    slide_coords[5] = pause_state.heading.start_y;
    slide_coords[6] = pause_state.heading.end_x;
    slide_coords[7] = pause_state.heading.end_y;
    pause_state.flags = flags ^ 32;
    pause_state.panel.from_x = slide_coords[0];
    pause_state.panel.from_y = slide_coords[1];
    pause_state.panel.to_x = slide_coords[2];
    pause_state.panel.to_y = slide_coords[3];
    pause_state.panel.x = slide_coords[0];
    pause_state.panel.y = slide_coords[1];
    pause_state.heading.from_x = slide_coords[4];
    pause_state.heading.from_y = slide_coords[5];
    pause_state.heading.to_x = slide_coords[6];
    pause_state.heading.to_y = slide_coords[7];
    pause_state.heading.x = slide_coords[4];
    pause_state.heading.y = slide_coords[5];
}

static void pause_enter_main(void)
{
    FUNCTION_MARKER(0x8008AED8, "GAME.OVL");
    pause_begin_menu_transition();
}

static void pause_move_selection(uint32 input, PAUSE_MENU *menu)
{
    PAUSE_MENU *cur_menu;
    uint32 initial_sel, found, down_start, last_idx;
    FUNCTION_MARKER(0x80089FCC, "GAME.OVL");
    initial_sel = menu->sel;
    found = 0;
    if ((input & 0x1000) != 0)
    {
        do
        {
            if ((sint32)menu->sel > 0)
                menu->sel -= 1;
            else if (menu->sel == 0)
            {
                menu->sel = menu->count - 1;
            }
            if ((uint32)menu->entries[menu->sel].enabled == 1 || menu->sel == initial_sel)
                found = 1;
        } while (found == 0);
        if (initial_sel != pause_state.cur->sel)
            sound_play_sample_pitch(10, 128);
    }
    input = frame_buttons.pressed;
    if ((input & 0x4000) != 0)
    {
        cur_menu = pause_state.cur;
        down_start = cur_menu->sel;
        if (found == 0)
        {
            menu = cur_menu;
            last_idx = menu->count - 1;
            do
            {
                if ((sint32)menu->sel < (sint32)last_idx)
                    menu->sel += 1;
                else if (menu->sel == last_idx)
                    menu->sel = 0;
                if ((uint32)menu->entries[menu->sel].enabled == 1 || menu->sel == down_start)
                    found = 1;
            } while (found == 0);
            cur_menu = pause_state.cur;
        }
        if (initial_sel != cur_menu->sel)
            sound_play_sample_pitch(10, 128);
    }
}

static void pause_update_selection(void)
{
    FUNCTION_MARKER(0x80089FBC, "GAME.OVL");
    pause_move_selection(frame_buttons.pressed, pause_state.cur);
}

static void pause_handle_menu_input(void)
{
    const PAUSE_ENTRY *entry;
    PAUSE_MENU *next;
    PAUSE_CALLBACK callback;
    PAUSE_MENU *menu;
    uint32 idx;
    FUNCTION_MARKER(0x8008A160, "GAME.OVL");
    pause_update_selection();
    if ((frame_buttons.pressed & 0x40) != 0)
        goto pause_confirm;
    if ((frame_buttons.pressed & 0x10) == 0)
        return;
    menu = pause_state.cur;
    if (menu == &pause_state.briefing_menu)
    {
    pause_confirm:
        menu = pause_state.cur;
        idx = menu->sel;
        pause_state.input_enabled = 0;
        menu->transition = 4;
        entry = &menu->entries[idx];
        callback = entry->confirm;
        pause_state.flags |= 8;
        callback();
        next = entry->next;
        pause_state.confirmed = 1;
        pause_state.next = next;
        sound_play_sample_pitch(11, 128);
    }
    else if (menu != &pause_state.main_menu)
    {
        idx = menu->sel;
        pause_state.input_enabled = 0;
        menu->transition = 4;
        entry = &menu->entries[idx];
        callback = entry->cancel;
        pause_state.flags |= 8;
        callback();
        next = entry->back;
        pause_state.next = next;
        sound_play_sample_pitch(11, 128);
    }
}

static void pause_reverse_options_slide(void)
{
    PAUSE_SLIDE *geometry;
    uint32 slide_coords[6];
    geometry = &pause_state.options;
    slide_coords[0] = geometry->end_x;
    slide_coords[1] = geometry->end_y;
    slide_coords[2] = geometry->start_x;
    slide_coords[3] = geometry->start_y;
    slide_coords[4] = geometry->end_x;
    slide_coords[5] = geometry->end_y;
    geometry->from_x = slide_coords[0];
    geometry->from_y = slide_coords[1];
    geometry->to_x = slide_coords[2];
    geometry->to_y = slide_coords[3];
    geometry->x = slide_coords[4];
    geometry->y = slide_coords[5];
}

static void pause_swap_menu_geometry(void)
{
    FUNCTION_MARKER(0x8008AFE4, "GAME.OVL");
    pause_reverse_options_slide();
}

static void pause_swap_menu_return_geometry(void)
{
    FUNCTION_MARKER(0x8008B11C, "GAME.OVL");
    pause_reverse_options_slide();
}

static void pause_request_mission_exit(void)
{
    FUNCTION_MARKER(0x8008B080, "GAME.OVL");
    pause_reverse_options_slide();
    if (training.active == 1)
        campaign_progress.result = (uint16)6;
    else if ((sint16)campaign_progress.result != 8)
        campaign_progress.result = (uint16)3;
    scene_state.exit_code = 3;
}

static void pause_draw_heading(void)
{
    FUNCTION_MARKER(0x80089910, "GAME.OVL");
    pause_draw_heading_for_menu(pause_state.cur);
}

static void pause_draw_menu(void)
{
    FUNCTION_MARKER(0x8008A8E8, "GAME.OVL");
    pause_draw_grid_background();
    pause_draw_options();
    pause_draw_panel();
    pause_draw_heading();
    pause_draw_warp_grid();
}

static void pause_draw_options(void)
{
    FUNCTION_MARKER(0x80088954, "GAME.OVL");
    pause_draw_options_for_menu(pause_state.cur);
}

static void pause_draw_panel(void)
{
    FUNCTION_MARKER(0x80088F90, "GAME.OVL");
    pause_draw_panel_for_menu(pause_state.cur);
}

static void pause_leave_audio(void)
{
    uint32 offset, saved_level;
    uint16 *level;
    FUNCTION_MARKER(0x8008A928, "GAME.OVL");
    stream_stop();
    stream_cancel_background();
    if (pause_state.audio_result != 1)
    {
        for (offset = 0; offset < 24; offset += 8)
        {
            level = pause_audio_options[offset / 8].level;
            saved_level = pause_audio_options[offset / 8].saved;
            *level = ((uint16)saved_level);
        }
    }
}

static void pause_draw_settings(void)
{
    uint32 idx, sel, y = 76;
    FUNCTION_MARKER(0x8008AD20, "GAME.OVL");
    pause_draw_grid_background();
    pause_draw_options();
    pause_draw_panel();
    pause_draw_heading();
    for (idx = 0; idx < 3; ++idx)
    {
        sel = pause_state.cur->sel;
        pause_draw_setting_row(idx, 57, y, sel == idx ? 1 : 0);
        y += 28;
    }
    pause_draw_warp_grid();
}

static void pause_start_options_slide(void)
{
    PAUSE_SLIDE *slide;
    PAUSE_MENU *menu;
    uint32 from_x, from_y, to_x, to_y, start_x, start_y;
    FUNCTION_MARKER(0x8008AEF8, "GAME.OVL");
    menu = pause_state.cur;
    pause_state.input_enabled = 0;
    menu->transition = 4;
    slide = &pause_state.options;
    from_x = slide->start_x;
    from_y = slide->start_y;
    to_x = slide->end_x;
    to_y = slide->end_y;
    start_x = slide->start_x;
    start_y = slide->start_y;
    pause_state.flags |= 0x10;
    slide->from_x = from_x;
    slide->from_y = from_y;
    slide->to_x = to_x;
    slide->to_y = to_y;
    slide->x = start_x;
    slide->y = start_y;
}

static void pause_enter_quit(void)
{
    FUNCTION_MARKER(0x8008AF5C, "GAME.OVL");
    pause_start_options_slide();
}

static uint32 pause_wrap_briefing(const char *text, BRIEFING *page)
{
    FUNCTION_MARKER(0x800E9208, "GAME.OVL");
    return briefing_wrap(text, page, 270, 0);
}

static uint32 pause_request_mission_music(void)
{
    FUNCTION_MARKER(0x80087808, "GAME.OVL");
    return stream_request_music(mission_music);
}

static uint32 pause_request_options_voice(void)
{
    STREAM_REQUEST *cur;
    STREAM_REQUEST *request = stream_slots.next_background;
    uint32 sector, request_state;
    FUNCTION_MARKER(0x80087848, "GAME.OVL");
    STREAM_CLIP clip = options_voice;
    request->state = STREAM_IDLE;
    request = stream_slots.next_background;
    request->priority = 0;
    request = stream_slots.next_background;
    request->pos = clip.pos;
    sector = disc_pos_to_sector(&clip.pos);
    request = stream_slots.next_background;
    request->sector = sector;
    request = stream_slots.next_background;
    request->channel = clip.channel;
    request = stream_slots.next_background;
    request->target_volume = (&audio_settings.voice);
    request = stream_slots.next_background;
    request->fade_ticks = 75;
    request = stream_slots.next_background;
    request->duration = clip.duration;
    request = stream_slots.next_background;
    request->elapsed = 0;
    request = stream_slots.next_background;
    request->remaining = 0;
    request = stream_slots.next_background;
    request->text[0] = (uint8)0;
    request = stream_slots.next_background;
    request->request_tag = 0;
    request = stream_slots.next_background;
    stream_control.stop_background = 0;
    request->state = STREAM_BACKGROUND;
    cur = stream_slots.cur;
    if (cur != NULL)
    {
        request_state = cur->state;
        if (request_state != 0)
            return request_state;
    }
    stream_control.state = STREAM_SEEK;
    return 4;
}

static uint32 pause_request_briefing_voice(void)
{
    FUNCTION_MARKER(0x800879A0, "GAME.OVL");
    disc_wait_stream();
    stream_request_voice(briefing_voice, &audio_settings.voice, 1, 0, NULL);
    return briefing_voice.duration;
}

static void pause_release_briefing(void)
{
    uint32 reservation;
    FUNCTION_MARKER(0x800E9B94, "GAME.OVL");
    reservation = scene_state.briefing.reservation;
    if (reservation != 0)
        heap_free(reservation);
    scene_state.briefing.reservation = 0;
}

static void pause_draw_briefing_cursor(uint32 x, uint32 y)
{
    TILE *tile = render_packet_at(render_state.list, render_state.list->used, sizeof(*tile));
    setTile(tile);
    tile->rgbc.r = 255;
    tile->rgbc.g = 255;
    tile->rgbc.b = 255;
    tile->p[0].x = (sint16)x;
    tile->p[0].y = (sint16)y;
    tile->w = 6;
    tile->h = 12;
    render_enqueue(hd_active() ? NULL : render_state.active->ot, tile, LAYER_TEXT);
    render_state.list->used += (uint32)sizeof(*tile);
}

static uint32 pause_draw_briefing_text(void)
{
    uint32 frame = scene_state.briefing.frame;
    uint32 stream_state = stream_control.state;
    uint32 standard, line_idx, line_count, active_row;
    GAME_TEXT_LAYOUT layout;
    uint32 scroll = 0;
    FUNCTION_MARKER(0x800E96E4, "GAME.OVL");
    scene_state.briefing.frame = frame + 1;
    if (stream_state == STREAM_FADE_IN || (sint16)audio_settings.voice == 0)
        scene_state.briefing.started = 1;
    if (pads.cur[0].status == 0)
    {
        standard = video_standard;
        game_font.bank = 84;
        draw_color.r = 160;
        draw_color.g = 160;
        draw_color.b = 160;
        game_font.x = 40;
        game_font.y = 29;
        if (standard != 0)
            game_font.y = 30;
        font_draw_cur(mission_title);
    }
    game_font.bank = 84;
    layout.y = scene_state.briefing.y;
    line_count = scene_state.briefing.count;
    draw_color.r = 128;
    draw_color.g = 128;
    draw_color.b = 128;
    for (line_idx = 1; (sint32)line_idx < (sint32)line_count; ++line_idx)
    {
        active_row = scene_state.briefing.row;
        if ((sint32)active_row < (sint32)line_idx)
            break;
        const BRIEFING_LINE *line = &scene_state.briefing.lines[line_idx];
        layout.x = 40;
        if (layout.y - 65 < 88)
        {
            layout.extra = line->extra;
            layout.spaces = line->spaces;
            layout.characters = 38;
            if (line_idx == active_row)
            {
                layout.characters = scene_state.briefing.characters;
                if (font_draw_justified(line->text, &layout) > 0)
                {
                    scene_state.briefing.characters = 0;
                    scene_state.briefing.row += 1;
                }
                if ((scene_state.briefing.frame & 2) != 0)
                    pause_draw_briefing_cursor(layout.x, layout.y);
            }
            else
            {
                font_draw_justified(line->text, &layout);
            }
            if ((sint32)layout.y >= 142)
                scroll = 1;
        }
        else if ((sint32)layout.y < 65 && (sint32)(layout.y + 12) >= 66)
        {
            layout.extra = line->extra;
            layout.spaces = line->spaces;
            layout.characters = 38;
            font_draw_justified(line->text, &layout);
        }
        else if (layout.y - 153 < 12)
        {
            layout.extra = line->extra;
            scroll = 1;
            layout.spaces = line->spaces;
            active_row = scene_state.briefing.row;
            layout.characters = 38;
            if (line_idx == active_row)
            {
                layout.characters = scene_state.briefing.characters;
                if (font_draw_justified(line->text, &layout) > 0)
                {
                    scene_state.briefing.characters = 0;
                    scene_state.briefing.row += 1;
                }
                if ((scene_state.briefing.frame & 2) != 0)
                    pause_draw_briefing_cursor(layout.x, layout.y);
            }
            else
            {
                font_draw_justified(line->text, &layout);
            }
        }
        layout.y += 12;
    }
    if (scene_state.briefing.started == 1)
    {
        uint32 phase = scene_state.briefing.character_phase;
        phase += scene_state.briefing.character_rate;
        scene_state.briefing.character_phase = phase;
        if ((sint32)phase >= 256)
        {
            scene_state.briefing.character_phase = phase - 256;
            scene_state.briefing.characters += 1;
        }
    }
    if (scroll != 0)
    {
        scene_state.briefing.y -= 2;
    }
    return scene_state.briefing.count == scene_state.briefing.row;
}

static void pause_begin_briefing(void)
{
    char filename[24], *extension;
    uint32 text_len = 0, voice_duration, character_standard;
    sint32 voice_ticks, char_interval_q8, numerator;
    FUNCTION_MARKER(0x800E9420, "GAME.OVL");
    if (scene_state.briefing.retained != 0)
    {
        scene_state.briefing.retained = 0;
        return;
    }
    scene_state.briefing.y = 65;
    scene_state.briefing.row = 1;
    scene_state.briefing.characters = 0;
    strcpy(filename, campaign_progress.filename);
    extension = strchr(filename, '.');
    if (extension != NULL)
        *extension = 0;
    strcat(filename, ".BRF");
    char *text = briefing_load(filename, &scene_state.briefing);
    if (text)
    {
        game_font.bank = 84;
        text_len = pause_wrap_briefing(text, &scene_state.briefing);
        free(text);
        scene_state.briefing.row = 1;
    }
    else
    {
        scene_state.briefing.count = 0;
    }
    scene_state.briefing.started = 0;
    voice_duration = pause_request_briefing_voice();
    if ((sint32)text_len > 0)
    {
        voice_ticks = (sint32)voice_duration / (video_standard != 0 ? 6 : 5);
        if (voice_ticks == 0)
            trap(7);
        character_standard = video_standard;
        scene_state.briefing.progress_rate = ((sint32)((sint64)0x1900000 / voice_ticks));
        numerator = (uint32)((sint32)(voice_duration - 600) / (character_standard != 0 ? 6 : 5)) << 8;
        if (text_len == 0)
            trap(7);
        if ((sint32)text_len == -1 && numerator == (sint32)0x80000000)
            trap(0x5D);
        char_interval_q8 = (sint32)((sint64)numerator / (sint32)text_len);
        if (char_interval_q8 == 0)
            trap(7);
        scene_state.briefing.character_rate = ((sint32)((sint64)65536 / char_interval_q8));
    }
    else
    {
        scene_state.briefing.character_rate = 50;
        scene_state.briefing.progress_rate = 50;
    }
    scene_state.briefing.progress = 0;
    scene_state.briefing.character_phase = 0;
}

static void pause_enter_audio(void)
{
    uint32 offset, cur_level;
    uint16 *level;
    FUNCTION_MARKER(0x8008AF7C, "GAME.OVL");
    pause_request_mission_music();
    pause_start_options_slide();
    for (offset = 0; offset < 24; offset += 8)
    {
        level = pause_audio_options[offset / 8].level;
        cur_level = *level;
        pause_audio_options[offset / 8].saved = ((uint16)cur_level);
    }
}

static void pause_update_settings(void)
{
    const PAUSE_ENTRY *entry;
    PAUSE_MENU *next_menu;
    PAUSE_CALLBACK callback;
    PAUSE_MENU *menu = pause_state.cur;
    uint32 prev_sel, option_idx;
    uint16 *level;
    uint32 changed = 0, new_level;
    sint32 limit, step, cur_level;
    FUNCTION_MARKER(0x8008A9A0, "GAME.OVL");
    prev_sel = menu->sel;
    pause_update_selection();
    option_idx = pause_state.cur->sel;
    if (prev_sel != option_idx)
    {
        stream_stop();
        stream_cancel_background();
        option_idx = pause_state.cur->sel;
        if (option_idx == 0)
            pause_request_mission_music();
        else if (option_idx == 2)
            pause_request_options_voice();
        pause_state.adjust_count = 0;
    }
    option_idx = pause_state.cur->sel;
    level = pause_audio_options[option_idx].level;
    if ((frame_buttons.held & 0x2000) != 0)
    {
        limit = pause_audio_options[option_idx].limit;
        step = limit / 255;
        cur_level = (sint16)*level;
        new_level = cur_level + step;
        if (limit < (sint32)new_level)
        {
            *level = ((uint16)limit);
        }
        else
        {
            *level = ((uint16)new_level);
            changed = 1;
            pause_state.adjust_count += 1;
        }
    }
    if ((frame_buttons.held & 0x8000) != 0)
    {
        limit = pause_audio_options[pause_state.cur->sel].limit;
        cur_level = *level;
        new_level = cur_level - (uint32)(limit / 255);
        *level = ((uint16)new_level);
        if ((sint16)new_level < 0)
        {
            *level = (uint16)0;
        }
        else
        {
            changed = 1;
            pause_state.adjust_count += 1;
        }
    }
    if (changed == 1 && pause_state.adjust_count == 15)
    {
        if (pause_state.cur->sel == 1)
        {
            sound_play_sample_pitch(10, 128);
            sound_play_sample_pitch(10, 128);
            sound_play_sample_pitch(10, 128);
            sound_play_sample_pitch(10, 128);
            pause_state.adjust_count = 0;
        }
    }
    if ((frame_buttons.pressed & 0x40) != 0)
    {
        menu = pause_state.cur;
        option_idx = menu->sel;
        pause_state.input_enabled = 0;
        menu->transition = 4;
        entry = &menu->entries[option_idx];
        callback = entry->confirm;
        pause_state.flags |= 8;
        callback();
        next_menu = entry->next;
        pause_state.audio_result = 1;
        pause_state.confirmed = 1;
        pause_state.next = next_menu;
        sound_play_sample_pitch(11, 128);
    }
    else if ((frame_buttons.pressed & 0x10) != 0)
    {
        menu = pause_state.cur;
        option_idx = menu->sel;
        pause_state.input_enabled = 0;
        menu->transition = 4;
        entry = &menu->entries[option_idx];
        callback = entry->cancel;
        pause_state.flags |= 8;
        callback();
        next_menu = entry->back;
        pause_state.audio_result = 2;
        pause_state.next = next_menu;
        sound_play_sample_pitch(11, 128);
    }
}

static void pause_draw_briefing(void)
{
    const PAUSE_ENTRY *option;
    PAUSE_MENU *next_menu;
    PAUSE_CALLBACK confirm;
    PAUSE_MENU *menu;
    uint32 option_idx;
    FUNCTION_MARKER(0x8008C470, "GAME.OVL");
    pause_draw_grid_background();
    pause_draw_options();
    pause_draw_panel();
    pause_draw_heading();
    if (pause_draw_briefing_text() == 1)
    {
        if ((sint32)pause_state.wait_frames < 300)
        {
            pause_state.wait_frames += 1;
        }
    }
    else
    {
    }
    if (pause_state.wait_frames == 300)
    {
        menu = pause_state.cur;
        pause_state.wait_frames = 301;
        option_idx = menu->sel;
        pause_state.flags |= 8;
        menu->transition = 4;
        option = &menu->entries[option_idx];
        confirm = option->confirm;
        pause_state.input_enabled = 0;
        confirm();
        next_menu = option->next;
        pause_state.confirmed = 1;
        pause_state.next = next_menu;
    }
    pause_draw_warp_grid();
}

static void pause_enter_briefing(void)
{
    FUNCTION_MARKER(0x8008C56C, "GAME.OVL");
    pause_state.wait_frames = 0;
    pause_start_options_slide();
    pause_begin_briefing();
}

static void pause_leave_briefing(void)
{
    FUNCTION_MARKER(0x8008C59C, "GAME.OVL");
    stream_stop();
    stream_cancel_background();
    pause_release_briefing();
}
