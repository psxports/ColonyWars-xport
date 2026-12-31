#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

typedef char celestial_record_layout_check[offsetof(FRONT_CELESTIAL_RECORD, orbit_size) == 44 && offsetof(FRONT_CELESTIAL_RECORD, period) == 48 && offsetof(FRONT_CELESTIAL_RECORD, scale) == 72 && offsetof(FRONT_CELESTIAL_RECORD, children) == 76 ? 1 : -1];
typedef char celestial_packet_layout_check[sizeof(LINE_F2) == 16 && offsetof(LINE_F2, p) == 8 && sizeof(POLY_FT4) == 40 ? 1 : -1];

static const char front_celestial_model_name_storage[35][9] = {
    "SUNA", "SUNB", "SUNC", "JUPITER", "MARS", "SATURN", "VENUS", "IRIS", "EARTH", "ROCKY", "ROCK", "GAS", "BROWN", "DUST", "GRAY", "SPIRAL", "SPLASH", "MOON", "SAND", "SEXY", "SCARRED", "ORANGE", "GREEN2", "RIVER", "DENSEVEG", "PHOSPHER", "LITMOON", "STRIPE", "EMOON", "BLUETUBE", "GREEN", "MARS2", "MOUNTAIN", "BENNAY", "",
};

static const char *const front_celestial_model_names[35] = {
    front_celestial_model_name_storage[0],  front_celestial_model_name_storage[1],  front_celestial_model_name_storage[2],  front_celestial_model_name_storage[3],  front_celestial_model_name_storage[4],  front_celestial_model_name_storage[5],  front_celestial_model_name_storage[6],  front_celestial_model_name_storage[7],  front_celestial_model_name_storage[8],  front_celestial_model_name_storage[9],  front_celestial_model_name_storage[10], front_celestial_model_name_storage[11], front_celestial_model_name_storage[12], front_celestial_model_name_storage[13], front_celestial_model_name_storage[14], front_celestial_model_name_storage[15], front_celestial_model_name_storage[16], front_celestial_model_name_storage[17],
    front_celestial_model_name_storage[18], front_celestial_model_name_storage[19], front_celestial_model_name_storage[20], front_celestial_model_name_storage[21], front_celestial_model_name_storage[22], front_celestial_model_name_storage[23], front_celestial_model_name_storage[24], front_celestial_model_name_storage[25], front_celestial_model_name_storage[26], front_celestial_model_name_storage[27], front_celestial_model_name_storage[28], front_celestial_model_name_storage[29], front_celestial_model_name_storage[30], front_celestial_model_name_storage[31], front_celestial_model_name_storage[32], front_celestial_model_name_storage[33], front_celestial_model_name_storage[34],
};

static const uint32 front_celestial_marker_colors[5] = {0x00808080, 0x00800080, 0x00001080, 0x00008080, 0x00808080};
uint32 front_celestial_first_load;

FRONT_CELESTIAL_CATALOG front_celestial_catalog;
FRONT_CELESTIAL_RING front_celestial_rings[20];
FRONT_CELESTIAL_VIEW front_celestial_view;
MATRIX front_celestial_matrix;

