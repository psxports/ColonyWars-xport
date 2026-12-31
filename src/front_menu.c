#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"
#include "psx_press.h"
#include "psx_stream.h"
#include "psx_gpu.h"

typedef struct FRONT_TEXTURE_PAGE
{
    uint32 reservation;
    uint32 pix[272 * 256 / 2];
} FRONT_TEXTURE_PAGE;

static const char front_hint_label_storage[6][9] = {
    "SELECT",
    "CANCEL",
    "CONFIRM",
    "BACK",
    "ACCEPT",
    "CONTINUE",
};
static const char *const front_hint_label_text[6] = {
    front_hint_label_storage[0],
    front_hint_label_storage[1],
    front_hint_label_storage[2],
    front_hint_label_storage[3],
    front_hint_label_storage[4],
    front_hint_label_storage[5],
};

static const char *const ending_movies[6] = {
    "\\END\\END1.STR;1",
    "\\END\\END2.STR;1",
    "\\END\\END3.STR;1",
    "\\END\\END4.STR;1",
    "\\END\\END5.STR;1",
    "\\END\\END6.STR;1",
};

static void front_clear_vram_regions(uint32 preserve_left)
{
    PSX_RECT rect;
    FUNCTION_MARKER(0x8008AF70, "FRONT.OVL");
    rect.x = preserve_left ? 320 : 0;
    rect.y = 0;
    rect.w = preserve_left ? 192 : 512;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    rect.x = preserve_left ? 320 : 0;
    rect.y = 256;
    rect.w = preserve_left ? 192 : 512;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    rect.x = 512;
    rect.y = 0;
    rect.w = 512;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    rect.x = 512;
    rect.y = 256;
    rect.w = 512;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
}

static uint32 front_init_video(void)
{
    uint32 ox;
    uint32 oy;
    FUNCTION_MARKER(0x8008B0BC, "FRONT.OVL");
    ResetCallback();
    InitGeom();
    if (video_standard)
    {
        SetVideoMode(1);
        frame_advance(30);
    }
    if (video_standard)
    {
        ox = video_saved_origin[VIDEO_PAL].x;
        oy = video_saved_origin[VIDEO_PAL].y;
    }
    else
    {
        ox = video_saved_origin[VIDEO_NTSC].x;
        oy = video_saved_origin[VIDEO_NTSC].y;
    }
    video_origin.x = ox;
    video_origin.y = oy;
    return ox;
}

static void front_init_hint_layers(void)
{
    FUNCTION_MARKER(0x800B25D0, "FRONT.OVL");
    front_hints.color.bytes[2] = (uint8)128;
    front_hints.color.bytes[1] = (uint8)128;
    front_hints.color.bytes[0] = (uint8)128;
    front_hints.duration = 15;
    front_hints.layers[1].tex = 0;
    front_hints.layers[0].tex = 0;
    front_hints.layers[0].color.bytes[2] = (uint8)0;
    front_hints.layers[0].color.bytes[1] = (uint8)0;
    front_hints.layers[0].color.bytes[0] = (uint8)0;
    front_hints.layers[1].color.bytes[2] = (uint8)0;
    front_hints.layers[1].color.bytes[1] = (uint8)0;
    front_hints.layers[1].color.bytes[0] = (uint8)0;
    front_hints.layers[0].fade = 0;
    front_hints.layers[1].fade = 0;
    front_hints.layers[1].mode = 0;
    front_hints.layers[0].mode = 0;
    front_hints.layers[1].text_x = 0;
    front_hints.layers[0].text_x = 0;
    front_hints.labels = front_hint_label_text;
    return;
}

