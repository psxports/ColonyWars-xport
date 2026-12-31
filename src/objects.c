#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static uint32 object_tick_removal(GAME_OBJECT *object);
static void planet_update_model(GAME_OBJECT *object);

const sint32 lod_300k[] = {300000, -1};
const sint32 lod_25k_50k_150k[] = {25000, 50000, 150000, -1};
const sint32 lod_250k_500k_1000k[] = {250000, 500000, 1000000, -1};

PLANET_SCENE planets;
uint32 planet_count;
const uint32 planet_gradients[17][3] = {
    {0x205080, 0x103040, 0x304070},
    {0x704010, 0x403520, 0x402005},
    {0x20A0C0, 0x207080, 0x104050},
    {0xEF4040, 0x40A540, 0x4040EF},
    {0x4040EF, 0x40A540, 0xEF4040},
    {0x506040, 0xFFA0A0, 0x506040},
    {0x404060, 0xFFFFFF, 0x404060},
    {0x004080, 0x40C8FF, 0x001020},
    {0x004080, 0x40C8FF, 0x004080},
    {0x804040, 0xFFFFFF, 0xFF8000},
    {0x2020BB, 0x040410, 0x3030AA},
    {0xAABB00, 0xBBAA00, 0x998800},
    {0x887720, 0x666666, 0x996600},
    {0x222222, 0xAAAAAA, 0x444444},
    {0x00BBAA, 0x002233, 0x008899},
    {0x44BB44, 0x112211, 0x448844},
    {0x3333AA, 0xDD1144, 0x229999},
};

OBJECT_POOL object_pool;
FORMATION_POOL formations;
TARGET_GEOMETRY target_geometry;

uint32 object_invoke(OBJECT_CALLBACK callback, GAME_OBJECT *object)
{
    if (callback.run)
        callback.run(object);
    else if (callback.with_result)
        return callback.with_result(object);
    else if (callback.without_object)
        callback.without_object();
    else
        abort();
    return 0;
}

GAME_OBJECT *object_lookup(uint32 category)
{
    FUNCTION_MARKER(0x80024590, "SLUS_005.43");
    if (category >= OBJECT_CATEGORY_COUNT)
        return NULL;
    if (category)
        return object_pool.categories[category].head;
    return object_pool.active_head;
}

uint32 object_init_pool(void)
{
    GAME_OBJECT *prev = NULL;
    uint32 slot_idx;
    FUNCTION_MARKER(0x80024734, "SLUS_005.43");
    object_pool.allocated = 0;
    object_pool.pending_count = 0;
    for (slot_idx = 0; slot_idx < OBJECT_CAPACITY - 1; ++slot_idx)
    {
        GAME_OBJECT *slot = &object_pool.slots[slot_idx];
        slot->kind = 0;
        slot->prev = prev;
        prev = slot;
        slot->category_prev = NULL;
        slot->category_next = NULL;
        slot->next = &object_pool.slots[slot_idx + 1];
    }
    object_pool.free_head = &object_pool.slots[0];
    object_pool.slots[slot_idx].prev = prev;
    object_pool.slots[slot_idx].next = 0;
    object_pool.active_head = NULL;
    object_pool.active_tail = NULL;
    memset(object_pool.categories, 0, sizeof(object_pool.categories));
    return 0;
}

GAME_OBJECT *object_list_prepend(GAME_OBJECT *object, uint32 category)
{
    GAME_OBJECT *head;
    FUNCTION_MARKER(0x800245C0, "SLUS_005.43");
    if (category >= OBJECT_CATEGORY_COUNT)
        abort();
    head = object_pool.categories[category].head;
    object->category_prev = NULL;
    if (head)
        head->category_prev = object;
    object->category_next = head;
    object_pool.categories[category].head = object;
    return head;
}

uint32 object_list_remove(GAME_OBJECT *object, uint32 category)
{
    GAME_OBJECT *prev;
    GAME_OBJECT *next;
    FUNCTION_MARKER(0x80024634, "SLUS_005.43");
    if (category >= OBJECT_CATEGORY_COUNT)
        abort();
    prev = object->category_prev;
    next = object->category_next;
    if (prev)
        prev->category_next = next;
    else
    {
        object_pool.categories[category].head = next;
        if (next)
            next->category_prev = NULL;
    }
    if (next)
        next->category_prev = prev;
    else
    {
        object_pool.categories[category].tail = prev;
        if (prev)
            prev->category_next = NULL;
    }
    object->category_prev = NULL;
    object->category_next = NULL;
    return category << 3;
}

static GAME_OBJECT *object_prepend_free(GAME_OBJECT *object)
{
    GAME_OBJECT *head;
    GAME_OBJECT *prev_head;
    FUNCTION_MARKER(0x800246A0, "SLUS_005.43");
    head = object_pool.free_head;
    if (head)
    {
        object->prev = head->prev;
        head->prev = object;
    }
    prev_head = object_pool.free_head;
    object_pool.free_head = object;
    object->next = prev_head;
    return prev_head;
}

static GAME_OBJECT *object_unlink_active(GAME_OBJECT *object)
{
    GAME_OBJECT *prev;
    GAME_OBJECT *next;
    FUNCTION_MARKER(0x800246DC, "SLUS_005.43");
    prev = object->prev;
    next = object->next;
    if (prev)
        prev->next = next;
    else
    {
        object_pool.active_head = next;
        if (next)
            next->prev = NULL;
    }
    if (next)
        next->prev = prev;
    else
    {
        object_pool.active_tail = prev;
        if (prev)
            prev->next = NULL;
    }
    return next;
}

static GAME_OBJECT *object_allocate(uint32 category)
{
    GAME_OBJECT *object;
    GAME_OBJECT *next;
    GAME_OBJECT *tail;
    FUNCTION_MARKER(0x800247F8, "SLUS_005.43");
    ++object_pool.allocated;
    category &= 255;
    if (category >= OBJECT_CATEGORY_COUNT)
    {
        diagnostic_report(category, 0x80011C14, (intptr)0x80011C1C);
        abort();
    }
    object = object_pool.free_head;
    if (!object)
    {
        diagnostic_report(1200, 0x80011C20, (intptr)0x80011C1C);
        abort();
    }
    next = object->next;
    object_pool.free_head = next;
    if (next)
        next->prev = NULL;
    tail = object_pool.active_tail;
    object->next = NULL;
    object->prev = tail;
    if (tail)
        tail->next = object;
    else
        object_pool.active_head = object;
    object_pool.active_tail = object;
    object->category = (uint8)category;
    if (category)
        object_list_prepend(object, category);
    else
    {
        object->category_next = NULL;
        object->category_prev = NULL;
    }
    return object;
}

uint32 object_flush_removed(void)
{
    uint32 pending_idx;
    GAME_OBJECT *object;
    uint32 category;
    FUNCTION_MARKER(0x80024944, "SLUS_005.43");
    pending_idx = 0;
    if (object_pool.pending_count)
    {
        do
        {
            object = object_pool.pending[pending_idx & 0xFFFF];
            object->kind = 0;
            object->model_idx = 0xFFFFFFFF;
            object_unlink_active(object);
            object_prepend_free(object);
            category = object->category;
            if (category)
                object_list_remove(object, category);
            ++pending_idx;
            object_pool.allocated -= 1;
        } while ((pending_idx & 0xFFFF) < object_pool.pending_count);
    }
    object_pool.pending_count = 0;
    return pending_idx & 0xFFFF;
}

uint32 object_remove_all(void)
{
    GAME_OBJECT *object;
    FUNCTION_MARKER(0x80024A08, "SLUS_005.43");
    object = object_pool.active_head;
    while (object)
    {
        object_invoke(object->remove, object);
        object = object->next;
    }
    return object_flush_removed();
}

void object_noop(void)
{
    FUNCTION_MARKER(0x8002493C, "SLUS_005.43");
    /* Original body is JR RA followed by NOP */
}

