#include "game_functions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

MODEL_TABLE model_table;
uint32 model_target_phase;
GAME_MODEL_TEXTURES game_model_textures;
GAME_MODEL_LOAD_STATE game_model_load;

static uint32 mesh_extract_fragment(sint32 selected_count, uint32 selected_faces, uint32 source_mesh, uint32 *boundary_cursor)
{
    VECTOR first = {0};
    VECTOR second = {0};
    sint32 *components[6] = {&first.vx, &first.vy, &first.vz, &second.vx, &second.vy, &second.vz};
    uint32 sums[3] = {0, 0, 0};
    uint32 center[3];
    uint16 coordinates[3];
    uint32 boundaries;
    uint32 record;
    uint32 extra_faces;
    uint32 triangles;
    uint32 quads;
    uint32 unique_count;
    uint32 mesh;
    uint32 allocation;
    uint32 face;
    uint32 input_face;
    uint32 face_cursor;
    uint32 temporary;
    uint32 vertex;
    uint32 destination;
    uint32 value;
    uint32 color;
    uint32 last_uv;
    uint32 pass;
    uint32 field;
    uint32 corner;
    uint32 axis;
    uint32 side;
    uint32 a;
    uint32 b;
    uint32 vertices;
    uint32 next;
    sint32 boundary_count;
    sint32 index;
    sint32 scan;
    sint32 found;
    sint32 edge;
    sint32 divisor;
    sint32 remainder;
    sint32 left;
    sint32 right;
    FUNCTION_MARKER(0x80016E6C, "SLUS_005.43");
    boundary_count = (sint32)vector_pack_xy(*boundary_cursor);
    boundaries = *boundary_cursor + 4;
    *boundary_cursor = boundaries;
    extra_faces = 0;
    for (index = 0; index < boundary_count; ++index)
    {
        record = *boundary_cursor;
        value = r_u32(record);
        *boundary_cursor = record + 76;
        extra_faces += value;
    }
    triangles = 0;
    quads = 0;
    unique_count = 0;
    mesh = heap_alloc_back(52);
    w_u32(mesh + 12, 0);
    value = (uint32)selected_count + extra_faces;
    w_u32(mesh + 20, value);
    allocation = heap_alloc_back(value * 60);
    w_u32(mesh + 16, allocation);
    allocation = heap_alloc_back(value << 3);
    w_u32(mesh + 8, allocation);
    face_cursor = r_u32(mesh + 16);
    w_u32(mesh + 32, face_cursor);
    face_cursor += extra_faces * 60;
    for (pass = 0; pass < 2; ++pass)
    {
        if (pass)
        {
            w_u32(mesh + 36, face_cursor);
            w_u32(mesh + 24, triangles + extra_faces);
        }
        for (index = 0; index < selected_count; ++index)
        {
            value = r_u32(selected_faces + (uint32)index * 4);
            input_face = r_u32(source_mesh + 16) + value * 60;
            value = r_u32(input_face);
            if (value != (pass ? 4u : 3u))
                continue;
            w_u32(face_cursor, value);
            for (field = 4; field <= 20; field += 4)
            {
                w_u32(face_cursor + field, r_u32(input_face + field));
            }
            for (field = 24; field <= 34; field += 2)
            {
                w_u16(face_cursor + field, r_u16(input_face + field));
            }
            color = r_u32(input_face + 36);
            w_u16(face_cursor + 40, 0);
            w_u16(face_cursor + 42, 0);
            w_u16(face_cursor + 44, 0);
            w_u16(face_cursor + 46, 0);
            w_u32(face_cursor + 36, color);
            w_u16(face_cursor + 48, r_u16(input_face + 48));
            w_u16(face_cursor + 50, r_u16(input_face + 50));
            w_u16(face_cursor + 52, r_u16(input_face + 52));
            w_u32(face_cursor + 56, r_u32(input_face + 56));
            face_cursor += 60;
            if (pass)
                ++quads;
            else
                ++triangles;
        }
    }
    w_u32(mesh + 28, quads);
    if (quads + triangles != (uint32)selected_count)
    {
#ifndef NDEBUG
        printf("warning!! - inconsistent face count!\n");
#endif
    }
    for (index = 0; index < selected_count; ++index)
    {
        face = r_u32(mesh + 16) + ((uint32)index + extra_faces) * 60;
        for (axis = 0; axis < 3; ++axis)
        {
            vertex = r_u32(face + 20) << 3;
            vertex += r_u32(source_mesh + 8);
            destination = r_u32(mesh + 8) + (uint32)index * 8;
            value = r_u16(vertex + axis * 2);
            w_u16(destination + axis * 2, value);
        }
        w_u32(face + 20, (uint32)index);
    }
    temporary = heap_alloc_back(r_u32(source_mesh + 4) << 3);
    destination = temporary;
    for (index = 0; index < selected_count; ++index)
    {
        face = r_u32(mesh + 16) + ((uint32)index + extra_faces) * 60;
        for (corner = 1; corner <= 4; ++corner)
        {
            if (corner == 4 && r_u32(face) != 4)
                break;
            for (axis = 0; axis < 3; ++axis)
            {
                vertex = r_u32(face + corner * 4) << 3;
                vertex += r_u32(source_mesh);
                coordinates[axis] = r_u16(vertex + axis * 2);
            }
            found = -1;
            for (scan = 0; scan < (sint32)unique_count; ++scan)
            {
                vertex = temporary + (uint32)scan * 8;
                if (r_s16(vertex) == (sint16)coordinates[0] && r_s16(vertex + 2) == (sint16)coordinates[1] && r_s16(vertex + 4) == (sint16)coordinates[2])
                    found = scan;
            }
            if (found < 0)
            {
                w_u32(face + corner * 4, unique_count);
                w_u16(destination, coordinates[0]);
                w_u16(destination + 2, coordinates[1]);
                ++unique_count;
                w_u16(destination + 4, coordinates[2]);
                destination += 8;
            }
            else
                w_u32(face + corner * 4, (uint32)found);
        }
    }
    value = unique_count + (uint32)boundary_count;
    w_u32(mesh + 4, value);
    allocation = heap_alloc_back(value << 3);
    w_u32(mesh, allocation);
    for (index = 0; index < (sint32)unique_count; ++index)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            destination = r_u32(mesh) + (uint32)index * 8;
            value = r_u16(temporary + (uint32)index * 8 + axis * 2);
            w_u16(destination + axis * 2, value);
        }
    }
    heap_free(temporary);
    divisor = 0;
    for (index = 0; index < (sint32)unique_count; ++index)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            vertex = r_u32(mesh) + (uint32)index * 8;
            sums[axis] += (uint32)r_s16(vertex + axis * 2);
        }
        ++divisor;
    }
    for (axis = 0; axis < 3; ++axis)
    {
        if (!divisor)
        {
            trap(7);
            center[axis] = (sint32)sums[axis] < 0 ? 1u : 0xFFFFFFFF;
        }
        else
            center[axis] = (uint32)((sint64)(sint32)sums[axis] / divisor);
    }
    w_u16(mesh + 40, center[0]);
    w_u16(mesh + 42, center[1]);
    w_u16(mesh + 44, center[2]);
    for (index = 0; index < (sint32)unique_count; ++index)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            vertex = r_u32(mesh) + (uint32)index * 8 + axis * 2;
            w_u16(vertex, r_u16(vertex) - center[axis]);
        }
    }
    face_cursor = r_u32(mesh + 16);
    record = boundaries;
    for (index = 0; index < boundary_count; ++index, record += 76)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            destination = r_u32(mesh) + ((uint32)index + unique_count) * 8;
            value = r_u16(record + 68 + axis * 2);
            w_u16(destination + axis * 2, value);
        }
        edge = 0;
        if (r_s32(record) <= 0)
            continue;
        do
        {
            divisor = r_s32(record);
            next = (uint32)edge + 1;
            if (!divisor)
            {
                trap(7);
                remainder = (sint32)next;
            }
            else if (divisor == -1 && next == 0x80000000)
            {
                trap(0x5D);
                remainder = 0;
            }
            else
                remainder = (sint32)((sint64)(sint32)next % divisor);
            face = face_cursor;
            w_u32(face, 3);
            value = (uint32)r_s16(record + 4 + (uint32)edge * 2);
            w_u32(face + 4, value);
            value = (uint32)r_s16(record + 4 + (uint32)remainder * 2);
            w_u32(face + 12, (uint32)index + unique_count);
            w_u32(face + 16, 0xFFFFFFFF);
            w_u32(face + 20, (uint32)edge + (uint32)selected_count);
            w_u32(face + 8, value);
            for (field = 24; field <= 32; field += 2)
            {
                input_face = r_u32(mesh + 16) + extra_faces * 60;
                value = r_u16(input_face + field);
                w_u16(face + field, value);
            }
            input_face = r_u32(mesh + 16) + extra_faces * 60;
            last_uv = r_u16(input_face + 34);
            w_u32(face + 36, 0x2050);
            w_u16(face + 40, 0);
            w_u16(face + 42, 0);
            w_u16(face + 44, 0);
            w_u16(face + 46, 0);
            w_u16(face + 48, 0);
            w_u16(face + 34, last_uv);
            w_u16(face + 50, 0);
            a = r_u32(face + 4);
            w_u16(face + 52, 0);
            w_u32(face + 56, 0);
            for (side = 0; side < 2; ++side)
            {
                for (axis = 0; axis < 3; ++axis)
                {
                    if (side || axis)
                        a = r_u32(face + 4);
                    vertices = r_u32(mesh);
                    b = r_u32(face + (side ? 12 : 8));
                    left = r_s16(vertices + (a << 3) + axis * 2);
                    right = r_s16(vertices + (b << 3) + axis * 2);
                    *components[side * 3 + axis] = left - right;
                }
            }
            vector_normalize(&first, &first);
            vector_normalize(&second, &second);
            OuterProduct12(&first, &second, &first);
            vector_normalize(&first, &first);
            face_cursor += 60;
            edge = (sint32)next;
            value = r_u32(face + 20) << 3;
            value += r_u32(mesh + 8);
            w_u16(value, 0 - (uint32)first.vx);
            value = r_u32(face + 20) << 3;
            value += r_u32(mesh + 8);
            w_u16(value + 2, 0 - (uint32)first.vy);
            value = r_u32(face + 20) << 3;
            value += r_u32(mesh + 8);
            w_u16(value + 4, 0 - (uint32)first.vz);
        } while (edge < r_s32(record));
    }
    w_u32(mesh + 48, extra_faces);
    return mesh;
}

