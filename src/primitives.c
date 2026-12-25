#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

typedef char sky_packet_size_check[sizeof(POLY_G4) * SKY_QUADS == 0x1200 ? 1 : -1];

MESH_EFFECT_TEXTURE mesh_effect_textures[32];
DRAW_COLOR draw_color;
MESH_DRAW_STATE mesh_draw_state;
static uint32 face_depth;
static const uint32 texture_uv_offset = 0;
static const uint32 mesh_diagnostic = 0;

void primitives_reset(void)
{
    memset(mesh_effect_textures, 0, sizeof(mesh_effect_textures));
    memset(&draw_color, 0, sizeof(draw_color));
    memset(&mesh_draw_state, 0, sizeof(mesh_draw_state));
    mesh_draw_state.depth_mode = 4;
    face_depth = 0;
}

static sint32 render_test_textured_triangle(const uint16 *depths, const sint32 *screen, uint32 vertex_count,
    uint32 face, uint32 short_layout)
{
    uint32 first_index;
    uint32 second_index;
    uint32 third_index;
    uint32 backface;
    uint32 result;
    sint32 near_plane;
    sint32 first_depth;
    sint32 second_depth;
    sint32 third_depth;
    sint32 visible;
    sint32 limit;
    sint32 winding;
    if (short_layout)
    {
        FUNCTION_MARKER(0x80030120, "SLUS_005.43");
        first_index = r_u16(face + 10);
        second_index = r_u16(face + 14);
        third_index = r_u16(face + 18);
    }
    else
    {
        FUNCTION_MARKER(0x80030110, "SLUS_005.43");
        first_index = r_u16(face + 18);
        second_index = r_u16(face + 22);
        third_index = r_u16(face + 26);
    }
    if (first_index >= vertex_count || second_index >= vertex_count || third_index >= vertex_count)
        abort();
    near_plane = video_view.near_depth;
    first_depth = (sint16)depths[first_index];
    near_plane >>= 1;
    second_depth = (sint16)depths[second_index];
    third_depth = (sint16)depths[third_index];
    visible = (near_plane < first_depth) + (near_plane < second_depth) + (near_plane < third_depth);
    if (!visible)
        return 0;
    xport_gte_write_data(12, (uint32)screen[first_index]);
    xport_gte_write_data(13, (uint32)screen[second_index]);
    xport_gte_write_data(14, (uint32)screen[third_index]);
    backface = mesh_draw_state.cull_backfaces;
    xport_gte_execute(0x1400006);
    if (backface)
    {
        xport_gte_read_data(24);
        winding = (sint32)xport_gte_read_data(24);
        if (winding <= 0 || visible != 3)
            return 0;
    }
    xport_gte_write_data(17, (uint32)first_depth);
    xport_gte_write_data(18, (uint32)second_depth);
    xport_gte_write_data(19, (uint32)third_depth);
    xport_gte_execute(0x158002D);
    xport_gte_read_data(7);
    result = xport_gte_read_data(7);
    limit = video_view.far_depth;
    result <<= 2;
    face_depth = result;
    return (sint32)result < limit;
}

uint32 render_emit_gouraud_triangle(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena)
{
    uint32 index;
    uint32 normal;
    uint32 packet;
    uint32 tag;
    uint32 next;
    uint32 flags;
    uint32 color;
    FUNCTION_MARKER(0x80030244, "SLUS_005.43");
    xport_gte_write_data(6, r_u32(face + 4));
    for (index = 0; index < 3; ++index)
    {
        normal = normals + r_u16(face + 8 + index * 4) * 8;
        xport_gte_write_data(index * 2, r_u32(normal));
        xport_gte_write_data(index * 2 + 1, r_u32(normal + 4));
    }
    packet = r_u32(arena);
    tag = r_u32(ordering_table);
    xport_gte_execute(0x118043F);
    w_u32(packet, (tag & 0xFFFFFF) | 0x06000000);
    w_u32(ordering_table, packet & 0xFFFFFF);
    next = packet + 28;
    w_u32(arena, next);
    w_u32(packet + 8, xport_gte_read_data(12));
    w_u32(packet + 16, xport_gte_read_data(13));
    w_u32(packet + 24, xport_gte_read_data(14));
    flags = mesh_draw_state.primitive_flags;
    color = xport_gte_read_data(20);
    w_u32(packet + 4, color | flags);
    w_u32(packet + 12, xport_gte_read_data(21));
    w_u32(packet + 20, xport_gte_read_data(22));
    return next;
}