static void front_init_celestial_ring(FRONT_CELESTIAL_RING *ring, uint32 radius, uint32 color, uint32 scale, uint32 phase_step, const FRONT_CELESTIAL_RECORD *definition)
{
    MATRIX pitch_matrix;
    uint32 radius_delta, model_scale, name_initial, seg_idx, name_idx, angle, angle_step, vertex_idx, scr_idx, next_scr_idx;
    GAME_OBJECT *object, *camera;
    uint32 initial_depth, initial_x, initial_y, x0, x1, y0, y1, upper_base_y0, upper_base_y1, lower_base_y0, lower_base_y1, seg_count, len;
    const char *const *table, *const *entry;
    const char *name;
    sint32 segs, orbit_product, forward_z, depth, proj, flags, match;
    const char *model_name;
    FUNCTION_MARKER(0x800AEB9C, "FRONT.OVL");
    radius_delta = radius - 400;
    segs = (sint32)((uint32)((uint64)((sint64)(sint32)radius_delta * (sint32)0xEA0EA0EB) >> 32) + radius_delta) >> 6;
    segs -= (sint32)radius_delta >> 31;
    segs += 10;
    if (segs >= 32)
        segs = 31;
    if (segs < 10)
        segs = 10;
    angle_step = 4096u / segs;
    angle = 0;
    vertex_idx = 0;
    for (seg_idx = 0; seg_idx < (uint32)segs; ++seg_idx)
    {
        setlen(&ring->packets[0][seg_idx][0], 3u);
        ring->packets[0][seg_idx][0].rgbc.code = (uint8)0x40;
        ring->packets[0][seg_idx][0].rgbc.r = (uint8)color;
        ring->packets[0][seg_idx][0].rgbc.g = (uint8)(color >> 8);
        setlen(&ring->packets[0][seg_idx][1], 3u);
        ring->packets[0][seg_idx][1].rgbc.code = (uint8)0x40;
        ring->packets[0][seg_idx][0].rgbc.b = (uint8)(color >> 16);
        ring->packets[0][seg_idx][1].rgbc.r = (uint8)((uint8)color >> 1);
        ring->packets[0][seg_idx][1].rgbc.g = (uint8)((uint8)(color >> 8) >> 1);
        setlen(&ring->packets[0][seg_idx][2], 3u);
        ring->packets[0][seg_idx][2].rgbc.code = (uint8)0x40;
        ring->packets[0][seg_idx][1].rgbc.b = (uint8)((uint8)(color >> 16) >> 1);
        ring->packets[0][seg_idx][2].rgbc.r = (uint8)((uint8)color >> 1);
        ring->packets[0][seg_idx][2].rgbc.g = (uint8)((uint8)(color >> 8) >> 1);
        setlen(&ring->packets[1][seg_idx][0], 3u);
        ring->packets[1][seg_idx][0].rgbc.code = (uint8)0x40;
        ring->packets[0][seg_idx][2].rgbc.b = (uint8)((uint8)(color >> 16) >> 1);
        ring->packets[1][seg_idx][0].rgbc.r = (uint8)color;
        ring->packets[1][seg_idx][0].rgbc.g = (uint8)(color >> 8);
        setlen(&ring->packets[1][seg_idx][1], 3u);
        ring->packets[1][seg_idx][0].rgbc.b = (uint8)(color >> 16);
        ring->packets[1][seg_idx][1].rgbc.code = (uint8)0x40;
        ring->packets[1][seg_idx][1].rgbc.r = (uint8)((uint8)color >> 1);
        ring->packets[1][seg_idx][1].rgbc.g = (uint8)((uint8)(color >> 8) >> 1);
        setlen(&ring->packets[1][seg_idx][2], 3u);
        ring->packets[1][seg_idx][2].rgbc.code = (uint8)0x40;
        ring->packets[1][seg_idx][1].rgbc.b = (uint8)((uint8)(color >> 16) >> 1);
        ring->packets[1][seg_idx][2].rgbc.r = (uint8)((uint8)color >> 1);
        ring->packets[1][seg_idx][2].rgbc.g = (uint8)((uint8)(color >> 8) >> 1);
        ring->packets[1][seg_idx][2].rgbc.b = (uint8)((uint8)(color >> 16) >> 1);
        orbit_product = radius * rsin((sint32)angle);
        ring->vertices[vertex_idx].vx = (sint16)((uint32)(orbit_product / 4096));
        orbit_product = radius * rcos((sint32)angle);
        ring->vertices[vertex_idx].vz = (sint16)((uint32)(orbit_product / 4096));
        ring->vertices[vertex_idx].vy = (sint16)0;
        ++vertex_idx;
        angle += angle_step;
    }
    vertex_idx = segs;
    ring->vertices[vertex_idx].vx = (sint16)((uint16)ring->vertices[0].vx);
    ring->vertices[vertex_idx].vz = (sint16)((uint16)ring->vertices[0].vz);
    ring->vertices[vertex_idx].vy = (sint16)((uint16)ring->vertices[0].vy);
    ring->seg_count = segs;
    ring->packet_bank = 0;
    model_scale = scale * scale * 25;
    ring->scale = model_scale;
    if ((sint32)model_scale >= 0x1801)
        ring->scale = 0x1800;
    if (radius == 0)
        phase_step = 0;
    ring->phase_step = phase_step;
    ring->phase = phase_step * 1000;
    ring->radius = radius;
    matrix_set_identity(&front_celestial_matrix);
    matrix_rotate_x(&pitch_matrix, &front_celestial_matrix, front_celestial_view.pitch & 0xFFF);
    matrix_rotate_y(&front_celestial_matrix, &pitch_matrix, (uint32)((sint32)ring->phase % 4096));
    SetRotMatrix(&front_celestial_matrix);
    SetTransMatrix(&front_celestial_matrix);
    seg_count = ring->seg_count;
    seg_idx = 0;
    vertex_idx = 0;
    scr_idx = 0;
    while ((sint32)seg_idx < (sint32)seg_count)
    {
        depth = RotTransPers(&ring->vertices[vertex_idx], &ring->scr_xy[scr_idx], &proj, &flags);
        ring->depth[seg_idx] = depth;
        ++vertex_idx;
        ++scr_idx;
        seg_count = ring->seg_count;
        ++seg_idx;
    }
    initial_depth = ring->depth[0];
    ring->depth[seg_count] = initial_depth;
    seg_count = ring->seg_count;
    initial_x = (uint16)((uint32)ring->scr_xy[0]);
    ring->scr_xy[seg_count] = ring->scr_xy[seg_count] & 0xFFFF0000 | (uint16)initial_x;
    seg_count = ring->seg_count;
    initial_y = (uint16)((uint32)ring->scr_xy[0] >> 16);
    ring->scr_xy[seg_count] = ring->scr_xy[seg_count] & 0x0000FFFFu | (uint32)(uint16)initial_y << 16;
    seg_count = ring->seg_count;
    seg_idx = 0;
    while ((sint32)seg_idx < (sint32)seg_count)
    {
        scr_idx = seg_idx;
        next_scr_idx = seg_idx + 1;
        x0 = (uint16)((uint32)ring->scr_xy[scr_idx]);
        ring->packets[0][seg_idx][0].p[0].x = (sint16)x0;
        ring->packets[0][seg_idx][2].p[0].x = (sint16)x0;
        ring->packets[0][seg_idx][1].p[0].x = (sint16)x0;
        x1 = (uint16)((uint32)ring->scr_xy[next_scr_idx]);
        ring->packets[0][seg_idx][0].p[1].x = (sint16)x1;
        ring->packets[0][seg_idx][2].p[1].x = (sint16)x1;
        ring->packets[0][seg_idx][1].p[1].x = (sint16)x1;
        y0 = (uint16)((uint32)ring->scr_xy[scr_idx] >> 16);
        ring->packets[0][seg_idx][0].p[0].y = (sint16)y0;
        y1 = (uint16)((uint32)ring->scr_xy[next_scr_idx] >> 16);
        lower_base_y0 = (uint16)ring->packets[0][seg_idx][0].p[0].y;
        ring->packets[0][seg_idx][0].p[1].y = (sint16)y1;
        upper_base_y0 = (uint16)ring->packets[0][seg_idx][0].p[0].y;
        ring->packets[0][seg_idx][2].p[0].y = (sint16)(lower_base_y0 + 1);
        lower_base_y1 = (uint16)ring->packets[0][seg_idx][0].p[1].y;
        ring->packets[0][seg_idx][1].p[0].y = (sint16)(upper_base_y0 - 1);
        upper_base_y1 = (uint16)ring->packets[0][seg_idx][0].p[1].y;
        ring->packets[0][seg_idx][2].p[1].y = (sint16)(lower_base_y1 + 1);
        ring->packets[0][seg_idx][1].p[1].y = (sint16)(upper_base_y1 - 1);
        x0 = (uint16)((uint32)ring->scr_xy[scr_idx]);
        ring->packets[1][seg_idx][0].p[0].x = (sint16)x0;
        ring->packets[1][seg_idx][2].p[0].x = (sint16)x0;
        ring->packets[1][seg_idx][1].p[0].x = (sint16)x0;
        x1 = (uint16)((uint32)ring->scr_xy[next_scr_idx]);
        ring->packets[1][seg_idx][0].p[1].x = (sint16)x1;
        ring->packets[1][seg_idx][2].p[1].x = (sint16)x1;
        ring->packets[1][seg_idx][1].p[1].x = (sint16)x1;
        y0 = (uint16)((uint32)ring->scr_xy[scr_idx] >> 16);
        ring->packets[1][seg_idx][0].p[0].y = (sint16)y0;
        upper_base_y0 = (uint16)ring->packets[1][seg_idx][0].p[0].y;
        y1 = (uint16)((uint32)ring->scr_xy[next_scr_idx] >> 16);
        ring->packets[1][seg_idx][0].p[1].y = (sint16)y1;
        ring->packets[1][seg_idx][1].p[0].y = (sint16)(upper_base_y0 - 1);
        upper_base_y1 = (uint16)ring->packets[1][seg_idx][0].p[1].y;
        lower_base_y1 = (uint16)ring->packets[1][seg_idx][0].p[1].y;
        ring->packets[1][seg_idx][1].p[1].y = (sint16)(upper_base_y1 - 1);
        lower_base_y0 = (uint16)ring->packets[1][seg_idx][0].p[0].y;
        ring->packets[1][seg_idx][2].p[1].y = (sint16)(lower_base_y1 + 1);
        ring->packets[1][seg_idx][2].p[0].y = (sint16)(lower_base_y0 + 1);
        seg_count = ring->seg_count;
        ++seg_idx;
    }
    table = front_celestial_model_names;
    entry = table;
    name = *table;
    name_idx = 0;
    if ((uint8)*name != 0u)
    {
        for (;;)
        {
            name = *entry;
            len = 0;
            while ((uint8)name[len] != 0u)
            {
                ++len;
            }
            model_name = name;
            len = 0;
            while ((uint8)definition->model[len] != 0u)
            {
                ++len;
            }
            if (strcmp(model_name, definition->model) == 0)
                break;
            ++entry;
            name = *entry;
            name_initial = (uint8)*name;
            ++name_idx;
            if (name_initial == 0)
                break;
        }
        name = table[name_idx];
        match = (uint8)*name != 0u ? (sint32)(name_idx - 3) : -4;
    }
    else
    {
        match = -4;
    }
    ring->model_match = match;
    if (match < 0)
    {
        ring->label = match == -4 ? definition->model : definition->name;
        ring->model_object = NULL;
        return;
    }
    ring->label = definition->name;
    object = front_create_model_object(0, 0, 0, 0, 0);
    object->draw = (OBJECT_CALLBACK){NULL, object_draw_visible, NULL};
    object->draw_prims = (OBJECT_CALLBACK){front_draw_preview_prims, NULL, NULL};
    matrix_set_identity(&object->rot);
    camera = object_pool.player;
    object->motion.coords[0] = 0;
    object->motion.coords[1] = 0;
    object->motion.coords[2] = 0;
    object->motion.angles[OBJECT_YAW] = 0;
    object->motion.angles[OBJECT_PITCH] = 0;
    object->motion.angles[OBJECT_ROLL] = 0;
    object->motion.acceleration.vx = ((uint32)((camera->rot.m[2][0] * 75) >> 12));
    object->motion.acceleration.vy = ((uint32)((camera->rot.m[2][1] * 75) >> 12));
    forward_z = camera->rot.m[2][2];
    object->update = (OBJECT_CALLBACK){NULL, NULL, object_noop};
    object->render.scale_shift = 0xFFFFFFFC;
    forward_z *= 75;
    object->motion.acceleration.vz = ((uint32)(forward_z >> 12));
    object->action.planet.yaw_step = ring->scale;
    object->normalization_ticks = 360;
    object->action.planet.accumulated = 0;
    object->action.planet.gradient = 0;
    XASSERT((uint32)match < MODEL_CAPACITY);
    object->mesh = &model_table.recs[(uint32)match].mesh;
    object->imported = 0;
    if (!object->mesh->vertices)
        object->mesh = &model_table.recs[0].mesh;
    ring->model_object = object;
}

