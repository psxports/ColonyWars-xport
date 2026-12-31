#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static void effects_process_removals(void);

static void effects_update_lines(EFFECT *effect);
static void effects_update_particles(EFFECT *effect);
static void effects_check_contacts(void);
static void effects_update_models(EFFECT *effect);
static void beam_draw_planet_attack(VECTOR *start, VECTOR *target_delta, uint32 phase);
static void beam_draw_field(uint32 phase);

/* zero lifetime selects the pair immediately following a ramp */
const STREAK_COLOR streak_colors[81] = {
    {0x00FFFF, 0x0000FF},
    {0x00EEEE, 0x0000EE},
    {0x00DDDD, 0x0000DD},
    {0x00CCCC, 0x0000CC},
    {0x00BBBB, 0x0000BB},
    {0x00AAAA, 0x0000AA},
    {0x009999, 0x000099},
    {0x008888, 0x000088},
    {0x007777, 0x000077},
    {0x006666, 0x000066},
    {0x005555, 0x000055},
    {0x004444, 0x000044},
    {0x003333, 0x000033},
    {0x002222, 0x000022},
    {0x001111, 0x000011},
    {0x000000, 0x000000},
    {0xFFFFFF, 0xFF0080},
    {0xEEEEEE, 0xEE0077},
    {0xDDDDDD, 0xDD0070},
    {0xCCCCCC, 0xCC0067},
    {0xBBBBBB, 0xBB0060},
    {0xAAAAAA, 0xAA0057},
    {0x999999, 0x990050},
    {0x888888, 0x880047},
    {0x777777, 0x770040},
    {0x666666, 0x660037},
    {0x555555, 0x550030},
    {0x444444, 0x440027},
    {0x333333, 0x330020},
    {0x222222, 0x220017},
    {0x111111, 0x110010},
    {0x000000, 0x000007},
    {0xFFFFFF, 0x0000FF},
    {0xEEEEEE, 0x0000EE},
    {0xDDDDDD, 0x0000DD},
    {0xCCCCCC, 0x0000CC},
    {0xBBBBBB, 0x0000BB},
    {0xAAAAAA, 0x0000AA},
    {0x999999, 0x000099},
    {0x888888, 0x000088},
    {0x777777, 0x000077},
    {0x666666, 0x000066},
    {0x555555, 0x000055},
    {0x444444, 0x000044},
    {0x333333, 0x000033},
    {0x222222, 0x000022},
    {0x111111, 0x000011},
    {0x000000, 0x000000},
    {0x00FFFF, 0x00AA00},
    {0x00EEEE, 0x009E00},
    {0x00DDDD, 0x009300},
    {0x00CCCC, 0x008900},
    {0x00BBBB, 0x007E00},
    {0x00AAAA, 0x007300},
    {0x009999, 0x006900},
    {0x008888, 0x005E00},
    {0x007777, 0x005400},
    {0x006666, 0x004900},
    {0x005555, 0x003F00},
    {0x004444, 0x003400},
    {0x003333, 0x002A00},
    {0x002222, 0x001F00},
    {0x001111, 0x001500},
    {0x000000, 0x000A00},
    {0xEEEEEE, 0xFF8800},
    {0xEEEEEE, 0xEE7F00},
    {0xDDDDDD, 0xDD7600},
    {0xCCCCCC, 0xCC6D00},
    {0xBBBBBB, 0xBB6400},
    {0xAAAAAA, 0xAA5B00},
    {0x999999, 0x995200},
    {0x888888, 0x884900},
    {0x777777, 0x774000},
    {0x666666, 0x663700},
    {0x555555, 0x552E00},
    {0x444444, 0x442500},
    {0x333333, 0x331C00},
    {0x222222, 0x221300},
    {0x111111, 0x110800},
    {0x000000, 0x000000},
    {0x000000, 0x0000C8},
};

const sint32 mine_detail_distances[2] = {300000, -1};
const sint32 asteroid_detail_distances[4] = {40000, 70000, 200000, -1};

EFFECT_POOL effect_pool;
uint32 active_fragments;

void effects_reset(void)
{
    memset(&effect_pool, 0, sizeof(effect_pool));
}

void effects_init_pool(void)
{
    static SHOT_PROFILE *const profiles[] = {&combat_settings.shots.player_hull, &combat_settings.shots.player_anti_shield, &combat_settings.shots.turret, &combat_settings.shots.hull, &combat_settings.shots.anti_shield, &combat_settings.shots.emp};
    sint32 lifetimes[6], speed;
    uint32 idx;
    EFFECT *node, *prev;
    FUNCTION_MARKER(0x800AFFA4, "GAME.OVL");
    prev = NULL;
    for (idx = 0; idx + 1 < EFFECT_CAPACITY; ++idx)
    {
        node = &effect_pool.nodes[idx];
        node->prev = prev;
        prev = node;
        node->category = 0;
        node->next_of_type = NULL;
        node->prev_of_type = NULL;
        node->next = node + 1;
    }
    node = &effect_pool.nodes[idx];
    node->prev = prev;
    node->next = NULL;
    effect_pool.free_head = effect_pool.nodes;
    effect_pool.active_head = NULL;
    memset(effect_pool.by_type, 0, sizeof(effect_pool.by_type));
    for (idx = 0; idx < 6; ++idx)
    {
        speed = profiles[idx]->speed;
        if (speed == 0)
            xport_mips_break(7);
        lifetimes[idx] = 150000 / speed;
    }
    effect_pool.active_count = 0;
    effect_pool.pending_count = 0;
    profiles[0]->lifetime = lifetimes[0];
    profiles[1]->lifetime = lifetimes[1];
    profiles[2]->lifetime = lifetimes[2];
    profiles[0]->lifetime = lifetimes[0];
    profiles[1]->lifetime = lifetimes[1];
    profiles[3]->lifetime = lifetimes[3];
    profiles[4]->lifetime = lifetimes[4];
    profiles[5]->lifetime = lifetimes[5];
}

EFFECT *effects_alloc(uint32 type, GAME_OBJECT *owner)
{
    uint32 prev_active_count, fragment_count, marked_count;
    EFFECT *next_free;
    EFFECT *active_head;
    EFFECT *effect;
    sint32 category;
    FUNCTION_MARKER(0x800B01CC, "GAME.OVL");
    effect = effect_pool.free_head;
    if (effect != NULL)
    {
        hd_reset_effect(effect);
        next_free = effect->next;
        active_head = effect_pool.active_head;
        effect_pool.free_head = next_free;
        if (next_free != NULL)
            next_free->prev = NULL;
        effect->next = active_head;
        effect->prev = NULL;
        if (active_head != NULL)
            active_head->prev = effect;
        XASSERT(type < EFFECT_TYPES);
        effect->type = (uint16)type;
        effect->prev_of_type = NULL;
        effect->next_of_type = effect_pool.by_type[type];
        effect_pool.active_head = effect;
        if (effect->next_of_type)
            effect->next_of_type->prev_of_type = effect;
        effect_pool.by_type[type] = effect;
        prev_active_count = effect_pool.active_count;
        effect->radius = (uint16)2800;
        effect->contact = NULL;
        effect->flags = (uint16)1;
        effect->scale = (uint16)2;
        effect->heap_reservation = 0;
        effect_pool.active_count = prev_active_count + 1;
        if (owner != NULL)
        {
            effect->owner = owner;
            effect->owner_id = owner->generation;
            effect->excluded_kind = (uint16)owner->kind;
        }
        else
        {
            effect->owner = NULL;
            effect->owner_id = (uint16)0;
            effect->excluded_kind = (uint16)0;
        }
    }
    else
    {
        effect = effect_pool.active_head;
        marked_count = 0;
        while (effect != NULL)
        {
            category = (sint16)effect->category;
            if (category == 107 && (sint32)effect->lifetime < 60)
            {
                fragment_count = active_fragments;
                ++marked_count;
                active_fragments = fragment_count - 1;
                effects_mark_for_removal(effect);
                category = (sint16)effect->category;
            }
            if ((uint32)category == combat_settings.shots.turret.category && (sint32)effect->lifetime < 30)
            {
                effects_mark_for_removal(effect);
                ++marked_count;
            }
            effect = effect->next;
        }
        if (marked_count << 16 == 0)
            diagnostic_report(123, 0x80075EC4, 0x80075EDC);
        /* callers require a live slot and an empty queue cannot free one */
        if ((sint32)effect_pool.pending_count <= 0)
            abort();
        effects_process_removals();
        effect = effects_alloc(type, owner);
    }

    effect->linked_shot = NULL;
    effect->col_checked = (uint16)0;
    return effect;
}

void effects_mark_for_removal(EFFECT *effect)
{
    uint32 pending_count;
    FUNCTION_MARKER(0x800B1478, "GAME.OVL");
    if ((sint16)effect->category == 0)
        return;
    pending_count = effect_pool.pending_count;
    effect->category = (uint16)0;
    XASSERT(pending_count < EFFECT_CAPACITY);
    effect_pool.pending[pending_count] = effect;
    effect_pool.pending_count = pending_count + 1;
}

static void effects_unlink_type(EFFECT *effect)
{
    uint32 type;
    EFFECT *next;
    EFFECT *prev;
    FUNCTION_MARKER(0x800B13DC, "GAME.OVL");
    prev = effect->prev_of_type;
    if (prev != NULL)
    {
        next = effect->next_of_type;
        if (next != NULL)
        {
            prev->next_of_type = next;
            next = effect->next_of_type;
            next->prev_of_type = effect->prev_of_type;
        }
        else
        {
            prev->next_of_type = NULL;
        }
    }
    else
    {
        next = effect->next_of_type;
        if (next != NULL)
        {
            next->prev_of_type = NULL;
            type = (sint32)(sint16)effect->type;
            next = effect->next_of_type;
            effect_pool.by_type[type] = next;
        }
        else
        {
            type = (sint32)(sint16)effect->type;
            effect_pool.by_type[type] = NULL;
        }
    }
    effect->next_of_type = NULL;
    effect->prev_of_type = NULL;
}

static void effects_process_removals(void)
{
    uint32 pending_idx, reservation, pending_count;
    EFFECT *next;
    EFFECT *prev;
    EFFECT *free_head;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B12A4, "GAME.OVL");
    if ((sint32)effect_pool.pending_count <= 0)
        return;
    pending_idx = 0;
    do
    {
        effect = effect_pool.pending[pending_idx & 65535];
        reservation = effect->heap_reservation;
        if (reservation != 0)
            heap_free(reservation);
        prev = effect->prev;
        if (prev != NULL)
        {
            next = effect->next;
            if (next != NULL)
            {
                prev->next = next;
                next = effect->next;
                next->prev = effect->prev;
            }
            else
            {
                prev->next = NULL;
            }
        }
        else
        {
            next = effect->next;
            if (next != NULL)
            {
                next->prev = NULL;
                effect_pool.active_head = effect->next;
            }
            else
            {
                effect_pool.active_head = NULL;
            }
        }
        effect_pool.active_count -= 1;
        effects_unlink_type(effect);
        free_head = effect_pool.free_head;
        pending_count = effect_pool.pending_count;
        ++pending_idx;
        effect_pool.free_head = effect;
        effect->next = free_head;
        if (free_head != NULL)
            free_head->prev = effect;
    } while ((sint32)(pending_idx & 65535) < (sint32)pending_count);
    effect_pool.pending_count = 0;
}

void effects_update_scene(void)
{
    EFFECT *lines;
    FUNCTION_MARKER(0x800B20E8, "GAME.OVL");
    lines = effect_pool.by_type[1];
    effect_pool.pending_count = 0;
    effects_update_lines(lines);
    camera_draw_effect_streaks(effect_pool.by_type[2]);
    camera_draw_effect_streaks(effect_pool.by_type[5]);
    effects_update_particles(effect_pool.by_type[4]);
    if (campaign_progress.credits_active == 0)
        effects_check_contacts();
}

void effects_finish_updates(void)
{
    FUNCTION_MARKER(0x800B2164, "GAME.OVL");
    effects_update_models(effect_pool.by_type[3]);
    effects_process_removals();
}

typedef struct ENGINE_PLUME
{
    union
    {
        VECTOR origin;
        uint32 start[3];
    };

    union
    {
        VECTOR tip;
        uint32 end[3];
    };

    uint32 width, thickness;
    SVECTOR vertices[23];
} ENGINE_PLUME;

static uint32 plume_shift_right(uint32 val, uint32 shift)
{
    return (uint32)((sint32)val >> (shift & 31));
}

static void plume_normalize(uint32 vector[3])
{
    uint32 x = vector[0], y = vector[1], z = vector[2];
    uint32 abs_x, abs_y, abs_z, len;
    abs_x = (sint32)x < 0 ? 0 - x : x;
    abs_y = (sint32)y < 0 ? 0 - y : y;
    abs_z = (sint32)z < 0 ? 0 - z : z;
    len = plume_shift_right((((sint32)abs_x < (sint32)abs_z ? abs_z : abs_x) << 4) + ((sint32)abs_x < (sint32)abs_z ? abs_x : abs_z) * 5, 4);
    len = plume_shift_right((((sint32)len < (sint32)abs_y ? abs_y : len) << 4) + ((sint32)len < (sint32)abs_y ? len : abs_y) * 5, 4) + 1;
    vector[0] = math_divide_checked(x << 12, len);
    vector[1] = math_divide_checked(y << 12, len);
    vector[2] = math_divide_checked(z << 12, len);
}

static HD_POINT plume_points[24];

static void plume_hd_quad(uint32 end, uint32 mid, uint32 start, float scale)
{
    const HD_POINT center = plume_points[0];
    HD_POINT points[] = {plume_points[end], center, plume_points[mid], plume_points[start]};
    for (uint32 i = 0; i < 4; ++i)
    {
        points[i].x = center.x + (points[i].x - center.x) * scale;
        points[i].y = center.y + (points[i].y - center.y) * scale;
    }
    hd_polygon(LAYER_EFFECT, points[0], points[1], points[2], points[3]);
}

static void plume_select_outer_point(uint32 dst, uint32 candidate, uint32 paired_src, uint32 paired_dst, sint32 center_x, sint32 center_y)
{
    uint32 dx, dy, candidate_x, candidate_y, dst_distance_sq, paired_x, paired_y;
    dx = geometry_workspace.points[dst].x;
    dx = plume_shift_right(dx - center_x, 1);
    dy = geometry_workspace.points[dst].y - (uint32)center_y;
    dst_distance_sq = dx * dx + dy * dy;
    candidate_x = geometry_workspace.points[candidate].x;
    dx = plume_shift_right(candidate_x - center_x, 1);
    candidate_y = geometry_workspace.points[candidate].y;
    dy = candidate_y - center_y;
    if ((sint32)dst_distance_sq < (sint32)(dx * dx + dy * dy))
    {
        if (paired_src != 0)
        {
            paired_x = (uint16)geometry_workspace.points[paired_src].x;
            paired_y = (uint16)geometry_workspace.points[paired_src].y;
        }
        if (hd_active())
        {
            plume_points[dst] = plume_points[candidate];
            if (paired_src)
                plume_points[paired_dst] = plume_points[paired_src];
        }
        geometry_workspace.points[dst].x = (sint16)candidate_x;
        geometry_workspace.points[dst].y = (sint16)candidate_y;
        if (paired_src != 0)
        {
            geometry_workspace.points[paired_dst].x = (sint16)paired_x;
            geometry_workspace.points[paired_dst].y = (sint16)paired_y;
        }
    }
}

static void plume_rotate_point(MATRIX *matrix, VECTOR *point)
{
    VECTOR t;
    ApplyMatrixLV(matrix, point, &t);
    point->vx = t.vx;
    point->vy = t.vy;
    point->vz = t.vz;
}

static void plume_apply_player_contact(GAME_OBJECT *object, uint32 color, const ENGINE_PLUME *plume)
{
    GAME_OBJECT *player;
    uint32 start_x, impulse_x, jitter_x, start_y, impulse_y, jitter_y, start_z, impulse_z, jitter_z, tip_distance, distance_divisor, shield_left, hull_left, tint, distance_sum, brightness;
    sint32 scaled_distance;
    if ((object->flags & 0x10) == 0 || mission_state.player_lost != 0)
        return;
    start_x = plume->start[0];
    start_y = plume->start[1];
    start_z = plume->start[2];
    if ((sint32)(start_x * ((uint32)object->rot.m[0][2]) + start_y * ((uint32)object->rot.m[1][2]) + start_z * ((uint32)object->rot.m[2][2])) <= 0)
        return;
    distance_sum = vector_len_approx((sint32)start_x, (sint32)start_y, (sint32)start_z);

    tip_distance = vector_len_approx((sint32)plume->end[0], (sint32)plume->end[1], (sint32)plume->end[2]);
    distance_sum += tip_distance;
    distance_divisor = plume_shift_right(plume->thickness, 8) + 1;
    scaled_distance = math_divide_checked(distance_sum, distance_divisor);
    if (scaled_distance < 1500)
    {
        game_set_scr_tint(245, 245, 192);
        player = object_pool.player;

        player->motion.vel.coords[0] -= object->rot.m[0][2] * 5;

        player->motion.vel.coords[1] -= object->rot.m[1][2] * 5;

        player->motion.vel.coords[2] -= object->rot.m[2][2] * 5;
        impulse_x = random_signed_between(5000, 10000);
        player = object_pool.player;
        player->motion.vel.coords[0] += impulse_x;
        impulse_y = random_signed_between(5000, 10000);
        player = object_pool.player;
        player->motion.vel.coords[1] += impulse_y;
        impulse_z = random_signed_between(5000, 10000);
        player = object_pool.player;

        player->motion.vel.coords[2] += impulse_z;
        if ((sint32)player->shield > 0)
        {
            shield_left = player->shield - 5;
            player->shield = shield_left;
            if ((sint32)shield_left < 0)
                player->shield = 0;
        }
        else
        {
            hull_left = player->hull - 5;
            player->hull = hull_left;
            if ((sint32)hull_left < 0)
            {
                player->hull = 0;
                mission_fail();
            }
        }
    }
    else if (scaled_distance < 2000)
    {
        brightness = (sint32)((2000u - scaled_distance) << 8) / 500;
        brightness += random_between(0, 16);
        if ((sint32)brightness >= 256)
            brightness = 255;
        tint = (((color & 255) * brightness) >> 8) + ((((color >> 8 & 255) * brightness) >> 8) << 8) + ((((color >> 16 & 255) * brightness) >> 8) << 16);
        game_set_scr_tint(tint & 255, tint >> 8 & 255, tint >> 16 & 255);
        if (scaled_distance < 1700)
        {
            jitter_x = random_between(-100, 100);
            player = object_pool.player;
            player->motion.coords[0] += jitter_x;
            jitter_y = random_between(-100, 100);
            player = object_pool.player;
            player->motion.coords[1] += jitter_y;
            jitter_z = random_between(-100, 100);
            player = object_pool.player;
            player->motion.coords[2] += jitter_z;
        }
    }
}

