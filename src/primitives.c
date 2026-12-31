#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

typedef char sky_packet_size_check[sizeof(POLY_G4) * SKY_QUADS == 0x1200 ? 1 : -1];

MESH_EFFECT_TEXTURE mesh_effect_tex[32];
DRAW_COLOR draw_color;
MESH_DRAW_STATE mesh_draw_state;
static uint32 face_depth;
static const uint32 tex_uv_offset = 0;
static const uint32 mesh_diagnostic = 0;

void render_init_depth_mode(void)
{
    mesh_draw_state.depth_mode = 4;
}

static sint32 render_triangle_visible(const uint16 *depths, const sint32 *scr, uint32 vertex_count, uint32 v0, uint32 v1, uint32 v2)
{
    uint32 cull_backfaces;
    uint32 avg_depth;
    sint32 near_plane;
    sint32 depth0;
    sint32 depth1;
    sint32 depth2;
    sint32 visible_count;
    sint32 far_depth;
    sint32 winding;

    if (v0 >= vertex_count || v1 >= vertex_count || v2 >= vertex_count)
        abort();
    near_plane = video_view.near_depth;
    depth0 = (sint16)depths[v0];
    near_plane >>= 1;
    depth1 = (sint16)depths[v1];
    depth2 = (sint16)depths[v2];
    visible_count = (near_plane < depth0) + (near_plane < depth1) + (near_plane < depth2);
    if (!visible_count)
        return 0;
    xport_gte_write_data(12, scr[v0]);
    xport_gte_write_data(13, scr[v1]);
    xport_gte_write_data(14, scr[v2]);
    cull_backfaces = mesh_draw_state.cull_backfaces;
    xport_gte_execute(0x1400006);
    if (cull_backfaces)
    {
        xport_gte_read_data(24);
        winding = xport_gte_read_data(24);
        if (winding <= 0 || visible_count != 3)
            return 0;
    }
    xport_gte_write_data(17, depth0);
    xport_gte_write_data(18, depth1);
    xport_gte_write_data(19, depth2);
    xport_gte_execute(0x158002D);
    xport_gte_read_data(7);
    avg_depth = xport_gte_read_data(7);
    far_depth = video_view.far_depth;
    avg_depth <<= 2;
    face_depth = avg_depth;
    return (sint32)avg_depth < far_depth;
}

static sint32 render_test_gouraud_triangle(const uint16 *depths, const sint32 *scr, uint32 vertex_count, const TMD_PRIMITIVE *face, uint32 untextured)
{
    if (untextured)
    {
        FUNCTION_MARKER(0x80030120, "SLUS_005.43");
    }
    else
    {
        FUNCTION_MARKER(0x80030110, "SLUS_005.43");
    }
    return render_triangle_visible(depths, scr, vertex_count, face->vertex[0], face->vertex[1], face->vertex[2]);
}

static uint32 render_emit_gouraud_triangle(const TMD_PRIMITIVE *face, const SVECTOR *n_vectors, uint32 *ot_entry)
{
    uint32 corner;
    uint32 n_words[2];
    uint32 packet_offset;
    POLY_G3 *poly;
    uint32 tag;
    uint32 next_offset;
    uint32 flags;
    uint32 color;
    FUNCTION_MARKER(0x80030244, "SLUS_005.43");
    xport_gte_write_data(6, face->color);
    for (corner = 0; corner < 3; ++corner)
    {
        memcpy(n_words, n_vectors + face->n_idx[corner], sizeof(n_words));
        xport_gte_write_data(corner * 2, n_words[0]);
        xport_gte_write_data(corner * 2 + 1, n_words[1]);
    }
    packet_offset = render_state.list->used;
    tag = *ot_entry;
    xport_gte_execute(0x118043F);
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    poly->tag = tag;
    setlen(poly, 6);
    *ot_entry = gpu_packet_link((uintptr)poly);
    next_offset = packet_offset + (uint32)sizeof(*poly);
    render_state.list->used = next_offset;
    poly->p[0].xy.xy = xport_gte_read_data(12);
    poly->p[1].xy.xy = xport_gte_read_data(13);
    poly->p[2].xy.xy = xport_gte_read_data(14);
    flags = mesh_draw_state.prim_flags;
    color = xport_gte_read_data(20);
    poly->p[0].rgbc.rgbc = color | flags;
    poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
    poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
    return next_offset;
}