static void mesh_build_bounds(uint32 mesh, MODEL_FRAGMENT_BOUNDS *bounds)
{
    sint32 minimum[3] = {999999, 999999, 999999};
    sint32 maximum[3] = {-999999, -999999, -999999};
    sint32 coordinate[3];
    sint32 radius;
    sint32 magnitude;
    sint32 index;
    uint32 vertex;
    uint32 axis;
    uint32 field;
    uint32 count;
    uint32 value;
    FUNCTION_MARKER(0x80017D10, "SLUS_005.43");
    radius = 0;
    if (r_s32(mesh + 4) > 0)
    {
        vertex = r_u32(mesh);
        index = 0;
        do
        {
            for (axis = 0; axis < 3; ++axis)
            {
                coordinate[axis] = r_s16(vertex + axis * 2);
                if (maximum[axis] < coordinate[axis])
                    maximum[axis] = coordinate[axis];
            }
            for (axis = 0; axis < 3; ++axis)
            {
                if (coordinate[axis] < minimum[axis])
                    minimum[axis] = coordinate[axis];
            }
            for (field = 0; field < 6; ++field)
            {
                magnitude = field < 3 ? maximum[field] : minimum[field - 3];
                if (magnitude < 0)
                    magnitude = (sint32)(0 - (uint32)magnitude);
                if (radius < magnitude)
                    radius = magnitude;
            }
            count = r_u32(mesh + 4);
            ++index;
            vertex += 8;
        } while (index < (sint32)count);
    }
    bounds->header_reservation = heap_alloc_back(20);
    if (!bounds->header_reservation)
        abort();
    bounds->box_reservation = heap_alloc_back(28);
    if (!bounds->box_reservation)
        abort();
    bounds->face_count = r_u32(mesh + 20);
    bounds->radius = (uint32)radius;
    for (axis = 0; axis < 3; ++axis)
    {
        value = (uint32)maximum[axis] + (uint32)minimum[axis];
        bounds->center[axis] = (sint16)((sint32)value >> 1);
        value = (uint32)maximum[axis] - (uint32)minimum[axis];
        bounds->half_extent[axis] = (sint16)((sint32)value >> 1);
    }
}