static void plume_build_geometry(ENGINE_PLUME *plume, const uint32 center[3], const uint32 side[3], const uint32 up[3], const uint32 back[3], uint32 scale_shift, int reduced)
{
    static const uint8 reduced_vertices[] = {0, 2, 4, 6, 8, 10, 12, 14, 17, 19, 21};
    sint16 points[23][3];
    uint32 axis, idx, width = plume->width, shift = scale_shift + 12;
    uint32 quarter_len = plume_shift_right(plume->thickness, 2);
    plume->thickness = quarter_len;
    for (axis = 0; axis < 3; ++axis)
    {
        uint32 center_coord = center[axis];
        uint32 horizontal = plume_shift_right(side[axis] * width, shift);
        uint32 vertical = plume_shift_right(up[axis] * width, shift);
        uint32 diagonal_x = plume_shift_right(width * plume_shift_right(724 * side[axis], 10), shift);
        uint32 diagonal_y = plume_shift_right(width * plume_shift_right(724 * up[axis], 10), shift);
        uint32 middle = center_coord + plume_shift_right(2 * back[axis] * quarter_len, shift);
        points[0][axis] = (sint16)(center_coord + horizontal);
        points[2][axis] = (sint16)(middle + diagonal_x);
        points[4][axis] = (sint16)(center_coord + plume_shift_right(4 * back[axis] * quarter_len, shift));
        points[6][axis] = (sint16)(middle - diagonal_x);
        points[8][axis] = (sint16)(center_coord - horizontal);
        points[10][axis] = (sint16)(center_coord - diagonal_x - diagonal_y);
        points[12][axis] = (sint16)(center_coord - vertical);
        points[14][axis] = (sint16)(center_coord + diagonal_x - diagonal_y);
        points[17][axis] = (sint16)(center_coord + diagonal_x + diagonal_y);
        points[19][axis] = (sint16)(center_coord + vertical);
        points[21][axis] = (sint16)(center_coord - diagonal_x + diagonal_y);
        if (!reduced)
        {
            uint32 wide_x = plume_shift_right(width * plume_shift_right(946 * side[axis], 10), shift);
            uint32 wide_y = plume_shift_right(width * plume_shift_right(946 * up[axis], 10), shift);
            uint32 narrow_x = plume_shift_right(width * plume_shift_right(392 * side[axis], 10), shift);
            uint32 narrow_y = plume_shift_right(width * plume_shift_right(392 * up[axis], 10), shift);
            uint32 near_center = center_coord + plume_shift_right(back[axis] * quarter_len, shift);
            uint32 far_center = center_coord + plume_shift_right(3 * back[axis] * quarter_len, shift);
            points[1][axis] = (sint16)(near_center + wide_x);
            points[3][axis] = (sint16)(far_center + narrow_x);
            points[5][axis] = (sint16)(far_center - narrow_x);
            points[7][axis] = (sint16)(near_center - wide_x);
            points[9][axis] = (sint16)(center_coord - wide_x - narrow_y);
            points[11][axis] = (sint16)(center_coord - narrow_x - wide_y);
            points[13][axis] = (sint16)(center_coord + narrow_x - wide_y);
            points[15][axis] = (sint16)(center_coord + wide_x - narrow_y);
            points[16][axis] = (sint16)(center_coord + wide_x + narrow_y);
            points[18][axis] = (sint16)(center_coord + narrow_x + wide_y);
            points[20][axis] = (sint16)(center_coord - narrow_x + wide_y);
            points[22][axis] = (sint16)(center_coord - wide_x + narrow_y);
        }
    }
    for (idx = 0; idx < (reduced ? 11 : 23u); ++idx)
    {
        uint32 vertex = reduced ? reduced_vertices[idx] : idx;
        SVECTOR *point = &plume->vertices[vertex];
        point->vx = points[vertex][0];
        point->vy = points[vertex][1];
        point->vz = points[vertex][2];
    }
}

static sint32 plume_project_outline(const SVECTOR vertices[23])
{
    uint32 grp, vertex;
    sint32 scr[3], depth[3], flags;
    SVECTOR input[3];
    if (hd_active())
    {
        for (uint32 i = 0; i < 23; ++i)
        {
            plume_points[i + 1] = hd_project_vector(vertices + i);
        }
    }
    static const uint32 last_vertices[3] = {21, 22, 4};
    static const uint32 last_scr[3] = {22, 23, 5};
    for (grp = 0; grp < 7; ++grp)
    {
        gte_project3_full_depth(&vertices[grp * 3], scr, depth, &flags);
        for (vertex = 0; vertex < 3; ++vertex)
        {
            geometry_workspace.scr[grp * 3 + vertex + 1] = scr[vertex];
        }
        for (vertex = 0; vertex < 3; ++vertex)
        {
            proj_workspace.vertex_depth[grp * 3 + vertex] = (uint16)depth[vertex];
        }
        proj_flags.grps[grp] = (uint16)((uint32)flags >> 12);
    }
    input[0] = vertices[last_vertices[0]];
    input[1] = vertices[last_vertices[1]];
    input[2] = vertices[last_vertices[2]];
    gte_project3_full_depth(input, scr, depth, &flags);
    geometry_workspace.scr[last_scr[0]] = scr[0];
    geometry_workspace.scr[last_scr[1]] = scr[1];
    geometry_workspace.scr[last_scr[2]] = scr[2];
    return depth[2] >> 2;
}

static sint32 plume_project_three(const SVECTOR *v0, const SVECTOR *v1, const SVECTOR *v2, uint32 scr_idx0, uint32 scr_idx1, uint32 scr_idx2)
{
    SVECTOR input[3] = {*v0, *v1, *v2};
    sint32 scr[3], depth[3], flags;
    gte_project3_full_depth(input, scr, depth, &flags);
    if (hd_active())
    {
        plume_points[scr_idx0] = hd_project_vector(v0);
        plume_points[scr_idx1] = hd_project_vector(v1);
        plume_points[scr_idx2] = hd_project_vector(v2);
    }
    geometry_workspace.scr[scr_idx0] = scr[0];
    geometry_workspace.scr[scr_idx1] = scr[1];
    geometry_workspace.scr[scr_idx2] = scr[2];
    return depth[2] >> 2;
}

static void plume_emit_outline(uint32 center, uint32 primary_depth, uint32 secondary_depth, uint32 primary_color, uint32 secondary_color)
{
    uint32 packet = render_state.list->used;
    POLY_G4 *polys = render_packet_at(render_state.list, packet, 16 * sizeof(POLY_G4));
    uint32 idx, rim_start;
    sint32 half_x = (sint16)center >> 1;
    sint32 half_y = (sint16)(center >> 16) >> 1;
    for (idx = 0; idx < 16; ++idx)
    {
        POLY_G4 *poly = &polys[idx];
        setPolyG4(poly);
        poly->p[0].rgbc.rgbc = 0x3A000000;
        poly->p[1].rgbc.rgbc = (idx & 1) ? secondary_color : primary_color;
        poly->p[1].xy.xy = center;
        poly->p[2].rgbc.rgbc = 0;
        poly->p[3].rgbc.rgbc = 0;
    }
    for (rim_start = 1; rim_start < 17; rim_start += 2)
    {
        uint32 rim_mid = (rim_start & 15) + 1;
        uint32 rim_end = (rim_mid & 15) + 1;
        POLY_G4 *poly = &polys[rim_start - 1];
        render_state.list->used = packet + sizeof(POLY_G4);
        poly->p[0].xy.xy = geometry_workspace.points[rim_end].xy;
        poly->p[2].xy.xy = geometry_workspace.points[rim_mid].xy;
        poly->p[3].xy.xy = geometry_workspace.points[rim_start].xy;
        render_insert_prim((sint32)primary_depth, poly);
        if (hd_active())
            plume_hd_quad(rim_end, rim_mid, rim_start, 1.0f);
        packet += sizeof(POLY_G4);
        poly = &polys[rim_start];
        // the full outline halves each operand before addition
        poly->p[0].xy.x = (sint16)(half_x + (geometry_workspace.points[rim_end].x >> 1));
        poly->p[0].xy.y = (sint16)(half_y + (geometry_workspace.points[rim_end].y >> 1));
        poly->p[2].xy.x = (sint16)(half_x + (geometry_workspace.points[rim_mid].x >> 1));
        poly->p[2].xy.y = (sint16)(half_y + (geometry_workspace.points[rim_mid].y >> 1));
        render_state.list->used = packet + sizeof(POLY_G4);
        poly->p[3].xy.x = (sint16)(half_x + (geometry_workspace.points[rim_start].x >> 1));
        poly->p[3].xy.y = (sint16)(half_y + (geometry_workspace.points[rim_start].y >> 1));
        render_insert_prim((sint32)secondary_depth, poly);
        if (hd_active())
            plume_hd_quad(rim_end, rim_mid, rim_start, 0.5f);
        packet += sizeof(POLY_G4);
    }
}

static void plume_emit_reduced_outline(uint32 center, uint32 primary_depth, uint32 secondary_depth, uint32 primary_color, uint32 secondary_color)
{
    uint32 rim_start, packet = render_state.list->used;
    sint32 center_x = (sint16)center, center_y = (sint16)(center >> 16);
    // reduced geometry advances four packet slots per quad
    const uint32 stride = 4 * sizeof(POLY_G4);
    for (rim_start = 1; rim_start < 17; rim_start += 4)
    {
        uint32 rim_mid = (rim_start + 1 & 15) + 1;
        uint32 rim_end = (rim_start + 3 & 15) + 1;
        POLY_G4 *poly = render_packet_at(render_state.list, packet, sizeof(POLY_G4));
        render_state.list->used = packet + stride;
        poly->p[0].xy.xy = geometry_workspace.points[rim_end].xy;
        poly->p[1].xy.xy = center;
        poly->p[2].xy.xy = geometry_workspace.points[rim_mid].xy;
        setPolyG4(poly);
        poly->p[0].rgbc.rgbc = 0x3A000000;
        poly->p[1].rgbc.rgbc = primary_color;
        poly->p[2].rgbc.rgbc = 0;
        poly->p[3].rgbc.rgbc = 0;
        poly->p[3].xy.xy = geometry_workspace.points[rim_start].xy;
        render_insert_prim((sint32)primary_depth, poly);
        if (hd_active())
            plume_hd_quad(rim_end, rim_mid, rim_start, 1.0f);
        packet += stride;
        poly = render_packet_at(render_state.list, packet, sizeof(POLY_G4));
        poly->p[0].xy.y = (sint16)((geometry_workspace.points[rim_end].y + center_y) >> 1);
        render_state.list->used = packet + stride;
        poly->p[1].xy.xy = center;
        poly->p[0].xy.x = (sint16)((geometry_workspace.points[rim_end].x + center_x) >> 1);
        poly->p[2].xy.x = (sint16)((geometry_workspace.points[rim_mid].x + center_x) >> 1);
        poly->p[2].xy.y = (sint16)((geometry_workspace.points[rim_mid].y + center_y) >> 1);
        poly->p[3].xy.x = (sint16)((geometry_workspace.points[rim_start].x + center_x) >> 1);
        setPolyG4(poly);
        poly->p[0].rgbc.rgbc = 0x3A000000;
        poly->p[2].rgbc.rgbc = 0;
        poly->p[3].rgbc.rgbc = 0;
        poly->p[1].rgbc.rgbc = secondary_color;
        poly->p[3].xy.y = (sint16)((geometry_workspace.points[rim_start].y + center_y) >> 1);
        render_insert_prim((sint32)secondary_depth, poly);
        if (hd_active())
            plume_hd_quad(rim_end, rim_mid, rim_start, 0.5f);
        packet += stride;
    }
}

static void plume_draw_reduced(GAME_OBJECT *object, ENGINE_EFFECT *engine, ENGINE_PLUME *plume)
{
    uint32 x, y, z, tip_coord, depth_sum, coord_bits, coord_shift, idx;
    uint32 view_dir[3], side[3], up[3], back[3], center_coords[3];
    uint32 center_depth, raw_tip_depth, primary_depth, secondary_depth, primary_color, secondary_color;
    sint32 scr, depth_cue, proj_flags_out;
    SVECTOR center;
    x = plume->start[0];
    y = plume->start[1];
    FUNCTION_MARKER(0x800C4604, "GAME.OVL");
    z = plume->start[2];
    x = (sint32)x < 0 ? 0 - x : x;
    y = (sint32)y < 0 ? 0 - y : y;
    z = (sint32)z < 0 ? 0 - z : z;
    coord_bits = x | y | z;
    for (idx = 0; idx < 3; ++idx)
    {
        tip_coord = plume->end[idx];
        coord_bits |= ((sint32)tip_coord < 0 ? 0 - tip_coord : tip_coord);
    }
    coord_bits = plume_shift_right(coord_bits, 14);
    coord_shift = 0;
    while (coord_bits != 0)
    {
        coord_bits >>= 1;
        ++coord_shift;
    }
    if (coord_shift >= 6)
        return;
    z = plume->start[2];
    center.vx = (sint16)plume_shift_right(plume->start[0], coord_shift);
    y = plume->start[1];
    center.vz = (sint16)plume_shift_right(z, coord_shift);
    center.vy = (sint16)plume_shift_right(y, coord_shift);
    MATRIX shifted_view = {0};
    matrix_shift(&camera_state.render, &shifted_view, coord_shift);
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetTransMatrix(&camera_state.render);
    SetRotMatrix(&shifted_view);
    if (hd_active())
        plume_points[0] = hd_project_vector(&center);
    center_depth = (uint32)RotTransPers(&center, &scr, &depth_cue, &proj_flags_out) << (coord_shift * 2 & 31);
    view_dir[0] = center.vx;
    view_dir[1] = center.vy;
    view_dir[2] = center.vz;
    plume_normalize(view_dir);
    back[1] = -object->rot.m[1][2];
    back[2] = -object->rot.m[2][2];
    side[0] = plume_shift_right(back[2] * view_dir[1] - back[1] * view_dir[2], 12);
    back[0] = -object->rot.m[0][2];
    side[1] = plume_shift_right(back[0] * view_dir[2] - back[2] * view_dir[0], 12);
    side[2] = plume_shift_right(back[1] * view_dir[0] - back[0] * view_dir[1], 12);
    plume_normalize(side);
    up[0] = plume_shift_right(side[1] * view_dir[2] - side[2] * view_dir[1], 12);
    up[1] = plume_shift_right(side[2] * view_dir[0] - side[0] * view_dir[2], 12);
    up[2] = plume_shift_right(side[0] * view_dir[1] - side[1] * view_dir[0], 12);
    plume_normalize(up);
    center_coords[0] = (uint16)center.vx;
    center_coords[1] = (uint16)center.vy;
    center_coords[2] = (uint16)center.vz;
    plume_build_geometry(plume, center_coords, side, up, back, coord_shift, 1);
    raw_tip_depth = plume_project_three(&plume->vertices[0], &plume->vertices[2], &plume->vertices[4], 1, 3, 5);
    proj_workspace.depth[5] = raw_tip_depth << (coord_shift * 2 & 31);
    plume_project_three(&plume->vertices[6], &plume->vertices[8], &plume->vertices[10], 7, 9, 11);
    plume_project_three(&plume->vertices[12], &plume->vertices[14], &plume->vertices[17], 13, 15, 18);
    plume_project_three(&plume->vertices[19], &plume->vertices[21], &plume->vertices[21], 20, 22, 22);
    plume_select_outer_point(5, 20, 0, 0, (sint16)scr, (sint16)((uint32)scr >> 16));
    plume_select_outer_point(3, 18, 22, 7, (sint16)scr, (sint16)((uint32)scr >> 16));
    if (center_depth == 0 && proj_workspace.depth[5] == 0)
        return;
    secondary_color = engine->secondary_color;
    if ((object->flags & 0x10) != 0)
    {
        primary_depth = (center_depth + proj_workspace.depth[5] - 100) * 2;
        secondary_depth = primary_depth;
        if ((sint32)script_ships[object->identifier].speed < (sint32)object->motion.speed)
            primary_color = 0xFF;
        else
            primary_color = engine->primary_color;
    }
    else
    {
        primary_color = engine->primary_color;
        depth_sum = center_depth + proj_workspace.depth[5];
        primary_depth = depth_sum * 2 - 20;
        secondary_depth = (center_depth + plume_shift_right(depth_sum, 1)) * 2 - 20;
    }
    plume_emit_reduced_outline(scr, primary_depth, secondary_depth, primary_color, secondary_color);
}

void plume_draw(GAME_OBJECT *object, ENGINE_EFFECT *engine, uint32 depth_mode)
{
    uint32 mount_y, mount_z, mount_x, coord, depth_sum, base_width, width_gain, reverse_width_gain, width, base_len, seed, scale_shift, offset;
    OBJECT_MOTION *camera;
    uint32 y, z, coord_shift, coord_bits, idx;
    uint32 view_dir[3], side[3], up[3], back[3], center_coords[3];
    uint32 center_depth, tip_depth, primary_depth, secondary_depth, primary_color, secondary_color;
    sint32 camera_distance, scr, depth_cue, proj_flags_out, raw_center_depth, center_x, center_y;
    SVECTOR center;
    ENGINE_PLUME plume = {0};
    FUNCTION_MARKER(0x800C2638, "GAME.OVL");
    if (engine->intensity + 7 < 15)
        engine->intensity = (sint32)engine->intensity < 0 ? (uint32)-8 : 8;
    if ((sint32)engine->intensity >= 0)
    {
        base_width = engine->width;
        width_gain = base_width * engine->intensity;
        seed = random_streams.scene_seed;
        base_len = plume_shift_right(engine->len * engine->intensity, 8);
        plume.width = plume_shift_right(base_width + plume_shift_right(width_gain, 8), 1);
        plume.thickness = base_len + plume_shift_right(base_len * (seed & 7), 5);
    }
    else
    {
        base_width = engine->width;
        reverse_width_gain = base_width * (0 - engine->intensity);
        plume.thickness = 1;
        plume.width = plume_shift_right(base_width + plume_shift_right(reverse_width_gain, 8), 1);
    }
    scale_shift = object->render.scale_shift;
    if ((sint32)scale_shift > 0)
    {
        plume.end[0] = (uint32)engine->pos.vx << (scale_shift & 31);
        plume.start[0] = plume.end[0];
        mount_y = engine->pos.vy;
        mount_y <<= object->render.scale_shift & 31;
        plume.end[1] = mount_y;
        plume.start[1] = mount_y;
        offset = engine->offset;
        mount_z = engine->pos.vz;
        mount_z <<= object->render.scale_shift & 31;
        if (offset == 0)
            mount_z -= plume_shift_right(plume.width, 2);
        else
            mount_z -= offset;
        plume.start[2] = mount_z;
    }
    else
    {
        mount_x = engine->pos.vx;
        mount_x = plume_shift_right(mount_x, 0 - scale_shift);
        plume.end[0] = mount_x;
        plume.start[0] = mount_x;
        mount_y = engine->pos.vy;
        mount_y = plume_shift_right(mount_y, 0 - object->render.scale_shift);
        plume.end[1] = mount_y;
        plume.start[1] = mount_y;
        offset = engine->offset;
        scale_shift = object->render.scale_shift;
        mount_z = engine->pos.vz;
        if (offset == 0)
        {
            width = plume.width;
            mount_z = plume_shift_right(mount_z, 0 - scale_shift) - plume_shift_right(width, 2);
        }
        else
            mount_z = plume_shift_right(mount_z, 0 - scale_shift) - offset;
        plume.start[2] = mount_z;
    }

    plume.end[2] = plume.start[2] - plume.thickness;
    plume_rotate_point(&object->rot, &plume.origin);
    plume_rotate_point(&object->rot, &plume.tip);
    camera = camera_state.active;

    plume.start[0] = plume.start[0] + object->motion.coords[0] - camera->coords[0];

    plume.end[0] = plume.end[0] + object->motion.coords[0] - camera->coords[0];

    plume.start[1] = plume.start[1] + object->motion.coords[1] - camera->coords[1];

    plume.end[1] = plume.end[1] + object->motion.coords[1] - camera->coords[1];

    plume.end[2] = plume.end[2] + object->motion.coords[2] - camera->coords[2];

    plume.start[2] = plume.start[2] + object->motion.coords[2] - camera->coords[2];
    camera_distance = vector_len_approx((sint32)plume.start[0], (sint32)plume.start[1], (sint32)plume.start[2]);
    if (math_divide_checked(engine->width << 8, (camera_distance >> 8) + 1) < 3000)
    {
        plume_draw_reduced(object, engine, &plume);
        return;
    }
    coord_bits = 0;
    for (idx = 0; idx < 6; ++idx)
    {
        coord = idx < 3 ? plume.start[idx] : plume.end[idx - 3];
        coord_bits |= ((sint32)coord < 0 ? 0 - coord : coord);
    }
    coord_shift = 0;
    coord_bits = plume_shift_right(coord_bits, 14);
    if (coord_bits != 0)
    {
        do
        {
            coord_bits >>= 1;
            ++coord_shift;
        } while (coord_bits != 0);
    }
    y = plume.start[1];
    z = plume.start[2];
    center.vx = (sint16)plume_shift_right(plume.start[0], coord_shift);
    center.vy = (sint16)plume_shift_right(y, coord_shift);
    center.vz = (sint16)plume_shift_right(z, coord_shift);
    view_dir[0] = center.vx;
    view_dir[1] = center.vy;
    view_dir[2] = center.vz;
    plume_normalize(view_dir);
    back[1] = -object->rot.m[1][2];
    back[2] = -object->rot.m[2][2];
    side[0] = plume_shift_right(back[2] * view_dir[1] - back[1] * view_dir[2], 12);
    back[0] = -object->rot.m[0][2];
    side[1] = plume_shift_right(back[0] * view_dir[2] - back[2] * view_dir[0], 12);
    side[2] = plume_shift_right(back[1] * view_dir[0] - back[0] * view_dir[1], 12);
    plume_normalize(side);
    up[0] = plume_shift_right(side[1] * view_dir[2] - side[2] * view_dir[1], 12);
    up[1] = plume_shift_right(side[2] * view_dir[0] - side[0] * view_dir[2], 12);
    up[2] = plume_shift_right(side[0] * view_dir[1] - side[1] * view_dir[0], 12);
    plume_normalize(up);
    MATRIX shifted_view = {0};
    matrix_shift(&camera_state.render, &shifted_view, coord_shift);
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetTransMatrix(&camera_state.render);
    SetRotMatrix(&shifted_view);
    if (hd_active())
        plume_points[0] = hd_project_vector(&center);
    raw_center_depth = RotTransPers(&center, &scr, &depth_cue, &proj_flags_out);
    center_coords[0] = (uint16)center.vx;
    center_coords[1] = (uint16)center.vy;
    center_coords[2] = (uint16)center.vz;
    plume_build_geometry(&plume, center_coords, side, up, back, coord_shift, 0);
    center_depth = (uint32)raw_center_depth << (coord_shift * 2 & 31);
    tip_depth = (uint32)plume_project_outline(plume.vertices) << (coord_shift * 2 & 31);
    proj_workspace.depth[5] = tip_depth;
    center_x = (sint16)scr;
    center_y = (sint16)((uint32)scr >> 16);
    plume_select_outer_point(2, 17, 23, 8, center_x, center_y);
    plume_select_outer_point(5, 20, 0, 0, center_x, center_y);
    plume_select_outer_point(4, 19, 21, 6, center_x, center_y);
    plume_select_outer_point(3, 18, 22, 7, center_x, center_y);
    if (center_depth == 0 && tip_depth == 0)
        return;
    secondary_color = engine->secondary_color;
    if (((uint32)(sint32)object->flags & 0x10) != 0)
    {
        primary_depth = (center_depth + tip_depth - 100) * 2;
        secondary_depth = primary_depth;
        primary_color = (sint32)script_ships[object->identifier].speed < (sint32)object->motion.speed ? 255 : engine->primary_color;
    }
    else
    {
        if (depth_mode == 1)
        {
            depth_sum = center_depth + tip_depth;
            primary_depth = depth_sum * 2 - 20;
            secondary_depth = (center_depth + plume_shift_right(depth_sum, 1)) * 2 - 20;
        }
        else
        {
            primary_depth = 0;
            secondary_depth = 0;
        }
        primary_color = engine->primary_color;
    }
    plume_emit_outline(scr, primary_depth, secondary_depth, primary_color, secondary_color);
    plume_apply_player_contact(object, primary_color, &plume);
}

