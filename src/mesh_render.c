#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static void render_subdiv_triangle_medium(const MODEL_GEOMETRY *mesh, const MOD_FACE *face);
static void render_subdiv_triangle_large(const MODEL_GEOMETRY *mesh, const MOD_FACE *face);
static void render_subdiv_quad_medium(const MODEL_GEOMETRY *mesh, const MOD_FACE *face);
static void render_subdiv_quad_large(const MODEL_GEOMETRY *mesh, const MOD_FACE *face);

static void *mesh_write_textured_face(const MOD_FACE *face, uint32 corners, const uint32 *xy, uint32 color)
{
    uint16 uv[4], clut, page;
    uint32 corner;
    uint32 semi_trans;
    POINT_T *points;
    void *packet = render_packet_at(render_state.list, render_state.list->used, corners == 4 ? sizeof(POLY_FT4) : sizeof(POLY_FT3));

    semi_trans = mesh_draw_state.tex_semi_trans;
    if (corners == 4)
    {
        POLY_FT4 *poly0 = packet;
        poly0->rgbc.rgbc = color;
        poly0->rgbc.code = (uint8)(semi_trans + 0x2C);
        setlen(poly0, 9);
        points = poly0->p;
    }
    else
    {
        POLY_FT3 *poly1 = packet;
        poly1->rgbc.rgbc = color;
        poly1->rgbc.code = (uint8)(semi_trans + 0x24);
        setlen(poly1, 7);
        points = poly1->p;
    }
    for (corner = 0; corner < corners; ++corner)
    {
        points[corner].xy.xy = xy[corner];
    }
    for (corner = 0; corner < corners; ++corner)
    {
        uv[corner] = face->uv[corner].uv;
    }
    for (corner = 0; corner < corners; ++corner)
    {
        points[corner].uv.uv = uv[corner];
    }
    clut = face->clut;
    page = face->page;
    points[0].attr = clut;
    points[1].attr = page;
    return packet;
}

static uint32 *mesh_ordering_slot(uint32 depth)
{
    if ((sint32)depth < 0x4000)
    {
        if ((sint32)depth < 0)
            depth = 0;
        return render_bucket((depth >> 6) + 64);
    }
    if ((sint32)depth > 0x3FFFFE)
        depth = 0x3FFFFE;
    return render_bucket((depth >> 11) + 320);
}

typedef struct MESH_PROJECTION
{
    uint16 *depth;
    sint32 vertex_count;
} MESH_PROJECTION;

static MESH_PROJECTION mesh_project_faces(const MODEL_GEOMETRY *mesh, sint32 adaptive)
{
    MESH_PROJECTION proj;
    sint32 vertex_count = mesh->vertex_count;
    sint32 triple_count;
    const SVECTOR *vertices = mesh->vertices;
    sint32 full_triples, tail_count;

    if (!adaptive)
    {
        geometry_workspace.mesh_scr = geometry_workspace.scr;
        proj.depth = geometry_workspace.depth;
    }
    else if (vertex_count >= 254)
    {
        geometry_workspace.mesh_scr = geometry_workspace.scr;
        proj.depth = geometry_workspace.scratch.depth;
    }
    else if (vertex_count >= 169)
    {
        geometry_workspace.mesh_scr = geometry_workspace.scratch.scr;
        proj.depth = geometry_workspace.depth;
    }
    else
    {
        geometry_workspace.mesh_scr = geometry_workspace.scratch.adaptive.scr;
        proj.depth = geometry_workspace.scratch.adaptive.depth;
    }
    proj.vertex_count = vertex_count;
    triple_count = vertex_count / 3;
    if (triple_count * 3 < vertex_count)
        ++triple_count;
    if ((triple_count > 0 ? triple_count : 1) > (adaptive ? MESH_ADAPTIVE_GROUP_LIMIT : MESH_FIXED_GROUP_LIMIT))
        abort();
    if (vertex_count > 0 && !vertices)
        abort();
    full_triples = vertex_count > 0 ? vertex_count / 3 : 0;
    tail_count = vertex_count > 0 ? vertex_count % 3 : 0;
    if (full_triples)
    {
        RotTransPers3N(vertices, geometry_workspace.mesh_scr, proj.depth, proj_flags.grps, full_triples);
    }
    if (tail_count || !full_triples)
    {
        // the final triple must not read the next heap block
        SVECTOR tail[3] = {0};
        sint32 tail_start = full_triples * 3;
        if (tail_count)
            memcpy(tail, vertices + tail_start, (size_t)tail_count * sizeof(*vertices));
        RotTransPers3N(tail, geometry_workspace.mesh_scr + tail_start, proj.depth + tail_start, proj_flags.grps + full_triples, 1);
    }
    return proj;
}