sint32 mesh_load_fragments(uint32 chunk, MODEL_RECORD *output, uint32 source_mesh)
{
    sint32 count;
    sint32 index;
    uint32 selected;
    uint32 face_cursor;
    uint32 boundary_cursor;
    uint32 mesh;
    FUNCTION_MARKER(0x80017F78, "SLUS_005.43");
    if (chunk & 3)
        diagnostic_report(666, 0x80011A74, (intptr)0x80011A90);
    count = (sint32)vector_pack_xy(chunk);
    if (count > MODEL_FRAGMENT_CAPACITY)
        abort();
    output->fragment_count = (uint32)count;
    face_cursor = chunk + 4;
    boundary_cursor = face_cursor;
    for (index = 0; index < count; ++index)
    {
        selected = vector_pack_xy(boundary_cursor);
        boundary_cursor += 4 + (selected << 2);
    }
    for (index = 0; index < count; ++index)
    {
        selected = vector_pack_xy(face_cursor);
        face_cursor += 4;
        mesh = mesh_extract_fragment((sint32)selected, face_cursor, source_mesh, &boundary_cursor);
        face_cursor += selected << 2;
        output->fragment_mesh[index] = mesh;
        mesh_build_bounds(mesh, &output->fragment_bounds[index]);
    }
    return count > 0 ? 0 : count;
}