static uint32 render_emit_textured_gouraud_triangle(const TMD_PRIMITIVE *face, const SVECTOR *n_vectors, uint32 *ot_entry, uint32 shade_flags, uint32 prim_code)
{
    uint32 n_idx0;
    uint32 n_idx1;
    uint32 n_idx2;
    uint32 n_words[2];
    uint32 packet_offset;
    POLY_GT3 *poly;
    uint32 tag;
    uint32 uv_offset;
    uint32 uv0;
    uint32 uv1;
    uint32 uv2;
    FUNCTION_MARKER(0x8002FE10, "SLUS_005.43");
    xport_gte_write_data(6, shade_flags | prim_code);
    n_idx0 = face->n_idx[0];
    n_idx1 = face->n_idx[1];
    n_idx2 = face->n_idx[2];
    memcpy(n_words, n_vectors + n_idx0, sizeof(n_words));
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    memcpy(n_words, n_vectors + n_idx1, sizeof(n_words));
    xport_gte_write_data(2, n_words[0]);
    xport_gte_write_data(3, n_words[1]);
    memcpy(n_words, n_vectors + n_idx2, sizeof(n_words));
    xport_gte_write_data(4, n_words[0]);
    xport_gte_write_data(5, n_words[1]);
    packet_offset = render_state.list->used;
    tag = *ot_entry;
    xport_gte_execute(0x118043F);
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    poly->tag = tag;
    setlen(poly, 9);
    *ot_entry = gpu_packet_link((uintptr)poly);
    render_state.list->used = packet_offset + (uint32)sizeof(*poly);
    uv_offset = tex_uv_offset;
    uv0 = face->tex[0].word;
    uv1 = face->tex[1].word;
    uv2 = face->tex[2].word;
    poly->p[0].uv_attr = uv0 + uv_offset;
    poly->p[1].uv_attr = uv1;
    poly->p[2].uv_attr = uv2;
    poly->p[0].xy.xy = xport_gte_read_data(12);
    poly->p[1].xy.xy = xport_gte_read_data(13);
    poly->p[2].xy.xy = xport_gte_read_data(14);
    poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
    poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
    poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
    return uv_offset;
}

static sint32 render_quad_visible(const uint16 *depths, const sint32 *scr, uint32 vertex_count, uint32 v0, uint32 v1, uint32 v2, uint32 v3, uint32 *xy3)
{
    uint32 cull_backfaces;
    uint32 avg_depth;
    sint32 near_plane;
    sint32 depth0;
    sint32 depth1;
    sint32 depth2;
    sint32 depth3;
    sint32 visible_count;
    sint32 far_depth;
    sint32 winding;

    if (v0 >= vertex_count || v1 >= vertex_count || v2 >= vertex_count || v3 >= vertex_count)
        abort();
    near_plane = video_view.near_depth;
    depth0 = (sint16)depths[v0];
    near_plane >>= 1;
    depth1 = (sint16)depths[v1];
    depth2 = (sint16)depths[v2];
    depth3 = (sint16)depths[v3];
    near_plane = (uint32)near_plane >> 1;
    visible_count = (near_plane < depth0) + (near_plane < depth1) + (near_plane < depth2) + (near_plane < depth3);
    if (!visible_count)
        return 0;
    xport_gte_write_data(12, scr[v0]);
    xport_gte_write_data(13, scr[v1]);
    xport_gte_write_data(14, scr[v2]);
    cull_backfaces = mesh_draw_state.cull_backfaces;
    xport_gte_execute(0x1400006);
    if (cull_backfaces)
    {
        xport_gte_read_data(24);
        winding = xport_gte_read_data(24);
        if (winding <= 0 || visible_count != 4)
            return 0;
    }
    *xy3 = scr[v3];
    avg_depth = (depth0 + (uint32)depth1 + depth2 + depth3) >> 2;
    far_depth = video_view.far_depth;
    face_depth = avg_depth;
    return (sint32)avg_depth < far_depth;
}