GAME_OBJECT *front_create_model_object(sint32 model_idx, uint32 x, uint32 y, uint32 z, uint32 type)
{
    MODEL_RECORD *model;
    GAME_OBJECT *object;
    uint32 imported;
    FRONT_MODEL_BOUNDS *bounds;
    sint32 shift;
    uint32 far_depth;
    uint32 generation;
    FUNCTION_MARKER(0x8008F8D4, "FRONT.OVL");
    object = object_allocate(type - 1 < 9 ? type & 255 : 0);
    XASSERT((uint32)model_idx < MODEL_CAPACITY);
    model = &model_table.recs[(uint32)model_idx];
    object->kind = type;
    object->render.depth_mode = 0;
    object->model_idx = model_idx;
    object->mesh = &model->mesh;
    imported = model->imported;
    object->flags = 32;
    object->motion.prev_angles[OBJECT_YAW] = 0xFFFFFFFF;
    object->motion.prev_angles[OBJECT_PITCH] = 0xFFFFFFFF;
    object->motion.prev_angles[OBJECT_ROLL] = 0xFFFFFFFF;
    object->motion.prev_pos.vx = x;
    object->motion.coords[0] = x;
    object->motion.prev_pos.vy = y;
    object->motion.coords[1] = y;
    object->motion.prev_pos.vz = z;
    object->motion.coords[2] = z;
    object->motion.angles[OBJECT_YAW] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.angles[OBJECT_ROLL] = 0;
    object->lod_distances = NULL;
    object->imported = imported;
    object->draw = model_idx < 2 ? (OBJECT_CALLBACK){NULL, NULL, object_noop} : (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    object->render.color = 0x808080;
    bounds = &front_preview.bounds[0];
    object->draw_prims = (OBJECT_CALLBACK){object_draw_prims, NULL, NULL};
    object->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->on_hit = NULL;
    object->completion = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->maneuver = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->on_death = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->remove = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->col_mode = 0;
    object->next_part = NULL;
    object->src.object = NULL;
    object->incoming.object = NULL;
    object->prev_contact.object = NULL;
    object->render.flags = 10;
    shift = bounds->scale_shift;
    far_depth = video_view.far_depth;
    object->update_ticks = 1;
    object->update_interval = 1;
    generation = object_pool.next_generation;
    object->motion.turn[0] = 0;
    object->motion.turn[1] = 0;
    object->motion.turn[2] = 0;
    object->lod_distances = NULL;
    object->identifier = 0;
    object->draw_distance = far_depth;
    object->render.scale_shift = shift;
    object->generation = (uint16)generation;
    object_pool.next_generation = (uint16)(generation + 1);
    return object;
}

GAME_OBJECT *object_create(uint32 model_idx, uint32 x, uint32 y, uint32 z, uint32 kind)
{
    const MODEL_GEOMETRY *mesh;
    GAME_OBJECT *object;
    uint32 spawn_frame, far_depth, generation, axis;
    FUNCTION_MARKER(0x800ADD70, "GAME.OVL");
    object = object_allocate((kind - 1 < 9 ? kind & 255 : 0));
    object->kind = kind;
    object->render.depth_mode = 0;
    object->model_idx = model_idx;
    spawn_frame = frame_number;
    if (model_idx == MODEL_JUMPGATE || model_idx == MODEL_WARPGATE)
        mesh = NULL;
    else
    {
        if (model_idx >= MODEL_CAPACITY)
            abort();
        mesh = &model_table.recs[model_idx].mesh;
    }
    object->motion.prev_pos.vx = x;
    object->motion.coords[0] = x;
    object->motion.prev_pos.vy = y;
    object->motion.coords[1] = y;
    object->motion.prev_pos.vz = z;
    object->motion.coords[2] = z;
    object->motion.angles[OBJECT_YAW] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.angles[OBJECT_ROLL] = 0;
    object->motion.prev_angles[OBJECT_YAW] = 0xFFFFFFFF;
    object->motion.prev_angles[OBJECT_PITCH] = 0xFFFFFFFF;
    object->motion.prev_angles[OBJECT_ROLL] = 0xFFFFFFFF;
    object->motion.acceleration.vx = 0;
    object->motion.vel.x = 0;
    object->motion.acceleration.vy = 0;
    object->motion.vel.y = 0;
    object->motion.acceleration.vz = 0;
    object->motion.vel.z = 0;
    object->motion.spin = 0;
    object->spawn_frame = spawn_frame;
    object->mesh = mesh;
    if ((sint32)model_idx > 0)
    {
        object->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
        object->draw_prims = (OBJECT_CALLBACK){object_draw_prims, NULL, NULL};
    }
    else
    {
        object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
        object->draw_prims = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    }
    object->formation_mode = 0;
    far_depth = video_view.far_depth;
    object->render.color = 0x808080;
    object->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->update_weapons = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->on_hit = NULL;
    object->completion = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->maneuver = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->on_death = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->remove = (OBJECT_CALLBACK){NULL, object_mark_for_removal, NULL};
    object->render.flags = 10;
    object->systems.reservation = 0;
    object->flags = 0;
    object->imported = 0;
    object->tracking.reservation = 0;
    object->col_mode = 0;
    object->next_part = NULL;
    object->src.object = NULL;
    object->target.object = NULL;
    object->hit_src.object = NULL;
    object->incoming.object = NULL;
    object->prev_contact.object = NULL;
    object->render.scale_shift = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        object->motion.turn[axis] = 0;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        object->motion.fraction[axis] = 0;
    }
    object->damage_src = DAMAGE_NONE;
    object->lod_distances = NULL;
    object->draw_distance = far_depth;
    object->docking_bay = NULL;
    object->update_ticks = 1;
    object->update_interval = 1;
    object->detail_level = 0;
    generation = object_pool.next_generation;
    object->col_mode = 1;
    object->identifier = 0;
    object->task_list = 0;
    object->nearby.reservation = 0;
    object->normalization_ticks = 0;
    object->lights = NULL;
    object->generation = (uint16)generation;
    object_pool.next_generation = (uint16)(generation + 1);
    return object;
}

uint32 object_mark_for_removal(GAME_OBJECT *object)
{
    uint32 count, pending_idx;
    FUNCTION_MARKER(0x800ADFC0, "GAME.OVL");
    object->generation = 0;
    if (object->kind != 0)
    {
        object->action_timer = 1;
        object->kind = 0;
        object->update = (OBJECT_CALLBACK){NULL, object_tick_removal, NULL};
        return 0x800ADF8C;
    }
    count = object_pool.pending_count;
    for (pending_idx = 0; pending_idx < count; ++pending_idx)
    {
        if (object_pool.pending[pending_idx] == object)
            return pending_idx << 2;
    }
    if (count >= OBJECT_CAPACITY)
    {
        diagnostic_report(1200, (intptr)0x80075E8C, (intptr)0x80075EA4);
        abort();
    }
    object_pool.pending_count = count + 1;
    object_pool.pending[count] = object;
    return count << 2;
}

static uint32 object_tick_removal(GAME_OBJECT *object)
{
    uint32 remaining;
    FUNCTION_MARKER(0x800ADF8C, "GAME.OVL");
    remaining = object->action_timer - 1;
    object->action_timer = remaining;
    if ((sint32)remaining <= 0)
        return object_mark_for_removal(object);
    return remaining;
}

static sint32 planet_divide(sint32 numerator, sint32 denominator)
{
    if (denominator == 0)
        trap(7);
    if (denominator == -1 && numerator == (sint32)0x80000000)
        trap(0x5D);
    return numerator / denominator;
}