uint32 render_emit_textured_gouraud_triangle(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 shade_flags, uint32 primitive_code)
{
    uint32 first_index;
    uint32 second_index;
    uint32 third_index;
    uint32 normal;
    uint32 packet;
    uint32 tag;
    uint32 uv_offset;
    uint32 first_uv;
    uint32 second_uv;
    uint32 third_uv;
    FUNCTION_MARKER(0x8002FE10, "SLUS_005.43");
    xport_gte_write_data(6, shade_flags | primitive_code);
    first_index = r_u16(face + 16);
    second_index = r_u16(face + 20);
    third_index = r_u16(face + 24);
    normal = normals + first_index * 8;
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    normal = normals + second_index * 8;
    xport_gte_write_data(2, r_u32(normal));
    xport_gte_write_data(3, r_u32(normal + 4));
    normal = normals + third_index * 8;
    xport_gte_write_data(4, r_u32(normal));
    xport_gte_write_data(5, r_u32(normal + 4));
    packet = r_u32(arena);
    tag = r_u32(ordering_table);
    xport_gte_execute(0x118043F);
    w_u32(packet, (tag & 0xFFFFFF) | 0x09000000);
    w_u32(ordering_table, packet & 0xFFFFFF);
    w_u32(arena, packet + 40);
    uv_offset = texture_uv_offset;
    first_uv = r_u32(face + 4);
    second_uv = r_u32(face + 8);
    third_uv = r_u32(face + 12);
    w_u32(packet + 12, first_uv + uv_offset);
    w_u32(packet + 24, second_uv);
    w_u32(packet + 36, third_uv);
    w_u32(packet + 8, xport_gte_read_data(12));
    w_u32(packet + 20, xport_gte_read_data(13));
    w_u32(packet + 32, xport_gte_read_data(14));
    w_u32(packet + 4, xport_gte_read_data(20));
    w_u32(packet + 16, xport_gte_read_data(21));
    w_u32(packet + 28, xport_gte_read_data(22));
    return uv_offset;
}

static sint32 render_test_textured_quad(const uint16 *depths, const sint32 *screen, uint32 vertex_count,
    uint32 face, uint32 *fourth_xy, uint32 short_layout)
{
    uint32 first_index;
    uint32 second_index;
    uint32 third_index;
    uint32 fourth_index;
    uint32 backface;
    uint32 average;
    sint32 near_plane;
    sint32 first_depth;
    sint32 second_depth;
    sint32 third_depth;
    sint32 fourth_depth;
    sint32 visible;
    sint32 limit;
    sint32 winding;
    if (short_layout)
    {
        FUNCTION_MARKER(0x8002FFE0, "SLUS_005.43");
        first_index = r_u16(face + 10);
        second_index = r_u16(face + 14);
        third_index = r_u16(face + 18);
        fourth_index = r_u16(face + 22);
    }
    else
    {
        FUNCTION_MARKER(0x8002FFCC, "SLUS_005.43");
        first_index = r_u16(face + 22);
        second_index = r_u16(face + 26);
        third_index = r_u16(face + 30);
        fourth_index = r_u16(face + 34);
    }
    if (first_index >= vertex_count || second_index >= vertex_count || third_index >= vertex_count ||
        fourth_index >= vertex_count)
        abort();
    near_plane = video_view.near_depth;
    first_depth = (sint16)depths[first_index];
    near_plane >>= 1;
    second_depth = (sint16)depths[second_index];
    third_depth = (sint16)depths[third_index];
    fourth_depth = (sint16)depths[fourth_index];
    near_plane = (sint32)((uint32)near_plane >> 1);
    visible = (near_plane < first_depth) + (near_plane < second_depth) + (near_plane < third_depth) + (near_plane < fourth_depth);
    if (!visible)
        return 0;
    xport_gte_write_data(12, (uint32)screen[first_index]);
    xport_gte_write_data(13, (uint32)screen[second_index]);
    xport_gte_write_data(14, (uint32)screen[third_index]);
    backface = mesh_draw_state.cull_backfaces;
    xport_gte_execute(0x1400006);
    if (backface)
    {
        xport_gte_read_data(24);
        winding = (sint32)xport_gte_read_data(24);
        if (winding <= 0 || visible != 4)
            return 0;
    }
    *fourth_xy = (uint32)screen[fourth_index];
    average = ((uint32)first_depth + (uint32)second_depth + (uint32)third_depth + (uint32)fourth_depth) >> 2;
    limit = video_view.far_depth;
    face_depth = average;
    return (sint32)average < limit;
}

