#include "game_functions.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef char celestial_record_layout_check[
    offsetof(FRONT_CELESTIAL_RECORD, orbit_size) == 44 && offsetof(FRONT_CELESTIAL_RECORD, period) == 48 &&
    offsetof(FRONT_CELESTIAL_RECORD, scale) == 72 && offsetof(FRONT_CELESTIAL_RECORD, children) == 76 ? 1 : -1];
typedef char celestial_packet_layout_check[
    sizeof(LINE_F2) == 16 && offsetof(LINE_F2, p) == 8 && sizeof(POLY_FT4) == 40 ? 1 : -1];

const char front_celestial_model_name_storage[35][9] = {
    "SUNA", "SUNB", "SUNC", "JUPITER", "MARS",
    "SATURN", "VENUS", "IRIS", "EARTH", "ROCKY",
    "ROCK", "GAS", "BROWN", "DUST", "GRAY",
    "SPIRAL", "SPLASH", "MOON", "SAND", "SEXY",
    "SCARRED", "ORANGE", "GREEN2", "RIVER", "DENSEVEG",
    "PHOSPHER", "LITMOON", "STRIPE", "EMOON", "BLUETUBE",
    "GREEN", "MARS2", "MOUNTAIN", "BENNAY", "",
};

const char *const front_celestial_model_names[35] = {
    front_celestial_model_name_storage[0],
    front_celestial_model_name_storage[1],
    front_celestial_model_name_storage[2],
    front_celestial_model_name_storage[3],
    front_celestial_model_name_storage[4],
    front_celestial_model_name_storage[5],
    front_celestial_model_name_storage[6],
    front_celestial_model_name_storage[7],
    front_celestial_model_name_storage[8],
    front_celestial_model_name_storage[9],
    front_celestial_model_name_storage[10],
    front_celestial_model_name_storage[11],
    front_celestial_model_name_storage[12],
    front_celestial_model_name_storage[13],
    front_celestial_model_name_storage[14],
    front_celestial_model_name_storage[15],
    front_celestial_model_name_storage[16],
    front_celestial_model_name_storage[17],
    front_celestial_model_name_storage[18],
    front_celestial_model_name_storage[19],
    front_celestial_model_name_storage[20],
    front_celestial_model_name_storage[21],
    front_celestial_model_name_storage[22],
    front_celestial_model_name_storage[23],
    front_celestial_model_name_storage[24],
    front_celestial_model_name_storage[25],
    front_celestial_model_name_storage[26],
    front_celestial_model_name_storage[27],
    front_celestial_model_name_storage[28],
    front_celestial_model_name_storage[29],
    front_celestial_model_name_storage[30],
    front_celestial_model_name_storage[31],
    front_celestial_model_name_storage[32],
    front_celestial_model_name_storage[33],
    front_celestial_model_name_storage[34],
};

const uint32 front_celestial_marker_colors[5] = {0x00808080u, 0x00800080u, 0x00001080u, 0x00008080u, 0x00808080u};
uint32 front_celestial_first_load;

FRONT_CELESTIAL_CATALOG front_celestial_catalog;
FRONT_CELESTIAL_RING front_celestial_rings[20];
FRONT_CELESTIAL_VIEW front_celestial_view;
MATRIX front_celestial_transform;

sint32 front_find_celestial_name(const char *name)
{
    uint32 index, length;
    const char *const *entry;
    const char *text;
    FUNCTION_MARKER(0x800AEAE8, "FRONT.OVL");
    entry = front_celestial_model_names;
    text = *entry;
    index = 0u;
    if ((uint8)*text == 0u)
        return -4;
    for (;;) {
        text = *entry;
        length = 0u;
        while ((uint8)text[length] != 0u)
        {
            ++length;
        }
        if (strcmp(text, name) == 0)
            break;
        ++entry;
        text = *entry;
        length = (uint8)*text;
        ++index;
        if (length == 0u)
            break;
    }
    text = front_celestial_model_names[index];
    if ((uint8)*text != 0u)
        return (sint32)(index - 3u);
    return -4;
}