typedef struct BEAM_PROJECTION
{
    HD_POINT projected[5];
    sint32 scr[3];
    sint32 flags;
    uint32 weighted_depth;
    sint32 outer_plus;
    sint32 outer_minus;
} BEAM_PROJECTION;

static void beam_project_section(const uint32 point[3], const uint32 thin[3], const uint32 wide[3], uint32 shift, uint32 plus_pc, uint32 minus_pc, uint32 depth_pc, uint32 wide_plus_pc, uint32 wide_minus_pc, BEAM_PROJECTION *proj)
{
    SVECTOR vertices[3], outer;
    uint32 plus[3], minus[3], axis, depth_sum;
    sint32 depths[3], ignored_flags;
    vertices[0].vx = (sint16)point[0];
    vertices[0].vy = (sint16)point[1];
    vertices[0].vz = (sint16)point[2];
    for (axis = 0; axis < 3; ++axis)
    {
        plus[axis] = math_add_checked(point[axis], thin[axis], plus_pc + axis * 4);
    }
    vertices[1].vx = (sint16)plus[0];
    vertices[1].vy = (sint16)plus[1];
    vertices[1].vz = (sint16)plus[2];
    for (axis = 0; axis < 3; ++axis)
    {
        minus[axis] = math_subtract_checked(point[axis], thin[axis], minus_pc + axis * 4);
    }
    vertices[2].vx = (sint16)minus[0];
    vertices[2].vy = (sint16)minus[1];
    vertices[2].vz = (sint16)minus[2];
    if (hd_active())
    {
        for (uint32 i = 0; i < 3; ++i)
        {
            proj->projected[i] = hd_project_vector(vertices + i);
        }
    }
    gte_project3_full_depth(vertices, proj->scr, depths, &proj->flags);
    depth_sum = math_add_checked(depths[0], depths[0], depth_pc);
    depth_sum = math_add_checked(depths[1], depth_sum, depth_pc + 4);
    depth_sum = math_add_checked(depths[2], depth_sum, depth_pc + 8);
    proj->weighted_depth = depth_sum << (shift & 31);
    for (axis = 0; axis < 3; ++axis)
    {
        plus[axis] = math_add_checked(point[axis], wide[axis], wide_plus_pc + axis * 4);
    }
    outer.vx = (sint16)plus[0];
    outer.vy = (sint16)plus[1];
    outer.vz = (sint16)plus[2];
    gte_project_full_depth(&outer, &proj->outer_plus, &ignored_flags);
    if (hd_active())
        proj->projected[3] = hd_project_vector(&outer);
    for (axis = 0; axis < 3; ++axis)
    {
        minus[axis] = math_subtract_checked(point[axis], wide[axis], wide_minus_pc + axis * 4);
    }
    outer.vx = (sint16)minus[0];
    outer.vy = (sint16)minus[1];
    outer.vz = (sint16)minus[2];
    gte_project_full_depth(&outer, &proj->outer_minus, &ignored_flags);
    if (hd_active())
        proj->projected[4] = hd_project_vector(&outer);
}

static void beam_emit_quad(uint32 start_center, uint32 end_center, uint32 start_edge, uint32 end_edge, uint32 seg_idx, sint32 seg_count, uint32 center_color, uint32 edge_color, uint32 depth, uint32 idx_pc)
{
    uint32 packet, end_delta, packet_end, bucket_idx;
    uint32 *ot_entry;
    POLY_G4 *poly;
    packet = render_state.list->used;
    poly = (POLY_G4 *)render_packet_at(render_state.list, packet, sizeof(*poly));
    poly->p[0].xy.xy = start_center;
    poly->p[1].xy.xy = end_center;
    poly->p[2].xy.xy = seg_idx == 0 ? start_center : start_edge;
    end_delta = math_add_checked(seg_idx, 1, idx_pc);
    end_delta = math_subtract_checked(end_delta, seg_count, idx_pc + 4);
    poly->p[3].xy.xy = end_delta == 0 ? end_center : end_edge;
    poly->p[0].rgbc.rgbc = center_color;
    poly->p[1].rgbc.rgbc = center_color;
    poly->p[2].rgbc.rgbc = edge_color;
    poly->p[3].rgbc.rgbc = edge_color;
    setPolyG4(poly);
    setSemiTrans(poly, 1);
    packet_end = math_add_checked(packet, 36, idx_pc + 0x50);
    render_state.list->used = packet_end;
    if ((sint32)depth >= 0x4000)
    {
        if ((sint32)math_subtract_checked(depth, 0x3FFFFE, idx_pc + 0x84) > 0)
            depth = 0x3FFFFE;
        bucket_idx = math_add_checked(depth >> 11, 320, idx_pc + 0x9C);
        ot_entry = hd_active() ? NULL : render_bucket(bucket_idx);
    }
    else
    {
        if ((sint32)depth < 0)
            depth = 0;
        bucket_idx = math_add_checked(depth >> 6, 64, idx_pc + 0xC0);
        ot_entry = hd_active() ? NULL : render_bucket(bucket_idx);
    }
    render_effect(ot_entry, poly, (sint32)depth);
}

static void beam_transform_target(const SHIP_BEAM *beam, VECTOR *offset, VECTOR *output)
{
    GAME_OBJECT *target;
    target = beam->target.object;
    if (target == object_pool.player)
        matrix_apply_transposed(&target->rot, offset, output);
    else
        ApplyMatrixLV(&target->rot, offset, output);
    target = beam->target.object;
    output->vx += target->motion.coords[0];
    target = beam->target.object;
    output->vy += target->motion.coords[1];
    target = beam->target.object;
    output->vz += target->motion.coords[2];
}

static void beam_draw_segs(const SHIP_BEAM *beam, const VECTOR *start, const VECTOR *step, sint32 seg_count, const VECTOR *cross, uint32 phase)
{
    uint32 inc[3], cur[3], next[3], scaled_start[3], scaled_end[3], n[3], thin[3], wide[3];
    uint32 seg_idx = 0, has_visible_seg = 0, axis, coord, high_bits, remaining_segs, mag, shift, mask, width, state, pulse_idx, pulse_delta, s, width_product, wave, center_color, edge_color;
    BEAM_PROJECTION start_proj, end_proj;
    FUNCTION_MARKER(0x800CD5F0, "GAME.OVL");
    inc[0] = step->vx;
    inc[1] = step->vy;
    inc[2] = step->vz;
    cur[0] = start->vx;
    cur[1] = start->vy;
    cur[2] = start->vz;
    do
    {
        for (axis = 0; axis < 3; ++axis)
        {
            next[axis] = math_add_checked(cur[axis], inc[axis], 0x800CD660 + axis * 4);
        }
        mask = 0;
        for (axis = 0; axis < 6; ++axis)
        {
            static const uint32 negate_pc[6] = {0x800CD68C, 0x800CD698, 0x800CD6A8, 0x800CD6B8, 0x800CD6C8, 0x800CD6D8};
            coord = axis < 3 ? cur[axis] : next[axis - 3];
            mag = (sint32)coord > 0 ? coord : math_subtract_checked(0, coord, negate_pc[axis]);
            mask |= mag;
        }
        shift = 0;
        high_bits = mask >> 14;
        if (high_bits != 0)
        {
            do
            {
                high_bits = (sint32)high_bits >> 1;
                shift = math_add_checked(shift, 1, 0x800CD6F0);
            } while ((sint32)high_bits > 0);
        }
        scaled_start[0] = (sint32)cur[0] >> (shift & 31);
        scaled_end[0] = (sint32)next[0] >> (shift & 31);
        scaled_start[1] = (sint32)cur[1] >> (shift & 31);
        scaled_end[1] = (sint32)next[1] >> (shift & 31);
        scaled_start[2] = (sint32)cur[2] >> (shift & 31);
        scaled_end[2] = (sint32)next[2] >> (shift & 31);
        if ((sint32)math_add_checked(shift, (uint32)-26, 0x800CD714) > 0)
            return;
        width = beam->core_width;
        n[0] = cross->vx;
        n[1] = cross->vy;
        n[2] = cross->vz;
        state = (sint32)(sint16)beam->state;
        pulse_idx = beam->pulse_step;
        state = math_add_checked(state, (uint32)-2, 0x800CD740);
        pulse_idx = math_add_checked(pulse_idx, (uint32)-2, 0x800CD748);
        if (state == 0)
        {
            pulse_delta = math_subtract_checked(seg_idx, pulse_idx, 0x800CD74C);
            pulse_idx = math_add_checked(pulse_idx, (uint32)-3, 0x800CD754);
            if (pulse_delta == 0)
                width = math_add_checked(width, 1500, 0x800CD760);
        }
        width_product = n[0] * width;
        s = render_s_table[phase & 0xFFF];
        shift = math_add_checked(shift, 12, 0x800CD7A0);
        thin[0] = (sint32)width_product >> (shift & 31);
        thin[1] = (sint32)(n[1] * width) >> (shift & 31);
        thin[2] = (sint32)(n[2] * width) >> (shift & 31);
        s = (sint32)s >> 11;
        shift = math_add_checked(shift, (uint32)-12, 0x800CD7D0);
        wave = s * 950;
        if ((sint32)wave <= 0)
            wave = math_subtract_checked(0, wave, 0x800CD7EC);
        width = beam->halo_width;
        width = math_add_checked(width, wave, 0x800CD7F8);
        width_product = n[0] * width;
        shift = math_add_checked(shift, 12, 0x800CD810);
        wide[0] = (sint32)width_product >> (shift & 31);
        width_product = n[1] * width;
        phase = math_subtract_checked(phase, 256, 0x800CD830);
        wide[1] = (sint32)width_product >> (shift & 31);
        wide[2] = (sint32)(n[2] * width) >> (shift & 31);
        shift = math_add_checked(shift, (uint32)-12, 0x800CD84C);
        if (has_visible_seg == 0)
        {
            beam_project_section(scaled_start, thin, wide, shift, 0x800CD86C, 0x800CD88C, 0x800CD910, 0x800CD924, 0x800CD964, &start_proj);
        }
        else
        {
            start_proj = end_proj;
        }
        beam_project_section(scaled_end, thin, wide, shift, 0x800CD9FC, 0x800CDA1C, 0x800CDAA4, 0x800CDAB8, 0x800CDAF8, &end_proj);
        if ((start_proj.flags & (uint32)end_proj.flags & 0x80460000) == 0 && (sint32)start_proj.weighted_depth > 0 && (sint32)end_proj.weighted_depth > 0)
        {
            center_color = beam->core_color;
            edge_color = beam->core_edge;
            beam_emit_quad(start_proj.scr[0], end_proj.scr[0], start_proj.scr[1], end_proj.scr[1], seg_idx, seg_count, center_color, edge_color, start_proj.weighted_depth, 0x800CDBD0);
            if (hd_active())
                hd_polygon(LAYER_EFFECT, start_proj.projected[0], end_proj.projected[0], start_proj.projected[seg_idx ? 1 : 0], end_proj.projected[seg_idx + 1 == seg_count ? 0 : 1]);
            beam_emit_quad(start_proj.scr[0], end_proj.scr[0], start_proj.scr[2], end_proj.scr[2], seg_idx, seg_count, center_color, edge_color, start_proj.weighted_depth, 0x800CDD10);
            if (hd_active())
                hd_polygon(LAYER_EFFECT, start_proj.projected[0], end_proj.projected[0], start_proj.projected[seg_idx ? 2 : 0], end_proj.projected[seg_idx + 1 == seg_count ? 0 : 2]);
            center_color = beam->halo_color;
            edge_color = beam->halo_edge;
            beam_emit_quad(start_proj.scr[0], end_proj.scr[0], start_proj.outer_plus, end_proj.outer_plus, seg_idx, seg_count, center_color, edge_color, end_proj.weighted_depth, 0x800CDE58);
            if (hd_active())
                hd_polygon(LAYER_EFFECT, start_proj.projected[0], end_proj.projected[0], start_proj.projected[seg_idx ? 3 : 0], end_proj.projected[seg_idx + 1 == seg_count ? 0 : 3]);
            beam_emit_quad(start_proj.scr[0], end_proj.scr[0], start_proj.outer_minus, end_proj.outer_minus, seg_idx, seg_count, center_color, edge_color, end_proj.weighted_depth, 0x800CDF98);
            if (hd_active())
                hd_polygon(LAYER_EFFECT, start_proj.projected[0], end_proj.projected[0], start_proj.projected[seg_idx ? 4 : 0], end_proj.projected[seg_idx + 1 == seg_count ? 0 : 4]);
            has_visible_seg = 1;
        }
        cur[0] = next[0];
        cur[1] = next[1];
        cur[2] = next[2];
        seg_idx = math_add_checked(seg_idx, 1, 0x800CE0BC);
        remaining_segs = math_subtract_checked(seg_count, seg_idx, 0x800CE0C0);
    } while ((sint32)remaining_segs > 0);
}

static uint32 beam_apply_contact(GAME_OBJECT *object, SHIP_BEAM *beam, const VECTOR *step)
{
    VECTOR impact;
    GAME_OBJECT *target, *player, *src;
    uint32 shield_left, hull_left, initial_hull, seed, shift;
    uint32 dx, dy, remaining_damage;
    FUNCTION_MARKER(0x80085144, "GAME.OVL");
    target = beam->target.object;
    player = object_pool.player;
    initial_hull = target->hull;
    impact.vx = ((uint32)beam->pulse.vx) + (((uint32)step->vx) << 1);
    impact.vy = (uint32)beam->pulse.vy + (((uint32)step->vy) << 1);
    impact.vz = (uint32)beam->pulse.vz + (((uint32)step->vz) << 1);
    if (target != player)
    {
        seed = random_streams.scene_seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        shift = object->render.scale_shift;
        random_streams.scene_seed = seed;
        game_emit_sized_fragment_flash(&beam->pulse, ((seed & 127) + 256) << (shift & 31));
    }
    else
    {
        game_set_scr_tint(230, 0, 0);
        game_apply_player_damage(7, &impact);
        player = object_pool.player;
        player->motion.vel.coords[0] += (uint32)step->vx << 3;
        player->motion.vel.coords[1] += (uint32)step->vy << 3;
        player->motion.vel.coords[2] += (uint32)step->vz << 3;
        sound_play_at_listener(&player->motion.pos, 4, camera_state.active);
    }
    sound_play_sample(4);
    src = beam->src.object;
    dx = (sint32)(src->motion.coords[0] - beam->pulse.vx) >> 2;
    src = beam->src.object;
    dy = (sint32)(src->motion.coords[1] - beam->pulse.vy) >> 2;
    src = beam->src.object;
    game_emit_narrow_particles(20, beam->pulse.vx, beam->pulse.vy, beam->pulse.vz, dx, dy, ((uint32)((sint32)(src->motion.coords[2] - beam->pulse.vz) >> 2)));
    src = beam->src.object;
    if ((src->flags & 0x01000000) != 0)
        goto contact_complete;
    if ((src->flags & 0x02000000) != 0 && src->beam_target.object == target)
    {
        if ((sint32)initial_hull > 0)
        {
            target->shield = 0xFFFFFFFF;
            target->hull = 0xFFFFFFFF;
            goto contact_destroy;
        }
        goto contact_complete;
    }
    src = beam->src.object;
    if ((sint32)src->flags < 0)
    {
        game_apply_sensor_damage(target, beam->damage);
        goto contact_complete;
    }
    remaining_damage = beam->damage;
    if ((sint32)target->shield > 0)
    {
        remaining_damage = beam->damage - target->shield;
        shield_left = target->shield - beam->damage;
        target->shield = shield_left;
        if ((sint32)shield_left < 0)
            target->shield = 0;
    }
    if ((sint32)remaining_damage <= 0)
        goto contact_complete;
    hull_left = target->hull - remaining_damage;
    target->hull = hull_left;
    if ((sint32)hull_left > 0 || (sint32)initial_hull <= 0)
        goto contact_complete;
contact_destroy:
    stats_log_destruction(target, 0, 0);
    object_invoke(target->on_death, target);
contact_complete:
    beam->pulse_step = 1;
    beam->contact = (uint16)0;
    return 1;
}

static uint32 beam_release(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x80083F24, "GAME.OVL");
    heap_free(object->beam.reservation);
    return object_mark_for_removal(object);
}