static void front_draw_hints(void)
{
    uint32 pal, layer_idx, tex, label_idx;
    const char *const *labels;
    uint32 fade, next_fade, channel_idx, scaled_component, colors[3], rgba;
    const char *label;
    sint32 duration, half_width, label_y, spr_y;
    uint32 changed;
    FUNCTION_MARKER(0x800B2748, "FRONT.OVL");
    pal = video_standard;
    front_hints.labels = front_hint_label_text;
    spr_y = pal == 1 ? 453 : 421;
    label_y = pal == 1 ? 448 : 416;
    fade = front_hints.layers[0].fade;
    front_font.bank = 83;
    for (layer_idx = 0; layer_idx < 2; ++layer_idx)
    {
        if (layer_idx)
            fade = front_hints.layers[1].fade;
        if (!fade)
        {
            tex = front_hints.layers[layer_idx].requested_tex;
            label_idx = front_hints.layers[layer_idx].requested_mode;
            front_hints.layers[layer_idx].tex = tex;
            front_hints.layers[layer_idx].mode = label_idx;
            if ((sint32)label_idx >= 0)
            {
                labels = front_hints.labels;
                label = labels[label_idx];
                half_width = (sint32)front_text_width(label) / 2;
                front_hints.layers[layer_idx].text_x = (layer_idx ? 459 : 351u) - half_width;
            }
        }
        tex = front_hints.layers[layer_idx].tex;
        changed = tex != front_hints.layers[layer_idx].requested_tex;
        if (!changed)
        {
            label_idx = front_hints.layers[layer_idx].mode;
            changed = label_idx != front_hints.layers[layer_idx].requested_mode;
            if (!changed)
                changed = front_hints.labels != front_hint_label_text;
        }
        if (changed)
        {
            fade = front_hints.layers[layer_idx].fade;
            next_fade = fade - 1;
            scaled_component = next_fade * front_hints.color.bytes[0];
            duration = front_hints.duration;
            if (!duration || duration == -1 && scaled_component == 0x80000000)
                abort();
            colors[0] = (sint32)scaled_component / duration;
            for (channel_idx = 1; channel_idx < 3; ++channel_idx)
            {
                scaled_component = next_fade * front_hints.color.bytes[channel_idx];
                if (!duration || duration == -1 && scaled_component == 0x80000000)
                    abort();
                colors[channel_idx] = (sint32)scaled_component / duration;
            }
            front_hints.layers[layer_idx].fade = next_fade;
            front_hints.layers[layer_idx].color.bytes[0] = (uint8)colors[0];
            front_hints.layers[layer_idx].color.bytes[1] = (uint8)colors[1];
            front_hints.layers[layer_idx].color.bytes[2] = (uint8)colors[2];
        }
        else
        {
            fade = front_hints.layers[layer_idx].fade;
            duration = front_hints.duration;
            if ((sint32)fade < duration && tex != 0xFFFFFFFF && label_idx != 0xFFFFFFFF)
            {
                next_fade = fade + 1;
                for (channel_idx = 0; channel_idx < 3; ++channel_idx)
                {
                    scaled_component = next_fade * front_hints.color.bytes[channel_idx];
                    if (!duration || duration == -1 && scaled_component == 0x80000000)
                        abort();
                    colors[channel_idx] = (sint32)scaled_component / duration;
                }
                front_hints.layers[layer_idx].fade = next_fade;
                front_hints.layers[layer_idx].color.bytes[0] = (uint8)colors[0];
                front_hints.layers[layer_idx].color.bytes[1] = (uint8)colors[1];
                front_hints.layers[layer_idx].color.bytes[2] = (uint8)colors[2];
            }
        }
    }
    for (layer_idx = 0; layer_idx < 2; ++layer_idx)
    {
        tex = front_hints.layers[layer_idx].tex;
        if (tex != 0xFFFFFFFF)
        {
            rgba = front_hints.layers[layer_idx].color.bytes[0];
            rgba |= (uint32)front_hints.layers[layer_idx].color.bytes[1] << 8;
            rgba |= (uint32)front_hints.layers[layer_idx].color.bytes[2] << 16;
            rgba |= (uint32)front_hints.layers[layer_idx].color.bytes[3] << 24;
            front_draw_centered_spr(tex, layer_idx ? 517 : 292, spr_y, rgba);
        }
        label_idx = front_hints.layers[layer_idx].mode;
        if (label_idx != 0xFFFFFFFF)
        {
            labels = front_hints.labels;
            label = labels[label_idx];
            front_draw_colored_text(label, front_hints.layers[layer_idx].text_x, label_y, front_hints.layers[layer_idx].color.word);
        }
    }
}

static void front_close_disp(void)
{
    uint32 *ot;
    FUNCTION_MARKER(0x8008E480, "FRONT.OVL");
    frame_advance(1);
    ResetGraph(1);
    PutDrawEnv(&front_render.draw);
    ot = hd_active() ? NULL : front_render.active->ot;
    if (!hd_active())
        DrawOTag(ot + front_render.last_bucket);
    front_update_scr();
    DrawSync(0);
    frame_advance(1);
    front_swap_render_buffers();
    front_update_scr();
    DrawSync(0);
}

static void front_init_disp(FRONT_TEXTURE_PAGE *page)
{
    uint32 pal, ox, oy, logo_reservation, logo_bytes;
    PSX_RECT rect;
    TEX_INFO logo_info;
    FUNCTION_MARKER(0x8008E27C, "FRONT.OVL");
    SetDispMask(0);
    SetDefDrawEnv(&front_render.draw, 0, 0, 640, 512);
    if (video_standard)
    {
        SetDefDispEnv(&front_render.disp, 0, 0, 640, 512);
        front_render.disp.screen.h = 256;
    }
    else
        SetDefDispEnv(&front_render.disp, 0, 0, 640, 480);
    front_render.disp.isinter = 1;
    front_render.draw.isbg = 1;
    front_render.draw.dfe = 1;
    pal = video_standard;
    ox = video_origin.x;
    oy = video_origin.y;
    front_render.draw.dtd = 0;
    front_render.draw.r0 = 0;
    front_render.draw.g0 = 0;
    front_render.draw.b0 = 0;
    front_render.disp.pad0 = (uint8)pal;
    front_render.disp.screen.x = (sint16)ox;
    front_render.disp.screen.y = (sint16)oy;
    PutDrawEnv(&front_render.draw);
    PutDispEnv(&front_render.disp);
    front_clear_vram_regions(0);
    front_render.draw.dfe = 0;
    PutDrawEnv(&front_render.draw);
    front_init_glyph_widths();
    rect.x = 640;
    rect.y = 256;
    rect.w = 272;
    rect.h = 256;
    LoadImagePSX(&rect, page->pix);
    DrawSync(0);
    heap_free(page->reservation);
    free(page);
    logo_bytes = res_file_size("CWLOGO.TIM");
    logo_reservation = heap_alloc_front(logo_bytes);
    uint8 *tim_data = malloc(logo_bytes);
    if (!tim_data || res_load_into("CWLOGO.TIM", tim_data, logo_bytes) != logo_bytes)
        abort();
    tex_upload_at(tim_data, logo_bytes, 912, 256, 896, 506);
    if (tex_decode_tim(tim_data, logo_bytes, &logo_info))
    {
        front_render.logo.width_words = logo_info.img_rect.w;
        front_render.logo.height = logo_info.img_rect.h;
    }
    free(tim_data);
    heap_free(logo_reservation);
    SetDispMask(1);
    frame_advance(1);
}