void front_initialize_celestial_ring(FRONT_CELESTIAL_RING *ring, uint32 radius, uint32 color, uint32 scale, uint32 phase, const FRONT_CELESTIAL_RECORD *definition)
{
    MATRIX temporary;
    uint32 value, index, angle, step, vertex, screen, next_screen;
    uint32 first, second, count, length, object, camera;
    const char *const *table, *const *entry;
    const char *name;
    sint32 segments, coefficient, product, depth, projection, flags, match;
    sint64 wide_product;
    const char *native_name;
    FUNCTION_MARKER(0x800AEB9C, "FRONT.OVL");
    value = radius - 400u;
    wide_product = (sint64)(sint32)value * (sint32)0xEA0EA0EBu;
    first = (uint32)((uint64)wide_product >> 32) + value;
    segments = (sint32)first >> 6;
    segments -= (sint32)value >> 31;
    segments += 10;
    if (segments >= 32)
        segments = 31;
    if (segments < 10)
        segments = 10;
    step = 4096u / (uint32)segments;
    angle = 0u;
    vertex = 0u;
    for (index = 0u; index < (uint32)segments; ++index) {
        setlen(&ring->packets[0][index][0], 3u);
        ring->packets[0][index][0].rgbc.code = (uint8)0x40u;
        ring->packets[0][index][0].rgbc.r = (uint8)color;
        ring->packets[0][index][0].rgbc.g = (uint8)(color >> 8);
        setlen(&ring->packets[0][index][1], 3u);
        ring->packets[0][index][1].rgbc.code = (uint8)0x40u;
        ring->packets[0][index][0].rgbc.b = (uint8)(color >> 16);
        ring->packets[0][index][1].rgbc.r = (uint8)((uint8)color >> 1);
        ring->packets[0][index][1].rgbc.g = (uint8)((uint8)(color >> 8) >> 1);
        setlen(&ring->packets[0][index][2], 3u);
        ring->packets[0][index][2].rgbc.code = (uint8)0x40u;
        ring->packets[0][index][1].rgbc.b = (uint8)((uint8)(color >> 16) >> 1);
        ring->packets[0][index][2].rgbc.r = (uint8)((uint8)color >> 1);
        ring->packets[0][index][2].rgbc.g = (uint8)((uint8)(color >> 8) >> 1);
        setlen(&ring->packets[1][index][0], 3u);
        ring->packets[1][index][0].rgbc.code = (uint8)0x40u;
        ring->packets[0][index][2].rgbc.b = (uint8)((uint8)(color >> 16) >> 1);
        ring->packets[1][index][0].rgbc.r = (uint8)color;
        ring->packets[1][index][0].rgbc.g = (uint8)(color >> 8);
        setlen(&ring->packets[1][index][1], 3u);
        ring->packets[1][index][0].rgbc.b = (uint8)(color >> 16);
        ring->packets[1][index][1].rgbc.code = (uint8)0x40u;
        ring->packets[1][index][1].rgbc.r = (uint8)((uint8)color >> 1);
        ring->packets[1][index][1].rgbc.g = (uint8)((uint8)(color >> 8) >> 1);
        setlen(&ring->packets[1][index][2], 3u);
        ring->packets[1][index][2].rgbc.code = (uint8)0x40u;
        ring->packets[1][index][1].rgbc.b = (uint8)((uint8)(color >> 16) >> 1);
        ring->packets[1][index][2].rgbc.r = (uint8)((uint8)color >> 1);
        ring->packets[1][index][2].rgbc.g = (uint8)((uint8)(color >> 8) >> 1);
        ring->packets[1][index][2].rgbc.b = (uint8)((uint8)(color >> 16) >> 1);
        coefficient = rsin((sint32)angle);
        product = (sint32)(radius * (uint32)coefficient);
        ring->vertices[vertex].vx = (sint16)((uint32)(product / 4096));
        coefficient = rcos((sint32)angle);
        product = (sint32)(radius * (uint32)coefficient);
        ring->vertices[vertex].vz = (sint16)((uint32)(product / 4096));
        ring->vertices[vertex].vy = (sint16)0u;
        ++vertex;
        angle += step;
    }
    vertex = (uint32)segments;
    ring->vertices[vertex].vx = (sint16)((uint16)ring->vertices[0].vx);
    ring->vertices[vertex].vz = (sint16)((uint16)ring->vertices[0].vz);
    ring->vertices[vertex].vy = (sint16)((uint16)ring->vertices[0].vy);
    ring->segment_count = (uint32)((uint32)segments);
    ring->packet_bank = (uint32)(0u);
    value = scale * scale * 25u;
    ring->scale = (uint32)(value);
    if ((sint32)value >= 0x1801)
        ring->scale = (uint32)(0x1800u);
    if (radius == 0u)
        phase = 0u;
    ring->phase_step = (uint32)(phase);
    ring->phase = (uint32)(phase * 1000u);
    ring->radius = (uint32)(radius);
    matrix_set_identity_native(&front_celestial_transform);
    value = front_celestial_view.pitch;
    matrix_rotate_x(&temporary, &front_celestial_transform, value & 0xFFFu);
    value = ring->phase;
    matrix_rotate_y(&front_celestial_transform, &temporary,
        (uint32)((sint32)value % 4096));
    SetRotMatrix(&front_celestial_transform);
    SetTransMatrix(&front_celestial_transform);
    count = ring->segment_count;
    index = 0u;
    vertex = 0u;
    screen = 0u;
    while ((sint32)index < (sint32)count) {
        depth = RotTransPers(&ring->vertices[vertex],
            &ring->screen_xy[screen], &projection, &flags);
        ring->depth[index] = (uint32)((uint32)depth);
        ++vertex;
        ++screen;
        count = ring->segment_count;
        ++index;
    }
    first = ring->depth[0];
    ring->depth[count] = (uint32)(first);
    count = ring->segment_count;
    first = (uint16)((uint32)ring->screen_xy[0]);
    ring->screen_xy[count] = (sint32)(((uint32)ring->screen_xy[count] & 0xFFFF0000u) | (uint16)first);
    count = ring->segment_count;
    first = (uint16)((uint32)ring->screen_xy[0] >> 16);
    ring->screen_xy[count] = (sint32)(((uint32)ring->screen_xy[count] & 0x0000FFFFu) | ((uint32)(uint16)first << 16));
    count = ring->segment_count;
    index = 0u;
    while ((sint32)index < (sint32)count) {
        screen = index;
        next_screen = index + 1u;
        first = (uint16)((uint32)ring->screen_xy[screen]);
        ring->packets[0][index][0].p[0].x = (sint16)first;
        ring->packets[0][index][2].p[0].x = (sint16)first;
        ring->packets[0][index][1].p[0].x = (sint16)first;
        first = (uint16)((uint32)ring->screen_xy[next_screen]);
        ring->packets[0][index][0].p[1].x = (sint16)first;
        ring->packets[0][index][2].p[1].x = (sint16)first;
        ring->packets[0][index][1].p[1].x = (sint16)first;
        first = (uint16)((uint32)ring->screen_xy[screen] >> 16);
        ring->packets[0][index][0].p[0].y = (sint16)first;
        first = (uint16)((uint32)ring->screen_xy[next_screen] >> 16);
        second = (uint16)ring->packets[0][index][0].p[0].y;
        ring->packets[0][index][0].p[1].y = (sint16)first;
        first = (uint16)ring->packets[0][index][0].p[0].y;
        ring->packets[0][index][2].p[0].y = (sint16)(second + 1u);
        second = (uint16)ring->packets[0][index][0].p[1].y;
        ring->packets[0][index][1].p[0].y = (sint16)(first - 1u);
        first = (uint16)ring->packets[0][index][0].p[1].y;
        ring->packets[0][index][2].p[1].y = (sint16)(second + 1u);
        ring->packets[0][index][1].p[1].y = (sint16)(first - 1u);
        first = (uint16)((uint32)ring->screen_xy[screen]);
        ring->packets[1][index][0].p[0].x = (sint16)first;
        ring->packets[1][index][2].p[0].x = (sint16)first;
        ring->packets[1][index][1].p[0].x = (sint16)first;
        first = (uint16)((uint32)ring->screen_xy[next_screen]);
        ring->packets[1][index][0].p[1].x = (sint16)first;
        ring->packets[1][index][2].p[1].x = (sint16)first;
        ring->packets[1][index][1].p[1].x = (sint16)first;
        first = (uint16)((uint32)ring->screen_xy[screen] >> 16);
        ring->packets[1][index][0].p[0].y = (sint16)first;
        first = (uint16)ring->packets[1][index][0].p[0].y;
        second = (uint16)((uint32)ring->screen_xy[next_screen] >> 16);
        ring->packets[1][index][0].p[1].y = (sint16)second;
        ring->packets[1][index][1].p[0].y = (sint16)(first - 1u);
        first = (uint16)ring->packets[1][index][0].p[1].y;
        second = (uint16)ring->packets[1][index][0].p[1].y;
        ring->packets[1][index][1].p[1].y = (sint16)(first - 1u);
        first = (uint16)ring->packets[1][index][0].p[0].y;
        ring->packets[1][index][2].p[1].y = (sint16)(second + 1u);
        ring->packets[1][index][2].p[0].y = (sint16)(first + 1u);
        count = ring->segment_count;
        ++index;
    }
    table = front_celestial_model_names;
    entry = table;
    name = *table;
    index = 0u;
    if ((uint8)*name != 0u) {
        for (;;) {
            name = *entry;
            length = 0u;
            while ((uint8)name[length] != 0u)
            {
                ++length;
            }
            native_name = name;
            length = 0u;
            while ((uint8)definition->model[length] != 0u)
            {
                ++length;
            }
            if (strcmp(native_name, definition->model) == 0)
                break;
            ++entry;
            name = *entry;
            value = (uint8)*name;
            ++index;
            if (value == 0u)
                break;
        }
        name = table[index];
        match = (uint8)*name != 0u ? (sint32)(index - 3u) : -4;
    } else {
        match = -4;
    }
    ring->model_match = (uint32)((uint32)match);
    if (match < 0) {
        ring->label = match == -4 ? definition->model : definition->name;
        ring->guest_model = (uint32)(0u);
        return;
    }
    ring->label = definition->name;
    object = front_create_model_object(0, 0u, 0u, 0u, 0u);
    value = frame_number;
    w_u32(object + 0x3Cu, 0x8002D2BCu);
    w_u32(0x800BC6CCu, 0u);
    w_u32(object + 0x38u, 0x800AE3F0u);
    w_u32(0x800FB80Cu, value);
    matrix_set_identity(object + 0x11Cu);
    camera = r_u32(0x80040FDCu);
    w_u32(object + 8u, 0u);
    w_u32(object + 12u, 0u);
    w_u32(object + 16u, 0u);
    w_u32(object + 32u, 0u);
    w_u32(object + 36u, 0u);
    w_u32(object + 40u, 0u);
    product = r_s16(camera + 0x128u) * 75;
    w_u32(object + 0xFCu, (uint32)(product >> 12));
    product = r_s16(camera + 0x12Au) * 75;
    w_u32(object + 0x100u, (uint32)(product >> 12));
    product = r_s16(camera + 0x12Cu);
    w_u32(object + 0x40u, 0x8002493Cu);
    w_u32(object + 0x84u, 0xFFFFFFFCu);
    product *= 75;
    w_u32(object + 0x104u, (uint32)(product >> 12));
    value = ring->scale;
    w_u16(object + 0x24Cu, 360u);
    w_u32(object + 0xA8u, value);
    w_u32(object + 0xACu, 0u);
    w_u32(object + 0xB0u, 0u);
    XASSERT((uint32)match < MODEL_CAPACITY);
    value = model_table.records[(uint32)match].mesh;
    w_u32(object + 0x64u, value);
    value = r_u32(object + 0x64u);
    w_u32(object + 0x68u, 0u);
    if (value == 0u)
        w_u32(object + 0x64u, model_table.records[0].mesh);
    ring->guest_model = (uint32)(object);
}

