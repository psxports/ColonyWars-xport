#ifndef GAME_FUNCTIONS_H
#define GAME_FUNCTIONS_H

#include "xport.h"
#include "psx.h"
#include "psx_spu.h"
#include "psx_gpu.h"
#include "video.h"
#include "pause.h"
#include "frame.h"
#include "objectives.h"
#include "controller.h"
#include "loading.h"
#include "frontend.h"
#include "random.h"
#include "language.h"
#include "cheats.h"
#include "statistics.h"
#include "campaign.h"
#include "lighting.h"
#include "resources.h"
#include "models.h"
#include "configuration.h"
#include "camera.h"
#include "primitives.h"
#include "flashes.h"
#include "game_font.h"
#include "flight.h"
#include "weapons.h"
#include "objects.h"
#include "ship_tasks.h"
#include "collision.h"
#include "effects.h"
#include "stream.h"
#include "audio_settings.h"
#include "sound.h"
#include "fixed_math.h"
#include "beam_curves.h"
#include "ship_profiles.h"
#include "training.h"
#include "disc.h"
#include "textures.h"
#include "transform.h"
#include "campaign_map.h"
#include "front_briefing.h"
#include "front_controls.h"
#include "front_database.h"
#include "front_menu.h"
#include "front_movies.h"
#include "front_options.h"
#include "front_screens.h"
#include "front_statistics.h"
#include "player.h"
#include "ship_view.h"
#include "camera_effects.h"
#include "glow.h"
#include "maneuvers.h"
#include "object_draw.h"
#include "object_motion.h"
#include "player_damage.h"
#include "projectiles.h"
#include "asteroids.h"
#include "carrier.h"
#include "credits.h"
#include "formation.h"
#include "level_script.h"
#include "ship_damage.h"
#include "ship_movement.h"
#include "ship_query.h"
#include "ship_spawn.h"
#include "warp.h"

void save_load_startup(void);
sint32 save_restore_startup(void);
sint32 save_if_changed(void);
sint32 save_options_if_changed(void);
sint32 front_route_scr(sint32 scr);
void front_hide_card_actions(void);

#if defined(AP_WEB) && !defined(CW_EXTRACTED_XA)
    #error Web requires extracted XA streams
#endif

#ifdef CW_EXTRACTED_XA
sint32 game_stream_files_reset(void);
sint32 game_stream_file_start(STREAM_REQUEST *request);
sint32 game_stream_file_ready(void);
uint32 game_stream_file_remaining(void);
void game_stream_file_advance(STREAM_REQUEST *request);
sint32 game_stream_package_base(const char *package_name, uint32 *sector);
#endif

enum
{
    CONFIG_LINE_SIZE = 3000
};

void game_init_asteroid_fragment(GAME_OBJECT *object);

GAME_OBJECT *camera_create_cockpit(void);
GAME_OBJECT *camera_create_tmp(GAME_OBJECT *owner, uint32 duration);
GAME_OBJECT *camera_start_shake(uint32 mag, uint32 duration);
uint32 camera_cycle_view(void);
void camera_update_docking(GAME_OBJECT *object);

sint32 campaign_clear_mission_flags(void);
uint32 campaign_apply_code(void);
uint32 front_decode_settings_code(const char *code);
uint32 game_reset_player_ring_limits(void);
void campaign_reset(void);
void front_reset_code_text(void);
void front_restore_settings(const SETTINGS_RECORD *settings);
void front_snapshot_settings(void);
void game_emit_ring_fragments(GAME_OBJECT *object, VECTOR *hit_pos, VECTOR *hit_vel, GAME_OBJECT *other, EFFECT *projectile, uint32 kind, DAMAGE_SOURCE damage_src);
void game_reset_object_ring_limits(void);
void game_update_ring_glow(GAME_OBJECT *object);
void game_update_training_rings(void);

void front_select_initial_campaign_file(void);