static sint32 mesh_face_indices(const MOD_FACE *face, uint32 corners, sint32 vertex_count, uint32 indices[4])
{
    uint32 corner;
    for (corner = 0; corner < corners; ++corner)
    {
        uint32 vertex_idx = face->vertex[corner];
        if (vertex_count <= 0 || vertex_idx >= (uint32)vertex_count)
            return 0;
        indices[corner] = vertex_idx;
    }
    return 1;
}

static void render_emit_mesh_lit(const MODEL_GEOMETRY *mesh, const MESH_PROJECTION *proj);
static void render_emit_mesh_wire(const MODEL_GEOMETRY *mesh, uint32 color, const MESH_PROJECTION *proj);
static void render_emit_mesh_wire_overlay(const MODEL_GEOMETRY *mesh, uint32 color, const MESH_PROJECTION *proj);
static void render_emit_mesh_overlay(const MODEL_GEOMETRY *mesh, const MESH_PROJECTION *proj);
static void render_emit_mesh_depth(const MODEL_GEOMETRY *mesh, const MESH_PROJECTION *proj);

void mesh_render_lit(const MODEL_GEOMETRY *mesh)
{
    MESH_PROJECTION proj;
    FUNCTION_MARKER(0x80016468, "SLUS_005.43");
    proj = mesh_project_faces(mesh, 0);
    render_emit_mesh_lit(mesh, &proj);
}

void mesh_render_overlay(const MODEL_GEOMETRY *mesh)
{
    MESH_PROJECTION proj;
    FUNCTION_MARKER(0x8001650C, "SLUS_005.43");
    if (hd_active())
    {
        hd_local(mesh, 0, 0, NULL);
        return;
    }
    proj = mesh_project_faces(mesh, 0);
    render_emit_mesh_overlay(mesh, &proj);
}

void mesh_render_wire(const MODEL_GEOMETRY *mesh, uint32 color)
{
    MESH_PROJECTION proj;
    FUNCTION_MARKER(0x800165B0, "SLUS_005.43");
    if (hd_active())
    {
        hd_local(mesh, 1, color, NULL);
        return;
    }
    proj = mesh_project_faces(mesh, 1);
    render_emit_mesh_wire(mesh, color, &proj);
}

void mesh_render_wire_overlay(const MODEL_GEOMETRY *mesh, uint32 color)
{
    MESH_PROJECTION proj;
    FUNCTION_MARKER(0x800166D4, "SLUS_005.43");
    if (hd_active())
    {
        hd_local(mesh, 1, color, NULL);
        return;
    }
    proj = mesh_project_faces(mesh, 1);
    render_emit_mesh_wire_overlay(mesh, color, &proj);
}

void mesh_render_depth(const MODEL_GEOMETRY *mesh)
{
    MESH_PROJECTION proj;
    FUNCTION_MARKER(0x800167F8, "SLUS_005.43");
    proj = mesh_project_faces(mesh, 1);
    render_emit_mesh_depth(mesh, &proj);
}

sint32 render_set_semi_trans(sint32 enabled)
{
    FUNCTION_MARKER(0x80016E20, "SLUS_005.43");
    mesh_draw_state.tex_semi_trans = (enabled ? 2 : 0);
    return 2;
}

