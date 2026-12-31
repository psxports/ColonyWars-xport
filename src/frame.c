#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static void scene_update_formation_ship(GAME_OBJECT *object);
static void hud_draw_messages(void);
static void mission_begin_warp_exit(void);
static void mission_begin_radial_exit(void);
static void mission_begin_docking(uint32 carrier_id);
static void mission_tick_training_exit(GAME_OBJECT *object);

static void scene_shutdown(void);
static uint32 scene_update_objects(void);
static void scene_draw_objects(void);
static sint32 scene_reset_draw_color(void);

static uint32 scene_init_level(void);
static GAME_OBJECT *scene_create_docking_ship(GAME_OBJECT *owner, uint32 side, uint32 up, uint32 forward, uint32 yaw);

MISSION_STATE mission_state;
SCENE_STATE scene_state;
FRONT_BRIEFING front_briefing;
const char *mission_title = "blobby blobby blobby";

char *briefing_load(const char *name, BRIEFING *page)
{
    uint32 size = disc_file_size(name);
    if (size > 0xFFFFFFFB)
        abort();
    page->reservation = heap_alloc_back(size + 4);
    if (!page->reservation)
        return NULL;
    char *text = malloc(size + 2);
    if (!text || res_load_into(name, text, size) != size)
        abort();
    text[size] = 0;
    text[size + 1] = 0;
    return text;
}

uint32 briefing_wrap(const char *text, BRIEFING *page, uint32 width, sint32 frontend)
{
    uint32 text_len = 0;
    page->count = 0;
    while (*text && page->count < 50)
    {
        BRIEFING_LINE *line = &page->lines[page->count];
        const char *end = strchr(text, 13);
        sint32 hard_end = end && end - text < 39;
        line->spaces = 0xFFFFFFFE;
        if (!hard_end)
        {
            const char *candidate = text;
            end = text;
            while (candidate && candidate - text < 38)
            {
                end = candidate;
                candidate = strchr(candidate + 1, ' ');
                ++line->spaces;
            }
            if (end == text)
            {
                hard_end = 1;
                end = text + strlen(text);
            }
        }
        uint32 line_len = (uint32)(end - text);
        if (line_len >= sizeof(line->text))
            abort();
        memcpy(line->text, text, line_len);
        line->text[line_len] = 0;
        text_len += line_len;
        if (hard_end)
            line->extra = 0;
        else
        {
            uint32 measured = frontend ? front_text_width_without_brackets(line->text) : (uint32)text_measure_width_without_brackets(line->text);
            line->extra = width - measured;
        }
        text = end + 1;
        while (*text == 13 || *text == 10)
        {
            ++text;
        }
        ++page->count;
    }
    return text_len;
}

FRAME_BUTTONS frame_buttons;
FRONT_TIMING front_timing;
uint32 frame_number;
uint32 frame_reset_origin;

static uint32 frame_poll_input(GAME_OBJECT *unused_object)
{
    uint32 buttons, pressed;
    FUNCTION_MARKER(0x80082A48, "GAME.OVL");
    if (mission_state.paused == 1)
    {
        frame_buttons.prev = 0;
        frame_buttons.held = 0;
    }
    else
    {
        frame_buttons.prev = frame_buttons.held;
        buttons = pad_update(0);
        frame_buttons.held = buttons;
    }
    if (demo_input.finished == 1)
        scene_state.exit_code = 3;
    pressed = (frame_buttons.held ^ frame_buttons.prev) & frame_buttons.held;
    frame_buttons.pressed = pressed;
    return pressed;
}

void scene_update_exit_request(void)
{
    FUNCTION_MARKER(0x8008776C, "GAME.OVL");
    if (scene_state.exit_start + 150 < frame_number && (frame_buttons.pressed & 0x840) != 0)
        scene_state.exit_code = 3;
}

enum
{
    MISSION_FIELDS = 2,
    MAX_FIELD_DEBT = 8,
    MAX_STEPS = 4
};

static uint64 field_cursor;
static FIELD_SERVICE field_service;
static sint32 frame_hd;

void frame_release_renderer(void)
{
    if (frame_hd)
    {
        hd_stop();
        xport_set_cleanup(NULL);
        frame_hd = 0;
    }
}

void frame_select_renderer(void)
{
    sint32 selected = xport_hd && !xport_is_headless();
    if (selected == frame_hd)
        return;
    if (selected)
    {
        hd_start();
        xport_set_cleanup(hd_stop);
    }
    else
        frame_release_renderer();
    frame_hd = selected;
    field_cursor = xport_frame();
}

void frame_set_service(FIELD_SERVICE service)
{
    field_service = service;
    field_cursor = xport_frame();
}

static void frame_tick_field(void)
{
    ++field_cursor;
    switch (field_service)
    {
        case FIELD_FRONT:
            front_tick_field();
            break;
        case FIELD_STREAM:
            stream_tick_field();
            break;
        case FIELD_LOADING:
            scene_tick_loading();
            break;
        case FIELD_NONE:
            break;
    }
}

static uint64 frame_sample(void)
{
    uint64 now;
    xport_poll();
    psx_native_poll_events();
    now = xport_frame();
    // discard suspended time instead of replaying an entire pause
    if (now < field_cursor || now - field_cursor > MAX_FIELD_DEBT)
    {
        field_cursor = now;
        hd_reseed();
    }
    return now;
}

static void frame_present(uint32 ratio)
{
    if (frame_hd)
    {
        uint64 now;
        float fraction = xport_frame_fract(&now);
        // the intermediate loading field belongs to the same camera snapshot
        uint32 half_step = field_service == FIELD_LOADING && scene_loading.field_phase;
        float phase = now < field_cursor ? 0.0f : ((float)(now - field_cursor) + half_step + fraction) / (float)ratio;
        if (phase > 1.0f)
            phase = 1.0f;
        hd_present(phase);
        return;
    }
    gpu_present();
    xport_present_complete();
}

sint32 frame_advance(uint32 fields)
{
    uint32 remaining = fields;
    do
    {
        uint64 now = frame_sample();
        while (remaining && field_cursor < now)
        {
            frame_tick_field();
            --remaining;
        }
        frame_present(field_service == FIELD_LOADING ? 2 : fields);
    } while (remaining);
    return (sint32)fields;
}

static void scene_update_and_draw(void)
{
    uint32 warphole_ticks, sun_idx;
    sint32 sun_count;
    FUNCTION_MARKER(0x80082D40, "GAME.OVL");
    if (mission_state.controls_enabled != 0 && campaign_progress.credits_active == 0)
        pause_process_request();
    if (scene_state.exit_code != 0)
        return;
    if (frame_hd)
        hd_begin_step();
    mission_stats.ticks += scene_state.tick_step;
    render_select_buffer(0x1160);
    col_reset_contacts();
    if (campaign_progress.credits_active == 0)
        col_check_scene();
    weapons_update_readiness();
    scene_update_objects();
    effects_update_scene();
    if (campaign_progress.credits_active == 0)
    {
        if ((frame_buttons.pressed & 0x100) != 0)
        {
            if (object_pool.player->kind == 0x66 && mission_state.controls_enabled != 0)
                camera_cycle_view();
        }
    }
    camera_draw_particle_layers();
    game_update_object_trails();
    game_draw_scene_particles();
    game_draw_expanding_bursts();
    game_draw_scr_flash();
    tanker_update_links();
    game_draw_scene_flashes();
    sun_count = scene_sun_count;
    sun_idx = 0;
    while ((sint32)sun_idx < sun_count)
    {
        light_draw_sun(&scene_suns[sun_idx]);
        sun_count = scene_sun_count;
        ++sun_idx;
    }
    debris_update_particles(1);
    sky_draw_environment();
    warp_update_active_grids();
    light_draw_attached();
    game_update_scene_particle_effects();
    beam_update_tractor();
    message_draw_queue();
    hud_draw_messages();
    warphole_ticks = sky_mesh.warphole_ticks;
    if (warphole_ticks != 0)
        sky_draw_radial_mesh(warphole_ticks);
    sound_update_scene();
    scene_reset_draw_color();
    scene_draw_objects();
    effects_finish_updates();
    render_submit_frame();
    if (hd_active())
        hd_end_step();
}

typedef struct MISSION_AUDIO
{
    sint16 voice_base, background;
} MISSION_AUDIO;

