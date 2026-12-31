#include <stdio.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"
#include "game_functions.h"
#include "hd.h"

static sint32 game_measure_mesh_radius(const MODEL_GEOMETRY *mesh);

MODEL_TABLE model_table;
uint32 model_target_phase;
GAME_MODEL_TEXTURES game_model_tex;
GAME_MODEL_LOAD_STATE game_model_load;

typedef struct TMD_DESCRIPTOR
{
    uint32 vertex_offset, vertex_count;
    uint32 n_offset, n_count;
    uint32 prim_offset, prim_count;
    sint32 scale;
} TMD_DESCRIPTOR;

typedef char tmd_layout_check[sizeof(TMD_DESCRIPTOR) == 28 && sizeof(TMD_TEXTURE) == 4 && offsetof(MOD_FACE, clut) == 24 && offsetof(MOD_FACE, uv) == 28 && offsetof(MOD_FACE, color) == 36 && offsetof(MOD_FACE, neighbor) == 40 && offsetof(MOD_FACE, center) == 48 && sizeof(MOD_FACE) == 60 ? 1 : -1];

static sint32 mesh_find_face_pair(const MOD_FACE *faces, sint32 face_count, uint32 v0, uint32 v1, sint32 skip_face_idx)
{
    sint32 face_idx;
    FUNCTION_MARKER(0x800157D0, "SLUS_005.43");
    for (face_idx = 0; face_idx < face_count; ++face_idx)
    {
        const uint32 *vertex_ids = faces[face_idx].vertex;
        if (face_idx == skip_face_idx)
            continue;
        if (vertex_ids[0] != v0 && vertex_ids[1] != v0 && vertex_ids[2] != v0 && vertex_ids[3] != v0)
            continue;
        if (vertex_ids[0] == v1 || vertex_ids[1] == v1 || vertex_ids[2] == v1 || vertex_ids[3] == v1)
            return face_idx;
    }
    return -1;
}

static sint32 mesh_build_adjacency(MOD_FACE *faces, sint32 face_count, const SVECTOR *vertices)
{
    static const uint8 triangle_edges[3] = {0, 1, 2};
    static const uint8 quad_edges[4] = {0, 1, 3, 2};
    sint32 face_idx;
    FUNCTION_MARKER(0x80015888, "SLUS_005.43");
    if (face_count <= 0)
        return face_count;
    for (face_idx = 0; face_idx < face_count; ++face_idx)
    {
        MOD_FACE *face = &faces[face_idx];
        const uint8 *edges = face->corners == 3 ? triangle_edges : quad_edges;
        uint32 edge;
        sint32 sum_x = 0, sum_y = 0, sum_z = 0;
        for (edge = 0; edge < face->corners; ++edge)
        {
            uint32 v0 = face->vertex[edges[edge]];
            uint32 v1 = face->vertex[edges[(edge + 1) % face->corners]];
            face->neighbor[edge] = (sint16)mesh_find_face_pair(faces, face_count, v0, v1, face_idx);
        }
        for (edge = 0; edge < face->corners; ++edge)
        {
            const SVECTOR *v = &vertices[face->vertex[edge]];
            sum_x += v->vx;
            sum_y += v->vy;
            sum_z += v->vz;
        }
        face->center.vx = (sint16)(face->corners == 3 ? sum_x / 3 : sum_x >> 2);
        face->center.vy = (sint16)(face->corners == 3 ? sum_y / 3 : sum_y >> 2);
        face->center.vz = (sint16)(face->corners == 3 ? sum_z / 3 : sum_z >> 2);
    }
    return 0;
}

static void model_check_mesh(const uint8 *data, uint32 size, TMD_DESCRIPTOR desc, TMD_PRIMITIVE *output)
{
    uint32 vertex_offset = desc.vertex_offset, n_offset = desc.n_offset, prim_offset = desc.prim_offset;
    uint32 prim_end, cursor, prim_idx;
    if (vertex_offset > size || desc.vertex_count > (size - vertex_offset) / 8 || n_offset > size || desc.n_count > (size - n_offset) / 8 || prim_offset > size || desc.prim_count > (size - prim_offset) / 4 || desc.prim_count > PSX_DRAM_SIZE / sizeof(MOD_FACE))
        abort();

    prim_end = size;
    if (vertex_offset > prim_offset && vertex_offset < prim_end)
        prim_end = vertex_offset;
    if (n_offset > prim_offset && n_offset < prim_end)
        prim_end = n_offset;
    cursor = prim_offset;
    for (prim_idx = 0; prim_idx < desc.prim_count; ++prim_idx)
    {
        uint32 opcode, prim_bytes, min_bytes = 4;
        if (prim_end - cursor < 4)
            abort();
        opcode = data[cursor + 3] & 0xFC;
        prim_bytes = 4 + data[cursor + 1] * 4;
        if (opcode == 0x24 || opcode == 0x34)
        {
            min_bytes = opcode == 0x24 ? 24 : 28;
        }
        else if (opcode == 0x2C || opcode == 0x3C)
        {
            min_bytes = opcode == 0x2C ? 32 : 36;
        }
        else if (opcode == 0x20 || opcode == 0x28 || opcode == 0x30 || opcode == 0x38)
            min_bytes = opcode == 0x20 ? 16 : opcode == 0x38 ? 24 : 20;
        if (prim_bytes < min_bytes || prim_bytes > prim_end - cursor)
            abort();
        if (output)
        {
            TMD_PRIMITIVE *face = &output[prim_idx];
            const uint8 *rec = data + cursor;
            *face = (TMD_PRIMITIVE){0};
            face->code = rec[3];
            if (opcode >= 0x20 && opcode <= 0x3C)
            {
                uint32 corners = (opcode & 8) ? 4 : 3;
                uint32 indices_offset = (opcode & 4) ? 4 + corners * 4 : 8;
                if (opcode & 4)
                    memcpy(face->tex, rec + 4, corners * sizeof(TMD_TEXTURE));
                else
                    memcpy(&face->color, rec + 4, sizeof(face->color));
                for (uint32 corner = 0; corner < corners; ++corner)
                {
                    uint32 n_offset_in_prim = indices_offset + ((opcode & 16) ? corner * 4 : 0);
                    uint32 vertex_offset_in_prim = indices_offset + 2 + corner * ((opcode & 16) ? 4 : 2);
                    memcpy(&face->n_idx[corner], rec + n_offset_in_prim, 2);
                    memcpy(&face->vertex[corner], rec + vertex_offset_in_prim, 2);
                    if (face->n_idx[corner] >= desc.n_count || face->vertex[corner] >= desc.vertex_count)
                        abort();
                }
            }
        }
        cursor += prim_bytes;
    }
}

void model_discard_arrays(MODEL_GEOMETRY *mesh)
{
    hd_forget_mesh(mesh);
    free(mesh->faces);
    free(mesh->vertices);
    if (!mesh->prims)
        free(mesh->n_vectors);
    free(mesh->prims);
    *mesh = (MODEL_GEOMETRY){0};
}