void cfg_create_planet(const char *const *arguments, uint32 command_idx)
{
    char name[64];
    SCENE_PLANET *planet;
    uint32 count, sun = 0, sun_radius, coord, angle, axis, model_idx, name_len;
    sint32 x, y, z, divisor, size;
    FUNCTION_MARKER(0x80095428, "GAME.OVL");
    count = planet_count;
    if ((sint32)count >= PLANET_CAPACITY)
        diagnostic_report(count, 0x80075174, 0x80074F80);
    const char *argument = arguments[command_idx + 1];
    if (!*argument || strlen(argument) >= sizeof(name))
        return;
    strcpy(name, argument);
    if (strcmp(name, "SUNA") == 0)
        sun = 1;
    else if (strcmp(name, "SUNB") == 0)
        sun = 2;
    else if (strcmp(name, "SUNC") == 0)
        sun = 3;
    if (sun != 0)
    {
        SCENE_SUN *scene_sun;
        if ((uint16)scene_sun_count >= SCENE_SUN_CAPACITY)
            return;
        scene_sun = &scene_suns[scene_sun_count];
        scene_sun->mode = (sint16)sun;
        scene_sun->radius = (sint16)((uint32)string_to_integer(arguments[command_idx + 8]));
        scene_sun->pos.vx = ((uint32)string_to_integer(arguments[command_idx + 2]));
        scene_sun->pos.vy = ((uint32)string_to_integer(arguments[command_idx + 3]));
        scene_sun->pos.vz = ((uint32)string_to_integer(arguments[command_idx + 4]));
        x = string_to_integer(arguments[command_idx + 2]) >> 8;
        y = string_to_integer(arguments[command_idx + 3]) >> 8;
        z = string_to_integer(arguments[command_idx + 4]) >> 8;
        divisor = vector_len_approx(x, y, z);
        if (divisor == 0)
            divisor = 1;
        size = planet_divide((sint32)(120u << ((uint32)(sint32)scene_sun->radius & 31)), divisor);
        if (size < 8)
            size = 8;
        if (size >= 32001)
            size = 32000;
        if (size >= 151)
            size = 151;
        else if (size >= 121)
            size = 121;
        else if (size >= 81)
            size = 80;
        scene_sun->radius = (sint16)size;
        if (size >= 80)
        {
            sun = scene_sun->mode;
            sun_radius = scene_sun->radius;
            sky_mesh.sun_type = sun;
            sky_mesh.sun_size = sun_radius;
            sky_mesh.sun_pos.vx = x;
            sky_mesh.sun_pos.vy = y;
            sky_mesh.sun_pos.vz = z;
        }
        scene_sun->dir.vx = (sint16)planet_divide((sint32)((uint32)x << 12), divisor);
        scene_sun->dir.vy = (sint16)planet_divide((sint32)((uint32)y << 12), divisor);
        scene_sun->dir.vz = (sint16)planet_divide((sint32)((uint32)z << 12), divisor);
        if (((uint32)scene_sun->pos.vx) == 0 && (uint32)scene_sun->pos.vy == 0 && (uint32)scene_sun->pos.vz == 0)
        {
            scene_sun->pos.vx = 0xFFFFF001;
            scene_sun->dir.vx = (sint16)0xFFFFF001;
        }
        ++scene_sun_count;
        return;
    }
    if (count >= PLANET_CAPACITY)
        return;
    if (strcmp(name, "MARS") == 0)
        planets.mars = planet_count;
    if (strcmp(name, "ROCK") == 0)
        planets.rock = planet_count;
    if (strcmp(name, "IRIS") == 0)
        planets.iris = planet_count;
    if (cfg_find_model(argument) == 0)
    {
        if (strlen(name) > sizeof(name) - sizeof(".BND"))
            return;
        strcat(name, ".BND");
        game_load_bound_bundle(name);
    }
    model_idx = cfg_find_model(argument);
    planet = &planets.entries[planet_count];
    planet->model = model_idx;
    for (axis = 0; axis < 3; ++axis)
    {
        coord = string_to_integer(arguments[command_idx + 2 + axis]);
        planet->pos.coords[axis] = coord;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        angle = string_to_integer(arguments[command_idx + 5 + axis]);
        planet->angles[axis] = (sint16)(angle << 3);
    }
    planet->scale = (sint16)string_to_integer(arguments[command_idx + 8]);
    planet->yaw_step = (sint16)string_to_integer(arguments[command_idx + 9]);
    planet->gradient = (sint16)string_to_integer(arguments[command_idx + 10]);
    if (planet->gradient < 0)
        planet->gradient = 0;
    name_len = (uint32)strlen(name);
    gameplay_scratch = name_len;
    /* use the first-load character rule for cached short names */
    if (name[(sint32)name_len - (name_len < 5 ? 1 : 5)] == 'M')
    {
        planet->fixed_model = 0;
    }
    else
    {
        planet->fixed_model = 1;
    }
    ++planet_count;
}

void planet_init_objects(void)
{
    GAME_OBJECT *object;
    uint32 planet_idx = 0, initial_yaw, spin_step, gradient_id, planet_model, gradient_idx;
    FUNCTION_MARKER(0x800A337C, "GAME.OVL");
    if ((sint32)planet_count <= 0)
        return;
    do
    {
        SCENE_PLANET *planet = &planets.entries[planet_idx];
        object = object_create(planet->model, planet->pos.x, planet->pos.y, planet->pos.z, 0);
        planet->object = object;
        object->draw = (OBJECT_CALLBACK){sky_draw_planet_gradient, NULL, NULL};
        object->render.flags = 10;
        object->kind = 12345;
        object->render.depth_mode = 0x1140;
        object->render.color = 0x808080;
        object->action.planet.yaw_step = 4;
        object->col_mode = 4;
        object->lod_distances = NULL;
        object->flags = 0;
        object->update = (OBJECT_CALLBACK){planet_update_model, NULL, NULL};
        initial_yaw = planet->angles[0];
        object->motion.angles[OBJECT_PITCH] = 0;
        object->motion.angles[OBJECT_ROLL] = 0;
        object->motion.angles[OBJECT_YAW] = initial_yaw;
        object->render.scale_shift = planet->scale;
        spin_step = planet->yaw_step;
        object->action.planet.accumulated = 0;
        object->action.planet.yaw_step = spin_step;
        gradient_id = planet->gradient;
        object->action.planet.gradient = gradient_id;
        if (gradient_id != 0)
        {
            if ((sint32)gradient_id >= 17)
                object->action.planet.gradient = 16;
            gradient_idx = object->action.planet.gradient - 1;
            object->action.planet.strips = sky_create_gradient(planet_gradients[gradient_idx][0], planet_gradients[gradient_idx][1], planet_gradients[gradient_idx][2]);
        }
        planet_model = planet->model;
        ++planet_idx;
        object->action.planet.model = planet_model;
        object->action.planet.fixed_model = planet->fixed_model;
        object->action_timer = 1;
    } while ((sint32)planet_idx < (sint32)planet_count);
}

static void planet_update_model(GAME_OBJECT *object)
{
    const MODEL_GEOMETRY *mesh;
    GAME_OBJECT *player;
    uint32 accumulated, yaw, ticks, yaw_fraction, model_idx;
    uint32 distance;
    FUNCTION_MARKER(0x800A358C, "GAME.OVL");
    accumulated = object->action.planet.accumulated;
    accumulated += object->action.planet.yaw_step;
    yaw = object->motion.angles[OBJECT_YAW];
    object->action.planet.accumulated = accumulated;
    yaw += (uint32)((sint32)accumulated >> 8);
    object->motion.angles[OBJECT_YAW] = yaw;
    ticks = object->action_timer;
    yaw_fraction = (uint8)object->action.planet.accumulated;
    --ticks;
    object->action_timer = ticks;
    object->action.planet.accumulated = yaw_fraction;
    if ((sint32)ticks > 0)
        return;
    player = object_pool.player;
    model_idx = object->action.planet.model;
    distance = vector_len_approx((sint32)(player->motion.coords[0] - object->motion.coords[0]), (sint32)(player->motion.coords[1] - object->motion.coords[1]), (sint32)(player->motion.coords[2] - object->motion.coords[2]));
    distance <<= object->render.scale_shift & 31;
    if (object->action.planet.fixed_model == 0 && distance > 0x8CE20000)
        ++model_idx;
    if (model_idx >= MODEL_CAPACITY)
        abort();
    object->model_idx = model_idx;
    mesh = &model_table.recs[model_idx].mesh;
    object->action_timer = 5400;
    object->mesh = mesh;
}

enum
{
    LINKED_PART_CAPACITY = 32
};

typedef struct LINKED_PART
{
    GAME_OBJECT *prev, *part;
    VECTOR prev_anchor, part_anchor;
    uint8 active;
} LINKED_PART;

static LINKED_PART linked_parts[LINKED_PART_CAPACITY];

static void tanker_anchor(VECTOR *anchor, const GAME_OBJECT *object, uint32 start, uint32 scale)
{
    const MODEL_GEOMETRY *mesh;
    const SVECTOR *vertices;
    uint32 i;
    sint32 x = 0, y = 0, z = 0;

    XASSERT(object->model_idx < MODEL_CAPACITY);
    mesh = &model_table.recs[object->model_idx].mesh;
    XASSERT(mesh->vertices && start + 4 <= mesh->vertex_count);
    vertices = mesh->vertices + start;
    for (i = 0; i < 4; ++i)
    {
        x += vertices[i].vx;
        y += vertices[i].vy;
        z += vertices[i].vz;
    }
    x >>= 2;
    y >>= 2;
    z >>= 2;
    if ((sint32)scale > 0)
    {
        scale &= 31;
        anchor->vx = (uint32)x << scale;
        anchor->vy = (uint32)y << scale;
        anchor->vz = (uint32)z << scale;
    }
    else
    {
        scale = (0 - scale) & 31;
        anchor->vx = x >> scale;
        anchor->vy = y >> scale;
        anchor->vz = z >> scale;
    }
}