static void front_draw_celestial_marker(const sint16 *point, uint32 bucket, uint32 color_idx)
{
    uint32 color, packet_offset, code, left_u, end_u, top_v, width_words, top_v_copy, height, right_u, bottom_v, shift;
    POLY_FT4 *poly;
    sint32 format;
    uint16 page, clut;
    FUNCTION_MARKER(0x800AF2C8, "FRONT.OVL");
    color = front_celestial_marker_colors[color_idx];
    packet_offset = front_render.active->list.used;
    poly = render_packet_at(&front_render.active->list, packet_offset, sizeof(*poly));
    format = tex_atlas[471].depth;
    setlen(poly, 9);
    poly->rgbc.code = (uint8)0x2C;
    poly->rgbc.r = (uint8)color;
    poly->rgbc.g = (uint8)(color >> 8);
    poly->rgbc.b = (uint8)(color >> 16);
    poly->p[0].xy.x = (sint16)((uint32)(uint16)point[0] - 12);
    poly->p[0].xy.y = (sint16)((uint32)(uint16)point[1] - 12);
    poly->p[1].xy.x = (sint16)((uint32)(uint16)point[0] + 12);
    poly->p[1].xy.y = (sint16)((uint32)(uint16)point[1] - 12);
    poly->p[2].xy.x = (sint16)((uint32)(uint16)point[0] - 12);
    poly->p[2].xy.y = (sint16)((uint32)(uint16)point[1] + 12);
    poly->p[3].xy.x = (sint16)((uint32)(uint16)point[0] + 12);
    poly->p[3].xy.y = (sint16)((uint32)(uint16)point[1] + 12);
    shift = 2u - format & 31;
    page = GetTPage(format, 1, tex_atlas[471].x, tex_atlas[471].y);
    poly->p[1].attr = page;
    clut = GetClut(tex_atlas[471].clut_x, tex_atlas[471].clut_y);
    code = poly->rgbc.code;
    poly->p[0].attr = clut;
    poly->rgbc.code = (uint8)(code | 2);
    poly->p[0].uv.u = (uint8)(((uint16)tex_atlas[471].x & 63u) << shift);
    poly->p[0].uv.v = (uint8)tex_atlas[471].y;
    left_u = poly->p[0].uv.u;
    width_words = tex_atlas[471].width;
    poly->p[2].uv.u = (uint8)left_u;
    end_u = poly->p[0].uv.u;
    end_u += width_words << shift;
    top_v_copy = poly->p[0].uv.v;
    poly->p[1].uv.u = (uint8)(end_u - 1);
    top_v = poly->p[0].uv.v;
    poly->p[1].uv.v = (uint8)top_v_copy;
    height = (uint8)tex_atlas[471].height;
    poly->p[2].uv.v = (uint8)(top_v + height - 1);
    right_u = poly->p[1].uv.u;
    bottom_v = poly->p[2].uv.v;
    poly->p[3].uv.u = (uint8)right_u;
    poly->p[3].uv.v = (uint8)bottom_v;
    front_enqueue(bucket, poly);
    front_render.active->list.used = packet_offset + 40;
}