void model_discard_table_arrays(void)
{
    for (uint32 model_idx = 0; model_idx < MODEL_CAPACITY; ++model_idx)
    {
        MODEL_RECORD *model = &model_table.recs[model_idx];
        model_discard_arrays(&model->mesh);
        for (uint32 fragment_idx = 0; fragment_idx < model->fragment_count; ++fragment_idx)
        {
            model_discard_arrays(&model->fragments[fragment_idx].geometry);
        }
    }
}

void model_discard_front_arrays(void)
{
    model_discard_arrays(&front_preview.preview_mesh);
    for (uint32 mesh_idx = 0; mesh_idx < 5; ++mesh_idx)
    {
        model_discard_arrays(&front_statistics.rank_meshes[mesh_idx]);
    }
}

void model_free_tmd(MODEL_GEOMETRY *mesh)
{
    heap_free(mesh->reservation);
    model_discard_arrays(mesh);
}

void model_free_converted_mesh(MODEL_GEOMETRY *mesh)
{
    FUNCTION_MARKER(0x8001577C, "SLUS_005.43");
    if (mesh->reservation)
    {
        heap_free(mesh->face_reservation);
        heap_free(mesh->vertex_reservation);
        heap_free(mesh->n_reservation);
        heap_free(mesh->reservation);
        model_discard_arrays(mesh);
    }
}

MODEL_GEOMETRY mesh_import_prims(const MODEL_RECORD *src)
{
    MODEL_GEOMETRY result = {0};
    const MODEL_GEOMETRY *input = &src->mesh;
    uint32 mesh_reservation, vertex_budget, face_budget, n_budget, vertex_idx, n_idx, prim_idx, pass, faces_written = 0;
    SVECTOR *vertices, *n_vectors;
    MOD_FACE *faces;
    FUNCTION_MARKER(0x80015BF4, "SLUS_005.43");
    if (!input->prims)
        abort();
    mesh_reservation = heap_alloc_back(52);
    if (!mesh_reservation)
        abort();
    vertex_budget = heap_alloc_back(input->vertex_count * 8);
    if (!vertex_budget)
        abort();
    result.vertex_reservation = vertex_budget;
    vertices = malloc((input->vertex_count ? input->vertex_count : 1) * sizeof(*vertices));
    if (!vertices)
        abort();
    memset(vertices, 0, input->vertex_count * sizeof(*vertices));
    face_budget = heap_alloc_back(input->prim_count * 60);
    if (!face_budget)
        abort();
    result.face_reservation = face_budget;
    faces = malloc((input->prim_count ? input->prim_count : 1) * sizeof(*faces));
    if (!faces)
        abort();
    memset(faces, 0, input->prim_count * sizeof(*faces));
    n_budget = heap_alloc_back(input->n_count * 8);
    if (!n_budget)
        abort();
    result.n_reservation = n_budget;
    n_vectors = malloc((input->n_count ? input->n_count : 1) * sizeof(*n_vectors));
    if (!n_vectors)
        abort();
    memset(n_vectors, 0, input->n_count * sizeof(*n_vectors));
    for (vertex_idx = 0; vertex_idx < input->vertex_count; ++vertex_idx)
    {
        memcpy(&vertices[vertex_idx], &input->vertices[vertex_idx], 6);
    }
    for (n_idx = 0; n_idx < input->n_count; ++n_idx)
    {
        memcpy(&n_vectors[n_idx], &input->n_vectors[n_idx], 6);
    }
    for (pass = 0; pass < 2; ++pass)
    {
        uint32 corners = pass ? 4 : 3;
        if (pass)
            result.triangle_count = faces_written;
        for (prim_idx = 0; prim_idx < input->prim_count; ++prim_idx)
        {
            const TMD_PRIMITIVE *prim = &input->prims[prim_idx];
            uint32 opcode = prim->code & 0xFC;
            if (!pass && (opcode == 0x24 || opcode == 0x34) || pass && (opcode == 0x2C || opcode == 0x3C))
            {
                MOD_FACE *face = &faces[faces_written++];
                face->corners = corners;
                face->clut = prim->tex[0].attribute;
                face->page = prim->tex[1].attribute;
                for (uint32 corner = 0; corner < corners; ++corner)
                {
                    face->uv[corner] = prim->tex[corner].uv;
                    face->vertex[corner] = prim->vertex[corner];
                }
                if (!pass)
                    face->vertex[3] = 0xFFFFFFFF;
                face->n_idx = prim->n_idx[0];
                face->color = 0x808080;
            }
        }
    }
    mesh_build_adjacency(faces, (sint32)faces_written, vertices);
    result.face_count = faces_written;
    result.reservation = mesh_reservation;
    result.vertices = vertices;
    result.n_vectors = n_vectors;
    result.faces = faces;
    result.vertex_count = input->vertex_count;
    result.n_count = input->n_count;
    return result;
}

typedef struct FRAGMENT_BOUNDARY
{
    uint32 count;
    sint16 vertex[32];
    SVECTOR center;
} FRAGMENT_BOUNDARY;

typedef char fragment_layout_check[sizeof(FRAGMENT_BOUNDARY) == 76 && offsetof(FRAGMENT_BOUNDARY, center) == 68 && sizeof(SVECTOR) == 8 ? 1 : -1];

typedef struct FRAGMENT_DATA
{
    uint32 face_count, boundary_count;
    const uint8 *faces, *boundaries;
} FRAGMENT_DATA;

static uint32 fragment_read_count(const uint8 *data, uint32 size, uint32 *offset)
{
    uint32 count;
    FUNCTION_MARKER(0x80016E58, "SLUS_005.43");
    if (*offset > size || size - *offset < sizeof(count))
        abort();
    memcpy(&count, data + *offset, sizeof(count));
    *offset += sizeof(count);
    return count;
}