void front_draw_celestial_marker(const sint16 *point, uint32 depth, uint32 color_index)
{
    uint32 color, packet, value, first, second, shift, table;
    POLY_FT4 *quad;
    sint32 format;
    uint16 page, clut;
    FUNCTION_MARKER(0x800AF2C8, "FRONT.OVL");
    color = front_celestial_marker_colors[color_index];
    packet = r_u32(0x801132B8u);
    quad = psx_addr(packet, sizeof(*quad));
    format = texture_atlas[471].depth;
    setlen(quad, 9);
    quad->rgbc.code = (uint8)0x2Cu;
    quad->rgbc.r = (uint8)color;
    quad->rgbc.g = (uint8)(color >> 8);
    quad->rgbc.b = (uint8)(color >> 16);
    quad->p[0].xy.x = (sint16)((uint32)(uint16)point[0] - 12u);
    quad->p[0].xy.y = (sint16)((uint32)(uint16)point[1] - 12u);
    quad->p[1].xy.x = (sint16)((uint32)(uint16)point[0] + 12u);
    quad->p[1].xy.y = (sint16)((uint32)(uint16)point[1] - 12u);
    quad->p[2].xy.x = (sint16)((uint32)(uint16)point[0] - 12u);
    quad->p[2].xy.y = (sint16)((uint32)(uint16)point[1] + 12u);
    quad->p[3].xy.x = (sint16)((uint32)(uint16)point[0] + 12u);
    quad->p[3].xy.y = (sint16)((uint32)(uint16)point[1] + 12u);
    shift = (2u - (uint32)format) & 31u;
    page = GetTPage(format, 1, texture_atlas[471].x, texture_atlas[471].y);
    quad->p[1].attr = page;
    clut = GetClut(texture_atlas[471].clut_x, texture_atlas[471].clut_y);
    value = quad->rgbc.code;
    quad->p[0].attr = clut;
    quad->rgbc.code = (uint8)(value | 2u);
    quad->p[0].uv.u = (uint8)(((uint16)texture_atlas[471].x & 63u) << shift);
    quad->p[0].uv.v = (uint8)((uint16)texture_atlas[471].y);
    value = quad->p[0].uv.u;
    first = (uint32)(sint32)texture_atlas[471].width;
    quad->p[2].uv.u = (uint8)value;
    value = quad->p[0].uv.u;
    value += first << shift;
    first = quad->p[0].uv.v;
    quad->p[1].uv.u = (uint8)(value - 1u);
    value = quad->p[0].uv.v;
    quad->p[1].uv.v = (uint8)first;
    first = (uint8)texture_atlas[471].height;
    quad->p[2].uv.v = (uint8)(value + first - 1u);
    first = quad->p[1].uv.u;
    second = quad->p[2].uv.v;
    quad->p[3].uv.u = (uint8)first;
    quad->p[3].uv.v = (uint8)second;
    table = r_u32(0x801132BCu);
    AddPrim(psx_addr(table + (depth << 2), 4u), quad);
    w_u32(0x801132B8u, packet + 40u);
}