uint32 render_emit_textured_gouraud_quad(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 shade_flags, uint32 primitive_code, uint32 fourth_xy)
{
    uint32 first_index;
    uint32 second_index;
    uint32 third_index;
    uint32 normal;
    uint32 packet;
    uint32 tag;
    uint32 uv_offset;
    uint32 first_uv;
    uint32 second_uv;
    uint32 third_uv;
    uint32 fourth_uv;
    FUNCTION_MARKER(0x8002FED4, "SLUS_005.43");
    xport_gte_write_data(6, shade_flags | primitive_code);
    first_index = r_u16(face + 20);
    second_index = r_u16(face + 24);
    third_index = r_u16(face + 28);
    normal = normals + first_index * 8;
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    normal = normals + second_index * 8;
    xport_gte_write_data(2, r_u32(normal));
    xport_gte_write_data(3, r_u32(normal + 4));
    normal = normals + third_index * 8;
    xport_gte_write_data(4, r_u32(normal));
    xport_gte_write_data(5, r_u32(normal + 4));
    packet = r_u32(arena);
    tag = r_u32(ordering_table);
    xport_gte_execute(0x118043F);
    w_u32(packet, (tag & 0xFFFFFF) | 0x0C000000);
    w_u32(ordering_table, packet & 0xFFFFFF);
    w_u32(arena, packet + 52);
    w_u32(packet + 4, xport_gte_read_data(20));
    w_u32(packet + 16, xport_gte_read_data(21));
    w_u32(packet + 28, xport_gte_read_data(22));
    normal = normals + r_u16(face + 32) * 8;
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    xport_gte_execute(0x108041B);
    w_u32(packet + 8, xport_gte_read_data(12));
    w_u32(packet + 20, xport_gte_read_data(13));
    w_u32(packet + 32, xport_gte_read_data(14));
    w_u32(packet + 44, fourth_xy);
    uv_offset = texture_uv_offset;
    first_uv = r_u32(face + 4);
    second_uv = r_u32(face + 8);
    third_uv = r_u32(face + 12);
    fourth_uv = r_u32(face + 16);
    w_u32(packet + 12, first_uv + uv_offset);
    w_u32(packet + 24, second_uv);
    w_u32(packet + 36, third_uv);
    w_u32(packet + 48, fourth_uv);
    w_u32(packet + 40, xport_gte_read_data(22));
    return uv_offset;
}