void beam_draw_tractor(VECTOR *points);
void carrier_init_bay_geometry(GAME_OBJECT *object, const CARRIER_PROFILE *profile);
void game_draw_carrier_launch_bay(GAME_OBJECT *carrier, CARRIER_BAY *bay);
void game_update_tractor_beam(GAME_OBJECT *object);

uint32 front_init_sel_body_view(void);
uint32 front_play_body_clip0(void);
uint32 front_play_body_clip1(void);
uint32 front_play_body_clip2(void);
uint32 front_play_system_clip0(void);
uint32 front_play_system_clip1(void);
uint32 front_play_system_clip2(void);
uint32 front_retain_system_database(void);
void front_close_system_body_menu(void);
void front_copy_sel_system_name(void);
void front_draw_sel_system_menu(void);
void front_draw_system_database(void);
void front_finish_sel_body_view(void);
void front_free_system_database(void);
void front_init_system_body_menu(void);
void front_init_system_database(void);
void front_restore_sel_body_names(void);
void front_restore_system_database_title(void);
void front_stop_system_audio(void);
void front_update_sel_system_menu(void);
void front_update_system_body_menu(void);
void front_update_system_database(void);

void front_apply_named_code(sint32 code_idx);

uint32 col_check_sweep(GAME_OBJECT *object, GAME_OBJECT *other);
uint32 col_crosses_face(const COLLISION_FACE *face, const VECTOR *start, const VECTOR *end);
void col_check_effect_pairs(EFFECT *effect, EFFECT *other);
void col_check_effects(EFFECT *effect, GAME_OBJECT *object);
void col_check_grp(GAME_OBJECT *head, GAME_OBJECT *object, sint32 range, uint32 mutual, uint32 same_grp);
void col_check_object(GAME_OBJECT *object);
void col_check_scene(void);
void col_reset_contacts(void);
void col_separate_overlaps(GAME_OBJECT *object);

sint32 string_to_integer(const char *text);

void game_init_demo_input(char *level_name);
void game_reset_demo_selection(void);

void game_emit_debris_expiration_effects(GAME_OBJECT *object);
void game_emit_destruction_debris(GAME_OBJECT *object);
void game_emit_model_breakup(GAME_OBJECT *object);
void game_emit_model_fragments(const VECTOR *pos, sint32 count, uint32 large_lead_fragment);
void game_emit_object_debris(GAME_OBJECT *object);
void game_emit_vel_fragments(const VECTOR *pos, const VECTOR *vel, uint32 count);

EFFECT *effects_alloc(uint32 type, GAME_OBJECT *owner);
EFFECT *effects_create_model(const VECTOR *pos, sint32 model_idx);
GAME_OBJECT *warp_create_planet_fire(GAME_OBJECT *object);
uint32 beam_init_curve_tables(void);
uint32 ship_init_eco(GAME_OBJECT *object);
void beam_draw_arc(VECTOR *points, uint32 unused, uint32 jitter_shift);
void beam_draw_model_arcs(GAME_OBJECT *object, uint32 *start_idx, uint32 *end_idx);
void beam_draw_planet_effect(GAME_OBJECT *object);
void beam_update_auto_fire(GAME_OBJECT *object);
void beam_update_planet_attack(GAME_OBJECT *object);
void beam_update_tractor(void);
void debris_update_particles(uint32 emit_particles);
void effects_bind_tex(void);
void effects_draw_burst(GAME_OBJECT *object);
void effects_draw_pulsing_burst(GAME_OBJECT *object);
void effects_finish_updates(void);
void effects_free_payloads(void);
void effects_handle_model_contact(EFFECT *effect, EFFECT *other);
void effects_init_pool(void);
void effects_mark_for_removal(EFFECT *effect);
void effects_update_scene(void);
void plume_draw(GAME_OBJECT *object, ENGINE_EFFECT *engine, uint32 depth_mode);