static void render_emit_mesh_lit(const MODEL_GEOMETRY *mesh, const MESH_PROJECTION *proj)
{
    static const uint32 quad_tests[4][3] = {
        {0, 1, 3},
        {1, 3, 2},
        {3, 2, 0},
        {2, 0, 1},
    };
    const MOD_FACE *face;
    const sint32 *scr;
    uint32 indices[4];
    uint32 xy[4];
    uint32 pass;
    uint32 corners;
    uint32 corner;
    uint32 test_idx;
    uint32 axis;
    uint32 n_words[2];
    uint32 color;
    void *packet;
    uint32 depth;
    sint32 face_counts[2];
    sint32 remaining_faces;
    sint32 z[4];
    sint32 depth_sum;
    sint32 depth_delta;
    sint32 minimum;
    sint32 maximum;
    sint32 coord;
    sint32 span[2];
    sint32 visible;
    FUNCTION_MARKER(0x80018094, "SLUS_005.43");
    face = mesh->faces;
    face_counts[0] = mesh->triangle_count;
    face_counts[1] = mesh->face_count - mesh->triangle_count;
    scr = geometry_workspace.mesh_scr;
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        for (remaining_faces = face_counts[pass]; remaining_faces > 0; --remaining_faces, ++face)
        {
            if (!mesh_face_indices(face, corners, proj->vertex_count, indices))
                continue;
            for (corner = 0; corner < corners; ++corner)
            {
                z[corner] = (sint16)proj->depth[indices[corner]];
            }
            depth_sum = z[0] + z[1] + z[2];
            if (!pass)
            {
                if (!depth_sum)
                    continue;
                depth_delta = ((depth_sum + z[2]) >> 2) - 2048;
            }
            else
            {
                depth_sum += z[3];
                depth_delta = (depth_sum >> 2) - 2048;
                if (depth_delta < 0 && !depth_sum)
                    continue;
            }
            if (depth_delta < 0)
            {
                if (!pass)
                {
                    for (corner = 0; corner < 3; ++corner)
                    {
                        xy[corner] = scr[indices[corner]];
                    }
                    if (NormalClip((sint32)xy[0], (sint32)xy[1], (sint32)xy[2]) < 0)
                        continue;
                }
                visible = 1;
                for (axis = 0; axis < 2; ++axis)
                {
                    minimum = (sint16)((uint32)scr[indices[0]] >> (axis * 16));
                    maximum = minimum;
                    for (corner = 1; corner < corners; ++corner)
                    {
                        coord = (sint16)((uint32)scr[indices[corner]] >> (axis * 16));
                        if (coord <= minimum)
                            minimum = coord;
                        if (coord >= maximum && !(pass && axis == 1 && corner == 3))
                            maximum = coord;
                    }
                    if (maximum < 0 || minimum > (axis ? 240 : 512))
                    {
                        visible = 0;
                        break;
                    }
                    span[axis] = maximum - minimum;
                }
                if (!visible)
                    continue;
                if (!pass)
                {
                    if (span[0] >= 256 || span[1] > 128)
                    {
                        render_subdiv_triangle_large(mesh, face);
                        continue;
                    }
                    if (span[0] >= 128 || span[1] > 64)
                    {
                        render_subdiv_triangle_medium(mesh, face);
                        continue;
                    }
                }
                else
                {
                    if (span[0] >= 256 || span[1] > 128)
                    {
                        visible = 0;
                        for (test_idx = 0; test_idx < 4; ++test_idx)
                        {
                            for (corner = 0; corner < 3; ++corner)
                            {
                                xy[corner] = scr[indices[quad_tests[test_idx][corner]]];
                            }
                            if (NormalClip((sint32)xy[0], (sint32)xy[1], (sint32)xy[2]) >= 0)
                            {
                                visible = 1;
                                break;
                            }
                        }
                        if (visible)
                            render_subdiv_quad_large(mesh, face);
                        continue;
                    }
                    for (corner = 0; corner < 3; ++corner)
                    {
                        xy[corner] = scr[indices[corner]];
                    }
                    if (NormalClip((sint32)xy[0], (sint32)xy[1], (sint32)xy[2]) < 0)
                        continue;
                    /* original thresholds use the packed points */
                    if ((sint32)(xy[2] - 128) >= 0 || (sint32)(xy[1] - 64) > 0)
                    {
                        render_subdiv_quad_medium(mesh, face);
                        continue;
                    }
                }
            }
            for (corner = 0; corner < corners; ++corner)
            {
                xy[corner] = scr[indices[corner]];
            }
            if (NormalClip((sint32)xy[0], (sint32)xy[1], (sint32)xy[2]) < 0)
                continue;
            memcpy(n_words, &mesh->n_vectors[face->n_idx], sizeof(n_words));
            color = face->color;
            xport_gte_write_data(0, n_words[0]);
            xport_gte_write_data(1, n_words[1]);
            xport_gte_write_data(6, color);
            xport_gte_execute(0x108041B);
            color = xport_gte_read_data(22);
            packet = mesh_write_textured_face(face, corners, xy, color);
            for (corner = 0; corner < corners; ++corner)
            {
                z[corner] = (sint16)proj->depth[indices[corner]];
            }
            depth_sum = pass ? z[0] : z[0] * 2;
            depth_sum += z[1] + z[2];
            if (pass)
                depth_sum += z[3];
            depth = ((uint32)depth_sum >> 2) << (mesh_draw_state.depth_shift & 31);
            render_enqueue(hd_active() ? NULL : mesh_ordering_slot(depth), packet, LAYER_EFFECT);
            render_state.list->used = render_state.list->used + (pass ? 40 : 32);
        }
    }
}