uint32 render_emit_gouraud_quad(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 fourth_xy)
{
    uint32 packet;
    uint32 tag;
    uint32 next;
    uint32 flags;
    uint32 index;
    uint32 normal;
    uint32 color;
    FUNCTION_MARKER(0x80030300, "SLUS_005.43");
    packet = r_u32(arena);
    tag = r_u32(ordering_table);
    w_u32(packet, (tag & 0xFFFFFF) | 0x08000000);
    w_u32(ordering_table, packet & 0xFFFFFF);
    next = packet + 36;
    w_u32(arena, next);
    flags = mesh_draw_state.primitive_flags;
    for (index = 0; index < 4; ++index)
    {
        normal = normals + r_u16(face + 8 + index * 4) * 8;
        xport_gte_write_data(6, r_u32(face + 4));
        xport_gte_write_data(0, r_u32(normal));
        xport_gte_write_data(1, r_u32(normal + 4));
        xport_gte_execute(0x108041B);
        xport_gte_read_data(22);
        color = xport_gte_read_data(22);
        if (!index)
            color |= flags;
        w_u32(packet + 4 + index * 8, color);
    }
    w_u32(packet + 8, xport_gte_read_data(12));
    w_u32(packet + 16, xport_gte_read_data(13));
    w_u32(packet + 24, xport_gte_read_data(14));
    w_u32(packet + 32, fourth_xy);
    return next;
}

static sint32 render_test_flat_quad(const uint16 *depths, const sint32 *screen, uint32 vertex_count,
    uint32 face, uint32 *fourth_xy, uint32 short_layout)
{
    uint32 packed_first;
    uint32 packed_second;
    uint32 fourth_index;
    uint32 first_index;
    uint32 second_index;
    uint32 third_index;
    uint32 backface;
    uint32 average;
    sint32 first_depth;
    sint32 second_depth;
    sint32 third_depth;
    sint32 fourth_depth;
    sint32 near_plane;
    sint32 visible;
    sint32 winding;
    sint32 limit;
    if (short_layout)
    {
        FUNCTION_MARKER(0x8002F43C, "SLUS_005.43");
        packed_first = r_u32(face + 8);
        packed_second = r_u32(face + 12);
        fourth_index = (uint32)r_s16(face + 16);
    }
    else
    {
        FUNCTION_MARKER(0x8002F42C, "SLUS_005.43");
        packed_first = r_u32(face + 20);
        packed_second = r_u32(face + 24);
        fourth_index = (uint32)r_s16(face + 28);
    }
    first_index = packed_first >> 16;
    second_index = packed_second & 0xFFFF;
    third_index = packed_second >> 16;
    if (first_index >= vertex_count || second_index >= vertex_count || third_index >= vertex_count ||
        fourth_index >= vertex_count)
        abort();
    near_plane = video_view.near_depth;
    first_depth = (sint16)depths[first_index];
    near_plane >>= 1;
    second_depth = (sint16)depths[second_index];
    third_depth = (sint16)depths[third_index];
    fourth_depth = (sint16)depths[fourth_index];
    near_plane = (sint32)((uint32)near_plane >> 1);
    visible = (near_plane < first_depth) + (near_plane < second_depth) + (near_plane < third_depth) + (near_plane < fourth_depth);
    if (!visible)
        return 0;
    xport_gte_write_data(12, (uint32)screen[first_index]);
    xport_gte_write_data(13, (uint32)screen[second_index]);
    xport_gte_write_data(14, (uint32)screen[third_index]);
    backface = mesh_draw_state.cull_backfaces;
    xport_gte_execute(0x1400006);
    if (backface)
    {
        xport_gte_read_data(24);
        winding = (sint32)xport_gte_read_data(24);
        if (winding <= 0 || visible != 4)
            return 0;
    }
    *fourth_xy = (uint32)screen[fourth_index];
    average = ((uint32)first_depth + (uint32)second_depth + (uint32)third_depth + (uint32)fourth_depth) >> 2;
    limit = video_view.far_depth;
    face_depth = average;
    return (sint32)average < limit;
}