MATRIX *matrix_multiply_transposed_right(MATRIX *left, const MATRIX *right, MATRIX *output);
VECTOR *matrix_apply_transposed(const MATRIX *matrix, VECTOR *input, VECTOR *output);
VECTOR *matrix_apply_transposed_short(const MATRIX *matrix, SVECTOR *input, VECTOR *output);
sint32 game_limit_signed_step(sint32 step, sint32 limit);
sint32 game_reduce_without_sign_change(sint32 val, uint32 step);
sint32 integer_shift_away(sint32 val, uint32 shift);
sint32 vector_reflect(const VECTOR *input, const VECTOR *n, VECTOR *output);
void vector_normalize_dir(VECTOR *output, VECTOR *input);

uint32 game_emit_impact_flash(uint32 x, uint32 y, uint32 z);
uint32 game_set_scr_tint(uint32 r, uint32 g, uint32 b);
void game_begin_warpgate_mesh(GAME_OBJECT *object);
void game_clear_bursts(void);
void game_draw_expanding_bursts(void);
void game_draw_scr_flash(void);
void game_emit_hit_flash(uint32 x, uint32 y, uint32 z);
void game_emit_projectile_impact(uint32 x, uint32 y, uint32 z);
void game_init_hud_models_and_pals(void);

OBJECT_MOTION *camera_get_follow_motion(void);
sint32 warp_alloc_arrival(const VECTOR *pos, const MATRIX *matrix, GAME_OBJECT *object);
sint32 warp_alloc_departure(const uint32 pos[3], const MATRIX *matrix, GAME_OBJECT *object);
void engine_draw_player(GAME_OBJECT *object);
void engine_draw_ship(GAME_OBJECT *object);
void engine_init_four(GAME_OBJECT *object, ENGINE_PROFILE profile0, ENGINE_PROFILE profile1, ENGINE_PROFILE profile2, ENGINE_PROFILE profile3);
void engine_init_pair(GAME_OBJECT *object, ENGINE_PROFILE profile0, ENGINE_PROFILE profile1);
void engine_init_single(GAME_OBJECT *object, ENGINE_PROFILE profile);
void engine_init_three(GAME_OBJECT *object, ENGINE_PROFILE profile0, ENGINE_PROFILE profile1, ENGINE_PROFILE profile2);
void flight_apply_rot(MATRIX *matrix, uint32 yaw, uint32 pitch, uint32 roll);
void flight_begin_beam_impact(GAME_OBJECT *object, GAME_OBJECT *target);
void flight_begin_planet_effect(GAME_OBJECT *object, GAME_OBJECT *target);
void flight_launch_escape_pod(void);
void flight_load_models(uint32 craft_idx);
void flight_rotate_player_x(uint32 angle);
void flight_rotate_player_y(uint32 angle);
void flight_rotate_player_z(uint32 angle);
void flight_update_beam_impact(void);
void flight_update_planet_effect(void);
void warp_init_grids(void);
void warp_update_active_grids(void);

void flight_hud_reset(void);
void hud_draw_and_select_target(GAME_OBJECT *object);
void hud_draw_flight(MATRIX *cockpit_matrix, const MATRIX *camera_matrix, MATRIX *view_matrix);

sint32 scene_run(void);
sint32 system_read_counter_one(void);
void level_tick_events(void);
void level_tick_script(GAME_OBJECT *object);
void scene_update_destruction_delay(GAME_OBJECT *object);
void scene_update_escape_pod(GAME_OBJECT *object);

void front_draw_secondary_briefing_text(void);

void front_update_control_axis_calibration(void);
void front_update_control_preset_menu(void);
void front_update_control_viewer_menu(void);