static sint32 front_next_scr(void)
{
    uint32 buttons, attempts, dir_offset, action_idx, action_offset;
    const FRONT_NAVIGATION *navigation, *menu;
    const uint8 *neighbors;
    const FRONT_NAV_ACTION *actions;
    const FRONT_CALLBACK *callback;
    sint32 initial_action, cur_action;
    FUNCTION_MARKER(0x8008D534, "FRONT.OVL");
    buttons = frame_buttons.pressed;
    attempts = 0;
    if ((sint32)((sint16)front_flow.navigation_enabled))
    {
        initial_action = (sint16)front_flow.sel_action;
        navigation = front_navigation_cur;
        for (;;)
        {
            action_idx = (sint32)(sint16)((uint32)front_flow.sel_action - 31);
            dir_offset = 0xFFFFFFFF;
            if (buttons & 0x1000)
                dir_offset = 0;
            else if (buttons & 0x4000)
                dir_offset = 4;
            else if (buttons & 0x8000)
                dir_offset = 8;
            else if (buttons & 0x2000)
                dir_offset = 12;
            else if ((sint32)attempts > 0)
                dir_offset = 0;
            if (dir_offset != 0xFFFFFFFF)
            {
                neighbors = navigation->dir[dir_offset / 4];
                front_flow.sel_action = neighbors[action_idx];
            }
            cur_action = (sint16)front_flow.sel_action;
            ++attempts;
            if (!front_menu.action_state[(uint32)cur_action - 31] || initial_action == cur_action && (sint32)attempts >= 2)
                break;
        }
        action_idx = (uint32)cur_action - 31;
        if (initial_action != cur_action)
        {
            sound_play_sample_pitch(10, 128);
            sound_play_sample_pitch(10, 128);
        }
        else if ((sint16)front_flow.accept_enabled && frame_buttons.pressed & 0x40)
        {
            sound_play_sample_pitch(11, 128);
            sound_play_sample_pitch(11, 128);
            menu = front_navigation_cur;
            actions = menu->actions;
            action_offset = (sint32)(action_idx << 16) >> 13;
            callback = actions[action_offset / 8].callback;
            if (callback)
            {
                if (callback->action != NULL)
                    callback->action();
                else
                    (void)callback->result();
            }
            front_store_scr_action((sint32)((sint16)front_flow.sel_scr), (sint32)((sint16)front_flow.sel_action));
            menu = front_navigation_cur;
            actions = menu->actions;
            front_flow.scr_changed = (uint16)(((sint16)front_flow.sel_scr) == (sint32)(uint32)actions[action_offset / 8].next_scr ? 0 : 1);
            menu = front_navigation_cur;
            front_flow.transition_pending = (uint16)1;
            actions = menu->actions;
            return actions[(uint32)((sint32)(action_idx << 16) >> 13) / 8].next_scr;
        }
    }
    if (!((uint32)(sint16)front_flow.transition_pending) && front_flow.attract_requested != 1)
        return -1;
    front_flow.transition_pending = (uint16)1;
    if (!front_flow.forced_back && !(frame_buttons.pressed & 0x10) && !front_flow.attract_requested)
        return -1;
    front_flow.result = 1;
    sound_play_sample_pitch(11, 128);
    sound_play_sample_pitch(11, 128);
    front_store_scr_action((sint32)((sint16)front_flow.sel_scr), 31);
    menu = front_navigation_cur;
    front_flow.scr_changed = (uint16)(((sint16)front_flow.sel_scr) == (sint32)(uint32)menu->back_scr ? 0 : 1);
    menu = front_navigation_cur;
    front_flow.navigation_enabled = (uint16)1;
    front_flow.accept_enabled = (uint16)1;
    front_flow.forced_back = 0;
    return menu->back_scr;
}

