#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "psx_press.h"
#include "psx_stream.h"
#include "psx_gpu.h"

FRONT_MOVIE front_movie;

typedef struct FRONT_MOVIE_PATH
{
    const char *original_name;
    const char *runtime_path;
} FRONT_MOVIE_PATH;

static const FRONT_MOVIE_PATH front_movie_paths[] = {
    {"ACT/ACT1.STR",  "DATA/1/ACT/ACT1.STR" },
    {"ACT/ACT10.STR", "DATA/2/ACT/ACT10.STR"},
    {"ACT/ACT11.STR", "DATA/2/ACT/ACT11.STR"},
    {"ACT/ACT12.STR", "DATA/2/ACT/ACT12.STR"},
    {"ACT/ACT13.STR", "DATA/2/ACT/ACT13.STR"},
    {"ACT/ACT14.STR", "DATA/2/ACT/ACT14.STR"},
    {"ACT/ACT15.STR", "DATA/2/ACT/ACT15.STR"},
    {"ACT/ACT16.STR", "DATA/2/ACT/ACT16.STR"},
    {"ACT/ACT17.STR", "DATA/2/ACT/ACT17.STR"},
    {"ACT/ACT18.STR", "DATA/2/ACT/ACT18.STR"},
    {"ACT/ACT2.STR",  "DATA/1/ACT/ACT2.STR" },
    {"ACT/ACT3.STR",  "DATA/1/ACT/ACT3.STR" },
    {"ACT/ACT4.STR",  "DATA/1/ACT/ACT4.STR" },
    {"ACT/ACT5.STR",  "DATA/1/ACT/ACT5.STR" },
    {"ACT/ACT6.STR",  "DATA/1/ACT/ACT6.STR" },
    {"ACT/ACT7.STR",  "DATA/1/ACT/ACT7.STR" },
    {"ACT/ACT8.STR",  "DATA/1/ACT/ACT8.STR" },
    {"ACT/ACT9.STR",  "DATA/2/ACT/ACT9.STR" },
    {"END/END1.STR",  "DATA/1/END/END1.STR" },
    {"END/END2.STR",  "DATA/2/END/END2.STR" },
    {"END/END3.STR",  "DATA/2/END/END3.STR" },
    {"END/END4.STR",  "DATA/2/END/END4.STR" },
    {"END/END5.STR",  "DATA/2/END/END5.STR" },
    {"END/END6.STR",  "DATA/2/END/END6.STR" },
    {"INTRO.STR",     "DATA/1/INTRO.STR"    },
    {"LOGO.STR",      "DATA/1/LOGO.STR"     },
};

typedef struct FRONT_MOVIE_PRESERVED_PAGES
{
    uint32 *pix;
    uint32 restored;
} FRONT_MOVIE_PRESERVED_PAGES;

typedef struct FRONT_MOVIE_CONTEXT
{
    FRONT_MOVIE_PRESERVED_PAGES pages;
    DISPENV last_disp;
    uint32 presented;
    uint32 src_started;
} FRONT_MOVIE_CONTEXT;