static void mesh_extract_fragment(const FRAGMENT_DATA *part, const MODEL_GEOMETRY *src, MODEL_FRAGMENT *fragment)
{
    MODEL_GEOMETRY result = {0};
    uint32 sums[3] = {0, 0, 0};
    sint32 center[3];
    uint32 extra_faces = 0, unique_count = 0;
    uint32 mesh_reservation, face_budget, n_budget, vertex_budget, unique_reservation, pass, boundary_idx, face_idx, point_idx, axis, corner, faces_written, edge;
    SVECTOR *unique_vertices;
    MOD_FACE *faces;
    FUNCTION_MARKER(0x80016E6C, "SLUS_005.43");
    if (!part->face_count || part->face_count > PSX_DRAM_SIZE / sizeof(MOD_FACE))
        abort();
    for (boundary_idx = 0; boundary_idx < part->boundary_count; ++boundary_idx)
    {
        uint32 count;
        memcpy(&count, part->boundaries + boundary_idx * sizeof(FRAGMENT_BOUNDARY), sizeof(count));
        if (count > 32 || count > PSX_DRAM_SIZE / sizeof(MOD_FACE) - part->face_count - extra_faces)
            abort();
        extra_faces += count;
    }
    mesh_reservation = heap_alloc_back(52);
    if (!mesh_reservation)
        abort();
    result.reservation = mesh_reservation;
    result.face_count = part->face_count + extra_faces;
    result.n_count = result.face_count;
    face_budget = heap_alloc_back(result.face_count * sizeof(MOD_FACE));
    if (!face_budget)
        abort();
    result.face_reservation = face_budget;
    faces = malloc(result.face_count * sizeof(MOD_FACE));
    if (!faces)
        abort();
    memset(faces, 0, result.face_count * sizeof(MOD_FACE));
    result.faces = faces;
    n_budget = heap_alloc_back(result.n_count * sizeof(SVECTOR));
    if (!n_budget)
        abort();
    result.n_reservation = n_budget;
    result.n_vectors = malloc(result.n_count * sizeof(SVECTOR));
    if (!result.n_vectors)
        abort();
    memset(result.n_vectors, 0, result.n_count * sizeof(SVECTOR));
    faces_written = extra_faces;
    for (pass = 0; pass < 2; ++pass)
    {
        if (pass)
        {
            result.triangle_count = faces_written;
        }
        for (face_idx = 0; face_idx < part->face_count; ++face_idx)
        {
            uint32 src_face_idx;
            const MOD_FACE *input;
            MOD_FACE *face;
            memcpy(&src_face_idx, part->faces + face_idx * sizeof(src_face_idx), sizeof(src_face_idx));
            if (src_face_idx >= src->face_count)
                abort();
            input = &src->faces[src_face_idx];
            if (input->corners != (pass ? 4 : 3u))
                continue;
            face = &faces[faces_written++];
            memcpy(face, input, offsetof(MOD_FACE, neighbor));
            memset(face->neighbor, 0, sizeof(face->neighbor));
            memcpy(&face->center, &input->center, 6);
            face->trailing_word = input->trailing_word;
        }
    }
    if (faces_written != result.face_count)
        abort();
    for (face_idx = 0; face_idx < part->face_count; ++face_idx)
    {
        MOD_FACE *face = &faces[extra_faces + face_idx];
        if (face->n_idx >= src->n_count)
            abort();
        memcpy(&result.n_vectors[face_idx], &src->n_vectors[face->n_idx], 6);
        face->n_idx = face_idx;
    }
    unique_reservation = heap_alloc_back(src->vertex_count * sizeof(SVECTOR));
    if (!unique_reservation)
        abort();
    unique_vertices = malloc(src->vertex_count * sizeof(SVECTOR));
    if (!unique_vertices)
        abort();
    memset(unique_vertices, 0, src->vertex_count * sizeof(SVECTOR));
    for (face_idx = 0; face_idx < part->face_count; ++face_idx)
    {
        MOD_FACE *face = &faces[extra_faces + face_idx];
        for (corner = 0; corner < face->corners; ++corner)
        {
            uint32 scan_idx, vertex_idx = unique_count;
            const SVECTOR *point;
            if (face->vertex[corner] >= src->vertex_count)
                abort();
            point = &src->vertices[face->vertex[corner]];
            for (scan_idx = 0; scan_idx < unique_count; ++scan_idx)
            {
                if (unique_vertices[scan_idx].vx == point->vx && unique_vertices[scan_idx].vy == point->vy && unique_vertices[scan_idx].vz == point->vz)
                    vertex_idx = scan_idx;
            }
            if (vertex_idx == unique_count)
            {
                if (unique_count >= src->vertex_count)
                    abort();
                memcpy(&unique_vertices[unique_count++], point, 6);
            }
            face->vertex[corner] = vertex_idx;
        }
    }
    if (!unique_count || part->boundary_count > PSX_DRAM_SIZE / sizeof(SVECTOR) - unique_count)
        abort();
    result.vertex_count = unique_count + part->boundary_count;
    vertex_budget = heap_alloc_back(result.vertex_count * sizeof(SVECTOR));
    if (!vertex_budget)
        abort();
    result.vertex_reservation = vertex_budget;
    result.vertices = malloc(result.vertex_count * sizeof(SVECTOR));
    if (!result.vertices)
        abort();
    memset(result.vertices, 0, result.vertex_count * sizeof(SVECTOR));
    for (point_idx = 0; point_idx < unique_count; ++point_idx)
    {
        memcpy(&result.vertices[point_idx], &unique_vertices[point_idx], 6);
    }
    free(unique_vertices);
    heap_free(unique_reservation);
    for (point_idx = 0; point_idx < unique_count; ++point_idx)
    {
        const SVECTOR *point = &result.vertices[point_idx];
        sums[0] += point->vx;
        sums[1] += point->vy;
        sums[2] += point->vz;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        center[axis] = (sint32)sums[axis] / (sint32)unique_count;
        fragment->origin.coords[axis] = (sint16)center[axis];
    }
    for (point_idx = 0; point_idx < unique_count; ++point_idx)
    {
        SVECTOR *point = &result.vertices[point_idx];
        point->vx = (sint16)(point->vx - center[0]);
        point->vy = (sint16)(point->vy - center[1]);
        point->vz = (sint16)(point->vz - center[2]);
    }
    faces_written = 0;
    for (boundary_idx = 0; boundary_idx < part->boundary_count; ++boundary_idx)
    {
        FRAGMENT_BOUNDARY boundary;
        SVECTOR *pivot = &result.vertices[unique_count + boundary_idx];
        memcpy(&boundary, part->boundaries + boundary_idx * sizeof(boundary), sizeof(boundary));
        memcpy(pivot, &boundary.center, 6);
        for (edge = 0; edge < boundary.count; ++edge)
        {
            MOD_FACE *face = &faces[faces_written++];
            const MOD_FACE *material = &faces[extra_faces];
            const SVECTOR *v0, *v1;
            SVECTOR *face_n;
            VECTOR edge_cross = {0}, pivot_edge = {0};
            face->corners = 3;
            face->vertex[0] = boundary.vertex[edge];
            face->vertex[1] = boundary.vertex[(edge + 1) % boundary.count];
            face->vertex[2] = unique_count + boundary_idx;
            face->vertex[3] = 0xFFFFFFFF;
            if (face->vertex[0] >= unique_count || face->vertex[1] >= unique_count)
                abort();
            // each contour reuses the same normal slots
            face->n_idx = part->face_count + edge;
            face->clut = material->clut;
            face->page = material->page;
            memcpy(face->uv, material->uv, sizeof(face->uv));
            face->color = 0x2050;
            memset(face->neighbor, 0, sizeof(face->neighbor));
            memset(&face->center, 0, 6);
            face->trailing_word = 0;
            v0 = &result.vertices[face->vertex[0]];
            v1 = &result.vertices[face->vertex[1]];
            edge_cross.vx = v0->vx - v1->vx;
            edge_cross.vy = v0->vy - v1->vy;
            edge_cross.vz = v0->vz - v1->vz;
            pivot_edge.vx = v0->vx - pivot->vx;
            pivot_edge.vy = v0->vy - pivot->vy;
            pivot_edge.vz = v0->vz - pivot->vz;
            vector_normalize(&edge_cross, &edge_cross);
            vector_normalize(&pivot_edge, &pivot_edge);
            OuterProduct12(&edge_cross, &pivot_edge, &edge_cross);
            vector_normalize(&edge_cross, &edge_cross);
            face_n = &result.n_vectors[face->n_idx];
            face_n->vx = (sint16)(0u - edge_cross.vx);
            face_n->vy = (sint16)(0u - edge_cross.vy);
            face_n->vz = (sint16)(0u - edge_cross.vz);
        }
    }
    fragment->edge_count = extra_faces;
    model_discard_arrays(&fragment->geometry);
    fragment->geometry = result;
}