static void front_draw_celestial_ring(FRONT_CELESTIAL_RING *ring)
{
    MATRIX pitch_matrix;
    VECTOR orbit_pos;
    sint16 point[2];
    sint32 scr_xy, proj, flags, marker_depth, seg_bucket;
    GAME_OBJECT *object;
    uint32 model_scale, angle, prev_bank, radius;
    uint32 *ot;
    uint32 seg_idx, seg_count, bank;
    LINE_F2 *line;
    FUNCTION_MARKER(0x800AF4E0, "FRONT.OVL");
    camera_state.view.m[2][1] = 0;
    camera_state.view.m[2][0] = 0;
    camera_state.view.m[1][2] = 0;
    camera_state.view.m[1][0] = 0;
    camera_state.view.m[0][2] = 0;
    camera_state.view.m[0][1] = 0;
    camera_state.view.m[2][2] = 512;
    camera_state.view.m[1][1] = 512;
    camera_state.view.m[0][0] = 512;
    camera_state.view.t[0] = 0;
    camera_state.view.t[1] = 0;
    camera_state.view.t[2] = 0;
    matrix_set_identity(&front_celestial_matrix);
    matrix_rotate_x(&pitch_matrix, &front_celestial_matrix, front_celestial_view.pitch & 0xFFF);
    matrix_rotate_y(&front_celestial_matrix, &pitch_matrix, (uint32)((sint32)ring->phase / 4096 % 4096));
    object = ring->model_object;
    ring->phase += ring->phase_step;
    if (object != NULL)
    {
        ApplyMatrix(&front_celestial_matrix, &ring->vertices[0], &orbit_pos);
        object = ring->model_object;
        object->motion.coords[0] = orbit_pos.vx;
        object = ring->model_object;
        object->motion.coords[1] = orbit_pos.vy;
        object = ring->model_object;
        object->motion.coords[2] = orbit_pos.vz;
        ot = hd_active() ? NULL : front_render.active->ot;
        radius = ring->radius;
        render_state.ot_base = ot;
        render_state.ot_count = FRONT_BUCKETS;
        render_state.list = &front_render.active->list;
        object = ring->model_object;
        front_configure_preview_lighting(object, radius == 0 ? 1 : 0);
        object = ring->model_object;
        object->rot.m[2][1] = (sint16)0;
        object->rot.m[2][0] = (sint16)0;
        object->rot.m[1][2] = (sint16)0;
        object->rot.m[1][0] = (sint16)0;
        object->rot.m[0][2] = (sint16)0;
        object->rot.m[0][1] = (sint16)0;
        object = ring->model_object;
        model_scale = (uint16)ring->scale;
        object->rot.m[2][2] = (sint16)model_scale;
        object->rot.m[1][1] = (sint16)model_scale;
        object->rot.m[0][0] = (sint16)model_scale;
        object = ring->model_object;
        front_apply_object_rot(object);
        object = ring->model_object;
        object_invoke(object->draw, object);
        object = ring->model_object;
        angle = object->motion.angles[OBJECT_YAW];
        object->motion.prev_angles[OBJECT_YAW] = angle;
        object = ring->model_object;
        angle = object->motion.angles[OBJECT_PITCH];
        object->motion.prev_angles[OBJECT_PITCH] = angle;
        object = ring->model_object;
        angle = object->motion.angles[OBJECT_ROLL];
        object->motion.prev_angles[OBJECT_ROLL] = angle;
        front_font.bank = 0x53;
        SetRotMatrix(&front_celestial_matrix);
        SetTransMatrix(&front_celestial_matrix);
        RotTransPers(&ring->vertices[0], &scr_xy, &proj, &flags);
        point[0] = (sint16)scr_xy;
        point[1] = (sint16)((uint32)scr_xy >> 16);
    }
    else
    {
        front_font.bank = 0x53;
        SetRotMatrix(&front_celestial_matrix);
        SetTransMatrix(&front_celestial_matrix);
        marker_depth = RotTransPers(&ring->vertices[0], &scr_xy, &proj, &flags);
        point[0] = (sint16)scr_xy;
        point[1] = (sint16)((uint32)scr_xy >> 16);
        front_draw_celestial_marker(point, marker_depth / 32, 0 - ring->model_match);
    }
    front_draw_colored_text(ring->label, point[0], point[1], 0x808080);
    prev_bank = ring->packet_bank;
    bank = prev_bank == 0 ? 0 : 1;
    seg_count = ring->seg_count;
    seg_idx = 0;
    while ((sint32)seg_idx < (sint32)seg_count)
    {
        seg_bucket = (sint32)(ring->depth[seg_idx] + ring->depth[seg_idx + 1]) / 32;
        line = ring->packets[bank][seg_idx];
        front_enqueue(seg_bucket, line);
        seg_count = ring->seg_count;
        ++seg_idx;
    }
    ring->packet_bank = (prev_bank == 0 ? 1 : 0);
}

static uint32 front_count_celestial_descendants(const FRONT_CELESTIAL_RECORD *node)
{
    uint32 offset, children_seen, child_count;
    const FRONT_CELESTIAL_RECORD *child;
    FUNCTION_MARKER(0x800AF8F8, "FRONT.OVL");
    child_count = node->children;
    children_seen = 0;
    offset = 0;
    if ((sint32)child_count > 0)
    {
        offset = 1;
        do
        {
            child = node + offset;
            if ((sint32)child->children > 0)
                offset += front_count_celestial_descendants(child);
            child_count = node->children;
            ++children_seen;
            ++offset;
        } while ((sint32)children_seen < (sint32)child_count);
        --offset;
    }
    return offset;
}

static void front_init_celestial_overview(void)
{
    uint32 max_size, max_period, orbit_size, radius_numerator, next_kind, root_size;
    const FRONT_CELESTIAL_RECORD *base, *node;
    uint32 period_divisor, phase_step, rec_idx, ring_count, rec_offset;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800AF98C, "FRONT.OVL");
    front_celestial_view.pitch = (uint16)400;
    front_celestial_view.ring_count = 0;
    front_celestial_view.entry_val = (uint16)0xFA88;
    max_size = 1;
    matrix_set_identity(&front_celestial_matrix);
    front_celestial_matrix.t[0] = 0xFFFFFA88;
    front_celestial_matrix.t[1] = 0xFFFFFE16;
    front_celestial_matrix.t[2] = 8100;
    max_period = 1;
    front_create_preview_camera();
    video_view.geom_x = 320;
    video_view.geom_y = 240;
    SetGeomOffset(320, 240);
    SetGeomScreen(400);
    node = front_celestial_catalog.cur_system;
    if (node->kind[0] != 'F')
    {
        do
        {
            orbit_size = node->orbit_size;
            if ((sint32)max_size < (sint32)orbit_size)
                max_size = orbit_size;
            if ((sint32)max_period < (sint32)node->period)
                max_period = node->period;
            ++node;
        } while (node->kind[0] != 'F');
    }
    max_period = SquareRoot0((sint32)((max_period + 1) << 12));
    if ((sint32)max_size <= 65535)
    {
        max_size = (sint32)SquareRoot0((sint32)(max_size << 12)) / 4096;
    }
    else
    {
        max_size = (sint32)SquareRoot0((sint32)max_size) / 64;
    }
    ring_count = 0;
    base = front_celestial_catalog.cur_system;
    rec_idx = 0;
    ring = front_celestial_rings;
    if (base->kind[0] != 'F')
    {
        do
        {
            rec_offset = rec_idx;
            node = base + rec_offset;
            period_divisor = (sint32)SquareRoot0((sint32)(node->period << 12)) / 4096;
            base = front_celestial_catalog.cur_system;
            orbit_size = (base + rec_offset)->orbit_size;
            ++period_divisor;
            if ((sint32)orbit_size <= 65535)
            {
                root_size = (sint32)SquareRoot0((sint32)(orbit_size << 12)) / 4096;
            }
            else
            {
                root_size = (sint32)SquareRoot0((sint32)orbit_size) / 64;
            }
            if (period_divisor == 0 || period_divisor == 0xFFFFFFFF && max_period == 0x80000000)
                abort();
            phase_step = (sint32)max_period / (sint32)period_divisor;
            radius_numerator = root_size << 12;
            if (max_size == 0 || max_size == 0xFFFFFFFF && radius_numerator == 0x80000000)
                abort();
            base = front_celestial_catalog.cur_system;
            node = base + rec_offset;
            base = front_celestial_catalog.cur_system;
            front_init_celestial_ring(ring, ((uint32)((sint32)radius_numerator / (sint32)max_size)), 0x206060, (base + rec_offset)->scale, phase_step, node);
            base = front_celestial_catalog.cur_system;
            node = base + rec_offset;
            if ((sint32)node->children > 0 && (sint32)node->orbit_size > 0)
            {
                base = front_celestial_catalog.cur_system;
                rec_idx += front_count_celestial_descendants(base + rec_offset);
            }
            ++rec_idx;
            ++ring;
            base = front_celestial_catalog.cur_system;
            node = base + rec_idx;
            next_kind = node->kind[0];
            ++ring_count;
        } while (next_kind != 'F');
    }
    front_celestial_view.ring_count = ring_count;
}