static void front_menu_loop(void)
{
    const FRONT_CALLBACK *scr_callback;
    char mission_path[32];
    PSX_RECT panel_rect;
    uint32 field_counter, packed_mission, pal, sample_handle, voice_flags;
    uint32 next_demo, prev_cycle;
    FRONT_LINK *prev_panes, *pane;
    const FRONT_PANE_CALLBACK *pane_callback;
    uint32 buttons, disc_status, voice_handle, has_callback;
    uint32 wait_frame;
    sint32 chapter, next_scr, idle_frames, panes_ready;
    sint32 next_mission, demo_idx;
    FUNCTION_MARKER(0x8008E504, "FRONT.OVL");
    mesh_draw_state.depth_shift = 0;
    FRONT_TEXTURE_PAGE *page = malloc(sizeof(*page));
    if (!page)
        abort();
    page->reservation = heap_alloc_back(sizeof(page->pix));
    res_load_into("FEGFX.INF", tex_atlas, sizeof(tex_atlas));
    uint32 bytes_read = res_load_into("FEGFX.BOT", page->pix, sizeof(page->pix));
    if (bytes_read != 137632)
        abort();
    // keep the three rows absent from the archive black
    memset((uint8 *)page->pix + bytes_read, 0, sizeof(page->pix) - bytes_read);
    menu_database = stream_load_sector_idx("DATABASE.INF", "DATABASE.PAK");
    menu_missions = stream_load_sector_idx("MISSIONS.INF", "MISSIONS.PAK");
    front_campaign_map.complete_requested = 0;
    front_attract.idle_frames = 0;
    front_flow.chapter_movie_done = 0;
    front_flow.attract_requested = 0;
    front_flow.result = 1;
    stream_init();
    if (!campaign_progress.filename[0])
    {
        front_intro();
        front_flow.skip_menu_voice = 0;
    }
    else
        front_flow.skip_menu_voice = 1;
    chapter = (sint16)campaign_progress.cur.chapter;
    if (chapter >= 91)
    {
        if (chapter > 96)
            abort();
        front_play_movie_with_sound_reset(ending_movies[chapter - 91], 30);
        frame_advance(1);
        SetDispMask(0);
        chapter = (sint16)campaign_progress.cur.chapter;
        if (chapter < 91 || chapter > 96)
            abort();
        campaign_progress.unlock_flags[chapter - 90] = 1;
    }
    front_init_disp(page);
    front_init_scr_actions();
    packed_mission = campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16;
    front_flow.sel_scr = (uint16)front_flow.entry_scr;
    if (!packed_mission || (sint16)campaign_progress.cur.chapter == 90)
    {
        campaign_progress.next.chapter = (uint16)0;
        campaign_progress.cur.chapter = (uint16)0;
        campaign_progress.checkpoint.chapter = (uint16)1;
        campaign_progress.checkpoint.mission = (uint16)1;
        campaign_progress.next.mission = (uint16)1;
        campaign_progress.cur.mission = (uint16)1;
    }
    if ((sint16)campaign_progress.cur.chapter >= 91)
    {
        front_snapshot_settings();
        campaign_progress.filename[0] = 0;
        front_flow.campaign_ended = 1;
    }
    else
    {
        chapter = (sint16)campaign_progress.next.chapter;
        next_mission = (sint16)campaign_progress.next.mission;
        sprintf(mission_path, "%d_%d.CW", chapter, next_mission);
        if (res_exists(mission_path) == 1)
        {
            strcpy(campaign_progress.filename, mission_path);
            campaign_progress.cur.chapter = campaign_progress.next.chapter;
            campaign_progress.cur.mission = campaign_progress.next.mission;
        }
        else
        {
            strcpy(campaign_progress.filename, "1_1.CW");
            campaign_progress.next.chapter = (uint16)1;
            campaign_progress.cur.chapter = (uint16)1;
            campaign_progress.next.mission = (uint16)1;
            campaign_progress.cur.mission = (uint16)1;
        }
    }
    front_flow.running = (uint8)1;
    front_init_hint_layers();
    front_configure_layer(0, 0, 0xA9);
    front_configure_layer(1, 3, 0xA8);
    stream_init();
    front_flow.scr_changed = (uint16)1;
    front_flow.navigation_enabled = (uint16)1;
    front_flow.accept_enabled = (uint16)1;
    front_flow.transition_pending = (uint16)1;
    panel_rect.x = 424;
    panel_rect.y = 42;
    panel_rect.w = 194;
    front_timing.frame_counter = 0;
    front_flow.menu_transition = (uint16)0;
    panel_rect.h = 38;
    front_text_panel = (FRONT_TEXT_PANEL *)front_create_text_panel(&panel_rect, 0, 0x505060);
    front_flow.init_reserved = (uint16)0;
    field_counter = (uint32)xport_frame();
    pal = video_standard;
    front_timing.origin_counter = field_counter;
    front_timing.elapsed_seconds = 0;
    front_timing.field_rate = (uint16)(pal ? 50 : 60);
    voice_handle = sound_reserve_voice(((uint32)sound_sample_handles[6]), 50, 15, 15, 256, sound_control.default_flags);
    sample_handle = sound_sample_handles[6];
    voice_flags = sound_control.default_flags;
    sound_frontend.voice[0] = voice_handle;
    voice_handle = sound_reserve_voice(sample_handle, 50, 15, 15, 137, voice_flags);
    sound_frontend.voice[1] = voice_handle;
    front_font.bank = 253;
    front_init_render_buffers(300, 2000);
    front_configure_background(8, 7);
    front_init_background();
    front_links.draw_panes = (FRONT_LINK *)0;
    front_links.panes = (FRONT_LINK *)0;
    front_flow.all_panes_closed = (uint16)0;
    front_flow.closing = (uint16)0;
    front_attract.idle_frames = 0;
    front_flow.vsync_active = 1;
    frame_set_service(FIELD_FRONT);
    disc_wait_stream();
    frame_advance(1);
    while (front_flow.running == 1)
    {
        if (front_flow.campaign_ended == 1 && (sint16)front_flow.sel_scr == 26 && !front_briefing.from_database)
            front_flow.sel_scr = (uint16)36;
        front_select_scr((sint16)front_flow.sel_scr);
        if (front_callbacks.has_enter == 1)
        {
            scr_callback = front_callbacks.enter;
            if (scr_callback == NULL)
                abort();
            if (scr_callback->action != NULL)
                scr_callback->action();
            else
                (void)scr_callback->result();
        }
        pane = front_links.panes;
        while (pane)
        {
            pane_callback = pane->enter;
            if (pane_callback->action != NULL)
                pane_callback->action();
            else if (pane_callback->receiver_action != NULL)
                pane_callback->receiver_action(pane);
            else
                (void)pane_callback->receiver_result(pane);
            pane = pane->next_pane;
        }
        prev_panes = front_links.draw_panes;
        pane = front_links.panes;
        scr_callback = front_callbacks.update;
        has_callback = front_callbacks.has_update;
        front_callbacks.has_prev_update = (uint8)0;
        front_links.draw_panes = (FRONT_LINK *)pane;
        front_callbacks.prev_update = scr_callback;
        front_callbacks.has_prev_update = (uint8)has_callback;
        panes_ready = 0;
        if (prev_panes)
            front_free_scr_list(prev_panes);
        idle_frames = 0;
        front_hide_card_actions();
        front_flow.all_panes_closed = (uint16)0;
        front_flow.closing = (uint16)0;
        front_flow.vsync_active = 0;
        do
        {
            if (idle_frames == 2)
            {
                scr_callback = front_callbacks.idle;
                if (scr_callback == NULL)
                    abort();
                if (scr_callback->action != NULL)
                    scr_callback->action();
                else
                    (void)scr_callback->result();
            }
            if (!(sint16)front_flow.closing && front_flow.running == 1 && panes_ready == 1 && front_callbacks.has_idle)
            {
                if (idle_frames < 2)
                    ++idle_frames;
            }
            else
                idle_frames = 0;
            field_counter = (uint32)xport_frame();
            front_timing.frame_counter = field_counter;
            frame_advance(1);
            ResetGraph(1);
            PutDrawEnv(&front_render.draw);
            front_swap_render_buffers();
            front_update_scr();
            front_font.bank = 253;
            if (stream_control.device_status != 12)
            {
                sound_stop_voice(sound_frontend.voice[0]);
                sound_tick();
                sound_stop_voice(sound_frontend.voice[1]);
                sound_tick();
                disc_prompt();
                voice_handle = sound_reserve_voice(((uint32)sound_sample_handles[6]), 50, 15, 15, 256, sound_control.default_flags);
                sample_handle = sound_sample_handles[6];
                voice_flags = sound_control.default_flags;
                sound_frontend.voice[0] = voice_handle;
                voice_handle = sound_reserve_voice(sample_handle, 50, 15, 15, 137, voice_flags);
                sound_frontend.voice[1] = voice_handle;
            }
            front_draw_hints();
            front_draw_text_panel(front_text_panel);
            front_font.bank = 0;
            pane = front_links.draw_panes;
            if (pane)
                front_draw_scr_list(pane);
            front_draw_background();
            if (!(sint16)front_flow.closing && stream_control.device_status == 12)
            {
                pane = front_links.draw_panes;
                panes_ready = 1;
                while (pane)
                {
                    if ((sint16)pane->phase == 1)
                        panes_ready = 0;
                    pane = pane->next_pane;
                }
                if (panes_ready == 1)
                {
                    next_scr = front_next_scr();
                    if ((sint16)next_scr != -1)
                    {
                        front_flow.sel_scr = (uint16)next_scr;
                        front_flow.closing = (uint16)1;
                    }
                }
            }
            if (front_callbacks.has_update == 1)
            {
                scr_callback = front_callbacks.update;
                if (scr_callback == NULL)
                    abort();
                if (scr_callback->action != NULL)
                    scr_callback->action();
                else
                    (void)scr_callback->result();
            }
            if ((sint16)front_flow.closing == 1 || !front_flow.running)
                front_flow.all_panes_closed = (uint16)1;
            pane = front_links.draw_panes;
            while (pane)
            {
                pane_callback = pane->update;
                if (pane_callback->action != NULL)
                    pane_callback->action();
                else if (pane_callback->receiver_action != NULL)
                    pane_callback->receiver_action(pane);
                else
                    (void)pane_callback->receiver_result(pane);
                if ((sint16)pane->phase != 2)
                    front_flow.all_panes_closed = (uint16)0;
                pane = pane->next_pane;
            }
            frame_buttons.prev = frame_buttons.held;
            buttons = pad_update(0);
            disc_status = stream_control.device_status;
            frame_buttons.held = buttons;
            frame_buttons.pressed = (buttons ^ frame_buttons.prev) & buttons;
            if (disc_status != 12)
            {
                frame_buttons.held = 0;
                frame_buttons.pressed = 0;
            }
        } while (!(sint16)front_flow.all_panes_closed);
        has_callback = front_callbacks.has_leave;
        front_flow.vsync_active = 1;
        if (has_callback == 1)
        {
            scr_callback = front_callbacks.leave;
            if (scr_callback == NULL)
                abort();
            if (scr_callback->action != NULL)
                scr_callback->action();
            else
                (void)scr_callback->result();
        }
        pane = front_links.panes;
        while (pane)
        {
            pane_callback = pane->leave;
            if (pane_callback->action != NULL)
                pane_callback->action();
            else if (pane_callback->receiver_action != NULL)
                pane_callback->receiver_action(pane);
            else
                (void)pane_callback->receiver_result(pane);
            pane = pane->next_pane;
        }
        save_if_changed();
        if (!(sint16)front_flow.sel_scr && front_flow.attract_requested)
        {
            if ((sint32)front_attract.cycle == 4)
            {
                front_play_intro_from_menu();
                campaign_progress.filename[0] = 0;
                campaign_progress.cur.chapter = (uint16)1;
                campaign_progress.cur.mission = (uint16)1;
            }
            else if ((sint32)front_attract.cycle == 3)
            {
                front_flow.result = 7;
                mission_options.loading_model = 0;
                mission_options.loading_variant = 0;
                front_flow.running = (uint8)0;
            }
            else
            {
                next_demo = front_attract.demo_idx + 1;
                mission_options.loading_model = 0;
                mission_options.loading_variant = 0;
                front_flow.running = (uint8)0;
                front_flow.result = 6;
                demo_idx = (sint32)next_demo % 5;
                front_attract.demo_idx = demo_idx;
                demo_input.selection = demo_idx;
            }
            prev_cycle = front_attract.cycle;
            front_flow.attract_requested = 0;
            front_attract.idle_frames = 0;
            if (prev_cycle)
                front_attract.cycle = prev_cycle + 1;
            if ((sint32)front_attract.cycle >= 5)
                front_attract.cycle = 1;
            mission_options.demo_from_menu = 0;
        }
    }
    front_close_disp();
    front_free_scr_list(front_links.panes);
    front_close_background();
    front_close_render_buffers();
    frame_release_renderer();
    front_free_text_panel(front_text_panel);
    options_voice = stream_clip(&menu_missions, 18);
    mission_music = stream_clip(&menu_missions, 14);
    stream_free_idx(&menu_database);
    stream_free_idx(&menu_missions);
    stream_stop();
    stream_cancel_background();
    for (wait_frame = 0; wait_frame < 20; ++wait_frame)
    {
        frame_advance(1);
    }
    frame_advance(1);
    frame_advance(1);
    frame_set_service(FIELD_NONE);
    sound_stop_voice(sound_frontend.voice[0]);
    sound_tick();
    sound_stop_voice(sound_frontend.voice[1]);
    sound_tick();
    sound_tick();
    sound_tick();
    stream_control.check_cd_status = 0;
}