static void mesh_build_bounds(const MODEL_GEOMETRY *mesh, MODEL_FRAGMENT_BOUNDS *bounds)
{
    sint32 minimum[3] = {999999, 999999, 999999};
    sint32 maximum[3] = {-999999, -999999, -999999};
    sint32 coord[3];
    sint32 radius;
    sint32 mag;
    uint32 vertex_idx;
    uint32 axis;
    uint32 bound_idx;
    uint32 endpoint_sum, span;
    FUNCTION_MARKER(0x80017D10, "SLUS_005.43");
    radius = 0;
    if (mesh->vertex_count)
    {
        vertex_idx = 0;
        do
        {
            const SVECTOR *point = &mesh->vertices[vertex_idx];
            coord[0] = point->vx;
            coord[1] = point->vy;
            coord[2] = point->vz;
            for (axis = 0; axis < 3; ++axis)
            {
                if (maximum[axis] < coord[axis])
                    maximum[axis] = coord[axis];
            }
            for (axis = 0; axis < 3; ++axis)
            {
                if (coord[axis] < minimum[axis])
                    minimum[axis] = coord[axis];
            }
            for (bound_idx = 0; bound_idx < 6; ++bound_idx)
            {
                mag = bound_idx < 3 ? maximum[bound_idx] : minimum[bound_idx - 3];
                if (mag < 0)
                    mag = 0 - (uint32)mag;
                if (radius < mag)
                    radius = mag;
            }
            ++vertex_idx;
        } while (vertex_idx < mesh->vertex_count);
    }
    bounds->header_reservation = heap_alloc_back(20);
    if (!bounds->header_reservation)
        abort();
    bounds->box_reservation = heap_alloc_back(28);
    if (!bounds->box_reservation)
        abort();
    bounds->face_count = mesh->face_count;
    bounds->radius = radius;
    for (axis = 0; axis < 3; ++axis)
    {
        endpoint_sum = maximum[axis] + (uint32)minimum[axis];
        bounds->center.coords[axis] = (sint16)((sint32)endpoint_sum >> 1);
        span = maximum[axis] - (uint32)minimum[axis];
        bounds->half_extent.coords[axis] = (sint16)((sint32)span >> 1);
    }
}

static void mesh_load_fragments(const uint8 *data, uint32 size, MODEL_RECORD *output, const MODEL_GEOMETRY *src)
{
    FRAGMENT_DATA parts[MODEL_FRAGMENT_CAPACITY];
    uint32 fragment_count, fragment_idx, offset = 0;
    FUNCTION_MARKER(0x80017F78, "SLUS_005.43");
    if ((uintptr)data & 3)
        diagnostic_report(666, 0x80011A74, (intptr)0x80011A90);
    fragment_count = fragment_read_count(data, size, &offset);
    if (fragment_count > MODEL_FRAGMENT_CAPACITY)
        abort();
    for (fragment_idx = fragment_count; fragment_idx < output->fragment_count; ++fragment_idx)
    {
        model_discard_arrays(&output->fragments[fragment_idx].geometry);
    }
    output->fragment_count = fragment_count;
    for (fragment_idx = 0; fragment_idx < fragment_count; ++fragment_idx)
    {
        FRAGMENT_DATA *part = &parts[fragment_idx];
        part->face_count = fragment_read_count(data, size, &offset);
        if (part->face_count > (size - offset) / sizeof(uint32))
            abort();
        part->faces = data + offset;
        offset += part->face_count * sizeof(uint32);
    }
    for (fragment_idx = 0; fragment_idx < fragment_count; ++fragment_idx)
    {
        FRAGMENT_DATA *part = &parts[fragment_idx];
        MODEL_FRAGMENT *fragment = &output->fragments[fragment_idx];
        part->boundary_count = fragment_read_count(data, size, &offset);
        if (part->boundary_count > (size - offset) / sizeof(FRAGMENT_BOUNDARY))
            abort();
        part->boundaries = data + offset;
        offset += part->boundary_count * sizeof(FRAGMENT_BOUNDARY);
        mesh_extract_fragment(part, src, fragment);
        mesh_build_bounds(&fragment->geometry, &fragment->bounds);
    }
}

static void game_measure_model_axis_bounds(MODEL_RECORD *model)
{
    const MODEL_GEOMETRY *mesh = &model->mesh;
    uint32 vertex_idx;
    sint32 vertex_count, x, y, z, extent_x, extent_y, extent_z;
    FUNCTION_MARKER(0x8007D1EC, "GAME.OVL");
    extent_x = 0;
    extent_y = 0;
    extent_z = 0;
    vertex_count = mesh->vertex_count;
    for (vertex_idx = 0; (sint32)vertex_idx < vertex_count; ++vertex_idx)
    {
        x = mesh->vertices[vertex_idx].vx;
        y = mesh->vertices[vertex_idx].vy;
        z = mesh->vertices[vertex_idx].vz;
        if (x < 0)
            x = -x;
        if (extent_x < x)
            extent_x = x;
        if (y < 0)
            y = -y;
        if (extent_y < y)
            extent_y = y;
        if (z < 0)
            z = -z;
        if (extent_z < z)
            extent_z = z;
    }
    model->extent_x = (sint16)extent_x;
    model->extent_y = (sint16)extent_y;
    model->extent_z = (sint16)extent_z;
}

void model_init_bounds(MODEL_RECORD *model)
{
    uint32 radius, proj_depth, width, proj_scale;
    FUNCTION_MARKER(0x80082C44, "GAME.OVL");
    radius = game_measure_mesh_radius(&model->mesh);
    proj_depth = video_view.proj;
    width = video_view.width;
    model->radius = radius;
    proj_scale = SquareRoot0((sint32)((width << 7) + proj_depth * proj_depth));
    model->proj_radius = (sint16)((sint32)(model->radius * (proj_scale << 1)) / 512);
    game_measure_model_axis_bounds(model);
}

static void model_load_error(const char *name)
{
#ifndef NDEBUG
    int error = errno ? errno : EIO;
    fprintf(stderr, "Unable to load model file: %s (%s)\n", name, strerror(error));
#endif
    abort();
}

typedef struct MODEL_FILE
{
    uint8 *bytes;
    uint32 reservation, size;
} MODEL_FILE;

typedef struct MODEL_CHUNK
{
    uint32 kind, size;
} MODEL_CHUNK;