static void front_init_sel_celestial_system(void)
{
    uint32 max_size, max_period, orbit_size, radius_numerator, scale_numerator;
    const FRONT_CELESTIAL_RECORD *sel_body, *system_node, *node;
    uint32 child_count, children_seen, rec_idx, radius, phase_step, scale_base;
    uint32 period_divisor, root_size, ring_count, rec_offset;
    const FRONT_CELESTIAL_RECORD *definition;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800AFD54, "FRONT.OVL");
    front_celestial_view.pitch = (uint16)400;
    front_celestial_view.ring_count = 0;
    front_celestial_view.entry_val = (uint16)0xFA88;
    max_size = 1;
    matrix_set_identity(&front_celestial_matrix);
    front_celestial_matrix.t[0] = 0xFFFFFA88;
    front_celestial_matrix.t[1] = 0xFFFFFE16;
    front_celestial_matrix.t[2] = 8100;
    max_period = 1;
    front_create_preview_camera();
    video_view.geom_x = 320;
    video_view.geom_y = 240;
    SetGeomOffset(320, 240);
    SetGeomScreen(400);
    sel_body = front_celestial_catalog.sel_body;
    child_count = sel_body->children;
    children_seen = 0;
    if ((sint32)child_count > 0)
    {
        system_node = front_celestial_catalog.cur_system + 1;
        node = sel_body + 1;
        do
        {
            orbit_size = node->orbit_size;
            if ((sint32)max_size < (sint32)orbit_size)
                max_size = orbit_size;
            if ((sint32)max_period < (sint32)system_node->period)
                max_period = node->period;
            ++system_node;
            ++children_seen;
            ++node;
        } while ((sint32)children_seen < (sint32)child_count);
    }
    max_period = SquareRoot0((sint32)((max_period + 1) << 12));
    if ((sint32)max_size <= 65535)
    {
        max_size = (sint32)SquareRoot0((sint32)(max_size << 12)) / 4096;
    }
    else
    {
        max_size = (sint32)SquareRoot0((sint32)max_size) / 64;
    }
    sel_body = front_celestial_catalog.sel_body;
    definition = front_celestial_catalog.sel_body;
    scale_base = (sint32)((sel_body->scale + 1) << 8) / 20;
    front_init_celestial_ring(front_celestial_rings, 0, 0x206060, 20, 0, definition);
    front_celestial_rings[0].model_object->render.color = 0x00FFFFFF;
    rec_idx = 1;
    sel_body = front_celestial_catalog.sel_body;
    ring_count = 1;
    child_count = sel_body->children;
    children_seen = 0;
    ring = &front_celestial_rings[1];
    if ((sint32)child_count > 0)
    {
        do
        {
            rec_offset = rec_idx;
            period_divisor = (sint32)SquareRoot0((sint32)((sel_body + rec_offset)->period << 12)) / 4096;
            sel_body = front_celestial_catalog.sel_body;
            orbit_size = (sel_body + rec_offset)->orbit_size;
            ++period_divisor;
            if ((sint32)orbit_size <= 65535)
            {
                root_size = (sint32)SquareRoot0((sint32)(orbit_size << 12)) / 4096;
            }
            else
            {
                root_size = (sint32)SquareRoot0((sint32)orbit_size) / 64;
            }
            radius_numerator = root_size << 12;
            if (max_size == 0 || max_size == 0xFFFFFFFF && radius_numerator == 0x80000000)
                abort();
            radius = (sint32)radius_numerator / (sint32)max_size;
            if (period_divisor == 0 || period_divisor == 0xFFFFFFFF && max_period == 0x80000000)
                abort();
            phase_step = (sint32)max_period / (sint32)period_divisor;
            sel_body = front_celestial_catalog.sel_body;
            scale_numerator = (sel_body + rec_offset)->scale;
            scale_numerator = (scale_numerator + 1) << 8;
            if (scale_base == 0 || scale_base == 0xFFFFFFFF && scale_numerator == 0x80000000)
                abort();
            sel_body = front_celestial_catalog.sel_body;
            definition = sel_body + rec_offset;
            front_init_celestial_ring(ring, radius, 0x206060, ((uint32)((sint32)scale_numerator / (sint32)scale_base)), phase_step, definition);
            sel_body = front_celestial_catalog.sel_body;
            front_celestial_catalog.bodies[children_seen] = sel_body + rec_offset;
            sel_body = front_celestial_catalog.sel_body;
            front_celestial_catalog.body_count = ring_count;
            node = sel_body + rec_offset;
            if ((sint32)node->children > 0 && (sint32)node->orbit_size > 0)
            {
                sel_body = front_celestial_catalog.sel_body;
                rec_idx += front_count_celestial_descendants(sel_body + rec_offset);
            }
            ++rec_idx;
            ++ring;
            sel_body = front_celestial_catalog.sel_body;
            child_count = sel_body->children;
            ++children_seen;
            ++ring_count;
        } while ((sint32)children_seen < (sint32)child_count);
    }
    front_celestial_view.ring_count = ring_count;
}

static const FRONT_CELESTIAL_RECORD *front_catalog_systems(void)
{
    uint32 system_start, action_idx, actions_left, rec_count, recs_seen, rec_idx, kind, system_idx;
    const FRONT_CELESTIAL_RECORD *base;
    FUNCTION_MARKER(0x800B023C, "FRONT.OVL");
    system_start = 1;
    front_celestial_catalog.system_count = 0;
    action_idx = 14;
    actions_left = 15;
    do
    {
        front_menu.action_state[action_idx] = 2;
        --action_idx;
        --actions_left;
    } while (actions_left != 0);
    rec_count = front_celestial_catalog.rec_count;
    recs_seen = 0;
    rec_idx = 0;
    while ((sint32)recs_seen < (sint32)rec_count)
    {
        if (system_start != 0)
        {
            system_idx = front_celestial_catalog.system_count;
            base = front_celestial_catalog.recs;
            front_celestial_catalog.systems[system_idx] = base + rec_idx;
            system_idx = front_celestial_catalog.system_count;
            front_menu.action_state[system_idx] = (uint8)0;
            system_start = 0;
            front_celestial_catalog.system_count += 1;
        }
        base = front_celestial_catalog.recs;
        kind = (base + rec_idx)->kind[0];
        if (kind == 'F')
            system_start = 1;
        rec_count = front_celestial_catalog.rec_count;
        ++recs_seen;
        ++rec_idx;
    }
    front_celestial_catalog.cur_system = front_celestial_catalog.systems[0];
    return front_celestial_catalog.cur_system;
}

static const FRONT_CELESTIAL_RECORD *front_load_celestial_systems(void)
{
    uint32 bytes;
    FRONT_CELESTIAL_RECORD *buffer;
    FUNCTION_MARKER(0x800B033C, "FRONT.OVL");
    front_celestial_catalog.cur_system = NULL;
    front_celestial_catalog.systems[0] = NULL;
    bytes = disc_file_size("ALL.SLR");
    front_celestial_catalog.rec_count = (uint32)(bytes / sizeof(*buffer));
    buffer = (FRONT_CELESTIAL_RECORD *)malloc(bytes);
    if (!buffer && bytes)
        abort();
    front_celestial_catalog.recs = buffer;
    front_update_campaign_access_flags();
    buffer = front_celestial_catalog.recs;
    res_load_into("ALL.SLR", buffer, bytes);
    return front_catalog_systems();
}

