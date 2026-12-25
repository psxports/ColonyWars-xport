#include "game_functions.h"
#include <stdlib.h>
#include <string.h>

static void *write_textured_face(uint32 face, uint32 corners, const uint32 *screen, uint32 color)
{
    uint16 uv[4], clut, page;
    uint32 vertex;
    uint32 semi;
    POINT_T *points;
    void *packet = psx_addr(r_u32(0x80040690), corners == 4 ? sizeof(POLY_FT4) : sizeof(POLY_FT3));

    semi = mesh_draw_state.texture_semi_trans;
    if (corners == 4)
    {
        POLY_FT4 *quad = packet;
        quad->rgbc.rgbc = color;
        quad->rgbc.code = (uint8)(semi + 0x2C);
        setlen(quad, 9);
        points = quad->p;
    }
    else
    {
        POLY_FT3 *triangle = packet;
        triangle->rgbc.rgbc = color;
        triangle->rgbc.code = (uint8)(semi + 0x24);
        setlen(triangle, 7);
        points = triangle->p;
    }
    for (vertex = 0; vertex < corners; ++vertex)
    {
        points[vertex].xy.xy = screen[vertex];
    }
    for (vertex = 0; vertex < corners; ++vertex)
    {
        uv[vertex] = r_u16(face + 28 + vertex * 2);
    }
    for (vertex = 0; vertex < corners; ++vertex)
    {
        points[vertex].uv.uv = uv[vertex];
    }
    clut = r_u16(face + 24);
    page = r_u16(face + 26);
    points[0].attr = clut;
    points[1].attr = page;
    return packet;
}

static uint32 mesh_ordering_slot(uint32 depth)
{
    uint32 base = r_u32(0x800421AC);
    if ((sint32)depth < 0x4000)
    {
        if ((sint32)depth < 0)
            depth = 0;
        return base + ((depth >> 6) + 64) * 4;
    }
    if ((sint32)depth > 0x3FFFFE)
        depth = 0x3FFFFE;
    return base + ((depth >> 11) + 320) * 4;
}

typedef struct MESH_PROJECTION
{
    uint16 *depth;
    sint32 count;
} MESH_PROJECTION;

static MESH_PROJECTION project_mesh(uint32 mesh, sint32 adaptive)
{
    MESH_PROJECTION projected;
    sint32 count = r_s32(mesh + 4);
    sint32 groups;
    size_t iterations;
    const SVECTOR *vertices = NULL;
    uint32 address;
    sint32 complete, remaining;

    if (!adaptive)
    {
        geometry_workspace.mesh_screen = geometry_workspace.screen;
        projected.depth = geometry_workspace.depth;
    }
    else if (count >= 254)
    {
        geometry_workspace.mesh_screen = geometry_workspace.screen;
        projected.depth = geometry_workspace.scratch.depth;
    }
    else if (count >= 169)
    {
        geometry_workspace.mesh_screen = geometry_workspace.scratch.screen;
        projected.depth = geometry_workspace.depth;
    }
    else
    {
        geometry_workspace.mesh_screen = geometry_workspace.scratch.adaptive.screen;
        projected.depth = geometry_workspace.scratch.adaptive.depth;
    }
    if (adaptive)
        count = r_s32(mesh + 4);
    projected.count = count;
    groups = count / 3;
    if (groups * 3 < count)
        ++groups;
    address = r_u32(mesh);
    iterations = groups > 0 ? (size_t)groups : 1;
    if (iterations > (adaptive ? MESH_ADAPTIVE_GROUP_LIMIT : MESH_FIXED_GROUP_LIMIT))
        abort();
    if (count > 0)
    {
        if (!address)
            abort();
        vertices = (const SVECTOR *)psx_addr(address, (size_t)count * sizeof(*vertices));
    }
    complete = count > 0 ? count / 3 : 0;
    remaining = count > 0 ? count % 3 : 0;
    if (complete)
    {
        RotTransPers3N(vertices, geometry_workspace.mesh_screen, projected.depth, projection_flags.groups, complete);
    }
    if (remaining || !complete)
    {
        // the final triple must not read the next heap block
        SVECTOR tail[3] = {0};
        sint32 start = complete * 3;
        if (remaining)
            memcpy(tail, vertices + start, (size_t)remaining * sizeof(*vertices));
        RotTransPers3N(tail, geometry_workspace.mesh_screen + start, projected.depth + start,
            projection_flags.groups + complete, 1);
    }
    return projected;
}

static sint32 mesh_face_indices(uint32 face, uint32 corners, sint32 count, uint32 indices[4])
{
    uint32 vertex;
    for (vertex = 0; vertex < corners; ++vertex)
    {
        uint32 index = r_u32(face + 4 + vertex * 4);
        if (count <= 0 || index >= (uint32)count)
            return 0;
        indices[vertex] = index;
    }
    return 1;
}