static void front_set_movie_limit(const char *path)
{
    static const struct
    {
        const char *name;
        sint16 pal_frames;
    } limits[] = {
        {"INTRO.STR;1", 2766},
        {"ACT1.STR;1",  1110},
        {"ACT2.STR;1",  958 },
        {"ACT3.STR;1",  970 },
        {"ACT4.STR;1",  1025},
        {"ACT5.STR;1",  920 },
        {"ACT6.STR;1",  790 },
        {"ACT7.STR;1",  950 },
        {"ACT8.STR;1",  942 },
        {"ACT9.STR;1",  902 },
        {"ACT10.STR;1", 1062},
        {"ACT11.STR;1", 1000},
        {"ACT12.STR;1", 882 },
        {"ACT13.STR;1", 1040},
        {"ACT14.STR;1", 900 },
        {"ACT15.STR;1", 940 },
        {"ACT16.STR;1", 1055},
        {"ACT17.STR;1", 1012},
        {"ACT18.STR;1", 1040},
        {"END1.STR;1",  1690},
        {"END2.STR;1",  1688},
        {"END3.STR;1",  1690},
        {"END4.STR;1",  1690},
        {"END5.STR;1",  1830},
        {"END6.STR;1",  2455},
    };

    FUNCTION_MARKER(0x800895C8, "FRONT.OVL");
    const char *path_suffix = path + strlen(path) - 8;
    for (uint32 i = 0; i < sizeof(limits) / sizeof(limits[0]); ++i)
    {
        const char *name = limits[i].name;
        if (strcmp(path_suffix, name + strlen(name) - 8) == 0)
        {
            sint16 pal_frames = limits[i].pal_frames;
            front_movie.limit = video_standard ? pal_frames : (sint16)(pal_frames * 30 / 25);
            return;
        }
    }
    front_movie.limit = 20000;
}

static const char *front_movie_resolve_path(const char *path)
{
    char relative_path[64];
    size_t path_len;
    uint32 char_idx, path_idx;
    if (path == NULL)
        return NULL;
    while (*path == '/' || *path == '\\')
    {
        ++path;
    }
    path_len = strcspn(path, ";");
    if (path_len == 0 || path_len >= sizeof(relative_path))
        return NULL;
    if (path[path_len] != 0 && strcmp(path + path_len, ";1") != 0)
        return NULL;
    for (char_idx = 0; char_idx < path_len; ++char_idx)
    {
        relative_path[char_idx] = path[char_idx] == '\\' ? '/' : path[char_idx];
    }
    relative_path[path_len] = 0;
    for (path_idx = 0; path_idx < sizeof(front_movie_paths) / sizeof(front_movie_paths[0]); ++path_idx)
    {
        if (strcmp(relative_path, front_movie_paths[path_idx].original_name) == 0)
            return front_movie_paths[path_idx].runtime_path;
    }
    return NULL;
}

static void front_movie_build_presentation(XportFmvPresentation *presentation)
{
    memset(presentation, 0, sizeof(*presentation));
    presentation->width = 320;
    presentation->height = 240;
    presentation->video_y = 24 + (video_standard != 0 ? 8 : 4);
    presentation->screen_x = (sint16)(uint32)video_origin.x;
    presentation->screen_y = (sint16)(uint32)video_origin.y;
}

static sint32 front_movie_save_pages(FRONT_MOVIE_PRESERVED_PAGES *state, uint32 *pix)
{
    PSX_RECT rect = {0, 0, 480, 496};
    state->pix = pix;
    state->restored = 0;
    return StoreImage(&rect, pix) == 0;
}

static sint32 front_movie_restore_page_layout(FRONT_MOVIE_PRESERVED_PAGES *state)
{
    PSX_RECT rect = {0, 0, 480, 240};
    if (state->restored == 0)
        return 1;
    if (StoreImage(&rect, state->pix) < 0)
        return 0;
    rect.y = 240;
    if (StoreImage(&rect, state->pix + 61440) < 0)
        return 0;
    rect.y = 0;
    if (LoadImagePSX(&rect, state->pix) < 0)
        return 0;
    rect.y = 256;
    if (LoadImagePSX(&rect, state->pix + 61440) < 0)
        return 0;
    rect.y = 240;
    rect.h = 16;
    return LoadImagePSX(&rect, state->pix + 57600) == 0;
}

static void front_movie_clear_after_playback(uint32 bottom_height)
{
    PSX_RECT rect;
    SetDispMask(0);
    rect.x = 0;
    rect.y = 0;
    rect.w = 640;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    rect.x = 0;
    rect.y = 256;
    rect.w = 640;
    rect.h = (sint16)bottom_height;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
}