static MODEL_FILE model_read_file(const char *name)
{
    MODEL_FILE file;
    file.size = disc_file_size(name);
    if (!file.size || file.size > PSX_DRAM_SIZE)
        model_load_error(name);
    file.reservation = heap_alloc_front(file.size);
    if (!file.reservation)
    {
        abort();
    }
    file.bytes = malloc(file.size);
    if (!file.bytes)
        abort();
    if (res_load_into(name, file.bytes, file.size) != file.size)
    {
        free(file.bytes);
        heap_free(file.reservation);
        model_load_error(name);
    }
    return file;
}

static MODEL_CHUNK model_chunk_header(const uint8 *bytes, uint32 available)
{
    MODEL_CHUNK chunk;
    if (available < sizeof(chunk))
        abort();
    memcpy(&chunk, bytes, sizeof(chunk));
    if (chunk.size > available - sizeof(chunk))
        abort();
    return chunk;
}

static MODEL_GEOMETRY model_decode_tmd(const uint8 *data, uint32 reservation, uint32 size)
{
    uint16 mesh_count;
    MODEL_GEOMETRY result = {0};
    uint32 mesh_idx;
    FUNCTION_MARKER(0x8007D0E0, "GAME.OVL");
    if (size < 12 || size > PSX_DRAM_SIZE)
        abort();
    memcpy(&mesh_count, data + 8, sizeof(mesh_count));
    data += 12;
    size -= 12;
    if (!mesh_count || mesh_count > size / sizeof(TMD_DESCRIPTOR))
        abort();
    for (mesh_idx = 0; mesh_idx < mesh_count; ++mesh_idx)
    {
        TMD_DESCRIPTOR desc;
        const uint8 *rec = data + mesh_idx * sizeof(desc);
        memcpy(&desc, rec, sizeof(desc));
        if (mesh_idx != 0)
        {
            model_check_mesh(data, size, desc, NULL);
            continue;
        }
        if (!desc.vertex_count || desc.prim_count > PSX_DRAM_SIZE / sizeof(MOD_FACE))
            abort();
        result.reservation = reservation;
        result.vertex_count = desc.vertex_count;
        result.n_count = desc.n_count;
        result.prim_count = desc.prim_count;
        result.prims = malloc((desc.prim_count ? desc.prim_count : 1) * sizeof(TMD_PRIMITIVE));
        if (!result.prims)
            abort();
        model_check_mesh(data, size, desc, result.prims);
        // projection reads triples, including the following normals in the final group
        uint32 vector_count = desc.vertex_count + desc.n_count;
        if (desc.n_offset != desc.vertex_offset + desc.vertex_count * sizeof(SVECTOR) || vector_count < (desc.vertex_count + 2) / 3 * 3)
            abort();
        result.vertices = malloc(vector_count * sizeof(SVECTOR));
        if (!result.vertices)
            abort();
        result.n_vectors = result.vertices + desc.vertex_count;
        memcpy(result.vertices, data + desc.vertex_offset, vector_count * sizeof(SVECTOR));
    }
    return result;
}

static MODEL_GEOMETRY model_decode_aligned_tmd(const uint8 *src, uint32 reservation, uint32 size)
{
    FUNCTION_MARKER(0x8007D150, "GAME.OVL");
    FUNCTION_MARKER(0x80091254, "FRONT.OVL");
    size &= ~3;
    if (!reservation || size < 12)
        abort();
    return model_decode_tmd(src, reservation, size);
}

static void game_set_mesh_flat_colors(MODEL_GEOMETRY *mesh, uint32 r, uint32 g, uint32 b)
{
    uint32 prim_idx, code;
    sint32 prim_count;
    FUNCTION_MARKER(0x8007CFD0, "GAME.OVL");
    prim_count = mesh->prim_count;
    for (prim_idx = 0; (sint32)prim_idx < prim_count; ++prim_idx)
    {
        TMD_PRIMITIVE *prim = &mesh->prims[prim_idx];
        code = prim->code & 0xFC;
        if (code == 32 || code == 40 || code == 48 || code == 56)
        {
            prim->color = prim->color & 0xFF000000 | (uint8)r | (uint32)(uint8)g << 8 | (uint32)(uint8)b << 16;
        }
    }
}

uint32 model_load_tmd(const char *name)
{
    MODEL_RECORD *slot;
    MODEL_FILE file;
    MODEL_GEOMETRY mesh;
    uint32 model_idx;
    FUNCTION_MARKER(0x80082B70, "GAME.OVL");
    model_idx = game_model_load.count;
    file = model_read_file(name);
    if (model_idx >= MODEL_CAPACITY)
    {
        diagnostic_report(345, 0x80074620, 0x80074630);
        abort();
    }
    mesh = model_decode_tmd(file.bytes, file.reservation, file.size);
    free(file.bytes);
    slot = &model_table.recs[model_idx];
    slot->mesh = mesh;
    game_set_mesh_flat_colors(&slot->mesh, 255, 255, 255);
    model_init_bounds(slot);
    game_model_load.count += 1;
    return model_idx;
}

static void model_decode_col(MODEL_COLLISION *geometry, const uint8 *src, uint32 size)
{
    const uint8 *root;
    uint32 face_offset, face_count, root_offset, cursor, face_idx_in_file, leaf_face_idx, edge, grp_idx, leaf_idx;
    FUNCTION_MARKER(0x80098124, "GAME.OVL");
    if (size < 20)
        abort();
    memcpy(&face_offset, src, sizeof(face_offset));
    if (face_offset != 20)
        abort();
    memcpy(&face_count, src + 4, sizeof(face_count));
    memcpy(&root_offset, src + 8, sizeof(root_offset));
    if (face_count > COLLISION_FACE_LIMIT || root_offset != 20 + face_count * 60 || root_offset > size || size - root_offset < 28)
        abort();
    memcpy(&geometry->radius, src + 16, sizeof(geometry->radius));
    for (face_idx_in_file = 0; face_idx_in_file < face_count; ++face_idx_in_file)
    {
        COLLISION_FACE *face = &geometry->faces[face_idx_in_file];
        const uint8 *rec = src + 20 + face_idx_in_file * 60;
        memcpy(&face->kind, rec, sizeof(face->kind));
        memcpy(&face->n, rec + 4, sizeof(face->n));
        memcpy(&face->anchor[0], rec + 12, sizeof(face->anchor[0]));
        memcpy(&face->anchor[1], rec + 20, sizeof(face->anchor[1]));
        for (edge = 0; edge < 4; ++edge)
        {
            memcpy(&face->edge_n[edge], rec + 28 + edge * 8, sizeof(face->edge_n[edge]));
        }
    }

    root = src + root_offset;
    memcpy(&geometry->grp_count, root + 24, sizeof(geometry->grp_count));
    if (!geometry->grp_count || geometry->grp_count > COLLISION_GROUP_LIMIT)
        abort();
    cursor = root_offset + 28 * (1 + geometry->grp_count);
    if (cursor > size)
        abort();
    memcpy(&geometry->box.center, root, sizeof(geometry->box.center));
    memcpy(&geometry->box.extent, root + 8, sizeof(geometry->box.extent));
    for (grp_idx = 0; grp_idx < geometry->grp_count; ++grp_idx)
    {
        COLLISION_GROUP *grp = &geometry->grps[grp_idx];
        const uint8 *header = root + 28 * (1 + grp_idx);
        uint32 grp_offset;
        memcpy(&grp_offset, header + 16, sizeof(grp_offset));
        memcpy(&grp->leaf_count, header + 24, sizeof(grp->leaf_count));
        if (!grp->leaf_count || grp->leaf_count > COLLISION_LEAF_LIMIT || grp_offset != cursor - root_offset)
            abort();
        memcpy(&grp->box.center, header, sizeof(grp->box.center));
        memcpy(&grp->box.extent, header + 8, sizeof(grp->box.extent));
        for (leaf_idx = 0; leaf_idx < grp->leaf_count; ++leaf_idx)
        {
            COLLISION_LEAF *leaf = &grp->leaves[leaf_idx];
            const uint8 *rec = src + cursor;
            uint32 stride, child_count;
            if (size - cursor < 28)
                abort();
            memcpy(&child_count, rec + 24, sizeof(child_count));
            memcpy(&stride, rec + 16, sizeof(stride));
            memcpy(&leaf->face_count, rec + 20, sizeof(leaf->face_count));
            if (leaf->face_count > COLLISION_LEAF_FACE_LIMIT || child_count != 0 || stride != 28 + (leaf->face_count * 2 + 3 & ~3u) || stride > size - cursor)
                abort();
            memcpy(&leaf->box.center, rec, sizeof(leaf->box.center));
            memcpy(&leaf->box.extent, rec + 8, sizeof(leaf->box.extent));
            for (leaf_face_idx = 0; leaf_face_idx < leaf->face_count; ++leaf_face_idx)
            {
                uint16 face_idx;
                memcpy(&face_idx, rec + 28 + leaf_face_idx * 2, sizeof(face_idx));
                if (face_idx >= face_count)
                    abort();
                leaf->face_indices[leaf_face_idx] = face_idx;
            }
            cursor += stride;
        }
    }
    if (cursor != size)
        abort();
}