void front_draw_celestial_ring(FRONT_CELESTIAL_RING *ring)
{
    MATRIX temporary;
    VECTOR rotated;
    sint16 point[2];
    sint32 angle, screen_xy, projection, flags, depth;
    uint32 value, object, table, captured_table, link, packet, radius;
    uint32 first, second, callback, index, count, bank;
    LINE_F2 *native_packet;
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
    matrix_set_identity_native(&front_celestial_transform);
    value = front_celestial_view.pitch;
    matrix_rotate_x(&temporary, &front_celestial_transform, value & 0xFFFu);
    angle = (sint32)ring->phase / 4096;
    matrix_rotate_y(&front_celestial_transform, &temporary, (uint32)(angle % 4096));
    value = ring->phase;
    first = ring->phase_step;
    object = ring->guest_model;
    ring->phase = (uint32)(value + first);
    if (object != 0u) {
        ApplyMatrix(&front_celestial_transform,
            &ring->vertices[0], &rotated);
        object = ring->guest_model;
        w_u32(object + 8u, (uint32)rotated.vx);
        object = ring->guest_model;
        w_u32(object + 12u, (uint32)rotated.vy);
        object = ring->guest_model;
        w_u32(object + 16u, (uint32)rotated.vz);
        table = r_u32(0x801132BCu);
        captured_table = r_u32(0x801132BCu);
        radius = ring->radius;
        link = r_u32(table + 0x7CCu);
        packet = r_u32(0x801132B8u);
        w_u32(0x800421ACu, captured_table);
        w_u32(0x80040690u, packet);
        w_u32(0x8004217Cu, link);
        object = ring->guest_model;
        front_configure_preview_lighting(object, radius == 0u ? 1u : 0u);
        object = ring->guest_model;
        w_u16(object + 0x12Au, 0u);
        w_u16(object + 0x128u, 0u);
        w_u16(object + 0x126u, 0u);
        w_u16(object + 0x122u, 0u);
        w_u16(object + 0x120u, 0u);
        w_u16(object + 0x11Eu, 0u);
        object = ring->guest_model;
        value = (uint16)ring->scale;
        w_u16(object + 0x12Cu, value);
        w_u16(object + 0x124u, value);
        w_u16(object + 0x11Cu, value);
        object = ring->guest_model;
        front_apply_object_rotation(object);
        object = ring->guest_model;
        callback = r_u32(object + 0x3Cu);
        psx_dispatch_guest_call(callback, 1, object, 0u, 0u);
        object = ring->guest_model;
        value = r_u32(object + 32u);
        w_u32(object + 44u, value);
        object = ring->guest_model;
        value = r_u32(object + 36u);
        w_u32(object + 48u, value);
        object = ring->guest_model;
        packet = r_u32(0x80040690u);
        value = r_u32(object + 40u);
        w_u32(object + 52u, value);
        w_u32(0x801132B8u, packet);
        front_font.bank = 0x53u;
        SetRotMatrix(&front_celestial_transform);
        SetTransMatrix(&front_celestial_transform);
        RotTransPers(&ring->vertices[0], &screen_xy, &projection, &flags);
        point[0] = (sint16)screen_xy;
        point[1] = (sint16)((uint32)screen_xy >> 16);
    } else {
        front_font.bank = 0x53u;
        SetRotMatrix(&front_celestial_transform);
        SetTransMatrix(&front_celestial_transform);
        depth = RotTransPers(&ring->vertices[0], &screen_xy, &projection, &flags);
        point[0] = (sint16)screen_xy;
        point[1] = (sint16)((uint32)screen_xy >> 16);
        value = ring->model_match;
        front_draw_celestial_marker(point, (uint32)(depth / 32), 0u - value);
    }
    front_draw_colored_text_native(ring->label, (uint32)(sint32)point[0], (uint32)(sint32)point[1], 0x808080u);
    value = ring->packet_bank;
    bank = value == 0u ? 0u : 1u;
    count = ring->segment_count;
    index = 0u;
    while ((sint32)index < (sint32)count) {
        first = ring->depth[index];
        second = ring->depth[index + 1u];
        depth = (sint32)(first + second) / 32;
        native_packet = ring->packets[bank][index];
        table = r_u32(0x801132BCu);
        AddPrim(psx_addr(table + ((uint32)depth << 2), 4u), native_packet);
        count = ring->segment_count;
        ++index;
    }
    ring->packet_bank = (uint32)(value == 0u ? 1u : 0u);
}

uint32 front_count_celestial_descendants(const FRONT_CELESTIAL_RECORD *node)
{
    uint32 offset, processed, count;
    const FRONT_CELESTIAL_RECORD *child;
    FUNCTION_MARKER(0x800AF8F8, "FRONT.OVL");
    count = node->children;
    processed = 0u;
    offset = 0u;
    if ((sint32)count > 0) {
        offset = 1u;
        do {
            child = node + offset;
            if ((sint32)child->children > 0)
                offset += front_count_celestial_descendants(child);
            count = node->children;
            ++processed;
            ++offset;
        } while ((sint32)processed < (sint32)count);
        --offset;
    }
    return offset;
}

void front_initialize_celestial_overview(void)
{
    uint32 max_size, max_period, value, root, size;
    const FRONT_CELESTIAL_RECORD *base, *node;
    uint32 period, phase, radius, index, rings, count, offset, scale;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800AF98C, "FRONT.OVL");
    front_celestial_view.pitch = (uint16)400u;
    front_celestial_view.ring_count = (uint32)(0u);
    front_celestial_view.entry_value = (uint16)0xFA88u;
    max_size = 1u;
    matrix_set_identity_native(&front_celestial_transform);
    front_celestial_transform.t[0] = (sint32)0xFFFFFA88u;
    front_celestial_transform.t[1] = (sint32)0xFFFFFE16u;
    front_celestial_transform.t[2] = (sint32)8100u;
    max_period = 1u;
    front_create_preview_camera();
    video_view.geom_x = (sint32)(320u);
    video_view.geom_y = (sint32)(240u);
    SetGeomOffset(320, 240);
    SetGeomScreen(400);
    node = front_celestial_catalog.current_system;
    if (node->kind[0] != 'F') {
        do {
            value = node->orbit_size;
            if ((sint32)max_size < (sint32)value)
                max_size = value;
            value = node->period;
            if ((sint32)max_period < (sint32)value)
                max_period = value;
            ++node;
        } while (node->kind[0] != 'F');
    }
    max_period = SquareRoot0((sint32)((max_period + 1u) << 12));
    if ((sint32)max_size <= 65535) {
        root = SquareRoot0((sint32)(max_size << 12));
        max_size = (uint32)((sint32)root / 4096);
    } else {
        root = SquareRoot0((sint32)max_size);
        max_size = (uint32)((sint32)root / 64);
    }
    rings = 0u;
    base = front_celestial_catalog.current_system;
    index = 0u;
    ring = front_celestial_rings;
    if (base->kind[0] != 'F') {
        do {
            offset = index;
            node = base + offset;
            value = node->period;
            root = SquareRoot0((sint32)(value << 12));
            period = (uint32)((sint32)root / 4096);
            base = front_celestial_catalog.current_system;
            value = (base + offset)->orbit_size;
            ++period;
            if ((sint32)value <= 65535) {
                root = SquareRoot0((sint32)(value << 12));
                size = (uint32)((sint32)root / 4096);
            } else {
                root = SquareRoot0((sint32)value);
                size = (uint32)((sint32)root / 64);
            }
            if (period == 0u || (period == 0xFFFFFFFFu && max_period == 0x80000000u))
                abort();
            phase = (uint32)((sint32)max_period / (sint32)period);
            value = size << 12;
            if (max_size == 0u || (max_size == 0xFFFFFFFFu && value == 0x80000000u))
                abort();
            radius = (uint32)((sint32)value / (sint32)max_size);
            base = front_celestial_catalog.current_system;
            node = base + offset;
            base = front_celestial_catalog.current_system;
            scale = (base + offset)->scale;
            front_initialize_celestial_ring(ring, radius, 0x206060u, scale, phase, node);
            base = front_celestial_catalog.current_system;
            node = base + offset;
            if ((sint32)node->children > 0 && (sint32)node->orbit_size > 0) {
                base = front_celestial_catalog.current_system;
                index += front_count_celestial_descendants(base + offset);
            }
            ++index;
            ++ring;
            base = front_celestial_catalog.current_system;
            node = base + index;
            value = node->kind[0];
            ++rings;
        } while (value != 'F');
    }
    count = rings;
    front_celestial_view.ring_count = (uint32)(count);
}

