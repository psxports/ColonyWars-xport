#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "native_dispatch.h"

void game_reset_overlay_state(const char *overlay_name)
{
    if (strcmp(overlay_name, "FRONT") == 0)
    {
        front_text_panel = NULL;
        front_movie = (FRONT_MOVIE){0};
        front_movie.rate = 60;
        front_movie.intro_finished = 1;
        front_diagnostic = (FRONT_DIAGNOSTIC){0};
        front_briefing = (FRONT_BRIEFING){0};
        memset(&front_render, 0, sizeof(front_render));
        memset(&front_database_audio, 0, sizeof(front_database_audio));
        front_database_audio.deadline = 900;
        model_discard_front_arrays();
        memset(&front_preview, 0, sizeof(front_preview));
        front_preview.light_fade = 11;
        front_celestial_first_load = 1;
        free(front_celestial_catalog.recs);
        memset(&front_celestial_catalog, 0, sizeof(front_celestial_catalog));
        memset(front_celestial_rings, 0, sizeof(front_celestial_rings));
        if (!gpu_register_packet_range(front_celestial_rings, (uint32)sizeof(front_celestial_rings)))
            abort();
        memset(&front_celestial_view, 0, sizeof(front_celestial_view));
        memset(&front_celestial_matrix, 0, sizeof(front_celestial_matrix));
        memset(&front_hints, 0, sizeof(front_hints));
        memset(front_map_nodes, 0, sizeof(front_map_nodes));
        memset(front_map_node_pos, 0, sizeof(front_map_node_pos));
        memset(&front_campaign_map, 0, sizeof(front_campaign_map));
        front_map_labels = NULL;
        front_control_labels = NULL;
        memset(&front_settings, 0, sizeof(front_settings));
        front_input_reset();
        memset(&front_control_view, 0, sizeof(front_control_view));
        front_control_view.rot_divisor = 3600;
        front_proj_distance = 250;
        memset(&front_sound_options, 0, sizeof(front_sound_options));
        memset(&front_statistics, 0, sizeof(front_statistics));
        memcpy(front_control_diagrams, front_control_diagram_defaults, sizeof(front_control_diagrams));
        front_control_diagram = NULL;
        front_font_reset();
        memset(&front_menu, 0, sizeof(front_menu));
        front_reset_menu_strings();
        front_navigation_cur = NULL;
        memset(&front_links, 0, sizeof(front_links));
        memset(&front_callbacks, 0, sizeof(front_callbacks));
        memset(&front_flow, 0, sizeof(front_flow));
        memset(&front_timing, 0, sizeof(front_timing));
        memset(&sound_frontend, 0, sizeof(sound_frontend));
    }
    else if (strcmp(overlay_name, "GAME") == 0)
    {
        memset(&ship_script, 0, sizeof(ship_script));
        ship_script.next_waypoint = 1;
        ship_script.category_override = 0xFFFFFFFF;
        free(scene_state.credits.src);
        scene_state = (SCENE_STATE){0};
        formations = (FORMATION_POOL){0};
        scene_state.exit_code = 3;
        scene_state.tick_step = 10;
        scene_state.warning_frame = 0 - 100u;
        scene_state.penalty_side = 1;
        sky_proj = NULL;
        memset(&planets, 0, sizeof(planets));
        planets.mars = planets.rock = planets.iris = 0xFFFFFFFF;
        memset(scene_suns, 0, sizeof(scene_suns));
        memset(&sky_mesh, 0, sizeof(sky_mesh));
        sky_mesh.radial_offset.vz = -1400;
        pause_reset();
        if (!gpu_register_packet_range(sky_mesh.packets, (uint32)sizeof(sky_mesh.packets)))
            abort();
        if (!gpu_register_packet_range(sky_mesh.radial_packets, (uint32)sizeof(sky_mesh.radial_packets)))
            abort();
        memset(&sound_scene, 0, sizeof(sound_scene));
        memset(mesh_effect_tex, 0, sizeof(mesh_effect_tex));
        flashes_reset();
        particles_reset();
        effects_reset();
        training_reset();
        memset(&col_state, 0, sizeof(col_state));
        memset(&game_model_tex, 0, sizeof(game_model_tex));
        model_target_phase = 0;
        memset(&game_model_load, 0, sizeof(game_model_load));
        game_level_token_mode = 0;
        cfg_reset();
        memset(&game_flight, 0, sizeof(game_flight));
        if (!gpu_register_packet_range(game_flight.warp_packets, (uint32)sizeof(game_flight.warp_packets)))
            abort();
        game_flight.cockpit_enabled = 1;
        game_flight.targeting.lock_radius = 512;
        game_flight.targeting.link_distance = 8192;
        weapons_reset();
        flight_hud_reset();
        pause_audio_options[0].saved = 0;
        pause_audio_options[1].saved = 0;
        pause_audio_options[2].saved = 0;
        frame_reset_origin = 0;
        random_streams.scene_seed = 0x12345678;
    }
    else
    {
#ifndef NDEBUG
        fprintf(stderr, "Unknown native overlay %s\n", overlay_name);
#endif
        abort();
    }
}