void game_measure_model_axis_bounds(MODEL_RECORD *model)
{
    uint32 mesh, vertex, index;
    sint32 count, x, y, z, extent_x, extent_y, extent_z;
    FUNCTION_MARKER(0x8007D1EC, "GAME.OVL");
    extent_x = 0;
    extent_y = 0;
    extent_z = 0;
    mesh = model->mesh;
    count = r_s32(mesh + 4u);
    vertex = r_u32(mesh);
    for (index = 0u; (sint32)index < count; ++index)
    {
        x = r_s16(vertex);
        y = r_s16(vertex + 2u);
        z = r_s16(vertex + 4u);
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
        vertex += 8u;
    }
    model->extent_x = (sint16)extent_x;
    model->extent_y = (sint16)extent_y;
    model->extent_z = (sint16)extent_z;
}

void game_initialize_model_bounds(MODEL_RECORD *model)
{
    uint32 mesh, radius, depth, width, squared, root, product;
    FUNCTION_MARKER(0x80082C44, "GAME.OVL");
    mesh = model->mesh;
    radius = (uint32)game_measure_mesh_radius(mesh);
    depth = (uint32)video_view.projection;
    squared = depth * depth;
    width = video_view.width;
    model->radius = radius;
    root = SquareRoot0((sint32)((width << 7) + squared));
    radius = model->radius;
    product = radius * (root << 1);
    model->projected_radius = (sint16)((sint32)product / 512);
    game_measure_model_axis_bounds(model);
}

uint32 game_relocate_tmd_meshes(uint32 data)
{
    uint32 count, base, mesh, index, vertices, normals, primitives, first;
    FUNCTION_MARKER(0x8007D0E0, "GAME.OVL");
    count = r_u16(data + 8u);
    base = data + 12u;
    mesh = base;
    first = 0u;
    for (index = 0u; index < count; ++index)
    {
        vertices = r_u32(mesh);
        primitives = r_u32(mesh + 0x10u);
        w_u32(mesh, vertices + base);
        normals = r_u32(mesh + 8u);
        w_u32(mesh + 0x10u, primitives + base);
        w_u32(mesh + 8u, normals + base);
        if (index == 0u)
            first = mesh;
        mesh += 28u;
    }
    return first;
}

void game_set_mesh_flat_colors(uint32 mesh, uint32 red, uint32 green, uint32 blue)
{
    uint32 primitive, index, code, length;
    sint32 count;
    FUNCTION_MARKER(0x8007CFD0, "GAME.OVL");
    count = r_s32(mesh + 0x14u);
    primitive = r_u32(mesh + 0x10u);
    for (index = 0u; (sint32)index < count; ++index)
    {
        code = r_u8(primitive + 3u) & 0xFCu;
        if (code == 32u || code == 40u || code == 48u || code == 56u)
        {
            w_u8(primitive + 4u, (uint8)red);
            w_u8(primitive + 5u, (uint8)green);
            w_u8(primitive + 6u, (uint8)blue);
        }
        length = r_u8(primitive + 1u);
        primitive += (length << 2) + 4u;
    }
}