static sint32 render_test_gouraud_quad(const uint16 *depths, const sint32 *scr, uint32 vertex_count, const TMD_PRIMITIVE *face, uint32 *xy3, uint32 untextured)
{
    if (untextured)
    {
        FUNCTION_MARKER(0x8002FFE0, "SLUS_005.43");
    }
    else
    {
        FUNCTION_MARKER(0x8002FFCC, "SLUS_005.43");
    }
    return render_quad_visible(depths, scr, vertex_count, face->vertex[0], face->vertex[1], face->vertex[2], face->vertex[3], xy3);
}

static uint32 render_emit_textured_gouraud_quad(const TMD_PRIMITIVE *face, const SVECTOR *n_vectors, uint32 *ot_entry, uint32 shade_flags, uint32 prim_code, uint32 xy3)
{
    uint32 n_idx0;
    uint32 n_idx1;
    uint32 n_idx2;
    uint32 n_words[2];
    uint32 packet_offset;
    POLY_GT4 *poly;
    uint32 tag;
    uint32 uv_offset;
    uint32 uv0;
    uint32 uv1;
    uint32 uv2;
    uint32 uv3;
    FUNCTION_MARKER(0x8002FED4, "SLUS_005.43");
    xport_gte_write_data(6, shade_flags | prim_code);
    n_idx0 = face->n_idx[0];
    n_idx1 = face->n_idx[1];
    n_idx2 = face->n_idx[2];
    memcpy(n_words, n_vectors + n_idx0, sizeof(n_words));
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    memcpy(n_words, n_vectors + n_idx1, sizeof(n_words));
    xport_gte_write_data(2, n_words[0]);
    xport_gte_write_data(3, n_words[1]);
    memcpy(n_words, n_vectors + n_idx2, sizeof(n_words));
    xport_gte_write_data(4, n_words[0]);
    xport_gte_write_data(5, n_words[1]);
    packet_offset = render_state.list->used;
    tag = *ot_entry;
    xport_gte_execute(0x118043F);
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    poly->tag = tag;
    setlen(poly, 12);
    *ot_entry = gpu_packet_link((uintptr)poly);
    render_state.list->used = packet_offset + (uint32)sizeof(*poly);
    poly->p[0].rgbc.rgbc = xport_gte_read_data(20);
    poly->p[1].rgbc.rgbc = xport_gte_read_data(21);
    poly->p[2].rgbc.rgbc = xport_gte_read_data(22);
    memcpy(n_words, n_vectors + face->n_idx[3], sizeof(n_words));
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    xport_gte_execute(0x108041B);
    poly->p[0].xy.xy = xport_gte_read_data(12);
    poly->p[1].xy.xy = xport_gte_read_data(13);
    poly->p[2].xy.xy = xport_gte_read_data(14);
    poly->p[3].xy.xy = xy3;
    uv_offset = tex_uv_offset;
    uv0 = face->tex[0].word;
    uv1 = face->tex[1].word;
    uv2 = face->tex[2].word;
    uv3 = face->tex[3].word;
    poly->p[0].uv_attr = uv0 + uv_offset;
    poly->p[1].uv_attr = uv1;
    poly->p[2].uv_attr = uv2;
    poly->p[3].uv_attr = uv3;
    poly->p[3].rgbc.rgbc = xport_gte_read_data(22);
    return uv_offset;
}