static sint32 front_movie_restore_background(void *context, uint32 src_number)
{
    FRONT_MOVIE_PRESERVED_PAGES *state = (FRONT_MOVIE_PRESERVED_PAGES *)context;
    PSX_RECT rect = {0, 0, 480, 240};
    if (state->restored != 0)
        return 1;
    if (LoadImagePSX(&rect, state->pix) < 0)
        return 0;
    rect.y = 240;
    if (LoadImagePSX(&rect, state->pix + 61440) < 0)
        return 0;
    state->restored = 1;
    return 1;
}

static sint32 front_movie_on_frame(void *context, uint32 src_number)
{
    FRONT_MOVIE_CONTEXT *state = (FRONT_MOVIE_CONTEXT *)context;
    if (state->pages.pix != NULL && !front_movie_restore_background(&state->pages, src_number))
        return 0;
    if (state->src_started == 0)
    {
        front_movie.first_frame_tick = (uint32)xport_frame();
        state->src_started = 1;
    }
    front_movie.src_frame = (uint16)src_number;
    return 1;
}

static sint32 front_movie_capture_disp(void *context)
{
    FRONT_MOVIE_CONTEXT *state = (FRONT_MOVIE_CONTEXT *)context;
    if (xport_fmv_ready())
    {
        if (!gpu_get_display_env(&state->last_disp))
            return 0;
        state->presented = 1;
    }
    return 1;
}

static sint32 front_movie_finish(void *context, uint32 step)
{
    return front_movie_capture_disp(context) ? 0 : -1;
}

static uint32 front_play_movie(const char *path)
{
    FRONT_MOVIE_CONTEXT state;
    XportFmvPresentation presentation;
    const char *runtime_path = front_movie_resolve_path(path);
    uint32 clear_height = video_standard != 0 ? 256 : 224;
    uint32 final_frame;
    sint32 result;
    if (runtime_path == NULL)
        return 0;
    memset(&state, 0, sizeof(state));
    front_set_movie_limit(path);
    final_frame = front_movie.limit < 0 ? 1 : (uint32)(sint32)front_movie.limit + 1;
    front_movie.result = 0;
    front_movie.src_frame = 0;
    front_movie_build_presentation(&presentation);
    presentation.context = &state;
    presentation.frame = front_movie_on_frame;
    presentation.tick = front_movie_capture_disp;
    presentation.finish = front_movie_finish;
    presentation.controllers = 1;
    presentation.skip_buttons = PADstart | PADRdown;
    if (front_movie.clear_disp == 0)
    {
        state.pages.pix = (uint32 *)malloc(119040 * sizeof(uint32));
        if (state.pages.pix == NULL)
            return 0;
        DrawSync(0);
        if (!front_movie_save_pages(&state.pages, state.pages.pix))
        {
            free(state.pages.pix);
            return 0;
        }
    }
    result = xport_fmv_play_presented(runtime_path, final_frame, 0, &presentation);
    if (!stream_mount_xa())
        result = -1;
    if (state.pages.pix != NULL)
    {
        if (!front_movie_restore_page_layout(&state.pages))
            result = -1;
        free(state.pages.pix);
    }
    if (state.presented != 0)
    {
        if (state.last_disp.disp.y == 240)
            state.last_disp.disp.y = 256;
        PutDispEnv(&state.last_disp);
        SetDispMask(1);
    }
    if (front_movie.clear_disp != 0 && state.src_started != 0)
        front_movie_clear_after_playback(clear_height);
    if (result < 0)
        return 0;
    front_movie.result = result == 2 ? 2 : 1;
    return 1;
}

sint32 front_play_movie_with_sound_reset(const char *path, uint32 frame_rate)
{
    FUNCTION_MARKER(0x8008ABA4, "FRONT.OVL");
    sound_reset_voices();
    front_movie.rate = frame_rate;
    front_movie.prev_frame = -1;
    front_movie.status = 0;
    front_movie.timeouts = 0;
    front_movie.start_tick = (uint32)xport_frame();
    front_movie.clear_disp = 1;
    front_movie.delay = 0;
    front_play_movie(path);
    return (sint16)front_movie.status;
}