uint32 game_load_tmd_model(const char *name)
{
    MODEL_RECORD *slot;
    uint32 index, size, data, mesh;
    FUNCTION_MARKER(0x80082B70, "GAME.OVL");
    index = game_model_load.count;
    size = disc_file_size(name);
    data = heap_alloc_front(size);
    resource_load_into(name, data);
    if (index >= MODEL_CAPACITY)
    {
        diagnostic_report(345u, 0x80074620u, 0x80074630u);
        abort();
    }
    mesh = game_relocate_tmd_meshes(data);
    slot = &model_table.records[index];
    slot->mesh = mesh;
    game_set_mesh_flat_colors(mesh, 255u, 255u, 255u);
    game_initialize_model_bounds(slot);
    game_model_load.count = (uint32)(game_model_load.count + 1u);
    return index;
}

uint32 game_load_resource_bundle(const char *name)
{
    uint32 size, data, first, end;
    FUNCTION_MARKER(0x80082AEC, "GAME.OVL");
    size = disc_file_size(name);
    data = heap_alloc_front(size);
    resource_load_into(name, data);
    first = game_model_load.count;
    end = game_import_resource_bundle(data, first);
    game_model_load.count = (uint32)(end);
    heap_free(data);
    end = game_model_load.count;
    game_model_load.last_bundle_count = (uint32)(end - first);
    return first;
}

uint32 game_copy_tmd_meshes(uint32 source, uint32 destination, sint32 size)
{
    uint32 input, output, base, count, index, vertices, normals, primitives, first;
    sint32 words;
    FUNCTION_MARKER(0x8007D150, "GAME.OVL");
    input = source;
    output = destination;
    words = size >> 2;
    for (index = 0u; (sint32)index < words; ++index)
    {
        vertices = r_u32(input);
        input += 4u;
        w_u32(output, vertices);
        output += 4u;
    }
    count = r_u16(destination + 8u);
    base = destination + 12u;
    output = base;
    first = 0u;
    for (index = 0u; index < count; ++index)
    {
        vertices = r_u32(output);
        primitives = r_u32(output + 0x10u);
        w_u32(output, vertices + base);
        normals = r_u32(output + 8u);
        w_u32(output + 0x10u, primitives + base);
        w_u32(output + 8u, normals + base);
        if (index == 0u)
            first = output;
        output += 28u;
    }
    return first;
}

static void model_decode_collision(MODEL_COLLISION *geometry, uint32 source, uint32 size)
{
    uint32 face_count, root_offset, root, cursor, axis, index, edge, group_index, leaf_index;
    FUNCTION_MARKER(0x80098124, "GAME.OVL");
    if (size < 20 || r_u32(source) != 20)
        abort();
    face_count = r_u32(source + 4);
    root_offset = r_u32(source + 8);
    if (face_count > COLLISION_FACE_LIMIT || root_offset != 20 + face_count * 60 ||
        root_offset > size || size - root_offset < 28)
        abort();
    geometry->radius = r_u32(source + 16);
    for (index = 0; index < face_count; ++index)
    {
        COLLISION_FACE *face = &geometry->faces[index];
        uint32 record = source + 20 + index * 60;
        face->kind = r_u32(record);
        for (axis = 0; axis < 3; ++axis)
        {
            face->normal[axis] = r_s16(record + 4 + axis * 2);
            face->anchor[0][axis] = r_s16(record + 12 + axis * 2);
            face->anchor[1][axis] = r_s16(record + 20 + axis * 2);
            for (edge = 0; edge < 4; ++edge)
            {
                face->edge_normal[edge][axis] = r_s16(record + 28 + edge * 8 + axis * 2);
            }
        }
    }

    root = source + root_offset;
    geometry->group_count = r_u32(root + 24);
    if (!geometry->group_count || geometry->group_count > COLLISION_GROUP_LIMIT)
        abort();
    cursor = root_offset + 28 * (1 + geometry->group_count);
    if (cursor > size)
        abort();
    for (axis = 0; axis < 3; ++axis)
    {
        geometry->box.center[axis] = r_s16(root + axis * 2);
        geometry->box.extent[axis] = r_s16(root + 8 + axis * 2);
    }
    for (group_index = 0; group_index < geometry->group_count; ++group_index)
    {
        COLLISION_GROUP *group = &geometry->groups[group_index];
        uint32 header = root + 28 * (1 + group_index);
        group->leaf_count = r_u32(header + 24);
        if (!group->leaf_count || group->leaf_count > COLLISION_LEAF_LIMIT ||
            r_u32(header + 16) != cursor - root_offset)
            abort();
        for (axis = 0; axis < 3; ++axis)
        {
            group->box.center[axis] = r_s16(header + axis * 2);
            group->box.extent[axis] = r_s16(header + 8 + axis * 2);
        }
        for (leaf_index = 0; leaf_index < group->leaf_count; ++leaf_index)
        {
            COLLISION_LEAF *leaf = &group->leaves[leaf_index];
            uint32 record = source + cursor;
            uint32 stride;
            if (size - cursor < 28)
                abort();
            stride = r_u32(record + 16);
            leaf->face_count = r_u32(record + 20);
            if (leaf->face_count > COLLISION_LEAF_FACE_LIMIT || r_u32(record + 24) != 0 ||
                stride != 28 + ((leaf->face_count * 2 + 3) & ~3u) || stride > size - cursor)
                abort();
            for (axis = 0; axis < 3; ++axis)
            {
                leaf->box.center[axis] = r_s16(record + axis * 2);
                leaf->box.extent[axis] = r_s16(record + 8 + axis * 2);
            }
            for (index = 0; index < leaf->face_count; ++index)
            {
                uint16 face_index = r_u16(record + 28 + index * 2);
                if (face_index >= face_count)
                    abort();
                leaf->face_indices[index] = face_index;
            }
            cursor += stride;
        }
    }
    if (cursor != size)
        abort();
}