static sint32 render_test_flat_triangle(const uint16 *depths, const sint32 *screen, uint32 vertex_count,
    uint32 face, uint32 short_layout)
{
    uint32 packed_first;
    uint32 packed_second;
    uint32 first_index;
    uint32 second_index;
    uint32 third_index;
    uint32 backface;
    uint32 result;
    sint32 near_plane;
    sint32 first_depth;
    sint32 second_depth;
    sint32 third_depth;
    sint32 visible;
    sint32 winding;
    sint32 limit;
    if (short_layout)
    {
        FUNCTION_MARKER(0x8002F580, "SLUS_005.43");
        packed_first = r_u32(face + 8);
        packed_second = r_u32(face + 12);
    }
    else
    {
        FUNCTION_MARKER(0x8002F574, "SLUS_005.43");
        packed_first = r_u32(face + 16);
        packed_second = r_u32(face + 20);
    }
    first_index = packed_first >> 16;
    second_index = packed_second & 0xFFFF;
    third_index = packed_second >> 16;
    if (first_index >= vertex_count || second_index >= vertex_count || third_index >= vertex_count)
        abort();
    near_plane = video_view.near_depth;
    first_depth = (sint16)depths[first_index];
    near_plane >>= 1;
    second_depth = (sint16)depths[second_index];
    third_depth = (sint16)depths[third_index];
    visible = (near_plane < first_depth) + (near_plane < second_depth) + (near_plane < third_depth);
    if (!visible)
        return 0;
    xport_gte_write_data(12, (uint32)screen[first_index]);
    xport_gte_write_data(13, (uint32)screen[second_index]);
    xport_gte_write_data(14, (uint32)screen[third_index]);
    backface = mesh_draw_state.cull_backfaces;
    xport_gte_execute(0x1400006);
    if (backface)
    {
        xport_gte_read_data(24);
        winding = (sint32)xport_gte_read_data(24);
        if (winding <= 0 || visible != 3)
            return 0;
    }
    xport_gte_write_data(17, (uint32)first_depth);
    xport_gte_write_data(18, (uint32)second_depth);
    xport_gte_write_data(19, (uint32)third_depth);
    xport_gte_execute(0x158002D);
    xport_gte_read_data(7);
    result = xport_gte_read_data(7);
    limit = video_view.far_depth;
    result <<= 2;
    face_depth = result;
    return (sint32)result < limit;
}

uint32 render_emit_textured_flat_triangle(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 shade_flags, uint32 primitive_code)
{
    uint32 normal;
    uint32 packet;
    uint32 tag;
    uint32 uv_offset;
    uint32 first_uv;
    uint32 second_uv;
    uint32 third_uv;
    FUNCTION_MARKER(0x8002F2F0, "SLUS_005.43");
    xport_gte_write_data(6, shade_flags | primitive_code);
    normal = normals + r_u16(face + 16) * 8;
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    packet = r_u32(arena);
    tag = r_u32(ordering_table);
    xport_gte_execute(0x108041B);
    w_u32(packet, (tag & 0xFFFFFF) | 0x07000000);
    w_u32(ordering_table, packet & 0xFFFFFF);
    w_u32(arena, packet + 32);
    uv_offset = texture_uv_offset;
    first_uv = r_u32(face + 4);
    second_uv = r_u32(face + 8);
    third_uv = r_u32(face + 12);
    w_u32(packet + 12, first_uv + uv_offset);
    w_u32(packet + 20, second_uv);
    w_u32(packet + 28, third_uv);
    w_u32(packet + 8, xport_gte_read_data(12));
    w_u32(packet + 16, xport_gte_read_data(13));
    w_u32(packet + 24, xport_gte_read_data(14));
    w_u32(packet + 4, xport_gte_read_data(22));
    return uv_offset;
}