static void render_emit_mesh_wire(const MODEL_GEOMETRY *mesh, uint32 color, const MESH_PROJECTION *proj)
{
    const MOD_FACE *face;
    uint32 face_counts[2];
    const sint32 *scr;
    uint32 pass;
    uint32 remaining_faces;
    uint32 corners;
    uint32 corner;
    uint32 indices[4];
    uint32 xy[4];
    LINE_F4 *line0;
    LINE_F2 *line1;
    sint32 depth_sum;
    FUNCTION_MARKER(0x80018AA4, "SLUS_005.43");
    face = mesh->faces;
    face_counts[0] = mesh->triangle_count;
    face_counts[1] = mesh->face_count - mesh->triangle_count;
    scr = geometry_workspace.mesh_scr;
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        remaining_faces = face_counts[pass];
        if (!remaining_faces)
            continue;
        do
        {
            if (!mesh_face_indices(face, corners, proj->vertex_count, indices))
                goto next_face;
            depth_sum = 0;
            for (corner = 0; corner < corners; ++corner)
            {
                depth_sum += (sint16)proj->depth[indices[corner]];
            }
            if (depth_sum)
            {
                for (corner = 0; corner < corners; ++corner)
                {
                    xy[corner] = scr[indices[corner]];
                }
                line0 = render_packet_at(render_state.list, render_state.list->used, sizeof(*line0));
                line0->rgbc.rgbc = color;
                line0->rgbc.code = 0x4E;
                setlen(line0, 6);
                line0->p[0].xy = xy[0];
                line0->p[1].xy = xy[1];
                line0->p[2].xy = xy[pass ? 3 : 2];
                line0->p[3].xy = xy[pass ? 2 : 0];
                line0->pad = 0x55555555;
                render_enqueue(hd_active() ? NULL : mesh_ordering_slot(50u << (mesh_draw_state.depth_shift & 31)), line0, LAYER_COCKPIT);
                render_state.list->used += 28;
                if (pass)
                {
                    line1 = render_packet_at(render_state.list, render_state.list->used, sizeof(*line1));
                    line1->rgbc.rgbc = color;
                    line1->rgbc.code = 0x42;
                    setlen(line1, 3);
                    line1->p[0].xy = xy[2];
                    line1->p[1].xy = xy[0];
                    (void)mesh_draw_state.depth_shift;
                    render_state.list->used += 16;
                    /* the original leaves this closing line unlinked */
                }
            }
        next_face:
            ++face;
            --remaining_faces;
        } while ((sint32)remaining_faces > 0);
    }
}

static void render_emit_mesh_wire_overlay(const MODEL_GEOMETRY *mesh, uint32 color, const MESH_PROJECTION *proj)
{
    const MOD_FACE *face;
    uint32 face_counts[2];
    const sint32 *scr;
    uint32 pass;
    uint32 remaining_faces;
    uint32 corners;
    uint32 corner;
    uint32 indices[4];
    uint32 xy[4];
    LINE_F4 *line0;
    LINE_F2 *line1;
    sint32 depth_sum;
    FUNCTION_MARKER(0x80018F10, "SLUS_005.43");
    face = mesh->faces;
    face_counts[0] = mesh->triangle_count;
    face_counts[1] = mesh->face_count - mesh->triangle_count;
    scr = geometry_workspace.mesh_scr;
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        remaining_faces = face_counts[pass];
        if (!remaining_faces)
            continue;
        do
        {
            if (!mesh_face_indices(face, corners, proj->vertex_count, indices))
                goto next_face;
            if (!pass)
            {
                depth_sum = 0;
                for (corner = 0; corner < 3; ++corner)
                {
                    depth_sum += (sint16)proj->depth[indices[corner]];
                }
                if (!depth_sum)
                    goto next_face;
            }
            for (corner = 0; corner < corners; ++corner)
            {
                xy[corner] = scr[indices[corner]];
            }
            if (NormalClip((sint32)xy[0], (sint32)xy[1], (sint32)xy[2]) < 0)
                goto next_face;
            line0 = render_packet_at(render_state.list, render_state.list->used, sizeof(*line0));
            line0->rgbc.rgbc = color;
            line0->rgbc.code = 0x4E;
            setlen(line0, 6);
            line0->p[0].xy = xy[0];
            line0->p[1].xy = xy[1];
            line0->p[2].xy = xy[pass ? 3 : 2];
            line0->p[3].xy = xy[pass ? 2 : 0];
            line0->pad = 0x55555555;
            render_enqueue(hd_active() ? NULL : render_state.ot_base, line0, LAYER_INTERFACE);
            render_state.list->used += 28;
            if (pass)
            {
                line1 = render_packet_at(render_state.list, render_state.list->used, sizeof(*line1));
                line1->rgbc.rgbc = color;
                line1->rgbc.code = 0x42;
                setlen(line1, 3);
                line1->p[0].xy = xy[2];
                line1->p[1].xy = xy[0];
                render_enqueue(hd_active() ? NULL : render_state.ot_base, line1, LAYER_INTERFACE);
                render_state.list->used += 16;
            }
        next_face:
            ++face;
            --remaining_faces;
        } while ((sint32)remaining_faces > 0);
    }
}