static uint32 render_emit_gouraud_quad(const TMD_PRIMITIVE *face, const SVECTOR *n_vectors, uint32 *ot_entry, uint32 xy3)
{
    uint32 packet_offset;
    POLY_G4 *poly;
    uint32 tag;
    uint32 next_offset;
    uint32 flags;
    uint32 corner;
    uint32 n_words[2];
    uint32 color;
    FUNCTION_MARKER(0x80030300, "SLUS_005.43");
    packet_offset = render_state.list->used;
    tag = *ot_entry;
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    poly->tag = tag;
    setlen(poly, 8);
    *ot_entry = gpu_packet_link((uintptr)poly);
    next_offset = packet_offset + (uint32)sizeof(*poly);
    render_state.list->used = next_offset;
    flags = mesh_draw_state.prim_flags;
    for (corner = 0; corner < 4; ++corner)
    {
        memcpy(n_words, n_vectors + face->n_idx[corner], sizeof(n_words));
        xport_gte_write_data(6, face->color);
        xport_gte_write_data(0, n_words[0]);
        xport_gte_write_data(1, n_words[1]);
        xport_gte_execute(0x108041B);
        xport_gte_read_data(22);
        color = xport_gte_read_data(22);
        if (!corner)
            color |= flags;
        poly->p[corner].rgbc.rgbc = color;
    }
    poly->p[0].xy.xy = xport_gte_read_data(12);
    poly->p[1].xy.xy = xport_gte_read_data(13);
    poly->p[2].xy.xy = xport_gte_read_data(14);
    poly->p[3].xy.xy = xy3;
    return next_offset;
}

static sint32 render_test_flat_quad(const uint16 *depths, const sint32 *scr, uint32 vertex_count, const TMD_PRIMITIVE *face, uint32 *xy3, uint32 untextured)
{
    if (untextured)
    {
        FUNCTION_MARKER(0x8002F43C, "SLUS_005.43");
    }
    else
    {
        FUNCTION_MARKER(0x8002F42C, "SLUS_005.43");
    }
    return render_quad_visible(depths, scr, vertex_count, face->vertex[0], face->vertex[1], face->vertex[2], ((uint32)(sint16)face->vertex[3]), xy3);
}

static sint32 render_test_flat_triangle(const uint16 *depths, const sint32 *scr, uint32 vertex_count, const TMD_PRIMITIVE *face, uint32 untextured)
{
    if (untextured)
    {
        FUNCTION_MARKER(0x8002F580, "SLUS_005.43");
    }
    else
    {
        FUNCTION_MARKER(0x8002F574, "SLUS_005.43");
    }
    return render_triangle_visible(depths, scr, vertex_count, face->vertex[0], face->vertex[1], face->vertex[2]);
}

static uint32 render_emit_textured_flat_triangle(const TMD_PRIMITIVE *face, const SVECTOR *n_vectors, uint32 *ot_entry, uint32 shade_flags, uint32 prim_code)
{
    uint32 n_words[2];
    uint32 packet_offset;
    POLY_FT3 *poly;
    uint32 tag;
    uint32 uv_offset;
    uint32 uv0;
    uint32 uv1;
    uint32 uv2;
    FUNCTION_MARKER(0x8002F2F0, "SLUS_005.43");
    xport_gte_write_data(6, shade_flags | prim_code);
    memcpy(n_words, n_vectors + face->n_idx[0], sizeof(n_words));
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    packet_offset = render_state.list->used;
    tag = *ot_entry;
    xport_gte_execute(0x108041B);
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    poly->tag = tag;
    setlen(poly, 7);
    *ot_entry = gpu_packet_link((uintptr)poly);
    render_state.list->used = packet_offset + (uint32)sizeof(*poly);
    uv_offset = tex_uv_offset;
    uv0 = face->tex[0].word;
    uv1 = face->tex[1].word;
    uv2 = face->tex[2].word;
    poly->p[0].uv_attr = uv0 + uv_offset;
    poly->p[1].uv_attr = uv1;
    poly->p[2].uv_attr = uv2;
    poly->p[0].xy.xy = xport_gte_read_data(12);
    poly->p[1].xy.xy = xport_gte_read_data(13);
    poly->p[2].xy.xy = xport_gte_read_data(14);
    poly->rgbc.rgbc = xport_gte_read_data(22);
    return uv_offset;
}

