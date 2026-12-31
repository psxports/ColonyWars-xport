#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "psx_stream.h"

static sint32 game_init_options(void);
static sint32 system_enter_critical(void);
static void system_exit_critical(void);
static uint32 game_entry(void);

static sint16 overlay_mode;
static uint32 quit_requested;

void xport_main(void)
{
    psx_native_set_vblank_present(0);
    frame_set_service(FIELD_NONE);
    overlay_mode = 2;
    camera_state.basis_selector = 1;
    render_init_depth_mode();
    font_register_sprs();
    pad_init_state();
    training_reset();
    cfg_reset();
    flight_hud_reset();
    sound_control.master = 255;
    sound_control.default_flags = 2;
    front_database_audio.deadline = 900;
    front_preview.light_fade = 11;
    front_celestial_first_load = 1;
    if (!gpu_register_packet_range(front_celestial_rings, (uint32)sizeof(front_celestial_rings)))
        abort();
    front_input_reset();
    memcpy(front_control_diagrams, front_control_diagram_defaults, sizeof(front_control_diagrams));
    scene_loading = scene_loading_defaults;
    random_streams.shared_seed = 0x12345678;
    random_streams.scene_seed = 0x12345678;
    video_standard = VIDEO_NTSC;
    video_tex_blend = 1;
    video_view = video_default_view;
    save_load_startup();
    game_entry();
}

static uint32 game_main_loop(void)
{
    uint32 overlay_reservation;
    uint32 quit;
    uint16 saved_chapter;
    uint16 saved_mission;
    sint16 saved_camera_mode;
    uint16 saved_view_mode;
    FUNCTION_MARKER(0x8001EE8C, "SLUS_005.43");
    pad_init_profiles();
    if (overlay_mode == 2)
    {
        overlay_reservation = overlay_reserve_front();
        video_init_front();
    }
    res_init_catalog();
    sound_init_level(0, 255);
    system_enter_critical();
    pad_init_ports();
    system_exit_critical();
    font_init();
    game_init_options();
    for (;;)
    {
        quit = quit_requested;
        if (quit)
            return quit;
        CdDataCallback(0);
        CdReadyCallback(0);
        if (!video_standard)
            CdSyncCallback(0);
        switch ((overlay_mode))
        {
            case 1:
                render_alloc_buffers();
                overlay_reservation = overlay_prepare_scene(1);
                overlay_mode = (sint16)overlay_run(scene_run, overlay_reservation);
                render_free_buffers();
                break;
            case 2:
                demo_input.mode = 0;
                overlay_mode = (sint16)overlay_run(front_run, overlay_reservation);
                break;
            case 3:
                demo_input.mode = 0;
                overlay_reservation = overlay_prepare_scene(0);
                overlay_mode = (sint16)overlay_run(front_run, overlay_reservation);
                break;
            case 5:
                render_alloc_buffers();
                overlay_reservation = overlay_prepare_scene(1);
                demo_input.mode = 1;
                saved_chapter = campaign_progress.cur.chapter;
                saved_mission = campaign_progress.cur.mission;
                saved_camera_mode = (sint16)camera_state.mode;
                overlay_mode = (sint16)overlay_run(scene_run, overlay_reservation);
                camera_state.mode = saved_camera_mode;
                campaign_progress.result = (uint16)7;
                campaign_progress.cur.chapter = saved_chapter;
                campaign_progress.cur.mission = saved_mission;
                render_free_buffers();
                break;
            case 6:
                saved_view_mode = disp_options.view_mode;
                render_alloc_buffers();
                overlay_reservation = overlay_prepare_scene(1);
                demo_input.mode = 2;
                saved_chapter = campaign_progress.cur.chapter;
                saved_mission = campaign_progress.cur.mission;
                saved_camera_mode = (sint16)camera_state.mode;
                overlay_mode = (sint16)overlay_run(scene_run, overlay_reservation);
                camera_state.mode = saved_camera_mode;
                campaign_progress.result = (uint16)7;
                campaign_progress.cur.chapter = saved_chapter;
                campaign_progress.cur.mission = saved_mission;
                render_free_buffers();
                disp_options.view_mode = saved_view_mode;
                break;
            case 7:
                render_alloc_buffers();
                overlay_reservation = overlay_prepare_scene(1);
                saved_chapter = campaign_progress.cur.chapter;
                saved_mission = campaign_progress.cur.mission;
                campaign_progress.cur.chapter = (uint16)1;
                campaign_progress.cur.mission = (uint16)5;
                campaign_progress.credits_active = 1;
                overlay_mode = (sint16)overlay_run(scene_run, overlay_reservation);
                campaign_progress.result = (uint16)7;
                campaign_progress.cur.chapter = saved_chapter;
                campaign_progress.cur.mission = saved_mission;
                render_free_buffers();
                campaign_progress.credits_active = 0;
                break;
            default:
                break;
        }
        disc_wait_valid();
        scene_clear_transition();
    }
}