static void mesh_project_subdiv(const MODEL_GEOMETRY *mesh, const MOD_FACE *face, uint32 corners, const uint32 *original_slots, const uint32 midpoint_pairs[][3], uint32 pair_count)
{
    MESH_SUBDIVISION *scratch = &geometry_workspace.scratch.subdiv;
    uint16 uv[4];
    uint32 corner, vertex_idx, axis, pair_idx;

    for (corner = 0; corner < corners; ++corner)
    {
        const SVECTOR *vertex = &mesh->vertices[face->vertex[corner]];
        memcpy(scratch->vertices[original_slots[corner]].words, vertex, sizeof(*vertex));
    }
    for (pair_idx = 0; pair_idx < pair_count; ++pair_idx)
    {
        const SUBDIVISION_VERTEX *v0 = &scratch->vertices[midpoint_pairs[pair_idx][0]];
        const SUBDIVISION_VERTEX *v1 = &scratch->vertices[midpoint_pairs[pair_idx][1]];
        SUBDIVISION_VERTEX *mid = &scratch->vertices[midpoint_pairs[pair_idx][2]];
        for (axis = 0; axis < 3; ++axis)
        {
            mid->coord[axis] = (sint16)((v0->coord[axis] + v1->coord[axis]) >> 1);
        }
    }
    for (corner = 0; corner < corners; ++corner)
    {
        uv[corner] = face->uv[corner].uv;
    }
    for (corner = 0; corner < corners; ++corner)
    {
        scratch->uv[original_slots[corner]].uv = uv[corner];
    }
    for (pair_idx = 0; pair_idx < pair_count; ++pair_idx)
    {
        UV uv0 = scratch->uv[midpoint_pairs[pair_idx][0]];
        UV uv1 = scratch->uv[midpoint_pairs[pair_idx][1]];
        UV *mid = &scratch->uv[midpoint_pairs[pair_idx][2]];
        mid->u = (uint8)((uv0.u + uv1.u) >> 1);
        mid->v = (uint8)((uv0.v + uv1.v) >> 1);
    }
    for (vertex_idx = 0; vertex_idx < corners + pair_count; ++vertex_idx)
    {
        xport_gte_write_data(0, scratch->vertices[vertex_idx].words[0]);
        xport_gte_write_data(1, scratch->vertices[vertex_idx].words[1]);
        xport_gte_execute(0x180001);
        scratch->scr[vertex_idx] = xport_gte_read_data(14);
        scratch->depth[vertex_idx] = xport_gte_read_data(19);
    }
}

static void render_subdiv_triangle_medium(const MODEL_GEOMETRY *mesh, const MOD_FACE *face)
{
    static const uint32 original_slots[3] = {0, 3, 5};
    static const uint32 midpoint_pairs[3][3] = {
        {0, 3, 1},
        {0, 5, 2},
        {3, 5, 4},
    };
    static const uint32 triangles[4][3] = {
        {0, 1, 2},
        {1, 3, 4},
        {1, 2, 4},
        {2, 4, 5},
    };
    const MESH_SUBDIVISION *scratch = &geometry_workspace.scratch.subdiv;
    uint32 corner_depths[3];
    uint32 corner, triangle_idx;
    uint32 n_words[2];
    uint32 color;
    uint16 page;
    uint16 clut;
    uint32 xy[3];
    uint16 uv[3];
    uint32 depth_sum;
    uint32 depth;
    POLY_FT3 *poly;
    uint32 semi_trans;
    FUNCTION_MARKER(0x800192DC, "SLUS_005.43");
    mesh_project_subdiv(mesh, face, 3, original_slots, midpoint_pairs, 3);
    page = face->page;
    clut = face->clut;
    memcpy(n_words, &mesh->n_vectors[face->n_idx], sizeof(n_words));
    color = face->color;
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    xport_gte_write_data(6, color);
    xport_gte_execute(0x108041B);
    color = xport_gte_read_data(22);
    for (triangle_idx = 0; triangle_idx < 4; ++triangle_idx)
    {
        for (corner = 0; corner < 3; ++corner)
        {
            corner_depths[corner] = scratch->depth[triangles[triangle_idx][corner]];
        }
        depth_sum = corner_depths[0] + corner_depths[1] + corner_depths[2] + corner_depths[2];
        if (!depth_sum)
            continue;
        depth = depth_sum >> 2;
        for (corner = 0; corner < 3; ++corner)
        {
            xy[corner] = scratch->scr[triangles[triangle_idx][corner]];
        }
        for (corner = 0; corner < 3; ++corner)
        {
            uv[corner] = scratch->uv[triangles[triangle_idx][corner]].uv;
        }
        poly = render_packet_at(render_state.list, render_state.list->used, sizeof(*poly));
        semi_trans = mesh_draw_state.tex_semi_trans;
        poly->rgbc.rgbc = color;
        poly->rgbc.code = (uint8)(semi_trans + 0x24);
        setlen(poly, 7);
        for (corner = 0; corner < 3; ++corner)
        {
            poly->p[corner].xy.xy = xy[corner];
        }
        for (corner = 0; corner < 3; ++corner)
        {
            poly->p[corner].uv.uv = uv[corner];
        }
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        depth <<= mesh_draw_state.depth_shift & 31;
        render_enqueue(hd_active() ? NULL : mesh_ordering_slot(depth), poly, LAYER_EFFECT);
        render_state.list->used += 32;
    }
}