void front_initialize_selected_celestial_system(void)
{
    uint32 max_size, max_period, value, root;
    const FRONT_CELESTIAL_RECORD *selected, *other, *node;
    uint32 count, processed, index, radius, phase, scale, scale_base;
    uint32 period, size, rings, offset;
    const FRONT_CELESTIAL_RECORD *definition;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800AFD54, "FRONT.OVL");
    front_celestial_view.pitch = (uint16)400u;
    front_celestial_view.ring_count = (uint32)(0u);
    front_celestial_view.entry_value = (uint16)0xFA88u;
    max_size = 1u;
    matrix_set_identity_native(&front_celestial_transform);
    front_celestial_transform.t[0] = (sint32)0xFFFFFA88u;
    front_celestial_transform.t[1] = (sint32)0xFFFFFE16u;
    front_celestial_transform.t[2] = (sint32)8100u;
    max_period = 1u;
    front_create_preview_camera();
    video_view.geom_x = (sint32)(320u);
    video_view.geom_y = (sint32)(240u);
    SetGeomOffset(320, 240);
    SetGeomScreen(400);
    selected = front_celestial_catalog.selected_body;
    count = selected->children;
    processed = 0u;
    if ((sint32)count > 0) {
        other = front_celestial_catalog.current_system + 1u;
        node = selected + 1u;
        do {
            value = node->orbit_size;
            if ((sint32)max_size < (sint32)value)
                max_size = value;
            value = other->period;
            if ((sint32)max_period < (sint32)value)
                max_period = node->period;
            ++other;
            ++processed;
            ++node;
        } while ((sint32)processed < (sint32)count);
    }
    max_period = SquareRoot0((sint32)((max_period + 1u) << 12));
    if ((sint32)max_size <= 65535) {
        root = SquareRoot0((sint32)(max_size << 12));
        max_size = (uint32)((sint32)root / 4096);
    } else {
        root = SquareRoot0((sint32)max_size);
        max_size = (uint32)((sint32)root / 64);
    }
    selected = front_celestial_catalog.selected_body;
    definition = front_celestial_catalog.selected_body;
    value = selected->scale;
    scale_base = (uint32)((sint32)((value + 1u) << 8) / 20);
    front_initialize_celestial_ring(front_celestial_rings, 0u, 0x206060u, 20u, 0u, definition);
    value = front_celestial_rings[0].guest_model;
    w_u32(value + 0xD4u, 0x00FFFFFFu);
    index = 1u;
    selected = front_celestial_catalog.selected_body;
    rings = 1u;
    count = selected->children;
    processed = 0u;
    ring = &front_celestial_rings[1];
    if ((sint32)count > 0) {
        do {
            offset = index;
            value = (selected + offset)->period;
            root = SquareRoot0((sint32)(value << 12));
            period = (uint32)((sint32)root / 4096);
            selected = front_celestial_catalog.selected_body;
            value = (selected + offset)->orbit_size;
            ++period;
            if ((sint32)value <= 65535) {
                root = SquareRoot0((sint32)(value << 12));
                size = (uint32)((sint32)root / 4096);
            } else {
                root = SquareRoot0((sint32)value);
                size = (uint32)((sint32)root / 64);
            }
            value = size << 12;
            if (max_size == 0u || (max_size == 0xFFFFFFFFu && value == 0x80000000u))
                abort();
            radius = (uint32)((sint32)value / (sint32)max_size);
            if (period == 0u || (period == 0xFFFFFFFFu && max_period == 0x80000000u))
                abort();
            phase = (uint32)((sint32)max_period / (sint32)period);
            selected = front_celestial_catalog.selected_body;
            value = (selected + offset)->scale;
            value = (value + 1u) << 8;
            if (scale_base == 0u || (scale_base == 0xFFFFFFFFu && value == 0x80000000u))
                abort();
            scale = (uint32)((sint32)value / (sint32)scale_base);
            selected = front_celestial_catalog.selected_body;
            definition = selected + offset;
            front_initialize_celestial_ring(ring, radius, 0x206060u, scale, phase, definition);
            selected = front_celestial_catalog.selected_body;
            front_celestial_catalog.bodies[processed] = selected + offset;
            selected = front_celestial_catalog.selected_body;
            front_celestial_catalog.body_count = (uint32)(rings);
            node = selected + offset;
            if ((sint32)node->children > 0 && (sint32)node->orbit_size > 0) {
                selected = front_celestial_catalog.selected_body;
                index += front_count_celestial_descendants(selected + offset);
            }
            ++index;
            ++ring;
            selected = front_celestial_catalog.selected_body;
            count = selected->children;
            ++processed;
            ++rings;
        } while ((sint32)processed < (sint32)count);
    }
    front_celestial_view.ring_count = (uint32)(rings);
}

const FRONT_CELESTIAL_RECORD *front_index_celestial_systems(void)
{
    uint32 fresh, flag_index, count, processed, offset, value, index;
    const FRONT_CELESTIAL_RECORD *base;
    FUNCTION_MARKER(0x800B023C, "FRONT.OVL");
    fresh = 1u;
    front_celestial_catalog.system_count = (uint32)(0u);
    flag_index = 14u;
    count = 15u;
    do {
        front_menu.action_state[flag_index] = 2u;
        --flag_index;
        --count;
    } while (count != 0u);
    count = front_celestial_catalog.record_count;
    processed = 0u;
    offset = 0u;
    while ((sint32)processed < (sint32)count) {
        if (fresh != 0u) {
            index = front_celestial_catalog.system_count;
            base = front_celestial_catalog.records;
            front_celestial_catalog.systems[index] = base + offset;
            index = front_celestial_catalog.system_count;
            front_menu.action_state[index] = (uint8)0u;
            index = front_celestial_catalog.system_count;
            fresh = 0u;
            front_celestial_catalog.system_count = (uint32)(index + 1u);
        }
        base = front_celestial_catalog.records;
        value = (base + offset)->kind[0];
        if (value == 'F')
            fresh = 1u;
        count = front_celestial_catalog.record_count;
        ++processed;
        ++offset;
    }
    front_celestial_catalog.current_system = front_celestial_catalog.systems[0];
    return front_celestial_catalog.current_system;
}

const FRONT_CELESTIAL_RECORD *front_load_celestial_systems(void)
{
    uint32 bytes;
    FRONT_CELESTIAL_RECORD *buffer;
    FUNCTION_MARKER(0x800B033C, "FRONT.OVL");
    front_celestial_catalog.current_system = NULL;
    front_celestial_catalog.systems[0] = NULL;
    bytes = disc_file_size("ALL.SLR");
    front_celestial_catalog.record_count = (uint32)(bytes / sizeof(*buffer));
    buffer = (FRONT_CELESTIAL_RECORD *)malloc(bytes);
    if (!buffer && bytes)
        abort();
    front_celestial_catalog.records = buffer;
    front_update_campaign_access_flags();
    buffer = front_celestial_catalog.records;
    resource_load_into_native("ALL.SLR", buffer, bytes);
    return front_index_celestial_systems();
}

