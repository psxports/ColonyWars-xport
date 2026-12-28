#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static const sint32 lod_45k_150k_350k[] = {45000, 150000, 350000, -1};
static const sint32 lod_55k_80k_250k[] = {55000, 80000, 250000, -1};
static const sint32 lod_50k_250k_750k[] = {50000, 250000, 750000, -1};
static const sint32 lod_50k_100k_700k[] = {50000, 100000, 700000, -1};
static const sint32 lod_800k_1700k_4000k[] = {800000, 1700000, 4000000, -1};
static const sint32 lod_250k_850k_3000k[] = {250000, 850000, 3000000, -1};
static const sint32 lod_250k_700k_3000k[] = {250000, 700000, 3000000, -1};
static const sint32 lod_300k_850k_3500k[] = {300000, 850000, 3500000, -1};
static const sint32 lod_180k_500k_1300k[] = {180000, 500000, 1300000, -1};
static const sint32 lod_65k_150k_270k[] = {65000, 150000, 270000, -1};
static const sint32 lod_1350k_2750k[] = {1350000, 2750000, -1};
static const sint32 lod_400k_1700k_3750k[] = {400000, 1700000, 3750000, -1};
static const sint32 lod_450k_700k_3500k[] = {450000, 700000, 3500000, -1};
static const sint32 lod_450k_950k_4500k[] = {450000, 950000, 4500000, -1};
static const sint32 lod_550k_900k_5000k[] = {550000, 900000, 5000000, -1};
static const sint32 lod_400k_600k_3500k[] = {400000, 600000, 3500000, -1};
static const sint32 lod_280k_700k_3000k[] = {280000, 700000, 3000000, -1};
static const sint32 lod_220k_600k_2000k[] = {220000, 600000, 2000000, -1};
static const sint32 lod_130k_250k_1500k[] = {130000, 250000, 1500000, -1};
static const sint32 lod_250k_500k_1750k[] = {250000, 500000, 1750000, -1};
static const sint32 lod_300k_700k_3000k[] = {300000, 700000, 3000000, -1};
static const sint32 lod_500k_950k_3400k[] = {500000, 950000, 3400000, -1};
static const sint32 lod_150k_360k_1500k[] = {150000, 360000, 1500000, -1};
static const sint32 lod_100k_600k_1500k[] = {100000, 600000, 1500000, -1};
static const sint32 lod_300k_600k[] = {300000, 600000, -1};

static void ship_attach_random_light(GAME_OBJECT *object, uint32 vertex_idx, uint32 color)
{
    uint32 period_seed;
    period_seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
    random_streams.scene_seed = (sint32)period_seed >> 1 ^ period_seed << 3;
    light_attach_vertex(object, vertex_idx, color, period_seed & 15 | 32, random_streams.scene_seed & 31);
}

static void ship_init_naval(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4498, "GAME.OVL");
    maneuver_init_standard_control(object);
    ship_attach_random_light(object, 25, 0xFF0000);
    weapons_configure_ship(object, &ship_loadouts[36]);
    object->disable_capable = 1;
    object->flags |= 0x100000;
    engine_init_single(object, (ENGINE_PROFILE){{9, 49, 500, 2000}, 0xFFFFFF, 0x2080FF, 0});
}

static void ship_init_nblizz(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4568, "GAME.OVL");
    maneuver_init_standard_control(object);
    ship_attach_random_light(object, 20, 0x09AFFF);
    weapons_configure_ship(object, &ship_loadouts[37]);
    object->disable_capable = 1;
    object->flags |= 0x100000;
    engine_init_three(object, (ENGINE_PROFILE){{28, 32, 500, 2000}, 0xFFFFFF, 0x2080FF, 0}, (ENGINE_PROFILE){{1, 19, 750, 3000}, 0xFFFFFF, 0x2080FF, 0}, (ENGINE_PROFILE){{41, 58, 500, 2000}, 0xFFFFFF, 0x2080FF, 0});
}

static void ship_init_nthunder(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4690, "GAME.OVL");
    maneuver_init_standard_control(object);
    weapons_configure_ship(object, &ship_loadouts[38]);
    ship_attach_random_light(object, 27, 0xFF);
    object->lod_distances = lod_25k_50k_150k;
    object->disable_capable = 0;
    object->flags |= 0x100000;
    engine_init_single(object, (ENGINE_PROFILE){{0, 2, 500, 2000}, 0xFFFFFF, 0x2080FF, 0});
}

static void ship_init_ntornado(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4768, "GAME.OVL");
    maneuver_init_standard_control(object);
    ship_attach_random_light(object, 5, 0xECFF02);
    weapons_configure_ship(object, &ship_loadouts[39]);
    object->lod_distances = lod_25k_50k_150k;
    object->disable_capable = 0;
    object->flags |= 0x100000;
    engine_init_single(object, (ENGINE_PROFILE){{0, 2, 500, 2000}, 0xFFFFFF, 0x2080FF, 0});
}

static void ship_init_nstorm(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4844, "GAME.OVL");
    maneuver_init_standard_control(object);
    ship_attach_random_light(object, 27, 0x600060);
    weapons_configure_ship(object, &ship_loadouts[40]);
    object->disable_capable = 0;
    object->flags |= 0x100000;
    engine_init_pair(object, (ENGINE_PROFILE){{50, 6, 500, 2000}, 0xFFFFFF, 0x2080FF, 0}, (ENGINE_PROFILE){{53, 9, 500, 2000}, 0xFFFFFF, 0x2080FF, 0});
}

static void ship_init_nspectra(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D493C, "GAME.OVL");
    maneuver_init_standard_control(object);
    weapons_configure_ship(object, &ship_loadouts[42]);
    ship_attach_random_light(object, 42, 0xFF2020);
    ship_attach_random_light(object, 46, 0xFF2020);
    object->disable_capable = 1;
    object->flags |= 0x100000;
    engine_init_single(object, (ENGINE_PROFILE){{1, 16, 500, 2000}, 0xFFFFFF, 0x2080FF, 0});
}

static void ship_init_ntyphoon(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4A5C, "GAME.OVL");
    maneuver_init_standard_control(object);
    ship_attach_random_light(object, 5, 0xFF2020);
    weapons_configure_ship(object, &ship_loadouts[41]);
    object->disable_capable = 1;
    object->flags |= 0x100000;
    engine_init_pair(object, (ENGINE_PROFILE){{20, 38, 500, 2000}, 0xFFFFFF, 0x2080FF, 0}, (ENGINE_PROFILE){{39, 57, 500, 2000}, 0xFFFFFF, 0x2080FF, 0});
}