static uint32 model_relocate_tmd_tex(MODEL_GEOMETRY *model, const TEX_INFO *info, uint32 tex_idx)
{
    uint32 format;
    uint32 u;
    uint32 v;
    uint32 clut;
    uint32 page;
    uint32 opcode;
    uint32 prim_idx;
    sint32 prim_count;
    FUNCTION_MARKER(0x8007D39C, "GAME.OVL");
    format = info->mode & 3;
    u = ((uint32)(uint16)info->img_rect.x & 63) << (2 - format & 31);
    v = (uint16)info->img_rect.y & 255;
    clut = ((uint32)info->clut.y << 6) + (info->clut.x >> 4);
    page = info->img_rect.x >> 6;
    page += (uint32)(info->img_rect.y >> 8) << 4;
    page += format << 7;
    page += video_tex_blend << 5;
    prim_count = model->prim_count;
    for (prim_idx = 0; (sint32)prim_idx < prim_count; ++prim_idx)
    {
        TMD_PRIMITIVE *prim = &model->prims[prim_idx];
        opcode = prim->code & 0xFC;
        if ((opcode == 0x24 || opcode == 0x34 || opcode == 0x2C || opcode == 0x3C) && (sint16)prim->tex[1].attribute == ((sint16)(tex_idx | 0x8000)))
        {
            uint32 corners = (opcode & 8) ? 4 : 3;
            prim->tex[0].attribute = (uint16)clut;
            prim->tex[1].attribute = (uint16)page;
            for (uint32 corner = 0; corner < corners; ++corner)
            {
                UV *uv = &prim->tex[corner].uv;
                uv->u = (uint8)(uv->u + u);
                uv->v = (uint8)(uv->v + v);
            }
        }
    }
    return 0;
}

static void model_check_tex(const uint8 *payload, uint32 size, TEX_INFO *info)
{
    if (!tex_read_info(payload, size, info))
        abort();
}