uint32 game_relocate_tmd_texture(uint32 model, const TEX_INFO *info, uint32 texture_index)
{
    uint32 primitive;
    uint32 format;
    uint32 u;
    uint32 v;
    uint32 clut;
    uint32 page;
    uint32 opcode;
    uint32 index;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 fourth;
    sint32 count;
    sint32 tag;
    FUNCTION_MARKER(0x8007D39C, "GAME.OVL");
    primitive = r_u32(model + 16);
    format = info->mode & 3;
    u = ((uint32)(uint16)info->pixel.x & 63) << ((2 - format) & 31);
    v = (uint16)info->pixel.y & 255;
    clut = ((uint32)(sint32)info->clut.y << 6) + (uint32)((sint32)info->clut.x >> 4);
    page = (uint32)((sint32)info->pixel.x >> 6);
    page += (uint32)((sint32)info->pixel.y >> 8) << 4;
    page += format << 7;
    page += video_texture_blend << 5;
    count = r_s32(model + 20);
    tag = (sint16)(texture_index | 0x8000);
    for (index = 0; (sint32)index < count; ++index)
    {
        opcode = r_u8(primitive + 3) & 0xFC;
        if ((opcode == 0x24 || opcode == 0x34 || opcode == 0x2C || opcode == 0x3C) && r_s16(primitive + 10) == tag)
        {
            first = r_u8(primitive + 4);
            second = r_u8(primitive + 8);
            w_u16(primitive + 6, clut);
            w_u16(primitive + 10, page);
            w_u8(primitive + 4, first + u);
            third = r_u8(primitive + 12);
            w_u8(primitive + 8, second + u);
            if (opcode == 0x2C || opcode == 0x3C)
            {
                fourth = r_u8(primitive + 16);
                w_u8(primitive + 12, third + u);
                first = r_u8(primitive + 5);
                w_u8(primitive + 16, fourth + u);
                second = r_u8(primitive + 9);
                w_u8(primitive + 5, first + v);
                third = r_u8(primitive + 13);
                w_u8(primitive + 9, second + v);
                fourth = r_u8(primitive + 17);
                w_u8(primitive + 13, third + v);
                w_u8(primitive + 17, fourth + v);
            }
            else
            {
                first = r_u8(primitive + 5);
                w_u8(primitive + 12, third + u);
                second = r_u8(primitive + 9);
                w_u8(primitive + 5, first + v);
                third = r_u8(primitive + 13);
                w_u8(primitive + 9, second + v);
                w_u8(primitive + 13, third + v);
            }
        }
        primitive += ((uint32)r_u8(primitive + 1) << 2) + 4;
    }
    return 0;
}