static uint32 render_emit_textured_flat_quad(const TMD_PRIMITIVE *face, const SVECTOR *n_vectors, uint32 *ot_entry, uint32 shade_flags, uint32 prim_code, uint32 xy3)
{
    uint32 n_words[2];
    uint32 packet_offset;
    POLY_FT4 *poly;
    uint32 tag;
    uint32 uv_offset;
    uint32 uv0;
    uint32 uv1;
    uint32 uv2;
    uint32 uv3;
    FUNCTION_MARKER(0x8002F388, "SLUS_005.43");
    xport_gte_write_data(6, shade_flags | prim_code);
    memcpy(n_words, n_vectors + face->n_idx[0], sizeof(n_words));
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    packet_offset = render_state.list->used;
    tag = *ot_entry;
    xport_gte_execute(0x108041B);
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    poly->tag = tag;
    setlen(poly, 9);
    *ot_entry = gpu_packet_link((uintptr)poly);
    render_state.list->used = packet_offset + (uint32)sizeof(*poly);
    uv_offset = tex_uv_offset;
    uv0 = face->tex[0].word;
    uv1 = face->tex[1].word;
    uv2 = face->tex[2].word;
    uv3 = face->tex[3].word;
    poly->p[0].uv_attr = uv0 + uv_offset;
    poly->p[1].uv_attr = uv1;
    poly->p[2].uv_attr = uv2;
    poly->p[3].uv_attr = uv3;
    poly->p[0].xy.xy = xport_gte_read_data(12);
    poly->p[1].xy.xy = xport_gte_read_data(13);
    poly->p[2].xy.xy = xport_gte_read_data(14);
    poly->p[3].xy.xy = xy3;
    poly->rgbc.rgbc = xport_gte_read_data(22);
    return uv_offset;
}

static uint32 render_emit_flat_triangle(const TMD_PRIMITIVE *face, const SVECTOR *n_vectors, uint32 *ot_entry)
{
    uint32 n_words[2];
    uint32 packet_offset;
    POLY_F3 *poly;
    uint32 tag;
    uint32 next_offset;
    uint32 flags;
    uint32 color;
    FUNCTION_MARKER(0x8002F6AC, "SLUS_005.43");
    memcpy(n_words, n_vectors + face->n_idx[0], sizeof(n_words));
    xport_gte_write_data(6, face->color);
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    packet_offset = render_state.list->used;
    tag = *ot_entry;
    xport_gte_execute(0x108041B);
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    poly->tag = tag;
    setlen(poly, 4);
    *ot_entry = gpu_packet_link((uintptr)poly);
    next_offset = packet_offset + (uint32)sizeof(*poly);
    flags = mesh_draw_state.prim_flags;
    xport_gte_read_data(22);
    color = xport_gte_read_data(22);
    poly->p[0].xy = xport_gte_read_data(12);
    poly->p[1].xy = xport_gte_read_data(13);
    poly->p[2].xy = xport_gte_read_data(14);
    poly->rgbc.rgbc = color | flags;
    render_state.list->used = next_offset;
    return next_offset;
}