static const CELESTIAL_AUDIO celestial_audio[] = {
    // gallonigher
    {269, 201, 279, 181, 132},
    {258, 224, 317, 164, 135},
    {259, 313, 220, 169, 127},
    {273, 268, 203, 190, 128},
    {207, 231, 321, 153, 137},
    {212, 235, 306, 145, 176},
    {208, 230, 320, 141, 138},
    {281, 253, 286, 149, 133},
    {-2,  -2,  -2,  -2,  -2 },
    // diomedes
    {276, 200, 278, 147, 136},
    {275, 311, 218, 148, 134},
    {217, 228, 318, 150, 142},
    {246, 290, 256, 189, 168},
    {264, 270, 204, 174, 139},
    {265, 222, 315, 186, 178},
    {262, 288, 254, 171, 177},
    {266, 314, 221, 119, 185},
    {-2,  -2,  -2,  -2,  -2 },
    // alpha-centauri
    {287, 219, 312, 163, 170},
    {227, 297, 243, 156, 124},
    {206, 249, 301, 162, 118},
    {225, 296, 242, 154, 180},
    {214, 216, 261, 194, 130},
    {309, 209, 263, 196, 131},
    {304, 282, 250, 191, 123},
    {-2,  -2,  -2,  -2,  -2 },
    // draco
    {215, 293, 257, 151, 172},
    {248, 223, 316, 167, 126},
    {199, 238, 308, 188, 182},
    {240, 233, 305, 161, 183},
    {319, 283, 251, 197, 192},
    {267, 289, 255, 187, 129},
    {294, 241, 295, 158, 122},
    {-1,  -1,  -1,  -1,  -1 },
    {-2,  -2,  -2,  -2,  -2 },
    // sol
    {271, 284, 252, 195, 193},
    {292, 277, 198, 152, 125},
    {239, 234, 291, 160, 179},
    {229, 232, 303, 157, 140},
    {213, 300, 247, 144, 175},
    {211, 205, 274, 146, 121},
    {237, 299, 245, 159, 117},
    {210, 236, 307, 143, 184},
    {260, 280, 202, 165, 120},
    {226, 298, 244, 155, 173},
    {-2,  -2,  -2,  -2,  -2 },
};

static const CELESTIAL_AUDIO *const system_audio_tables[5] = {
    &celestial_audio[0],
    &celestial_audio[9],
    &celestial_audio[18],
    &celestial_audio[26],
    &celestial_audio[35],
};

void front_init_system_database(void)
{
    uint32 system_idx, intro_clip;
    FUNCTION_MARKER(0x800B03E0, "FRONT.OVL");
    camera_state.mode = 3;
    camera_state.view.m[2][1] = 0;
    camera_state.view.m[2][0] = 0;
    camera_state.view.m[1][2] = 0;
    camera_state.view.m[1][0] = 0;
    camera_state.view.m[0][2] = 0;
    camera_state.view.m[0][1] = 0;
    camera_state.view.m[2][2] = 512;
    camera_state.view.m[1][1] = 512;
    camera_state.view.m[0][0] = 512;
    camera_state.view.t[0] = 0;
    camera_state.view.t[1] = 0;
    camera_state.view.t[2] = 0;
    strcpy(front_menu.strings[0], "SYSTEM DATABASE");
    if (front_celestial_first_load != 0)
    {
        front_celestial_first_load = 0;
        front_celestial_view.retain_database = (uint16)0;
    }
    if ((sint16)front_celestial_view.retain_database != 0)
    {
        front_celestial_view.retain_database = (uint16)0;
        front_catalog_systems();
    }
    else
    {
        front_prepare_model_bundle("GAVPLAN.BND");
        front_load_celestial_systems();
        front_reset_viewer_controls();
        disc_wait_stream();
        frame_advance(1);
        if (front_celestial_catalog.cur_system != 0)
        {
            front_init_celestial_overview();
            front_celestial_catalog.system_audio = system_audio_tables[0];
            intro_clip = front_celestial_catalog.system_audio->introduction;
            if ((sint32)intro_clip >= 0)
            {
                stream_request_voice(database_clip(intro_clip), &audio_settings.voice, 1, 0, NULL);
            }
        }
    }
    if (cheat_enabled[1] == 0)
    {
        for (system_idx = 0; system_idx < 5; ++system_idx)
        {
            if (front_celestial_catalog.accessible[system_idx] == 0)
                front_menu.action_state[system_idx] = (uint8)1;
        }
    }
}

void front_update_system_database(void)
{
    uint32 action, intro_clip;
    const FRONT_CELESTIAL_RECORD *cur_system, *sel_system;
    uint32 ring_idx, ring_count;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B0638, "FRONT.OVL");
    action = (sint32)(sint16)front_flow.sel_action;
    cur_system = front_celestial_catalog.cur_system;
    XASSERT(action >= 31u && action < 36u);
    sel_system = front_celestial_catalog.systems[action - 31];
    if (cur_system != sel_system)
    {
        front_celestial_catalog.cur_system = sel_system;
        front_celestial_catalog.system_audio = system_audio_tables[action - 31];
        intro_clip = front_celestial_catalog.system_audio->introduction;
        if ((sint32)intro_clip >= 0)
        {
            stream_request_voice(database_clip(intro_clip), &audio_settings.voice, 1, 0, NULL);
        }
        if (front_celestial_catalog.cur_system == 0)
        {
            front_celestial_view.frame_counter += 1;
            front_draw_viewer_controls();
            return;
        }
        front_init_celestial_overview();
    }
    if (front_celestial_catalog.cur_system != 0)
    {
        camera_dispatch();
        ring_count = front_celestial_view.ring_count;
        ring_idx = 0;
        ring = front_celestial_rings;
        while ((sint32)ring_idx < (sint32)ring_count)
        {
            front_draw_celestial_ring(ring);
            ring_count = front_celestial_view.ring_count;
            ++ring_idx;
            ++ring;
        }
    }
    front_celestial_view.frame_counter += 1;
    front_draw_viewer_controls();
}

void front_draw_system_database(void)
{
    uint32 ring_count, ring_idx;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B078C, "FRONT.OVL");
    if (front_celestial_catalog.cur_system != 0)
    {
        camera_dispatch();
        ring_count = front_celestial_view.ring_count;
        ring_idx = 0;
        ring = front_celestial_rings;
        while ((sint32)ring_idx < (sint32)ring_count)
        {
            front_draw_celestial_ring(ring);
            ring_count = front_celestial_view.ring_count;
            ++ring_idx;
            ++ring;
        }
    }
    front_celestial_view.frame_counter += 1;
    front_draw_viewer_controls();
}