static void ship_attach_model_light(GAME_OBJECT *object, const char *expected_name, uint32 matching_color, uint32 vertex_idx)
{
    uint32 ship_id = object->identifier, color;
    const char *name = script_ships[ship_id].model_name;
    color = strcmp(name, expected_name) == 0 ? matching_color : 0x025E22;
    ship_attach_random_light(object, vertex_idx, color);
}

static void ship_init_vampire(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4B58, "GAME.OVL");
    maneuver_init_alternate_control(object);
    weapons_configure_ship(object, &ship_loadouts[43]);
    ship_attach_model_light(object, "FVAMPIRE", 0xECFF02, 1);
    engine_init_single(object, (ENGINE_PROFILE){{77, 74, 357, 1500}, 0xFFFFFF, 0xFF4000, 0});
}

static void ship_init_angel(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4C48, "GAME.OVL");
    maneuver_init_alternate_control(object);
    weapons_configure_ship(object, &ship_loadouts[44]);
    ship_attach_model_light(object, "FANGEL", 0xFF, 1);
    engine_init_pair(object, (ENGINE_PROFILE){{127, 128, 500, 2000}, 0xFFFFFF, 0xFF4000, 0}, (ENGINE_PROFILE){{131, 132, 500, 2000}, 0xFFFFFF, 0xFF4000, 0});
}

static void ship_init_chimera(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4D5C, "GAME.OVL");
    maneuver_init_alternate_control(object);
    weapons_configure_ship(object, &ship_loadouts[45]);
    ship_attach_model_light(object, "FCHIMERA", 0x600060, 84);
    engine_init_pair(object, (ENGINE_PROFILE){{89, 90, 500, 2000}, 0xFFFFFF, 0xFF4000, 0}, (ENGINE_PROFILE){{93, 94, 500, 2000}, 0xFFFFFF, 0xFF4000, 0});
}

static void ship_init_hydra(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4E74, "GAME.OVL");
    maneuver_init_alternate_control(object);
    weapons_configure_ship(object, &ship_loadouts[46]);
    ship_attach_model_light(object, "FHYDRA", 0xFF0000, 76);
    engine_init_single(object, (ENGINE_PROFILE){{81, 80, 500, 2000}, 0xFFFFFF, 0xFF4000, -100});
}

static void ship_init_demon(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D4F64, "GAME.OVL");
    maneuver_init_alternate_control(object);
    weapons_configure_ship(object, &ship_loadouts[47]);
    ship_attach_model_light(object, "FDEMON", 0x09AFFF, 19);
    engine_init_single(object, (ENGINE_PROFILE){{126, 126, 700, 2500}, 0xFFFFFF, 0xFF4000, 0});
}

static void ship_init_eclipse(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D5054, "GAME.OVL");
    maneuver_init_alternate_control(object);
    weapons_configure_ship(object, &ship_loadouts[48]);
    ship_attach_model_light(object, "FECLIPSE", 0xFF2020, 86);
    engine_init_single(object, (ENGINE_PROFILE){{37, 43, 500, 2000}, 0xFFFFFF, 0xFF4000, 0});
}

static uint32 ship_init_escape(GAME_OBJECT *object)
{
    uint32 period_seed;
    FUNCTION_MARKER(0x800D5144, "GAME.OVL");
    maneuver_init_alternate_control(object);
    period_seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
    object->flags |= 0x200000;
    random_streams.scene_seed = (sint32)period_seed >> 1 ^ period_seed << 3;
    light_attach_vertex(object, 10, 0xBBBBBB, period_seed & 15 | 32, random_streams.scene_seed & 31);
    object->draw = (OBJECT_CALLBACK){hud_draw_and_select_target, NULL, NULL};
    return 0x800A5E84;
}

static void ship_init_edronea(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D51D4, "GAME.OVL");
    maneuver_init_standard_control(object);
    ship_attach_random_light(object, 86, 0x025E22);
    engine_init_pair(object, (ENGINE_PROFILE){{14, 2, 250, 750}, 0xFFFFFF, 0xFF4000, 0}, (ENGINE_PROFILE){{4, 9, 250, 750}, 0xFFFFFF, 0xFF4000, 0});
}

static void ship_init_edroneb(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D52A8, "GAME.OVL");
    maneuver_init_standard_control(object);
    ship_attach_random_light(object, 86, 0x025E22);
    weapons_configure_ship(object, &ship_loadouts[49]);
    engine_init_pair(object, (ENGINE_PROFILE){{14, 2, 250, 750}, 0xFFFFFF, 0xFF4000, 0}, (ENGINE_PROFILE){{4, 9, 250, 750}, 0xFFFFFF, 0xFF4000, 0});
}

static void ship_init_attack_runs(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D5440, "GAME.OVL");
    object->draw = (OBJECT_CALLBACK){game_draw_scene_object, NULL, NULL};
    object->on_death = (OBJECT_CALLBACK){NULL, object_finish_action, NULL};
    object->remove = (OBJECT_CALLBACK){object_begin_destruction, NULL, NULL};
    object->engage = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->attack_runs.reservation = heap_alloc_back(324);
    object->attack_runs.valid_mask = 0;
    object->lod_distances = lod_250k_500k_1000k;
    object->hangar.count = 0;
    object->hangar.reservation = 0;
    if ((uint8)script_ships[object->identifier].model_name[0] == 0x46)
    {
        object->flags |= 0x100;
    }
}

static void ship_init_eldronea(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800D538C, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_45k_150k_350k;
    engine_init_three(object, (ENGINE_PROFILE){{9, 118, 250, 750}, 0xFFFFFF, 0xFF4000, 0}, (ENGINE_PROFILE){{8, 119, 250, 750}, 0xFFFFFF, 0xFF4000, 0}, (ENGINE_PROFILE){{118, 8, 250, 750}, 0xFFFFFF, 0xFF4000, 0});
}