uint32 front_configure_background_light(uint32 light_idx, uint32 x, uint32 y, uint32 color, uint32 falloff);
void front_close_background(void);
void front_configure_background(uint32 columns, uint32 rows);
void front_draw_background(void);
void front_draw_blended_rect(const PSX_RECT *rect, uint32 color, uint32 blend, uint32 bucket);
void front_draw_briefing_view(void);
void front_draw_button_node(FRONT_LINK *node);
void front_draw_centered_spr(uint32 tex, uint32 x, uint32 y, uint32 color);
void front_draw_control_seg(uint32 x, uint32 y, uint32 angle, uint32 trail);
void front_draw_diagnostic_footer(void);
void front_draw_distance_scales(void);
void front_draw_embossed_line(const sint16 *points, uint32 color, uint32 bucket);
void front_draw_gradient_embossed_line(const sint16 *points, uint32 start_color, uint32 end_color, uint32 bucket);
void front_draw_left_frame(uint32 tex, const PSX_RECT *rect, uint32 color);
void front_draw_middle_frame(uint32 tex, const PSX_RECT *rect, uint32 color);
void front_draw_next_ship_arrow(uint32 x, uint32 y, uint32 active);
void front_draw_prev_ship_arrow(uint32 x, uint32 y, uint32 active);
void front_draw_rect_node(FRONT_LINK *node);
void front_draw_right_frame(uint32 tex, const PSX_RECT *rect, uint32 color);
void front_draw_spr_node(FRONT_LINK *node);
void front_draw_text_entry_frame(uint32 tex, const PSX_RECT *rect, uint32 color);
void front_draw_viewer_backgrounds(void);
void front_draw_volume_bar(uint32 tex, const PSX_RECT *rect, uint32 color, sint32 progress);
void front_init_background(void);

FRONT_TEXT_PANEL *front_create_text_panel(const PSX_RECT *rect, uint32 font_bank, uint32 color);
uint32 front_allocate_cached_text(uint32 packet_capacity, uint32 text_capacity);
uint32 front_create_cached_text(const char *text, uint32 x, uint32 y, uint32 color);
uint32 front_draw_cached_text(uint32 label_idx);
uint32 front_replace_text_byte(char *text, uint32 from, uint32 to);
void front_free_cached_text(void);
void front_free_text_panel(FRONT_TEXT_PANEL *panel);
void front_push_text_line(FRONT_TEXT_PANEL *panel, char *text);
void front_uppercase_text(char *text);

uint32 front_settings_code_character(uint32 code);
uint32 front_settings_code_val(uint32 character);
void front_apply_confirmed_password(void);
void front_clear_password_confirmation(void);
void front_init_password_menu(void);
void front_update_password_menu(void);

uint32 front_finish_mode_transition(FRONT_LINK *pane);

sint32 message_add(char *text, uint32 style, uint32 duration);
sint32 message_init(void);
void message_draw_queue(void);

void diagnostic_report(uint32 code, intptr message, intptr detail);

uint32 front_select_language(void);

uint32 maneuver_init_alternate_control(GAME_OBJECT *object);
uint32 maneuver_init_standard_control(GAME_OBJECT *object);
void maneuver_begin_alternate_tracking(GAME_OBJECT *object);
void maneuver_update_combat(GAME_OBJECT *object);

sint32 render_set_semi_trans(sint32 enabled);
void mesh_project_vertices(const SVECTOR *vertices, sint32 *scr, uint16 *depth, sint32 remaining_vertices);
void mesh_render_depth(const MODEL_GEOMETRY *mesh);
void mesh_render_lit(const MODEL_GEOMETRY *mesh);
void mesh_render_overlay(const MODEL_GEOMETRY *mesh);
void mesh_render_wire(const MODEL_GEOMETRY *mesh, uint32 color);
void mesh_render_wire_overlay(const MODEL_GEOMETRY *mesh, uint32 color);
void object_draw_mesh(const MODEL_GEOMETRY *mesh);