static void beam_update(GAME_OBJECT *object)
{
    VECTOR beam_start, target_point, sweep_end, difference, step, camera_relative, camera_dir, step_dir, cross, sound_pos;
    SHIP_BEAM *beam;
    VECTOR *offset;
    GAME_OBJECT *src, *target;
    uint32 pulse_coord, next_pulse_step, camera_z, state, phase, beam_len, camera_distance, step_len, seg_count, signed_seg_count;
    OBJECT_MOTION *camera;
    uint32 sweep_step, extended_segs, retracted_segs, skipped_segs, pulse_offset, draw_count, seed, shift, x, y, z, dx, dy;
    FUNCTION_MARKER(0x80083F5C, "GAME.OVL");
    beam = &object->beam;
    src = beam->src.object;
    if (src->kind == 0)
        goto link_remove;
    target = beam->target.object;
    if (target->kind == 0)
        goto link_remove;
    src = beam->src.object;
    phase = (frame_number + (frame_number << 2)) << 6;
    ApplyMatrixLV(&src->rot, &beam->origin, &beam_start);
    src = beam->src.object;
    beam_start.vx += src->motion.coords[0];
    src = beam->src.object;
    beam_start.vy += src->motion.coords[1];
    src = beam->src.object;
    beam_start.vz += src->motion.coords[2];
    offset = (sint16)beam->state == 3 ? &beam->target_end : &beam->target_start;
    beam_transform_target(beam, offset, &target_point);
    if ((sint16)beam->state == 2)
    {
        beam_transform_target(beam, &beam->target_end, &sweep_end);
        target_point.vx = (uint32)target_point.vx + ((uint32)((sint32)((uint32)sweep_end.vx - (uint32)target_point.vx) >> 5)) * ((uint32)(sint32)(sint16)beam->interpolation);
        target_point.vy = (uint32)target_point.vy + ((uint32)((sint32)((uint32)sweep_end.vy - (uint32)target_point.vy) >> 5)) * ((uint32)(sint32)(sint16)beam->interpolation);
        target_point.vz = (uint32)target_point.vz + ((uint32)((sint32)((uint32)sweep_end.vz - (uint32)target_point.vz) >> 5)) * ((uint32)(sint32)(sint16)beam->interpolation);
        sweep_step = beam->interpolation + 1;
        beam->interpolation = (uint16)sweep_step;
        if ((sint16)sweep_step >= 32)
        {
            beam->state = (uint16)3;
            beam->seg = (uint16)1;
        }
    }
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    state = (sint32)(sint16)beam->state;
    if (state != 3)
    {
        game_emit_radial_effect(beam_start.vx, beam_start.vy, beam_start.vz, 2048, 0x808080);
        game_emit_radial_effect(beam_start.vx, beam_start.vy, beam_start.vz, 4096, 0xFF0000);
        state = (sint32)(sint16)beam->state;
    }
    if (state != 1)
    {
        game_emit_radial_effect(target_point.vx, target_point.vy, target_point.vz, 1024, 0x808080);
        game_emit_radial_effect(target_point.vx, target_point.vy, target_point.vz, 2048, 255);
    }
    difference.vx = (uint32)target_point.vx - (uint32)beam_start.vx;
    difference.vy = (uint32)target_point.vy - (uint32)beam_start.vy;
    difference.vz = (uint32)target_point.vz - (uint32)beam_start.vz;
    beam_len = vector_len_approx(difference.vx, difference.vy, difference.vz);
    seg_count = math_divide_mips(beam_len, beam->seg_len) + 1;
    signed_seg_count = (sint32)(sint16)seg_count;
    step.vx = math_divide_mips(difference.vx, signed_seg_count);
    step.vy = math_divide_mips(difference.vy, signed_seg_count);
    step.vz = math_divide_mips(difference.vz, signed_seg_count);
    beam->len = beam_len;
    camera = camera_state.active;
    camera_relative.vx = beam_start.vx - camera->coords[0];
    camera_relative.vy = beam_start.vy - camera->coords[1];
    camera_relative.vz = beam_start.vz - camera->coords[2];
    camera_distance = vector_len_approx(camera_relative.vx, camera_relative.vy, camera_relative.vz);
    camera_dir.vx = math_divide_mips((uint32)camera_relative.vx << 12, camera_distance);
    camera_dir.vy = math_divide_mips((uint32)camera_relative.vy << 12, camera_distance);
    camera_dir.vz = math_divide_mips((uint32)camera_relative.vz << 12, camera_distance);
    step_len = vector_len_approx(step.vx, step.vy, step.vz);
    step_dir.vx = math_divide_mips((uint32)step.vx << 12, step_len);
    step_dir.vy = math_divide_mips((uint32)step.vy << 12, step_len);
    step_dir.vz = math_divide_mips((uint32)step.vz << 12, step_len);
    OuterProduct12(&camera_dir, &step_dir, &cross);
    if ((sint16)beam->state == 2)
    {
        pulse_coord = step.vx;
        pulse_offset = pulse_coord * beam->pulse_step;
        pulse_coord = (uint32)beam_start.vx - (uint32)((sint32)pulse_coord >> 1);
        beam->pulse.vx = pulse_coord + pulse_offset;
        pulse_coord = step.vy;
        pulse_offset = pulse_coord * beam->pulse_step;
        pulse_coord = (uint32)beam_start.vy - (uint32)((sint32)pulse_coord >> 1);
        beam->pulse.vy = pulse_coord + pulse_offset;
        pulse_coord = step.vz;
        pulse_offset = pulse_coord * beam->pulse_step;
        pulse_coord = (uint32)beam_start.vz - (uint32)((sint32)pulse_coord >> 1);
        beam->pulse.vz = pulse_coord + pulse_offset;
        glow_draw_radial(&beam->pulse, 60000, 0x30FFFF, 1);
        glow_draw_radial(&beam->pulse, 200000, 0x6060FF, 1);
        if ((sint16)beam->contact != 0)
        {
            beam_apply_contact(object, beam, &step);
        }
        else
        {
            next_pulse_step = beam->pulse_step + 2;
            beam->pulse_step = next_pulse_step;
            if ((sint32)next_pulse_step >= (sint32)signed_seg_count)
            {
                beam->pulse_step = signed_seg_count;
                beam->contact = (uint16)1;
            }
        }
    }
    camera = camera_state.active;
    beam_start.vx -= camera->coords[0];
    beam_start.vy -= camera->coords[1];
    camera_z = camera->coords[2];
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    beam_start.vz -= camera_z;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    state = (sint32)(sint16)beam->state;
    draw_count = seg_count;
    if (state == 1)
    {
        extended_segs = beam->seg + 4;
        beam->seg = (uint16)extended_segs;
        if ((sint16)extended_segs < (sint16)seg_count)
        {
            draw_count = extended_segs;
        }
        else
        {
            seed = random_streams.scene_seed;
            seed = (sint32)seed >> 1 ^ seed << 3;
            shift = object->render.scale_shift;
            random_streams.scene_seed = seed;
            game_emit_sized_fragment_flash(&target_point, ((seed & 127) + 350) << (shift & 31));
            sound_play_sample(4);
            beam->seg = (uint16)seg_count;
            beam->state = (uint16)2;
            beam->interpolation = (uint16)0;
        }
    }
    else if (state == 3)
    {
        retracted_segs = beam->seg + 4;
        beam->seg = (uint16)retracted_segs;
        skipped_segs = (sint32)(sint16)retracted_segs;
        if ((sint32)skipped_segs >= ((sint16)seg_count))
        {
            object_invoke(object->remove, object);
            sound_set_voice_volume(sound_scene.effect_voice[6], 0);
            return;
        }
        beam_start.vx += step.vx * skipped_segs;
        beam_start.vy = (uint32)beam_start.vy + (uint32)step.vy * ((uint32)(sint32)(sint16)beam->seg);
        beam_start.vz = (uint32)beam_start.vz + (uint32)step.vz * ((uint32)(sint32)(sint16)beam->seg);
        draw_count -= beam->seg;
    }
    target = beam->target.object;
    src = beam->src.object;
    x = target->motion.coords[0];
    camera = camera_state.active;
    x = (sint32)(x + src->motion.coords[0]) >> 1;
    sound_pos.vx = x + camera->coords[0];
    target = beam->target.object;
    src = beam->src.object;
    y = target->motion.coords[1];
    y = (sint32)(y + src->motion.coords[1]) >> 1;
    sound_pos.vy = y + camera->coords[1];
    target = beam->target.object;
    src = beam->src.object;
    z = target->motion.coords[2];
    z = (sint32)(z + src->motion.coords[2]) >> 1;
    sound_pos.vz = z + camera->coords[2];
    beam_draw_segs(beam, &beam_start, &step, (sint32)(sint16)draw_count, &cross, phase);
    if ((sint16)beam->state == 2 && (frame_number & 1) != 0)
    {
        src = beam->src.object;
        dx = (sint32)(src->motion.coords[0] - target_point.vx) >> 2;
        src = beam->src.object;
        dy = (sint32)(src->motion.coords[1] - target_point.vy) >> 2;
        src = beam->src.object;
        game_emit_narrow_particles(2, target_point.vx, target_point.vy, target_point.vz, dx, dy, ((uint32)((sint32)(src->motion.coords[2] - target_point.vz) >> 2)));
    }
    sound_update_link(&sound_pos);
    return;
link_remove:
    object_invoke(object->remove, object);
}

static uint32 beam_create(GAME_OBJECT *src, GAME_OBJECT *target, const VECTOR *origin, const VECTOR *start_offset, const VECTOR *end_offset)
{
    SHIP_BEAM *beam;
    GAME_OBJECT *object;
    uint32 hit_damage, core_rgb, outer_width, chosen_seg_len, start_adjust, oy;
    GAME_OBJECT *player;
    uint32 end_y, delta_z, halo_color;
    sint32 src_distance, target_distance;
    FUNCTION_MARKER(0x80083BA8, "GAME.OVL");
    object = object_create(0, 0, 0, 0, 0);
    object->update = (OBJECT_CALLBACK){beam_update, NULL, NULL};
    object->action_state = 0;
    object->remove = (OBJECT_CALLBACK){NULL, beam_release, NULL};
    object->render.scale_shift = src->render.scale_shift;
    beam = &object->beam;
    beam->reservation = heap_alloc_back(0x7C);
    if ((sint32)src->flags < 0)
        hit_damage = damage_profiles[DAMAGE_BEAM].sensor;
    else if ((src->flags & 0x08000000) != 0)
        hit_damage = damage_profiles[DAMAGE_BEAM_SC].hull;
    else
        hit_damage = damage_profiles[DAMAGE_BEAM].hull;
    beam->damage = (sint16)hit_damage;
    beam->src.object = src;
    beam->src.generation = src->generation;
    beam->target.object = target;
    beam->target.generation = target->generation;
    beam->origin.vx = (uint32)origin->vx;
    beam->origin.vy = (uint32)origin->vy;
    beam->origin.vz = (uint32)origin->vz;
    start_adjust = (sint32)(((uint32)origin->vx) + (uint32)start_offset->vx) >> 7;
    beam->target_start.vx = start_offset->vx - start_adjust;
    beam->target_start.vy = start_offset->vy - start_adjust;
    beam->target_start.vz = start_offset->vz - start_adjust;
    oy = origin->vy;
    delta_z = (sint32)(((uint32)origin->vz) - ((uint32)end_offset->vz)) >> 7;
    end_y = end_offset->vy;
    beam->target_end.vx = (uint32)end_offset->vx - ((uint32)((sint32)(((uint32)origin->vx) - (uint32)end_offset->vx) >> 7));
    beam->target_end.vy = ((uint32)end_offset->vy) - ((uint32)((sint32)(oy - end_y) >> 7));
    beam->target_end.vz = end_offset->vz - delta_z;
    beam->pulse_step = 1;
    beam->contact = (uint16)0;
    beam->state = (uint16)1;
    beam->seg = (uint16)1;
    if (target != object_pool.player && (sint32)src->flags < 0 && target != src->beam_target.object)
    {
        beam->core_color = 255;
        beam->core_edge = 0x202020;
        halo_color = 0x226464;
    }
    else
    {
        if (src->kind == 3)
        {
            core_rgb = 0xDDDDDD;
            halo_color = 0xFFAA22;
        }
        else
        {
            core_rgb = 0xFFFFFF;
            halo_color = 0x44FF44;
        }
        beam->core_color = core_rgb;
        beam->core_edge = 0;
    }
    beam->halo_color = halo_color;
    beam->halo_edge = 0;
    if (target == object_pool.player)
    {
        beam->core_width = 12000;
        outer_width = 60000;
    }
    else
    {
        beam->core_width = 1000;
        outer_width = 5000;
    }
    beam->halo_width = outer_width;
    player = object_pool.player;
    src_distance = vector_len_approx((sint32)(src->motion.coords[0] - player->motion.coords[0]), (sint32)(src->motion.coords[1] - player->motion.coords[1]), (sint32)(src->motion.coords[2] - player->motion.coords[2]));
    target_geometry.distance = src_distance;
    chosen_seg_len = 22000;
    if (src_distance <= 750000)
    {
        player = object_pool.player;
        if (target == player)
        {
            if (src_distance <= 249999)
                chosen_seg_len = 6000;
            else if (src_distance > 339999)
                chosen_seg_len = 20000;
            else
                chosen_seg_len = 12000;
        }
        else
        {
            target_distance = vector_len_approx((sint32)(target->motion.coords[0] - player->motion.coords[0]), (sint32)(target->motion.coords[1] - player->motion.coords[1]), (sint32)(target->motion.coords[2] - player->motion.coords[2]));
            target_geometry.distance = target_distance;
            if (target_distance <= 750000)
                chosen_seg_len = 14200;
        }
    }
    beam->seg_len = (sint16)chosen_seg_len;
    return chosen_seg_len;
}

static sint32 beam_choose_target_offsets(GAME_OBJECT *surface, GAME_OBJECT *emitter, VECTOR *start_offset, VECTOR *end_offset)
{
    VECTOR to_emitter, local_emitter;
    const MODEL_VERTEX_GRID *grid;
    uint32 model_idx, axis, scale, shift, coords[3];
    uint32 axial_coord, atan_y, atan_x, half_extent, row_numerator, vertex_idx, grid_step, row, column;
    const MODEL_GEOMETRY *mesh;
    const SVECTOR *vertex;
    uint32 sweep_axis, frame;
    sint32 end_z;
    FUNCTION_MARKER(0x80084D60, "GAME.OVL");
    model_idx = surface->model_idx;
    to_emitter.vx = emitter->motion.coords[0] - surface->motion.coords[0];
    XASSERT(model_idx < MODEL_CAPACITY);
    grid = &model_table.recs[model_idx].grid;
    XASSERT(grid->reservation != 0);
    to_emitter.vy = emitter->motion.coords[1] - surface->motion.coords[1];
    to_emitter.vz = emitter->motion.coords[2] - surface->motion.coords[2];
    matrix_apply_transposed(&surface->rot, &to_emitter, &local_emitter);
    scale = surface->render.scale_shift;
    coords[0] = local_emitter.vx;
    coords[1] = local_emitter.vy;
    coords[2] = local_emitter.vz;
    if ((sint32)scale > 0)
    {
        coords[0] = (sint32)coords[0] >> (scale & 31);
        for (axis = 1; axis < 3; ++axis)
        {
            scale = surface->render.scale_shift;
            coords[axis] = (sint32)coords[axis] >> (scale & 31);
        }
    }
    else if ((sint32)scale < 0)
    {
        coords[0] <<= (0 - scale) & 31;
        for (axis = 1; axis < 3; ++axis)
        {
            shift = (sint32)surface->render.scale_shift < 0 ? 0 - surface->render.scale_shift : surface->render.scale_shift;
            coords[axis] <<= shift & 31;
        }
    }
    axis = grid->axis;
    if (axis == 0)
    {
        axial_coord = coords[0];
        atan_x = coords[1];
        atan_y = coords[2];
    }
    else if (axis == 1)
    {
        axial_coord = coords[1];
        atan_x = coords[0];
        atan_y = coords[2];
    }
    else
    {
        axial_coord = coords[2];
        atan_x = coords[1];
        atan_y = coords[0];
    }
    half_extent = (sint32)grid->extent >> 1;
    row = 0;
    if ((sint32)((uint32)((sint32)(0 - grid->extent) >> 1)) < (sint32)axial_coord)
    {
        row = 15;
        if ((sint32)axial_coord < (sint32)half_extent)
        {
            row_numerator = half_extent;
            if ((sint32)axial_coord < 0)
            {
                row_numerator = 0 - half_extent - axial_coord;
                if ((sint32)row_numerator < 0)
                    row_numerator = 0 - row_numerator;
            }
            else if ((sint32)axial_coord > 0)
            {
                row_numerator = half_extent + axial_coord;
            }
            row_numerator <<= 4;
            row = math_divide_mips(row_numerator, grid->extent);
            if ((sint32)row >= 16)
                row = 15;
            if ((sint32)row < 0)
                row = 0;
        }
    }
    column = ratan2((sint32)atan_y, (sint32)atan_x) >> 8;
    if ((sint32)column < 0)
        column += 15;
    model_idx = surface->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    mesh = &model_table.recs[model_idx].mesh;
    XASSERT(row < 16 && column < 16);
    vertex_idx = grid->vertex[row][column];
    XASSERT(vertex_idx < mesh->vertex_count);
    vertex = &mesh->vertices[vertex_idx];
    start_offset->vx = vertex->vx;
    start_offset->vy = vertex->vy;
    start_offset->vz = vertex->vz;
    sweep_axis = random_between(0, 2) & 255;
    frame = frame_number;
    if (sweep_axis == 0)
    {
        column += (frame & 3) != 0 ? -7 : 7;
    }
    else if (sweep_axis == 1)
    {
        row += (frame & 3) != 0 ? -7 : 7;
    }
    else
    {
        grid_step = (frame & 3) != 0 ? -7 : 7;
        row += grid_step;
        column += grid_step;
    }
    if ((sint32)column < 0)
        column += 15;
    if ((sint32)column >= 16)
        column -= 15;
    if ((sint32)row < 0)
        row += 15;
    if ((sint32)row >= 16)
        row -= 15;
    XASSERT(row < 16 && column < 16);
    vertex_idx = grid->vertex[row][column];
    XASSERT(vertex_idx < mesh->vertex_count);
    vertex = &mesh->vertices[vertex_idx];
    end_offset->vx = vertex->vx;
    end_offset->vy = vertex->vy;
    end_z = vertex->vz;
    end_offset->vz = end_z;
    return end_z;
}

void beam_update_auto_fire(GAME_OBJECT *object)
{
    VECTOR origin, start_offset, end_offset;
    SHIP_SYSTEMS *systems;
    GAME_OBJECT *target, *player;
    uint32 target_slot;
    uint32 src_model, target_model, src_radius, src_scale;
    uint32 range_limit, target_distance, player_distance;
    sint32 delay;
    FUNCTION_MARKER(0x800A6C18, "GAME.OVL");
    target = object->target.object;
    if (target == object_pool.player)
    {
        if ((uint32)object_pool.player_side == 3 && object->kind == 3 || (uint32)object_pool.player_side == 1 && object->kind == 1)
        {
            if ((object->flags & 0x10000000) == 0)
                return;
        }
    }
    systems = &object->systems;
    for (target_slot = 0; target_slot < 2; ++target_slot)
    {
        if (target_slot != 0)
            target = object->beam_target.object;
        if (target == NULL)
            continue;
        if ((target->flags & 16) == 0 || target->kind == 0)
            continue;
        if (systems->link_enabled == 0 || systems->link_ready == 0)
            continue;
        if ((uint32)target->generation != (uint32)(target_slot == 0 ? object->target.generation : object->beam_target.generation) || (target->flags & 0x8000) != 0)
            continue;
        target_distance = vector_len_approx((sint32)(target->motion.coords[0] - object->motion.coords[0]), (sint32)(target->motion.coords[1] - object->motion.coords[1]), (sint32)(target->motion.coords[2] - object->motion.coords[2]));
        src_model = object->model_idx;
        target_model = target->model_idx;
        XASSERT(src_model < MODEL_CAPACITY);
        src_radius = model_table.recs[src_model].radius;
        src_scale = object->render.scale_shift;
        XASSERT(target_model < MODEL_CAPACITY);
        range_limit = (model_table.recs[target_model].radius << (target->render.scale_shift & 31)) + (target_slot == 0 ? 140000 : 180000);
        range_limit += src_radius << (src_scale & 31);
        if ((sint32)target_distance >= (sint32)range_limit)
            continue;
        weapons_get_mount_offset(object, target, &origin);
        origin.vx = (uint32)origin.vx << (object->render.scale_shift & 31);
        origin.vy = (uint32)origin.vy << (object->render.scale_shift & 31);
        origin.vz = (uint32)origin.vz << (object->render.scale_shift & 31);
        beam_choose_target_offsets(target, object, &start_offset, &end_offset);
        if ((sint32)target->render.scale_shift > 0)
        {
            start_offset.vx = (uint32)start_offset.vx << (target->render.scale_shift & 31);
            start_offset.vy = (uint32)start_offset.vy << (target->render.scale_shift & 31);
            start_offset.vz = (uint32)start_offset.vz << (target->render.scale_shift & 31);
            end_offset.vx = (uint32)end_offset.vx << (target->render.scale_shift & 31);
            end_offset.vy = (uint32)end_offset.vy << (target->render.scale_shift & 31);
            end_offset.vz = (uint32)end_offset.vz << (target->render.scale_shift & 31);
        }
        beam_create(object, target, &origin, &start_offset, &end_offset);
        delay = random_between(150, 300);
        systems->link_frame = frame_number + delay;
    }
    if (systems->grid.mode == 0)
        return;
    if (((uint32)object_pool.player_side) == object->kind && (object->flags & 0x10000000) == 0)
        return;
    player = object_pool.player;
    if ((sint32)player->stationary_ticks < 46 || (sint32)player->link_cooldown > 0 || god_mode != 0)
        return;
    if (object->spawn_frame + 120 >= frame_number)
        return;
    player_distance = vector_len_approx((sint32)(player->motion.coords[0] - object->motion.coords[0]), (sint32)(player->motion.coords[1] - object->motion.coords[1]), (sint32)(player->motion.coords[2] - object->motion.coords[2]));
    src_model = object->model_idx;
    XASSERT(src_model < MODEL_CAPACITY);
    if ((sint32)player_distance < (sint32)((model_table.recs[src_model].radius << (object->render.scale_shift & 31)) + 140000))
    {
        player = object_pool.player;
        if ((sint32)player->link_cooldown > 0)
            return;
        weapons_get_mount_offset(object, player, &origin);
        player = object_pool.player;
        start_offset.vy = 1000;
        end_offset.vy = 1000;
        start_offset.vz = 2000;
        end_offset.vz = 2000;
        end_offset.vx = 0;
        start_offset.vx = 0;
        beam_create(object, player, &origin, &start_offset, &end_offset);
        player = object_pool.player;
        player->link_cooldown = 90;
    }
    else if ((sint32)player_distance > 500000)
    {
        player = object_pool.player;
        player->link_cooldown = 30;
    }
}