uint32 game_import_resource_bundle(uint32 data, uint32 first)
{
    MODEL_RECORD *slot;
    MODEL_COLLISION *collision = NULL;
    TEX_INFO info;
    uint32 end, cursor, chunk, kind, models, texture, fragment_seen;
    uint32 next, allocation, mesh, index, value, count, input;
    uint32 name, converted, flag, total;
    GAME_MODEL_TEXTURE_SLOT *cache_a, *cache_b;
    sint32 key_a, key_b, shared, cache_state;
    FUNCTION_MARKER(0x8009125C, "GAME.OVL");
    end = 0u;
    models = 0u;
    texture = 0u;
    fragment_seen = 0u;
    value = r_u32(data);
    game_model_textures.has_keys = (uint16)(0u);
    if (value == 0x59444F42u)
        end = data + r_u32(data + 4u) + 8u;
    else
        diagnostic_report(120u, 0x800746E4u, 0x800746FCu);
    cursor = data + 8u;
    while (cursor < end)
    {
        chunk = cursor;
        next = first + models;
        kind = r_u32(chunk);
        cursor += 8u;
        if (kind == 0x53444D54u)
        {
            if (first >= MODEL_CAPACITY || models >= MODEL_CAPACITY - first)
                abort();
            texture = 0u;
            allocation = heap_alloc_back(r_u32(chunk + 4u));
            mesh = game_copy_tmd_meshes(cursor, allocation, r_s32(chunk + 4u));
            ++models;
            slot = &model_table.records[next];
            slot->mesh = mesh;
            slot->collision = collision;
            game_initialize_model_bounds(slot);
        }
        else if (kind == 0x44495247u)
        {
            if (next == 0u || next > MODEL_CAPACITY)
                abort();
            uint32 size = r_u32(chunk + 4u);
            uint32 row, column;
            MODEL_VERTEX_GRID *grid;
            // the last selected halfword ends at byte 549 of the word-aligned grid
            if ((sint32)size < 552)
                abort();
            allocation = heap_alloc_back(size);
            if (!allocation)
                abort();
            grid = &model_table.records[next - 1u].grid;
            grid->reservation = allocation;
            grid->axis = r_u32(cursor);
            grid->extent = r_u32(cursor + 4u);
            for (row = 0; row < 16; ++row)
            {
                // the file stores 17 halfwords per row, only 16 are selectable
                input = cursor + 8u + row * 34u;
                for (column = 0; column < 16; ++column)
                {
                    grid->vertex[row][column] = r_s16(input + column * 2u);
                }
            }
        }
        else if (kind == 0x534D4954u)
        {
            if ((sint16)game_model_textures.has_keys != 0)
            {
                index = game_model_textures.cursor;
                key_a = (sint16)game_model_textures.pixel_keys[index];
                key_b = (sint16)game_model_textures.clut_keys[index];
                texture_read_info(cursor + 4u, &info);
                index = game_model_textures.cursor;
                cache_b = &game_model_textures.slots[(uint32)key_b];
                cache_state = (sint16)cache_b->clut_ready;
                game_model_textures.cursor = (uint32)(index + 1u);
                if (cache_state == -1)
                {
                    texture_place_info(&info, 0u);
                    texture_upload(cursor, &info, 0u);
                    cache_b->clut_ready = (uint16)(0u);
                    cache_b->clut_x = (sint16)((uint16)info.clut.x);
                    cache_b->clut_y = (sint16)((uint16)info.clut.y);
                }
                else
                {
                    info.clut.x = cache_b->clut_x;
                    info.clut.y = cache_b->clut_y;
                }
                cache_a = &game_model_textures.slots[(uint32)key_a];
                if ((sint16)cache_a->pixel_ready == -1)
                {
                    texture_place_info(&info, 1u);
                    texture_upload(cursor, &info, 1u);
                    cache_a->pixel_ready = (uint16)(0u);
                    cache_a->pixel_x = (sint16)((uint16)info.pixel.x);
                    cache_a->pixel_y = (sint16)((uint16)info.pixel.y);
                    cache_a->mode = (uint32)(info.mode);
                }
                else
                {
                    info.pixel.x = cache_a->pixel_x;
                    info.pixel.y = cache_a->pixel_y;
                    info.mode = cache_a->mode;
                }
            }
            else
            {
                texture_read_info(cursor + 4u, &info);
                texture_place_info(&info, 2u);
                texture_upload(cursor, &info, 2u);
            }
            for (index = 0u; (sint32)index < (sint32)models; ++index)
            {
                slot = &model_table.records[first + index];
                game_relocate_tmd_texture(slot->mesh, &info, texture);
            }
            ++texture;
        }
        else if (kind == 0x4D415256u)
        {
            value = (uint32)(sint32)r_s16(cursor);
            shared = (sint16)game_model_textures.shared_count;
            game_model_textures.cursor = (uint32)(value);
            value = r_u16(cursor + 2u);
            if (shared == -1)
                game_model_textures.shared_count = (uint16)((uint16)value);
            else if (shared != (sint32)(sint16)value)
                diagnostic_report(0u, 0x80074700u, 0x800746FCu);
            count = game_model_textures.cursor;
            input = cursor + 4u;
            for (index = 0u; (sint32)index < (sint32)count; ++index)
            {
                value = r_u16(input);
                input += 2u;
                game_model_textures.pixel_keys[index] = (uint16)((uint16)value);
                value = r_u16(input);
                input += 2u;
                game_model_textures.clut_keys[index] = (uint16)((uint16)value);
            }
            game_model_textures.cursor = (uint32)(0u);
            game_model_textures.has_keys = (uint16)(1u);
        }
        else if (kind == 0x4C4C4F43u)
        {
            uint32 size = r_u32(chunk + 4u);
            if (next == 0u || next > MODEL_CAPACITY || cursor > end || size > end - cursor)
                abort();
            allocation = heap_alloc_back(size);
            if (!allocation)
                abort();
            slot = &model_table.records[next - 1u];
            collision = &slot->collision_data;
            collision->reservation = allocation;
            model_decode_collision(collision, cursor, size);
            slot->collision = collision;
        }
        else if (kind == 0x47415246u)
        {
            index = r_u32(0x8012401Cu);
            name = 0x800536C6u + index * 60u;
            game_bind_model_name(name, first);
            index = r_u32(0x8012401Cu);
            fragment_seen = 1u;
            name = 0x800536C6u + index * 60u;
            value = game_find_model_name(name);
            if (value >= MODEL_CAPACITY)
                abort();
            index = r_u32(0x8012401Cu);
            gameplay_scratch = value;
            name = 0x800536C6u + index * 60u;
            flag = strncmp((const char *)psx_addr(name, 9u), "WARPGATE", 9u) == 0;
            if (flag == 0u)
            {
                index = r_u32(0x8012401Cu);
                name = 0x800536C6u + index * 60u;
                flag = strncmp((const char *)psx_addr(name, 9u), "JUMPGATE", 9u) == 0;
            }
            if (flag == 0u)
            {
                index = gameplay_scratch;
                XASSERT(index < MODEL_CAPACITY);
                slot = &model_table.records[index];
                if (slot->imported == 0u)
                {
                    converted = mesh_import_primitives(slot->mesh);
                    index = gameplay_scratch;
                    XASSERT(index < MODEL_CAPACITY);
                    slot = &model_table.records[index];
                    heap_free(slot->mesh - 12u);
                    index = gameplay_scratch;
                    XASSERT(index < MODEL_CAPACITY);
                    slot = &model_table.records[index];
                    slot->mesh = converted;
                    slot->imported = 1;
                }
            }
            index = gameplay_scratch;
            count = r_u32(chunk + 4u);
            XASSERT(index < MODEL_CAPACITY);
            slot = &model_table.records[index];
            mesh = slot->mesh;
            mesh_load_fragments(cursor, slot, mesh);
        }
        else if (kind != 0x11u && kind != 0x5354414Du && kind != 0x59444F42u)
        {
            diagnostic_report(666u, 0x8007472Cu, 0x800746FCu);
        }
        value = r_u32(chunk + 4u);
        cursor += value;
    }
    if (fragment_seen != 0u)
    {
        for (index = 0u; (sint32)index < (sint32)models; ++index)
        {
            value = first + index;
            XASSERT(value < MODEL_CAPACITY);
            slot = &model_table.records[value];
            flag = slot->imported;
            gameplay_scratch = value;
            if (flag == 0u)
            {
                converted = mesh_import_primitives(slot->mesh);
                value = gameplay_scratch;
                XASSERT(value < MODEL_CAPACITY);
                slot = &model_table.records[value];
                heap_free(slot->mesh - 12u);
                value = gameplay_scratch;
                XASSERT(value < MODEL_CAPACITY);
                slot = &model_table.records[value];
                slot->mesh = converted;
                slot->imported = 1;
            }
        }
    }
    if (models == 0u)
        diagnostic_report(0u, 0x8007473Cu, 0x800746FCu);
    total = game_model_load.selected_count;
    game_model_load.selected_count = (uint32)(total - 1u + models);
    return first + models;
}