void front_intro(void)
{
    FUNCTION_MARKER(0x8008E05C, "FRONT.OVL");
    SetDispMask(0);
    frame_set_service(FIELD_NONE);
    front_flow.vsync_active = 0;
    sound_tick();
    sound_tick();
    sound_tick();
    sound_tick();
    if (scene_files.intro_pending)
    {
        front_movie.intro_active = 1;
        front_movie.intro_finished = 0;
        front_play_movie_with_sound_reset("\\INTRO.STR;1", 30);
        frame_advance(1);
        SetDispMask(0);
        front_movie.intro_active = 0;
        front_movie.intro_finished = 1;
    }
    scene_files.intro_pending = 0;
}

static void front_play_menu_movie(const char *path, uint32 frame_rate)
{
    DISPENV disp;
    DRAWENV draw;
    PSX_RECT rect;
    uint32 wait_frame, ox, oy, sample_handle, flags;
    sint32 voice_handle;
    FUNCTION_MARKER(0x800A93B8, "FRONT.OVL");
    frame_advance(1);
    ResetGraph(1);
    PutDrawEnv(&front_render.draw);
    front_swap_render_buffers();
    front_update_scr();
    stream_stop();
    stream_cancel_background();
    for (wait_frame = 0; wait_frame < 20; ++wait_frame)
    {
        frame_advance(1);
        front_update_scr();
    }
    frame_set_service(FIELD_NONE);
    sound_stop_voice(sound_frontend.voice[0]);
    sound_tick();
    sound_stop_voice(sound_frontend.voice[1]);
    sound_tick();
    sound_tick();
    sound_tick();
    front_play_movie_with_sound_reset(path, frame_rate);
    DrawSync(0);
    SetDispMask(0);
    disp = front_render.disp;
    draw = front_render.draw;
    ox = video_origin.x;
    oy = video_origin.y;
    disp.screen.h = 240;
    draw.dfe = 0;
    disp.screen.x = (sint16)ox;
    disp.screen.y = (sint16)oy;
    PutDrawEnv(&draw);
    PutDispEnv(&disp);
    frame_advance(1);
    rect.x = 0;
    rect.y = 0;
    rect.w = 640;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    frame_advance(1);
    rect.x = 0;
    rect.y = 256;
    rect.w = 640;
    rect.h = 256;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    PutDispEnv(&front_render.disp);
    frame_advance(1);
    SetDispMask(1);
    voice_handle = sound_reserve_voice((sint32)((uint32)sound_sample_handles[6]), 50, 15, 15, 256, sound_control.default_flags);
    sample_handle = sound_sample_handles[6];
    flags = sound_control.default_flags;
    sound_frontend.voice[0] = voice_handle;
    voice_handle = sound_reserve_voice((sint32)sample_handle, 50, 15, 15, 137, flags);
    sound_frontend.voice[1] = voice_handle;
    frame_advance(1);
    frame_set_service(FIELD_FRONT);
}

void front_play_intro_from_menu(void)
{
    FUNCTION_MARKER(0x800A96B4, "FRONT.OVL");
    front_play_menu_movie("\\INTRO.STR;1", 30);
}

void front_play_requested_intro(void)
{
    FUNCTION_MARKER(0x800A96E4, "FRONT.OVL");
    if (front_movie.intro_requested != 0)
    {
        front_play_intro_from_menu();
        front_movie.intro_requested = 0;
    }
}

uint32 front_request_intro(void)
{
    FUNCTION_MARKER(0x800A9710, "FRONT.OVL");
    front_movie.intro_requested = 1;
    return 1;
}

void front_play_numbered_movie(sint32 movie_number)
{
    char path[32];
    FUNCTION_MARKER(0x800AC880, "FRONT.OVL");
    if (movie_number < 20)
        sprintf(path, "\\ACT\\ACT%d.STR;1", movie_number);
    else
        sprintf(path, "\\END\\END%d.STR;1", movie_number - 20);
    front_play_menu_movie(path, 30);
}