static uint32 model_import_bundle(const MODEL_FILE *file, uint32 first_model)
{
    MODEL_RECORD *slot;
    MODEL_COLLISION *col = NULL;
    MODEL_GEOMETRY converted;
    uint32 fragment_reservation = 0;
    TEX_INFO info;
    MODEL_CHUNK body;
    uint32 end, offset, model_count, tex_idx, fragment_seen;
    MODEL_GEOMETRY mesh;
    uint32 next_model, reservation, key_idx, model_offset, ship_idx, fragment_model_idx, model_idx, key_count = 0;
    const char *model_name;
    uint32 is_gate, already_imported;
    GAME_MODEL_TEXTURE_SLOT *pix_slot, *clut_slot;
    sint32 pix_key, clut_key, shared_count, clut_state;
    FUNCTION_MARKER(0x8009125C, "GAME.OVL");
    end = 0;
    model_count = 0;
    tex_idx = 0;
    fragment_seen = 0;
    body = model_chunk_header(file->bytes, file->size);
    game_model_tex.has_keys = (uint16)0;
    if (body.kind == 0x59444F42)
        end = sizeof(body) + body.size;
    else
        diagnostic_report(120, 0x800746E4, 0x800746FC);
    offset = sizeof(body);
    while (offset < end)
    {
        MODEL_CHUNK block = model_chunk_header(file->bytes + offset, end - offset);
        uint32 kind = block.kind;
        const uint8 *payload;
        offset += sizeof(block);
        payload = file->bytes + offset;
        next_model = first_model + model_count;
        if (kind == 0x53444D54)
        {
            if (first_model >= MODEL_CAPACITY || model_count >= MODEL_CAPACITY - first_model)
                abort();
            tex_idx = 0;
            reservation = heap_alloc_back(block.size);
            mesh = model_decode_aligned_tmd(payload, reservation, block.size);
            ++model_count;
            slot = &model_table.recs[next_model];
            slot->mesh = mesh;
            slot->col = col;
            model_init_bounds(slot);
        }
        else if (kind == 0x44495247)
        {
            if (next_model == 0 || next_model > MODEL_CAPACITY)
                abort();
            uint32 size = block.size;
            uint32 row;
            MODEL_VERTEX_GRID *grid;
            // the last selected halfword ends at byte 549 of the word-aligned grid
            if ((sint32)size < 552)
                abort();
            reservation = heap_alloc_back(size);
            if (!reservation)
                abort();
            grid = &model_table.recs[next_model - 1].grid;
            grid->reservation = reservation;
            memcpy(&grid->axis, payload, sizeof(grid->axis));
            memcpy(&grid->extent, payload + 4, sizeof(grid->extent));
            for (row = 0; row < 16; ++row)
            {
                // the file stores 17 halfwords per row, only 16 are selectable
                memcpy(grid->vertex[row], payload + 8 + row * 34, sizeof(grid->vertex[row]));
            }
        }
        else if (kind == 0x534D4954)
        {
            if ((sint16)game_model_tex.has_keys != 0)
            {
                key_idx = game_model_tex.cursor;
                if (key_idx >= key_count)
                    abort();
                pix_key = (sint16)game_model_tex.pix_keys[key_idx];
                clut_key = (sint16)game_model_tex.clut_keys[key_idx];
                model_check_tex(payload, block.size, &info);
                key_idx = game_model_tex.cursor;
                clut_slot = &game_model_tex.slots[(uint32)clut_key];
                clut_state = (sint16)clut_slot->clut_ready;
                game_model_tex.cursor = key_idx + 1;
                if (clut_state == -1)
                {
                    tex_place(&info, 0);
                    tex_upload(&info, 0);
                    clut_slot->clut_ready = (uint16)0;
                    clut_slot->clut_x = (sint16)((uint16)info.clut.x);
                    clut_slot->clut_y = (sint16)((uint16)info.clut.y);
                }
                else
                {
                    info.clut.x = clut_slot->clut_x;
                    info.clut.y = clut_slot->clut_y;
                }
                pix_slot = &game_model_tex.slots[(uint32)pix_key];
                if ((sint16)pix_slot->pix_ready == -1)
                {
                    tex_place(&info, 1);
                    tex_upload(&info, 1);
                    pix_slot->pix_ready = (uint16)0;
                    pix_slot->pix_x = (sint16)((uint16)info.img_rect.x);
                    pix_slot->pix_y = (sint16)((uint16)info.img_rect.y);
                    pix_slot->mode = info.mode;
                }
                else
                {
                    info.img_rect.x = pix_slot->pix_x;
                    info.img_rect.y = pix_slot->pix_y;
                    info.mode = pix_slot->mode;
                }
            }
            else
            {
                model_check_tex(payload, block.size, &info);
                tex_place(&info, 2);
                tex_upload(&info, 2);
            }
            for (model_offset = 0; (sint32)model_offset < (sint32)model_count; ++model_offset)
            {
                slot = &model_table.recs[first_model + model_offset];
                model_relocate_tmd_tex(&slot->mesh, &info, tex_idx);
            }
            ++tex_idx;
        }
        else if (kind == 0x4D415256)
        {
            uint16 header[2];
            if (block.size < sizeof(header))
                abort();
            memcpy(header, payload, sizeof(header));
            key_count = header[0];
            if (key_count > 31 || key_count > (block.size - 4) / 4)
                abort();
            shared_count = (sint16)game_model_tex.shared_count;
            game_model_tex.cursor = key_count;
            if (shared_count == -1)
                game_model_tex.shared_count = header[1];
            else if (shared_count != (sint16)header[1])
                diagnostic_report(0, 0x80074700, 0x800746FC);
            for (key_idx = 0; key_idx < key_count; ++key_idx)
            {
                uint16 pair[2];
                memcpy(pair, payload + 4 + key_idx * 4, sizeof(pair));
                if (pair[0] >= 540 || pair[1] >= 540)
                    abort();
                game_model_tex.pix_keys[key_idx] = pair[0];
                game_model_tex.clut_keys[key_idx] = pair[1];
            }
            game_model_tex.cursor = 0;
            game_model_tex.has_keys = (uint16)1;
        }
        else if (kind == 0x4C4C4F43)
        {
            uint32 size = block.size;
            if (next_model == 0 || next_model > MODEL_CAPACITY)
                abort();
            reservation = heap_alloc_back(size);
            if (!reservation)
                abort();
            slot = &model_table.recs[next_model - 1];
            col = &slot->col_data;
            col->reservation = reservation;
            model_decode_col(col, payload, size);
            slot->col = col;
        }
        else if (kind == 0x47415246)
        {
            if (block.size < 4)
                abort();
            model_name = script_ships[ship_script.sel_ship].model_name;
            cfg_bind_model(model_name, first_model);
            fragment_seen = 1;
            model_name = script_ships[ship_script.sel_ship].model_name;
            model_idx = cfg_find_model(model_name);
            if (model_idx >= MODEL_CAPACITY)
                abort();
            ship_idx = ship_script.sel_ship;
            gameplay_scratch = model_idx;
            model_name = script_ships[ship_idx].model_name;
            is_gate = strncmp(model_name, "WARPGATE", 9) == 0;
            if (is_gate == 0)
            {
                model_name = script_ships[ship_script.sel_ship].model_name;
                is_gate = strncmp(model_name, "JUMPGATE", 9) == 0;
            }
            if (is_gate == 0)
            {
                fragment_model_idx = gameplay_scratch;
                XASSERT(fragment_model_idx < MODEL_CAPACITY);
                slot = &model_table.recs[fragment_model_idx];
                if (slot->imported == 0)
                {
                    converted = mesh_import_prims(slot);
                    fragment_reservation = converted.reservation;
                    fragment_model_idx = gameplay_scratch;
                    XASSERT(fragment_model_idx < MODEL_CAPACITY);
                    slot = &model_table.recs[fragment_model_idx];
                    model_free_tmd(&slot->mesh);
                    fragment_model_idx = gameplay_scratch;
                    XASSERT(fragment_model_idx < MODEL_CAPACITY);
                    slot = &model_table.recs[fragment_model_idx];
                    slot->mesh = converted;
                    slot->imported = 1;
                }
            }
            fragment_model_idx = gameplay_scratch;
            XASSERT(fragment_model_idx < MODEL_CAPACITY);
            slot = &model_table.recs[fragment_model_idx];
            if (!slot->imported || !fragment_reservation || fragment_reservation != slot->mesh.reservation)
                abort();
            mesh_load_fragments(payload, block.size, slot, &slot->mesh);
        }
        else if (kind != 0x11 && kind != 0x5354414D && kind != 0x59444F42)
        {
            diagnostic_report(666, 0x8007472C, 0x800746FC);
        }
        offset += block.size;
    }
    if (fragment_seen != 0)
    {
        for (model_offset = 0; (sint32)model_offset < (sint32)model_count; ++model_offset)
        {
            model_idx = first_model + model_offset;
            XASSERT(model_idx < MODEL_CAPACITY);
            slot = &model_table.recs[model_idx];
            already_imported = slot->imported;
            gameplay_scratch = model_idx;
            if (already_imported == 0)
            {
                converted = mesh_import_prims(slot);
                model_idx = gameplay_scratch;
                XASSERT(model_idx < MODEL_CAPACITY);
                slot = &model_table.recs[model_idx];
                model_free_tmd(&slot->mesh);
                model_idx = gameplay_scratch;
                XASSERT(model_idx < MODEL_CAPACITY);
                slot = &model_table.recs[model_idx];
                slot->mesh = converted;
                slot->imported = 1;
            }
        }
    }
    if (model_count == 0)
        diagnostic_report(0, 0x8007473C, 0x800746FC);
    game_model_load.sel_count = game_model_load.sel_count - 1 + model_count;
    return first_model + model_count;
}

uint32 model_load_game_bundle(const char *name)
{
    MODEL_FILE file;
    uint32 first_model, next_model;
    FUNCTION_MARKER(0x80082AEC, "GAME.OVL");
    file = model_read_file(name);
    first_model = game_model_load.count;
    next_model = model_import_bundle(&file, first_model);
    game_model_load.count = next_model;
    free(file.bytes);
    heap_free(file.reservation);
    game_model_load.last_bundle_count = game_model_load.count - first_model;
    return first_model;
}