static void render_emit_mesh_lit(uint32 mesh, const MESH_PROJECTION *projected);
static void render_emit_mesh_wire(uint32 mesh, uint32 color, const MESH_PROJECTION *projected);
static void render_emit_mesh_wire_front(uint32 mesh, uint32 color, const MESH_PROJECTION *projected);
static void render_emit_mesh_overlay(uint32 mesh, const MESH_PROJECTION *projected);
static void render_emit_mesh_depth(uint32 mesh, const MESH_PROJECTION *projected);

void mesh_render_fixed(uint32 mesh)
{
    MESH_PROJECTION projected;
    FUNCTION_MARKER(0x80016468, "SLUS_005.43");
    projected = project_mesh(mesh, 0);
    render_emit_mesh_lit(mesh, &projected);
}

void mesh_render_fixed_alternate(uint32 mesh)
{
    MESH_PROJECTION projected;
    FUNCTION_MARKER(0x8001650C, "SLUS_005.43");
    projected = project_mesh(mesh, 0);
    render_emit_mesh_overlay(mesh, &projected);
}

void mesh_render_adaptive(uint32 mesh, uint32 mode)
{
    MESH_PROJECTION projected;
    FUNCTION_MARKER(0x800165B0, "SLUS_005.43");
    projected = project_mesh(mesh, 1);
    render_emit_mesh_wire(mesh, mode, &projected);
}

void mesh_render_adaptive_alternate(uint32 mesh, uint32 mode)
{
    MESH_PROJECTION projected;
    FUNCTION_MARKER(0x800166D4, "SLUS_005.43");
    projected = project_mesh(mesh, 1);
    render_emit_mesh_wire_front(mesh, mode, &projected);
}

void mesh_render_adaptive_single(uint32 mesh)
{
    MESH_PROJECTION projected;
    FUNCTION_MARKER(0x800167F8, "SLUS_005.43");
    projected = project_mesh(mesh, 1);
    render_emit_mesh_depth(mesh, &projected);
}

sint32 render_set_semi_trans(sint32 enabled)
{
    uint32 flag;
    FUNCTION_MARKER(0x80016E20, "SLUS_005.43");
    flag = enabled ? 2 : 0;
    mesh_draw_state.texture_semi_trans = flag;
    return 2;
}