static void render_subdiv_triangle_large(const MODEL_GEOMETRY *mesh, const MOD_FACE *face)
{
    static const uint32 original_slots[3] = {0, 10, 14};
    static const uint32 midpoint_pairs[12][3] = {
        {0,  10, 3 },
        {0,  14, 5 },
        {10, 14, 12},
        {0,  3,  1 },
        {0,  5,  2 },
        {3,  5,  4 },
        {3,  10, 6 },
        {3,  12, 7 },
        {10, 12, 11},
        {5,  12, 8 },
        {5,  14, 9 },
        {12, 14, 13},
    };
    static const uint32 triangles[16][3] = {
        {0, 1,  2 },
        {1, 3,  4 },
        {1, 2,  4 },
        {2, 4,  5 },
        {3, 4,  7 },
        {4, 7,  8 },
        {4, 5,  8 },
        {7, 8,  12},
        {3, 6,  7 },
        {6, 10, 11},
        {6, 7,  11},
        {7, 11, 12},
        {5, 8,  9 },
        {8, 9,  13},
        {8, 12, 13},
        {9, 13, 14},
    };
    const MESH_SUBDIVISION *scratch = &geometry_workspace.scratch.subdiv;
    uint32 corner_depths[3];
    uint32 corner, triangle_idx;
    uint32 n_words[2];
    uint32 color;
    uint16 page;
    uint16 clut;
    uint32 xy[3];
    uint16 uv[3];
    uint32 depth_sum;
    uint32 depth;
    POLY_FT3 *poly;
    uint32 semi_trans;
    FUNCTION_MARKER(0x80019AEC, "SLUS_005.43");
    mesh_project_subdiv(mesh, face, 3, original_slots, midpoint_pairs, 12);
    page = face->page;
    clut = face->clut;
    memcpy(n_words, &mesh->n_vectors[face->n_idx], sizeof(n_words));
    color = face->color;
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    xport_gte_write_data(6, color);
    xport_gte_execute(0x108041B);
    color = xport_gte_read_data(22);
    for (triangle_idx = 0; triangle_idx < 16; ++triangle_idx)
    {
        if (triangle_idx < 9)
        {
            for (corner = 0; corner < 3; ++corner)
            {
                corner_depths[corner] = scratch->depth[triangles[triangle_idx][corner]];
            }
            depth_sum = corner_depths[0] + corner_depths[1] + corner_depths[2] + corner_depths[2];
            if (!depth_sum)
                continue;
            depth = depth_sum >> 2;
        }
        for (corner = 0; corner < 3; ++corner)
        {
            xy[corner] = scratch->scr[triangles[triangle_idx][corner]];
        }
        for (corner = 0; corner < 3; ++corner)
        {
            uv[corner] = scratch->uv[triangles[triangle_idx][corner]].uv;
        }
        if (triangle_idx >= 9)
        {
            for (corner = 0; corner < 3; ++corner)
            {
                corner_depths[corner] = scratch->depth[triangles[triangle_idx][corner]];
            }
            depth = (corner_depths[0] + corner_depths[1] + corner_depths[2] + corner_depths[2]) >> 2;
        }
        poly = render_packet_at(render_state.list, render_state.list->used, sizeof(*poly));
        semi_trans = mesh_draw_state.tex_semi_trans;
        poly->rgbc.rgbc = color;
        poly->rgbc.code = (uint8)(semi_trans + 0x24);
        setlen(poly, 7);
        for (corner = 0; corner < 3; ++corner)
        {
            poly->p[corner].xy.xy = xy[corner];
        }
        for (corner = 0; corner < 3; ++corner)
        {
            poly->p[corner].uv.uv = uv[corner];
        }
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        depth <<= mesh_draw_state.depth_shift & 31;
        render_enqueue(hd_active() ? NULL : mesh_ordering_slot(depth), poly, LAYER_EFFECT);
        render_state.list->used += 32;
    }
}

static void mesh_emit_subdiv_quads(const MODEL_GEOMETRY *mesh, const MOD_FACE *face, const uint32 quads[][4], uint32 quad_count)
{
    const MESH_SUBDIVISION *scratch = &geometry_workspace.scratch.subdiv;
    uint32 corner_depths[4];
    uint32 corner, quad_idx;
    uint32 n_words[2];
    uint32 color;
    uint16 page;
    uint16 clut;
    uint32 xy[4];
    uint16 uv[4];
    uint32 depth_sum;
    uint32 depth;
    POLY_FT4 *poly;
    uint32 semi_trans;

    page = face->page;
    clut = face->clut;
    memcpy(n_words, &mesh->n_vectors[face->n_idx], sizeof(n_words));
    color = face->color;
    xport_gte_write_data(0, n_words[0]);
    xport_gte_write_data(1, n_words[1]);
    xport_gte_write_data(6, color);
    xport_gte_execute(0x108041B);
    color = xport_gte_read_data(22);
    for (quad_idx = 0; quad_idx < quad_count; ++quad_idx)
    {
        for (corner = 0; corner < 4; ++corner)
        {
            corner_depths[corner] = scratch->depth[quads[quad_idx][corner]];
        }
        depth_sum = corner_depths[0] + corner_depths[1] + corner_depths[2] + corner_depths[3];
        if (!depth_sum)
            continue;
        depth = depth_sum >> 2;
        for (corner = 0; corner < 4; ++corner)
        {
            xy[corner] = scratch->scr[quads[quad_idx][corner]];
        }
        for (corner = 0; corner < 4; ++corner)
        {
            uv[corner] = scratch->uv[quads[quad_idx][corner]].uv;
        }
        poly = render_packet_at(render_state.list, render_state.list->used, sizeof(*poly));
        semi_trans = mesh_draw_state.tex_semi_trans;
        poly->rgbc.rgbc = color;
        poly->rgbc.code = (uint8)(semi_trans + 0x2C);
        setlen(poly, 9);
        for (corner = 0; corner < 4; ++corner)
        {
            poly->p[corner].xy.xy = xy[corner];
        }
        for (corner = 0; corner < 4; ++corner)
        {
            poly->p[corner].uv.uv = uv[corner];
        }
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        depth <<= mesh_draw_state.depth_shift & 31;
        render_enqueue(hd_active() ? NULL : mesh_ordering_slot(depth), poly, LAYER_EFFECT);
        render_state.list->used += 40;
    }
}