GAME_OBJECT *warp_create_planet_fire(GAME_OBJECT *object)
{
    GAME_OBJECT *fire;
    uint32 rock_idx, delta;
    FUNCTION_MARKER(0x800AB0FC, "GAME.OVL");
    rock_idx = planets.rock;
    if (rock_idx == 0xFFFFFFFF)
    {
        diagnostic_report(object->identifier, 0x80075DCC, 0x80075D4C);
        return NULL;
    }
    fire = object_create(0, planets.entries[rock_idx].pos.x, planets.entries[rock_idx].pos.y, planets.entries[rock_idx].pos.z, 0);
    object->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    fire->update = (OBJECT_CALLBACK){warp_update_planet_fire, NULL, NULL};
    fire->target.object = object;
    fire->target.generation = object->generation;
    fire->action_timer = 120;
    fire->action_state = 1;
    delta = object->motion.coords[0] - fire->motion.coords[0];
    fire->task_coords[0] = (uint32)(((sint32)(((sint64)(sint32)delta * 0x68DB8BAD) >> 32)) >> 12) - (uint32)((sint32)delta >> 31);
    delta = object->motion.coords[1] - fire->motion.coords[1];
    fire->task_coords[1] = (uint32)(((sint32)(((sint64)(sint32)delta * 0x68DB8BAD) >> 32)) >> 12) - (uint32)((sint32)delta >> 31);
    delta = object->motion.coords[2] - fire->motion.coords[2];
    fire->action.impact.radius = 0;
    fire->action.impact.phase = 0;
    fire->action.impact.phase_step = 1;
    fire->action.impact.scale = 16;
    fire->action.impact.distance = 0x07FFFFFF;
    fire->task_coords[2] = (uint32)(((sint32)(((sint64)(sint32)delta * 0x68DB8BAD) >> 32)) >> 12) - (uint32)((sint32)delta >> 31);
    return fire;
}

void beam_update_planet_attack(GAME_OBJECT *object)
{
    GAME_OBJECT *target;
    uint32 planet_idx, delta_x, delta_y, forward_y, delta_z, forward_z, ticks, phase, shift, impact_z;
    uint32 initial_beam;
    VECTOR target_dir, up, forward, beam_origin, spark_offset, target_delta;
    SVECTOR offset = {0};
    FUNCTION_MARKER(0x800ABA30, "GAME.OVL");
    planet_idx = object->action.beam_idx;
    XASSERT(planet_idx < PLANET_CAPACITY);
    target = planets.entries[planet_idx].object;
    delta_x = target->motion.coords[0] - object->motion.coords[0];
    delta_y = target->motion.coords[1];
    delta_y -= object->motion.coords[1];
    delta_z = target->motion.coords[2];
    delta_z -= object->motion.coords[2];
    for (;;)
    {
        if ((sint32)((sint32)delta_x < 0 ? 0 - delta_x : delta_x) < 16385)
        {
            if ((sint32)((sint32)delta_y < 0 ? 0 - delta_y : delta_y) < 16385)
            {
                if ((sint32)((sint32)delta_z < 0 ? 0 - delta_z : delta_z) < 16385)
                    break;
            }
        }
        delta_x = (sint32)delta_x >> 1;
        delta_y = (sint32)delta_y >> 1;
        delta_z = (sint32)delta_z >> 1;
    }
    target_dir.vx = delta_x;
    target_dir.vy = delta_y;
    target_dir.vz = delta_z;
    vector_normalize(&target_dir, &target_dir);
    up.vx = 0u - object->rot.m[0][1];
    up.vy = 0u - object->rot.m[1][1];
    up.vz = 0u - object->rot.m[2][1];
    forward_y = (uint32)object->rot.m[1][2] + ((sint32)(target_dir.vy - (uint32)object->rot.m[1][2]) >> 4);
    forward_z = (uint32)object->rot.m[2][2] + ((sint32)(target_dir.vz - (uint32)object->rot.m[2][2]) >> 4);
    forward.vx = (uint32)object->rot.m[0][2] + ((sint32)(target_dir.vx - (uint32)object->rot.m[0][2]) >> 4);
    forward.vy = forward_y;
    forward.vz = forward_z;
    if ((sint32)object->action_timer < -90 && (sint32)object->action.beam.phase < 129)
    {
        forward.vx = 0u - forward.vx;
        forward.vy = 0u - forward.vy;
        forward.vz = 0u - forward.vz;
        object_basis_from_vectors(&forward, &up, object);
        ENGINE_EFFECT glow = {0};
        glow.pos.vz = -1800;
        glow.width = 12000;
        glow.len = 50000;
        glow.intensity = 255;
        plume_draw(object, &glow, 1);
        forward.vx = 0u - forward.vx;
        forward.vz = 0u - forward.vz;
        forward.vy = 0u - forward.vy;
    }
    object_basis_from_vectors(&forward, &up, object);
    ticks = object->action_timer;
    object->motion.turn[0] = 0;
    object->motion.angles[OBJECT_YAW] = 0;
    object->motion.turn[1] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.turn[2] = 0;
    object->motion.angles[OBJECT_ROLL] = 0;
    --ticks;
    object->action_timer = ticks;
    initial_beam = (sint32)ticks >= -59;
    if (initial_beam || (sint32)ticks < -90)
    {
        offset.vx = 0;
        offset.vy = initial_beam ? 900 : 0;
        offset.vz = initial_beam ? 1600 : 2000;
        ApplyMatrix(&object->rot, &offset, &beam_origin);
        shift = ((sint32)object->render.scale_shift < 0 ? 0 - object->render.scale_shift : object->render.scale_shift) & 31;
        if ((sint32)object->render.scale_shift < 0)
        {
            beam_origin.vx >>= shift;
            beam_origin.vz >>= shift;
            beam_origin.vy >>= shift;
        }
        else if ((sint32)object->render.scale_shift > 0)
        {
            beam_origin.vx = (uint32)beam_origin.vx << shift;
            beam_origin.vz = (uint32)beam_origin.vz << shift;
            beam_origin.vy = (uint32)beam_origin.vy << shift;
        }
        beam_origin.vx += object->motion.coords[0];
        beam_origin.vy += object->motion.coords[1];
        beam_origin.vz += object->motion.coords[2];
        target_delta.vx = target->motion.coords[0] - beam_origin.vx;
        target_delta.vy = target->motion.coords[1] - beam_origin.vy;
        target_delta.vz = target->motion.coords[2] - beam_origin.vz;
        if (initial_beam)
        {
            beam_draw_planet_attack(&beam_origin, &target_delta, 0);
            spark_offset.vx = 0;
            spark_offset.vy = 0;
            spark_offset.vz = 2000;
            game_emit_object_spark(object, &spark_offset, 512, 0xFF2020);
            game_emit_object_spark(object, &spark_offset, 512, 0xFF2020);
            game_emit_object_spark(object, &spark_offset, 512, 0xFF2020);
        }
        else
        {
            object->action.beam.phase = ((sint32)object->action_timer < -149 ? object->action.beam.phase + 1 : 1);
            if (object->action.beam.phase == 2)
                game_set_scr_tint(64, 64, 64);
            phase = object->action.beam.phase;
            if (phase == 128)
            {
                game_flight.sequence.impact.x = target->motion.coords[0];
                game_flight.sequence.impact.y = target->motion.coords[1];
                impact_z = target->motion.coords[2];
                game_flight.sequence.effect_ticks = 1;
                game_flight.sequence.impact.z = impact_z;
                game_set_scr_tint(64, 64, 64);
                object_invoke(target->remove, target);
            }
            else if ((sint32)phase < 129)
            {
                beam_draw_planet_attack(&beam_origin, &target_delta, phase);
            }
        }
    }
    if ((sint32)object->action_timer < -30 && game_flight.sequence.control_mode == 0)
        flight_begin_beam_impact(object, target);
}

void beam_draw_planet_effect(GAME_OBJECT *object)
{
    VECTOR relative;
    MATRIX model_rot = {0}, tmp_rot = {0};
    OBJECT_MOTION *camera;
    GAME_OBJECT *target;
    uint32 planet_idx, control_mode, relative_x, aim_x, relative_y, aim_y, view_y, relative_z, aim_z, view_z, basis_component, z_shift, target_scale;
    uint32 extra_shift = 0, reduce, component_idx, next_component, phase;
    VECTOR forward, up, view_pos;
    SVECTOR angles = {0};
    FUNCTION_MARKER(0x800AC008, "GAME.OVL");
    planet_idx = object->action.beam_idx;
    control_mode = game_flight.sequence.control_mode;
    XASSERT(planet_idx < PLANET_CAPACITY);
    target = planets.entries[planet_idx].object;
    if (control_mode == 0)
        flight_begin_planet_effect(object, target);
    camera = camera_state.active;
    relative_x = target->motion.coords[0];
    relative_x -= camera->coords[0];
    relative.vx = relative_x;
    relative_y = target->motion.coords[1];
    relative_y -= camera->coords[1];
    relative.vy = relative_y;
    relative_z = target->motion.coords[2] - camera->coords[2];
    relative.vz = relative_z;
    target_scale = target->render.scale_shift;
    if ((sint32)target_scale > 0)
    {
        relative.vx = (sint32)relative_x >> (target->render.scale_shift & 31);
        relative.vy = (sint32)relative_y >> (target->render.scale_shift & 31);
        z_shift = target->render.scale_shift;
        mesh_draw_state.depth_shift = target_scale;
        relative.vz = (sint32)relative_z >> (z_shift & 31);
    }
    else
    {
        mesh_draw_state.depth_shift = 0;
    }
    if ((sint32)((sint32)(uint32)relative.vx < 0 ? 0u - relative.vx : (uint32)relative.vx) >= 16385)
        goto reduce_camera_vector;
    if ((sint32)((sint32)(uint32)relative.vy < 0 ? 0u - relative.vy : (uint32)relative.vy) >= 16385)
        goto reduce_camera_vector;
    if ((sint32)((sint32)(uint32)relative.vz < 0 ? 0u - relative.vz : (uint32)relative.vz) < 16385)
        goto camera_vector_ready;
reduce_camera_vector:
    do
    {
        relative_x = relative.vx >> 1;
        relative.vx = relative_x;
        relative_y = relative.vy;
        relative_z = relative.vz;
        relative_y = (sint32)relative_y >> 1;
        relative_z = (sint32)relative_z >> 1;
        relative.vy = relative_y;
        relative.vz = relative_z;
        ++extra_shift;
        reduce = (sint32)((sint32)relative_x < 0 ? 0 - relative_x : relative_x) >= 16385;
        if (!reduce)
        {
            reduce = (sint32)((sint32)relative_y < 0 ? 0 - relative_y : relative_y) >= 16385;
            if (!reduce)
            {
                reduce = (sint32)((sint32)relative_z < 0 ? 0 - relative_z : relative_z) >= 16385;
            }
        }
    } while (reduce);
camera_vector_ready:
    if ((sint32)object->render.scale_shift < 0)
    {
        extra_shift += (sint32)target->render.scale_shift < 0 ? 0 - target->render.scale_shift : target->render.scale_shift;
    }
    ApplyMatrixLV(&camera_state.view, &relative, &view_pos);
    aim_x = target->motion.coords[0];
    aim_x -= object->motion.coords[0];
    aim_y = target->motion.coords[1];
    aim_y -= object->motion.coords[1];
    aim_z = target->motion.coords[2];
    aim_z -= object->motion.coords[2];
    for (;;)
    {
        if ((sint32)((sint32)aim_x < 0 ? 0 - aim_x : aim_x) < 16385)
        {
            if ((sint32)((sint32)aim_y < 0 ? 0 - aim_y : aim_y) < 16385)
            {
                if ((sint32)((sint32)aim_z < 0 ? 0 - aim_z : aim_z) < 16385)
                    break;
            }
        }
        aim_x = (sint32)aim_x >> 1;
        aim_y = (sint32)aim_y >> 1;
        aim_z = (sint32)aim_z >> 1;
    }
    forward.vx = aim_x;
    forward.vy = aim_y;
    forward.vz = aim_z;
    up.vx = 0u - object->rot.m[0][1];
    up.vy = 0u - object->rot.m[1][1];
    up.vz = 0u - object->rot.m[2][1];
    matrix_basis_from_vectors(&forward, &up, &model_rot);
    angles.vx = 1024;
    angles.vy = 0;
    angles.vz = 32;
    basis_component = model_rot.m[0][0];
    for (component_idx = 0; component_idx < 9; ++component_idx)
    {
        if (component_idx < 8)
            next_component = model_rot.m[(component_idx + 1) / 3][(component_idx + 1) % 3];
        model_rot.m[component_idx / 3][component_idx % 3] = (sint16)((sint32)(basis_component * 5) >> 3);
        if (component_idx < 8)
            basis_component = next_component;
    }
    RotMatrix(&angles, &tmp_rot);
    MulMatrix0(&model_rot, &tmp_rot, &model_rot);
    phase = frame_number;
    angles.vx = 0;
    angles.vz = 0;
    angles.vy = (sint16)(phase << 1);
    RotMatrix(&angles, &tmp_rot);
    MulMatrix0(&model_rot, &tmp_rot, &model_rot);
    matrix_shift(&model_rot, &tmp_rot, extra_shift);
    MulMatrix0(&camera_state.view, &tmp_rot, &geometry_workspace.object_matrix);
    SetRotMatrix(&geometry_workspace.object_matrix);
    view_y = view_pos.vy;
    view_z = view_pos.vz;
    camera_state.render.t[0] = ((uint32)view_pos.vx);
    camera_state.render.t[1] = view_y;
    camera_state.render.t[2] = view_z;
    SetTransMatrix(&camera_state.render);
    beam_draw_field(game_flight.sequence.effect_ticks);
}

uint32 beam_init_curve_tables(void)
{
    uint32 idx, t, u, u_sq, t_sq;
    uint32 intensity, half_intensity, packed_color, mirror_idx;
    FUNCTION_MARKER(0x800CA100, "GAME.OVL");
    for (idx = 0; idx < 16; ++idx)
    {
        t = idx * 256 / 15;
        u = 256 - t;
        u_sq = (sint32)(u * u) >> 8;
        t_sq = (sint32)(t * t) >> 8;
        curve_tables.weights[idx][0] = (sint32)(u * u_sq) >> 8;
        curve_tables.weights[idx][1] = (sint32)(u_sq * (t * 3)) >> 8;
        curve_tables.weights[idx][2] = (sint32)(u * (t_sq * 3)) >> 8;
        curve_tables.weights[idx][3] = (sint32)(t_sq * t) >> 8;
    }
    for (idx = 0; idx < 8; ++idx)
    {
        intensity = (idx + 1) * 255;
        intensity = (sint32)intensity >> 5;
        if ((sint32)intensity >= 256)
            intensity = 255;
        mirror_idx = 15 - idx;
        half_intensity = (sint32)intensity >> 1;
        packed_color = (intensity << 8) + half_intensity;
        curve_tables.colors[0][idx] = packed_color;
        curve_tables.colors[0][mirror_idx] = packed_color;
        curve_tables.colors[1][idx] = half_intensity << 8;
        curve_tables.colors[1][mirror_idx] = half_intensity << 8;
    }
    return 0xF00;
}

void effects_free_payloads(void)
{
    uint32 reservation;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B14BC, "GAME.OVL");
    effect = effect_pool.active_head;
    while (effect != NULL)
    {
        reservation = effect->heap_reservation;
        if (reservation != 0)
            heap_free(reservation);
        effect = effect->next;
    }
}