uint32 front_load_model_bundle(const char *name);
uint32 front_load_slot_bundle(uint32 slot);
uint32 model_load_game_bundle(const char *name);
uint32 model_load_tmd(const char *name);
void game_load_bound_bundle(const char *name);
void game_scale_mesh(MODEL_GEOMETRY *mesh, uint32 scale);
void model_init_bounds(MODEL_RECORD *model);
void model_init_table(void);
void model_reset_tex_cache(void);

sint32 game_validate_data_disc(void);
sint32 stream_mount_xa(void);

uint32 object_draw_visible(GAME_OBJECT *object);
uint32 object_finish_action(GAME_OBJECT *object);
uint32 object_remove_by_kind(uint32 kind);
uint32 object_remove_others_by_kind(uint32 kind, GAME_OBJECT *except);
uint32 object_reset_control(GAME_OBJECT *object);
void cfg_create_planet(const char *const *arguments, uint32 command_idx);
void object_begin_destruction(GAME_OBJECT *object);
void object_check_contacts(GAME_OBJECT *head, GAME_OBJECT *object, sint32 range);
void object_dispatch_hit(OBJECT_HIT on_hit, GAME_OBJECT *object, VECTOR *contact_pos, VECTOR *contact_vector, GAME_OBJECT *other, EFFECT *projectile, uint32 hit_kind, DAMAGE_SOURCE damage_src);
void object_draw_prims(GAME_OBJECT *object);
void object_init_jumpgate(GAME_OBJECT *object);
void object_release(GAME_OBJECT *object);
void object_reset_task_and_bay(GAME_OBJECT *object);
void planet_init_objects(void);
void tanker_create_parts(GAME_OBJECT *parent);
void tanker_pos_parts(void);
void tanker_reset_links(void);
void tanker_update_links(void);

sint32 game_expire_attached_effects(GAME_OBJECT *owner);
uint32 game_attach_world_spark(GAME_OBJECT *object, const VECTOR *pos, uint32 color, uint32 size);
uint32 game_emit_vector_effect(const VECTOR *pos, VECTOR *vel, uint32 color, uint32 size);
void game_attach_object_trail(GAME_OBJECT *object, uint32 type);
void game_clear_trail_slots(void);
void game_detach_object_trails(GAME_OBJECT *object);
void game_draw_scene_particles(void);
void game_emit_camera_particle(const VECTOR *pos, const VECTOR *vel, uint32 color, uint32 size);
void game_emit_drifting_particles(sint32 count, uint32 x, uint32 y, uint32 z);
void game_emit_narrow_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz);
void game_emit_object_spark(GAME_OBJECT *object, const VECTOR *offset, uint32 size, uint32 color);
void game_emit_point_sparks(uint32 count, uint32 x, uint32 y, uint32 z);
void game_emit_radial_effect(uint32 x, uint32 y, uint32 z, uint32 size, uint32 color);
void game_emit_reflected_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz);
void game_emit_slow_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz);
void game_emit_wide_particles(uint32 count, uint32 x, uint32 y, uint32 z, uint32 vx, uint32 vy, uint32 vz);
void game_init_blob_effect_res(void);
void game_update_object_trails(void);
void game_update_scene_particle_effects(void);
void particles_clear(void);
void particles_init(void);
void particles_reset(void);

uint32 render_ellipse_fan(uint32 x, uint32 y, uint32 radius, uint32 color, uint32 depth);

sint32 random_between(sint32 bound0, sint32 bound1);
sint32 random_signed_between(sint32 bound0, sint32 bound1);

void game_apply_sensor_damage(GAME_OBJECT *object, sint32 damage);

GAME_OBJECT *game_find_nearest_object(GAME_OBJECT *object, uint32 size_filter, uint32 category, uint32 excluded_flags);
sint32 game_count_small_league_nonplayers(void);
uint32 game_count_objects_by_category(uint32 list_category, uint32 size_filter);