void tanker_reset_links(void)
{
    sint32 slot;
    FUNCTION_MARKER(0x800DE6E4, "GAME.OVL");
    for (slot = LINKED_PART_CAPACITY - 1; slot >= 0; --slot)
    {
        linked_parts[slot].active = 0;
    }
}

static void tanker_release_links(GAME_OBJECT *object)
{
    uint32 slot;
    FUNCTION_MARKER(0x800DE70C, "GAME.OVL");
    for (slot = 0; slot < LINKED_PART_CAPACITY; ++slot)
    {
        LINKED_PART *link = &linked_parts[slot];
        if (link->prev == object || link->part == object)
            link->active = 0;
    }
}

static void tanker_attach_part(GAME_OBJECT *prev, GAME_OBJECT *part, uint32 part_idx)
{
    uint32 slot, scale;
    LINKED_PART *link;
    FUNCTION_MARKER(0x800DE774, "GAME.OVL");
    for (slot = 0; slot < LINKED_PART_CAPACITY; ++slot)
    {
        if (!linked_parts[slot].active)
            break;
    }
    if (slot == LINKED_PART_CAPACITY)
    {
#ifndef NDEBUG
        printf("%s", "No free pod effects\n");
#endif
        return;
    }
    link = &linked_parts[slot];
    link->active = 1;
    scale = prev->render.scale_shift;
    tanker_anchor(&link->prev_anchor, prev, part_idx == 0 ? 120 : 12, scale);
    // both anchors of the second joint use the first pod mesh
    tanker_anchor(&link->part_anchor, part_idx == 0 ? part : prev, 8, scale);
    link->prev = prev;
    link->part = part;
}

static void tanker_update_constraint(LINKED_PART *link, uint32 amplitude)
{
    GAME_OBJECT *part = link->part;
    GAME_OBJECT *prev_part = link->prev;
    GAME_OBJECT *player;
    VECTOR points[4], offset, local_dir;
    SVECTOR angles;
    MATRIX correction_rot;
    OBJECT_MOTION *camera;
    uint32 camera_x, camera_y, camera_z, camera_delta, axis_vel, abs_depth, vel_adjust, rest_len, product, delta[3], n[3], numerator, correction, axis, yaw;
    sint32 visible, len, stretched;
    FUNCTION_MARKER(0x800DECE8, "GAME.OVL");
    camera = camera_state.active;
    camera_delta = part->motion.coords[0];
    camera_x = camera->coords[0];
    camera_delta -= camera_x;
    if ((sint32)camera_delta < 0)
        camera_delta = 0 - camera_delta;
    visible = 1;
    if ((sint32)camera_delta > 328000)
        goto invisible;
    camera_delta = part->motion.coords[1];
    camera_y = camera->coords[1];
    camera_delta -= camera_y;
    if ((sint32)camera_delta < 0)
        camera_delta = 0 - camera_delta;
    if ((sint32)camera_delta > 328000)
        goto invisible;
    camera_delta = part->motion.coords[2];
    camera_z = camera->coords[2];
    camera_delta -= camera_z;
    if ((sint32)camera_delta < 0)
        camera_delta = 0 - camera_delta;
    if ((sint32)camera_delta > 328000)
        goto invisible;
    camera_delta = prev_part->motion.coords[0] - camera_x;
    if ((sint32)camera_delta < 0)
        camera_delta = 0 - camera_delta;
    if ((sint32)camera_delta > 328000)
        goto invisible;
    camera_delta = prev_part->motion.coords[1] - camera_y;
    if ((sint32)camera_delta < 0)
        camera_delta = 0 - camera_delta;
    if ((sint32)camera_delta > 328000)
        goto invisible;
    camera_delta = prev_part->motion.coords[2] - camera_z;
    if ((sint32)camera_delta < 0)
        camera_delta = 0 - camera_delta;
    if ((sint32)camera_delta <= 328000)
        goto world_points;
invisible:
    visible = 0;
world_points:
    offset = link->part_anchor;
    player = object_pool.player ? object_pool.player : NULL;
    if (part == player)
        matrix_apply_transposed(&part->rot, &offset, &offset);
    else
        ApplyMatrixLV(&part->rot, &offset, &offset);
    points[0].vx = part->motion.coords[0] + offset.vx;
    points[0].vy = part->motion.coords[1] + offset.vy;
    points[0].vz = part->motion.coords[2] + offset.vz;
    offset = link->prev_anchor;
    player = object_pool.player ? object_pool.player : NULL;
    if (prev_part == player)
        matrix_apply_transposed(&prev_part->rot, &offset, &offset);
    else
        ApplyMatrixLV(&prev_part->rot, &offset, &offset);
    points[3].vx = prev_part->motion.coords[0] + offset.vx;
    points[3].vy = prev_part->motion.coords[1] + offset.vy;
    points[3].vz = prev_part->motion.coords[2] + offset.vz;

    rest_len = (amplitude << (part->render.scale_shift & 31)) + (amplitude << (prev_part->render.scale_shift & 31));
    rest_len = (sint32)(rest_len + (rest_len >> 31)) >> 1;
    if (visible)
    {
        delta[0] = points[3].vx - (uint32)points[0].vx;
        delta[1] = points[3].vy - (uint32)points[0].vy;
        delta[2] = points[3].vz - (uint32)points[0].vz;
        if (!hd_active())
        {
            product = amplitude * rsin((sint32)(frame_number << 6));
            points[1].vx = (uint32)points[0].vx + (uint32)((sint32)(delta[0] * 20) >> 6) + (uint32)((sint32)product >> 14);
            product = amplitude * rcos((sint32)(frame_number << 7));
            points[1].vy = (uint32)points[0].vy + (uint32)((sint32)(delta[1] * 20) >> 6) - (uint32)((sint32)product >> 14);
            product = amplitude * rsin((sint32)((0 - frame_number) << 8));
            points[1].vz = (uint32)points[0].vz + (uint32)((sint32)(delta[2] * 20) >> 6) + (uint32)((sint32)product >> 14);
            product = amplitude * rsin((sint32)(frame_number << 8));
            points[2].vx = (uint32)points[0].vx + (uint32)((sint32)(delta[0] * 40) >> 6) - (uint32)((sint32)product >> 14);
            product = amplitude * rcos((sint32)(frame_number << 7));
            points[2].vy = (uint32)points[0].vy + (uint32)((sint32)(delta[1] * 40) >> 6) + (uint32)((sint32)product >> 14);
            product = amplitude * rsin((sint32)((0 - frame_number) << 6));
            points[2].vz = (uint32)points[0].vz + (uint32)((sint32)(delta[2] * 40) >> 6) - (uint32)((sint32)product >> 14);
        }
        beam_draw_tractor(points, (sint32)amplitude, part, prev_part);
    }
    delta[0] = points[3].vx - (uint32)points[0].vx;
    delta[1] = points[3].vy - (uint32)points[0].vy;
    delta[2] = points[3].vz - (uint32)points[0].vz;
    len = vector_len_approx((sint32)delta[0], (sint32)delta[1], (sint32)delta[2]);
    if (len == 0)
        len = 1;
    for (axis = 0; axis < 3; ++axis)
    {
        numerator = delta[axis] << 12;
        if (len == -1 && numerator == 0x80000000)
            trap(0x5D);
        n[axis] = (sint32)numerator / len;
    }
    correction = (sint32)(len - rest_len) >> 1;
    stretched = (sint32)correction > 0;
    if (correction != 0)
    {
        if ((sint32)correction < 0)
            correction = 0 - correction;
        for (axis = 0; axis < 3; ++axis)
        {
            axis_vel = prev_part->motion.vel.coords[axis];
            vel_adjust = (sint32)(n[axis] * correction) >> 13;
            prev_part->motion.vel.coords[axis] = stretched ? axis_vel - vel_adjust : axis_vel + vel_adjust;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            axis_vel = part->motion.vel.coords[axis];
            vel_adjust = (sint32)(n[axis] * correction) >> 13;
            part->motion.vel.coords[axis] = stretched ? axis_vel + vel_adjust : axis_vel - vel_adjust;
        }
    }
    local_dir.vx = n[0];
    local_dir.vy = n[1];
    local_dir.vz = n[2];
    player = object_pool.player ? object_pool.player : NULL;
    if (part == player)
        ApplyMatrixLV(&part->rot, &local_dir, &local_dir);
    else
        matrix_apply_transposed(&part->rot, &local_dir, &local_dir);
    yaw = ratan2(local_dir.vx, local_dir.vz);
    abs_depth = local_dir.vz;
    if ((sint32)abs_depth < 0)
        abs_depth = 0 - abs_depth;
    angles.vx = (sint16)((sint32)((uint32)ratan2((sint32)(0 - (uint32)local_dir.vy), (sint32)abs_depth)) >> 1);
    angles.vy = (sint16)((sint32)yaw >> 1);
    angles.vz = 0;
    RotMatrixYXZ(&angles, &correction_rot);
    player = object_pool.player ? object_pool.player : NULL;
    if (part != player)
        MulMatrix0(&part->rot, &correction_rot, &part->rot);
    else
        MulMatrix0(&correction_rot, &part->rot, &part->rot);
    matrix_normalize(&part->rot, 1);
}