static void render_subdiv_quad_medium(const MODEL_GEOMETRY *mesh, const MOD_FACE *face)
{
    static const uint32 original_slots[4] = {0, 2, 6, 8};
    static const uint32 midpoint_pairs[5][3] = {
        {0, 2, 1},
        {0, 6, 3},
        {2, 8, 5},
        {6, 8, 7},
        {1, 7, 4},
    };
    static const uint32 quads[4][4] = {
        {0, 1, 3, 4},
        {1, 2, 4, 5},
        {3, 4, 6, 7},
        {4, 5, 7, 8},
    };
    FUNCTION_MARKER(0x8001B614, "SLUS_005.43");
    mesh_project_subdiv(mesh, face, 4, original_slots, midpoint_pairs, 5);
    mesh_emit_subdiv_quads(mesh, face, quads, 4);
}

static void render_emit_mesh_overlay(const MODEL_GEOMETRY *mesh, const MESH_PROJECTION *proj)
{
    const MOD_FACE *face;
    sint32 face_counts[2];
    const sint32 *scr;
    uint32 pass;
    sint32 remaining_faces;
    uint32 corners;
    uint32 corner;
    uint32 indices[4];
    uint32 xy[4];
    sint32 z[4];
    sint32 depth_sum;
    uint32 n_words[2];
    uint32 color;
    void *packet;
    FUNCTION_MARKER(0x8001E12C, "SLUS_005.43");
    face = mesh->faces;
    face_counts[0] = mesh->triangle_count;
    face_counts[1] = mesh->face_count - mesh->triangle_count;
    scr = geometry_workspace.mesh_scr;
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        for (remaining_faces = face_counts[pass]; remaining_faces > 0; --remaining_faces, ++face)
        {
            if (!mesh_face_indices(face, corners, proj->vertex_count, indices))
                continue;
            for (corner = 0; corner < corners; ++corner)
            {
                z[corner] = (sint16)proj->depth[indices[corner]];
            }
            depth_sum = z[0] + z[1] + z[2];
            if (pass)
                depth_sum += z[3];
            if (!pass && !depth_sum)
                continue;
            for (corner = 0; corner < corners; ++corner)
            {
                xy[corner] = scr[indices[corner]];
            }
            if (NormalClip((sint32)xy[0], (sint32)xy[1], (sint32)xy[2]) < 0)
                continue;
            color = face->color;
            if (!(color >> 24))
            {
                memcpy(n_words, &mesh->n_vectors[face->n_idx], sizeof(n_words));
                color = face->color;
                xport_gte_write_data(0, n_words[0]);
                xport_gte_write_data(1, n_words[1]);
                xport_gte_write_data(6, color);
                xport_gte_execute(0x108041B);
                color = xport_gte_read_data(22);
            }
            packet = mesh_write_textured_face(face, corners, xy, color);
            render_enqueue(hd_active() ? NULL : render_state.ot_base, packet, LAYER_COCKPIT);
            render_state.list->used = render_state.list->used + (pass ? 40 : 32);
        }
    }
}