static void render_emit_mesh_lit(uint32 mesh, const MESH_PROJECTION *projected)
{
    static const uint32 quad_tests[4][3] = {{0, 1, 3}, {1, 3, 2}, {3, 2, 0}, {2, 0, 1}};
    uint32 face;
    const sint32 *screen;
    uint32 normals;
    uint32 indices[4];
    uint32 point[4];
    uint32 pass;
    uint32 corners;
    uint32 vertex;
    uint32 test;
    uint32 axis;
    uint32 normal;
    uint32 color;
    void *packet;
    uint32 depth;
    uint32 shift;
    uint32 slot;
    sint32 counts[2];
    sint32 remaining;
    sint32 z[4];
    sint32 sum;
    sint32 far;
    sint32 minimum;
    sint32 maximum;
    sint32 coordinate;
    sint32 span[2];
    sint32 visible;
    FUNCTION_MARKER(0x80018094, "SLUS_005.43");
    face = r_u32(mesh + 32);
    counts[0] = r_s32(mesh + 24);
    counts[1] = r_s32(mesh + 28);
    screen = geometry_workspace.mesh_screen;
    normals = r_u32(mesh + 8);
    (void)r_u32(mesh);
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        for (remaining = counts[pass]; remaining > 0; --remaining, face += 60)
        {
            if (!mesh_face_indices(face, corners, projected->count, indices))
                continue;
            for (vertex = 0; vertex < corners; ++vertex)
            {
                z[vertex] = (sint16)projected->depth[indices[vertex]];
            }
            sum = z[0] + z[1] + z[2];
            if (!pass)
            {
                if (!sum)
                    continue;
                far = ((sum + z[2]) >> 2) - 2048;
            }
            else
            {
                sum += z[3];
                far = (sum >> 2) - 2048;
                if (far < 0 && !sum)
                    continue;
            }
            if (far < 0)
            {
                if (!pass)
                {
                    for (vertex = 0; vertex < 3; ++vertex)
                    {
                        point[vertex] = (uint32)screen[indices[vertex]];
                    }
                    if (NormalClip((sint32)point[0], (sint32)point[1], (sint32)point[2]) < 0)
                        continue;
                }
                visible = 1;
                for (axis = 0; axis < 2; ++axis)
                {
                    minimum = (sint16)((uint32)screen[indices[0]] >> (axis * 16));
                    maximum = minimum;
                    for (vertex = 1; vertex < corners; ++vertex)
                    {
                        coordinate = (sint16)((uint32)screen[indices[vertex]] >> (axis * 16));
                        if (coordinate <= minimum)
                            minimum = coordinate;
                        if (coordinate >= maximum && !(pass && axis == 1 && vertex == 3))
                            maximum = coordinate;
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
                        render_subdivide_triangle_large(mesh, face);
                        continue;
                    }
                    if (span[0] >= 128 || span[1] > 64)
                    {
                        render_subdivide_triangle_medium(mesh, face);
                        continue;
                    }
                }
                else
                {
                    if (span[0] >= 256 || span[1] > 128)
                    {
                        visible = 0;
                        for (test = 0; test < 4; ++test)
                        {
                            for (vertex = 0; vertex < 3; ++vertex)
                            {
                                point[vertex] = (uint32)screen[indices[quad_tests[test][vertex]]];
                            }
                            if (NormalClip((sint32)point[0], (sint32)point[1], (sint32)point[2]) >= 0)
                            {
                                visible = 1;
                                break;
                            }
                        }
                        if (visible)
                            render_subdivide_quad_large(mesh, face);
                        continue;
                    }
                    for (vertex = 0; vertex < 3; ++vertex)
                    {
                        point[vertex] = (uint32)screen[indices[vertex]];
                    }
                    if (NormalClip((sint32)point[0], (sint32)point[1], (sint32)point[2]) < 0)
                        continue;
                    /* original thresholds use the packed points */
                    if ((sint32)(point[2] - 128) >= 0 || (sint32)(point[1] - 64) > 0)
                    {
                        render_subdivide_quad_medium(mesh, face);
                        continue;
                    }
                }
            }
            for (vertex = 0; vertex < corners; ++vertex)
            {
                point[vertex] = (uint32)screen[indices[vertex]];
            }
            if (NormalClip((sint32)point[0], (sint32)point[1], (sint32)point[2]) < 0)
                continue;
            normal = (r_u32(face + 20) << 3) + normals;
            color = r_u32(face + 36);
            xport_gte_write_data(0, r_u32(normal));
            xport_gte_write_data(1, r_u32(normal + 4));
            xport_gte_write_data(6, color);
            xport_gte_execute(0x108041B);
            color = xport_gte_read_data(22);
            packet = write_textured_face(face, corners, point, color);
            for (vertex = 0; vertex < corners; ++vertex)
            {
                z[vertex] = (sint16)projected->depth[indices[vertex]];
            }
            sum = pass ? z[0] : z[0] * 2;
            sum += z[1] + z[2];
            if (pass)
                sum += z[3];
            shift = mesh_draw_state.depth_shift;
            depth = ((uint32)sum >> 2) << (shift & 31);
            slot = mesh_ordering_slot(depth);
            AddPrim(psx_addr(slot, 4), packet);
            w_u32(0x80040690, r_u32(0x80040690) + (pass ? 40 : 32));
        }
    }
}

static void render_emit_mesh_wire(uint32 mesh, uint32 color, const MESH_PROJECTION *projected)
{
    uint32 face;
    uint32 counts[2];
    const sint32 *screen;
    uint32 pass;
    uint32 remaining;
    uint32 corners;
    uint32 vertex;
    uint32 indices[4];
    uint32 point[4];
    LINE_F4 *outline;
    LINE_F2 *closing;
    uint32 depth;
    uint32 slot;
    sint32 sum;
    FUNCTION_MARKER(0x80018AA4, "SLUS_005.43");
    face = r_u32(mesh + 32);
    counts[0] = r_u32(mesh + 24);
    counts[1] = r_u32(mesh + 28);
    screen = geometry_workspace.mesh_screen;
    (void)r_u32(mesh + 8);
    (void)r_u32(mesh);
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        remaining = counts[pass];
        if (!remaining)
            continue;
        do
        {
            if (!mesh_face_indices(face, corners, projected->count, indices))
                goto next_face;
            sum = 0;
            for (vertex = 0; vertex < corners; ++vertex)
            {
                sum += (sint16)projected->depth[indices[vertex]];
            }
            if (sum)
            {
                for (vertex = 0; vertex < corners; ++vertex)
                {
                    point[vertex] = (uint32)screen[indices[vertex]];
                }
                outline = psx_addr(r_u32(0x80040690), sizeof(*outline));
                outline->rgbc.rgbc = color;
                outline->rgbc.code = 0x4E;
                setlen(outline, 6);
                outline->p[0].xy = point[0];
                outline->p[1].xy = point[1];
                outline->p[2].xy = point[pass ? 3 : 2];
                outline->p[3].xy = point[pass ? 2 : 0];
                outline->pad = 0x55555555;
                depth = 50u << (mesh_draw_state.depth_shift & 31);
                slot = mesh_ordering_slot(depth);
                AddPrim(psx_addr(slot, 4), outline);
                w_u32(0x80040690, r_u32(0x80040690) + 28);
                if (pass)
                {
                    closing = psx_addr(r_u32(0x80040690), sizeof(*closing));
                    closing->rgbc.rgbc = color;
                    closing->rgbc.code = 0x42;
                    setlen(closing, 3);
                    closing->p[0].xy = point[2];
                    closing->p[1].xy = point[0];
                    (void)mesh_draw_state.depth_shift;
                    w_u32(0x80040690, r_u32(0x80040690) + 16);
                    /* the original leaves this closing line unlinked */
                }
            }
        next_face:
            face += 60;
            --remaining;
        } while ((sint32)remaining > 0);
    }
}