sint32 front_run(void)
{
    uint32 mission_result, training_mission, checkpoint_chapter;
    uint32 losses[4], credited_losses[4], mission_credits[4], mission_loss, total_ticks;
    uint8 *progress_flags;
    sint32 chapter, demo_from_menu;
    uint32 chapter_changed = 0;
    FUNCTION_MARKER(0x8008B2D0, "FRONT.OVL");
    front_init_video();
    front_init_character_map();
    if (save_restore_startup())
        goto run_menu;
    if ((uint32)campaign_progress.result >= 1 && (uint32)campaign_progress.result <= 4)
    {
        losses[0] = campaign_stats.losses[0];
        losses[0] += ((uint32)(sint16)mission_stats.losses[0]);
        campaign_progress.last.chapter = campaign_progress.cur.chapter;
        campaign_progress.last.mission = campaign_progress.cur.mission;
        campaign_stats.losses[0] = losses[0];
        losses[1] = campaign_stats.losses[1];
        losses[2] = campaign_stats.losses[2];
        losses[1] += ((uint32)(sint16)mission_stats.losses[1]);
        mission_loss = (uint32)(sint16)mission_stats.losses[3];
        losses[2] += ((uint32)(sint16)mission_stats.losses[2]);
        campaign_stats.losses[1] = losses[1];
        losses[3] = campaign_stats.losses[3];
        mission_credits[0] = (uint32)(sint16)mission_stats.credited_losses[0];
        campaign_stats.losses[2] = losses[2];
        credited_losses[0] = campaign_stats.credited_losses[0];
        losses[3] += mission_loss;
        credited_losses[0] += mission_credits[0];
        mission_credits[1] = (uint32)(sint16)mission_stats.credited_losses[1];
        mission_credits[2] = (uint32)(sint16)mission_stats.credited_losses[2];
        campaign_stats.credited_losses[0] = credited_losses[0];
        credited_losses[2] = campaign_stats.credited_losses[2];
        campaign_stats.losses[3] = losses[3];
        credited_losses[1] = campaign_stats.credited_losses[1];
        credited_losses[2] += mission_credits[2];
        mission_credits[3] = (uint32)(sint16)mission_stats.credited_losses[3];
        credited_losses[1] += mission_credits[1];
        campaign_stats.credited_losses[1] = credited_losses[1];
        credited_losses[3] = campaign_stats.credited_losses[3];
        campaign_stats.credited_losses[2] = credited_losses[2];
        total_ticks = campaign_stats.ticks;
        credited_losses[3] += mission_credits[3];
        total_ticks += mission_stats.ticks;
        campaign_stats.credited_losses[3] = credited_losses[3];
        campaign_stats.ticks = total_ticks;
    }
    if ((sint16)campaign_progress.result == 2 && (sint16)campaign_progress.next.chapter == 95 && campaign_progress.chapter_flags[7] & 2 && campaign_progress.chapter_flags[15] & 2)
        campaign_progress.next.chapter = (uint16)96;
    mission_result = (uint32)(sint16)campaign_progress.result;
    front_flow.training_prompt = 0;
    if (mission_result == 0)
    {
        campaign_progress.checkpoint.chapter = (uint16)1;
        campaign_progress.checkpoint.mission = (uint16)1;
        front_snapshot_settings();
        goto run_menu;
    }
    if (mission_result == 8)
    {
        campaign_reset();
        goto run_menu;
    }
    if (mission_result == 7)
    {
        campaign_progress.next.mission = campaign_progress.checkpoint.mission;
        campaign_progress.cur.mission = campaign_progress.checkpoint.mission;
        demo_from_menu = (sint16)mission_options.demo_from_menu;
        campaign_progress.next.chapter = campaign_progress.checkpoint.chapter;
        campaign_progress.cur.chapter = campaign_progress.checkpoint.chapter;
        if (demo_from_menu == 1)
            front_flow.entry_scr = demo_input.selection == 0xFFFFFFFF ? 23 : 37;
        else
            front_flow.entry_scr = 0;
        goto run_menu;
    }
    front_flow.entry_scr = 38;
    chapter = (sint16)campaign_progress.cur.chapter;
    missions_since_snapshot += 1;
    if (chapter == 0)
    {
        training_mission = campaign_progress.cur.mission;
        campaign_progress.next.chapter = (uint16)0;
        front_flow.entry_scr = 35;
        campaign_progress.next.mission = (uint16)(training_mission + 1);
        if (mission_result == 5)
        {
            campaign_progress.mission_flags[0][(uint32)(sint32)(sint16)training_mission] = (uint8)1;
            if ((sint16)campaign_progress.cur.mission == 6)
            {
                checkpoint_chapter = campaign_progress.checkpoint.chapter;
                front_flow.entry_scr = mission_result;
                if (checkpoint_chapter - 1 >= 89)
                {
                    campaign_progress.checkpoint.chapter = (uint16)1;
                    campaign_progress.checkpoint.mission = (uint16)1;
                }
                campaign_progress.next.chapter = campaign_progress.checkpoint.chapter;
                campaign_progress.next.mission = campaign_progress.checkpoint.mission;
            }
        }
    }
    else if (chapter < 90)
    {
        progress_flags = campaign_progress.mission_flags[(uint32)chapter];
        progress_flags += (uint32)(sint32)((sint16)campaign_progress.cur.mission);
        *progress_flags = (uint8)(*progress_flags | (mission_result == 2 ? 2 : 1));
        chapter = (sint16)campaign_progress.cur.chapter;
        if (((sint16)campaign_progress.next.chapter) != chapter)
        {
            mission_result = (uint32)(sint16)campaign_progress.result;
            chapter_changed = 1;
            progress_flags = campaign_progress.chapter_flags + (uint32)chapter;
            *progress_flags = (uint8)(*progress_flags | (mission_result == 2 ? 2 : 1));
        }
        if ((sint16)campaign_stats.failure_streak >= 2)
        {
            campaign_progress.next.chapter = (uint16)90;
            campaign_stats.failure_streak = (uint16)0;
        }
        campaign_progress.checkpoint.chapter = campaign_progress.next.chapter;
        campaign_progress.checkpoint.mission = campaign_progress.next.mission;
    }
    if ((sint16)campaign_progress.next.chapter == 90)
    {
        front_flow.entry_scr = 41;
        front_flow.training_prompt = 1;
    }
    campaign_progress.cur.mission = campaign_progress.next.mission;
    campaign_progress.cur.chapter = campaign_progress.next.chapter;
    if (chapter_changed == 1)
        front_snapshot_settings();
run_menu:
    save_if_changed();
    front_reset_code_text();
    front_flow.result = 1;
    sound_reset_voices();
    front_menu_loop();
    render_reset();
    return (sint16)front_flow.result;
}