void diagnostic_report(uint32 code, intptr message, intptr detail)
{
    FUNCTION_MARKER(0x8001F9A4, "SLUS_005.43");
    /* Original release body only spills arguments and returns */
}

static uint32 game_init_defaults(void)
{
    uint32 pal;
    FUNCTION_MARKER(0x80010030, "SLUS_005.43");
    campaign_progress.cur.chapter = (uint16)0;
    campaign_progress.next.chapter = (uint16)0;
    campaign_progress.cur.mission = (uint16)0;
    campaign_progress.next.mission = (uint16)0;
    campaign_progress.checkpoint.chapter = (uint16)0;
    campaign_progress.checkpoint.mission = (uint16)0;
    campaign_progress.filename[0] = 0;
    scene_files.tex_page = "ONE.BOT";
    scene_files.tex_info = "ONE.INF";
    scene_files.object_list = "OBJECTS.ZER";
    scene_files.intro_pending = 1;

    pal = video_standard;
    video_saved_origin[VIDEO_PAL].x = 8;
    video_saved_origin[VIDEO_PAL].y = 20;
    video_saved_origin[VIDEO_NTSC].x = 0;
    video_saved_origin[VIDEO_NTSC].y = 0;
    if (pal)
    {
        video_origin.x = 8;
        video_origin.y = 20;
    }
    else
    {
        video_origin.x = 0;
        video_origin.y = 0;
    }
    language_idx = 0;
    return pal;
}

static sint32 game_init_services(void)
{
    FUNCTION_MARKER(0x8001F440, "SLUS_005.43");
    ResetCallback();
    InitGeom();
    CdInit();
    game_init_defaults();
    return heap_init();
}

static sint32 game_init_options(void)
{
    sint32 effects_level;
    FUNCTION_MARKER(0x8001F9D0, "SLUS_005.43");
    player_defaults.weapon_defaults[0] = 1;
    audio_settings.music = (uint16)24575;
    audio_settings.effects = (uint16)191;
    audio_settings.voice = (uint16)24575;
    disp_options.chapter_movies = 1;
    disp_options.messages = 1;
    audio_settings.output = (uint16)2;
    disp_options.view_mode = 0;
    campaign_stats.losses[0] = 0;
    campaign_stats.losses[1] = 0;
    campaign_stats.losses[2] = 0;
    campaign_stats.losses[3] = 0;
    campaign_stats.credited_losses[0] = 0;
    campaign_stats.credited_losses[1] = 0;
    campaign_stats.credited_losses[2] = 0;
    campaign_stats.credited_losses[3] = 0;
    campaign_stats.ejections = 0;
    campaign_stats.ticks = 0;
    campaign_stats.failure_streak = (uint16)0;
    mission_options.loading_model = 0;
    campaign_clear_mission_flags();
    effects_level = (sint16)audio_settings.effects;
    sound_set_level(effects_level);
    return effects_level;
}

static sint32 system_enter_critical(void)
{
    FUNCTION_MARKER(0x8005A280, "SLUS_005.43");
    return EnterCriticalSectionPSX();
}

static void system_exit_critical(void)
{
    FUNCTION_MARKER(0x8005A290, "SLUS_005.43");
    ExitCriticalSection();
}

static uint32 game_entry(void)
{
    FUNCTION_MARKER(0x8001F490, "SLUS_005.43");
    /* The native CRT owns compiler initialization */
    /* Native C uses the host call stack */
    game_init_services();
    return game_main_loop();
}