static void effects_update_lines(EFFECT *effect)
{
    LINE_G2 *line;
    const uint32 *camera_coords;
    SVECTOR vertices[3];
    sint32 scr[3], depth[3], flags;
    OBJECT_MOTION *camera;
    uint32 head_world_x, prev_z, head_x, head_y, head_z, tail_x, tail_y, tail_z;
    uint32 abs_x, abs_y, abs_z, coord_shift, packet, color, ot_depth, lifetime;
    FUNCTION_MARKER(0x800B03E8, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    while (effect != NULL)
    {
        if ((sint16)effect->category != 0)
        {
            effect->pos.vx = ((uint32)effect->pos.vx) + ((uint32)effect->vel.vx);
            prev_z = effect->pos.vz;
            camera = camera_state.active;
            head_world_x = effect->pos.vx;
            effect->pos.vy = ((uint32)effect->pos.vy) + ((uint32)effect->vel.vy);
            effect->pos.vz = prev_z + effect->vel.vz;
            camera_coords = camera->coords;
            head_x = head_world_x - camera_coords[0];
            head_y = effect->pos.vy - camera_coords[1];
            head_z = effect->pos.vz - camera_coords[2];
            tail_x = head_x - effect->streak.x;
            tail_y = head_y - effect->streak.y;
            tail_z = head_z - effect->streak.z;
            abs_x = (sint32)head_x < 0 ? 0 - head_x : head_x;
            abs_y = (sint32)head_y < 0 ? 0 - head_y : head_y;
            abs_z = (sint32)head_z < 0 ? 0 - head_z : head_z;
            if ((sint32)abs_x <= 100000 && (sint32)abs_y <= 100000 && (sint32)abs_z <= 100000)
            {
                coord_shift = 0;
                while ((sint32)abs_x >= 16385 || (sint32)abs_y >= 16385 || (sint32)abs_z >= 16385)
                {
                    ++coord_shift;
                    head_x = (sint32)head_x >> 1;
                    head_y = (sint32)head_y >> 1;
                    head_z = (sint32)head_z >> 1;
                    tail_x = (sint32)tail_x >> 1;
                    tail_y = (sint32)tail_y >> 1;
                    tail_z = (sint32)tail_z >> 1;
                    abs_x = (sint32)head_x < 0 ? 0 - head_x : head_x;
                    abs_y = (sint32)head_y < 0 ? 0 - head_y : head_y;
                    abs_z = (sint32)head_z < 0 ? 0 - head_z : head_z;
                }
                vertices[0].vx = (sint16)head_x;
                vertices[0].vy = (sint16)head_y;
                vertices[0].vz = (sint16)head_z;
                vertices[1].vx = (sint16)tail_x;
                vertices[1].vy = (sint16)tail_y;
                vertices[1].vz = (sint16)tail_z;
                vertices[2].vx = (sint16)tail_x;
                vertices[2].vy = (sint16)tail_y;
                vertices[2].vz = (sint16)tail_z;
                gte_project3_full_depth(vertices, scr, depth, &flags);
                ot_depth = (uint32)(depth[2] >> 2) << (coord_shift + 2 & 31);
                if ((flags & 0xFFFF0000) == 0)
                {
                    packet = render_state.list->used;
                    color = effect->color;
                    render_state.list->used = packet + 20;
                    line = render_packet_at(render_state.list, packet, sizeof(*line));
                    line->p[0].rgbc.rgbc = color;
                    line->p[1].rgbc.rgbc = 0;
                    line->p[0].xy.xy = scr[0];
                    line->p[1].xy.xy = scr[2];
                    setLineG2(line);
                    setSemiTrans(line, 1);
                    render_insert_prim((sint32)ot_depth, line);
                    if (hd_active())
                    {
                        float x = (float)(sint32)((uint32)effect->pos.vx - camera_coords[0]), y = (float)(sint32)((uint32)effect->pos.vy - camera_coords[1]), z = (float)(sint32)((uint32)effect->pos.vz - camera_coords[2]);
                        HD_POINT head = hd_project_xyz(x, y, z), tail = hd_project_xyz(x - effect->streak.x, y - effect->streak.y, z - effect->streak.z);
                        hd_polygon(LAYER_EFFECT, head, tail, tail, tail);
                    }
                }
                if ((frame_number & 1) != 0)
                {
                    game_emit_drifting_particles(1, effect->pos.vx, effect->pos.vy, effect->pos.vz);
                }
            }
        }
        lifetime = effect->lifetime - 1;
        effect->lifetime = lifetime;
        if ((sint32)lifetime <= 0)
            effects_mark_for_removal(effect);
        effect = effect->next_of_type;
    }
}

static void effects_update_particles(EFFECT *effect)
{
    VECTOR pos, drift;
    uint32 seed, rng_x, rng_y, rng_z, prev_y, prev_z, vel_x, vel_z, lifetime;
    FUNCTION_MARKER(0x800B0748, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    while (effect != NULL)
    {
        if ((sint16)effect->category != 0)
        {
            effect->color = effect->alternate_color;
            effect->visible = (uint16)1;
            effect->alternate_color = effect->color;
            prev_y = effect->pos.vy;
            effect->pos.vx = ((uint32)effect->pos.vx) + ((uint32)effect->vel.vx);
            prev_z = effect->pos.vz;
            effect->pos.vy = prev_y + effect->vel.vy;
            vel_z = effect->vel.vz;
            pos.vx = effect->pos.vx;
            effect->pos.vz = prev_z + vel_z;
            seed = random_streams.scene_seed;
            pos.vy = effect->pos.vy;
            rng_x = (sint32)seed >> 1 ^ seed << 3;
            rng_y = (sint32)rng_x >> 1 ^ rng_x << 3;
            rng_z = (sint32)rng_y >> 1 ^ rng_y << 3;
            pos.vz = effect->pos.vz;
            vel_x = effect->vel.vx;
            random_streams.scene_seed = rng_x;
            random_streams.scene_seed = rng_y;
            random_streams.scene_seed = rng_z;
            drift.vx = (rng_x & 63) - 31 + ((sint32)vel_x >> 2);
            drift.vy = (rng_y & 63) - 31 + ((sint32)((uint32)effect->vel.vy) >> 2);
            drift.vz = (rng_z & 63) - 31 + ((sint32)((uint32)effect->vel.vz) >> 2);
            game_emit_radial_effect(pos.vx, pos.vy, pos.vz, 256, 0x402450);
            if ((frame_number & 1) != 0)
                game_emit_vector_effect(&pos, &drift, 0x400030, 512);
        }
        lifetime = effect->lifetime - 1;
        effect->lifetime = lifetime;
        if ((sint32)lifetime <= 0)
            effects_mark_for_removal(effect);
        effect = effect->next_of_type;
    }
}

static void effects_check_contacts(void)
{
    static const uint32 categories[4] = {3, 1, 6, 7};
    GAME_OBJECT *object;
    uint32 category_idx;
    EFFECT *effect;
    FUNCTION_MARKER(0x800B2194, "GAME.OVL");
    for (category_idx = 0; category_idx < 4; ++category_idx)
    {
        object = object_lookup(categories[category_idx]);
        while (object != NULL)
        {
            col_check_effects(effect_pool.active_head, object);
            object = object->category_next;
        }
    }
    effect = effect_pool.by_type[3];
    while (effect != NULL)
    {
        if ((effect->flags & 1u) != 0)
        {
            col_check_effect_pairs(effect, effect_pool.by_type[5]);
        }
        effect = effect->next_of_type;
    }
}

static void effects_expire_model(EFFECT *effect)
{
    GAME_OBJECT *player;
    sint32 category, player_distance;
    FUNCTION_MARKER(0x800B11B8, "GAME.OVL");
    category = (sint16)effect->category;
    if (category == 107)
    {
        active_fragments -= 1;
    }
    else if (category == 100)
    {
        player = object_pool.player;
        player_distance = vector_len_approx((sint32)(player->motion.coords[0] - effect->pos.vx), (sint32)(player->motion.coords[1] - effect->pos.vy), (sint32)(player->motion.coords[2] - effect->pos.vz));
        target_geometry.distance = player_distance;
        if (player_distance <= 200000)
            return;
        if ((sint32)effect->prev_distance >= player_distance)
        {
            effect->prev_distance = player_distance;
            effect->lifetime = 20;
            return;
        }
        active_fragments -= 1;
    }
    effects_mark_for_removal(effect);
}

static void effects_update_models(EFFECT *effect)
{
    MATRIX axis_rot, scaled_rot, yaw_pitch_rot, view_rot, model_rot, light_matrix;
    VECTOR relative, t;
    OBJECT_MOTION *camera;
    uint32 relative_x, abs_x, tx, prev_y, relative_y, abs_y, ty, prev_z, relative_z, abs_z, tz, camera_coord, lod_idx, base_idx, abs_scale, ticks_left, yaw, pitch, roll;
    const sint32 *detail_distances;
    uint32 lod_offset, scale_shift, restore_shift, extra_shift, cull_radius, half_width, half_height, depth, high_bits, horizontal_gap, vertical_gap;
    sint32 scale, max_distance;
    FUNCTION_MARKER(0x800B0994, "GAME.OVL");
    effect_pool.rendering = NULL;
    if (effect == NULL)
        return;
    while (effect != NULL)
    {
        prev_y = effect->pos.vy;
        effect->visible = (uint16)0;
        effect->pos.vx = ((uint32)effect->pos.vx) + ((uint32)effect->vel.vx);
        prev_z = effect->pos.vz;
        effect->pos.vy = prev_y + effect->vel.vy;
        effect->pos.vz = prev_z + effect->vel.vz;
        extra_shift = 0;
        yaw = effect->model.spin[0];
        pitch = effect->model.spin[1];
        roll = effect->model.spin[2];
        effect_pool.rendering = effect;
        lod_offset = 0;
        if (yaw == 0 && pitch == 0 && roll == 0)
            goto effect_camera_relative;
        if (yaw != 0)
        {
            if (pitch != 0)
            {
                matrix_rotate_y(&axis_rot, &effect->model.rot, 0 - yaw);
                if (roll != 0)
                {
                    matrix_rotate_x(&yaw_pitch_rot, &axis_rot, pitch);
                    matrix_rotate_z(&effect->model.rot, &yaw_pitch_rot, 0 - roll);
                }
                else
                {
                    matrix_rotate_x(&effect->model.rot, &axis_rot, pitch);
                }
            }
            else
            {
                matrix_rotate_y(&axis_rot, &effect->model.rot, 0 - yaw);
                if (roll != 0)
                {
                    matrix_rotate_z(&effect->model.rot, &axis_rot, 0 - roll);
                }
                else
                {
                    memcpy(effect->model.rot.m, axis_rot.m, sizeof(axis_rot.m));
                }
            }
        }
        else
        {
            if (pitch != 0)
            {
                matrix_rotate_x(&axis_rot, &effect->model.rot, pitch);
                if (roll != 0)
                {
                    matrix_rotate_z(&effect->model.rot, &axis_rot, 0 - roll);
                }
                else
                {
                    memcpy(effect->model.rot.m, axis_rot.m, sizeof(axis_rot.m));
                }
            }
            else
            {
                if (roll != 0)
                {
                    matrix_rotate_z(&axis_rot, &effect->model.rot, 0 - roll);
                    memcpy(effect->model.rot.m, axis_rot.m, sizeof(axis_rot.m));
                }
            }
        }
        effect->model.normalize_countdown = (sint16)((uint16)effect->model.normalize_countdown - 1u);
        if (effect->model.normalize_countdown <= 0)
        {
            matrix_normalize_rot(&effect->model.rot);
            effect->model.normalize_countdown = 150;
        }
    effect_camera_relative:
        hd_capture_effect(effect);
        camera = camera_state.active;
        relative_x = effect->pos.vx;
        camera_coord = camera->coords[0];
        mesh_draw_state.depth_mode = 0;
        mesh_draw_state.prim_flags = 0;
        mesh_draw_state.next_semitransparency = 0;
        mesh_draw_state.shade_flags = 0x808080;
        relative_x -= camera_coord;
        relative.vx = relative_x;
        relative_y = effect->pos.vy;
        camera_coord = camera->coords[1];
        if ((sint32)relative_x < 0)
            relative_x = 0 - relative_x;
        mesh_draw_state.cull_backfaces = 2;
        relative_y -= camera_coord;
        relative.vy = relative_y;
        relative_z = effect->pos.vz;
        camera_coord = camera->coords[2];
        if ((sint32)relative_y < 0)
            relative_y = 0 - relative_y;
        relative_z -= camera_coord;
        relative.vz = relative_z;
        if ((sint32)relative_z < 0)
            relative_z = 0 - relative_z;
        max_distance = relative_x;
        if (max_distance < (sint32)relative_y)
            max_distance = relative_y;
        if (max_distance < (sint32)relative_z)
            max_distance = relative_z;
        detail_distances = effect->model.detail_distances;
        if (detail_distances != NULL)
        {
            while (detail_distances[lod_offset] != -1 && detail_distances[lod_offset] < max_distance)
            {
                ++lod_offset;
            }
            if (detail_distances[lod_offset] == -1)
                goto effect_expiry;
            lod_idx = effect->model.base_idx + lod_offset;
            XASSERT(lod_idx < MODEL_CAPACITY);
            effect->model.mesh = &model_table.recs[lod_idx].mesh;
        }
        scale = (sint16)effect->scale;
        if (scale > 0)
        {
            relative.vx >>= (uint32)(sint16)effect->scale & 31;
            relative.vy >>= (uint32)(sint16)effect->scale & 31;
            scale_shift = (uint32)(sint16)effect->scale & 31;
            mesh_draw_state.depth_shift = scale;
            relative.vz >>= scale_shift;
        }
        else
        {
            mesh_draw_state.depth_shift = 0;
        }
        abs_x = relative.vx;
        abs_y = relative.vy;
        abs_z = relative.vz;
        if ((sint32)abs_x < 0)
            abs_x = 0 - abs_x;
        if ((sint32)abs_y < 0)
            abs_y = 0 - abs_y;
        if ((sint32)abs_z < 0)
            abs_z = 0 - abs_z;
        high_bits = (sint32)(abs_x | abs_y | abs_z) >> 14;
        while (high_bits != 0)
        {
            high_bits = (sint32)high_bits >> 1;
            mesh_draw_state.depth_shift += 1;
            ++extra_shift;
        }
        if (extra_shift != 0)
        {
            relative.vx >>= extra_shift & 31;
            relative.vz >>= extra_shift & 31;
            relative.vy >>= extra_shift & 31;
        }
        ApplyMatrixLV(&camera_state.view, &relative, &t);
        restore_shift = mesh_draw_state.depth_shift & 31;
        tx = (uint32)t.vx << restore_shift;
        tz = (uint32)t.vz << restore_shift;
        ty = (uint32)t.vy << restore_shift;
        scale = (sint16)effect->scale;
        base_idx = effect->model.base_idx;
        XASSERT(base_idx < MODEL_CAPACITY);
        cull_radius = model_table.recs[base_idx].radius;
        if (scale > 0)
        {
            cull_radius <<= scale & 31;
            depth = (sint32)tz > 0 ? tz + 1000 : 0 - tz - 1000;
            half_width = (((sint32)depth >> 10) * 3u) << 9;
            half_height = (sint32)depth >> 1;
        }
        else
        {
            abs_scale = scale;
            if (scale < 0)
                abs_scale = 0 - abs_scale;
            extra_shift += abs_scale;
            cull_radius = (uint32)((sint32)cull_radius >> ((0u - scale) & 31)) << 10;
            depth = (sint32)tz > 0 ? tz + 1000 : 0 - tz - 1000;
            half_width = (sint32)((depth * 3) << 9) >> 10;
            half_height = (sint32)depth >> 1;
        }
        horizontal_gap = (sint32)tx < 0 ? 0 - tx : tx;
        horizontal_gap = (sint32)tz > 0 ? horizontal_gap - half_width : horizontal_gap + half_width;
        if (scale > 0)
        {
            if ((sint32)horizontal_gap < 0)
                horizontal_gap += 1023;
            horizontal_gap = (sint32)horizontal_gap >> 10;
        }
        horizontal_gap *= 724;
        if ((sint32)cull_radius < (sint32)horizontal_gap)
            goto effect_expiry;
        vertical_gap = (sint32)ty < 0 ? 0 - ty : ty;
        vertical_gap = (sint32)tz > 0 ? vertical_gap - half_height : vertical_gap + half_height;
        if (scale > 0)
        {
            if ((sint32)vertical_gap < 0)
                vertical_gap += 1023;
            vertical_gap = (sint32)vertical_gap >> 10;
        }
        vertical_gap *= 724;
        if ((sint32)cull_radius < (sint32)vertical_gap)
            goto effect_expiry;
        memcpy(model_rot.m, effect->model.rot.m, sizeof(model_rot.m));
        matrix_shift(&model_rot, &scaled_rot, extra_shift);
        MulMatrix0(&camera_state.view, &scaled_rot, &view_rot);
        MulMatrix0(&lighting.dir_matrix, &model_rot, &light_matrix);
        SetRotMatrix(&view_rot);
        SetLightMatrix(&light_matrix);
        camera_state.render.t[0] = t.vx;
        camera_state.render.t[1] = t.vy;
        camera_state.render.t[2] = t.vz;
        SetTransMatrix(&camera_state.render);
        effect->visible = (uint16)1;
        if (!hd_active())
            render_emit_mesh_prims(effect->model.mesh);
    effect_expiry:
        ticks_left = effect->lifetime - 1;
        effect->lifetime = ticks_left;
        if ((sint32)ticks_left <= 0)
            effects_expire_model(effect);
        effect = effect->next_of_type;
    }
    effect_pool.rendering = NULL;
}

static void beam_apply_tractor(GAME_OBJECT *emitter, GAME_OBJECT *target, VECTOR *emitter_offset, VECTOR *target_offset, uint32 rest_len, uint32 emitter_power, uint32 power)
{
    VECTOR points[4], offset, difference, dir;
    SVECTOR angles;
    MATRIX matrix;
    GAME_OBJECT *player;
    uint32 frame, phase, target_x, prev_vel, pitch, abs_z, wave, force_component, numerator, separation[3], n[3];
    uint32 axis, power_delta, base_shift, yaw, horizontal_len;
    sint32 len, force, amplitude;
    FUNCTION_MARKER(0x800CA4F0, "GAME.OVL");
    if ((sint32)rest_len >= 16001)
        rest_len = 32000;
    player = object_pool.player;
    base_shift = emitter == player ? 11 : 13;
    offset.vx = emitter_offset->vx;
    offset.vy = emitter_offset->vy;
    offset.vz = emitter_offset->vz;
    if (emitter == player)
        matrix_apply_transposed(&emitter->rot, &offset, &offset);
    else
        ApplyMatrixLV(&emitter->rot, &offset, &offset);
    points[0].vx = emitter->motion.coords[0] + offset.vx;
    points[0].vy = emitter->motion.coords[1] + offset.vy;
    points[0].vz = emitter->motion.coords[2] + offset.vz;
    offset.vx = target_offset->vx;
    player = object_pool.player;
    offset.vy = target_offset->vy;
    offset.vz = target_offset->vz;
    if (target == player)
        matrix_apply_transposed(&target->rot, &offset, &offset);
    else
        ApplyMatrixLV(&target->rot, &offset, &offset);
    target_x = target->motion.coords[0];
    frame = frame_number;
    points[3].vx = target_x + offset.vx;
    points[3].vy = target->motion.coords[1] + offset.vy;
    difference.vy = (uint32)points[3].vy - (uint32)points[0].vy;
    difference.vx = (uint32)points[3].vx - (uint32)points[0].vx;
    points[3].vz = target->motion.coords[2] + offset.vz;
    difference.vz = (uint32)points[3].vz - (uint32)points[0].vz;
    amplitude = (sint32)rest_len >> 3;
    if (!hd_active())
    {
        wave = amplitude * (uint32)rsin((sint32)(frame << 6));
        phase = frame_number << 7;
        points[1].vx = (uint32)points[0].vx + (uint32)((sint32)(difference.vx * 20u) >> 6) + (uint32)((sint32)wave >> 14);
        wave = amplitude * (uint32)rcos((sint32)phase);
        phase = (0 - frame_number) << 8;
        points[1].vy = (uint32)points[0].vy + (uint32)((sint32)(difference.vy * 20u) >> 6) - (uint32)((sint32)wave >> 14);
        wave = amplitude * (uint32)rsin((sint32)phase);
        phase = frame_number << 8;
        points[1].vz = (uint32)points[0].vz + (uint32)((sint32)(difference.vz * 20u) >> 6) + (uint32)((sint32)wave >> 14);
        wave = amplitude * (uint32)rsin((sint32)phase);
        phase = frame_number << 7;
        points[2].vx = (uint32)points[0].vx + (uint32)((sint32)(difference.vx * 40u) >> 6) - (uint32)((sint32)wave >> 14);
        wave = amplitude * (uint32)rcos((sint32)phase);
        phase = (0 - frame_number) << 6;
        points[2].vy = (uint32)points[0].vy + (uint32)((sint32)(difference.vy * 40u) >> 6) + (uint32)((sint32)wave >> 14);
        wave = amplitude * (uint32)rsin((sint32)phase);
        points[2].vz = (uint32)points[0].vz + (uint32)((sint32)(difference.vz * 40u) >> 6) - (uint32)((sint32)wave >> 14);
    }
    beam_draw_tractor(points, amplitude, emitter, target);
    separation[0] = points[3].vx - (uint32)points[0].vx;
    separation[1] = points[3].vy - (uint32)points[0].vy;
    separation[2] = points[3].vz - (uint32)points[0].vz;
    len = vector_len_approx((sint32)separation[0], (sint32)separation[1], (sint32)separation[2]);
    if (len == 0)
        len = 1;
    for (axis = 0; axis < 3; ++axis)
    {
        numerator = separation[axis] << 12;
        if (len == -1 && numerator == 0x80000000)
            xport_mips_break(0x5D);
        n[axis] = (uint32)((sint64)(sint32)numerator / len);
    }
    force = len - rest_len;
    if (force > 512)
        force = 512;
    if (force < -512)
        force = -512;
    power_delta = power - emitter_power;
    for (axis = 0; axis < 3; ++axis)
    {
        force_component = n[axis] * force;
        prev_vel = target->motion.vel.coords[axis];
        target->motion.vel.coords[axis] = prev_vel - ((sint32)force_component >> (power_delta + base_shift & 31));
    }
    for (axis = 0; axis < 3; ++axis)
    {
        force_component = n[axis] * force;
        if (axis == 2)
            player = object_pool.player;
        prev_vel = emitter->motion.vel.coords[axis];
        emitter->motion.vel.coords[axis] = prev_vel + ((sint32)force_component >> (base_shift - power_delta & 31));
    }
    if (emitter == player)
        return;
    dir.vx = n[0];
    dir.vy = n[1];
    dir.vz = n[2];
    matrix_apply_transposed(&emitter->rot, &dir, &dir);
    if (emitter == object_pool.player)
    {
        horizontal_len = SquareRoot0((sint32)((uint32)dir.vx * (uint32)dir.vx + (uint32)dir.vz * (uint32)dir.vz));
        yaw = ratan2(dir.vx, dir.vz);
        pitch = 1024u - ratan2((sint32)horizontal_len, dir.vy);
        angles.vx = (sint16)((sint32)pitch >> 4);
        angles.vy = (sint16)((sint32)(0 - yaw) >> 4);
    }
    else
    {
        yaw = ratan2(dir.vx, dir.vz);
        abs_z = dir.vz;
        if ((sint32)abs_z < 0)
            abs_z = 0 - abs_z;
        angles.vx = (sint16)(ratan2((sint32)(0u - dir.vy), (sint32)abs_z) >> 1);
        angles.vy = (sint16)((sint32)yaw >> 1);
    }
    angles.vz = 0;
    RotMatrixYXZ(&angles, &matrix);
    if (emitter == object_pool.player)
    {
        MulMatrix0(&matrix, &emitter->rot, &emitter->rot);
    }
    else
    {
        // The original swaps each off-diagonal pair twice
        MulMatrix0(&emitter->rot, &matrix, &emitter->rot);
    }
    matrix_normalize(&emitter->rot, 1);
}

void beam_update_tractor(void)
{
    VECTOR player_offset, target_offset;
    GAME_OBJECT *target;
    uint32 next_distance;
    sint32 power;
    FUNCTION_MARKER(0x800CB254, "GAME.OVL");
    if (game_flight.targeting.linked != NULL)
    {
        player_offset.vx = 0;
        player_offset.vy = (sint32)camera_state.mode < 4 ? 2048 : 256;
        target = game_flight.targeting.linked;
        player_offset.vz = 0;
        target_offset.vx = 0;
        target_offset.vy = 0;
        target_offset.vz = 0;
        power = target->render.scale_shift + 3;
        if ((target->flags & 0x40400000) != 0)
        {
            power >>= 2;
        }
        else
        {
            if ((campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16) == 0x2000B && target->identifier == 5)
            {
                power >>= 2;
            }
            else
            {
                if (target->identifier == (uint32)mission_state.escape_ship)
                    power >>= 2;
            }
        }
        if (power < 0)
            power = 0;
        game_flight.targeting.link_goal = 15000u << ((uint32)power << 1 & 31);
        target = game_flight.targeting.linked;
        beam_apply_tractor(object_pool.player, target, &player_offset, &target_offset, game_flight.targeting.link_distance, 2, power);
        if ((sint32)game_flight.targeting.link_goal < (sint32)game_flight.targeting.link_distance)
        {
            next_distance = game_flight.targeting.link_distance - 512;
            game_flight.targeting.link_distance = next_distance;
            if ((sint32)next_distance < (sint32)game_flight.targeting.link_goal)
                game_flight.targeting.link_distance = game_flight.targeting.link_goal;
        }
        else if ((sint32)game_flight.targeting.link_distance < (sint32)game_flight.targeting.link_goal)
        {
            next_distance = game_flight.targeting.link_distance + 512;
            game_flight.targeting.link_distance = next_distance;
            if ((sint32)game_flight.targeting.link_goal < (sint32)next_distance)
                game_flight.targeting.link_distance = game_flight.targeting.link_goal;
        }
        target = game_flight.targeting.linked;
        if ((target->flags & 16) != 0)
            col_separate_overlaps(target);
    }
    game_flight.targeting.link_phase = game_flight.targeting.link_phase + 1 & 15;
}

static void debris_draw_particles(uint32 unused_mode, DEBRIS_PARTICLE *effects, uint32 count, OBJECT_MOTION *camera)
{
    static const uint32 vertex_add_pc[3] = {0x800D0C58, 0x800D0CF4, 0x800D0D8C};
    SVECTOR vertex;
    sint32 scr[3], lifetime, fade;
    uint32 pos[3], vel[3], camera_pos[3], relative[3], coord[3];
    uint32 axis, corner, color, brightness, bucket_idx, depth, ot_depth;
    POLY_FT3 *poly;
    uint16 uv0, uv1, uv2, page, clut;
    FUNCTION_MARKER(0x800D0B68, "GAME.OVL");
    do
    {
        lifetime = effects->lifetime;
        if (lifetime <= 0)
            goto next_timed_point;
        --lifetime;
        effects->lifetime = (sint16)lifetime;
        for (axis = 0; axis < 3; ++axis)
        {
            pos[axis] = effects->coords[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            vel[axis] = effects->vel.coords[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            pos[axis] = math_add_checked(pos[axis], vel[axis], 0x800D0BD8 + axis * 4);
        }
        fade = effects->fade;
        for (axis = 0; axis < 3; ++axis)
        {
            effects->coords[axis] = pos[axis];
        }
        if (fade != 0)
        {
            fade -= 4;
            if (fade < 0)
                fade = 0;
            effects->fade = (sint16)fade;
        }
        brightness = lifetime + fade;
        if (brightness >= 255)
            brightness = 255;
        color = brightness + (brightness << 8) + (brightness << 16);
        for (axis = 0; axis < 3; ++axis)
        {
            camera_pos[axis] = camera->coords[axis];
        }
        for (axis = 0; axis < 3; ++axis)
        {
            relative[axis] = math_subtract_checked(pos[axis], camera_pos[axis], 0x800D0C40 + axis * 4);
        }
        HD_POINT precise[3];
        for (corner = 0; corner < 3; ++corner)
        {
            for (axis = 0; axis < 3; ++axis)
            {
                coord[axis] = effects->offsets[corner].coords[axis];
            }
            for (axis = 0; axis < 3; ++axis)
            {
                coord[axis] = math_add_checked(coord[axis], relative[axis], vertex_add_pc[corner] + axis * 4);
            }
            for (axis = 0; axis < 3; ++axis)
            {
                coord[axis] = (sint32)coord[axis] >> 5;
                if ((sint32)coord[axis] > 16383)
                    goto next_timed_point;
            }
            if (hd_active())
                precise[corner] = hd_project_xyz((float)(sint32)(relative[0] + effects->offsets[corner].coords[0]), (float)(sint32)(relative[1] + effects->offsets[corner].coords[1]), (float)(sint32)(relative[2] + effects->offsets[corner].coords[2]));
            vertex.vx = (sint16)coord[0];
            vertex.vy = (sint16)coord[1];
            vertex.vz = (sint16)coord[2];
            depth = gte_project_full_depth(&vertex, &scr[corner], NULL);
            if (xport_gte_read_data(31) >> 16 != 0)
                goto next_timed_point;
            depth -= 64;
            if ((sint32)depth <= 0)
                goto next_timed_point;
        }
        depth <<= 7;
        uv0 = effects->uv[0].uv;
        uv1 = effects->uv[1].uv;
        uv2 = effects->uv[2].uv;
        page = effects->page;
        clut = effects->clut;
        poly = render_packet_at(render_state.list, render_state.list->used, sizeof(*poly));
        poly->rgbc.rgbc = color;
        setPolyFT3(poly);
        poly->p[0].xy.xy = scr[0];
        poly->p[1].xy.xy = scr[1];
        poly->p[2].xy.xy = scr[2];
        poly->p[0].uv.uv = uv0;
        poly->p[1].uv.uv = uv1;
        poly->p[2].uv.uv = uv2;
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        ot_depth = depth;
        if ((sint32)ot_depth < 0x4000)
        {
            if ((sint32)ot_depth < 0)
                ot_depth = 0;
            bucket_idx = (ot_depth >> 6) + 64;
        }
        else
        {
            if ((sint32)(ot_depth - 0x3FFFFE) > 0)
                ot_depth = 0x3FFFFE;
            bucket_idx = (ot_depth >> 11) + 320;
        }
        render_effect(hd_active() ? NULL : render_bucket(bucket_idx), poly, (sint32)depth);
        if (hd_active())
            hd_polygon(LAYER_EFFECT, precise[0], precise[1], precise[2], precise[2]);
        render_state.list->used = math_add_checked(render_state.list->used, 32, 0x800D0F20);
    next_timed_point:
        ++effects;
        count = math_subtract_checked(count, 1, 0x800D0F34);
    } while ((sint32)count > 0);
}

void debris_update_particles(uint32 emit_particles)
{
    const DEBRIS_PARTICLE *slot;
    uint32 idx, seed, flash_size;
    FUNCTION_MARKER(0x800C2488, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    debris_draw_particles(1, scene_state.debris, 256, camera_state.active);
    if (emit_particles == 0)
        return;
    for (idx = 0; idx < 256; ++idx)
    {
        slot = &scene_state.debris[idx];
        if (slot->lifetime <= 0)
            continue;
        if (slot->lifetime >= 60)
        {
            seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
            random_streams.scene_seed = seed;
            if ((seed & 15) == 0)
                goto timed_point_emit;
        }
        if (slot->lifetime != 1)
            continue;
        seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        random_streams.scene_seed = seed;
        if ((seed & 31) != 31)
            continue;
    timed_point_emit:;
        seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        flash_size = (seed & (slot->mask & 0x7FFF)) + 500;
        random_streams.scene_seed = seed;
        game_emit_timed_point_effect(&slot->pos, flash_size);
        game_emit_narrow_particles(1, slot->coords[0], slot->coords[1], slot->coords[2], (uint32)slot->vel.x << 2, (uint32)slot->vel.y << 2, (uint32)slot->vel.z << 2);
    }
}

static void beam_emit_arc_line(uint32 x0, uint32 y0, uint32 x1, uint32 y1, uint32 depth, uint32 color, uint32 advance_pc)
{
    LINE_G2 *line;
    uint32 packet, used_bytes;
    uint32 *ot_entry;
    packet = render_state.list->used;
    line = render_packet_at(render_state.list, packet, sizeof(*line));
    line->p[0].rgbc.rgbc = color;
    line->p[1].rgbc.rgbc = color;
    setLineG2(line);
    line->p[0].rgbc.code |= 2;
    line->p[0].xy.x = (sint16)x0;
    line->p[0].xy.y = (sint16)y0;
    line->p[1].xy.x = (sint16)x1;
    line->p[1].xy.y = (sint16)y1;
    if ((sint32)depth < 16384)
    {
        if ((sint32)depth < 0)
            depth = 0;
        ot_entry = hd_active() ? NULL : render_bucket((depth >> 6) + 64);
    }
    else
    {
        if ((sint32)depth > 0x3FFFFE)
            depth = 0x3FFFFE;
        ot_entry = hd_active() ? NULL : render_bucket((depth >> 11) + 320);
    }
    render_effect(ot_entry, line, (sint32)depth);
    used_bytes = render_state.list->used;
    used_bytes = math_add_checked(used_bytes, 20, advance_pc);
    render_state.list->used = used_bytes;
}

static void beam_draw_arc_curve(VECTOR *points, OBJECT_MOTION *camera, uint32 jitter_shift)
{
    const sint32 *coords[4][3] = {
        {&points[0].vx, &points[0].vy, &points[0].vz},
        {&points[1].vx, &points[1].vy, &points[1].vz},
        {&points[2].vx, &points[2].vy, &points[2].vz},
        {&points[3].vx, &points[3].vy, &points[3].vz},
    };
    SVECTOR vertex;
    uint32 weight[3], control_coords[4], difference[3], product[3], pos[3];
    uint32 idx, axis, term, camera_component, sample_coord, jitter_seed, gte_status, noise, depth;
    uint32 x0, y0, x1, y1;
    sint32 range_sum, scr, flags;
    FUNCTION_MARKER(0x800CF9F4, "GAME.OVL");
    HD_POINT projected[16];
    float precise[3];
    for (idx = 0; idx < 16; ++idx)
    {
        weight[0] = curve_tables.weights[idx][1];
        weight[1] = curve_tables.weights[idx][2];
        weight[2] = curve_tables.weights[idx][3];
        for (axis = 0; axis < 3; ++axis)
        {
            camera_component = camera->coords[axis];
            control_coords[0] = *coords[0][axis];
            control_coords[1] = *coords[1][axis];
            control_coords[2] = *coords[2][axis];
            control_coords[3] = *coords[3][axis];
            for (term = 0; term < 3; ++term)
            {
                difference[term] = math_subtract_checked(control_coords[term + 1], control_coords[0], 0x800CFA8C + axis * 0x54 + term * 4);
            }
            product[0] = difference[0] * weight[0];
            product[1] = difference[1] * weight[1];
            product[2] = difference[2] * weight[2];
            sample_coord = math_subtract_checked(control_coords[0], camera_component, 0x800CFAB0 + axis * 0x54);
            if (hd_active())
                precise[axis] = (float)(sint32)sample_coord;
            for (term = 0; term < 3; ++term)
            {
                sample_coord = math_add_checked(sample_coord, (uint32)((sint32)product[term] >> 8), 0x800CFAC0 + axis * 0x54 + term * 4);
                if (hd_active())
                    precise[axis] += (float)(sint32)difference[term] * (float)(sint32)weight[term] / 256.0f;
            }
            pos[axis] = sample_coord;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            jitter_seed = random_streams.shared_seed;
            jitter_seed = (sint32)jitter_seed >> 1 ^ jitter_seed << 3;
            random_streams.shared_seed = jitter_seed;
            noise = ((jitter_seed & 255) - 127) << (jitter_shift & 31);
            pos[axis] = math_add_checked(pos[axis], noise, 0x800CFBA8 + axis * 0x38);
            if (hd_active())
                precise[axis] += (float)(sint32)noise;
        }
        range_sum = 0;
        if (hd_active())
            projected[idx] = hd_project_xyz(precise[0] / 16.0f, precise[1] / 16.0f, precise[2] / 16.0f);
        pos[0] = (sint32)pos[0] >> 4;
        range_sum += (((sint32)pos[0] >> 15) + 1) >> 1;
        pos[1] = (sint32)pos[1] >> 4;
        range_sum += (((sint32)pos[1] >> 15) + 1) >> 1;
        pos[2] = (sint32)pos[2] >> 4;
        range_sum += (((sint32)pos[2] >> 15) + 1) >> 1;
        if (range_sum != 0)
            return;
        vertex.vx = (sint16)pos[0];
        vertex.vy = (sint16)pos[1];
        vertex.vz = (sint16)pos[2];
        depth = gte_project_full_depth(&vertex, &scr, &flags);
        gte_status = xport_gte_read_data(31);
        curve_tables.status[idx] = gte_status;
        proj_workspace.depth[idx] = depth << 4;
        geometry_workspace.scr[idx] = scr;
    }
    for (idx = 0; idx < 15; ++idx)
    {
        x0 = geometry_workspace.points[idx].x;
        y0 = geometry_workspace.points[idx].y;
        x1 = geometry_workspace.points[idx + 1].x;
        y1 = geometry_workspace.points[idx + 1].y;
        if (curve_tables.status[idx] >> 16 != 0)
            continue;
        depth = math_subtract_checked(proj_workspace.depth[idx], 16, 0x800CFD30);
        if ((sint32)depth <= 0)
            continue;
        beam_emit_arc_line(x0, y0, x1, y1, depth, 0xFFFFFF, 0x800CFE24);
        if (hd_active())
            hd_polygon(LAYER_EFFECT, hd_offset(projected[idx], 0, 0), hd_offset(projected[idx + 1], 0, 0), (HD_POINT){0}, (HD_POINT){0});
    }
    for (idx = 0; idx < 15; ++idx)
    {
        x0 = geometry_workspace.points[idx].x;
        y0 = geometry_workspace.points[idx].y;
        x1 = geometry_workspace.points[idx + 1].x;
        y1 = geometry_workspace.points[idx + 1].y;
        if (curve_tables.status[idx] >> 16 != 0)
            continue;
        depth = math_subtract_checked(proj_workspace.depth[idx], 16, 0x800CFEAC);
        if ((sint32)depth <= 0)
            continue;
        beam_emit_arc_line(x0 - 1, y0, x1 - 1, y1, depth, 0xFF0000, 0x800CFFA8);
        if (hd_active())
            hd_polygon(LAYER_EFFECT, hd_offset(projected[idx], -1, 0), hd_offset(projected[idx + 1], -1, 0), (HD_POINT){0}, (HD_POINT){0});
        beam_emit_arc_line(x0 + 1, y0, x1 + 1, y1, depth, 0xFF0000, 0x800D00A4);
        if (hd_active())
            hd_polygon(LAYER_EFFECT, hd_offset(projected[idx], 1, 0), hd_offset(projected[idx + 1], 1, 0), (HD_POINT){0}, (HD_POINT){0});
        beam_emit_arc_line(x0, y0 - 1, x1, y1 - 1, depth, 0xFF0000, 0x800D01A8);
        if (hd_active())
            hd_polygon(LAYER_EFFECT, hd_offset(projected[idx], 0, -1), hd_offset(projected[idx + 1], 0, -1), (HD_POINT){0}, (HD_POINT){0});
        beam_emit_arc_line(x0, y0 + 1, x1, y1 + 1, depth, 0xFF0000, 0x800D02A4);
        if (hd_active())
            hd_polygon(LAYER_EFFECT, hd_offset(projected[idx], 0, 1), hd_offset(projected[idx + 1], 0, 1), (HD_POINT){0}, (HD_POINT){0});
    }
}

void beam_draw_arc(VECTOR *points, uint32 unused, uint32 jitter_shift)
{
    const uint32 *camera_coords;
    uint32 x, y, z;
    FUNCTION_MARKER(0x800CA354, "GAME.OVL");
    x = points[0].vx;
    camera_coords = (camera_state.active)->coords;
    x -= camera_coords[0];
    y = points[0].vy;
    y -= camera_coords[1];
    z = points[0].vz;
    z -= camera_coords[2];
    if (vector_len_approx((sint32)x, (sint32)y, (sint32)z) > 500000)
        return;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    beam_draw_arc_curve(points, camera_state.active, jitter_shift);
}

static uint32 beam_wrap_vertex_idx(uint32 idx, uint32 vertex_count)
{
    if (vertex_count == 0)
        xport_mips_break(7);
    if (vertex_count == 0xFFFFFFFF && idx == 0x80000000)
        xport_mips_break(0x5D);
    return (uint32)((sint64)(sint32)idx % (sint32)vertex_count);
}

void beam_draw_model_arcs(GAME_OBJECT *object, uint32 *start_idx, uint32 *end_idx)
{
    MATRIX *matrix;
    VECTOR points[4];
    sint32 *coords[4][3] = {
        {&points[0].vx, &points[0].vy, &points[0].vz},
        {&points[1].vx, &points[1].vy, &points[1].vz},
        {&points[2].vx, &points[2].vy, &points[2].vz},
        {&points[3].vx, &points[3].vy, &points[3].vz},
    };
    const MODEL_GEOMETRY *mesh;
    const SVECTOR *vertex;
    uint32 model_idx, vertex_count, vertex_idx, scale, left_shift, shift, jitter_shift;
    uint32 next_idx[2], point_idx, axis, seed, vertex_coord, object_y, object_z;
    FUNCTION_MARKER(0x800CABFC, "GAME.OVL");
    model_idx = object->model_idx;
    vertex_idx = *start_idx;
    scale = object->render.scale_shift;
    XASSERT(model_idx < MODEL_CAPACITY);
    mesh = &model_table.recs[model_idx].mesh;
    vertex_count = mesh->vertex_count;
    if ((sint32)vertex_count <= 0)
        return;
    jitter_shift = (sint32)(scale + 3) >> 2;
    if (vertex_idx >= vertex_count)
        *start_idx = vertex_idx % vertex_count;
    vertex_idx = *end_idx;
    if (vertex_idx >= vertex_count)
        *end_idx = vertex_idx % vertex_count;
    left_shift = (sint32)object->render.scale_shift > 0;
    shift = ((sint32)object->render.scale_shift < 0 ? 0 - object->render.scale_shift : object->render.scale_shift) & 31;
    for (point_idx = 0; point_idx < 2; ++point_idx)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            vertex_idx = point_idx == 0 ? *start_idx : *end_idx;
            vertex = &mesh->vertices[vertex_idx];
            vertex_coord = (axis == 0 ? vertex->vx : axis == 1 ? vertex->vy : vertex->vz);
            if (left_shift != 0)
                vertex_coord <<= shift;
            else
                vertex_coord = (sint32)vertex_coord >> shift;
            *coords[point_idx == 0 ? 0 : 3][axis] = vertex_coord;
        }
    }
    next_idx[0] = beam_wrap_vertex_idx(*start_idx + 1, vertex_count);
    next_idx[1] = beam_wrap_vertex_idx(*end_idx + 1, vertex_count);
    for (point_idx = 1; point_idx < 3; ++point_idx)
    {
        vertex = &mesh->vertices[next_idx[point_idx - 1]];
        for (axis = 0; axis < 3; ++axis)
        {
            vertex_coord = (axis == 0 ? vertex->vx : axis == 1 ? vertex->vy : vertex->vz);
            if (left_shift != 0)
                vertex_coord <<= shift;
            else
                vertex_coord = (sint32)vertex_coord >> shift;
            *coords[point_idx][axis] = vertex_coord;
        }
    }
    matrix = &object->rot;
    for (point_idx = 0; point_idx < 3; ++point_idx)
    {
        ApplyMatrixLV(matrix, &points[point_idx], &points[point_idx]);
        points[point_idx].vx += object->motion.coords[0];
        points[point_idx].vy += object->motion.coords[1];
        points[point_idx].vz += object->motion.coords[2];
    }
    ApplyMatrixLV(matrix, &points[3], &points[3]);
    points[3].vx += object->motion.coords[0];
    object_y = object->motion.coords[1];
    seed = random_streams.scene_seed;
    points[3].vy += object_y;
    object_z = object->motion.coords[2];
    seed = game_effect_next_seed(seed);
    random_streams.scene_seed = seed;
    points[3].vz += object_z;
    if ((seed & 3) == 0)
    {
        vertex_idx = *start_idx + 1;
        *start_idx = beam_wrap_vertex_idx(vertex_idx, vertex_count);
    }
    seed = game_effect_next_seed(random_streams.scene_seed);
    random_streams.scene_seed = seed;
    if ((seed & 3) == 0)
    {
        vertex_idx = *end_idx + 1;
        *end_idx = beam_wrap_vertex_idx(vertex_idx, vertex_count);
    }
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    beam_draw_arc(points, 0, jitter_shift);
}

EFFECT *effects_create_model(const VECTOR *pos, sint32 model_idx)
{
    FUNCTION_MARKER(0x800B1FE4, "GAME.OVL");
    uint32 base_idx;
    EFFECT *effect;
    effect = effects_alloc(3, 0);
    /* retain the original heap budget and allocation order */
    effect->heap_reservation = heap_alloc_back(0x3C);
    base_idx = (sint32)(sint16)model_idx;
    effect->model.base_idx = base_idx;
    XASSERT(base_idx < MODEL_CAPACITY);
    effect->model.mesh = &model_table.recs[base_idx].mesh;
    effect->category = (uint16)1;
    matrix_set_identity(&effect->model.rot);
    effect->pos.vx = pos->vx;
    effect->pos.vy = pos->vy;
    effect->pos.vz = pos->vz;
    effect->model.normalize_countdown = 1;
    effect->lifetime = 0x12C;
    effect->scale = (uint16)0;
    effect->model.detail_distances = NULL;
    effect->radius = (uint16)0x1B58;
    return effect;
}

void effects_bind_tex(void)
{
    FUNCTION_MARKER(0x800B5D78, "GAME.OVL");
    mesh_effect_bind_tex(0x194, 1);
    mesh_effect_bind_tex(0x195, 2);
    mesh_effect_bind_tex(0x196, 3);
    mesh_effect_bind_tex(0x1A3, 4);
    mesh_effect_bind_tex(0x190, 0x1A);
    mesh_effect_bind_tex(0x191, 0x1B);
    mesh_effect_bind_tex(0x192, 0x1C);
    mesh_effect_bind_tex(0x193, 0x1D);
    mesh_effect_bind_tex(0xE4, 0x1E);
    mesh_effect_bind_tex(0x1A2, 0x1F);
}

void effects_handle_model_contact(EFFECT *effect, EFFECT *other)
{
    uint32 category, x, y, z, dx, dy, dz, reduced_scale;
    sint32 vel_delta, fragment_count;
    FUNCTION_MARKER(0x800B2520, "GAME.OVL");
    category = (uint32)(sint16)effect->category;
    if (category != 0x64 && category != 0x69)
        return;
    dx = effect->pos.vx - (uint32)other->pos.vx;
    dy = effect->pos.vy - (uint32)other->pos.vy;
    dz = effect->pos.vz - (uint32)other->pos.vz;
    x = effect->pos.vx;
    y = effect->pos.vy;
    z = effect->pos.vz;
    game_emit_narrow_particles(category == 0x64 ? 8 : 12, x, y, z, dx, dy, dz);
    if (category == 0x64)
    {
        vel_delta = random_between(-50, 50);
        effect->vel.vz = ((uint32)effect->vel.vz) + (uint32)vel_delta;
        vel_delta = random_between(-50, 50);
        effect->vel.vx = ((uint32)effect->vel.vx) + (uint32)vel_delta;
        sound_play_sample(4);
        if (random_between(0, 120) < 3)
        {
            reduced_scale = effect->scale - 1;
            effect->scale = (uint16)reduced_scale;
            if ((sint16)reduced_scale < -3)
                effects_mark_for_removal(effect);
            fragment_count = random_between(12, 18);
            game_emit_model_fragments(&effect->pos, fragment_count, 1);
        }
        else
        {
            fragment_count = random_between(1, 2);
            game_emit_model_fragments(&effect->pos, fragment_count, 0);
        }
    }
    else
    {
        effect->pos.vx = ((uint32)effect->pos.vx) + ((uint32)other->vel.vx);
        effect->pos.vy = ((uint32)effect->pos.vy) + ((uint32)other->vel.vy);
        effect->pos.vz = ((uint32)effect->pos.vz) + ((uint32)other->vel.vz);
        sound_play_sample(4);
    }
}

static uint32 effects_project_burst(GAME_OBJECT *object, sint32 *scr)
{
    const uint32 *camera_coords;
    SVECTOR vertex;
    sint32 depth_cue, flags;
    uint32 x, y, z, coord_shift, depth;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    camera_coords = (camera_state.active)->coords;
    x = object->motion.coords[0] - camera_coords[0];
    y = object->motion.coords[1] - camera_coords[1];
    z = object->motion.coords[2] - camera_coords[2];
    coord_shift = 0;
    for (;;)
    {
        if ((sint32)((sint32)x < 0 ? 0 - x : x) <= 32000 && (sint32)((sint32)y < 0 ? 0 - y : y) <= 32000 && (sint32)((sint32)z < 0 ? 0 - z : z) <= 32000)
            break;
        ++coord_shift;
        x = (sint32)x >> 1;
        y = (sint32)y >> 1;
        z = (sint32)z >> 1;
    }
    vertex.vx = (sint16)x;
    vertex.vy = (sint16)y;
    vertex.vz = (sint16)z;
    vertex.pad = 0;
    depth = RotTransPers(&vertex, scr, &depth_cue, &flags);
    depth <<= coord_shift + 2 & 31;
    return depth;
}

void effects_draw_burst(GAME_OBJECT *object)
{
    sint32 scr, half_depth;
    uint32 depth;
    FUNCTION_MARKER(0x800B3C08, "GAME.OVL");
    depth = effects_project_burst(object, &scr);
    if ((sint32)depth > 0)
    {
        half_depth = (sint32)depth >> 1;
        if (half_depth == 0)
            xport_mips_break(7);
        glow_draw_proj_ring((sint16)scr, (sint16)((uint32)scr >> 16), (0xB71B000 / half_depth) >> 9, 0x200000, 0x500000);
    }
    game_emit_radial_effect(object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], 0x4B0, 0x805090);
    glow_draw_star(object->motion.coords, 0xFFD0A0, 0xBB8);
    game_emit_drifting_particles(8, object->motion.coords[0], object->motion.coords[1], object->motion.coords[2]);
}

void effects_draw_pulsing_burst(GAME_OBJECT *object)
{
    sint32 scr, half_depth;
    uint32 depth, pulse_scale, radial_size, star_size;
    FUNCTION_MARKER(0x800B4184, "GAME.OVL");
    pulse_scale = (rsin(frame_number << 8) >> 2) + 0x1000;
    depth = effects_project_burst(object, &scr);
    if ((sint32)depth > 0)
    {
        half_depth = (sint32)depth >> 1;
        if (half_depth == 0)
            xport_mips_break(7);
        glow_draw_proj_ring((sint16)scr, (sint16)((uint32)scr >> 16), (sint32)(((0xB71B000 / half_depth) >> 9) * pulse_scale) >> 12, 0x20, 0x50);
    }
    radial_size = (pulse_scale << 2) + pulse_scale;
    radial_size = ((radial_size << 4) - radial_size) << 4;
    game_emit_radial_effect(object->motion.coords[0], object->motion.coords[1], object->motion.coords[2], (uint32)((sint32)radial_size >> 12), 0x208080);
    star_size = ((pulse_scale << 1) + pulse_scale) << 4;
    star_size -= pulse_scale;
    star_size = (star_size << 3) - pulse_scale;
    star_size <<= 3;
    glow_draw_star(object->motion.coords, 0xA0D0FF, (uint32)((sint32)star_size >> 12));
}

static void beam_advance_point(uint32 pos[3], const uint32 step[3])
{
    pos[0] += step[0];
    pos[1] += step[1];
    pos[2] += step[2];
}

static void beam_limit_step(uint32 step[3], sint32 limit)
{
    while (vector_len_approx((sint32)step[0], (sint32)step[1], (sint32)step[2]) >= limit)
    {
        step[0] = math_shift_right_signed(step[0], 1);
        step[2] = math_shift_right_signed(step[2], 1);
        step[1] = math_shift_right_signed(step[1], 1);
    }
}

static void beam_project_point(uint32 x, uint32 y, uint32 z, uint32 idx)
{
    uint32 shift = 2;
    SVECTOR point;
    sint32 scr, depth_cue, flags, depth;

    for (;;)
    {
        if ((sint32)((sint32)x < 0 ? 0 - x : x) < 0x4000 && (sint32)((sint32)y < 0 ? 0 - y : y) < 0x4000 && (sint32)((sint32)z < 0 ? 0 - z : z) < 0x4000)
            break;
        ++shift;
        x = math_shift_right_signed(x, 1);
        y = math_shift_right_signed(y, 1);
        z = math_shift_right_signed(z, 1);
    }
    point.vx = (sint16)x;
    point.vy = (sint16)y;
    point.vz = (sint16)z;
    depth = RotTransPers(&point, &scr, &depth_cue, &flags);
    geometry_workspace.scr[idx] = scr;
    proj_workspace.depth[idx] = depth_cue;
    proj_workspace.depth[idx] = (uint32)depth << (shift & 31);
}

static void beam_draw_planet_attack(VECTOR *start, VECTOR *target_delta, uint32 phase)
{
    HD_POINT projected[256];
    float offsets[8][3];
    OBJECT_MOTION *camera;
    uint32 pos[3], step[3];
    SVECTOR ring[8] = {0};
    uint32 packet, s, c, brightness, delta_z, camera_z, ring_x, start_y, ring_y, start_z, ring_z, end_y;
    uint16 uvs[4], page, clut;
    uint32 ring_base, vertex, idx, next_idx, color, angle;
    LINE_F2 *line;
    uint32 dy, dz;
    VECTOR forward, up;
    POLY_FT4 *poly;
    const MESH_EFFECT_TEXTURE *beam = &mesh_effect_tex[4];
    FUNCTION_MARKER(0x800C828C, "GAME.OVL");
    packet = render_state.list->used;
    poly = (POLY_FT4 *)render_packet_at(render_state.list, packet, sizeof(POLY_FT4));
    mesh_effect_set_uv(poly, beam);
    poly->p[1].attr = GetTPage(0, 1, beam->page_x, beam->page_y);
    clut = GetClut(beam->clut_x, beam->clut_y);
    page = poly->p[1].attr;
    camera = camera_state.active;
    uvs[0] = poly->p[0].uv.uv;
    uvs[1] = poly->p[1].uv.uv;
    uvs[2] = poly->p[2].uv.uv;
    uvs[3] = poly->p[3].uv.uv;
    poly->p[0].attr = clut;
    up.vx = 0;
    up.vy = -ONE;
    up.vz = 0;
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;

    pos[0] = start->vx - camera->coords[0];

    start_y = start->vy - camera->coords[1];
    pos[1] = start_y;

    start_z = start->vz - camera->coords[2];
    pos[2] = start_z;

    end_y = target_delta->vy - camera->coords[1];
    delta_z = target_delta->vz;
    camera_z = camera->coords[2];
    step[0] = math_shift_right_signed(target_delta->vx - camera->coords[0] - pos[0], 5);
    step[1] = math_shift_right_signed(end_y - start_y, 5);
    step[2] = math_shift_right_signed(delta_z - camera_z - start_z, 5);
    if ((sint32)phase > 0)
    {
        beam_limit_step(step, 20001);
        forward.vx = step[0];
        forward.vy = step[1];
        forward.vz = step[2];
        MATRIX beam_rot = {0};
        matrix_basis_from_vectors(&forward, &up, &beam_rot);
        for (vertex = 0; vertex < 8; ++vertex)
        {
            angle = (vertex << 9) + (frame_number << 6);
            s = (uint32)rsin((sint32)angle) >> 2;
            ring[vertex].vx = (sint16)s;
            c = (uint32)rcos((sint32)angle) >> 2;
            ring[vertex].vy = (sint16)c;
            ring[vertex].vz = 0;
            ApplyMatrixSV(&beam_rot, &ring[vertex], &ring[vertex]);
            if (hd_active())
            {
                float radians = (float)(angle & 4095) * 0.00153398078788564f;
                float x = sinf(radians) * 0.25f, y = cosf(radians) * 0.25f;
                for (uint32 axis = 0; axis < 3; ++axis)
                {
                    offsets[vertex][axis] = beam_rot.m[axis][0] * x + beam_rot.m[axis][1] * y;
                }
            }
        }
        SetRotMatrix(&camera_state.render);
        SetTransMatrix(&camera_state.render);
        for (ring_base = 0; ring_base < 256; ring_base += 8)
        {
            for (vertex = 0; vertex < 8; ++vertex)
            {
                if (ring_base > 0)
                {
                    ring_x = pos[0] + ring[vertex].vx;

                    ring_y = pos[1] + ring[vertex].vy;

                    ring_z = pos[2] + ring[vertex].vz;
                }
                else
                {
                    ring_x = pos[0];
                    ring_y = pos[1];
                    ring_z = pos[2];
                }
                beam_project_point(ring_x, ring_y, ring_z, ring_base + vertex);
                if (hd_active())
                {
                    float xyz[3];
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        xyz[axis] = (float)(sint32)pos[axis] + (ring_base ? offsets[vertex][axis] : 0);
                    }
                    projected[ring_base + vertex] = hd_project_xyz(xyz[0], xyz[1], xyz[2]);
                }
            }
            beam_advance_point(pos, step);
        }
        for (ring_base = 0; ring_base < 248; ring_base += 8)
        {
            brightness = (256 - ring_base) >> 2;
            color = brightness + (brightness << 8) + (brightness << 16);
            for (vertex = 0; vertex < 8; ++vertex)
            {
                idx = ring_base + vertex;
                if ((sint32)proj_workspace.depth[idx] <= 0)
                    continue;
                next_idx = ring_base + (vertex + 1 & 7);
                packet = render_state.list->used;
                render_state.list->used = packet + 40;
                poly = (POLY_FT4 *)render_packet_at(render_state.list, packet, sizeof(POLY_FT4));
                poly->rgbc.rgbc = color;
                SetPolyFT4(poly);
                poly->p[0].uv.uv = uvs[1];
                poly->p[1].uv.uv = uvs[3];
                poly->p[2].uv.uv = uvs[0];
                poly->p[3].uv.uv = uvs[2];
                poly->p[1].attr = page;
                poly->p[0].attr = clut;
                poly->p[0].xy.xy = geometry_workspace.points[idx].xy;
                poly->p[1].xy.xy = geometry_workspace.points[next_idx].xy;
                poly->p[2].xy.xy = geometry_workspace.points[idx + 8].xy;
                poly->p[3].xy.xy = geometry_workspace.points[next_idx + 8].xy;
                SetSemiTrans(poly, 1);
                render_insert_prim((sint32)proj_workspace.depth[idx + 8], poly);
                if (hd_active())
                    hd_polygon(LAYER_EFFECT, projected[idx], projected[next_idx], projected[idx + 8], projected[next_idx + 8]);
            }
        }
        if (phase - 2 < 126)
        {
            dy = step[1] * phase;
            dz = step[2] * phase;
            pos[0] = start->vx + step[0] * phase;

            pos[1] = start->vy + dy;

            pos[2] = start->vz + dz;
            game_emit_radial_effect((sint32)pos[0], (sint32)pos[1], (sint32)pos[2], 9000, 0xFFFFFF);

            game_emit_radial_effect((sint32)pos[0], (sint32)pos[1], (sint32)pos[2], 15000, 0xFF0000);
        }
    }
    else
    {
        SetRotMatrix(&camera_state.render);
        SetTransMatrix(&camera_state.render);
        beam_limit_step(step, 4001);
        for (idx = 0; idx < 64; ++idx)
        {
            beam_project_point(pos[0], pos[1], pos[2], idx);
            if (hd_active())
                projected[idx] = hd_project_xyz((float)(sint32)pos[0], (float)(sint32)pos[1], (float)(sint32)pos[2]);
            beam_advance_point(pos, step);
        }
        for (idx = 0; idx < 63; ++idx)
        {
            if ((sint32)proj_workspace.depth[idx] <= 0)
                continue;
            packet = render_state.list->used;
            render_state.list->used = packet + 16;
            line = (LINE_F2 *)render_packet_at(render_state.list, packet, sizeof(LINE_F2));
            line->rgbc.rgbc = (63 - idx) << 2;
            setLineF2(line);
            line->p[0].xy = geometry_workspace.points[idx].xy;
            line->p[1].xy = geometry_workspace.points[idx + 1].xy;
            SetSemiTrans(line, 1);
            render_insert_prim((sint32)proj_workspace.depth[idx + 1], line);
            if (hd_active())
                hd_polygon(LAYER_EFFECT, projected[idx], projected[idx + 1], (HD_POINT){0}, (HD_POINT){0});
        }
    }
}

static void beam_project_field(PROJECTION_WORKSPACE *proj_data)
{
    uint32 grp, vertex;
    sint32 scr[3], depth[3], flags;
    for (grp = 0; grp < 341; ++grp)
    {
        gte_project3_full_depth(&sky_mesh.environment[grp * 3], scr, depth, &flags);
        for (vertex = 0; vertex < 3; ++vertex)
        {
            geometry_workspace.scr[grp * 3 + vertex] = scr[vertex];
        }
        for (vertex = 0; vertex < 3; ++vertex)
        {
            proj_data->vertex_depth[grp * 3 + vertex] = (uint16)depth[vertex];
        }
        proj_flags.grps[grp] = (uint16)((uint32)flags >> 12);
    }
}

static void beam_draw_field(uint32 phase)
{
    uint32 seed = 0x12345678;
    uint32 s, packed_xy, g_channel, brightness, idx, row, column;
    uint32 initial_phase, cur_gain, prev_gain, envelope, next_column, next_row;
    uint32 v0, v1, v2, v3, packet;
    sint32 scr, depth_cue, flags, depth;
    POLY_G4 *poly;
    FUNCTION_MARKER(0x800E3EA8, "GAME.OVL");
    if ((sint32)phase >= 256)
        phase = 255;
    beam_project_field(sky_proj);
    depth = RotTransPers(&sky_mesh.environment[1023], &scr, &depth_cue, &flags);
    geometry_workspace.scr[1023] = scr;
    sky_proj->vertex_depth[1023] = (uint16)((uint32)depth << 2);
    for (idx = 0; idx < 1024; ++idx)
    {
        seed = math_shift_right_signed(seed, 1) ^ seed << 3;
        s = rsin((sint32)((frame_number << 5) + (seed & 0xFFF)));
        brightness = math_shift_right_signed(s * 80, 12) + 224;
        if ((sint32)brightness >= 256)
            brightness = 255;
        proj_flags.brightness[idx] = (uint8)brightness;
    }
    initial_phase = phase;
    cur_gain = math_shift_right_signed(phase * 255, 8);
    prev_gain = cur_gain;
    envelope = 255;
    for (row = 0; row < 31; ++row)
    {
        if ((sint32)cur_gain > 0)
        {
            for (column = 0; column < 32; ++column)
            {
                v0 = row * 32 + column;
                if ((sint16)sky_proj->vertex_depth[v0] < 2401)
                    continue;
                next_column = column + 1 & 31;
                next_row = row + 1 & 31;
                v1 = row * 32 + next_column;
                v2 = next_row * 32 + column;
                v3 = next_row * 32 + next_column;
                if (NormalClip((sint32)geometry_workspace.points[v1].xy, (sint32)geometry_workspace.points[v3].xy, (sint32)geometry_workspace.points[v2].xy) >= 0)
                    continue;
                packet = render_state.list->used;
                render_state.list->used = packet + 36;
                poly = render_packet_at(render_state.list, packet, sizeof(*poly));
                packed_xy = geometry_workspace.points[v0].xy;
                poly->p[0].xy.xy = packed_xy;
                packed_xy = geometry_workspace.points[v1].xy;
                poly->p[1].xy.xy = packed_xy;
                packed_xy = geometry_workspace.points[v2].xy;
                poly->p[2].xy.xy = packed_xy;
                packed_xy = geometry_workspace.points[v3].xy;
                poly->p[3].xy.xy = packed_xy;
                g_channel = proj_flags.brightness[v0];
                g_channel = math_shift_right_signed(g_channel * prev_gain, 8) << 8;
                poly->p[0].rgbc.rgbc = g_channel;
                g_channel = proj_flags.brightness[v1];
                g_channel = math_shift_right_signed(g_channel * prev_gain, 8) << 8;
                poly->p[1].rgbc.rgbc = g_channel;
                g_channel = proj_flags.brightness[v2];
                g_channel = math_shift_right_signed(g_channel * cur_gain, 8) << 8;
                poly->p[2].rgbc.rgbc = g_channel;
                g_channel = proj_flags.brightness[v3];
                g_channel = math_shift_right_signed(g_channel * cur_gain, 8) << 8;
                poly->p[3].rgbc.rgbc = g_channel;
                SetPolyG4(poly);
                SetSemiTrans(poly, 1);
                render_enqueue(hd_active() ? NULL : render_state.active->ot + 4411, poly, LAYER_BACKGROUND);
                if (hd_active())
                    hd_polygon(LAYER_BACKGROUND, hd_project_vector(&sky_mesh.environment[v0]), hd_project_vector(&sky_mesh.environment[v1]), hd_project_vector(&sky_mesh.environment[v2]), hd_project_vector(&sky_mesh.environment[v3]));
            }
        }
        prev_gain = cur_gain;
        envelope -= 25;
        if (row == math_shift_right_signed(initial_phase, 1) - 1)
            cur_gain = 128;
        else
            cur_gain = math_shift_right_signed(envelope * initial_phase, 8);
    }
}

uint32 ship_init_eco(GAME_OBJECT *object)
{
    uint32 flags;
    FUNCTION_MARKER(0x800E21DC, "GAME.OVL");
    object->draw = (OBJECT_CALLBACK){game_draw_scene_object, NULL, NULL};
    object->on_death = (OBJECT_CALLBACK){NULL, object_finish_action, NULL};
    object->remove = (OBJECT_CALLBACK){object_begin_destruction, NULL, NULL};
    object->render.scale_shift = 2;
    object->lod_distances = lod_250k_500k_1000k;
    flags = object->flags | 0x00200000;
    object->flags = flags;
    return flags;
}