void front_initialize_system_database(void)
{
    uint32 table, destination, words[3], word, address, offset, index;
    uint32 aligned, shift, value, record, base, sectors, asset;
    FUNCTION_MARKER(0x800B03E0, "FRONT.OVL");
    table = r_u32(0x800FB0F4u);
    camera_state.mode = 3u;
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
    destination = r_u32(table);
    words[0] = r_u32(0x80086EDCu);
    words[1] = r_u32(0x80086EE0u);
    words[2] = r_u32(0x80086EE4u);
    for (index = 0u; index < 4u; ++index) {
        word = index < 3u ? words[index] : r_u32(0x80086EE8u);
        address = destination + (index << 2);
        offset = address & 3u;
        if (offset == 0u) {
            w_u32(address, word);
            w_u32(address, word);
        } else {
            aligned = (address + 3u) & ~3u;
            shift = ((address + 3u) & 3u) * 8u;
            value = r_u32(aligned);
            w_u32(aligned, (value & (0xFFFFFF00u << shift)) | (word >> (24u - shift)));
            aligned = address & ~3u;
            shift = offset * 8u;
            value = r_u32(aligned);
            w_u32(aligned, (value & (0x00FFFFFFu >> (24u - shift))) | (word << shift));
        }
    }
    if (front_celestial_first_load != 0u) {
        front_celestial_first_load = 0u;
        front_celestial_view.retain_database = (uint16)0u;
    }
    if ((sint16)front_celestial_view.retain_database != 0) {
        front_celestial_view.retain_database = (uint16)0u;
        front_index_celestial_systems();
    } else {
        front_prepare_control_model_bundle("GAVPLAN.BND");
        front_load_celestial_systems();
        front_reset_menu_packet_lists();
        disc_wait_stream();
        VSync(0);
        if (front_celestial_catalog.current_system != 0u) {
            front_initialize_celestial_overview();
            record = r_u32(0x800BE578u);
            w_u32(0x8010CD7Cu, record);
            value = r_u32(record);
            if ((sint32)value >= 0) {
                base = r_u32(0x800F708Cu);
                record = base + value * 24u;
                sectors = r_u32(record + 20u);
                asset = r_u32(record + 28u);
                stream_request_segments(record + 16u, sectors, asset, &audio_settings.voice, 1, 0u, NULL);
            }
        }
    }
    if (cheat_enabled[1] == 0u) {
        for (index = 0u; index < 5u; ++index) {
            if (r_u8(0x8010D56Cu + index) == 0u)
                front_menu.action_state[index] = (uint8)1u;
        }
    }
}

void front_update_system_database(void)
{
    uint32 selection, offset, record, value, base;
    const FRONT_CELESTIAL_RECORD *current, *selected;
    uint32 sectors, asset, index, count;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B0638, "FRONT.OVL");
    selection = (uint32)(sint32)(sint16)front_flow.selected_action;
    current = front_celestial_catalog.current_system;
    offset = selection << 2;
    selected = front_celestial_catalog.systems[selection - 31u];
    if (current != selected) {
        front_celestial_catalog.current_system = selected;
        record = r_u32(0x800BE4FCu + offset);
        w_u32(0x8010CD7Cu, record);
        record = r_u32(0x8010CD7Cu);
        value = r_u32(record);
        if ((sint32)value >= 0) {
            base = r_u32(0x800F708Cu);
            record = base + value * 24u;
            sectors = r_u32(record + 20u);
            asset = r_u32(record + 28u);
            stream_request_segments(record + 16u, sectors, asset, &audio_settings.voice, 1, 0u, NULL);
        }
        if (front_celestial_catalog.current_system == 0u) {
            value = front_celestial_view.frame_counter;
            front_celestial_view.frame_counter = (uint32)(value + 1u);
            front_draw_viewer_controls();
            return;
        }
        front_initialize_celestial_overview();
    }
    if (front_celestial_catalog.current_system != 0u) {
        camera_dispatch();
        count = front_celestial_view.ring_count;
        index = 0u;
        ring = front_celestial_rings;
        while ((sint32)index < (sint32)count) {
            front_draw_celestial_ring(ring);
            count = front_celestial_view.ring_count;
            ++index;
            ++ring;
        }
    }
    value = front_celestial_view.frame_counter;
    front_celestial_view.frame_counter = (uint32)(value + 1u);
    front_draw_viewer_controls();
}

void front_draw_system_database(void)
{
    uint32 value, count, index;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B078C, "FRONT.OVL");
    if (front_celestial_catalog.current_system != 0u) {
        camera_dispatch();
        count = front_celestial_view.ring_count;
        index = 0u;
        ring = front_celestial_rings;
        while ((sint32)index < (sint32)count) {
            front_draw_celestial_ring(ring);
            count = front_celestial_view.ring_count;
            ++index;
            ++ring;
        }
    }
    value = front_celestial_view.frame_counter;
    front_celestial_view.frame_counter = (uint32)(value + 1u);
    front_draw_viewer_controls();
}

void front_copy_selected_system_name(void)
{
    uint32 selection, table, source, length;
    FUNCTION_MARKER(0x800B084C, "FRONT.OVL");
    front_celestial_view.retain_database = (uint16)1u;
    front_celestial_view.preserve_overview = (uint16)1u;
    selection = (uint32)(sint32)(sint16)front_flow.selected_action;
    table = r_u32(0x800FB0F4u);
    source = r_u32(table + (selection << 2) - 0x78u);
    length = 0u;
    while (r_u8(source + length) != 0u)
    {
        ++length;
    }
    strcpy(front_celestial_catalog.system_name, (const char *)psx_addr(source, length + 1u));
    front_uppercase_text(front_celestial_catalog.system_name);
}

uint32 front_retain_system_database(void)
{
    FUNCTION_MARKER(0x800B0890, "FRONT.OVL");
    front_celestial_view.retain_database = (uint16)1u;
    front_celestial_view.preserve_overview = (uint16)0u;
    return 1u;
}

uint32 front_free_system_database(void)
{
    FRONT_CELESTIAL_RECORD *buffer;
    FUNCTION_MARKER(0x800B08AC, "FRONT.OVL");
    if ((sint16)front_celestial_view.retain_database == 0) {
        object_update_all();
        object_initialize_pool();
        front_free_preview_models();
        buffer = front_celestial_catalog.records;
        free(buffer);
        front_celestial_catalog.records = NULL;
    }
    return stream_stop();
}

uint32 front_restore_system_database_title(void)
{
    uint32 table, destination, length;
    FUNCTION_MARKER(0x800B0908, "FRONT.OVL");
    table = r_u32(0x800FB0F4u);
    front_celestial_view.audio_playing = (uint16)0u;
    destination = r_u32(table);
    length = 0u;
    while ((uint8)front_celestial_catalog.system_name[length] != 0u)
    {
        ++length;
    }
    strcpy((char *)psx_addr(destination, length + 1u), front_celestial_catalog.system_name);
    return destination;
}

uint32 front_close_system_body_menu(void)
{
    uint32 value;
    FUNCTION_MARKER(0x800B093C, "FRONT.OVL");
    value = (uint32)(sint32)(sint16)front_celestial_view.audio_playing;
    if (value == 0u)
        return stream_stop();
    front_celestial_view.audio_playing = (uint16)0u;
    return value;
}