void front_copy_sel_system_name(void)
{
    FUNCTION_MARKER(0x800B084C, "FRONT.OVL");
    front_celestial_view.retain_database = (uint16)1;
    front_celestial_view.preserve_overview = (uint16)1;
    strcpy(front_celestial_catalog.system_name, front_menu.strings[((sint16)front_flow.sel_action) - 30u]);
    front_uppercase_text(front_celestial_catalog.system_name);
}

uint32 front_retain_system_database(void)
{
    FUNCTION_MARKER(0x800B0890, "FRONT.OVL");
    front_celestial_view.retain_database = (uint16)1;
    front_celestial_view.preserve_overview = (uint16)0;
    return 1;
}

void front_free_system_database(void)
{
    FUNCTION_MARKER(0x800B08AC, "FRONT.OVL");
    if ((sint16)front_celestial_view.retain_database == 0)
    {
        object_remove_all();
        object_init_pool();
        front_free_preview_models();
        free(front_celestial_catalog.recs);
        front_celestial_catalog.recs = NULL;
    }
    stream_stop();
}

void front_restore_system_database_title(void)
{
    FUNCTION_MARKER(0x800B0908, "FRONT.OVL");
    front_celestial_view.audio_playing = (uint16)0;
    strcpy(front_menu.strings[0], front_celestial_catalog.system_name);
}

void front_close_system_body_menu(void)
{
    FUNCTION_MARKER(0x800B093C, "FRONT.OVL");
    if (((uint32)(sint32)(sint16)front_celestial_view.audio_playing) == 0)
    {
        stream_stop();
        return;
    }
    front_celestial_view.audio_playing = (uint16)0;
}

void front_init_system_body_menu(void)
{
    uint32 action_idx, actions_left, next_kind;
    const char *src_name;
    const FRONT_CELESTIAL_RECORD *head;
    uint32 rec_idx, body_count, rec_offset;
    const FRONT_CELESTIAL_RECORD *node;
    FUNCTION_MARKER(0x800B0988, "FRONT.OVL");
    head = front_celestial_catalog.cur_system;
    front_celestial_view.sel_ready = (uint16)0;
    if (head != 0 && (sint16)front_celestial_view.preserve_overview == 0)
    {
        front_init_celestial_overview();
        front_celestial_view.preserve_overview = (uint16)0;
    }
    action_idx = 14;
    actions_left = 15;
    do
    {
        front_menu.action_state[action_idx] = 2;
        --action_idx;
        --actions_left;
    } while (actions_left != 0);
    strcpy(front_menu.strings[0], front_celestial_catalog.system_name);
    head = front_celestial_catalog.cur_system;
    rec_idx = 1;
    body_count = 0;
    if (head == 0)
        return;
    if ((head + 1)->kind[0] != 'F')
    {
        do
        {
            head = front_celestial_catalog.cur_system;
            if (body_count >= 20)
                abort();
            rec_offset = rec_idx;
            src_name = (head + rec_offset)->name;
            strcpy(front_menu.strings[body_count + 1], src_name);
            front_menu.action_state[body_count] = (uint8)0;
            head = front_celestial_catalog.cur_system;
            front_celestial_catalog.bodies[body_count] = head + rec_offset;
            head = front_celestial_catalog.cur_system;
            node = head + rec_offset;
            if ((sint32)node->children > 0 && (sint32)node->orbit_size > 0)
            {
                head = front_celestial_catalog.cur_system;
                rec_idx += front_count_celestial_descendants(head + rec_offset);
            }
            ++rec_idx;
            head = front_celestial_catalog.cur_system;
            node = head + rec_idx;
            next_kind = node->kind[0];
            ++body_count;
        } while (next_kind != 'F');
    }
    head = front_celestial_catalog.cur_system;
    src_name = head->name;
    if (strcmp(src_name, "Helios") == 0)
    {
        --body_count;
        front_menu.action_state[body_count] = (uint8)2;
    }
    front_celestial_catalog.body_count = body_count;
}

static void front_draw_system_selection_link(uint32 row_spacing)
{
    MATRIX pitch_matrix;
    sint16 points[6];
    sint32 scr_xy, proj, flags, proj_x;
    uint32 action, panel_x, top, row_offset;
    FRONT_CELESTIAL_RING *ring;
    FRONT_LINK *panel;
    FUNCTION_MARKER(0x800B0B60, "FRONT.OVL");
    action = (sint32)(sint16)front_flow.sel_action;
    ring = &front_celestial_rings[action - 30];
    matrix_set_identity(&front_celestial_matrix);
    matrix_rotate_x(&pitch_matrix, &front_celestial_matrix, front_celestial_view.pitch & 0xFFF);
    matrix_rotate_y(&front_celestial_matrix, &pitch_matrix, (uint32)((sint32)ring->phase / 4096 % 4096));
    SetRotMatrix(&front_celestial_matrix);
    SetTransMatrix(&front_celestial_matrix);
    RotTransPers(&ring->vertices[0], &scr_xy, &proj, &flags);
    row_offset = row_spacing * (((sint16)front_flow.sel_action) - 31u);
    panel = front_links.sliding_pane;
    panel_x = panel->x;
    points[0] = (sint16)panel_x;
    top = panel->y;
    top += row_offset + 74;
    proj_x = (sint16)scr_xy;
    points[1] = (sint16)top;
    if (((sint16)panel_x) < proj_x)
    {
        points[2] = (sint16)proj_x;
        points[3] = (sint16)top;
        points[4] = (sint16)scr_xy;
        points[5] = (sint16)((uint32)scr_xy >> 16);
        front_draw_embossed_line(points, 0x808080, 0);
        front_draw_embossed_line(points + 2, 0x808080, 0);
    }
}

void front_update_system_body_menu(void)
{
    uint32 ring_count, ring_idx, action;
    const FRONT_CELESTIAL_RECORD *sel_body;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B0D74, "FRONT.OVL");
    if (front_celestial_catalog.cur_system != 0)
    {
        camera_dispatch();
        ring_count = front_celestial_view.ring_count;
        if ((sint32)ring_count > 0)
        {
            ring_idx = 0;
            ring = front_celestial_rings;
            do
            {
                front_draw_celestial_ring(ring);
                ring_count = front_celestial_view.ring_count;
                ++ring_idx;
                ++ring;
            } while ((sint32)ring_idx < (sint32)ring_count);
            ring_count = front_celestial_view.ring_count;
        }
    }
    else
    {
        ring_count = front_celestial_view.ring_count;
    }
    if ((sint32)ring_count >= 2)
    {
        action = (sint32)(sint16)front_flow.sel_action;
        XASSERT(action >= 31u && action < 40u && front_celestial_catalog.system_audio != NULL);
        sel_body = front_celestial_catalog.bodies[action - 31];
        front_celestial_catalog.body_audio = &front_celestial_catalog.system_audio[action - 30];
        front_celestial_catalog.sel_body = sel_body;
        front_draw_system_selection_link(30);
    }
    else
    {
        front_celestial_catalog.sel_body = NULL;
    }
    front_celestial_view.frame_counter += 1;
    front_draw_viewer_controls();
}