static const MISSION_AUDIO mission_audio[] = {
    {0,   0 },
    {321, 6 },
    {323, 6 },
    {330, 6 },
    {340, 6 },
    {346, 6 },
    {350, 6 },
    {0,   0 },
    {371, 6 },
    {386, 3 },
    {377, 0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {394, 10},
    {401, 11},
    {412, 11},
    {418, 2 },
    {426, 1 },
    {0,   0 },
    {0,   0 },
    {434, 9 },
    {439, 8 },
    {445, 6 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {450, 3 },
    {454, 0 },
    {459, 10},
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {466, 9 },
    {472, 8 },
    {477, 8 },
    {480, 6 },
    {486, 3 },
    {0,   0 },
    {0,   0 },
    {494, 0 },
    {501, 10},
    {507, 10},
    {513, 11},
    {520, 1 },
    {0,   0 },
    {0,   0 },
    {526, 0 },
    {533, 10},
    {539, 12},
    {544, 11},
    {550, 1 },
    {0,   0 },
    {0,   0 },
    {555, 4 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {558, 11},
    {566, 1 },
    {571, 1 },
    {580, 2 },
    {587, 9 },
    {0,   0 },
    {0,   0 },
    {596, 8 },
    {603, 6 },
    {608, 6 },
    {611, 3 },
    {616, 0 },
    {0,   0 },
    {0,   0 },
    {620, 8 },
    {626, 6 },
    {634, 6 },
    {644, 3 },
    {653, 0 },
    {0,   0 },
    {0,   0 },
    {660, 4 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {662, 9 },
    {668, 8 },
    {676, 8 },
    {682, 2 },
    {688, 6 },
    {0,   0 },
    {0,   0 },
    {693, 3 },
    {699, 0 },
    {704, 0 },
    {710, 11},
    {717, 10},
    {0,   0 },
    {0,   0 },
    {726, 3 },
    {734, 0 },
    {744, 0 },
    {751, 11},
    {755, 10},
    {0,   0 },
    {0,   0 },
    {764, 4 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {766, 1 },
    {771, 9 },
    {775, 9 },
    {779, 2 },
    {786, 8 },
    {0,   0 },
    {0,   0 },
    {792, 9 },
    {796, 8 },
    {799, 5 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
    {0,   0 },
};

static const MISSION_AUDIO *mission_get_cur_audio(void)
{
    uint32 chapter = campaign_progress.cur.chapter;
    uint32 mission = campaign_progress.cur.mission;
    XASSERT(chapter < 19 && mission <= 7);
    return &mission_audio[chapter * 7 + mission];
}

sint32 scene_run(void)
{
    uint32 standard = video_standard;
    uint32 buttons, music_idx;
    FUNCTION_MARKER(0x80082880, "GAME.OVL");
    pads.disconnected = 0;
    mission_stats.ticks = 0;
    scene_state.tick_step = ((uint16)(standard != 0 ? 12 : 10));
    cfg_init_model_names();
    weapons_init_defaults();
    if (res_exists("GAME.CNF") != 0)
        cfg_load("GAME.CNF");
    object_init_pool();
    render_set_fog_far(10, video_view.proj);
    render_set_near_depth(100);
    render_set_far_depth(0x40000000);
    buttons = pad_update(0);
    frame_buttons.held = buttons;
    memset(pads.output, 0, sizeof(pads.output));
    particles_init();
    beam_init_curve_tables();
    scene_state.exit_code = 0;
    scene_init_level();
    disc_wait_stream();
    frame_advance(1);
    music_idx = mission_get_cur_audio()->background;
    stream_request_music(stream_clip(&scene_state.mission_sector_idx, music_idx));
    if (scene_state.exit_code == 0)
    {
        field_cursor = xport_frame();
        do
        {
            uint64 now = frame_sample();
            frame_select_renderer();
            for (uint32 step = 0; step < MAX_STEPS && now >= field_cursor && now - field_cursor >= MISSION_FIELDS; ++step)
            {
                uint64 end = field_cursor + MISSION_FIELDS;
                scene_update_and_draw();
                if (field_cursor >= end || scene_state.exit_code)
                    break;
                while (field_cursor < end)
                {
                    frame_tick_field();
                }
            }
            frame_present(MISSION_FIELDS);
        } while (scene_state.exit_code == 0);
    }
    frame_release_renderer();
    scene_shutdown();
    return (sint16)(uint16)scene_state.exit_code;
}

static void scene_finish_failure(void)
{
    uint32 failure_chapter, failure_mission, follow_mode;
    failure_chapter = campaign_progress.on_failure.chapter;
    failure_mission = campaign_progress.on_failure.mission;
    follow_mode = game_flight.sequence.follow;
    scene_state.exit_code = 3;
    campaign_progress.next.chapter = (uint16)failure_chapter;
    campaign_progress.next.mission = (uint16)failure_mission;
    if (follow_mode == 0)
        camera_state.mode = 3;
    if (follow_mode == 1)
        camera_state.mode = 4;
}

void scene_update_escape_pod(GAME_OBJECT *object)
{
    MODEL_RECORD *model_rec;
    uint32 player_craft_idx, reduced_scale, camera_x;
    uint32 ship_y, prev_roll;
    GAME_OBJECT *ship, *player;
    uint32 x, y, z, ship_idx, scale_shift;
    uint32 model_idx, timer, fleet_sequence;
    sint32 spawn_x, spawn_z;
    FUNCTION_MARKER(0x8007B12C, "GAME.OVL");
    scene_update_exit_request();
    if (scene_state.pod_phase == 0)
    {
        if (game_flight.sequence.follow != 0)
        {
            game_flight.sequence.distance += 32;
            camera_set_follow_distance(game_flight.sequence.distance, 1);
        }
        x = object->motion.coords[0];
        x -= (uint32)((sint16)(uint32)((uint16)object->rot.m[1][0]) >> 6);
        object->motion.coords[0] = x;
        y = object->motion.coords[1];
        y -= (uint32)((sint16)(uint32)((uint16)object->rot.m[1][1]) >> 6);
        object->motion.coords[1] = y;
        z = object->motion.coords[2];
        z -= (uint32)((sint16)(uint32)((uint16)object->rot.m[1][2]) >> 6);
        object->motion.coords[2] = z;
        object->motion.coords[0] -= (uint32)((sint16)(uint32)((uint16)object->rot.m[2][0]) >> 6);
        object->motion.coords[1] -= (uint32)((sint16)(uint32)((uint16)object->rot.m[2][1]) >> 6);
        object->motion.coords[2] -= (uint32)((sint16)(uint32)((uint16)object->rot.m[2][2]) >> 6);
        return;
    }
    if (scene_state.pod_phase == 1)
    {
        object->motion.coords[0] = 0;
        object->motion.coords[1] = 0x4E2000;
        object->motion.coords[2] = 0;
        camera_reset_follow();
        camera_set_target(object, NULL);
        game_flight.sequence.pos.vx = ((uint32)-30000);
        y = object->motion.coords[1];
        game_flight.sequence.pos.vz = 1000;
        game_flight.sequence.pos.vy = y + 600;
        camera_set_pos(&game_flight.sequence.pos);
        scene_state.pod_phase = 2;
        RotMatrix(&scene_state.pod_angles, &object->rot);
        camera_set_up(0, ONE, 0);
        fleet_sequence = scene_state.fleet_sequence;
        object->action_timer = 1650;
        if (fleet_sequence != 0)
        {
            object->action_timer = 900;
            scene_state.formation_active = 0;
            for (ship_idx = 0; ship_idx < 7; ++ship_idx)
            {
                switch (ship_idx)
                {
                    case 0:
                        spawn_x = -10000;
                        spawn_z = 3000;
                        break;
                    case 1:
                        spawn_x = -7000;
                        spawn_z = -3000;
                        break;
                    case 2:
                        spawn_x = -4000;
                        spawn_z = 300;
                        break;
                    case 3:
                        spawn_x = -1000;
                        spawn_z = 1000;
                        break;
                    case 4:
                        spawn_x = 0;
                        spawn_z = -2000;
                        break;
                    case 5:
                        spawn_x = 2000;
                        spawn_z = -1000;
                        break;
                    default:
                        spawn_x = 4000;
                        spawn_z = 2500;
                        break;
                }
                ship = object_create(1, spawn_x, object->motion.coords[1] + 0x7D000, spawn_z, 0);
                scene_state.formation_ships[ship_idx] = ship;
                ship->draw = (OBJECT_CALLBACK){game_draw_scene_object, NULL, NULL};
                ship->identifier = mission_state.escape_ship;
                ship->engines[0].reservation = 0;
                ship->engines[1].reservation = 0;
                ship->engines[2].reservation = 0;
                ship->engines[3].reservation = 0;
                ship->update = (OBJECT_CALLBACK){scene_update_formation_ship, NULL, NULL};
                ship->action_timer = 1;
                ship->render.scale_shift = -3;
                player = object_pool.player;
                ship->draw_distance = 200000;
                ship->task_target.object = player;
                ship->task_target.generation = player->generation;
                ship->remove = (OBJECT_CALLBACK){game_finalize_ship_removal, NULL, NULL};
                ship->render.flags |= 0x100000;
                ship->hull = 255;
                ship->flags = 0;
                player_craft_idx = game_flight.craft_idx;
                ship->imported = 0;
                ship->kind = 1;
                ship->model_idx = game_flight.craft_models[player_craft_idx];
                model_idx = game_flight.craft_models[player_craft_idx];
                XASSERT(model_idx < MODEL_CAPACITY);
                model_rec = &model_table.recs[model_idx];
                ship->mesh = &model_rec->mesh;
            }
            model_idx = scene_state.formation_model;
            if ((sint32)model_idx > 0)
            {
                reduced_scale = scene_state.formation_scale - 2;
                scene_state.formation_scale = reduced_scale;
                if ((sint32)reduced_scale < 0)
                    scene_state.formation_scale = 0;
                ship = scene_state.formation_ships[6];
                ship->flags = 16;
                ship->imported = 1;
                ship->model_idx = model_idx;
                XASSERT(model_idx < MODEL_CAPACITY);
                model_rec = &model_table.recs[model_idx];
                scale_shift = scene_state.formation_scale;
                ship->mesh = &model_rec->mesh;
                ship->render.scale_shift = scale_shift;
                ship->motion.coords[0] = (2000u << (scale_shift & 31)) + 11000;
                ship->motion.coords[2] <<= scale_shift & 31;
            }
            radio_request_message(37, "");
        }
        else
        {
            radio_request_message(800, "");
        }
        return;
    }
    x = object->motion.coords[0];
    fleet_sequence = scene_state.fleet_sequence;
    object->motion.coords[0] = x - 64;
    if (fleet_sequence != 0)
    {
        camera_x = camera_state.x;
        x -= 160;
        object->motion.coords[0] = x;
        if ((sint32)x < (sint32)camera_x)
        {
            for (ship_idx = 0; ship_idx < 6; ++ship_idx)
            {
                y = object->motion.coords[1];
                ship = scene_state.formation_ships[ship_idx];
                switch (ship_idx)
                {
                    case 0:
                        ship_y = y - 1000;
                        break;
                    case 1:
                        ship_y = y + 1000;
                        break;
                    case 2:
                        ship_y = y - 1000;
                        break;
                    case 3:
                        ship_y = y + 500;
                        break;
                    case 4:
                        ship_y = y - 1500;
                        break;
                    default:
                        ship_y = y + 1500;
                        break;
                }
                ship->motion.coords[1] = ship_y;
            }
            ship = scene_state.formation_ships[6];
            model_idx = scene_state.formation_model;
            ship->motion.coords[1] = object->motion.coords[1] - 750;
            if ((sint32)model_idx > 0)
            {
                ship->motion.coords[1] = object->motion.coords[1] - (3000u << (((uint32)((sint32)scene_state.formation_scale >> 1)) & 31));
            }
            scene_state.formation_active = 1;
        }
    }
    scene_state.pod_angles.vx = (sint16)(uint16)((uint32)((uint16)scene_state.pod_angles.vx + 1));
    prev_roll = (uint16)scene_state.pod_angles.vz;
    scene_state.pod_angles.vy = (sint16)(uint16)((uint32)((uint16)scene_state.pod_angles.vy) + 2);
    scene_state.pod_angles.vz = (sint16)(uint16)(prev_roll - 3);
    RotMatrix(&scene_state.pod_angles, &object->rot);
    camera_set_up(0, ONE, 0);
    game_flight.sequence.pos.vx = ((uint32)-32);
    game_flight.sequence.pos.vy = 0;
    game_flight.sequence.pos.vz = 0;
    camera_apply_translation(&game_flight.sequence.pos);
    timer = object->action_timer - 1;
    object->action_timer = timer;
    if ((sint32)timer >= 751)
        return;
    if (stream_slots.active->state != 0)
        return;
    scene_finish_failure();
}

static void scene_update_formation_ship(GAME_OBJECT *object)
{
    uint32 enabled = scene_state.formation_active;
    GAME_OBJECT *target;
    uint32 ship_x, next_seed, slot;
    SVECTOR angles = {0};
    FUNCTION_MARKER(0x8007B05C, "GAME.OVL");
    if (enabled != 0)
    {
        ship_x = object->motion.coords[0];
        ship_x -= 256;
        slot = frame_number & 31;
        object->motion.coords[0] = ship_x;
        if (slot < 7 && scene_state.formation_ships[slot] == object)
        {
            next_seed = random_streams.scene_seed;
            next_seed = (sint32)next_seed >> 1 ^ next_seed << 3;
            random_streams.scene_seed = next_seed;
            if ((next_seed & 1) == 0)
            {
                target = object_pool.player;
                angles.vx = 0;
                angles.vy = 0;
                angles.vz = 10000;
                weapons_create_ai_hull_laser(object, target, angles);
            }
        }
    }
    angles.vx = 2048;
    angles.vy = 1024;
    angles.vz = 0;
    RotMatrix(&angles, &object->rot);
}

void scene_update_destruction_delay(GAME_OBJECT *object)
{
    uint32 ticks_left;
    FUNCTION_MARKER(0x8007A8E4, "GAME.OVL");
    flight_update_controls(object);
    ticks_left = object->action_timer - 1;
    object->action_timer = ticks_left;
    if ((sint32)ticks_left > 0)
        return;
    if (scene_state.show_sequence != 0)
    {
        render_set_reduced_height(512);
        light_refresh_scene();
        object->update = (OBJECT_CALLBACK){player_update, NULL, NULL};
        scene_state.pod_phase = 1;
        object_remove_by_kind(1);
        object_remove_by_kind(3);
    }
    else
    {
        scene_finish_failure();
    }
}

static sint32 event_queue_message(SCRIPT_EVENT *event)
{
    sint32 voice_id, voice_base;
    FUNCTION_MARKER(0x800E51B4, "GAME.OVL");
    voice_id = event->voice;
    if (voice_id == -1)
    {
        return stream_enqueue_text(600, 0, event->text);
    }
    voice_base = mission_get_cur_audio()->voice_base;
    return stream_enqueue_voice(stream_clip(&scene_state.mission_sector_idx, voice_id + (uint32)voice_base - 1), &audio_settings.voice, 0, event->text);
}

static uint32 event_start(SCRIPT_EVENT *event)
{
    FUNCTION_MARKER(0x800E44F8, "GAME.OVL");
    event_queue_message(event);
    return 1;
}

static uint32 event_mission_success(SCRIPT_EVENT *event)
{
    FUNCTION_MARKER(0x800E4518, "GAME.OVL");
    if ((sint16)campaign_progress.result != 2)
        return 0;
    mission_state.events_locked = 1;
    event_queue_message(event);
    return 1;
}

static uint32 event_mission_failure(SCRIPT_EVENT *event)
{
    uint32 voice_id;
    FUNCTION_MARKER(0x800E4560, "GAME.OVL");
    if ((sint16)campaign_progress.result != 1)
        return 0;
    if ((campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16) != 0x30007)
    {
        mission_state.events_locked = 1;
        event_queue_message(event);
        return 1;
    }
    stream_clear_queue();
    message_init();
    message_add(event->text, 0, 15);
    voice_id = event->voice;
    stream_request_voice(stream_clip(&scene_state.mission_sector_idx, voice_id + mission_get_cur_audio()->voice_base - 1), &audio_settings.voice, 20001, 0, 0);
    return 1;
}

static uint32 event_fighters_below(SCRIPT_EVENT *event)
{
    uint32 fighter_count;
    FUNCTION_MARKER(0x800E4690, "GAME.OVL");
    fighter_count = game_count_objects_by_category(event->subject, 1);
    if ((sint32)((sint16)(event->subject == 3 ? mission_state.navy_small_spawns : mission_state.league_small_spawns)) < ((sint32)event->parameter) || (sint32)fighter_count >= ((sint32)event->threshold))
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_destroyed_count(SCRIPT_EVENT *event)
{
    FUNCTION_MARKER(0x800E4720, "GAME.OVL");
    if (((sint16)script_ships[((uint32)event->subject)].destroyed) < ((sint32)event->threshold))
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_fighters_above(SCRIPT_EVENT *event)
{
    uint32 fighter_count;
    sint32 spawn_count;
    FUNCTION_MARKER(0x800E477C, "GAME.OVL");
    spawn_count = (sint16)(event->subject == 3 ? mission_state.navy_small_spawns : mission_state.league_small_spawns);
    fighter_count = game_count_objects_by_category(event->subject, 1);
    if (spawn_count < ((sint32)event->parameter) || ((sint32)event->threshold) >= (sint32)fighter_count)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_decloaked(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800E4818, "GAME.OVL");
    object = object_lookup(script_ships[((uint32)event->subject)].category);
    if (object == NULL)
        return 0;
    while (object->identifier != (uint32)event->subject)
    {
        object = object->category_next;
        if (object == NULL)
            return 0;
    }
    if (event->state == 0)
    {
        if (object->flags & 0x8000)
            event->state = 1;
        return 0;
    }
    if (event->state != 1 || object->flags & 0x8000)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_pods_recovered(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800E491C, "GAME.OVL");
    object = game_find_script_ship_near(object_pool.player, event->subject, 0x7FFFFFF, 0);
    if (object == NULL)
        return 0;
    if ((sint32)(uint32)object->pods_recovered < ((sint32)event->threshold))
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_health_below(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800E4990, "GAME.OVL");
    object = game_find_script_ship_health_below(event->subject, event->threshold);
    if (object == NULL)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_population_below(SCRIPT_EVENT *event)
{
    uint32 ship_id, count;
    FUNCTION_MARKER(0x800E49D8, "GAME.OVL");
    ship_id = event->subject;
    count = game_count_script_ship_objects(ship_id, script_ships[ship_id].category);
    if (((sint32)event->threshold) <= (sint32)count)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_player_distance_below(SCRIPT_EVENT *event)
{
    GAME_OBJECT *player, *object;
    uint32 distance;
    sint32 distance_limit;
    FUNCTION_MARKER(0x800E4A48, "GAME.OVL");
    object = game_find_script_ship_near(object_pool.player, event->subject, 0x7FFFFFF, 0);
    if (object == NULL)
        return 0;
    player = object_pool.player;
    distance = vector_len_approx(player->motion.coords[0] - object->motion.coords[0], player->motion.coords[1] - object->motion.coords[1], player->motion.coords[2] - object->motion.coords[2]);
    distance_limit = event->threshold;
    target_geometry.distance = distance;
    if (distance_limit <= (sint32)distance)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_hit_by_player(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800E4AE8, "GAME.OVL");
    object = object_lookup(script_ships[((uint32)event->subject)].category);
    while (object != NULL)
    {
        if (object->identifier == ((uint32)event->subject) && object->hit_by_player != 0)
        {
            event_queue_message(event);
            return 1;
        }
        object = object->category_next;
    }
    return 0;
}

static uint32 event_tractored(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800E4B88, "GAME.OVL");
    object = game_find_script_ship_near(object_pool.player, event->subject, 0x7FFFFFF, 0);
    if (object == NULL || !(object->flags & 0x40000))
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_docked_count(SCRIPT_EVENT *event)
{
    FUNCTION_MARKER(0x800E4BF8, "GAME.OVL");
    if (((sint16)script_ships[((uint32)event->subject)].docked) < ((sint32)event->threshold))
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_navy_ship_age(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800E4C54, "GAME.OVL");
    object = object_lookup(3);
    if (object == NULL)
        return 0;
    do
    {
        if (object->identifier == (uint32)event->subject)
        {
            if (object->age_start_frame + event->parameter * 30 < frame_number)
            {
                event_queue_message(event);
                return 1;
            }
        }
        object = object->category_next;
    } while (object != NULL);
    return 0;
}

static uint32 event_elapsed_with_ship(SCRIPT_EVENT *event)
{
    uint32 ship_id;
    FUNCTION_MARKER(0x800E4D10, "GAME.OVL");
    if (mission_state.script_start_frame + event->parameter * 30 >= frame_number)
        return 0;
    ship_id = event->subject;
    if (ship_id != 0)
    {
        if (game_find_script_ship_near(object_pool.player, ship_id, 0x7FFFFFF, 0) == 0)
            return 0;
    }
    event_queue_message(event);
    return 1;
}

static uint32 event_shield_depleted(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800E4DA4, "GAME.OVL");
    object = game_find_script_ship_near(object_pool.player, event->subject, 0x7FFFFFF, 0);
    if (object == NULL || (sint32)object->shield > 0)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_count_disabled_ships(SCRIPT_EVENT *event, uint32 disable_flag)
{
    GAME_OBJECT *object;
    uint32 count = 0, threshold;
    object = object_lookup(script_ships[((uint32)event->subject)].category);
    while (object != NULL)
    {
        if (object->identifier == ((uint32)event->subject) && object->flags & disable_flag)
        {
            threshold = event->threshold;
            ++count;
            if ((sint32)count >= (sint32)threshold)
            {
                event_queue_message(event);
                return 1;
            }
        }
        object = object->category_next;
    }
    return 0;
}

static uint32 event_disabled_count(SCRIPT_EVENT *event)
{
    FUNCTION_MARKER(0x800E4E10, "GAME.OVL");
    return event_count_disabled_ships(event, 0x40000000);
}

static uint32 event_elapsed(SCRIPT_EVENT *event)
{
    FUNCTION_MARKER(0x800E4ED4, "GAME.OVL");
    if (event->parameter * 30 >= frame_number)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_damage_percent(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    uint32 ship_id, max_health, damage_times_100;
    FUNCTION_MARKER(0x800E4F20, "GAME.OVL");
    ship_id = event->subject;
    max_health = script_ships[ship_id].shield + script_ships[ship_id].hull;
    object = object_lookup(script_ships[ship_id].category);
    while (object != NULL)
    {
        if (object->identifier == ((uint32)event->subject))
        {
            damage_times_100 = (uint32)(sint16)object->damage_taken * 100;
            if (max_health == 0 || max_health == 0xFFFFFFFF && damage_times_100 == 0x80000000)
                abort();
            if ((sint32)damage_times_100 / (sint32)max_health >= (sint32)event->threshold)
            {
                event_queue_message(event);
                return 1;
            }
        }
        object = object->category_next;
    }
    return 0;
}

static uint32 event_ship_time(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800E5034, "GAME.OVL");
    object = game_find_script_ship_near(object_pool.player, event->subject, 0x7FFFFFF, 0);
    if (object == NULL)
        return 0;
    if (event->parameter * 30 >= frame_number - object->spawn_frame)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_escape_pod_count(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    uint32 count = 0;
    FUNCTION_MARKER(0x800E50BC, "GAME.OVL");
    object = object_lookup(7);
    while (object != NULL)
    {
        object = object->category_next;
        ++count;
    }
    if ((sint32)count < (sint32)event->threshold)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_partial_disable_count(SCRIPT_EVENT *event)
{
    FUNCTION_MARKER(0x800E52A8, "GAME.OVL");
    return event_count_disabled_ships(event, 0x400000);
}

static uint32 event_task_list_finished(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x800E536C, "GAME.OVL");
    object = game_find_script_ship_near(object_pool.player, event->subject, 0x7FFFFFF, 0);
    if (object == NULL)
        return 0;
    if (mission_state.tracked[((uint32)object->name_slot)].finished == 0)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_large_disabled_count(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    uint32 count = 0;
    FUNCTION_MARKER(0x800E5400, "GAME.OVL");
    object = object_lookup(event->subject);
    while (object != NULL)
    {
        if ((object->flags & 0x40000010) == 0x40000010)
            ++count;
        object = object->category_next;
    }
    if ((sint32)count < (sint32)event->threshold)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_destroyed_with_navy(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    uint32 navy_count = 0;
    sint32 destroyed_count;
    FUNCTION_MARKER(0x800E5494, "GAME.OVL");
    destroyed_count = (sint16)script_ships[((uint32)event->subject)].destroyed;
    object = object_lookup(3);
    while (object != NULL)
    {
        object = object->category_next;
        ++navy_count;
    }
    if (navy_count == 0 || destroyed_count < (sint32)event->threshold)
        return 0;
    event_queue_message(event);
    return 1;
}

static uint32 event_fighters_below_without_losses(SCRIPT_EVENT *event)
{
    uint32 fighter_count;
    sint32 spawn_count, destroyed_count;
    FUNCTION_MARKER(0x800E5538, "GAME.OVL");
    fighter_count = game_count_objects_by_category(event->subject, 1);
    if (((uint32)event->subject) == 3)
        spawn_count = (sint16)mission_state.navy_small_spawns;
    else
        spawn_count = (sint16)mission_state.league_small_spawns;
    destroyed_count = (sint16)script_ships[event->parameter].destroyed;
    if (spawn_count < (sint32)event->parameter)
        return 0;
    if ((sint32)fighter_count < (sint32)event->threshold && destroyed_count <= 0)
    {
        event_queue_message(event);
        return 1;
    }
    return 0;
}

static uint32 event_destroyed_with_large_navy(SCRIPT_EVENT *event)
{
    GAME_OBJECT *object;
    uint32 large_navy_count = 0;
    sint32 destroyed_count;
    FUNCTION_MARKER(0x800E560C, "GAME.OVL");
    destroyed_count = (sint16)script_ships[((uint32)event->subject)].destroyed;
    object = object_lookup(3);
    while (object != NULL)
    {
        if ((object->flags & 16) != 0)
            ++large_navy_count;
        object = object->category_next;
    }
    if (large_navy_count == 0 || destroyed_count < (sint32)event->threshold)
        return 0;
    event_queue_message(event);
    return 1;
}

void level_tick_events(void)
{
    static uint32 (*const handlers[])(SCRIPT_EVENT *) = {NULL, event_start, event_mission_success, event_mission_failure, event_fighters_below, event_destroyed_count, event_fighters_above, event_decloaked, event_pods_recovered, event_health_below, event_population_below, event_player_distance_below, event_hit_by_player, event_tractored, event_docked_count, event_navy_ship_age, event_elapsed_with_ship, event_shield_depleted, event_disabled_count, event_elapsed, event_damage_percent, event_ship_time, event_escape_pod_count, event_partial_disable_count, event_task_list_finished, event_large_disabled_count, event_destroyed_with_navy, event_fighters_below_without_losses, event_destroyed_with_large_navy};
    uint32 event_idx;
    FUNCTION_MARKER(0x800E43E0, "GAME.OVL");
    if (mission_state.events_locked != 0 || scene_state.penalty_frame != 0)
        return;

    for (event_idx = 0; event_idx < mission_state.event_count; ++event_idx)
    {
        SCRIPT_EVENT *event = &mission_state.events[event_idx];
        sint16 kind = event->kind;
        if (kind == -1)
            continue;
        XASSERT(kind >= 0 && kind < 29);
        /* the empty callback returned its nonzero address */
        if (kind == 0 || handlers[kind](event) != 0)
            event->kind = -1;
    }
}

static void hud_reset_messages(void)
{
    sint32 message_idx;
    FUNCTION_MARKER(0x80087458, "GAME.OVL");
    scene_state.message_count = 0;
    scene_state.message_write = 0;
    scene_state.message_head = 0;
    for (message_idx = 3; message_idx >= 0; --message_idx)
    {
        scene_state.messages[message_idx].ticks = 0;
    }
}

void hud_queue_message(const char *text)
{
    HUD_MESSAGE *message;
    FUNCTION_MARKER(0x80087498, "GAME.OVL");
    if (strlen(text) >= 121)
        diagnostic_report(0, 0x80074660, 0x8007465C);
    message = &scene_state.messages[scene_state.message_write];
    XASSERT(strlen(text) < sizeof(message->text));
    strcpy(message->text, text);
    message->ticks = 90;
    if (scene_state.message_count < 4)
        ++scene_state.message_count;
    if (++scene_state.message_write >= 4)
        scene_state.message_write = 0;
}

void hud_queue_ship_message(const char *format, uint32 slot)
{
    char text[120];
    XASSERT(slot < 19);
    sprintf(text, format, mission_state.tracked[slot].name);
    hud_queue_message(text);
}

static void hud_draw_messages(void)
{
    uint32 head, processed, standard;
    HUD_MESSAGE *message;
    sint32 message_count;
    uint32 y;
    FUNCTION_MARKER(0x800875A0, "GAME.OVL");
    if (game_flight.sequence.control_mode != 0)
        return;
    if (mission_state.events_locked != 0)
        return;
    processed = 0;
    head = scene_state.message_head;
    game_font.bank = 242;
    message_count = scene_state.message_count;
    draw_color.r = 128;
    draw_color.g = 128;
    draw_color.b = 128;
    y = 105 - message_count * 6u;
    if (message_count <= 0)
        return;
    do
    {
        message = &scene_state.messages[head];
        standard = video_standard;
        game_font.x = 10;
        game_font.y = y;
        if (standard != 0)
            game_font.y = y + ((sint32)y >> 4);
        font_draw_cur(message->text);
        --message->ticks;
        if ((sint16)message->ticks <= 0)
        {
            --processed;
            --scene_state.message_count;
            if (++scene_state.message_head >= 4)
                scene_state.message_head = 0;
        }
        y += 6;
        ++processed;
        if (++head >= 4)
            head = 0;
        message_count = scene_state.message_count;
    } while ((sint32)processed < message_count);
}

sint32 radio_request_message(uint32 clip_idx, const char *text)
{
    FUNCTION_MARKER(0x800877B4, "GAME.OVL");
    return stream_enqueue_voice(stream_clip(&scene_state.mission_sector_idx, clip_idx), &audio_settings.voice, 0, text);
}

typedef struct MISSION_ENDING
{
    uint8 success, failure, carrier;
} MISSION_ENDING;

static const char *const carrier_names[] = {"LSTARPRT", "LBATTLE", "LCRUISER", "LFRIGATE", "LDESTROY", "LPORT", "LDREAD", "LSTATION"};

static const MISSION_ENDING mission_endings[19][7] = {
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 1, 0}, {1, 1, 0}, {1, 1, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {1, 1, 0}, {1, 1, 0}, {0, 1, 1}, {0, 1, 1}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {1, 1, 0}, {1, 1, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {1, 1, 0}, {0, 1, 1}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {1, 1, 0}, {1, 3, 0}, {1, 1, 0}, {1, 0, 2}, {0, 0, 0}, {0, 0, 0}},
    {{0, 0, 1}, {1, 3, 0}, {1, 1, 0}, {1, 1, 0}, {1, 1, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 0, 3}, {1, 1, 0}, {1, 3, 0}, {1, 1, 0}, {1, 3, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 1, 4}, {0, 1, 7}, {0, 1, 2}, {0, 1, 5}, {1, 1, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {1, 1, 0}, {0, 3, 4}, {1, 1, 0}, {1, 3, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {0, 0, 2}, {1, 1, 0}, {1, 1, 0}, {0, 1, 6}, {0, 0, 0}, {0, 0, 0}},
    {{0, 1, 6}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {1, 1, 0}, {0, 1, 4}, {1, 1, 0}, {1, 1, 0}, {0, 0, 0}, {0, 0, 0}},
    {{0, 1, 7}, {0, 1, 1}, {1, 1, 0}, {1, 1, 0}, {1, 1, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {0, 1, 6}, {0, 1, 4}, {1, 1, 0}, {0, 1, 6}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 1, 0}, {0, 1, 6}, {0, 1, 4}, {1, 1, 0}, {1, 1, 0}, {0, 0, 0}, {0, 0, 0}},
    {{1, 3, 0}, {1, 1, 0}, {1, 3, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
};

static void mission_begin_exit(GAME_OBJECT *player)
{
    const MODEL_GEOMETRY *mesh;
    uint32 mode = game_flight.sequence.control_mode;
    const MISSION_ENDING *ending;
    uint32 start_frame, exit_kind, chapter, mission, ship_idx, carrier_id;
    uint32 camera_ticks;
    FUNCTION_MARKER(0x800AD528, "GAME.OVL");
    if (mode != 0)
        return;
    start_frame = frame_number;
    mission_state.controls_enabled = ((uint16)0);
    scene_state.exit_start = start_frame;
    object_remove_by_kind(104);
    if (training.active == 0)
    {
        chapter = campaign_progress.cur.chapter;
        mission = campaign_progress.cur.mission;
        XASSERT(chapter < 19 && mission >= 1 && mission <= 7);
        ending = &mission_endings[chapter][mission - 1];
        exit_kind = campaign_progress.result == 2 ? ending->success : ending->failure;
        render_set_reduced_height(512);
        light_refresh_scene();
        if (exit_kind == 0)
        {
            gameplay_scratch = ending->carrier;
            for (ship_idx = 0; ship_idx < 20; ++ship_idx)
            {
                if (strcmp(carrier_names[gameplay_scratch], script_ships[ship_idx].model_name) == 0)
                {
                    gameplay_scratch = ship_idx;
                    break;
                }
            }
            if (ship_idx >= 20)
                diagnostic_report(gameplay_scratch, 0x80075E5C, 0x80075DFC);
            carrier_id = gameplay_scratch;
            if (script_ships[carrier_id].category == 1 && (sint16)script_ships[carrier_id].size == 2 && (sint16)script_ships[carrier_id].destroyed == 0)
                mission_begin_docking(carrier_id);
            else
                mission_begin_warp_exit();
        }
        else if (exit_kind == 1)
        {
            mission_begin_warp_exit();
        }
        else if (exit_kind == 2)
        {
            mission_begin_radial_exit();
        }
        else
        {
            mission_fail();
        }
    }
    else
    {
        camera_ticks = player->action_timer;
        player->update = (OBJECT_CALLBACK){mission_tick_training_exit, NULL, NULL};
        player->kind = 666;
        player->col_mode = 0;
        player->model_idx = 0;
        mesh = &model_table.recs[0].mesh;
        player->render.flags = 10;
        player->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
        player->mesh = mesh;
        camera_create_tmp(player, camera_ticks);
        player->action_timer = 30;
    }
    player->action.mission_changed = ((uint32)campaign_progress.next.chapter | (uint32)campaign_progress.next.mission << 16) == ((uint32)campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16) ? 0 : 1;
}

static void mission_prepare_departure(void)
{
    render_set_reduced_height(512);
    light_refresh_scene();
    player_sync_view();
    object_remove_by_kind(3);
    object_remove_others_by_kind(1, object_pool.player);
}

static void mission_begin_warp_exit(void)
{
    GAME_OBJECT *player, *view;
    uint32 dir_z, voice_variant, speed, camera_mode, x, y, z, clip_idx;
    const char *text;
    FUNCTION_MARKER(0x8007BDB8, "GAME.OVL");
    mission_prepare_departure();
    player = object_pool.player;
    view = object_pool.player_view;
    game_flight.sequence.view_pos.vx = player->motion.coords[0];
    game_flight.sequence.view_pos.vy = player->motion.coords[1];
    game_flight.sequence.view_pos.vz = player->motion.coords[2];
    view->action_timer = 30;
    view->update = (OBJECT_CALLBACK){warp_update_ship_departure, NULL, NULL};
    view->action_state = 0;
    view->flags |= 0x200000;
    speed = script_ships[view->identifier].speed;
    camera_mode = camera_state.mode;
    game_flight.sequence.control_mode = FLIGHT_WARP_EXIT;
    view->action.warp.prev_distance = 0x7FFFFFF;
    view->motion.desired_speed = speed;
    game_flight.sequence.follow = (sint32)camera_mode >= 4 ? 1 : 0;
    camera_state.mode = 5;
    game_flight.sequence.follow = 1;
    game_flight.sequence.frames = 450;
    camera_reset_follow();
    camera_set_focus(&game_flight.sequence.focus);
    view = object_pool.player_view;
    game_flight.sequence.focus.vx = view->motion.coords[0];
    game_flight.sequence.focus.vy = view->motion.coords[1];
    game_flight.sequence.focus.vz = view->motion.coords[2];
    x = view->motion.coords[0] + (((uint32)view->rot.m[0][0]) << 2);
    game_flight.sequence.pos.vx = x;
    y = view->motion.coords[1] + (((uint32)view->rot.m[1][0]) << 2);
    game_flight.sequence.pos.vy = y;
    z = view->motion.coords[2] + (((uint32)view->rot.m[2][0]) << 2);
    game_flight.sequence.pos.vz = z;
    x += (uint32)view->rot.m[0][2] << 2;
    game_flight.sequence.pos.vx = x;
    y += (uint32)view->rot.m[1][2] << 2;
    game_flight.sequence.pos.vy = y;
    z += (uint32)view->rot.m[2][2] << 2;
    game_flight.sequence.pos.vz = z;
    x += (uint32)view->rot.m[0][2] << 1;
    game_flight.sequence.pos.vx = x;
    y += (uint32)view->rot.m[1][2] << 1;
    game_flight.sequence.pos.vy = y;
    z += (uint32)view->rot.m[2][2] << 1;
    game_flight.sequence.pos.vz = z;
    camera_set_pos(&game_flight.sequence.pos);
    view = object_pool.player_view;
    camera_set_target(view, NULL);
    view = object_pool.player_view;
    game_flight.sequence.dir.vx = ((uint32)view->rot.m[0][2]);
    game_flight.sequence.dir.vy = ((uint32)view->rot.m[1][2]);
    dir_z = view->rot.m[2][2];
    game_flight.sequence.speed = 1;
    game_flight.sequence.lateral_speed = 1;
    game_flight.sequence.dir.vz = dir_z;
    voice_variant = random_between(0, 2);
    gameplay_scratch = voice_variant;
    if (voice_variant == 0)
    {
        clip_idx = 0x53;
        text = "Jump sequence initiated";
    }
    else if (voice_variant == 1)
    {
        text = "Commencing jump sequence";
        clip_idx = 0x56;
    }
    else
    {
        clip_idx = 0x57;
        text = "Jump gate open";
    }
    radio_request_message(clip_idx, text);
}

static void mission_begin_radial_exit(void)
{
    GAME_OBJECT *player, *view;
    uint32 x, y, z;
    const char *text;
    VECTOR up;
    FUNCTION_MARKER(0x8007C0CC, "GAME.OVL");
    mission_prepare_departure();
    player = object_pool.player;
    game_flight.sequence.view_pos.vx = player->motion.coords[0];
    game_flight.sequence.view_pos.vy = player->motion.coords[1];
    game_flight.sequence.view_pos.vz = player->motion.coords[2];
    up.vx = player->rot.m[1][0];
    up.vy = player->rot.m[1][1];
    up.vz = player->rot.m[1][2];
    game_flight.sequence.control_mode = FLIGHT_RADIAL_EXIT;
    vector_normalize(&sky_mesh.radial_offset, &game_flight.sequence.dir);
    game_flight.sequence.follow = (sint32)camera_state.mode >= 4 ? 1 : 0;
    view = object_pool.player_view;
    game_flight.sequence.distance = 1024;
    game_flight.sequence.follow = 1;
    camera_state.mode = 5;
    object_basis_from_vectors(&game_flight.sequence.dir, &up, view);
    camera_reset_follow();
    view = object_pool.player_view;
    camera_set_target(view, NULL);
    view = object_pool.player_view;
    x = view->motion.coords[0] + view->rot.m[0][0];
    game_flight.sequence.pos.vx = x;
    y = view->motion.coords[1] + view->rot.m[1][0];
    game_flight.sequence.pos.vy = y;
    z = view->motion.coords[2] + view->rot.m[2][0];
    game_flight.sequence.pos.vz = z;
    x += (uint32)view->rot.m[0][2] << 1;
    game_flight.sequence.pos.vx = x;
    y += (uint32)view->rot.m[1][2] << 1;
    game_flight.sequence.pos.vy = y;
    z += (uint32)view->rot.m[2][2] << 1;
    game_flight.sequence.pos.vz = z;
    camera_set_pos(&game_flight.sequence.pos);
    text = "Entering Warphole";
    game_flight.sequence.speed = 1;
    game_flight.sequence.frames = 120;
    radio_request_message(0x20, text);
}

static void mission_begin_docking(uint32 carrier_id)
{
    CARRIER_BAY *bay;
    GAME_OBJECT *carrier, *player, *view;
    uint32 spawn_x, carrier_coord, spawn_y, view_coord, spawn_z, planet_coord, axis, gradient_idx;
    GAME_OBJECT *planet, *backdrop;
    uint32 planet_total, planet_idx, steer_pass, product, up_offset, side_offset, formation_choice, yaw, pitch;
    const char *text;
    sint32 carrier_dist, numerator, light_dir[3], gradient_id;
    uint32 to_carrier[3];
    VECTOR bay_n, camera_pos;
    FUNCTION_MARKER(0x800868A0, "GAME.OVL");
    spawn_x = 0;
    spawn_y = 0;
    spawn_z = 100000;
    object_remove_by_kind(3);
    object_remove_others_by_kind(1, object_pool.player);
    carrier = game_spawn_script_ship(carrier_id, spawn_x, spawn_y, spawn_z, 0, 0, 0);
    ship_start(carrier_id, carrier);
    player = object_pool.player;
    carrier->on_death = (OBJECT_CALLBACK){object_release, NULL, NULL};
    carrier->remove = (OBJECT_CALLBACK){object_release, NULL, NULL};
    carrier->draw = (OBJECT_CALLBACK){game_draw_scene_object, NULL, NULL};
    carrier->update_weapons = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    carrier->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    carrier->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    carrier->tasks.reservation = 0;
    carrier->shield = 1000;
    carrier->hull = 1000;
    bay = game_find_free_carrier_bay_near_target(carrier, player);
    XASSERT(bay != NULL);
    if (bay == NULL)
        diagnostic_report(666, 0x80074644, 0x8007465C);
    view = object_pool.player_view;
    view->identifier = 1;
    view->update = (OBJECT_CALLBACK){camera_update_docking, NULL, NULL};
    view->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    view->render.flags |= 0x100000;
    view->flags |= 0x200000;
    matrix_set_identity(&view->rot);
    view->action_bay = bay;
    view->task_target.object = carrier;
    view->motion.speed = 0;
    view->normalization_ticks = 1;
    carrier_pos_ship_at_offset(carrier, &bay->center, view);
    ApplyMatrixLV(&carrier->rot, &bay->n, &bay_n);
    view->motion.coords[0] += (uint32)((sint32)((uint32)bay_n.vx * 19000) >> 10);
    view->motion.coords[1] += (uint32)((sint32)((uint32)bay_n.vy * 19000) >> 10);
    view->motion.coords[2] += (uint32)((sint32)((uint32)bay_n.vz * 19000) >> 10);
    for (axis = 0; axis < 3; ++axis)
    {
        carrier_coord = carrier->motion.coords[axis];
        view_coord = view->motion.coords[axis];
        to_carrier[axis] = carrier_coord - view_coord;
    }
    carrier_dist = vector_len_approx((sint32)to_carrier[0], (sint32)to_carrier[1], (sint32)to_carrier[2]);
    for (axis = 0; axis < 3; ++axis)
    {
        numerator = to_carrier[axis] << 12;
        if (carrier_dist == 0)
            trap(7);
        if (carrier_dist == -1 && numerator == (sint32)0x80000000)
            trap(0x5D);
        light_dir[axis] = (sint32)((sint64)numerator / carrier_dist);
    }
    target_geometry.distance = carrier_dist;
    light_set_color(1, 128, 128, 128);
    light_set_dir(1, light_dir[0], light_dir[1], light_dir[2]);
    planet_total = planet_count;
    if (planet_total != 0)
    {
        gameplay_scratch = 0;
        if ((sint32)planet_total > 0)
        {
            do
            {
                planet_idx = gameplay_scratch;
                XASSERT(planet_idx < PLANET_CAPACITY);
                planet = planets.entries[planet_idx].object;
                object_invoke(planet->remove, planet);
                planet_idx = gameplay_scratch;
                planet_total = planet_count;
                ++planet_idx;
                gameplay_scratch = planet_idx;
            } while ((sint32)planet_idx < (sint32)planet_total);
        }
        backdrop = object_create(planets.entries[0].model, carrier->motion.coords[0], carrier->motion.coords[1], carrier->motion.coords[2], 0);
        backdrop->draw = (OBJECT_CALLBACK){sky_draw_planet_gradient, NULL, NULL};
        backdrop->render.color = 0x808080;
        backdrop->lod_distances = NULL;
        backdrop->render.depth_mode = 0x1140;
        backdrop->render.scale_shift = random_between(13, 15);
        for (axis = 0; axis < 3; ++axis)
        {
            product = (uint32)view->rot.m[axis][2] * 75000;
            planet_coord = backdrop->motion.coords[axis];
            backdrop->motion.coords[axis] = planet_coord - product;
        }
        up_offset = random_signed_between(10000, 30000);
        for (axis = 0; axis < 3; ++axis)
        {
            product = view->rot.m[axis][1] * up_offset;
            if (axis == 2)
                gameplay_scratch = up_offset;
            planet_coord = backdrop->motion.coords[axis];
            backdrop->motion.coords[axis] = planet_coord - product;
        }
        side_offset = random_signed_between(20000, 50000);
        for (axis = 0; axis < 3; ++axis)
        {
            product = view->rot.m[axis][0] * side_offset;
            if (axis == 2)
            {
                backdrop->action.planet.strips = 0;
                backdrop->action.planet.gradient = 0;
            }
            planet_coord = backdrop->motion.coords[axis];
            backdrop->motion.coords[axis] = planet_coord - product;
        }
        gradient_id = planets.entries[0].gradient;
        gameplay_scratch = side_offset;
        if (gradient_id != 0)
        {
            backdrop->action.planet.gradient = 1;
            gradient_id = planets.entries[0].gradient;
            if (gradient_id >= 18)
                gradient_id = 17;
            gradient_idx = (uint32)gradient_id - 1;
            backdrop->action.planet.strips = sky_create_gradient(planet_gradients[gradient_idx][0], planet_gradients[gradient_idx][1], planet_gradients[gradient_idx][2]);
        }
    }
    view->action_state = 1;
    view->action.docking_phase = 1;
    view->action_timer = 0;
    view->action.docking_ticks = 90;
    gameplay_scratch = 0;
    do
    {
        game_steer_to_target_offset(view, carrier, &bay->center, 0);
        yaw = target_geometry.yaw;
        pitch = target_geometry.pitch;
        view->motion.angles[OBJECT_ROLL] = 0;
        view->motion.angles[OBJECT_YAW] = yaw;
        view->motion.angles[OBJECT_PITCH] = pitch;
        game_rotate_object_basis(view);
        steer_pass = gameplay_scratch;
        view->motion.angles[OBJECT_ROLL] = 0;
        view->motion.angles[OBJECT_PITCH] = 0;
        view->motion.angles[OBJECT_YAW] = 0;
        ++steer_pass;
        gameplay_scratch = steer_pass;
    } while ((sint32)steer_pass < 2);
    view->docking_dir[0] = view->rot.m[0][0];
    view->docking_dir[2] = view->rot.m[2][0];
    view->docking_dir[1] = view->rot.m[1][0];
    view->task_coords[0] = (sint32)(((uint32)(sint16)view->docking_dir[0]) * 375) >> 9;
    view->task_coords[1] = (sint32)(((uint32)(sint16)view->docking_dir[1]) * 375) >> 9;
    view->task_coords[2] = (sint32)(((uint32)(sint16)view->docking_dir[2]) * 375) >> 9;
    formation_choice = random_between(0, 100);
    gameplay_scratch = formation_choice;
    if ((sint32)formation_choice < 35)
    {
        scene_create_docking_ship(view, -47000, 7000, -200000, 1024);
        scene_create_docking_ship(view, -43000, 9000, -240000, 1024);
        scene_create_docking_ship(view, -51000, 9000, -240000, 1024);
    }
    else if ((sint32)formation_choice < 70)
    {
        scene_create_docking_ship(view, -27000, 7000, -240000, 3072);
        scene_create_docking_ship(view, -23000, 9500, -300000, 3072);
        scene_create_docking_ship(view, -31000, 9500, -300000, 3072);
    }
    else
    {
        scene_create_docking_ship(view, -47000, 12000, -150000, 1024);
        scene_create_docking_ship(view, -43000, 12000, -200000, 1024);
        scene_create_docking_ship(view, -51000, 12000, -250000, 1024);
        scene_create_docking_ship(view, -51000, 12000, -300000, 1024);
    }
    game_flight.sequence.control_mode = FLIGHT_DOCKING;
    game_flight.sequence.follow = 1;
    camera_state.mode = 5;
    camera_reset_follow();
    camera_set_target(object_pool.player_view, NULL);
    camera_pos.vx = view->motion.coords[0] - view->task_coords[0];
    camera_pos.vy = view->motion.coords[1] - view->task_coords[1];
    camera_pos.vz = view->motion.coords[2] - view->task_coords[2];
    camera_set_pos(&camera_pos);
    camera_dispatch();
    if (((uint32)random_between(0, 1)) == 0)
    {
        text = "Docking sequence initiated";
        radio_request_message(0x4D, text);
    }
    else
    {
        text = "Commencing docking sequence";
        radio_request_message(0x4E, text);
    }
}

static void mission_tick_training_exit(GAME_OBJECT *object)
{
    uint32 remaining;
    FUNCTION_MARKER(0x800AD890, "GAME.OVL");
    remaining = object->action_timer - 1;
    object->action_timer = remaining;
    if ((sint32)remaining < 0)
        scene_state.exit_code = 3;
}

void level_tick_script(GAME_OBJECT *object)
{
    sint32 player_lost = mission_state.player_lost;
    GAME_OBJECT *player;
    uint32 exit_ticks, boundary_ticks, training_active, waypoint_idx;
    uint32 distance, return_distance, objective_idx, requirement_idx;
    FUNCTION_MARKER(0x800AC624, "GAME.OVL");
    if (player_lost != 0 || scene_state.penalty_frame != 0 || scene_state.scripted_camera != 0)
        return;
    if ((campaign_progress.next.chapter | (uint32)campaign_progress.next.mission << 16) != 0)
    {
        exit_ticks = object->action_timer - 1;
        object->action_timer = exit_ticks;
        if (!(training.active != 0 && (sint32)exit_ticks < 3) && (sint32)object->action_timer > 0)
            return;
        if (stream_slots.active->state != 0)
            return;
        mission_begin_exit(object_pool.player);
        object_invoke(object->remove, object);
        return;
    }
    if (ship_script.boundary.mode != -1)
    {
        boundary_ticks = ship_script.boundary.ticks - 1;
        ship_script.boundary.ticks = (uint16)boundary_ticks;
        if ((sint16)(uint16)boundary_ticks <= 0)
        {
            waypoint_idx = ship_script.boundary.waypoint;
            XASSERT(waypoint_idx < WAYPOINT_CAPACITY);
            player = object_pool.player;
            distance = vector_len_approx((sint32)(ship_script.waypoints[waypoint_idx].x - player->motion.coords[0]), (sint32)(ship_script.waypoints[waypoint_idx].y - player->motion.coords[1]), (sint32)(ship_script.waypoints[waypoint_idx].z - player->motion.coords[2]));
            return_distance = ship_script.boundary.return_distance;
            target_geometry.distance = distance;
            if ((sint32)return_distance < (sint32)distance)
            {
                stream_enqueue_text(300, 1, "OUT OF BOUNDS:  Auto Pilot Engaged");
                player = object_pool.player;
                ship_script.boundary.ticks = 3000;
                player->update = (OBJECT_CALLBACK){game_update_boundary_autopilot, NULL, NULL};
                player->task_coords[0] = ship_script.waypoints[waypoint_idx].x;
                player->task_coords[1] = ship_script.waypoints[waypoint_idx].y;
                player->task_coords[2] = ship_script.waypoints[waypoint_idx].z;
                player->action.return_distance = ship_script.boundary.warning_distance - 40000;
            }
            else
            {
                if ((sint32)ship_script.boundary.warning_distance < (sint32)distance)
                {
                    stream_enqueue_text(300, 1, "WARNING: Close to Mission Boundary");
                }
            }
            ship_script.boundary.ticks = 10;
        }
    }
    for (objective_idx = 0; objective_idx < mission_state.objective_count; ++objective_idx)
    {
        const MISSION_OBJECTIVE *objective = &mission_state.objectives[objective_idx];
        for (requirement_idx = 0; requirement_idx < objective->requirement_count; ++requirement_idx)
        {
            const MISSION_CONDITION *condition = objective->requirements[requirement_idx];
            if ((uint16)condition->check(condition) == 0)
                break;
        }
        if (requirement_idx != objective->requirement_count)
            continue;
        object->action_timer = 6;
        campaign_progress.next.chapter = (uint16)objective->chapter;
        training_active = training.active;
        campaign_progress.next.mission = (uint16)objective->mission;
        if (training_active == 0)
            campaign_progress.result = (uint16)(objective->success == 0 ? 1 : 2);
        return;
    }
}

static void scene_load_tex_page(void)
{
    uint32 reservation, entry_count;
    uint32 *pix;
    PSX_RECT img_rect;
    FUNCTION_MARKER(0x800D164C, "GAME.OVL");
    tex_reset_regions();
    reservation = heap_alloc_back(0x40000);
    entry_count = res_load_into(scene_files.tex_info, tex_atlas, sizeof(tex_atlas)) / sizeof(ATLAS_ENTRY);
    if (entry_count > ATLAS_CAPACITY)
        diagnostic_report(entry_count, 0x80075F80, 0x80075F94);
    pix = malloc(0x40000);
    if (!pix || res_load_into(scene_files.tex_page, pix, 0x40000) != 0x40000)
        abort();
    img_rect.x = 512;
    img_rect.y = 256;
    img_rect.w = 512;
    img_rect.h = 256;
    LoadImagePSX(&img_rect, pix);
    DrawSync(0);
    free(pix);
    heap_free(reservation);
}

static void scene_init_debris(void)
{
    uint32 seed_round, debris_idx, seed;
    FUNCTION_MARKER(0x800BFB40, "GAME.OVL");
    for (seed_round = 0; seed_round < 16; ++seed_round)
    {
        seed = random_streams.scene_seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = seed;
    }
    for (debris_idx = 0; debris_idx < 256; ++debris_idx)
    {
        scene_state.debris[debris_idx].lifetime = 0;
        scene_state.debris[debris_idx].corners = 0;
    }
}

static uint32 scene_init_level(void)
{
    PSX_RECT clear_rect = {0, 0, 512, 512};
    GAME_OBJECT *input_task;
    uint32 offset_x, offset_y;
    sint32 grp_idx;
    FUNCTION_MARKER(0x80092B74, "GAME.OVL");
    object_pool.next_generation = (uint16)0;
    object_init_pool();
    model_init_table();
    game_init_demo_input(campaign_progress.filename);
    game_parse_level_numbers(campaign_progress.filename);
    camera_state.follow_camera = camera_get_follow_motion();
    player_init_objects();
    camera_state.subject.object = object_pool.player;
    camera_state.subject.loading = NULL;
    flight_reset_rates();
    input_task = object_create(0, 0, 0, 0, 0);
    input_task->update = (OBJECT_CALLBACK){NULL, frame_poll_input, NULL};
    srandPSX(0x87654321);
    random_streams.shared_seed = 0x12345678;
    random_streams.scene_seed = 0x12345678;
    frame_buttons.pressed = 0;
    frame_buttons.prev = 0;
    frame_buttons.held = 0;
    mission_state.paused = 0;
    effects_init_pool();
    flashes_init_pool();
    starfield_init();
    tanker_reset_links();
    light_reset_pool();
    game_clear_bursts();
    game_clear_trail_slots();
    particles_clear();
    scene_init_debris();
    if (campaign_progress.credits_active == 0)
        hud_reset_messages();
    sky_init_res();
    model_reset_tex_cache();
    scene_load_tex_page();
    effects_bind_tex();
    message_init();
    game_flight.craft_idx = 0;
    training_init_scenario();
    level_init_script();
    light_init_default_sun();
    sky_init_scene();
    if (campaign_progress.credits_active == 0)
    {
        flight_load_models(game_flight.craft_idx);
        weapons_init_slots();
    }
    game_init_hud_models_and_pals();
    game_init_blob_effect_res();
    tanker_pos_parts();
    planet_init_objects();
    if (campaign_progress.credits_active == 0)
        camera_create_cockpit();
    warp_init_grids();
    scene_stop_loading();
    sound_set_level((uint32)(sint16)audio_settings.effects);
    sound_init_scene_voices();
    frame_advance(1);
    SetDispMask(0);
    ClearImage(&clear_rect, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
    scene_state.mission_sector_idx = stream_load_sector_idx("MISSIONS.INF", "MISSIONS.PAK");
    stream_init();
    frame_set_service(FIELD_STREAM);
    formations.pending = (OBJECT_REFERENCE){0};
    formations.pending_grp = 0;
    for (grp_idx = FORMATION_GROUPS - 1; grp_idx >= 0; --grp_idx)
    {
        formations.grps[grp_idx].count = 0;
    }
    render_set_full_height(512);
    offset_x = video_view.center_x;
    offset_y = video_view.center_y;
    video_view.geom_x = offset_x;
    video_view.geom_y = offset_y;
    system_set_proj_offset((sint32)offset_x, (sint32)offset_y);
    light_refresh_scene();
    credits_init();
    srandPSX(0x87654321);
    random_streams.shared_seed = 0x12345678;
    random_streams.scene_seed = 0x12345678;
    return game_set_scr_tint(255, 255, 255);
}

static void scene_update_docking_ship(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x80087438, "GAME.OVL");
    game_update_object_movement(object);
}

static GAME_OBJECT *scene_create_docking_ship(GAME_OBJECT *owner, uint32 side, uint32 up, uint32 forward, uint32 yaw)
{
    uint32 craft_idx = game_flight.craft_idx;
    GAME_OBJECT *object;
    uint32 y, flags, up_y, up_z, forward_x, forward_y, forward_z;
    FUNCTION_MARKER(0x800871EC, "GAME.OVL");
    object = object_create(game_flight.craft_models[craft_idx], owner->motion.coords[0], owner->motion.coords[1], owner->motion.coords[2], 0);
    object->render.scale_shift = 0xFFFFFFFF;
    object->identifier = 123;
    object->update = (OBJECT_CALLBACK){scene_update_docking_ship, NULL, NULL};
    object->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    flags = object->render.flags;
    object->draw_distance = 0x895440;
    object->motion.angles[OBJECT_ROLL] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.angles[OBJECT_YAW] = 0;
    object->imported = 0;
    object->render.color = 0x808080;
    object->render.flags = flags | 0x100000;
    matrix_copy_rot(&object->rot, &owner->rot);
    object->motion.angles[OBJECT_YAW] = yaw;
    object->motion.angles[OBJECT_ROLL] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    game_rotate_object_basis(object);
    up_y = object->rot.m[1][1] * up;
    up_z = object->rot.m[2][1] * up;
    forward_x = object->rot.m[0][2] * forward;
    object->motion.coords[0] += (uint32)((sint32)((uint32)object->rot.m[0][0] * side) >> 12);
    forward_y = object->rot.m[1][2] * forward;
    object->motion.coords[1] += (uint32)((sint32)((uint32)object->rot.m[1][0] * side) >> 12);
    object->motion.coords[2] += (uint32)((sint32)((uint32)object->rot.m[2][0] * side) >> 12);
    object->motion.coords[0] += (uint32)((sint32)((uint32)object->rot.m[0][1] * up) >> 12);
    y = object->motion.coords[1];
    forward_z = object->rot.m[2][2] * forward;
    object->motion.angles[OBJECT_ROLL] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.angles[OBJECT_YAW] = 0;
    object->motion.coords[1] = y + ((sint32)up_y >> 12);
    object->motion.coords[2] += (uint32)((sint32)up_z >> 12);
    object->motion.coords[0] += (uint32)((sint32)forward_x >> 12);
    object->motion.coords[1] += (uint32)((sint32)forward_y >> 12);
    object->motion.coords[2] += (uint32)((sint32)forward_z >> 12);
    game_set_acceleration_from_basis(object, 1200);
    return object;
}

static void scene_free_credits(void)
{
    FUNCTION_MARKER(0x800EA598, "GAME.OVL");
    if (campaign_progress.credits_active == 0)
        return;
    CREDITS *credits = &scene_state.credits;
    heap_free(credits->line_reservation);
    heap_free(credits->src_reservation);
    heap_free(credits->lines_reservation);
    free(credits->src);
    credits->src = NULL;
    credits->cursor = credits->end = NULL;
}

static void scene_free_models(void)
{
    uint32 model_idx, fragment_idx;
    FUNCTION_MARKER(0x8008314C, "GAME.OVL");
    for (model_idx = 0; (sint32)model_idx < (sint32)game_model_load.count; ++model_idx)
    {
        XASSERT(model_idx < MODEL_CAPACITY);
        MODEL_RECORD *model = &model_table.recs[model_idx];
        if (!model->imported)
            model_free_tmd(&model->mesh);
        else
        {
            model_free_converted_mesh(&model->mesh);
            for (fragment_idx = 0; (sint32)fragment_idx < (sint32)model->fragment_count; ++fragment_idx)
            {
                XASSERT(fragment_idx < MODEL_FRAGMENT_CAPACITY);
                MODEL_FRAGMENT *part = &model->fragments[fragment_idx];
                model_free_converted_mesh(&part->geometry);
                heap_free(part->bounds.box_reservation);
                heap_free(part->bounds.header_reservation);
            }
        }
        if (model->col == &model->col_data)
            heap_free(model->col_data.reservation);
        if (model->grid.reservation)
            heap_free(model->grid.reservation);
    }
    game_model_load.hud = (HUD_MODELS){0};
    game_model_load.count = 0;
    heap_free(model_table.heap_reservation);
}

static void scene_shutdown(void)
{
    sint32 mission_result;
    FUNCTION_MARKER(0x80082FE8, "GAME.OVL");
    sound_stop_scene_voices();
    sky_free_buffers();
    effects_free_payloads();
    game_reset_demo_selection();
    object_remove_all();
    object_init_pool();
    scene_free_credits();
    stream_stop_scene();
    scene_free_models();
    render_reset();
    if ((sint16)campaign_progress.next.chapter == 0)
    {
        campaign_progress.next.chapter = campaign_progress.on_failure.chapter;
        campaign_progress.next.mission = campaign_progress.on_failure.mission;
    }
    if ((sint16)campaign_progress.cur.chapter == 1)
    {
        mission_result = (sint16)campaign_progress.result;
        if (mission_result == 1 || mission_result == 3)
            campaign_stats.failure_streak = ((uint16)(campaign_stats.failure_streak + 1));
    }
}

static uint32 scene_update_objects(void)
{
    GAME_OBJECT *object;
    uint32 rotated, ticks_left, needs_normalization, angles_changed;
    OBJECT_CALLBACK callback;
    GAME_OBJECT *target;
    uint32 distance;
    FUNCTION_MARKER(0x800AD924, "GAME.OVL");
    object = object_pool.active_head;
    while (object != NULL)
    {
        object->update_ticks = (uint8)(object->update_ticks - 1);
        rotated = 0;
        if ((uint32)object->formation_mode == 1)
            game_update_ship_formation(object);
        if (object->update_ticks == 0)
        {
            callback = object->update;
            object->motion.prev_pos.vx = object->motion.coords[0];
            object->motion.prev_pos.vy = object->motion.coords[1];
            object->motion.prev_pos.vz = object->motion.coords[2];
            object_invoke(callback, object);
            object->update_ticks = object->update_interval;
            if ((object->render.flags & 0x100000) != 0)
            {
                if (object->motion.angles[OBJECT_YAW] != 0 || object->motion.angles[OBJECT_PITCH] != 0 || object->motion.angles[OBJECT_ROLL] != 0)
                {
                    game_rotate_object_basis(object);
                    rotated = 1;
                    object->motion.angles[OBJECT_ROLL] = 0;
                    object->motion.angles[OBJECT_PITCH] = 0;
                    object->motion.angles[OBJECT_YAW] = 0;
                }
                ticks_left = object->normalization_ticks - 1;
                object->normalization_ticks = (uint16)ticks_left;
                needs_normalization = (sint16)ticks_left <= 0 && rotated == 1;
                if (needs_normalization == 0)
                {
                    if (frame_number < 5 && video_standard != 0)
                        needs_normalization = 1;
                }
                if (needs_normalization != 0)
                {
                    matrix_normalize(&object->rot, 1);
                    object->normalization_ticks = (uint16)random_between(30, 40);
                }
            }
            else
            {
                angles_changed = object->motion.angles[OBJECT_YAW] != object->motion.prev_angles[OBJECT_YAW];
                if (angles_changed == 0)
                {
                    angles_changed = object->motion.angles[OBJECT_PITCH] != object->motion.prev_angles[OBJECT_PITCH];
                }
                if (angles_changed == 0)
                {
                    angles_changed = object->motion.angles[OBJECT_ROLL] != object->motion.prev_angles[OBJECT_ROLL];
                }
                if (angles_changed != 0)
                {
                    matrix_set_identity(&object->rot);
                    game_rotate_object_basis(object);
                }
            }
        }
        if ((sint32)object->identifier > 0 && object->kind != 0)
        {
            col_check_object(object);
            if ((object->flags & 0x20000) != 0)
                game_update_tractor_beam(object);
            if (((sint16)script_ships[object->identifier].size) == 2)
            {
                if ((object->flags & 0xC000) == 0)
                {
                    object_invoke(object->update_weapons, object);
                }
            }
            else if (object->kind == 3)
            {
                NEARBY_SHIP *tracking = &object->nearby;
                if (tracking->reservation != 0)
                {
                    tracking->refresh_ticks = (uint16)(tracking->refresh_ticks - 1);
                    if ((sint16)tracking->refresh_ticks <= 0)
                    {
                        tracking->refresh_ticks = (uint16)random_between(30, 60);
                        target = game_find_nearest_object(object, 0, 3, 0);
                        if (target != NULL)
                        {
                            target_measure_angles(object, target, 0);
                            distance = target_geometry.distance;
                            if ((sint32)distance <= 199999)
                            {
                                tracking->object = target;
                                tracking->distance = distance;
                                tracking->yaw = (uint16)target_geometry.yaw;
                                tracking->pitch = (uint16)target_geometry.pitch;
                            }
                            else
                            {
                                tracking->object = NULL;
                            }
                        }
                        else
                        {
                            tracking->object = NULL;
                        }
                    }
                }
            }
        }
        object = object->next;
    }
    return object_flush_removed();
}

static void scene_draw_objects(void)
{
    GAME_OBJECT *object;
    uint32 yaw, pitch, roll;
    FUNCTION_MARKER(0x800AE054, "GAME.OVL");
    object = object_pool.active_head;
    while (object != NULL)
    {
        object_invoke(object->draw, object);
        yaw = object->motion.angles[OBJECT_YAW];
        pitch = object->motion.angles[OBJECT_PITCH];
        roll = object->motion.angles[OBJECT_ROLL];
        object->motion.prev_angles[OBJECT_YAW] = yaw;
        object->motion.prev_angles[OBJECT_PITCH] = pitch;
        object->motion.prev_angles[OBJECT_ROLL] = roll;
        object = object->next;
    }
}

static sint32 scene_reset_draw_color(void)
{
    FUNCTION_MARKER(0x80092AD4, "GAME.OVL");
    draw_color.r = 255;
    draw_color.g = 0;
    draw_color.b = 0;
    game_font.bank = 242;
    return draw_set_color_packed(255);
}