uint32 render_emit_textured_flat_quad(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 shade_flags, uint32 primitive_code, uint32 fourth_xy)
{
    uint32 normal;
    uint32 packet;
    uint32 tag;
    uint32 uv_offset;
    uint32 first_uv;
    uint32 second_uv;
    uint32 third_uv;
    uint32 fourth_uv;
    FUNCTION_MARKER(0x8002F388, "SLUS_005.43");
    xport_gte_write_data(6, shade_flags | primitive_code);
    normal = normals + r_u16(face + 20) * 8;
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    packet = r_u32(arena);
    tag = r_u32(ordering_table);
    xport_gte_execute(0x108041B);
    w_u32(packet, (tag & 0xFFFFFF) | 0x09000000);
    w_u32(ordering_table, packet & 0xFFFFFF);
    w_u32(arena, packet + 40);
    uv_offset = texture_uv_offset;
    first_uv = r_u32(face + 4);
    second_uv = r_u32(face + 8);
    third_uv = r_u32(face + 12);
    fourth_uv = r_u32(face + 16);
    w_u32(packet + 12, first_uv + uv_offset);
    w_u32(packet + 20, second_uv);
    w_u32(packet + 28, third_uv);
    w_u32(packet + 36, fourth_uv);
    w_u32(packet + 8, xport_gte_read_data(12));
    w_u32(packet + 16, xport_gte_read_data(13));
    w_u32(packet + 24, xport_gte_read_data(14));
    w_u32(packet + 32, fourth_xy);
    w_u32(packet + 4, xport_gte_read_data(22));
    return uv_offset;
}

uint32 render_emit_flat_triangle(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena)
{
    uint32 normal;
    uint32 packet;
    uint32 tag;
    uint32 next;
    uint32 flags;
    uint32 color;
    FUNCTION_MARKER(0x8002F6AC, "SLUS_005.43");
    normal = normals + (r_u32(face + 8) & 0xFFFF) * 8;
    xport_gte_write_data(6, r_u32(face + 4));
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    packet = r_u32(arena);
    tag = r_u32(ordering_table);
    xport_gte_execute(0x108041B);
    w_u32(packet, (tag & 0xFFFFFF) | 0x04000000);
    w_u32(ordering_table, packet & 0xFFFFFF);
    next = packet + 20;
    flags = mesh_draw_state.primitive_flags;
    xport_gte_read_data(22);
    color = xport_gte_read_data(22);
    w_u32(packet + 8, xport_gte_read_data(12));
    w_u32(packet + 12, xport_gte_read_data(13));
    w_u32(packet + 16, xport_gte_read_data(14));
    w_u32(packet + 4, color | flags);
    w_u32(arena, next);
    return next;
}

uint32 render_emit_flat_quad(uint32 face, uint32 normals, uint32 ordering_table, uint32 arena, uint32 fourth_xy)
{
    uint32 normal;
    uint32 packet;
    uint32 tag;
    uint32 next;
    uint32 color;
    FUNCTION_MARKER(0x8002F738, "SLUS_005.43");
    normal = normals + (r_u32(face + 8) & 0xFFFF) * 8;
    xport_gte_write_data(6, r_u32(face + 4));
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    packet = r_u32(arena);
    tag = r_u32(ordering_table);
    xport_gte_execute(0x108041B);
    w_u32(packet, (tag & 0xFFFFFF) | 0x05000000);
    w_u32(ordering_table, packet & 0xFFFFFF);
    next = packet + 24;
    (void)mesh_draw_state.primitive_flags;
    xport_gte_read_data(22);
    color = xport_gte_read_data(22);
    w_u32(packet + 8, xport_gte_read_data(12));
    w_u32(packet + 12, xport_gte_read_data(13));
    w_u32(packet + 16, xport_gte_read_data(14));
    w_u32(packet + 20, fourth_xy);
    w_u32(packet + 4, color);
    w_u32(arena, next);
    return next;
}

void draw_set_color_rgb(uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x80021EC8, "SLUS_005.43");
    draw_color.red = red;
    draw_color.green = green;
    draw_color.blue = blue;
}

sint32 draw_set_color_packed(sint32 color)
{
    sint32 result;
    FUNCTION_MARKER(0x80021EE8, "SLUS_005.43");
    result = color >> 8;
    draw_color.red = color;
    color >>= 16;
    draw_color.green = result;
    draw_color.blue = color;
    return result;
}