static uint32 render_emit_flat_quad(const TMD_PRIMITIVE *face, const SVECTOR *n_vectors, uint32 *ot_entry, uint32 xy3)
{
    uint32 n_words[2];
    uint32 packet_offset;
    POLY_F4 *poly;
    uint32 tag;
    uint32 next_offset;
    uint32 color;
    FUNCTION_MARKER(0x8002F738, "SLUS_005.43");
    memcpy(n_words, n_vectors + face->n_idx[0], sizeof(n_words));
    xport_gte_write_data(6, face->color);
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    packet_offset = render_state.list->used;
    tag = *ot_entry;
    xport_gte_execute(0x108041B);
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    poly->tag = tag;
    setlen(poly, 5);
    *ot_entry = gpu_packet_link((uintptr)poly);
    next_offset = packet_offset + (uint32)sizeof(*poly);
    (void)mesh_draw_state.prim_flags;
    xport_gte_read_data(22);
    color = xport_gte_read_data(22);
    poly->p[0].xy = xport_gte_read_data(12);
    poly->p[1].xy = xport_gte_read_data(13);
    poly->p[2].xy = xport_gte_read_data(14);
    poly->p[3].xy = xy3;
    poly->rgbc.rgbc = color;
    render_state.list->used = next_offset;
    return next_offset;
}

void draw_set_color_rgb(uint32 r, uint32 g, uint32 b)
{
    FUNCTION_MARKER(0x80021EC8, "SLUS_005.43");
    draw_color.r = r;
    draw_color.g = g;
    draw_color.b = b;
}

sint32 draw_set_color_packed(sint32 color)
{
    sint32 shifted_gb;
    FUNCTION_MARKER(0x80021EE8, "SLUS_005.43");
    shifted_gb = color >> 8;
    draw_color.r = color;
    color >>= 16;
    draw_color.g = shifted_gb;
    draw_color.b = color;
    return shifted_gb;
}

void render_emit_mesh_prims(const MODEL_GEOMETRY *mesh)
{
    sint32 *scr;
    uint16 *depths;
    const SVECTOR *vertices;
    sint32 vertex_count;
    const TMD_PRIMITIVE *face;
    uint32 remaining_prims;
    const SVECTOR *n_vectors;
    uint32 shade_flags;
    uint32 depth_mode;
    uint32 prim_code;
    uint32 opcode;
    uint32 bucket;
    uint32 scaled_depth;
    uint32 *ot_entry;
    uint32 xy3;
    sint32 visible;
    FUNCTION_MARKER(0x8002F1E4, "SLUS_005.43");
    scr = geometry_workspace.scratch.compact.scr;
    depths = geometry_workspace.scratch.compact.depth;
    vertices = mesh->vertices;
    vertex_count = mesh->vertex_count;
    if (!mesh->prims || vertex_count <= 0 || vertex_count > 510)
        abort();
    if (vertex_count >= 169)
    {
        scr = geometry_workspace.scratch.scr;
        depths = geometry_workspace.raw_depth;
        if (vertex_count >= 257)
        {
            scr = geometry_workspace.raw_scr;
            depths = geometry_workspace.scratch.depth;
        }
    }
    mesh_project_vertices(vertices, scr, depths, vertex_count);
    face = mesh->prims;
    remaining_prims = mesh->prim_count;
    n_vectors = mesh->n_vectors;
    shade_flags = mesh_draw_state.shade_flags;
    depth_mode = mesh_draw_state.depth_mode;
    if (!remaining_prims)
        return;
    if (mesh_diagnostic)
    {
        trap(0x407);
        return;
    }
    do
    {
        opcode = face->code;
        prim_code = opcode << 24;
        opcode &= 0xFC;
        if (opcode < 0x20)
            goto next_face;
        switch (opcode)
        {
            case 0x20:
                visible = render_test_flat_triangle(depths, scr, vertex_count, face, 1);
                break;
            case 0x24:
                visible = render_test_flat_triangle(depths, scr, vertex_count, face, 0);
                break;
            case 0x28:
                visible = render_test_flat_quad(depths, scr, vertex_count, face, &xy3, 1);
                break;
            case 0x2C:
                visible = render_test_flat_quad(depths, scr, vertex_count, face, &xy3, 0);
                break;
            case 0x30:
                FUNCTION_MARKER(0x8002FCA0, "SLUS_005.43");
                visible = render_test_gouraud_triangle(depths, scr, vertex_count, face, 1);
                break;
            case 0x34:
                FUNCTION_MARKER(0x8002FB30, "SLUS_005.43");
                visible = render_test_gouraud_triangle(depths, scr, vertex_count, face, 0);
                break;
            case 0x38:
                FUNCTION_MARKER(0x8002FD58, "SLUS_005.43");
                visible = render_test_gouraud_quad(depths, scr, vertex_count, face, &xy3, 1);
                break;
            case 0x3C:
                FUNCTION_MARKER(0x8002FBE8, "SLUS_005.43");
                visible = render_test_gouraud_quad(depths, scr, vertex_count, face, &xy3, 0);
                break;
            default:
                abort();
        }
        if (visible == 1)
        {
            if (depth_mode == 0xFFFFFFFF)
                bucket = face_depth >> 8;
            else if ((sint32)depth_mode < 0x1140)
            {
                scaled_depth = face_depth << (mesh_draw_state.depth_shift & 31);
                if ((sint32)scaled_depth < 0x3FFF)
                    bucket = 64 + (scaled_depth >> 6);
                else
                    bucket = 320 + (scaled_depth >> 11);
            }
            else
                bucket = depth_mode;
            if ((sint32)bucket >= 0x114F)
                bucket = 0x114F;
            ot_entry = render_bucket(bucket);
            switch (opcode)
            {
                case 0x20:
                    render_emit_flat_triangle(face, n_vectors, ot_entry);
                    break;
                case 0x24:
                    render_emit_textured_flat_triangle(face, n_vectors, ot_entry, shade_flags, prim_code);
                    break;
                case 0x28:
                    render_emit_flat_quad(face, n_vectors, ot_entry, xy3);
                    break;
                case 0x2C:
                    render_emit_textured_flat_quad(face, n_vectors, ot_entry, shade_flags, prim_code, xy3);
                    break;
                case 0x30:
                    render_emit_gouraud_triangle(face, n_vectors, ot_entry);
                    break;
                case 0x34:
                    render_emit_textured_gouraud_triangle(face, n_vectors, ot_entry, shade_flags, prim_code);
                    break;
                case 0x38:
                    render_emit_gouraud_quad(face, n_vectors, ot_entry, xy3);
                    break;
                case 0x3C:
                    render_emit_textured_gouraud_quad(face, n_vectors, ot_entry, shade_flags, prim_code, xy3);
                    break;
            }
        }
    next_face:
        --remaining_prims;
        ++face;
    } while (remaining_prims);
}