static void render_emit_mesh_wire_front(uint32 mesh, uint32 color, const MESH_PROJECTION *projected)
{
    uint32 face;
    uint32 counts[2];
    const sint32 *screen;
    uint32 pass;
    uint32 remaining;
    uint32 corners;
    uint32 vertex;
    uint32 indices[4];
    uint32 point[4];
    LINE_F4 *outline;
    LINE_F2 *closing;
    uint32 slot;
    sint32 sum;
    FUNCTION_MARKER(0x80018F10, "SLUS_005.43");
    face = r_u32(mesh + 32);
    counts[0] = r_u32(mesh + 24);
    counts[1] = r_u32(mesh + 28);
    screen = geometry_workspace.mesh_screen;
    (void)r_u32(mesh + 8);
    (void)r_u32(mesh);
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        remaining = counts[pass];
        if (!remaining)
            continue;
        do
        {
            if (!mesh_face_indices(face, corners, projected->count, indices))
                goto next_face;
            if (!pass)
            {
                sum = 0;
                for (vertex = 0; vertex < 3; ++vertex)
                {
                    sum += (sint16)projected->depth[indices[vertex]];
                }
                if (!sum)
                    goto next_face;
            }
            for (vertex = 0; vertex < corners; ++vertex)
            {
                point[vertex] = (uint32)screen[indices[vertex]];
            }
            if (NormalClip((sint32)point[0], (sint32)point[1], (sint32)point[2]) < 0)
                goto next_face;
            outline = psx_addr(r_u32(0x80040690), sizeof(*outline));
            outline->rgbc.rgbc = color;
            outline->rgbc.code = 0x4E;
            setlen(outline, 6);
            outline->p[0].xy = point[0];
            outline->p[1].xy = point[1];
            outline->p[2].xy = point[pass ? 3 : 2];
            outline->p[3].xy = point[pass ? 2 : 0];
            outline->pad = 0x55555555;
            slot = r_u32(0x800421AC);
            AddPrim(psx_addr(slot, 4), outline);
            w_u32(0x80040690, r_u32(0x80040690) + 28);
            if (pass)
            {
                closing = psx_addr(r_u32(0x80040690), sizeof(*closing));
                closing->rgbc.rgbc = color;
                closing->rgbc.code = 0x42;
                setlen(closing, 3);
                closing->p[0].xy = point[2];
                closing->p[1].xy = point[0];
                slot = r_u32(0x800421AC);
                AddPrim(psx_addr(slot, 4), closing);
                w_u32(0x80040690, r_u32(0x80040690) + 16);
            }
        next_face:
            face += 60;
            --remaining;
        } while ((sint32)remaining > 0);
    }
}