void render_emit_mesh_primitives(uint32 mesh)
{
    sint32 *screen;
    uint16 *depths;
    uint32 vertices;
    sint32 vertex_count;
    uint32 face;
    uint32 count;
    uint32 normals;
    uint32 ordering_table;
    uint32 shade_flags;
    uint32 depth_mode;
    uint32 diagnostic;
    uint32 primitive_code;
    uint32 code;
    uint32 depth;
    uint32 bucket;
    uint32 scaled;
    uint32 slot;
    uint32 fourth_xy;
    sint32 visible;
    FUNCTION_MARKER(0x8002F1E4, "SLUS_005.43");
    screen = geometry_workspace.scratch.compact.screen;
    depths = geometry_workspace.scratch.compact.depth;
    vertices = r_u32(mesh);
    vertex_count = r_s32(mesh + 4);
    if (vertex_count < 0 || vertex_count > 510)
        abort();
    if (vertex_count >= 169)
    {
        screen = geometry_workspace.scratch.screen;
        depths = geometry_workspace.raw_depth;
        if (vertex_count >= 257)
        {
            screen = geometry_workspace.raw_screen;
            depths = geometry_workspace.scratch.depth;
        }
    }
    mesh_project_vertices(vertices, screen, depths, vertex_count);
    face = r_u32(mesh + 16);
    count = r_u32(mesh + 20);
    normals = r_u32(mesh + 8);
    ordering_table = r_u32(0x800421AC);
    shade_flags = mesh_draw_state.shade_flags;
    depth_mode = mesh_draw_state.depth_mode;
    diagnostic = mesh_diagnostic;
    if (!count)
        return;
    if (diagnostic)
    {
        trap(0x407);
        return;
    }
    do
    {
        code = r_u8(face + 3);
        primitive_code = code << 24;
        code &= 0xFC;
        if (code < 0x20)
            goto next_face;
        switch (code)
        {
        case 0x20:
            visible = render_test_flat_triangle(depths, screen, (uint32)vertex_count, face, 1);
            break;
        case 0x24:
            visible = render_test_flat_triangle(depths, screen, (uint32)vertex_count, face, 0);
            break;
        case 0x28:
            visible = render_test_flat_quad(depths, screen, (uint32)vertex_count, face, &fourth_xy, 1);
            break;
        case 0x2C:
            visible = render_test_flat_quad(depths, screen, (uint32)vertex_count, face, &fourth_xy, 0);
            break;
        case 0x30:
            FUNCTION_MARKER(0x8002FCA0, "SLUS_005.43");
            visible = render_test_textured_triangle(depths, screen, (uint32)vertex_count, face, 1);
            break;
        case 0x34:
            FUNCTION_MARKER(0x8002FB30, "SLUS_005.43");
            visible = render_test_textured_triangle(depths, screen, (uint32)vertex_count, face, 0);
            break;
        case 0x38:
            FUNCTION_MARKER(0x8002FD58, "SLUS_005.43");
            visible = render_test_textured_quad(depths, screen, (uint32)vertex_count, face, &fourth_xy, 1);
            break;
        case 0x3C:
            FUNCTION_MARKER(0x8002FBE8, "SLUS_005.43");
            visible = render_test_textured_quad(depths, screen, (uint32)vertex_count, face, &fourth_xy, 0);
            break;
        default:
            abort();
        }
        depth = face_depth;
        if (visible == 1)
        {
            if (depth_mode == 0xFFFFFFFF)
                bucket = depth >> 8;
            else if ((sint32)depth_mode < 0x1140)
            {
                scaled = depth << (mesh_draw_state.depth_shift & 31);
                if ((sint32)scaled < 0x3FFF)
                    bucket = 64 + (scaled >> 6);
                else
                    bucket = 320 + (scaled >> 11);
            }
            else
                bucket = depth_mode;
            if ((sint32)bucket >= 0x114F)
                bucket = 0x114F;
            slot = ordering_table + (bucket << 2);
            switch (code)
            {
            case 0x20:
                render_emit_flat_triangle(face, normals, slot, 0x80040690);
                break;
            case 0x24:
                render_emit_textured_flat_triangle(face, normals, slot, 0x80040690, shade_flags, primitive_code);
                break;
            case 0x28:
                render_emit_flat_quad(face, normals, slot, 0x80040690, fourth_xy);
                break;
            case 0x2C:
                render_emit_textured_flat_quad(face, normals, slot, 0x80040690, shade_flags, primitive_code, fourth_xy);
                break;
            case 0x30:
                render_emit_gouraud_triangle(face, normals, slot, 0x80040690);
                break;
            case 0x34:
                render_emit_textured_gouraud_triangle(face, normals, slot, 0x80040690, shade_flags, primitive_code);
                break;
            case 0x38:
                render_emit_gouraud_quad(face, normals, slot, 0x80040690, fourth_xy);
                break;
            case 0x3C:
                render_emit_textured_gouraud_quad(face, normals, slot, 0x80040690, shade_flags, primitive_code, fourth_xy);
                break;
            }
        }
next_face:
        code = ((uint32)r_u8(face + 1) + 1) << 2;
        --count;
        face += code;
    } while (count);
}