sint32 mesh_effect_bind_tex(uint32 atlas_idx, uint32 slot)
{
    MESH_EFFECT_TEXTURE *binding;
    const ATLAS_ENTRY *atlas;
    FUNCTION_MARKER(0x800BB828, "GAME.OVL");
    binding = &mesh_effect_tex[slot];
    atlas = &tex_atlas[atlas_idx];
    binding->page_x = atlas->x;
    binding->page_y = atlas->y;
    binding->width = (uint32)atlas->width << 2;
    binding->height = atlas->height;
    binding->u = (binding->page_x & 63u) << 2;
    binding->v = (uint8)binding->page_y;
    binding->clut_x = atlas->clut_x;
    binding->clut_y = atlas->clut_y;
    return binding->clut_y;
}

void mesh_effect_set_uv(POLY_FT4 *poly, const MESH_EFFECT_TEXTURE *tex)
{
    uint8 right = (uint8)(tex->u + tex->width - 1);
    uint8 bottom = (uint8)(tex->v + tex->height - 1);

    poly->p[0].uv.u = (uint8)tex->u;
    poly->p[0].uv.v = (uint8)tex->v;
    poly->p[1].uv.u = right;
    poly->p[1].uv.v = (uint8)tex->v;
    poly->p[2].uv.u = (uint8)tex->u;
    poly->p[2].uv.v = bottom;
    poly->p[3].uv.u = right;
    poly->p[3].uv.v = bottom;
}