static void render_emit_mesh_depth(const MODEL_GEOMETRY *mesh, const MESH_PROJECTION *proj)
{
    const MOD_FACE *face;
    sint32 face_counts[2];
    const sint32 *scr;
    uint32 pass;
    sint32 remaining_faces;
    uint32 corners;
    uint32 corner;
    uint32 indices[4];
    uint32 xy[4];
    sint32 z[4];
    sint32 depth_sum;
    uint32 n_words[2];
    uint32 color;
    void *packet;
    uint32 depth;
    FUNCTION_MARKER(0x8001E564, "SLUS_005.43");
    face = mesh->faces;
    face_counts[0] = mesh->triangle_count;
    face_counts[1] = mesh->face_count - mesh->triangle_count;
    scr = geometry_workspace.mesh_scr;
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        for (remaining_faces = face_counts[pass]; remaining_faces > 0; --remaining_faces, ++face)
        {
            if (!mesh_face_indices(face, corners, proj->vertex_count, indices))
                continue;
            for (corner = 0; corner < corners; ++corner)
            {
                z[corner] = (sint16)proj->depth[indices[corner]];
            }
            depth_sum = z[0] + z[1] + z[2];
            if (pass)
                depth_sum += z[3];
            if (pass ? depth_sum <= 0 : !depth_sum)
                continue;
            for (corner = 0; corner < corners; ++corner)
            {
                xy[corner] = scr[indices[corner]];
            }
            if (NormalClip((sint32)xy[0], (sint32)xy[1], (sint32)xy[2]) < 0)
                continue;
            memcpy(n_words, &mesh->n_vectors[face->n_idx], sizeof(n_words));
            color = face->color;
            xport_gte_write_data(0, n_words[0]);
            xport_gte_write_data(1, n_words[1]);
            xport_gte_write_data(6, color);
            xport_gte_execute(0x108041B);
            color = xport_gte_read_data(22);
            packet = mesh_write_textured_face(face, corners, xy, color);
            for (corner = 0; corner < corners; ++corner)
            {
                z[corner] = (sint16)proj->depth[indices[corner]];
            }
            depth_sum = pass ? z[0] : z[0] * 2;
            depth_sum += z[1] + z[2];
            if (pass)
                depth_sum += z[3];
            depth = ((uint32)depth_sum >> 2) << (mesh_draw_state.depth_shift & 31);
            render_enqueue(hd_active() ? NULL : mesh_ordering_slot(depth), packet, LAYER_EFFECT);
            render_state.list->used = render_state.list->used + (pass ? 40 : 32);
        }
    }
}

static void render_subdiv_quad_large(const MODEL_GEOMETRY *mesh, const MOD_FACE *face)
{
    static const uint32 original_slots[4] = {0, 4, 20, 24};
    static const uint32 midpoint_pairs[21][3] = {
        {0,  4,  2 },
        {0,  20, 10},
        {4,  24, 14},
        {20, 24, 22},
        {2,  22, 12},
        {0,  2,  1 },
        {0,  10, 5 },
        {2,  12, 7 },
        {10, 12, 11},
        {1,  11, 6 },
        {2,  4,  3 },
        {4,  14, 9 },
        {12, 14, 13},
        {3,  13, 8 },
        {10, 20, 15},
        {12, 22, 17},
        {20, 22, 21},
        {11, 21, 16},
        {14, 24, 19},
        {22, 24, 23},
        {13, 23, 18},
    };
    static const uint32 quads[16][4] = {
        {0,  1,  5,  6 },
        {1,  2,  6,  7 },
        {2,  3,  7,  8 },
        {3,  4,  8,  9 },
        {5,  6,  10, 11},
        {6,  7,  11, 12},
        {7,  8,  12, 13},
        {8,  9,  13, 14},
        {10, 11, 15, 16},
        {11, 12, 16, 17},
        {12, 13, 17, 18},
        {13, 14, 18, 19},
        {15, 16, 20, 21},
        {16, 17, 21, 22},
        {17, 18, 22, 23},
        {18, 19, 23, 24},
    };
    FUNCTION_MARKER(0x8001BF44, "SLUS_005.43");
    mesh_project_subdiv(mesh, face, 4, original_slots, midpoint_pairs, 21);
    mesh_emit_subdiv_quads(mesh, face, quads, 16);
}

void object_draw_mesh(const MODEL_GEOMETRY *mesh)
{
    FUNCTION_MARKER(0x8001690C, "SLUS_005.43");
    mesh_render_lit(mesh);
}

void mesh_project_vertices(const SVECTOR *vertices, sint32 *scr, uint16 *depth, sint32 remaining_vertices)
{
    uint32 word_idx;
    uint32 depth0;
    uint32 depth1;
    uint32 depth2;
    FUNCTION_MARKER(0x8002F180, "SLUS_005.43");
    do
    {
        for (word_idx = 0; word_idx < 6; ++word_idx)
        {
            uint32 word;
            memcpy(&word, (const uint8 *)vertices + word_idx * sizeof(word), sizeof(word));
            xport_gte_write_data(word_idx, word);
        }
        xport_gte_execute(0x280030);
        vertices += 3;
        remaining_vertices = (uint32)remaining_vertices - 3;
        scr[0] = xport_gte_read_data(12);
        scr[1] = xport_gte_read_data(13);
        scr[2] = xport_gte_read_data(14);
        depth0 = xport_gte_read_data(17);
        depth1 = xport_gte_read_data(18);
        depth2 = xport_gte_read_data(19);
        depth[0] = (uint16)depth0;
        depth[1] = (uint16)depth1;
        depth[2] = (uint16)depth2;
        scr += 3;
        depth += 3;
    } while (remaining_vertices > 0);
}