uint32 sky_create_gradient(uint32 color0, uint32 color1, uint32 color2);
void sky_draw_environment(void);
void sky_draw_planet_gradient(GAME_OBJECT *object);
void sky_draw_radial_mesh(uint32 phase);
void sky_free_buffers(void);
void sky_init_radial_mesh(uint32 x, uint32 y, uint32 z);
void sky_init_res(void);
void sky_init_scene(void);

sint32 sound_update_scene(void);
void sound_accumulate_effect(const uint32 pos[3], uint32 intensity);
void sound_init_scene_voices(void);
void sound_mute_effect_voices(void);
void sound_stop_scene_voices(void);
void sound_suspend_engines(void);
void sound_update_link(const VECTOR *pos);

uint32 front_campaign_rank(void);
void front_draw_rank_models(void);
void front_init_rank_models(uint32 rank);
void stats_log_destruction(GAME_OBJECT *object, GAME_OBJECT *attacker, EFFECT *projectile);

void stream_stop_scene(void);
void stream_vsync_callback(void);

sint32 render_reset(void);
sint32 tex_reset_regions(void);
sint32 video_init_front(void);
uint32 *render_ot_entry(sint32 depth);
uint32 render_insert_prim(sint32 depth, void *packet);
uint32 render_set_full_height(uint32 width);
uint32 render_set_reduced_height(uint32 width);
uint32 render_set_width(uint32 width);
uint32 render_submit_frame(void);
uint32 tex_place(TEX_INFO *tex, uint32 placement);
void front_apply_disp_origin(void);
void front_close_render_buffers(void);
void front_init_render_buffers(uint32 entries, uint32 capacity);
void front_select_ntsc_disp(void);
void front_select_pal_disp(void);
void front_set_ot_size(uint32 entries);
void front_swap_render_buffers(void);
void gte_restore_data(const uint32 registers[32]);
void gte_save_data(uint32 registers[32]);
void render_alloc_buffers(void);
void render_check_lists(void);
void render_draw_complete(void);
void render_free_buffers(void);
void render_init_lights(void);
void render_present_frame(void);
void render_select_buffer(uint32 entries);
void render_set_clear_color(uint32 r, uint32 g, uint32 b);
void render_set_far_depth(uint32 depth);
void render_set_fog_far(sint32 distance, sint32 proj);
void render_set_near_depth(uint32 depth);
void render_swap_buffers(void);
void scene_clear_transition(void);
void scene_status_disabled(void);
void system_set_proj_distance(sint32 distance);
void system_set_proj_offset(sint32 x, sint32 y);

void warp_refill_category(uint32 category);
void warp_refill_ships(void);
void warp_resume_ship_task(GAME_OBJECT *object);
void warp_reuse_drone_gate(GAME_OBJECT *object);
void warp_update_completion_delay(GAME_OBJECT *object);
void warp_update_drone_departure(GAME_OBJECT *object);
void warp_wait_for_completion(GAME_OBJECT *object);

EFFECT *weapons_create_ai_hull_laser(GAME_OBJECT *owner, GAME_OBJECT *target, SVECTOR offset);
EFFECT *weapons_create_shot(GAME_OBJECT *owner, GAME_OBJECT *unused_target, SVECTOR offset, const SHOT_PROFILE *profile);
void weapons_choose_mount_vertex(GAME_OBJECT *src, GAME_OBJECT *target, SVECTOR *output);
void weapons_configure_ship(GAME_OBJECT *object, const SHIP_LOADOUT *loadout);
void weapons_draw_muzzle_glow(const VECTOR *pos);
void weapons_engage_target(GAME_OBJECT *object);
void weapons_get_mount_offset(GAME_OBJECT *src, GAME_OBJECT *target, VECTOR *output);
void weapons_init_defaults(void);
void weapons_try_decoy(GAME_OBJECT *object);
void weapons_update_automatic_fire(GAME_OBJECT *object);
void weapons_update_readiness(void);

#endif