void tanker_update_links(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x800DF51C, "GAME.OVL");
    for (slot = 0; slot < LINKED_PART_CAPACITY; ++slot)
    {
        LINKED_PART *link = &linked_parts[slot];
        if (link->active)
            tanker_update_constraint(link, 2048);
    }
}

static void tanker_update_breakup(GAME_OBJECT *object)
{
    uint32 remaining, roll, roll_delta, turn_yaw, yaw_delta;
    FUNCTION_MARKER(0x800DF5D0, "GAME.OVL");
    remaining = object->action_timer - 1;
    object->action_timer = remaining;
    if ((sint32)remaining <= 0)
    {
        object_invoke(object->remove, object);
        return;
    }
    roll = object->motion.angles[OBJECT_ROLL];
    roll_delta = object->action.breakup.roll_step;
    turn_yaw = object->motion.angles[OBJECT_YAW];
    yaw_delta = object->action.breakup.yaw_step;
    object->motion.angles[OBJECT_ROLL] = roll + roll_delta;
    object->motion.angles[OBJECT_YAW] = turn_yaw + yaw_delta;
    game_update_object_movement(object);
}

static uint32 tanker_integrate_part_vel(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800DF638, "GAME.OVL");

    object->motion.vel.coords[0] += (uint32)object->motion.acceleration.vx * 12;

    object->motion.vel.coords[1] += (uint32)object->motion.acceleration.vy * 12;

    object->motion.vel.coords[2] += (uint32)object->motion.acceleration.vz * 12;

    object->motion.coords[0] += object->motion.vel.x >> 8;

    object->motion.coords[1] += object->motion.vel.y >> 8;

    object->motion.coords[2] += object->motion.vel.z >> 8;
    object->motion.vel.coords[0] -= object->motion.vel.x >> 7;
    object->motion.vel.coords[1] -= object->motion.vel.y >> 7;
    object->motion.vel.coords[2] -= object->motion.vel.z >> 7;
    return 0;
}

static void tanker_follow_prev_part(GAME_OBJECT *object)
{
    OBJECT_CALLBACK on_death;
    GAME_OBJECT *parent;
    FUNCTION_MARKER(0x800DF704, "GAME.OVL");
    parent = object->src.object;
    if (parent != NULL)
    {
        GAME_OBJECT *prev = parent;
        object->motion.speed = prev->motion.speed;
        if (prev->kind != 0)
        {
            tanker_integrate_part_vel(object);
            return;
        }
    }
    on_death = object->on_death;
    object->action_timer = 0;
    object_invoke(on_death, object);
}

static void tanker_begin_breakup(GAME_OBJECT *object)
{
    GAME_OBJECT *link;
    GAME_OBJECT *parent;
    uint32 spin_choice, sign, forward_z_product, x, y, vx, vy, vz;
    FUNCTION_MARKER(0x800DF768, "GAME.OVL");
    object->update = (OBJECT_CALLBACK){tanker_update_breakup, NULL, NULL};

    object->flags ^= 0x80;
    if ((sint32)object->hull > 0)
        object->action_timer = random_between(150, 600);
    else
        object->action_timer = 1;
    tanker_release_links(object);
    for (link = object->next_part; link; link = link->next_part)
    {
        link->src.object = NULL;
        tanker_release_links(link);
    }
    parent = object->task_target.object;
    object->motion.speed = parent->motion.speed != 0 ? (uint32)((sint32)parent->motion.speed >> 8) : 20;
    spin_choice = random_between(0, 1);
    sign = spin_choice != 0 ? 1 : 0xFFFFFFFF;
    object->action.breakup.roll_step = spin_choice != 0 ? (uint32)-3 : 3;
    object->action.breakup.x = (sint32)(sign * object->motion.speed * parent->rot.m[0][1]) >> 12;
    object->action.breakup.y = (sint32)(sign * object->motion.speed * parent->rot.m[1][1]) >> 12;
    object->action.breakup.z = (sint32)(sign * object->motion.speed * parent->rot.m[2][1]) >> 12;
    spin_choice = random_between(0, 1);
    sign = spin_choice != 0 ? 0xFFFFFFFF : 1;
    object->action.breakup.yaw_step = spin_choice != 0 ? 3 : (uint32)-3;
    object->action.breakup.x = (sint32)(object->action.breakup.x + ((sint32)(sign * object->motion.speed * parent->rot.m[0][0]) >> 12)) >> 1;
    object->action.breakup.y = (sint32)(object->action.breakup.y + ((sint32)(sign * object->motion.speed * parent->rot.m[1][0]) >> 12)) >> 1;
    object->action.breakup.z = (sint32)(object->action.breakup.z + ((sint32)(sign * object->motion.speed * parent->rot.m[2][0]) >> 12)) >> 1;

    object->motion.acceleration.vx = (sint32)(object->motion.speed * parent->rot.m[0][2]) >> 12;

    object->motion.acceleration.vy = (sint32)(object->motion.speed * parent->rot.m[1][2]) >> 12;

    y = object->action.breakup.y;
    forward_z_product = object->motion.speed * parent->rot.m[2][2];
    vx = object->motion.acceleration.vx;
    x = object->action.breakup.x;
    object->motion.angles[OBJECT_YAW] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.angles[OBJECT_ROLL] = 0;
    vy = object->motion.acceleration.vy;
    object->motion.acceleration.vx = (sint32)(vx + x) >> 1;
    object->motion.acceleration.vz = (sint32)forward_z_product >> 12;
    vz = object->motion.acceleration.vz;
    object->motion.acceleration.vy = (sint32)(vy + y) >> 1;
    object->motion.acceleration.vz = (sint32)(vz + object->action.breakup.z) >> 1;
}

static void tanker_remove_part(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800DFA38, "GAME.OVL");
    heap_free(object->attack_runs.reservation);
    game_emit_debris_expiration_effects(object);
    object_mark_for_removal(object);
}

static GAME_OBJECT *tanker_create_part(GAME_OBJECT *parent, GAME_OBJECT *prev, uint32 part_idx)
{
    OBJECT_HIT on_hit;
    GAME_OBJECT *part;
    uint32 shield;
    FUNCTION_MARKER(0x800DFA78, "GAME.OVL");
    part = object_create((uint32)(sint16)script_ships[parent->identifier].model + part_idx + 3, 0, 0, 0, 6);
    part->engage = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    part->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    on_hit = parent->on_hit;
    part->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    part->remove = (OBJECT_CALLBACK){tanker_remove_part, NULL, NULL};
    part->on_death = (OBJECT_CALLBACK){tanker_begin_breakup, NULL, NULL};
    part->update_weapons = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    part->update = (OBJECT_CALLBACK){tanker_follow_prev_part, NULL, NULL};
    part->on_hit = on_hit;
    matrix_copy_rot(&part->rot, &prev->rot);
    part->render.scale_shift = parent->render.scale_shift;
    part->name_slot = (sint16)(uint16)(uint32)((uint16)parent->name_slot);
    part->lod_distances = NULL;
    part->draw_distance = 2000000;
    part->render.flags = parent->render.flags;
    part->identifier = parent->identifier;
    part->col_mode = parent->col_mode;
    part->flags = parent->flags | 0x2480;
    part->hull = parent->hull;
    shield = parent->shield;
    part->damage_src = DAMAGE_SMALL_SHIP;
    part->shield = shield;
    tanker_attach_part(prev, part, part_idx);
    part->src.object = prev;
    prev->next_part = part;
    part->task_target.object = parent;
    part->action_timer = 1;
    if (part->kind == 3)
        ++mission_state.navy_count;
    else if (part->kind == 1)
        ++mission_state.league_count;
    return part;
}