sint32 game_bind_mesh_effect_texture(uint32 texture, uint32 slot)
{
    MESH_EFFECT_TEXTURE *binding;
    const ATLAS_ENTRY *source;
    FUNCTION_MARKER(0x800BB828, "GAME.OVL");
    binding = &mesh_effect_textures[slot];
    source = &texture_atlas[texture];
    binding->page_x = source->x;
    binding->page_y = source->y;
    binding->width = (uint32)source->width << 2;
    binding->height = (uint32)source->height;
    binding->u = ((uint32)binding->page_x & 63u) << 2;
    binding->v = (uint8)binding->page_y;
    binding->clut_x = source->clut_x;
    binding->clut_y = source->clut_y;
    return binding->clut_y;
}

void mesh_effect_set_uv(POLY_FT4 *quad, const MESH_EFFECT_TEXTURE *texture)
{
    uint8 right = (uint8)(texture->u + texture->width - 1u);
    uint8 bottom = (uint8)(texture->v + texture->height - 1u);

    quad->p[0].uv.u = (uint8)texture->u;
    quad->p[0].uv.v = (uint8)texture->v;
    quad->p[1].uv.u = right;
    quad->p[1].uv.v = (uint8)texture->v;
    quad->p[2].uv.u = (uint8)texture->u;
    quad->p[2].uv.v = bottom;
    quad->p[3].uv.u = right;
    quad->p[3].uv.v = bottom;
}

void game_draw_mesh_effect_quad(SVECTOR *first, SVECTOR *second, SVECTOR *third, SVECTOR *fourth, uint32 texture, uint32 color, uint32 transparent)
{
    const MESH_EFFECT_TEXTURE *binding;
    uint32 packet, ordering;
    sint32 projection, flags, screen;
    POLY_FT4 *primitive;
    FUNCTION_MARKER(0x800BB600, "GAME.OVL");
    packet = r_u32(0x80040690u);
    w_u32(0x80040690u, packet + 40u);
    primitive = (POLY_FT4 *)psx_addr(packet, sizeof(POLY_FT4));
    primitive->rgbc.rgbc = color;
    RotTransPers(first, &screen, &projection, &flags);
    primitive->p[0].xy.xy = (uint32)screen;
    RotTransPers(second, &screen, &projection, &flags);
    primitive->p[1].xy.xy = (uint32)screen;
    RotTransPers(third, &screen, &projection, &flags);
    primitive->p[2].xy.xy = (uint32)screen;
    RotTransPers(fourth, &screen, &projection, &flags);
    primitive->p[3].xy.xy = (uint32)screen;
    SetPolyFT4(primitive);
    binding = &mesh_effect_textures[texture];
    mesh_effect_set_uv(primitive, binding);
    primitive->p[1].attr = GetTPage(0, 1, binding->page_x, binding->page_y);
    primitive->p[0].attr = GetClut(binding->clut_x, binding->clut_y);
    SetSemiTrans(primitive, transparent);
    ordering = r_u32(0x8004608Cu);
    AddPrim(psx_addr(ordering + 112u, 4u), primitive);
}
