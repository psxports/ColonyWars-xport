#include "game_functions.h"
#include "native_dispatch.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Unresolved until the original PsyQ graph type storage is audited */
const uint32 xport_gpu_graph_type_address = 0u;

/* Unresolved CD bindings until original storage is audited */
const uint32 xport_cd_sync_callback_address = 0u;
const uint32 xport_cd_ready_callback_address = 0u;
const uint32 xport_cd_status_address = 0u;
const uint32 xport_cd_setloc_table_address = 0u;

static void game_load_initial_storage(void)
{
    size_t size;
    size_t copied;
    if (!xport_file_size("DATA/CW_BOOT.BIN", &size) || size != 0x64800u ||
        !xport_file_read("DATA/CW_BOOT.BIN", psx_addr(0x80010000, 0x64800), 0x64800u, &copied) || copied != 0x64800u)
    {
#ifndef NDEBUG
        fprintf(stderr, "Cannot load exact native boot data: %d\n", errno);
#endif
        abort();
    }
}

void xport_main(void)
{
    radial_mesh_active = 0;
    memset(&camera_state, 0, sizeof(camera_state));
    camera_state.basis_selector = 1;
    primitives_reset();
    game_font_reset();
    memset(texture_atlas, 0, sizeof(texture_atlas));
    controller_reset();
    memset(&frame_buttons, 0, sizeof(frame_buttons));
    memset(&scene_files, 0, sizeof(scene_files));
    memset(&campaign_progress, 0, sizeof(campaign_progress));
    memset(&campaign_stats, 0, sizeof(campaign_stats));
    memset(&mission_stats, 0, sizeof(mission_stats));
    memset(&lighting, 0, sizeof(lighting));
    memset(stream_requests, 0, sizeof(stream_requests));
    memset(stream_queue, 0, sizeof(stream_queue));
    memset(&sound_scene, 0, sizeof(sound_scene));
    flashes_reset();
    particles_reset();
    effects_reset();
    memset(&object_pool, 0, sizeof(object_pool));
    memset(&target_geometry, 0, sizeof(target_geometry));
    training_reset();
    active_fragments = 0;
    frame_vsync_sample = 0;
    memset(&collision_state, 0, sizeof(collision_state));
    memset(&game_model_textures, 0, sizeof(game_model_textures));
    memset(&model_table, 0, sizeof(model_table));
    model_target_phase = 0;
    memset(&game_model_load, 0, sizeof(game_model_load));
    game_level_token_mode = 0u;
    memset(&player_defaults, 0, sizeof(player_defaults));
    memset(&mission_limits, 0, sizeof(mission_limits));
    game_reset_configuration();
    memset(&game_flight, 0, sizeof(game_flight));
    flight_hud_reset();
    memset(&sound_frontend, 0, sizeof(sound_frontend));
    memset(&sound_hangar, 0, sizeof(sound_hangar));
    memset(&sound_control, 0, sizeof(sound_control));
    sound_control.master = 255;
    sound_control.default_flags = 2;
    memset(sound_sample_handles, 0, sizeof(sound_sample_handles));
    memset(sound_samples, 0, sizeof(sound_samples));
    memset(sound_channels, 0, sizeof(sound_channels));
    memset(sound_voices, 0, sizeof(sound_voices));
    memset(sound_saved_volume, 0, sizeof(sound_saved_volume));
    memset(sound_heap_records, 0, sizeof(sound_heap_records));
    memset(&audio_settings, 0, sizeof(audio_settings));
    memset(&stream_slots, 0, sizeof(stream_slots));
    memset(&stream_control, 0, sizeof(stream_control));
    language_index = 0;
    memset(cheat_enabled, 0, sizeof(cheat_enabled));
    front_text_panel = NULL;
    memset(&front_database_audio, 0, sizeof(front_database_audio));
    front_database_audio.deadline = 900u;
    memset(&front_preview, 0, sizeof(front_preview));
    front_preview.label_fade = 11u;
    front_celestial_first_load = 1u;
    free(front_celestial_catalog.records);
    memset(&front_celestial_catalog, 0, sizeof(front_celestial_catalog));
    memset(front_celestial_rings, 0, sizeof(front_celestial_rings));
    if (!gpu_register_packet_range(front_celestial_rings, (uint32)sizeof(front_celestial_rings)))
        abort();
    memset(&front_celestial_view, 0, sizeof(front_celestial_view));
    memset(&front_celestial_transform, 0, sizeof(front_celestial_transform));
    memset(&front_hints, 0, sizeof(front_hints));
    memset(front_map_nodes, 0, sizeof(front_map_nodes));
    memset(front_map_positions, 0, sizeof(front_map_positions));
    memset(&front_campaign_map, 0, sizeof(front_campaign_map));
    front_map_labels = NULL;
    front_control_labels = NULL;
    memset(&front_settings, 0, sizeof(front_settings));
    front_input_reset();
    memset(&campaign_snapshot, 0, sizeof(campaign_snapshot));
    missions_since_snapshot = 0;
    memset(&display_options, 0, sizeof(display_options));
    memset(&mission_options, 0, sizeof(mission_options));
    memset(&front_control_view, 0, sizeof(front_control_view));
    front_projection_distance = 0;
    memset(&front_sound_options, 0, sizeof(front_sound_options));
    memset(&front_statistics, 0, sizeof(front_statistics));
    memcpy(front_control_diagrams, front_control_diagram_defaults, sizeof(front_control_diagrams));
    front_control_diagram = NULL;
    front_font_reset();
    memset(&front_menu, 0, sizeof(front_menu));
    front_navigation_current = NULL;
    memset(&front_links, 0, sizeof(front_links));
    memset(&front_callbacks, 0, sizeof(front_callbacks));
    memset(&front_flow, 0, sizeof(front_flow));
    memset(&front_attract, 0, sizeof(front_attract));
    memset(&front_timing, 0, sizeof(front_timing));
    frame_number = 0;
    scene_loading_callback = NULL;
    scene_loading = scene_loading_defaults;
    memset(&projection_workspace, 0, sizeof(projection_workspace));
    sky_projection = NULL;
    memset(&geometry_workspace, 0, sizeof(geometry_workspace));
    memset(&projection_flags, 0, sizeof(projection_flags));
    frame_reset_origin = 0;
    random_streams.shared_seed = 0x12345678;
    random_streams.scene_seed = 0x12345678;
    video_standard = VIDEO_NTSC;
    video_texture_blend = 1;
    video_skip_submission = 0;
    video_view = video_default_view;
    memset(&video_origin, 0, sizeof(video_origin));
    memset(video_saved_origin, 0, sizeof(video_saved_origin));
    game_load_initial_storage();
    game_bind_native_callbacks();
    game_load_startup_save();
    game_entry();
}