static void project_subdivision(uint32 mesh, uint32 face, uint32 corners,
    const uint32 *original_slots, const uint32 midpoint_pairs[][3], uint32 pair_count)
{
    MESH_SUBDIVISION *scratch = &geometry_workspace.scratch.subdivision;
    uint32 source[4], words[4];
    uint16 uv[4];
    uint32 index, axis, pair;
    uint32 vertices;

    for (index = 0; index < 4; ++index)
    {
        source[index] = r_u32(face + 4 + index * 4) << 3;
    }
    vertices = r_u32(mesh);
    for (index = 0; index < corners; ++index)
    {
        source[index] += vertices;
    }
    for (axis = 0; axis < 2; ++axis)
    {
        for (index = 0; index < corners; ++index)
        {
            words[index] = r_u32(source[index] + axis * 4);
        }
        for (index = 0; index < corners; ++index)
        {
            scratch->vertices[original_slots[index]].words[axis] = words[index];
        }
    }
    for (pair = 0; pair < pair_count; ++pair)
    {
        const SUBDIVISION_VERTEX *a = &scratch->vertices[midpoint_pairs[pair][0]];
        const SUBDIVISION_VERTEX *b = &scratch->vertices[midpoint_pairs[pair][1]];
        SUBDIVISION_VERTEX *mid = &scratch->vertices[midpoint_pairs[pair][2]];
        for (axis = 0; axis < 3; ++axis)
        {
            mid->coordinate[axis] = (sint16)((a->coordinate[axis] + b->coordinate[axis]) >> 1);
        }
    }
    for (index = 0; index < corners; ++index)
    {
        uv[index] = r_u16(face + 28 + index * 2);
    }
    for (index = 0; index < corners; ++index)
    {
        scratch->uv[original_slots[index]].uv = uv[index];
    }
    for (pair = 0; pair < pair_count; ++pair)
    {
        UV a = scratch->uv[midpoint_pairs[pair][0]];
        UV b = scratch->uv[midpoint_pairs[pair][1]];
        UV *mid = &scratch->uv[midpoint_pairs[pair][2]];
        mid->u = (uint8)((a.u + b.u) >> 1);
        mid->v = (uint8)((a.v + b.v) >> 1);
    }
    for (index = 0; index < corners + pair_count; ++index)
    {
        xport_gte_write_data(0, scratch->vertices[index].words[0]);
        xport_gte_write_data(1, scratch->vertices[index].words[1]);
        xport_gte_execute(0x180001);
        scratch->screen[index] = xport_gte_read_data(14);
        scratch->depth[index] = xport_gte_read_data(19);
    }
}

void render_subdivide_triangle_medium(uint32 mesh, uint32 face)
{
    static const uint32 original_slots[3] = {0, 3, 5};
    static const uint32 midpoint_pairs[3][3] = {{0, 3, 1}, {0, 5, 2}, {3, 5, 4}};
    static const uint32 triangles[4][3] = {{0, 1, 2}, {1, 3, 4}, {1, 2, 4}, {2, 4, 5}};
    const MESH_SUBDIVISION *scratch = &geometry_workspace.scratch.subdivision;
    uint32 words[3];
    uint32 index, pair;
    uint32 normal;
    uint32 color;
    uint16 page;
    uint16 clut;
    uint32 point[3];
    uint16 uv[3];
    uint32 sum;
    uint32 depth;
    POLY_FT3 *poly;
    uint32 semi;
    uint32 slot;
    FUNCTION_MARKER(0x800192DC, "SLUS_005.43");
    project_subdivision(mesh, face, 3, original_slots, midpoint_pairs, 3);
    page = r_u16(face + 26);
    clut = r_u16(face + 24);
    normal = r_u32(face + 20) << 3;
    normal += r_u32(mesh + 8);
    color = r_u32(face + 36);
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    xport_gte_write_data(6, color);
    xport_gte_execute(0x108041B);
    color = xport_gte_read_data(22);
    for (pair = 0; pair < 4; ++pair)
    {
        for (index = 0; index < 3; ++index)
        {
            words[index] = scratch->depth[triangles[pair][index]];
        }
        sum = words[0] + words[1] + words[2] + words[2];
        if (!sum)
            continue;
        depth = sum >> 2;
        for (index = 0; index < 3; ++index)
        {
            point[index] = scratch->screen[triangles[pair][index]];
        }
        for (index = 0; index < 3; ++index)
        {
            uv[index] = scratch->uv[triangles[pair][index]].uv;
        }
        poly = psx_addr(r_u32(0x80040690), sizeof(*poly));
        semi = mesh_draw_state.texture_semi_trans;
        poly->rgbc.rgbc = color;
        poly->rgbc.code = (uint8)(semi + 0x24);
        setlen(poly, 7);
        for (index = 0; index < 3; ++index)
        {
            poly->p[index].xy.xy = point[index];
        }
        for (index = 0; index < 3; ++index)
        {
            poly->p[index].uv.uv = uv[index];
        }
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        depth <<= mesh_draw_state.depth_shift & 31;
        slot = mesh_ordering_slot(depth);
        AddPrim(psx_addr(slot, 4), poly);
        w_u32(0x80040690, r_u32(0x80040690) + 32);
    }
}