void tanker_create_parts(GAME_OBJECT *parent)
{
    GAME_OBJECT *prev = parent, *part;
    uint32 part_idx;
    static const uint32 runs[10][2] = {
        {2, 3},
        {6, 7},
        {4, 5},
        {0, 1},
        {1, 4},
        {6, 3},
        {2, 3},
        {4, 5},
        {0, 1},
        {6, 7},
    };
    FUNCTION_MARKER(0x800DFC24, "GAME.OVL");
    for (part_idx = 0; part_idx < 2; ++part_idx)
    {
        part = tanker_create_part(parent, prev, part_idx);
        part->engines[0].reservation = 0;
        part->engines[1].reservation = 0;
        part->engines[2].reservation = 0;
        part->engines[3].reservation = 0;
        part->attack_runs.reservation = heap_alloc_back(324);
        part->attack_runs.valid_mask = 0;
        ship_set_attack_runs(part, runs);
        prev = part;
    }
}

static void tanker_pos_part(LINKED_PART *link, uint32 distance)
{
    GAME_OBJECT *prev = link->prev;
    GAME_OBJECT *part = link->part;
    VECTOR relative, rotated_anchor;
    uint32 anchor_z;
    MATRIX *matrix;
    FUNCTION_MARKER(0x800DFD64, "GAME.OVL");
    relative.vx = link->prev_anchor.vx;
    relative.vy = link->prev_anchor.vy;
    anchor_z = link->prev_anchor.vz;
    distance <<= prev->render.scale_shift & 31;
    relative.vz = anchor_z - distance;
    matrix = &prev->rot;
    ApplyMatrixLV(matrix, &relative, &relative);
    ApplyMatrixLV(matrix, &link->part_anchor, &rotated_anchor);
    part->motion.coords[0] = prev->motion.coords[0] + relative.vx - rotated_anchor.vx;
    part->motion.coords[1] = prev->motion.coords[1] + relative.vy - rotated_anchor.vy;
    part->motion.coords[2] = prev->motion.coords[2] + relative.vz - rotated_anchor.vz;
}

void tanker_pos_parts(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x800DFE40, "GAME.OVL");
    for (slot = 0; slot < LINKED_PART_CAPACITY; ++slot)
    {
        LINKED_PART *link = &linked_parts[slot];
        if (link->active)
            tanker_pos_part(link, 2048);
    }
}

static sint32 object_select_model(GAME_OBJECT *slot, sint32 distance)
{
    const sint32 *entries;
    uint32 lod_offset = 0;
    uint32 model_idx;
    FUNCTION_MARKER(0x8002D1F8, "SLUS_005.43");
    entries = slot->lod_distances;
    if (!entries)
        return 1;
    slot->detail_level = 0;
    if (*entries == -1)
        return 0;
    for (;;)
    {
        if (*entries >= distance)
        {
            model_idx = slot->model_idx + lod_offset;
            XASSERT(model_idx < MODEL_CAPACITY);
            slot->imported = model_table.recs[model_idx].imported;
            slot->mesh = &model_table.recs[model_idx].mesh;
            return 1;
        }
        ++entries;
        ++slot->detail_level;
        ++lod_offset;
        if (*entries == -1)
            return 0;
    }
}

uint32 object_draw_visible(GAME_OBJECT *object)
{
    GAME_OBJECT *slot;
    const MODEL_GEOMETRY *mesh;
    VECTOR relative, view_pos;
    MATRIX model_rot = {0}, scaled_rot = {0}, object_light = {0};
    uint32 rot_shift;
    uint32 render_flags;
    OBJECT_MOTION *camera;
    uint32 model_idx;
    uint32 imported;
    uint32 camera_coord, z_shift, component_mag, view_shift, radius_shift;
    uint32 rel_x;
    uint32 rel_y, trans_y;
    uint32 rel_z, cull_z, trans_z;
    uint32 abs_x, view_abs_x;
    uint32 abs_y, view_abs_y;
    uint32 abs_z;
    uint32 distance;
    uint32 cull_radius, mesh_radius;
    uint32 lighting_range;
    uint32 next_depth_shift;
    uint32 axis;
    sint32 scale;
    sint32 shrink_shift;
    FUNCTION_MARKER(0x8002D2BC, "SLUS_005.43");
    slot = object;
    slot->visible = 0;
    rot_shift = 0;
    if (slot->render.flags & 0x40)
        return 10;
    hd_capture_object(slot);
    render_flags = slot->render.flags;
    slot->render.camera_z = 0xFFFFD8F0;
    mesh_draw_state.depth_mode = slot->render.depth_mode;
    mesh_draw_state.prim_flags = render_flags & 4 ? 0x01000000 : 0;
    if (mesh_draw_state.next_semitransparency)
        mesh_draw_state.prim_flags |= 0x02000000;
    camera = camera_state.active;
    rel_x = slot->motion.coords[0];
    camera_coord = camera->coords[0];
    mesh_draw_state.cull_backfaces = slot->render.flags & 2;
    rel_x -= camera_coord;
    relative.vx = rel_x;
    rel_y = slot->motion.coords[1];
    camera_coord = camera->coords[1];
    abs_x = (sint32)rel_x < 0 ? 0 - rel_x : rel_x;
    mesh_draw_state.next_semitransparency = slot->render.flags >> 12 & 2;
    rel_y -= camera_coord;
    relative.vy = rel_y;
    rel_z = slot->motion.coords[2];
    abs_y = (sint32)rel_y < 0 ? 0 - rel_y : rel_y;
    rel_z -= camera->coords[2];
    abs_z = (sint32)rel_z < 0 ? 0 - rel_z : rel_z;
    relative.vz = rel_z;
    distance = (sint32)abs_x < (sint32)abs_y ? abs_y : abs_x;
    if ((sint32)distance < (sint32)abs_z)
        distance = abs_z;
    if (slot->flags & 0x20)
    {
        model_idx = slot->model_idx;
        XASSERT(model_idx < MODEL_CAPACITY);
        slot->imported = model_table.recs[model_idx].imported;
        slot->mesh = &model_table.recs[model_idx].mesh;
    }
    else if (slot->lod_distances)
    {
        if (!object_select_model(slot, (sint32)distance))
            return 11;
    }
    else
    {
        slot->imported = (slot->flags & 0x10) != 0;
        if ((sint32)slot->draw_distance < (sint32)distance)
            return 11;
    }
    if ((sint32)slot->render.scale_shift > 0)
    {
        relative.vx = (sint32)((uint32)relative.vx) >> (slot->render.scale_shift & 31);
        relative.vy = (sint32)((uint32)relative.vy) >> (slot->render.scale_shift & 31);
        rel_z = relative.vz;
        z_shift = slot->render.scale_shift;
        mesh_draw_state.depth_shift = (sint32)slot->render.scale_shift;
        relative.vz = (sint32)rel_z >> (z_shift & 31);
    }
    else
        mesh_draw_state.depth_shift = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        component_mag = (axis == 0 ? relative.vx : axis == 1 ? relative.vy : relative.vz);
        if ((sint32)component_mag < 0)
            component_mag = 0 - component_mag;
        if ((sint32)component_mag >= 0x4001)
            break;
    }
    if (axis != 3)
    {
        for (;;)
        {
            next_depth_shift = mesh_draw_state.depth_shift + 1;
            rel_x = relative.vx >> 1;
            relative.vx = rel_x;
            mesh_draw_state.depth_shift = next_depth_shift;
            rel_z = relative.vz;
            rot_shift += 1;
            rel_y = relative.vy;
            rel_z = (sint32)rel_z >> 1;
            relative.vz = rel_z;
            rel_y = (sint32)rel_y >> 1;
            relative.vy = rel_y;
            if ((sint32)((sint32)rel_x < 0 ? 0 - rel_x : rel_x) >= 0x4001)
                continue;
            if ((sint32)((sint32)rel_y < 0 ? 0 - rel_y : rel_y) >= 0x4001)
                continue;
            if ((sint32)((sint32)rel_z < 0 ? 0 - rel_z : rel_z) < 0x4001)
                break;
        }
    }
    ApplyMatrixLV(&camera_state.view, &relative, &view_pos);
    view_shift = mesh_draw_state.depth_shift;
    slot->render.camera_x = ((uint32)view_pos.vx) << (view_shift & 31);
    slot->render.camera_y = ((uint32)view_pos.vy) << (view_shift & 31);
    scale = slot->render.scale_shift;
    slot->render.camera_z = ((uint32)view_pos.vz) << (view_shift & 31);
    if (scale >= 0)
    {
        model_idx = slot->model_idx;
        XASSERT(model_idx < MODEL_CAPACITY);
        cull_radius = model_table.recs[model_idx].radius << ((uint32)scale & 31);
    }
    else
    {
        radius_shift = 0 - (uint32)scale;
        model_idx = slot->model_idx;
        rot_shift += radius_shift;
        XASSERT(model_idx < MODEL_CAPACITY);
        cull_radius = (sint32)model_table.recs[model_idx].radius >> (radius_shift & 31);
    }
    if (((sint32)slot->render.scale_shift) > 0)
    {
        cull_radius = (sint32)cull_radius >> 12;
        if (slot->render.flags == 10 && slot->action.expand_culling_radius)
            cull_radius = (cull_radius << 1) + ((sint32)cull_radius >> 1);
        view_abs_x = (sint32)slot->render.camera_x < 0 ? 0 - slot->render.camera_x : slot->render.camera_x;
        cull_z = slot->render.camera_z;
        view_abs_y = (sint32)slot->render.camera_y < 0 ? 0 - slot->render.camera_y : slot->render.camera_y;
        if ((sint32)cull_z < 0)
            cull_z = 0 - (uint32)((sint32)(0 - cull_z) >> 12);
        else
            cull_z = (sint32)cull_z >> 12;
        if ((sint32)cull_z < (sint32)(0 - cull_radius) || (sint32)(cull_radius * 8192 + cull_z * 7094) < (sint32)view_abs_x || (sint32)(cull_radius * 5793 + cull_z * 4096) < (sint32)view_abs_y)
            return 11;
    }
    else
    {
        if ((sint32)slot->render.camera_z < (sint32)(0 - cull_radius) || (sint32)(cull_radius * 8192 + slot->render.camera_z * 7094) < (sint32)(((sint32)slot->render.camera_x < 0 ? 0 - slot->render.camera_x : slot->render.camera_x) << 12) || (sint32)(cull_radius * 5793 + slot->render.camera_z * 4096) < (sint32)(((sint32)slot->render.camera_y < 0 ? 0 - slot->render.camera_y : slot->render.camera_y) << 12))
            return 11;
    }
    if (slot->render.flags & 8)
    {
        matrix_copy_rot(&model_rot, &slot->rot);
        matrix_shift(&model_rot, &scaled_rot, rot_shift);
        MulMatrix0(&camera_state.view, &scaled_rot, &geometry_workspace.object_matrix);
        MulMatrix0(&lighting.dir_matrix, &slot->rot, &object_light);
        SetRotMatrix(&geometry_workspace.object_matrix);
        SetLightMatrix(&object_light);
    }
    else
    {
        SetRotMatrix(&camera_state.render);
        SetLightMatrix(&lighting.matrix);
    }
    trans_y = view_pos.vy;
    trans_z = view_pos.vz;
    camera_state.render.t[0] = ((uint32)view_pos.vx);
    camera_state.render.t[1] = trans_y;
    camera_state.render.t[2] = trans_z;
    SetTransMatrix(&camera_state.render);
    model_idx = slot->model_idx;
    slot->visible = 1;
    XASSERT(model_idx < MODEL_CAPACITY);
    imported = model_table.recs[model_idx].imported;
    slot->imported = imported;
    if (imported)
    {
        if (hd_active())
            return 0;
        model_idx = slot->model_idx;
        scale = slot->render.scale_shift;
        XASSERT(model_idx < MODEL_CAPACITY);
        mesh_radius = model_table.recs[model_idx].radius;
        mesh = slot->mesh;
        XASSERT(mesh != NULL);
        lighting_range = 4096;
        if (scale > 0)
        {
            mesh_radius <<= scale & 31;
            lighting_range <<= scale & 31;
        }
        else
        {
            shrink_shift = 0 - (uint32)scale;
            mesh_radius = (sint32)mesh_radius >> ((uint32)shrink_shift & 31);
            lighting_range = (sint32)lighting_range >> ((uint32)shrink_shift & 31);
        }
        if ((sint32)(slot->render.camera_z - mesh_radius) < (sint32)lighting_range)
            mesh_render_lit(mesh);
        else
            mesh_render_depth(mesh);
    }
    else
    {
        object_invoke(slot->draw_prims, object);
    }
    return 0;
}