uint32 front_configure_layer(uint32 layer, uint32 mode, uint32 tex)
{
    uint32 layer_idx = layer ? 1 : 0;
    uint32 prev_mode, cur_tex;
    FUNCTION_MARKER(0x800B2680, "FRONT.OVL");
    prev_mode = front_hints.layers[layer_idx].mode;
    if (prev_mode != 0xFFFFFFFF)
        front_hints.layers[layer_idx].saved_mode = prev_mode;
    cur_tex = front_hints.layers[layer_idx].tex;
    if (tex != cur_tex)
        front_hints.layers[layer_idx].requested_tex = tex;
    if (prev_mode == mode)
        front_hints.layers[layer_idx].mode = mode;
    front_hints.layers[layer_idx].requested_mode = mode;
    return cur_tex;
}

void front_tick_field(void)
{
    uint32 idle_frames, cycle, pan_product;
    sint32 volume;
    FUNCTION_MARKER(0x8008DA54, "FRONT.OVL");
    if (front_flow.vsync_active != 1 || stream_control.device_status != 12)
        return;
    if (!front_flow.attract_requested)
    {
        if (!stream_slots.active->state && !(sint16)front_flow.sel_scr)
        {
            idle_frames = front_attract.idle_frames;
            cycle = front_attract.cycle;
            ++idle_frames;
            front_attract.idle_frames = idle_frames;
            if ((sint32)cycle > 0 && (sint32)idle_frames >= 601)
                front_flow.attract_requested = 1;
            else if ((sint32)front_attract.idle_frames >= 1801)
            {
                front_flow.attract_requested = 1;
                front_attract.cycle = 1;
            }
        }
    }
    sound_tick();
    volume = (sint16)audio_settings.effects;
    if (volume < 0)
        volume += 3;
    sound_set_voice_volume(sound_frontend.voice[0], (uint32)volume >> 2 & 0xFF);
    volume = (sint16)audio_settings.effects;
    if (volume < 0)
        volume += 3;
    sound_set_voice_volume(sound_frontend.voice[1], (uint32)volume >> 2 & 0xFF);
    pan_product = (uint32)rsin((sint32)(front_timing.frame_counter << 5)) * 15;
    sound_set_voice_depth(sound_frontend.voice[0], (uint32)(((sint32)pan_product >> 12) + 15 & 0xFF));
    pan_product = (uint32)rcos((sint32)(front_timing.frame_counter << 5)) * 15;
    sound_set_voice_pan(sound_frontend.voice[0], (uint32)(((sint32)pan_product >> 12) + 15 & 0xFF));
    pan_product = (uint32)rcos((sint32)(front_timing.frame_counter << 6)) * 15;
    sound_set_voice_depth(sound_frontend.voice[1], (uint32)(((sint32)pan_product >> 12) + 15 & 0xFF));
    pan_product = (uint32)rsin((sint32)(front_timing.frame_counter << 6)) * 15;
    sound_set_voice_pan(sound_frontend.voice[1], (uint32)(((sint32)pan_product >> 12) + 15 & 0xFF));
}