void render_subdivide_triangle_large(uint32 mesh, uint32 face)
{
    static const uint32 original_slots[3] = {0, 10, 14};
    static const uint32 midpoint_pairs[12][3] = {
        {0, 10, 3}, {0, 14, 5}, {10, 14, 12}, {0, 3, 1}, {0, 5, 2}, {3, 5, 4},
        {3, 10, 6}, {3, 12, 7}, {10, 12, 11}, {5, 12, 8}, {5, 14, 9}, {12, 14, 13}};
    static const uint32 triangles[16][3] = {
        {0, 1, 2}, {1, 3, 4}, {1, 2, 4}, {2, 4, 5}, {3, 4, 7}, {4, 7, 8},
        {4, 5, 8}, {7, 8, 12}, {3, 6, 7}, {6, 10, 11}, {6, 7, 11}, {7, 11, 12},
        {5, 8, 9}, {8, 9, 13}, {8, 12, 13}, {9, 13, 14}};
    const MESH_SUBDIVISION *scratch = &geometry_workspace.scratch.subdivision;
    uint32 words[3];
    uint32 index, pair;
    uint32 normal;
    uint32 color;
    uint16 page;
    uint16 clut;
    uint32 point[3];
    uint16 uv[3];
    uint32 sum;
    uint32 depth;
    POLY_FT3 *poly;
    uint32 semi;
    uint32 slot;
    FUNCTION_MARKER(0x80019AEC, "SLUS_005.43");
    project_subdivision(mesh, face, 3, original_slots, midpoint_pairs, 12);
    page = r_u16(face + 26);
    clut = r_u16(face + 24);
    normal = r_u32(face + 20) << 3;
    normal += r_u32(mesh + 8);
    color = r_u32(face + 36);
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    xport_gte_write_data(6, color);
    xport_gte_execute(0x108041B);
    color = xport_gte_read_data(22);
    for (pair = 0; pair < 16; ++pair)
    {
        if (pair < 9)
        {
            for (index = 0; index < 3; ++index)
            {
                words[index] = scratch->depth[triangles[pair][index]];
            }
            sum = words[0] + words[1] + words[2] + words[2];
            if (!sum)
                continue;
            depth = sum >> 2;
        }
        for (index = 0; index < 3; ++index)
        {
            point[index] = scratch->screen[triangles[pair][index]];
        }
        for (index = 0; index < 3; ++index)
        {
            uv[index] = scratch->uv[triangles[pair][index]].uv;
        }
        if (pair >= 9)
        {
            for (index = 0; index < 3; ++index)
            {
                words[index] = scratch->depth[triangles[pair][index]];
            }
            sum = words[0] + words[1] + words[2] + words[2];
            depth = sum >> 2;
        }
        poly = psx_addr(r_u32(0x80040690), sizeof(*poly));
        semi = mesh_draw_state.texture_semi_trans;
        poly->rgbc.rgbc = color;
        poly->rgbc.code = (uint8)(semi + 0x24);
        setlen(poly, 7);
        for (index = 0; index < 3; ++index)
        {
            poly->p[index].xy.xy = point[index];
        }
        for (index = 0; index < 3; ++index)
        {
            poly->p[index].uv.uv = uv[index];
        }
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        depth <<= mesh_draw_state.depth_shift & 31;
        slot = mesh_ordering_slot(depth);
        AddPrim(psx_addr(slot, 4), poly);
        w_u32(0x80040690, r_u32(0x80040690) + 32);
    }
}

void render_subdivide_quad_medium(uint32 mesh, uint32 face)
{
    static const uint32 original_slots[4] = {0, 2, 6, 8};
    static const uint32 midpoint_pairs[5][3] = {{0, 2, 1}, {0, 6, 3}, {2, 8, 5}, {6, 8, 7}, {1, 7, 4}};
    static const uint32 quads[4][4] = {{0, 1, 3, 4}, {1, 2, 4, 5}, {3, 4, 6, 7}, {4, 5, 7, 8}};
    const MESH_SUBDIVISION *scratch = &geometry_workspace.scratch.subdivision;
    uint32 words[4];
    uint32 index, pair;
    uint32 normal;
    uint32 color;
    uint16 page;
    uint16 clut;
    uint32 point[4];
    uint16 uv[4];
    uint32 sum;
    uint32 depth;
    POLY_FT4 *poly;
    uint32 semi;
    uint32 slot;
    FUNCTION_MARKER(0x8001B614, "SLUS_005.43");
    project_subdivision(mesh, face, 4, original_slots, midpoint_pairs, 5);
    page = r_u16(face + 26);
    clut = r_u16(face + 24);
    normal = r_u32(face + 20) << 3;
    normal += r_u32(mesh + 8);
    color = r_u32(face + 36);
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    xport_gte_write_data(6, color);
    xport_gte_execute(0x108041B);
    color = xport_gte_read_data(22);
    for (pair = 0; pair < 4; ++pair)
    {
        for (index = 0; index < 4; ++index)
        {
            words[index] = scratch->depth[quads[pair][index]];
        }
        sum = words[0] + words[1] + words[2] + words[3];
        if (!sum)
            continue;
        depth = sum >> 2;
        for (index = 0; index < 4; ++index)
        {
            point[index] = scratch->screen[quads[pair][index]];
        }
        for (index = 0; index < 4; ++index)
        {
            uv[index] = scratch->uv[quads[pair][index]].uv;
        }
        poly = psx_addr(r_u32(0x80040690), sizeof(*poly));
        semi = mesh_draw_state.texture_semi_trans;
        poly->rgbc.rgbc = color;
        poly->rgbc.code = (uint8)(semi + 0x2C);
        setlen(poly, 9);
        for (index = 0; index < 4; ++index)
        {
            poly->p[index].xy.xy = point[index];
        }
        for (index = 0; index < 4; ++index)
        {
            poly->p[index].uv.uv = uv[index];
        }
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        depth <<= mesh_draw_state.depth_shift & 31;
        slot = mesh_ordering_slot(depth);
        AddPrim(psx_addr(slot, 4), poly);
        w_u32(0x80040690, r_u32(0x80040690) + 40);
    }
}