uint32 front_init_sel_body_view(void)
{
    const char *src_name;
    const FRONT_CELESTIAL_RECORD *node;
    FUNCTION_MARKER(0x800B0E84, "FRONT.OVL");
    front_configure_layer(0, 0, 0xA9);
    if ((sint16)front_celestial_view.sel_ready == 0)
    {
        node = front_celestial_catalog.sel_body;
        src_name = node->name;
        strcpy(front_menu.strings[0], src_name);
        front_uppercase_text(front_menu.strings[0]);
        front_init_sel_celestial_system();
    }
    node = front_celestial_catalog.sel_body;
    front_celestial_view.sel_ready = (uint16)1;
    if (node->children == 0)
        front_menu.action_state[3] = (uint8)2;
    return 2;
}

void front_restore_sel_body_names(void)
{
    uint32 actions_left, body_count, body_idx, action_idx;

    const char *src_name;
    const FRONT_CELESTIAL_RECORD *node;
    FUNCTION_MARKER(0x800B0F30, "FRONT.OVL");
    front_configure_layer(0, 0xFFFFFFFF, 0xA9);
    front_celestial_view.audio_playing = (uint16)0;
    front_flow.accept_enabled = (uint16)0;
    front_configure_layer(0, 0xFFFFFFFF, 0xA9);
    action_idx = 14;
    actions_left = 15;
    do
    {
        front_menu.action_state[action_idx] = 2;
        --action_idx;
        --actions_left;
    } while (actions_left != 0);
    node = front_celestial_catalog.sel_body;
    src_name = node->name;
    strcpy(front_menu.strings[0], src_name);
    body_count = front_celestial_catalog.body_count;
    body_idx = 0;
    while ((sint32)body_idx < (sint32)body_count)
    {
        if (body_idx >= 20)
            abort();
        node = front_celestial_catalog.bodies[body_idx];
        src_name = node->name;
        strcpy(front_menu.strings[body_idx + 1], src_name);
        front_menu.action_state[body_idx] = (uint8)0;
        body_count = front_celestial_catalog.body_count;
        ++body_idx;
    }
}

void front_update_sel_system_menu(void)
{
    uint32 ring_count, ring_idx;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B1034, "FRONT.OVL");
    if (front_celestial_catalog.sel_body != 0)
    {
        camera_dispatch();
        ring_count = front_celestial_view.ring_count;
        if ((sint32)ring_count > 0)
        {
            ring_idx = 0;
            ring = front_celestial_rings;
            do
            {
                front_draw_celestial_ring(ring);
                ring_count = front_celestial_view.ring_count;
                ++ring_idx;
                ++ring;
            } while ((sint32)ring_idx < (sint32)ring_count);
            ring_count = front_celestial_view.ring_count;
        }
    }
    else
    {
        ring_count = front_celestial_view.ring_count;
    }
    if ((sint32)ring_count >= 2)
        front_draw_system_selection_link(20);
    front_celestial_view.frame_counter += 1;
    front_draw_viewer_controls();
}

void front_draw_sel_system_menu(void)
{
    uint32 ring_count, ring_idx;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B10F4, "FRONT.OVL");
    if (front_celestial_catalog.sel_body != 0)
    {
        camera_dispatch();
        ring_count = front_celestial_view.ring_count;
        ring_idx = 0;
        ring = front_celestial_rings;
        while ((sint32)ring_idx < (sint32)ring_count)
        {
            front_draw_celestial_ring(ring);
            ring_count = front_celestial_view.ring_count;
            ++ring_idx;
            ++ring;
        }
    }
    front_celestial_view.frame_counter += 1;
    front_draw_viewer_controls();
}

void front_finish_sel_body_view(void)
{
    FUNCTION_MARKER(0x800B1190, "FRONT.OVL");
    front_configure_layer(0, front_hints.layers[0].saved_mode, 0xA9);
    if (((uint32)(sint32)(sint16)front_celestial_view.audio_playing) == 0)
    {
        stream_stop();
        return;
    }
    front_celestial_view.audio_playing = (uint16)0;
}

uint32 front_play_system_clip0(void)
{
    const CELESTIAL_AUDIO *audio;
    sint32 clip_id;
    FUNCTION_MARKER(0x800B11F0, "FRONT.OVL");
    audio = front_celestial_catalog.system_audio;
    clip_id = audio->menu_clip0;
    if (clip_id >= 0)
    {
        stream_request_voice(database_clip(clip_id), &audio_settings.voice, 1, 0, NULL);
        front_celestial_view.audio_playing = (uint16)1;
    }
    return 1;
}

uint32 front_play_system_clip1(void)
{
    const CELESTIAL_AUDIO *audio;
    sint32 clip_id;
    FUNCTION_MARKER(0x800B126C, "FRONT.OVL");
    audio = front_celestial_catalog.system_audio;
    clip_id = audio->menu_clip1;
    if (clip_id >= 0)
    {
        stream_request_voice(database_clip(clip_id), &audio_settings.voice, 1, 0, NULL);
        front_celestial_view.audio_playing = (uint16)1;
    }
    return 1;
}

uint32 front_play_system_clip2(void)
{
    const CELESTIAL_AUDIO *audio;
    sint32 clip_id;
    FUNCTION_MARKER(0x800B12E8, "FRONT.OVL");
    audio = front_celestial_catalog.system_audio;
    if (audio->menu_clip1 >= 0)
    {
        clip_id = audio->menu_clip2;
        stream_request_voice(database_clip(clip_id), &audio_settings.voice, 1, 0, NULL);
        front_celestial_view.audio_playing = (uint16)1;
    }
    return 1;
}

uint32 front_play_body_clip0(void)
{
    const CELESTIAL_AUDIO *audio;
    sint32 clip_id;
    FUNCTION_MARKER(0x800B1368, "FRONT.OVL");
    audio = front_celestial_catalog.body_audio;
    clip_id = audio->menu_clip0;
    if (clip_id >= 0)
    {
        stream_request_voice(database_clip(clip_id), &audio_settings.voice, 1, 0, NULL);
        front_celestial_view.audio_playing = (uint16)1;
    }
    return 1;
}

uint32 front_play_body_clip1(void)
{
    const CELESTIAL_AUDIO *audio;
    sint32 clip_id;
    FUNCTION_MARKER(0x800B13E4, "FRONT.OVL");
    audio = front_celestial_catalog.body_audio;
    clip_id = audio->menu_clip1;
    if (clip_id >= 0)
    {
        stream_request_voice(database_clip(clip_id), &audio_settings.voice, 1, 0, NULL);
        front_celestial_view.audio_playing = (uint16)1;
    }
    return 1;
}

uint32 front_play_body_clip2(void)
{
    const CELESTIAL_AUDIO *audio;
    sint32 clip_id;
    FUNCTION_MARKER(0x800B1460, "FRONT.OVL");
    audio = front_celestial_catalog.body_audio;
    if (audio->menu_clip1 >= 0)
    {
        clip_id = audio->menu_clip2;
        stream_request_voice(database_clip(clip_id), &audio_settings.voice, 1, 0, NULL);
        front_celestial_view.audio_playing = (uint16)1;
    }
    return 1;
}

void front_stop_system_audio(void)
{
    FUNCTION_MARKER(0x800B14D8, "FRONT.OVL");
    stream_stop();
}
