#include "game_functions.h"
#include "native_dispatch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The loaded image selects native code at overlapping overlay addresses */
static uint32 native_overlay;

static void game_unbound_native_call(uint32 target, uint32 count)
{
#ifndef NDEBUG
    fprintf(stderr, "Unbound native callback %08X/%u in overlay %u\n", target, count, native_overlay);
#endif
    abort();
}

#include "native_scalar_dispatch.inc"

static uint32 game_native_dispatch(uint32 target, uint32 count, uint32 a0, uint32 a1, uint32 a2)
{
    if (target < 0x800744A8)
        return game_dispatch_main(target, count, a0, a1, a2);
    switch (native_overlay)
    {
    case 1:
        return game_dispatch_front(target, count, a0, a1, a2);
    case 2:
        return game_dispatch_game(target, count, a0, a1, a2);
    case 3:
        return game_dispatch_anim(target, count, a0, a1, a2);
    default:
        game_unbound_native_call(target, count);
        return 0;
    }
}

void game_select_native_overlay(const char *name)
{
    if (strcmp(name, "FRONT") == 0)
    {
        native_overlay = 1;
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
        memset(&front_control_view, 0, sizeof(front_control_view));
        front_control_view.rotation_divisor = 3600;
        front_projection_distance = 250;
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
        memset(&front_timing, 0, sizeof(front_timing));
        memset(&sound_frontend, 0, sizeof(sound_frontend));
    }
    else if (strcmp(name, "GAME") == 0)
    {
        native_overlay = 2;
        sky_projection = NULL;
        memset(&sky_mesh, 0, sizeof(sky_mesh));
        sky_mesh.radial_offset.vz = -1400;
        memset(&pause_preview, 0, sizeof(pause_preview));
        if (!gpu_register_packet_range(sky_mesh.packets, (uint32)sizeof(sky_mesh.packets)))
            abort();
        memset(&sound_scene, 0, sizeof(sound_scene));
        memset(mesh_effect_textures, 0, sizeof(mesh_effect_textures));
        flashes_reset();
        particles_reset();
        effects_reset();
        training_reset();
        memset(&collision_state, 0, sizeof(collision_state));
        memset(&game_model_textures, 0, sizeof(game_model_textures));
        model_target_phase = 0;
        memset(&game_model_load, 0, sizeof(game_model_load));
        game_level_token_mode = 0u;
        game_reset_configuration();
        memset(&game_flight, 0, sizeof(game_flight));
        flight_hud_reset();
        pause_audio_options[0].saved = 0;
        pause_audio_options[1].saved = 0;
        pause_audio_options[2].saved = 0;
        frame_reset_origin = 0;
        random_streams.scene_seed = 0x12345678;
    }
    else if (strcmp(name, "ANIM") == 0)
    {
        native_overlay = 3;
        memset(&anim_movie, 0, sizeof(anim_movie));
    }
    else
    {
#ifndef NDEBUG
        fprintf(stderr, "Unknown native overlay %s\n", name);
#endif
        abort();
    }
}

static sint32 game_native_bios_callback(void *context, uint32 target)
{
    game_native_dispatch(target, 0, 0, 0, 0);
    return 1;
}

void game_bind_native_callbacks(void)
{
    native_overlay = 0;
    psx_bind_guest_dispatch(game_native_dispatch);
    psx_bios_bind_guest_callback_service(game_native_bios_callback, NULL);
}