static void render_emit_mesh_overlay(uint32 mesh, const MESH_PROJECTION *projected)
{
    uint32 face;
    sint32 counts[2];
    const sint32 *screen;
    uint32 normals;
    uint32 pass;
    sint32 remaining;
    uint32 corners;
    uint32 vertex;
    uint32 indices[4];
    uint32 point[4];
    sint32 z[4];
    sint32 sum;
    uint32 normal;
    uint32 color;
    void *packet;
    uint32 slot;
    FUNCTION_MARKER(0x8001E12C, "SLUS_005.43");
    face = r_u32(mesh + 32);
    counts[0] = r_s32(mesh + 24);
    counts[1] = r_s32(mesh + 28);
    screen = geometry_workspace.mesh_screen;
    normals = r_u32(mesh + 8);
    (void)r_u32(mesh);
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        for (remaining = counts[pass]; remaining > 0; --remaining, face += 60)
        {
            if (!mesh_face_indices(face, corners, projected->count, indices))
                continue;
            for (vertex = 0; vertex < corners; ++vertex)
            {
                z[vertex] = (sint16)projected->depth[indices[vertex]];
            }
            sum = z[0] + z[1] + z[2];
            if (pass)
                sum += z[3];
            if (!pass && !sum)
                continue;
            for (vertex = 0; vertex < corners; ++vertex)
            {
                point[vertex] = (uint32)screen[indices[vertex]];
            }
            if (NormalClip((sint32)point[0], (sint32)point[1], (sint32)point[2]) < 0)
                continue;
            color = r_u32(face + 36);
            if (!(color >> 24))
            {
                normal = (r_u32(face + 20) << 3) + normals;
                color = r_u32(face + 36);
                xport_gte_write_data(0, r_u32(normal));
                xport_gte_write_data(1, r_u32(normal + 4));
                xport_gte_write_data(6, color);
                xport_gte_execute(0x108041B);
                color = xport_gte_read_data(22);
            }
            packet = write_textured_face(face, corners, point, color);
            slot = r_u32(0x800421AC);
            AddPrim(psx_addr(slot, 4), packet);
            w_u32(0x80040690, r_u32(0x80040690) + (pass ? 40 : 32));
        }
    }
}

static void render_emit_mesh_depth(uint32 mesh, const MESH_PROJECTION *projected)
{
    uint32 face;
    sint32 counts[2];
    const sint32 *screen;
    uint32 normals;
    uint32 pass;
    sint32 remaining;
    uint32 corners;
    uint32 vertex;
    uint32 indices[4];
    uint32 point[4];
    sint32 z[4];
    sint32 sum;
    uint32 normal;
    uint32 color;
    void *packet;
    uint32 shift;
    uint32 depth;
    uint32 slot;
    FUNCTION_MARKER(0x8001E564, "SLUS_005.43");
    face = r_u32(mesh + 32);
    counts[0] = r_s32(mesh + 24);
    counts[1] = r_s32(mesh + 28);
    screen = geometry_workspace.mesh_screen;
    normals = r_u32(mesh + 8);
    (void)r_u32(mesh);
    for (pass = 0; pass < 2; ++pass)
    {
        corners = pass ? 4 : 3;
        for (remaining = counts[pass]; remaining > 0; --remaining, face += 60)
        {
            if (!mesh_face_indices(face, corners, projected->count, indices))
                continue;
            for (vertex = 0; vertex < corners; ++vertex)
            {
                z[vertex] = (sint16)projected->depth[indices[vertex]];
            }
            sum = z[0] + z[1] + z[2];
            if (pass)
                sum += z[3];
            if (pass ? sum <= 0 : !sum)
                continue;
            for (vertex = 0; vertex < corners; ++vertex)
            {
                point[vertex] = (uint32)screen[indices[vertex]];
            }
            if (NormalClip((sint32)point[0], (sint32)point[1], (sint32)point[2]) < 0)
                continue;
            normal = (r_u32(face + 20) << 3) + normals;
            color = r_u32(face + 36);
            xport_gte_write_data(0, r_u32(normal));
            xport_gte_write_data(1, r_u32(normal + 4));
            xport_gte_write_data(6, color);
            xport_gte_execute(0x108041B);
            color = xport_gte_read_data(22);
            packet = write_textured_face(face, corners, point, color);
            for (vertex = 0; vertex < corners; ++vertex)
            {
                z[vertex] = (sint16)projected->depth[indices[vertex]];
            }
            sum = pass ? z[0] : z[0] * 2;
            sum += z[1] + z[2];
            if (pass)
                sum += z[3];
            shift = mesh_draw_state.depth_shift;
            depth = ((uint32)sum >> 2) << (shift & 31);
            slot = mesh_ordering_slot(depth);
            AddPrim(psx_addr(slot, 4), packet);
            w_u32(0x80040690, r_u32(0x80040690) + (pass ? 40 : 32));
        }
    }
}