void front_initialize_system_body_menu(void)
{
    uint32 flag_index, count, length, table, destination;
    const char *source;
    const FRONT_CELESTIAL_RECORD *head;
    uint32 index, processed, offset;
    const FRONT_CELESTIAL_RECORD *node;
    FUNCTION_MARKER(0x800B0988, "FRONT.OVL");
    head = front_celestial_catalog.current_system;
    front_celestial_view.selected_ready = (uint16)0u;
    if (head != 0u && (sint16)front_celestial_view.preserve_overview == 0) {
        front_initialize_celestial_overview();
        front_celestial_view.preserve_overview = (uint16)0u;
    }
    flag_index = 14u;
    count = 15u;
    do {
        front_menu.action_state[flag_index] = 2u;
        --flag_index;
        --count;
    } while (count != 0u);
    table = r_u32(0x800FB0F4u);
    destination = r_u32(table);
    length = 0u;
    while ((uint8)front_celestial_catalog.system_name[length] != 0u)
    {
        ++length;
    }
    strcpy((char *)psx_addr(destination, length + 1u), front_celestial_catalog.system_name);
    head = front_celestial_catalog.current_system;
    index = 1u;
    processed = 0u;
    if (head == 0u)
        return;
    if ((head + 1u)->kind[0] != 'F') {
        do {
            table = r_u32(0x800FB0F4u);
            head = front_celestial_catalog.current_system;
            destination = r_u32(table + processed * 4u + 4u);
            offset = index;
            source = (head + offset)->name;
            length = 0u;
            while ((uint8)source[length] != 0u)
            {
                ++length;
            }
            strcpy((char *)psx_addr(destination, length + 1u), source);
            front_menu.action_state[processed] = (uint8)0u;
            head = front_celestial_catalog.current_system;
            front_celestial_catalog.bodies[processed] = head + offset;
            head = front_celestial_catalog.current_system;
            node = head + offset;
            if ((sint32)node->children > 0 && (sint32)node->orbit_size > 0) {
                head = front_celestial_catalog.current_system;
                index += front_count_celestial_descendants(head + offset);
            }
            ++index;
            head = front_celestial_catalog.current_system;
            node = head + index;
            count = node->kind[0];
            ++processed;
        } while (count != 'F');
    }
    head = front_celestial_catalog.current_system;
    source = head->name;
    length = 0u;
    while ((uint8)source[length] != 0u)
    {
        ++length;
    }
    if (strcmp(source, "Helios") == 0) {
        --processed;
        front_menu.action_state[processed] = (uint8)2u;
    }
    front_celestial_catalog.body_count = (uint32)(processed);
}

void front_draw_system_selection_link(uint32 row_spacing)
{
    MATRIX temporary;
    sint16 points[6];
    sint32 screen_xy, projection, flags, angle, left, projected_x;
    uint32 selection, value, top, row_offset;
    FRONT_CELESTIAL_RING *ring;
    FRONT_LINK *panel;
    FUNCTION_MARKER(0x800B0B60, "FRONT.OVL");
    selection = (uint32)(sint32)(sint16)front_flow.selected_action;
    ring = &front_celestial_rings[selection - 30u];
    matrix_set_identity_native(&front_celestial_transform);
    value = front_celestial_view.pitch;
    matrix_rotate_x(&temporary, &front_celestial_transform, value & 0xFFFu);
    angle = (sint32)ring->phase / 4096;
    matrix_rotate_y(&front_celestial_transform, &temporary, (uint32)(angle % 4096));
    SetRotMatrix(&front_celestial_transform);
    SetTransMatrix(&front_celestial_transform);
    RotTransPers(&ring->vertices[0], &screen_xy, &projection, &flags);
    selection = (uint32)(sint32)(sint16)front_flow.selected_action;
    row_offset = row_spacing * (selection - 31u);
    panel = front_links.sliding_pane;
    value = panel->x;
    points[0] = (sint16)value;
    top = panel->y;
    top += row_offset + 74u;
    projected_x = (sint16)screen_xy;
    left = (sint16)value;
    points[1] = (sint16)top;
    if (left < projected_x) {
        points[2] = (sint16)projected_x;
        points[3] = (sint16)top;
        points[4] = (sint16)screen_xy;
        points[5] = (sint16)((uint32)screen_xy >> 16);
        front_draw_embossed_line(points, 0x808080u, 0u);
        front_draw_embossed_line(points + 2, 0x808080u, 0u);
    }
}

void front_update_system_body_menu(void)
{
    uint32 count, index, selection, record, value;
    const FRONT_CELESTIAL_RECORD *selected;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B0D74, "FRONT.OVL");
    if (front_celestial_catalog.current_system != 0u) {
        camera_dispatch();
        count = front_celestial_view.ring_count;
        if ((sint32)count > 0) {
            index = 0u;
            ring = front_celestial_rings;
            do {
                front_draw_celestial_ring(ring);
                count = front_celestial_view.ring_count;
                ++index;
                ++ring;
            } while ((sint32)index < (sint32)count);
            count = front_celestial_view.ring_count;
        }
    } else {
        count = front_celestial_view.ring_count;
    }
    if ((sint32)count >= 2) {
        selection = (uint32)(sint32)(sint16)front_flow.selected_action;
        record = r_u32(0x8010CD7Cu);
        selected = front_celestial_catalog.bodies[selection - 31u];
        w_u32(0x8010CD80u, record + selection * 20u - 600u);
        front_celestial_catalog.selected_body = selected;
        front_draw_system_selection_link(30u);
    } else {
        front_celestial_catalog.selected_body = NULL;
    }
    value = front_celestial_view.frame_counter;
    front_celestial_view.frame_counter = (uint32)(value + 1u);
    front_draw_viewer_controls();
}

uint32 front_initialize_selected_body_view(void)
{
    uint32 table, destination, length, value;
    const char *source;
    const FRONT_CELESTIAL_RECORD *node;
    FUNCTION_MARKER(0x800B0E84, "FRONT.OVL");
    front_configure_layer(0u, 0u, 0xA9u);
    if ((sint16)front_celestial_view.selected_ready == 0) {
        table = r_u32(0x800FB0F4u);
        node = front_celestial_catalog.selected_body;
        destination = r_u32(table);
        source = node->name;
        length = 0u;
        while ((uint8)source[length] != 0u)
        {
            ++length;
        }
        strcpy((char *)psx_addr(destination, length + 1u), source);
        table = r_u32(0x800FB0F4u);
        destination = r_u32(table);
        front_uppercase_text((char *)psx_addr(destination, (size_t)length + 1u));
        front_initialize_selected_celestial_system();
    }
    node = front_celestial_catalog.selected_body;
    front_celestial_view.selected_ready = (uint16)1u;
    value = node->children;
    if (value == 0u)
        front_menu.action_state[3] = (uint8)2u;
    return 2u;
}

void front_restore_selected_body_names(void)
{
    uint32 count, table, destination, length, index, flag_index;

    const char *source;
    const FRONT_CELESTIAL_RECORD *node;
    FUNCTION_MARKER(0x800B0F30, "FRONT.OVL");
    front_configure_layer(0u, 0xFFFFFFFFu, 0xA9u);
    front_celestial_view.audio_playing = (uint16)0u;
    front_flow.accept_enabled = (uint16)0u;
    front_configure_layer(0u, 0xFFFFFFFFu, 0xA9u);
    flag_index = 14u;
    count = 15u;
    do {
        front_menu.action_state[flag_index] = 2u;
        --flag_index;
        --count;
    } while (count != 0u);
    table = r_u32(0x800FB0F4u);
    node = front_celestial_catalog.selected_body;
    destination = r_u32(table);
    source = node->name;
    length = 0u;
    while ((uint8)source[length] != 0u)
    {
        ++length;
    }
    strcpy((char *)psx_addr(destination, length + 1u), source);
    count = front_celestial_catalog.body_count;
    index = 0u;
    while ((sint32)index < (sint32)count) {
        node = front_celestial_catalog.bodies[index];
        table = r_u32(0x800FB0F4u);
        destination = r_u32(table + index * 4u + 4u);
        source = node->name;
        length = 0u;
        while ((uint8)source[length] != 0u)
        {
            ++length;
        }
        strcpy((char *)psx_addr(destination, length + 1u), source);
        front_menu.action_state[index] = (uint8)0u;
        count = front_celestial_catalog.body_count;
        ++index;
    }
}