static uint32 front_parse_model_bundle(const MODEL_FILE *file, uint32 first_model)
{
    MODEL_RECORD *model;
    TEX_INFO info;
    MODEL_CHUNK body;
    uint32 offset, end = 0;
    uint32 model_count = 0;
    uint32 tex_idx = 0;
    uint32 reservation;
    MODEL_GEOMETRY mesh;
    uint32 model_idx, model_offset;
    FRONT_MODEL_BOUNDS *bounds;
    FUNCTION_MARKER(0x800914BC, "FRONT.OVL");
    body = model_chunk_header(file->bytes, file->size);
    if (body.kind == 0x59444F42)
        end = sizeof(body) + body.size;
    else
        diagnostic_report(120, 0x80086A48, (intptr)0x8008690C);
    offset = sizeof(body);
    while (offset < end)
    {
        MODEL_CHUNK block = model_chunk_header(file->bytes + offset, end - offset);
        uint32 kind = block.kind;
        const uint8 *payload;
        offset += sizeof(block);
        payload = file->bytes + offset;
        if (kind == 0x53444D54)
        {
            if (first_model >= FRONT_MODEL_CAPACITY || model_count >= FRONT_MODEL_CAPACITY - first_model)
                abort();
            tex_idx = 0;
            reservation = heap_alloc_back(block.size);
            mesh = model_decode_aligned_tmd(payload, reservation, block.size);
            model_idx = first_model + model_count;
            ++model_count;
            model = &model_table.recs[model_idx];
            bounds = &front_preview.bounds[model_idx];
            model->mesh = mesh;
            model->col = NULL;
            front_build_model_bounds(model, bounds);
        }
        else if (kind == 0x534D4954)
        {
            model_check_tex(payload, block.size, &info);
            tex_place(&info, 2);
            tex_upload(&info, 2);
            for (model_offset = 0; (sint32)model_offset < (sint32)model_count; ++model_offset)
            {
                model = &model_table.recs[first_model + model_offset];
                front_relocate_tmd_tex(&model->mesh, &info, tex_idx);
            }
            ++tex_idx;
        }
        offset += block.size;
    }
    if (!model_count)
        diagnostic_report(0, 0x80086A60, 0);
    return first_model + model_count;
}

uint32 front_load_model_bundle(const char *name)
{
    MODEL_FILE file;
    uint32 first_model;
    uint32 next_model;
    FUNCTION_MARKER(0x800916D0, "FRONT.OVL");
    file = model_read_file(name);
    first_model = front_preview.model_count;
    next_model = front_parse_model_bundle(&file, first_model);
    front_preview.model_count = next_model;
    free(file.bytes);
    heap_free(file.reservation);
    return first_model;
}

uint32 front_load_slot_bundle(uint32 slot)
{
    FRONT_SHIP *ship;
    MODEL_FILE file;
    uint32 first_model;
    uint32 next_model;
    FRONT_MODEL_BOUNDS *bounds;
    sint32 ship_len;
    const char *name;
    FUNCTION_MARKER(0x80091740, "FRONT.OVL");
    ship = front_preview_ship(front_preview.slots[slot].ship_idx);
    name = ship->bundle;
    file = model_read_file(name);
    first_model = front_preview.model_count;
    next_model = front_parse_model_bundle(&file, first_model);
    front_preview.model_count = next_model;
    free(file.bytes);
    heap_free(file.reservation);
    ship = front_preview_ship(front_preview.slots[slot].ship_idx);
    ship_len = ship->len;
    if (next_model <= first_model)
        model_load_error(name);
    bounds = &front_preview.bounds[first_model];
    bounds->spin_step = (sint16)30;
    while (ship_len > 0)
    {
        ship_len >>= 1;
        bounds->spin_step = (sint16)((uint32)((uint16)bounds->spin_step) - 2);
    }
    return first_model;
}

static sint32 game_measure_mesh_radius(const MODEL_GEOMETRY *mesh)
{
    uint32 vertex_idx;
    sint32 vertex_count, radius, vertex_len;
    FUNCTION_MARKER(0x8007D2FC, "GAME.OVL");
    radius = 0;
    vertex_idx = 0;
    if (((sint32)mesh->vertex_count) <= 0)
        return radius;
    do
    {
        vertex_len = vector_len_approx(mesh->vertices[vertex_idx].vx, mesh->vertices[vertex_idx].vy, mesh->vertices[vertex_idx].vz);
        if (radius < vertex_len)
            radius = vertex_len;
        vertex_count = mesh->vertex_count;
        ++vertex_idx;
    } while ((sint32)vertex_idx < vertex_count);
    return radius;
}

void game_load_bound_bundle(const char *name)
{
    FUNCTION_MARKER(0x8009756C, "GAME.OVL");
    game_model_load.sel_count = 1;
    uint32 first_model = model_load_game_bundle(name);
    game_model_load.first_model = first_model;
    cfg_bind_model(name, first_model);
}

void game_scale_mesh(MODEL_GEOMETRY *mesh, uint32 scale)
{
    uint32 vertex_idx, x, y, z;
    sint32 vertex_count;
    FUNCTION_MARKER(0x8007D050, "GAME.OVL");
    vertex_count = mesh->vertex_count;
    for (vertex_idx = 0; (sint32)vertex_idx < vertex_count; ++vertex_idx)
    {
        x = mesh->vertices[vertex_idx].vx * scale;
        y = mesh->vertices[vertex_idx].vy * scale;
        z = mesh->vertices[vertex_idx].vz * scale;
        mesh->vertices[vertex_idx].vx = (sint16)((sint32)x / 4096);
        mesh->vertices[vertex_idx].vy = (sint16)((sint32)y / 4096);
        mesh->vertices[vertex_idx].vz = (sint16)((sint32)z / 4096);
    }
}

void model_init_table(void)
{
    uint32 reservation, model_idx;
    FUNCTION_MARKER(0x800830CC, "GAME.OVL");
    game_clear_model_indices();
    reservation = heap_alloc_back(MODEL_TABLE_HEAP_BYTES);
    if (reservation == 0)
        abort();
    model_discard_table_arrays();
    model_table.heap_reservation = reservation;
    for (model_idx = 0; model_idx < MODEL_CAPACITY; ++model_idx)
    {
        MODEL_RECORD *model = &model_table.recs[model_idx];
        model->mesh = (MODEL_GEOMETRY){0};
        model->imported = 0;
        model->fragment_count = 0;
        model->col = NULL;
        model->grid.reservation = 0;
    }
}

void model_reset_tex_cache(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x80091210, "GAME.OVL");
    game_model_tex.shared_count = 0xFFFF;
    for (slot = 0; slot < 540; ++slot)
    {
        game_model_tex.slots[slot].clut_ready = 0xFFFF;
        game_model_tex.slots[slot].pix_ready = 0xFFFF;
    }
}