void render_subdivide_quad_large(uint32 mesh, uint32 face)
{
    static const uint32 original_slots[4] = {0, 4, 20, 24};
    static const uint32 midpoint_pairs[21][3] = {
        {0, 4, 2}, {0, 20, 10}, {4, 24, 14}, {20, 24, 22}, {2, 22, 12},
        {0, 2, 1}, {0, 10, 5}, {2, 12, 7}, {10, 12, 11}, {1, 11, 6},
        {2, 4, 3}, {4, 14, 9}, {12, 14, 13}, {3, 13, 8},
        {10, 20, 15}, {12, 22, 17}, {20, 22, 21}, {11, 21, 16},
        {14, 24, 19}, {22, 24, 23}, {13, 23, 18}};
    static const uint32 quads[16][4] = {
        {0, 1, 5, 6}, {1, 2, 6, 7}, {2, 3, 7, 8}, {3, 4, 8, 9},
        {5, 6, 10, 11}, {6, 7, 11, 12}, {7, 8, 12, 13}, {8, 9, 13, 14},
        {10, 11, 15, 16}, {11, 12, 16, 17}, {12, 13, 17, 18}, {13, 14, 18, 19},
        {15, 16, 20, 21}, {16, 17, 21, 22}, {17, 18, 22, 23}, {18, 19, 23, 24}};
    const MESH_SUBDIVISION *scratch = &geometry_workspace.scratch.subdivision;
    uint32 words[4];
    uint32 index, pair;
    uint32 normal;
    uint32 color;
    uint16 page;
    uint16 clut;
    uint32 point[4];
    uint16 uv[4];
    uint32 sum;
    uint32 depth;
    POLY_FT4 *poly;
    uint32 semi;
    uint32 slot;
    FUNCTION_MARKER(0x8001BF44, "SLUS_005.43");
    project_subdivision(mesh, face, 4, original_slots, midpoint_pairs, 21);
    page = r_u16(face + 26);
    clut = r_u16(face + 24);
    normal = r_u32(face + 20) << 3;
    normal += r_u32(mesh + 8);
    color = r_u32(face + 36);
    xport_gte_write_data(0, r_u32(normal));
    xport_gte_write_data(1, r_u32(normal + 4));
    xport_gte_write_data(6, color);
    xport_gte_execute(0x108041B);
    color = xport_gte_read_data(22);
    for (pair = 0; pair < 16; ++pair)
    {
        for (index = 0; index < 4; ++index)
        {
            words[index] = scratch->depth[quads[pair][index]];
        }
        sum = words[0] + words[1] + words[2] + words[3];
        if (!sum)
            continue;
        depth = sum >> 2;
        for (index = 0; index < 4; ++index)
        {
            point[index] = scratch->screen[quads[pair][index]];
        }
        for (index = 0; index < 4; ++index)
        {
            uv[index] = scratch->uv[quads[pair][index]].uv;
        }
        poly = psx_addr(r_u32(0x80040690), sizeof(*poly));
        semi = mesh_draw_state.texture_semi_trans;
        poly->rgbc.rgbc = color;
        poly->rgbc.code = (uint8)(semi + 0x2C);
        setlen(poly, 9);
        for (index = 0; index < 4; ++index)
        {
            poly->p[index].xy.xy = point[index];
        }
        for (index = 0; index < 4; ++index)
        {
            poly->p[index].uv.uv = uv[index];
        }
        poly->p[0].attr = clut;
        poly->p[1].attr = page;
        depth <<= mesh_draw_state.depth_shift & 31;
        slot = mesh_ordering_slot(depth);
        AddPrim(psx_addr(slot, 4), poly);
        w_u32(0x80040690, r_u32(0x80040690) + 40);
    }
}