void object_draw_prims(GAME_OBJECT *object)
{
    GAME_OBJECT *slot;
    const MODEL_GEOMETRY *geometry;
    FUNCTION_MARKER(0x8002B8FC, "SLUS_005.43");
    slot = object;
    if (slot->imported)
        return;
    geometry = slot->mesh;
    mesh_draw_state.shade_flags = slot->render.color | mesh_draw_state.prim_flags;
    if (hd_menu_active())
        hd_local(geometry, 0, slot->render.color, NULL);
    else if (!hd_active())
        render_emit_mesh_prims(geometry);
}

void object_check_contacts(GAME_OBJECT *head, GAME_OBJECT *object, sint32 range)
{
    OBJECT_HIT callback;
    uint32 dx, dy, dz, hit;
    DAMAGE_SOURCE damage_src;
    FUNCTION_MARKER(0x800A1748, "GAME.OVL");
    while (head != NULL)
    {
        if (frame_number < head->spawn_frame + 1)
            goto next_contact;
        if (head->kind == 0 || head->kind == 0xD4)
            goto next_contact;
        if (!(object->flags & 0x800))
        {
            dx = object->motion.coords[0] - head->motion.coords[0];
            if ((sint32)dx < 0)
                dx = 0 - dx;
            if (range < (sint32)dx)
                goto next_contact;
            dy = object->motion.coords[1] - head->motion.coords[1];
            if ((sint32)dy < 0)
                dy = 0 - dy;
            if (range < (sint32)dy)
                goto next_contact;
            dz = object->motion.coords[2] - head->motion.coords[2];
            if ((sint32)dz < 0)
                dz = 0 - dz;
            if (range < (sint32)dz)
                goto next_contact;
            hit = range < vector_len_approx((sint32)dx, (sint32)dy, (sint32)dz);
        }
        else
        {
            hit = col_check_sweep(object, head);
        }
        if (hit != 0)
        {
            head->target.object = object;
            head->target.generation = object->generation;
            damage_src = head->damage_src;
            callback = object->on_hit;
            object_dispatch_hit(callback, object, &head->motion.pos, &head->motion.acceleration, head, 0, head->kind, damage_src);
        }
    next_contact:
        head = head->category_next;
    }
}

uint32 object_remove_others_by_kind(uint32 kind, GAME_OBJECT *except)
{
    GAME_OBJECT *object, *next;
    FUNCTION_MARKER(0x800ADCE0, "GAME.OVL");
    object = object_pool.active_head;
    while (object != NULL)
    {
        next = object->next;
        if (object->kind == kind && object != except || object->kind == 0xFACE)
        {
            object_invoke(object->remove, object);
        }
        object = next;
    }
    return 0;
}

void object_init_jumpgate(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x80083B00, "GAME.OVL");
    object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->on_death = (OBJECT_CALLBACK){NULL, object_finish_action, NULL};
    object->remove = (OBJECT_CALLBACK){object_release, NULL, NULL};
    object->kind = 0xFACE;
    object->hull = 0x29A;
}

void object_reset_task_and_bay(GAME_OBJECT *object)
{
    GAME_OBJECT *carrier;
    CARRIER_BAY *bay;
    FUNCTION_MARKER(0x8009ADC8, "GAME.OVL");
    object->tasks.cur = 0x29A;
    if ((object->flags & 0x40) != 0)
    {
        bay = object->docking_bay;
        object->flags ^= 0x40;
        object->docking_bay = NULL;
        carrier = object->task_target.object;
        if (bay != NULL && carrier && carrier->generation == object->task_target.generation)
            bay->occupied = 0;
    }
}

uint32 object_remove_by_kind(uint32 kind)
{
    GAME_OBJECT *object, *next;
    FUNCTION_MARKER(0x800ADC78, "GAME.OVL");
    object = object_pool.active_head;
    while (object != NULL)
    {
        next = object->next;
        if (object->kind == kind)
        {
            object_invoke(object->remove, object);
        }
        object = next;
    }
    return 0;
}