void front_update_selected_system_menu(void)
{
    uint32 count, index, value;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B1034, "FRONT.OVL");
    if (front_celestial_catalog.selected_body != 0u) {
        camera_dispatch();
        count = front_celestial_view.ring_count;
        if ((sint32)count > 0) {
            index = 0u;
            ring = front_celestial_rings;
            do {
                front_draw_celestial_ring(ring);
                count = front_celestial_view.ring_count;
                ++index;
                ++ring;
            } while ((sint32)index < (sint32)count);
            count = front_celestial_view.ring_count;
        }
    } else {
        count = front_celestial_view.ring_count;
    }
    if ((sint32)count >= 2)
        front_draw_system_selection_link(20u);
    value = front_celestial_view.frame_counter;
    front_celestial_view.frame_counter = (uint32)(value + 1u);
    front_draw_viewer_controls();
}

void front_draw_selected_system_menu(void)
{
    uint32 count, index, value;
    FRONT_CELESTIAL_RING *ring;
    FUNCTION_MARKER(0x800B10F4, "FRONT.OVL");
    if (front_celestial_catalog.selected_body != 0u) {
        camera_dispatch();
        count = front_celestial_view.ring_count;
        index = 0u;
        ring = front_celestial_rings;
        while ((sint32)index < (sint32)count) {
            front_draw_celestial_ring(ring);
            count = front_celestial_view.ring_count;
            ++index;
            ++ring;
        }
    }
    value = front_celestial_view.frame_counter;
    front_celestial_view.frame_counter = (uint32)(value + 1u);
    front_draw_viewer_controls();
}

uint32 front_finish_selected_body_view(void)
{
    uint32 mode, value;
    FUNCTION_MARKER(0x800B1190, "FRONT.OVL");
    mode = front_hints.layers[0].saved_mode;
    front_configure_layer(0u, mode, 0xA9u);
    value = (uint32)(sint32)(sint16)front_celestial_view.audio_playing;
    if (value == 0u)
        return stream_stop();
    front_celestial_view.audio_playing = (uint16)0u;
    return value;
}

uint32 front_play_system_audio_first(void)
{
    uint32 descriptor, value, base, record, sectors, asset;
    FUNCTION_MARKER(0x800B11F0, "FRONT.OVL");
    descriptor = r_u32(0x8010CD7Cu);
    value = r_u32(descriptor + 4u);
    if ((sint32)value >= 0) {
        base = r_u32(0x800F708Cu);
        record = base + value * 24u;
        sectors = r_u32(record + 20u);
        asset = r_u32(record + 28u);
        stream_request_segments(record + 16u, sectors, asset, &audio_settings.voice, 1, 0u, NULL);
        front_celestial_view.audio_playing = (uint16)1u;
    }
    return 1u;
}

uint32 front_play_system_audio_second(void)
{
    uint32 descriptor, value, base, record, sectors, asset;
    FUNCTION_MARKER(0x800B126C, "FRONT.OVL");
    descriptor = r_u32(0x8010CD7Cu);
    value = r_u32(descriptor + 8u);
    if ((sint32)value >= 0) {
        base = r_u32(0x800F708Cu);
        record = base + value * 24u;
        sectors = r_u32(record + 20u);
        asset = r_u32(record + 28u);
        stream_request_segments(record + 16u, sectors, asset, &audio_settings.voice, 1, 0u, NULL);
        front_celestial_view.audio_playing = (uint16)1u;
    }
    return 1u;
}

uint32 front_play_system_audio_third(void)
{
    uint32 descriptor, value, base, record, sectors, asset;
    FUNCTION_MARKER(0x800B12E8, "FRONT.OVL");
    descriptor = r_u32(0x8010CD7Cu);
    value = r_u32(descriptor + 8u);
    if ((sint32)value >= 0) {
        value = r_u32(descriptor + 16u);
        base = r_u32(0x800F708Cu);
        record = base + value * 24u;
        sectors = r_u32(record + 20u);
        asset = r_u32(record + 28u);
        stream_request_segments(record + 16u, sectors, asset, &audio_settings.voice, 1, 0u, NULL);
        front_celestial_view.audio_playing = (uint16)1u;
    }
    return 1u;
}

uint32 front_play_body_audio_first(void)
{
    uint32 descriptor, value, base, record, sectors, asset;
    FUNCTION_MARKER(0x800B1368, "FRONT.OVL");
    descriptor = r_u32(0x8010CD80u);
    value = r_u32(descriptor + 4u);
    if ((sint32)value >= 0) {
        base = r_u32(0x800F708Cu);
        record = base + value * 24u;
        sectors = r_u32(record + 20u);
        asset = r_u32(record + 28u);
        stream_request_segments(record + 16u, sectors, asset, &audio_settings.voice, 1, 0u, NULL);
        front_celestial_view.audio_playing = (uint16)1u;
    }
    return 1u;
}

uint32 front_play_body_audio_second(void)
{
    uint32 descriptor, value, base, record, sectors, asset;
    FUNCTION_MARKER(0x800B13E4, "FRONT.OVL");
    descriptor = r_u32(0x8010CD80u);
    value = r_u32(descriptor + 8u);
    if ((sint32)value >= 0) {
        base = r_u32(0x800F708Cu);
        record = base + value * 24u;
        sectors = r_u32(record + 20u);
        asset = r_u32(record + 28u);
        stream_request_segments(record + 16u, sectors, asset, &audio_settings.voice, 1, 0u, NULL);
        front_celestial_view.audio_playing = (uint16)1u;
    }
    return 1u;
}

uint32 front_play_body_audio_third(void)
{
    uint32 descriptor, value, base, record, sectors, asset;
    FUNCTION_MARKER(0x800B1460, "FRONT.OVL");
    descriptor = r_u32(0x8010CD80u);
    value = r_u32(descriptor + 8u);
    if ((sint32)value >= 0) {
        value = r_u32(descriptor + 16u);
        base = r_u32(0x800F708Cu);
        record = base + value * 24u;
        sectors = r_u32(record + 20u);
        asset = r_u32(record + 28u);
        stream_request_segments(record + 16u, sectors, asset, &audio_settings.voice, 1, 0u, NULL);
        front_celestial_view.audio_playing = (uint16)1u;
    }
    return 1u;
}

uint32 front_stop_system_audio(void)
{
    FUNCTION_MARKER(0x800B14D8, "FRONT.OVL");
    return stream_stop();
}