static void ship_add_attack_run(GAME_OBJECT *object, uint32 first_vertex, uint32 last_vertex, uint32 run_number)
{
    GAME_OBJECT *ship;
    const MODEL_GEOMETRY *mesh;
    ATTACK_RUN *route;
    uint32 run_idx, scale_shift, endpoint;
    FUNCTION_MARKER(0x800D7FB4, "GAME.OVL");
    ship = object;
    XASSERT(ship->model_idx < MODEL_CAPACITY);
    mesh = &model_table.recs[ship->model_idx].mesh;
    if (first_vertex >= mesh->vertex_count)
        diagnostic_report(ship->identifier, 0x80076398, 0);
    if (last_vertex >= mesh->vertex_count)
        diagnostic_report(ship->identifier, 0x800763B8, 0);
    run_idx = run_number - 1;
    if (run_idx >= 10)
        diagnostic_report(ship->identifier, 0x800763D8, 0);
    if (run_idx >= 10 || first_vertex >= mesh->vertex_count || last_vertex >= mesh->vertex_count)
        return;

    route = &ship->attack_runs.routes[run_idx];
    scale_shift = ship->render.scale_shift;
    for (endpoint = 0; endpoint < 2; ++endpoint)
    {
        const SVECTOR *vertex = &mesh->vertices[endpoint ? last_vertex : first_vertex];
        uint32 *point = endpoint ? route->end.coords : route->start.coords;
        if ((sint32)scale_shift > 0)
        {
            point[0] = (uint32)(sint32)vertex->vx << (scale_shift & 31);
            point[1] = (uint32)(sint32)vertex->vy << (scale_shift & 31);
            point[2] = (uint32)(sint32)vertex->vz << (scale_shift & 31);
        }
        else
        {
            uint32 shift = (0 - scale_shift) & 31;
            point[0] = vertex->vx >> shift;
            point[1] = vertex->vy >> shift;
            point[2] = vertex->vz >> shift;
        }
    }
    ship->attack_runs.valid_mask |= 1u << run_idx;
}

void ship_set_attack_runs(GAME_OBJECT *object, const uint32 runs[10][2])
{
    uint32 run_idx;
    for (run_idx = 0; run_idx < 10; ++run_idx)
    {
        ship_add_attack_run(object, runs[run_idx][0], runs[run_idx][1], run_idx + 1);
    }
}