void object_dispatch_hit(OBJECT_HIT on_hit, GAME_OBJECT *object, VECTOR *contact_pos, VECTOR *contact_vector, GAME_OBJECT *other, EFFECT *projectile, uint32 hit_kind, DAMAGE_SOURCE damage_src)
{
    VECTOR *hit_pos, *hit_vector;
    if (on_hit == NULL)
    {
        object_noop();
        return;
    }
    hit_pos = projectile ? &projectile->pos : contact_pos;
    hit_vector = projectile ? &projectile->vel : contact_vector;
    on_hit(object, hit_pos, hit_vector, other, projectile, hit_kind, damage_src);
}

uint32 object_finish_action(GAME_OBJECT *object)
{
    OBJECT_CALLBACK remove_callback;
    FUNCTION_MARKER(0x800D332C, "GAME.OVL");
    object->lights = NULL;
    object->formation_mode = 0;
    if (object->kind == 1 || object->kind == 3)
        object->hull = 0;
    object->on_hit = NULL;
    remove_callback = object->remove;
    object->col_mode = 0;
    return object_invoke(remove_callback, object);
}

static uint32 object_tick_destruction(GAME_OBJECT *object)
{
    uint32 remaining;
    FUNCTION_MARKER(0x800D3384, "GAME.OVL");
    remaining = object->action_timer - 1;
    object->action_timer = remaining;
    if ((sint32)remaining <= 0)
    {
        remaining = 0x800D3478;
        object->update = (OBJECT_CALLBACK){object_release, NULL, NULL};
    }
    return remaining;
}

void object_begin_destruction(GAME_OBJECT *object)
{
    GAME_OBJECT *sel_target;
    FUNCTION_MARKER(0x800D33AC, "GAME.OVL");
    if ((sint32)object->hull > 0)
    {
        object_release(object);
        return;
    }
    game_emit_model_breakup(object);
    sel_target = game_flight.targeting.sel;
    object->action_timer = 60;
    object->update = (OBJECT_CALLBACK){NULL, object_tick_destruction, NULL};
    object->on_hit = NULL;
    object->on_death = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->remove = (OBJECT_CALLBACK){object_release, NULL, NULL};
    if (object == sel_target)
        game_flight.targeting.sel = NULL;
    if (object == game_flight.targeting.linked)
        game_flight.targeting.linked = NULL;
    if (object == game_flight.targeting.hud_snapshot)
        game_flight.targeting.hud_snapshot = NULL;
}

static void object_free_systems(GAME_OBJECT *object)
{
    uint32 reservation;
    FUNCTION_MARKER(0x800EB138, "GAME.OVL");
    reservation = object->systems.reservation;
    if (reservation != 0)
        heap_free(reservation);
}

void object_release(GAME_OBJECT *object)
{
    TRACTOR_BEAM *tractor;
    CARRIER_BAY *bay;
    GAME_OBJECT *tracked, *tractor_target;
    uint32 remaining_hull, destroyed_count, ship_kind, docked_count, pod_count, ship_id, name_slot, reservation, pod_idx, engine_idx;
    FUNCTION_MARKER(0x800D3478, "GAME.OVL");
    if (object->kind == 0)
        return;
    remaining_hull = object->hull;
    object->draw = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    if ((sint32)remaining_hull <= 0)
    {
        game_expire_attached_effects(object);
        if (!(object->flags & 0x10))
            game_emit_object_debris(object);
        ship_id = object->identifier;
        destroyed_count = script_ships[ship_id].destroyed;
        script_ships[ship_id].destroyed = (uint16)(destroyed_count + 1);
        if ((sint16)object->name_bound != 0)
        {
            name_slot = object->name_slot;
            mission_state.tracked[name_slot].destroyed = 1;
        }
        if (training.active == 0 && object->flags & 0x10)
        {
            ship_kind = object->kind;
            name_slot = object->name_slot;
            hud_queue_ship_message(ship_kind == 3 ? "%s- destroyed." : "%s- has been destroyed.", name_slot);
        }
    }
    else
    {
        ship_id = object->identifier;
        docked_count = script_ships[ship_id].docked;
        script_ships[ship_id].docked = (uint16)(docked_count + 1);
        if ((sint16)object->name_bound != 0)
        {
            name_slot = object->name_slot;
            mission_state.tracked[name_slot].docked = 1;
        }
    }
    if (object == game_flight.targeting.sel)
        game_flight.targeting.sel = NULL;
    if (object == game_flight.targeting.linked)
        game_flight.targeting.linked = NULL;
    if (object == game_flight.targeting.hud_snapshot)
        game_flight.targeting.hud_snapshot = NULL;
    bay = object->docking_bay;
    if (bay != NULL)
    {
        tracked = object->task_target.object;
        if (tracked != NULL)
        {
            if ((uint32)object->task_target.generation == tracked->generation)
                bay->occupied = 0;
        }
    }
    if (object->hangar.count != 0)
        heap_free(object->hangar.reservation);
    reservation = object->tracking.reservation;
    if (reservation != 0)
        heap_free(reservation);
    pod_idx = 0;
    if (object->pending_pods != 0)
    {
        do
        {
            game_create_escape_pod(object);
            pod_count = object->pending_pods;
            ++pod_idx;
        } while ((sint32)pod_idx < (sint32)pod_count);
    }
    tractor = &object->tractor;
    if (tractor->reservation != 0)
    {
        tractor_target = tractor->target.object;
        if (tractor_target != NULL)
        {
            if ((uint32)tractor->target.generation == tractor_target->generation)
            {
                if (tractor_target->flags & 0x40000)
                    tractor_target->flags ^= 0x40000;
                tractor_target = tractor->target.object;
                if (tractor_target->task_list == 0)
                    tractor_target->update = tractor->saved_update;
                else
                    tractor_target->update = (OBJECT_CALLBACK){ship_tasks_dispatch, NULL, NULL};
                tractor_target = tractor->target.object;
                tractor_target->draw = tractor->saved_draw;
                tractor_target = tractor->target.object;
                tractor_target->on_hit = tractor->saved_hit;
            }
        }
        heap_free(tractor->reservation);
        tractor->reservation = 0;
    }
    ship_kind = object->kind;
    if (ship_kind == 3)
        --mission_state.navy_count;
    else if (ship_kind == 1)
        --mission_state.league_count;
    name_slot = object->name_slot;
    mission_state.tracked[name_slot].object = NULL;
    reservation = object->tasks.reservation;
    if (reservation != 0)
    {
        heap_free(reservation);
        object->tasks.reservation = 0;
    }
    if (object->flags & 0x1000)
    {
        tracked = object->task_target.object;
        if (tracked != NULL)
        {
            if ((uint32)object->task_target.generation == tracked->generation)
            {
                if ((uint32)tracked->helpers != 0)
                    tracked->helpers = (uint8)(tracked->helpers - 1);
            }
        }
    }
    tracked = game_flight.targeting.sel;
    object->lights = NULL;
    if (object == tracked)
        game_flight.targeting.sel = NULL;
    object_free_systems(object);
    reservation = object->control.reservation;
    if (reservation)
        heap_free(reservation);
    reservation = object->attack_runs.reservation;
    if (reservation)
        heap_free(reservation);
    reservation = object->formation.reservation;
    if (reservation)
    {
        heap_free(reservation);
        object->formation.reservation = 0;
    }
    reservation = object->nearby.reservation;
    if (reservation != 0)
        heap_free(reservation);
    for (engine_idx = 0; engine_idx < 4; ++engine_idx)
    {
        reservation = object->engines[engine_idx].reservation;
        if (reservation != 0)
            heap_free(reservation);
    }
    object_mark_for_removal(object);
}

uint32 object_reset_control(GAME_OBJECT *object)
{
    COMBAT_CONTROL *control;
    FUNCTION_MARKER(0x800D4060, "GAME.OVL");
    control = &object->control;
    control->mode = 0;
    control->turn_choice = 0;
    control->turn_ticks = 0;
    control->alternate = 0;
    control->waypoint.x = 0;
    control->waypoint.y = 0;
    control->waypoint.z = 0;
    control->prev_mode = 0;
    control->mode_ticks = 0;
    control->prev_distance = 0;
    control->attack_points[0].z = 0;
    control->attack_points[0].y = 0;
    control->attack_points[0].x = 0;
    control->attack_points[1].x = 0;
    control->attack_distance = 0;
    return control->reservation;
}