void front_clear_menu_transition(void)
{
    FUNCTION_MARKER(0x800A5708, "FRONT.OVL");
    front_flow.menu_transition = (uint16)0;
}

void front_update_scr(void)
{
    uint32 idle_frames, cycle, pan_product;
    sint32 volume;
    FUNCTION_MARKER(0x8008D864, "FRONT.OVL");
    if (!front_flow.attract_requested)
    {
        if (!stream_slots.active->state && !(sint16)front_flow.sel_scr)
        {
            idle_frames = front_attract.idle_frames;
            cycle = front_attract.cycle;
            ++idle_frames;
            front_attract.idle_frames = idle_frames;
            if ((sint32)cycle > 0 && (sint32)idle_frames >= 601)
            {
                front_flow.attract_requested = 1;
                front_clear_menu_transition();
            }
            else if ((sint32)front_attract.idle_frames >= 1801)
            {
                front_flow.attract_requested = 1;
                front_clear_menu_transition();
                front_attract.cycle = 1;
            }
        }
    }
    stream_update();
    sound_tick();
    volume = (sint16)audio_settings.effects;
    if (volume < 0)
        volume += 3;
    sound_set_voice_volume(sound_frontend.voice[0], (uint32)volume >> 2 & 0xFF);
    volume = (sint16)audio_settings.effects;
    if (volume < 0)
        volume += 3;
    sound_set_voice_volume(sound_frontend.voice[1], (uint32)volume >> 2 & 0xFF);
    pan_product = (uint32)rsin((sint32)(front_timing.frame_counter << 5)) * 15;
    sound_set_voice_depth(sound_frontend.voice[0], (uint32)(((sint32)pan_product >> 12) + 15 & 0xFF));
    pan_product = (uint32)rcos((sint32)(front_timing.frame_counter << 5)) * 15;
    sound_set_voice_pan(sound_frontend.voice[0], (uint32)(((sint32)pan_product >> 12) + 15 & 0xFF));
    pan_product = (uint32)rcos((sint32)(front_timing.frame_counter << 6)) * 15;
    sound_set_voice_depth(sound_frontend.voice[1], (uint32)(((sint32)pan_product >> 12) + 15 & 0xFF));
    pan_product = (uint32)rsin((sint32)(front_timing.frame_counter << 6)) * 15;
    sound_set_voice_pan(sound_frontend.voice[1], (uint32)(((sint32)pan_product >> 12) + 15 & 0xFF));
}