static void ship_init_ntanker(GAME_OBJECT *object)
{
    static const uint32 runs[10][2] = {
        {93,  122},
        {120, 123},
        {68,  69 },
        {126, 3  },
        {0,   1  },
        {34,  35 },
        {66,  75 },
        {93,  97 },
        {2,   126},
        {117, 118},
    };
    FUNCTION_MARKER(0x800D5A90, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_45k_150k_350k;
    weapons_configure_ship(object, &ship_loadouts[14]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    tanker_create_parts(object);
    ship_set_attack_runs(object, runs);
    engine_init_three(object, (ENGINE_PROFILE){{77, 80, 550, 2500}, 0xFFFFFF, 0x20C0FF, 750}, (ENGINE_PROFILE){{107, 78, 550, 2500}, 0xFFFFFF, 0x20C0FF, 750}, (ENGINE_PROFILE){{107, 80, 1350, 3750}, 0xFFFFFF, 0x20C0FF, 750});
}

static void ship_init_napc(GAME_OBJECT *object)
{
    uint32 seed, period_seed;
    static const uint32 runs[10][2] = {
        {95,  102},
        {96,  97 },
        {95,  98 },
        {85,  86 },
        {100, 105},
        {94,  106},
        {32,  8  },
        {15,  45 },
        {65,  57 },
        {51,  60 },
    };
    FUNCTION_MARKER(0x800D5C3C, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_55k_80k_250k;
    weapons_configure_ship(object, &ship_loadouts[15]);
    seed = random_streams.scene_seed;
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    period_seed = (sint32)seed >> 1 ^ seed << 3;
    random_streams.scene_seed = (sint32)period_seed >> 1 ^ period_seed << 3;
    light_attach_vertex(object, 5, 0xFFFFFF, period_seed & 15 | 32, random_streams.scene_seed & 31);
    ship_set_attack_runs(object, runs);
    engine_init_single(object, (ENGINE_PROFILE){{95, 106, 600, 2000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_ncargo(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 100, 30, {{43, 41, 42, 40}, {25, 23, 24, 22}, {29, 27, 28, 26}}
    };
    static const uint32 runs[10][2] = {
        {105, 91 },
        {104, 103},
        {90,  89 },
        {38,  39 },
        {88,  106},
        {45,  44 },
        {22,  24 },
        {58,  59 },
        {84,  85 },
        {106, 104},
    };
    FUNCTION_MARKER(0x800D5DD8, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_50k_250k_750k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[12]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_single(object, (ENGINE_PROFILE){{77, 80, 600, 2000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_ncivi(GAME_OBJECT *object)
{
    static const uint32 runs[10][2] = {
        {31,  30 },
        {28,  7  },
        {36,  117},
        {17,  11 },
        {8,   14 },
        {3,   10 },
        {4,   3  },
        {56,  119},
        {43,  0  },
        {100, 46 },
    };
    FUNCTION_MARKER(0x800D5F8C, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_50k_100k_700k;
    weapons_configure_ship(object, &ship_loadouts[13]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_three(object, (ENGINE_PROFILE){{62, 59, 1500, 5000}, 0xFFFFFF, 0x20C0FF, 1500}, (ENGINE_PROFILE){{60, 64, 1500, 5000}, 0xFFFFFF, 0x20C0FF, 1500}, (ENGINE_PROFILE){{63, 68, 3500, 7500}, 0xFFFFFF, 0x20C0FF, 1500});
}

static void ship_init_ncomms(GAME_OBJECT *object)
{
    static const uint32 runs[10][2] = {
        {19,  42 },
        {148, 22 },
        {148, 42 },
        {117, 43 },
        {29,  21 },
        {46,  48 },
        {136, 134},
        {144, 145},
        {53,  76 },
        {58,  78 },
    };
    FUNCTION_MARKER(0x800D6130, "GAME.OVL");
    ship_init_attack_runs(object);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    weapons_configure_ship(object, &ship_loadouts[17]);
    ship_set_attack_runs(object, runs);
    engine_init_single(object, (ENGINE_PROFILE){{134, 145, 1500, 5000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_ncommand(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 100, 30, {{112, 120, 111, 119}, {113, 117, 114, 118}, {115, 102, 116, 103}}
    };
    static const uint32 runs[10][2] = {
        {121, 124},
        {113, 117},
        {54,  55 },
        {54,  52 },
        {44,  45 },
        {21,  28 },
        {15,  26 },
        {24,  28 },
        {25,  29 },
        {175, 25 },
    };
    FUNCTION_MARKER(0x800D6274, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_800k_1700k_4000k;
    carrier_init_bay_geometry(object, &profile);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    weapons_configure_ship(object, &ship_loadouts[18]);
    ship_set_attack_runs(object, runs);
    engine_init_pair(object, (ENGINE_PROFILE){{179, 186, 7500, 25000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{161, 168, 7500, 25000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_ncruiser(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 80, 40, {{123, 121, 101, 102}, {28, 27, 29, 30}, {21, 20, 22, 23}}
    };
    static const uint32 runs[10][2] = {
        {111, 112},
        {111, 122},
        {103, 104},
        {16,  19 },
        {24,  25 },
        {83,  108},
        {155, 150},
        {175, 169},
        {171, 164},
        {147, 157},
    };
    FUNCTION_MARKER(0x800D6450, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_250k_850k_3000k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[1]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_pair(object, (ENGINE_PROFILE){{166, 177, 7500, 25000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{148, 159, 7500, 25000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_ndestroy(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 70, 50, {{99, 98, 95, 94}, {14, 12, 15, 13}, {18, 16, 19, 17}}
    };
    static const uint32 runs[10][2] = {
        {22,  43 },
        {43,  63 },
        {43,  62 },
        {72,  73 },
        {107, 121},
        {122, 3  },
        {70,  71 },
        {154, 151},
        {147, 163},
        {220, 212},
    };
    FUNCTION_MARKER(0x800D662C, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_250k_700k_3000k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[2]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_three(object, (ENGINE_PROFILE){{175, 186, 7500, 25000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{193, 204, 7500, 25000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{211, 222, 7500, 25000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_ndread(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 60, 50, {{26, 29, 25, 28}, {32, 35, 31, 34}, {20, 23, 19, 22}}
    };
    static const uint32 runs[10][2] = {
        {28,  25 },
        {125, 118},
        {31,  29 },
        {175, 65 },
        {198, 199},
        {198, 151},
        {0,   4  },
        {10,  7  },
        {130, 115},
        {207, 191},
    };
    FUNCTION_MARKER(0x800D682C, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_300k_850k_3500k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[3]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_four(object, (ENGINE_PROFILE){{283, 294, 15000, 50000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{247, 258, 15000, 50000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{301, 312, 15000, 50000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{265, 276, 15000, 50000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_nfrigate(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 80, 40, {{68, 70, 69, 71}, {64, 65, 62, 63}, {23, 72, 24, 73}}
    };
    static const uint32 runs[10][2] = {
        {93,  112},
        {93,  96 },
        {14,  155},
        {118, 22 },
        {139, 26 },
        {23,  98 },
        {76,  57 },
        {147, 21 },
        {50,  62 },
        {67,  47 },
    };
    FUNCTION_MARKER(0x800D6A50, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_180k_500k_1300k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[0]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_pair(object, (ENGINE_PROFILE){{133, 140, 7500, 25000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{151, 158, 7500, 25000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_nmedi(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        2, 128, 25, {{20, 1, 27, 24}, {0, 18, 22, 16}}
    };
    static const uint32 runs[10][2] = {
        {86, 88},
        {85, 96},
        {75, 76},
        {40, 45},
        {63, 19},
        {15, 64},
        {25, 16},
        {2,  14},
        {6,  20},
        {0,  25},
    };
    FUNCTION_MARKER(0x800D6C2C, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_65k_150k_270k;
    carrier_init_bay_geometry(object, &profile);
    ship_set_attack_runs(object, runs);
    engine_init_single(object, (ENGINE_PROFILE){{85, 96, 500, 1500}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_ntitan(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 40, 60, {{122, 108, 158, 133}, {97, 65, 96, 64}, {110, 35, 101, 36}}
    };
    static const uint32 runs[10][2] = {
        {37,  48 },
        {9,   89 },
        {158, 169},
        {158, 166},
        {28,  95 },
        {227, 218},
        {223, 230},
        {179, 199},
        {22,  48 },
        {89,  41 },
    };
    FUNCTION_MARKER(0x800D6DC4, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_1350k_2750k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[25]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_three(object, (ENGINE_PROFILE){{246, 239, 15000, 50000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{207, 214, 15000, 50000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{231, 220, 15000, 50000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_ntitans(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 40, 60, {{55, 82, 23, 43}, {47, 113, 49, 34}, {121, 15, 17, 16}}
    };
    static const uint32 runs[10][2] = {
        {224, 233},
        {117, 23 },
        {25,  20 },
        {54,  90 },
        {203, 217},
        {128, 129},
        {174, 172},
        {153, 157},
        {105, 187},
        {26,  27 },
    };
    FUNCTION_MARKER(0x800D6FC4, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_1350k_2750k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[26]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_four(object, (ENGINE_PROFILE){{284, 291, 30000, 100000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{297, 308, 30000, 100000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{275, 268, 30000, 100000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{249, 260, 30000, 100000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_ncarrier(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 28, 10, {{12, 59, 13, 55}, {198, 191, 181, 174}, {190, 199, 173, 182}}
    };
    static const uint32 runs[10][2] = {
        {164, 165},
        {142, 143},
        {78,  80 },
        {163, 121},
        {68,  66 },
        {143, 145},
        {88,  165},
        {119, 126},
        {78,  51 },
        {112, 113},
    };
    FUNCTION_MARKER(0x800D71EC, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_400k_1700k_3750k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[20]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_pair(object, (ENGINE_PROFILE){{325, 336, 15000, 50000}, 0xFFFFFF, 0x20C0FF, 0}, (ENGINE_PROFILE){{307, 318, 15000, 50000}, 0xFFFFFF, 0x20C0FF, 0});
}

static void ship_init_narms(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        2, 70, 50, {{297, 296, 291, 290}, {295, 294, 293, 292}}
    };
    static const uint32 runs[10][2] = {
        {162, 158},
        {128, 119},
        {96,  95 },
        {297, 290},
        {190, 177},
        {294, 295},
        {282, 40 },
        {117, 123},
        {165, 168},
        {107, 177},
    };
    FUNCTION_MARKER(0x800D73C8, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_450k_700k_3500k;
    object->flags |= 0x04000000;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[9]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_narmss(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        2, 70, 50, {{297, 296, 291, 290}, {295, 294, 293, 292}}
    };
    static const uint32 runs[10][2] = {
        {162, 158},
        {167, 171},
        {109, 115},
        {282, 40 },
        {123, 117},
        {155, 125},
        {188, 179},
        {290, 291},
        {292, 293},
        {40,  49 },
    };
    FUNCTION_MARKER(0x800D7554, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_450k_700k_3500k;
    object->flags |= 0x04000000;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[10]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_nbattlee(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        5, 15, 75, {{213, 214, 212, 211}, {216, 218, 215, 217}, {222, 224, 221, 223}, {226, 227, 225, 228}, {206, 208, 203, 207}}
    };
    static const uint32 runs[10][2] = {
        {191, 47 },
        {54,  50 },
        {29,  28 },
        {179, 17 },
        {233, 0  },
        {188, 96 },
        {2,   97 },
        {155, 89 },
        {234, 17 },
        {127, 186},
    };
    FUNCTION_MARKER(0x800D76E0, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_450k_950k_4500k;
    object->flags |= 0x04000000;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[7]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_nbattleh(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        5, 15, 75, {{213, 214, 212, 211}, {216, 218, 215, 217}, {222, 224, 221, 223}, {226, 227, 225, 228}, {206, 208, 203, 207}}
    };
    static const uint32 runs[10][2] = {
        {53,  47 },
        {55,  51 },
        {80,  74 },
        {335, 108},
        {140, 24 },
        {22,  28 },
        {36,  41 },
        {167, 48 },
        {170, 45 },
        {236, 75 },
    };
    FUNCTION_MARKER(0x800D786C, "GAME.OVL");
    object->flags |= 0x04000000;
    ship_init_attack_runs(object);
    object->lod_distances = lod_450k_950k_4500k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[8]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_nstation(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 110, 40, {{191, 190, 194, 193}, {81, 80, 84, 83}, {301, 300, 304, 303}}
    };
    static const uint32 runs[10][2] = {
        {317, 227},
        {229, 230},
        {117, 123},
        {121, 122},
        {11,  12 },
        {144, 254},
        {213, 193},
        {174, 192},
        {83,  103},
        {288, 303},
    };
    FUNCTION_MARKER(0x800D79F8, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_550k_900k_5000k;
    object->flags |= 0x04000000;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[4]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_nport(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 55, 85, {{123, 124, 101, 102}, {129, 130, 96, 95}, {113, 114, 111, 112}}
    };
    static const uint32 runs[10][2] = {
        {292, 35 },
        {25,  28 },
        {37,  33 },
        {24,  34 },
        {29,  294},
        {36,  39 },
        {147, 138},
        {171, 57 },
        {172, 176},
        {205, 204},
    };
    FUNCTION_MARKER(0x800D7B84, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_400k_600k_3500k;
    object->flags |= 0x04000000;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[5]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_nstarprt(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 35, 42, {{107, 106, 57, 59}, {108, 258, 61, 60}, {122, 124, 123, 125}}
    };
    static const uint32 runs[10][2] = {
        {154, 152},
        {32,  33 },
        {34,  1  },
        {164, 227},
        {94,  88 },
        {146, 145},
        {142, 143},
        {81,  276},
        {60,  72 },
        {7,   0  },
    };
    FUNCTION_MARKER(0x800D7D10, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_280k_700k_3000k;
    object->flags |= 0x04000000;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[6]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_nmining(GAME_OBJECT *object)
{
    static const uint32 runs[10][2] = {
        {210, 205},
        {226, 227},
        {50,  51 },
        {219, 218},
        {85,  81 },
        {112, 113},
        {197, 199},
        {118, 98 },
        {107, 109},
        {84,  82 },
    };
    FUNCTION_MARKER(0x800D7E9C, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_220k_600k_2000k;
    weapons_configure_ship(object, &ship_loadouts[11]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_lapc(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        2, 128, 20, {{46, 105, 62, 122}, {106, 45, 116, 61}}
    };
    uint32 seed, period_seed;
    static const uint32 runs[10][2] = {
        {93,  94 },
        {20,  22 },
        {42,  70 },
        {69,  41 },
        {120, 117},
        {119, 125},
        {118, 37 },
        {2,   5  },
        {47,  53 },
        {73,  89 },
    };
    FUNCTION_MARKER(0x800D8210, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_55k_80k_250k;
    weapons_configure_ship(object, &ship_loadouts[34]);
    carrier_init_bay_geometry(object, &profile);
    seed = random_streams.scene_seed;
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    period_seed = (sint32)seed >> 1 ^ seed << 3;
    random_streams.scene_seed = (sint32)period_seed >> 1 ^ period_seed << 3;
    light_attach_vertex(object, 5, 0x025E22, period_seed & 15 | 32, random_streams.scene_seed & 31);
    ship_set_attack_runs(object, runs);
    engine_init_single(object, (ENGINE_PROFILE){{81, 85, 750, 2500}, 0xFFFFFF, 0xFF8080, 0});
}

static void ship_init_lcargo(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 128, 20, {{43, 41, 42, 40}, {25, 23, 24, 22}, {29, 27, 28, 26}}
    };
    static const uint32 runs[10][2] = {
        {38,  39 },
        {89,  90 },
        {103, 105},
        {106, 88 },
        {62,  64 },
        {84,  85 },
        {59,  60 },
        {26,  28 },
        {0,   3  },
        {100, 105},
    };
    FUNCTION_MARKER(0x800D8410, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_50k_250k_750k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[31]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_single(object, (ENGINE_PROFILE){{79, 83, 3750, 12500}, 0xFFFFFF, 0xFF8080, 0});
}

static void ship_init_civi(GAME_OBJECT *object)
{
    static const uint32 runs[10][2] = {
        {31,  30 },
        {28,  7  },
        {36,  117},
        {17,  11 },
        {8,   14 },
        {3,   10 },
        {4,   3  },
        {56,  119},
        {43,  0  },
        {100, 46 },
    };
    FUNCTION_MARKER(0x800D85C4, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_50k_100k_700k;
    weapons_configure_ship(object, &ship_loadouts[32]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_three(object, (ENGINE_PROFILE){{62, 59, 1500, 5000}, 0xFFFFFF, 0xFF8080, 1500}, (ENGINE_PROFILE){{60, 64, 1500, 5000}, 0xFFFFFF, 0xFF8080, 1500}, (ENGINE_PROFILE){{63, 68, 3500, 7500}, 0xFFFFFF, 0xFF8080, 1500});
}

static void ship_init_command(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        2, 128, 20, {{23, 30, 29, 31}, {33, 22, 32, 28}}
    };
    static const uint32 runs[10][2] = {
        {202, 200},
        {33,  121},
        {18,  118},
        {241, 201},
        {200, 221},
        {134, 137},
        {132, 136},
        {145, 142},
        {212, 214},
        {58,  68 },
    };
    FUNCTION_MARKER(0x800D8768, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_130k_250k_1500k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[35]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_pair(object, (ENGINE_PROFILE){{247, 249, 1200, 4000}, 0xFFFFFF, 0xFF8080, 0}, (ENGINE_PROFILE){{251, 259, 1200, 4000}, 0xFFFFFF, 0xFF8080, 0});
}

static void ship_update_attached_model(GAME_OBJECT *object)
{
    GAME_OBJECT *parent;
    uint32 attached_yaw;
    FUNCTION_MARKER(0x800D8B64, "GAME.OVL");
    parent = object->task_target.object;
    if (parent->kind == 0)
    {
        object_invoke(object->remove, object);
        return;
    }
    carrier_pos_ship_at_offset(parent, &object->task_offset, object);
    matrix_copy_rot(&object->rot, &parent->rot);
    attached_yaw = object->action.attached_yaw;
    object->motion.angles[OBJECT_YAW] = attached_yaw;
}

static void ship_forward_model_hit(GAME_OBJECT *object, VECTOR *hit_pos, VECTOR *hit_vector, GAME_OBJECT *other, EFFECT *projectile, uint32 hit_kind, DAMAGE_SOURCE damage_src)
{
    GAME_OBJECT *parent;
    FUNCTION_MARKER(0x800D8BE4, "GAME.OVL");
    parent = object->task_target.object;
    if (object->kind == 0)
        return;
    if (parent->kind == 0)
        return;
    parent->attacker.object = object->attacker.object;
    parent->attacker.generation = object->attacker.generation;
    game_handle_ship_hit(parent, hit_pos, hit_vector, other, projectile, hit_kind, damage_src);
}

static void ship_init_lcomms(GAME_OBJECT *object)
{
    GAME_OBJECT *child;
    uint32 scale, y_shift, z_shift;
    static const uint32 runs[10][2] = {
        {31,  28 },
        {44,  45 },
        {42,  43 },
        {30,  16 },
        {6,   13 },
        {159, 138},
        {151, 146},
        {46,  47 },
        {169, 155},
        {3,   0  },
    };
    FUNCTION_MARKER(0x800D8944, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_250k_500k_1750k;
    ship_set_attack_runs(object, runs);

    child = object_create(model_indices.lcomms + 3, object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 6);
    child->update = (OBJECT_CALLBACK){ship_update_attached_model, NULL, NULL};
    child->on_hit = ship_forward_model_hit;
    child->kind = 6;
    child->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    child->task_target.object = object;
    child->task_target.generation = object->generation;
    scale = object->render.scale_shift;
    child->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    child->damage_src = DAMAGE_SMALL_SHIP;
    child->flags = 0;
    child->task_coords[0] = 0;
    child->action.attached_yaw = 0;
    child->render.scale_shift = scale;
    y_shift = child->render.scale_shift;
    z_shift = child->render.scale_shift;
    if ((sint32)y_shift < 0)
        y_shift = 0 - y_shift;
    if ((sint32)z_shift < 0)
        z_shift = 0 - z_shift;
    child->task_coords[1] = (uint32)-7850 << (y_shift & 31);
    child->task_coords[2] = (uint32)-8300 << (z_shift & 31);
    engine_init_pair(object, (ENGINE_PROFILE){{130, 132, 4500, 15000}, 0xFFFFFF, 0xFF8080, 0}, (ENGINE_PROFILE){{134, 136, 4500, 15000}, 0xFFFFFF, 0xFF8080, 0});
}

static void ship_init_cruiser(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        2, 30, 50, {{60, 61, 58, 59}, {55, 54, 57, 56}}
    };
    static const uint32 runs[10][2] = {
        {26,  24 },
        {24,  27 },
        {28,  29 },
        {94,  95 },
        {143, 20 },
        {22,  123},
        {154, 156},
        {7,   3  },
        {91,  7  },
        {165, 80 },
    };
    FUNCTION_MARKER(0x800D8C50, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_220k_600k_2000k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[22]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_pair(object, (ENGINE_PROFILE){{74, 76, 15000, 50000}, 0xFFFFFF, 0xFF8080, 0}, (ENGINE_PROFILE){{67, 69, 15000, 50000}, 0xFFFFFF, 0xFF8080, 0});
}

static void ship_init_destroy(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        2, 18, 65, {{108, 109, 106, 107}, {111, 110, 113, 112}}
    };
    static const uint32 runs[10][2] = {
        {36,  37 },
        {11,  9  },
        {12,  13 },
        {212, 213},
        {37,  217},
        {241, 242},
        {218, 219},
        {240, 241},
        {243, 252},
        {206, 26 },
    };
    FUNCTION_MARKER(0x800D8E2C, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_300k_700k_3000k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[23]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_three(object, (ENGINE_PROFILE){{158, 164, 22500, 75000}, 0xFFFFFF, 0xFF8080, 0}, (ENGINE_PROFILE){{160, 163, 22500, 75000}, 0xFFFFFF, 0xFF8080, 0}, (ENGINE_PROFILE){{164, 161, 22500, 75000}, 0xFFFFFF, 0xFF8080, 0});
}

static void ship_init_dread(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        4, 25, 68, {{233, 128, 117, 129}, {13, 123, 33, 122}, {128, 12, 129, 18}, {123, 232, 122, 114}}
    };
    static const uint32 runs[10][2] = {
        {145, 142},
        {136, 132},
        {187, 139},
        {18,  129},
        {202, 200},
        {201, 226},
        {159, 161},
        {67,  68 },
        {241, 129},
        {11,  10 },
    };
    FUNCTION_MARKER(0x800D9030, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_500k_950k_3400k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[24]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_three(object, (ENGINE_PROFILE){{106, 106, 20000, 90000}, 0xFFFFFF, 0xFF8080, 15000}, (ENGINE_PROFILE){{112, 112, 20000, 90000}, 0xFFFFFF, 0xFF8080, 15000}, (ENGINE_PROFILE){{106, 112, 30000, 100000}, 0xFFFFFF, 0xFF8080, 15000});
}

static void ship_init_frigate(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        2, 60, 50, {{54, 55, 52, 53}, {58, 59, 56, 57}}
    };
    static const uint32 runs[10][2] = {
        {10,  11 },
        {47,  65 },
        {45,  64 },
        {6,   7  },
        {4,   5  },
        {67,  50 },
        {48,  50 },
        {128, 127},
        {139, 137},
        {8,   144},
    };
    FUNCTION_MARKER(0x800D923C, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_150k_360k_1500k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[21]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
    engine_init_pair(object, (ENGINE_PROFILE){{85, 86, 7500, 25000}, 0xFFFFFF, 0xFF8080, 0}, (ENGINE_PROFILE){{89, 90, 7500, 25000}, 0xFFFFFF, 0xFF8080, 0});
}

static void ship_init_lmedi(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        2, 128, 20, {{20, 1, 27, 24}, {0, 18, 22, 16}}
    };
    static const uint32 runs[10][2] = {
        {31, 37},
        {30, 34},
        {39, 46},
        {48, 54},
        {46, 45},
        {18, 26},
        {89, 5 },
        {24, 11},
        {43, 44},
        {29, 30},
    };
    FUNCTION_MARKER(0x800D9418, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_100k_600k_1500k;
    carrier_init_bay_geometry(object, &profile);
    ship_set_attack_runs(object, runs);
    engine_init_single(object, (ENGINE_PROFILE){{107, 109, 1500, 5000}, 0xFFFFFF, 0xFF8080, 1500});
}

static void ship_init_ltanker(GAME_OBJECT *object)
{
    static const uint32 runs[10][2] = {
        {93,  121},
        {97,  122},
        {2,   3  },
        {126, 127},
        {0,   1  },
        {116, 115},
        {32,  33 },
        {42,  68 },
        {74,  71 },
        {122, 123},
    };
    FUNCTION_MARKER(0x800D95B4, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_45k_150k_350k;
    weapons_configure_ship(object, &ship_loadouts[33]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    tanker_create_parts(object);
    ship_set_attack_runs(object, runs);
    engine_init_three(object, (ENGINE_PROFILE){{76, 107, 750, 2500}, 0xFFFFFF, 0xFF8080, 500}, (ENGINE_PROFILE){{78, 107, 750, 2500}, 0xFFFFFF, 0xFF8080, 500}, (ENGINE_PROFILE){{107, 80, 1750, 3750}, 0xFFFFFF, 0xFF8080, 500});
}

static void ship_init_lbattle(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        5, 15, 75, {{213, 214, 212, 211}, {216, 218, 215, 217}, {222, 224, 221, 223}, {226, 227, 225, 228}, {206, 208, 203, 207}}
    };
    static const uint32 runs[10][2] = {
        {191, 47 },
        {54,  50 },
        {29,  28 },
        {179, 17 },
        {233, 0  },
        {188, 96 },
        {2,   97 },
        {155, 89 },
        {234, 17 },
        {127, 186},
    };
    FUNCTION_MARKER(0x800D9760, "GAME.OVL");
    object->flags |= 0x04000000;
    ship_init_attack_runs(object);
    object->lod_distances = lod_450k_950k_4500k;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[30]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_lstation(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 110, 40, {{81, 80, 84, 83}, {301, 300, 304, 303}, {191, 190, 194, 193}}
    };
    static const uint32 runs[10][2] = {
        {317, 227},
        {229, 230},
        {117, 123},
        {121, 122},
        {11,  12 },
        {144, 254},
        {213, 193},
        {174, 192},
        {83,  103},
        {288, 303},
    };
    FUNCTION_MARKER(0x800D98EC, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_550k_900k_5000k;
    object->flags |= 0x04000000;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[27]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_lport(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 55, 85, {{123, 124, 101, 102}, {129, 130, 96, 95}, {113, 114, 111, 112}}
    };
    static const uint32 runs[10][2] = {
        {154, 152},
        {61,  99 },
        {142, 151},
        {188, 197},
        {128, 133},
        {59,  98 },
        {90,  93 },
        {151, 112},
        {34,  26 },
        {75,  81 },
    };
    FUNCTION_MARKER(0x800D9A78, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_400k_600k_3500k;
    object->flags |= 0x04000000;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[28]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_starprt(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 35, 42, {{107, 106, 57, 59}, {108, 258, 61, 60}, {122, 124, 123, 125}}
    };
    static const uint32 runs[10][2] = {
        {154, 152},
        {32,  33 },
        {34,  1  },
        {164, 227},
        {94,  88 },
        {146, 145},
        {142, 143},
        {81,  276},
        {60,  72 },
        {7,   0  },
    };
    FUNCTION_MARKER(0x800D9C04, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_400k_600k_3500k;
    object->flags |= 0x04000000;
    carrier_init_bay_geometry(object, &profile);
    weapons_configure_ship(object, &ship_loadouts[29]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    ship_set_attack_runs(object, runs);
}

static void ship_init_cannon(GAME_OBJECT *object)
{
    uint32 kind, color;
    static const uint32 runs[10][2] = {
        {21, 7 },
        {18, 13},
        {7,  5 },
        {11, 6 },
        {13, 5 },
        {17, 9 },
        {20, 17},
        {27, 25},
        {34, 21},
        {4,  10},
    };
    FUNCTION_MARKER(0x800E1E44, "GAME.OVL");
    ship_init_attack_runs(object);
    kind = object->kind;
    weapons_configure_ship(object, &ship_loadouts[16]);
    color = kind == 3 ? 0x20C0FF : 0xFF8080;
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    engine_init_single(object, (ENGINE_PROFILE){{38, 41, 2750, 12500}, 0xFFFFFF, color, 750});
    object->lod_distances = lod_300k_600k;
    object->flags |= 0x08000000;
    ship_set_attack_runs(object, runs);
}

static void ship_init_siren(GAME_OBJECT *object)
{
    static const CARRIER_PROFILE profile = {
        3, 28, 10, {{21, 23, 15, 14}, {22, 20, 19, 18}, {12, 13, 17, 16}}
    };
    uint32 seed, period_seed;
    static const uint32 runs[10][2] = {
        {3,  8 },
        {21, 14},
        {13, 17},
        {18, 22},
        {5,  0 },
        {3,  8 },
        {21, 14},
        {13, 17},
        {18, 22},
        {5,  0 },
    };
    FUNCTION_MARKER(0x800E1FDC, "GAME.OVL");
    ship_init_attack_runs(object);
    object->lod_distances = lod_300k;
    weapons_configure_ship(object, &ship_loadouts[19]);
    object->update_weapons = (OBJECT_CALLBACK){weapons_update_automatic_fire, NULL, NULL};
    carrier_init_bay_geometry(object, &profile);
    object->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    object->on_death = (OBJECT_CALLBACK){NULL, object_finish_action, NULL};
    object->remove = (OBJECT_CALLBACK){object_begin_destruction, NULL, NULL};
    seed = random_streams.scene_seed;
    object->intelligence = 170;
    period_seed = (sint32)seed >> 1 ^ seed << 3;
    object->flags |= 0x00200000;
    random_streams.scene_seed = (sint32)period_seed >> 1 ^ period_seed << 3;
    light_attach_vertex(object, 1, 0xFF, period_seed & 15 | 32, random_streams.scene_seed & 31);
    ship_set_attack_runs(object, runs);
}

typedef struct SHIP_START
{
    const uint32 *model;
    void (*start)(GAME_OBJECT *object);
    uint32 (*start_with_result)(GAME_OBJECT *object);
} SHIP_START;

static const uint32 jumpgate = MODEL_JUMPGATE;
static const uint32 warpgate = MODEL_WARPGATE;
static const uint32 terminal_model = 0xFFFFFFFF;

static const SHIP_START ship_starts[] = {
    {&model_indices.ntornado, ship_init_ntornado,          NULL            },
    {&model_indices.nthunder, ship_init_nthunder,          NULL            },
    {&model_indices.nstorm,   ship_init_nstorm,            NULL            },
    {&model_indices.naval,    ship_init_naval,             NULL            },
    {&model_indices.nblizz,   ship_init_nblizz,            NULL            },
    {&model_indices.nspectra, ship_init_nspectra,          NULL            },
    {&model_indices.ntyphoon, ship_init_ntyphoon,          NULL            },
    {&model_indices.napc,     ship_init_napc,              NULL            },
    {&model_indices.ncargo,   ship_init_ncargo,            NULL            },
    {&model_indices.ncivi,    ship_init_ncivi,             NULL            },
    {&model_indices.ncomms,   ship_init_ncomms,            NULL            },
    {&model_indices.ncommand, ship_init_ncommand,          NULL            },
    {&model_indices.ncruiser, ship_init_ncruiser,          NULL            },
    {&model_indices.ndestroy, ship_init_ndestroy,          NULL            },
    {&model_indices.ndread,   ship_init_ndread,            NULL            },
    {&model_indices.nfrigate, ship_init_nfrigate,          NULL            },
    {&model_indices.nmedi,    ship_init_nmedi,             NULL            },
    {&model_indices.ntitan,   ship_init_ntitan,            NULL            },
    {&model_indices.ntitans,  ship_init_ntitans,           NULL            },
    {&model_indices.ncarrier, ship_init_ncarrier,          NULL            },
    {&model_indices.ncannon,  ship_init_cannon,            NULL            },
    {&model_indices.narms,    ship_init_narms,             NULL            },
    {&model_indices.narmss,   ship_init_narmss,            NULL            },
    {&model_indices.nbattlee, ship_init_nbattlee,          NULL            },
    {&model_indices.nbattleh, ship_init_nbattleh,          NULL            },
    {&model_indices.nstation, ship_init_nstation,          NULL            },
    {&model_indices.nport,    ship_init_nport,             NULL            },
    {&model_indices.nstarprt, ship_init_nstarprt,          NULL            },
    {&model_indices.nmining,  ship_init_nmining,           NULL            },
    {&model_indices.ntanker,  ship_init_ntanker,           NULL            },
    {&model_indices.lvampire, ship_init_vampire,           NULL            },
    {&model_indices.langel,   ship_init_angel,             NULL            },
    {&model_indices.lchimera, ship_init_chimera,           NULL            },
    {&model_indices.lhydra,   ship_init_hydra,             NULL            },
    {&model_indices.ldemon,   ship_init_demon,             NULL            },
    {&model_indices.leclipse, ship_init_eclipse,           NULL            },
    {&model_indices.lapc,     ship_init_lapc,              NULL            },
    {&model_indices.lcargo,   ship_init_lcargo,            NULL            },
    {&model_indices.lcivi,    ship_init_civi,              NULL            },
    {&model_indices.lcommand, ship_init_command,           NULL            },
    {&model_indices.lcomms,   ship_init_lcomms,            NULL            },
    {&model_indices.lcruiser, ship_init_cruiser,           NULL            },
    {&model_indices.ldestroy, ship_init_destroy,           NULL            },
    {&model_indices.ldread,   ship_init_dread,             NULL            },
    {&model_indices.lfrigate, ship_init_frigate,           NULL            },
    {&model_indices.lmedi,    ship_init_lmedi,             NULL            },
    {&model_indices.lcannon,  ship_init_cannon,            NULL            },
    {&model_indices.ltanker,  ship_init_ltanker,           NULL            },
    {&model_indices.lbattle,  ship_init_lbattle,           NULL            },
    {&model_indices.lstation, ship_init_lstation,          NULL            },
    {&model_indices.lport,    ship_init_lport,             NULL            },
    {&model_indices.lstarprt, ship_init_starprt,           NULL            },
    {&model_indices.fvampire, ship_init_vampire,           NULL            },
    {&model_indices.fangel,   ship_init_angel,             NULL            },
    {&model_indices.fchimera, ship_init_chimera,           NULL            },
    {&model_indices.fhydra,   ship_init_hydra,             NULL            },
    {&model_indices.fdemon,   ship_init_demon,             NULL            },
    {&model_indices.feclipse, ship_init_eclipse,           NULL            },
    {&model_indices.fcivi,    ship_init_civi,              NULL            },
    {&model_indices.fcruiser, ship_init_cruiser,           NULL            },
    {&model_indices.ffrigate, ship_init_frigate,           NULL            },
    {&model_indices.fdestroy, ship_init_destroy,           NULL            },
    {&model_indices.fcommand, ship_init_command,           NULL            },
    {&model_indices.fdestroy, ship_init_destroy,           NULL            },
    {&model_indices.fdread,   ship_init_dread,             NULL            },
    {&model_indices.fstarprt, ship_init_starprt,           NULL            },
    {&model_indices.fcannon,  ship_init_cannon,            NULL            },
    {&model_indices.siren,    ship_init_siren,             NULL            },
    {&model_indices.eco,      NULL,                        ship_init_eco   },
    {&model_indices.bigast,   game_init_asteroid_fragment, NULL            },
    {&model_indices.lescape,  NULL,                        ship_init_escape},
    {&model_indices.nescape,  NULL,                        ship_init_escape},
    {&jumpgate,               object_init_jumpgate,        NULL            },
    {&warpgate,               game_begin_warpgate_mesh,    NULL            },
    {&model_indices.edronea,  ship_init_edronea,           NULL            },
    {&model_indices.edroneb,  ship_init_edroneb,           NULL            },
    {&model_indices.eldronea, ship_init_eldronea,          NULL            },
    {&terminal_model,         NULL,                        NULL            },
};

void ship_start(uint32 ship_id, GAME_OBJECT *object)
{
    sint32 model_idx;
    const SHIP_START *entry;
    FUNCTION_MARKER(0x80094058, "GAME.OVL");
    model_idx = (sint16)script_ships[ship_id].model;
    gameplay_scratch = 0;
    while (gameplay_scratch < sizeof(ship_starts) / sizeof(ship_starts[0]))
    {
        entry = &ship_starts[gameplay_scratch];
        if ((sint32)*entry->model == model_idx)
        {
            if (entry->start)
                entry->start(object);
            else if (entry->start_with_result)
                entry->start_with_result(object);
            else
                object_noop();
            return;
        }
        if (*entry->model == 0xFFFFFFFF)
            diagnostic_report(ship_id, 0x80075040, 0x80074F80);
        ++gameplay_scratch;
    }
}