void mesh_effect_draw_quad(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, uint32 tex_slot, uint32 color, uint32 transparent)
{
    const MESH_EFFECT_TEXTURE *binding;
    uint32 packet_offset;
    uint32 *ot;
    sint32 proj, flags, scr;
    POLY_FT4 *poly;
    FUNCTION_MARKER(0x800BB600, "GAME.OVL");
    packet_offset = render_state.list->used;
    render_state.list->used = packet_offset + 40;
    poly = (POLY_FT4 *)render_packet_at(render_state.list, packet_offset, sizeof(POLY_FT4));
    poly->rgbc.rgbc = color;
    RotTransPers(v0, &scr, &proj, &flags);
    poly->p[0].xy.xy = scr;
    RotTransPers(v1, &scr, &proj, &flags);
    poly->p[1].xy.xy = scr;
    RotTransPers(v2, &scr, &proj, &flags);
    poly->p[2].xy.xy = scr;
    RotTransPers(v3, &scr, &proj, &flags);
    poly->p[3].xy.xy = scr;
    SetPolyFT4(poly);
    binding = &mesh_effect_tex[tex_slot];
    mesh_effect_set_uv(poly, binding);
    poly->p[1].attr = GetTPage(0, 1, binding->page_x, binding->page_y);
    poly->p[0].attr = GetClut(binding->clut_x, binding->clut_y);
    SetSemiTrans(poly, transparent);
    ot = hd_active() ? NULL : render_state.active->ot;
    render_enqueue(ot, poly, LAYER_TEXT);
}

uint32 render_ellipse_fan(uint32 x, uint32 y, uint32 radius, uint32 color, uint32 depth)
{
    POLY_G3 *poly;
    uint32 angle = 0;
    uint32 cur_x;
    uint32 cur_y;
    uint32 next_x;
    uint32 next_y;
    uint32 packet_offset;
    uint32 *ot_entry;
    uint32 bucket_depth;
    uint32 packet_link;
    FUNCTION_MARKER(0x8001EAAC, "SLUS_005.43");
    FUNCTION_MARKER(0x8001EAB0, "SLUS_005.43");
    do
    {
        cur_x = x + ((sint32)(render_s_table[angle & 0xFFF] * radius) >> 12);
        cur_y = y + ((sint32)(render_s_table[angle + 1024 & 0xFFF] * radius) >> 13);
        angle += 256;
        next_x = x + ((sint32)(render_s_table[angle & 0xFFF] * radius) >> 12);
        next_y = y + ((sint32)(render_s_table[angle + 1024 & 0xFFF] * radius) >> 13);
        packet_offset = render_state.list->used;
        poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
        poly->p[0].rgbc.rgbc = color;
        poly->p[1].rgbc.rgbc = 0;
        poly->p[2].rgbc.rgbc = 0;
        setPolyG3(poly);
        poly->p[0].rgbc.code |= 2;
        poly->p[0].xy.x = (sint16)(uint16)x;
        poly->p[0].xy.y = (sint16)(uint16)y;
        poly->p[1].xy.x = (sint16)(uint16)cur_x;
        poly->p[1].xy.y = (sint16)(uint16)cur_y;
        poly->p[2].xy.x = (sint16)(uint16)next_x;
        poly->p[2].xy.y = (sint16)(uint16)next_y;
        bucket_depth = depth;
        if ((sint32)bucket_depth < 0x4000)
        {
            if ((sint32)bucket_depth < 0)
                bucket_depth = 0;
            ot_entry = hd_active() ? NULL : render_bucket((bucket_depth >> 6) + 64);
        }
        else
        {
            if ((sint32)(bucket_depth - 0x3FFFFE) > 0)
                bucket_depth = 0x3FFFFE;
            ot_entry = hd_active() ? NULL : render_bucket((bucket_depth >> 11) + 320);
        }
        render_effect(ot_entry, poly, (sint32)depth);
        packet_link = hd_active() ? 0 : *ot_entry;
        render_state.list->used += 28;
    } while ((sint32)(angle - 4096) < 0);
    return packet_link;
}