uint32 front_reset_saved_action(void)
{
    FUNCTION_MARKER(0x8008B848, "FRONT.OVL");
    front_menu.scr_action[43] = (uint16)31;
    return 31;
}

uint32 front_leave_menu(void)
{
    uint32 ox, oy;
    FUNCTION_MARKER(0x8008F384, "FRONT.OVL");
    front_flow.running = (uint8)0;
    front_clear_menu_transition();
    if (video_standard)
    {
        ox = video_saved_origin[VIDEO_PAL].x;
        oy = video_saved_origin[VIDEO_PAL].y;
    }
    else
    {
        ox = video_saved_origin[VIDEO_NTSC].x;
        oy = video_saved_origin[VIDEO_NTSC].y;
    }
    video_origin.x = ox;
    video_origin.y = oy;
    return ox;
}

void front_request_credits(void)
{
    FUNCTION_MARKER(0x800A9F14, "FRONT.OVL");
    front_flow.result = 7;
    mission_options.loading_model = 0;
    mission_options.loading_variant = 0;
    front_attract.cycle = 0;
    demo_input.selection = 0xFFFFFFFF;
    front_leave_menu();
}

void front_request_demo_recording(void)
{
    FUNCTION_MARKER(0x800A9724, "FRONT.OVL");
    front_flow.result = 5;
    front_campaign_map.complete_requested = (uint8)1;
    mission_options.demo_from_menu = 1;
    front_clear_menu_transition();
}

void front_request_demo_playback(void)
{
    sint32 action;
    FUNCTION_MARKER(0x800A9768, "FRONT.OVL");
    front_flow.result = 6;
    action = (sint16)front_flow.sel_action;
    front_attract.cycle = 0;
    mission_options.demo_from_menu = 1;
    demo_input.selection = action - 31;
    front_leave_menu();
}

uint32 front_finish_mode_transition(FRONT_LINK *pane)
{
    FUNCTION_MARKER(0x80095D5C, "FRONT.OVL");
    if ((sint16)front_flow.closing == 1)
    {
        pane->phase = (uint16)2;
        return 2;
    }
    pane->phase = (uint16)0;
    return 11;
}
