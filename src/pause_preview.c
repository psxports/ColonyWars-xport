#include "game_functions.h"
#include <string.h>

PAUSE_PREVIEW pause_preview;

void game_prepare_pause_scene(void)
{
    uint32 x, y, z, radius, row, column, latitude, longitude, cosine, sine, product, circle;
    SVECTOR *vertex;
    FUNCTION_MARKER(0x8008B874, "GAME.OVL");
    pause_preview.camera.vx = 0;
    pause_preview.camera.vy = 0;
    pause_preview.camera.vz = 0;
    matrix_set_identity_native(&pause_preview.view);
    radius = 0x3624u;
    pause_preview.position.vx = -9000;
    pause_preview.position.vy = 0;
    pause_preview.position.vz = 0xA7F8;
    matrix_set_identity_native(&pause_preview.rotation);
    x = (uint32)pause_preview.view.m[2][0];
    y = (uint32)pause_preview.view.m[2][1];
    z = (uint32)pause_preview.view.m[2][2];
    light_set_direction(0u, x, y, z);
    if (video_standard != 0u)
        radius = 0x2F60u;
    latitude = 0u - 1024u;
    for (row = 0u; row < 16u; ++row) {
        longitude = 0u;
        for (column = 0u; column < 16u; ++column) {
            cosine = (uint32)rcos((sint32)latitude);
            sine = (uint32)rsin((sint32)longitude);
            product = radius * cosine;
            circle = (uint32)((sint32)product >> 12);
            product = circle * sine;
            vertex = &pause_preview.vertices[row * 16u + column];
            vertex->vx = (sint16)((sint32)product >> 12);
            sine = (uint32)rsin((sint32)latitude);
            product = radius * sine;
            vertex->vy = (sint16)((sint32)product >> 12);
            cosine = (uint32)rcos((sint32)latitude);
            sine = (uint32)rcos((sint32)longitude);
            product = radius * cosine;
            circle = (uint32)((sint32)product >> 12);
            product = circle * sine;
            vertex->vz = (sint16)((sint32)product >> 12);
            longitude += 256u;
        }
        latitude += 136u;
    }
}

void game_draw_pause_grid_background(void)
{
    VECTOR position;
    SVECTOR angles;
    MATRIX rotation, rotated = {0}, scaled = {0};
    sint32 screen[3], depths[3], flags, projection, last_depth;
    sint32 row_x, row_y, row_z, texture_depth, texture_x, texture_y;
    uint32 x, camera_x, camera_y, camera_z, y, z, magnitude_x, magnitude_y, magnitude_z;
    uint32 shift, batch, index, row, column, vertex, neighbor, packet, cursor, owner, value;
    uint16 page;
    LINE_F2 *line;
    FUNCTION_MARKER(0x8008BA28, "GAME.OVL");
    x = (uint32)pause_preview.position.vx;
    camera_x = (uint32)pause_preview.camera.vx;
    camera_y = (uint32)pause_preview.camera.vy;
    camera_z = (uint32)pause_preview.camera.vz;
    position.vx = (sint32)(x - camera_x);
    y = (uint32)pause_preview.position.vy;
    z = (uint32)pause_preview.position.vz;
    position.vy = (sint32)(y - camera_y);
    position.vz = (sint32)(z - camera_z);
    ApplyMatrixLV(&pause_preview.view, &position, &position);
    shift = 0u;
    for (;;) {
        x = (uint32)position.vx;
        y = (uint32)position.vy;
        z = (uint32)position.vz;
        magnitude_x = (sint32)x < 0 ? 0u - x : x;
        magnitude_y = (sint32)y < 0 ? 0u - y : y;
        magnitude_z = (sint32)z < 0 ? 0u - z : z;
        if ((sint32)magnitude_x < 16385 && (sint32)magnitude_y < 16385 && (sint32)magnitude_z < 16385)
            break;
        ++shift;
        position.vx >>= 1;
        position.vy >>= 1;
        position.vz >>= 1;
    }
    memcpy(camera_state.view.m, pause_preview.view.m, sizeof(camera_state.view.m));
    row_x = camera_state.view.m[0][0] * 8;
    row_y = camera_state.view.m[0][1] * 8;
    row_z = camera_state.view.m[0][2] * 8;
    camera_state.view.m[0][0] = (sint16)(row_x / 5);
    camera_state.view.m[0][1] = (sint16)(row_y / 5);
    camera_state.view.m[0][2] = (sint16)(row_z / 5);
    angles.vx = 4;
    angles.vy = 0;
    angles.vz = 4;
    RotMatrix(&angles, &rotation);
    MulMatrix0(&pause_preview.rotation, &rotation,
        &rotated);
    memcpy(pause_preview.rotation.m, rotated.m, sizeof(rotated.m));
    matrix_normalize_rotation(&pause_preview.rotation);
    matrix_shift(&rotated, &scaled, shift);
    MulMatrix0(&camera_state.view,
        &scaled, &rotated);
    rotation.t[0] = position.vx;
    rotation.t[1] = position.vy;
    rotation.t[2] = position.vz;
    SetRotMatrix(&rotated);
    SetTransMatrix(&rotation);
    for (batch = 0u; batch < 85u; ++batch) {
        gte_project3_full_depth(&pause_preview.vertices[batch * 3u], screen, depths, &flags);
        for (index = 0u; index < 3u; ++index)
        {
            pause_preview.screen[batch * 3u + index].xy = (uint32)screen[index];
        }
        for (index = 0u; index < 3u; ++index)
        {
            pause_preview.depth[batch * 3u + index] = (sint16)depths[index];
        }
        pause_preview.flags[batch] = (uint16)((uint32)flags >> 12);
    }
    last_depth = RotTransPers(&pause_preview.vertices[255], &screen[0], &projection, &flags);
    pause_preview.screen[255].xy = (uint32)screen[0];
    pause_preview.depth[255] = (sint16)((uint32)last_depth << 2);
    for (row = 0u; row < 16u; ++row) {
        for (column = 0u; column < 16u; ++column) {
            vertex = row * 16u + column;
            if (pause_preview.depth[vertex] < 101)
                continue;
            packet = r_u32(0x80040690u);
            line = psx_addr(packet, sizeof(*line));
            line->rgbc.rgbc = 0x2000u;
            value = (uint16)pause_preview.screen[vertex].x;
            line->p[0].x = (sint16)value;
            value = (uint16)pause_preview.screen[vertex].y;
            line->p[0].y = (sint16)value;
            neighbor = row * 16u + ((column + 1u) & 15u);
            value = (uint16)pause_preview.screen[neighbor].x;
            line->p[1].x = (sint16)value;
            value = (uint16)pause_preview.screen[neighbor].y;
            line->p[1].y = (sint16)value;
            setLineF2(line);
            cursor = r_u32(0x80040690u);
            SetSemiTrans((LINE_F2 *)psx_addr(cursor, 16u), 1);
            owner = r_u32(0x8004608Cu);
            cursor = r_u32(0x80040690u);
            AddPrim(psx_addr(owner + 0x7Cu, 4u), psx_addr(cursor, 4u));
            cursor = r_u32(0x80040690u);
            packet = cursor + 64u;
            w_u32(0x80040690u, packet);
            if (row + 1u >= 16u)
                continue;
            line = psx_addr(packet, sizeof(*line));
            line->rgbc.rgbc = 0x2000u;
            value = (uint16)pause_preview.screen[vertex].x;
            line->p[0].x = (sint16)value;
            value = (uint16)pause_preview.screen[vertex].y;
            line->p[0].y = (sint16)value;
            neighbor = (row + 1u) * 16u + column;
            value = (uint16)pause_preview.screen[neighbor].x;
            line->p[1].x = (sint16)value;
            value = (uint16)pause_preview.screen[neighbor].y;
            line->p[1].y = (sint16)value;
            setLineF2(line);
            cursor = r_u32(0x80040690u);
            SetSemiTrans((LINE_F2 *)psx_addr(cursor, 16u), 1);
            owner = r_u32(0x8004608Cu);
            cursor = r_u32(0x80040690u);
            AddPrim(psx_addr(owner + 0x7Cu, 4u), psx_addr(cursor, 4u));
            cursor = r_u32(0x80040690u);
            w_u32(0x80040690u, cursor + 64u);
        }
    }
    texture_depth = texture_atlas[409].depth;
    texture_x = texture_atlas[409].x;
    texture_y = texture_atlas[409].y;
    page = GetTPage(texture_depth, 1, texture_x, texture_y);
    packet = r_u32(0x80040690u);
    SetDrawMode((DR_MODE *)psx_addr(packet, 12u), 0, 1, page, NULL);
    owner = r_u32(0x8004608Cu);
    AddPrim(psx_addr(owner + 0x7Cu, 4u), psx_addr(packet, 4u));
    w_u32(0x80040690u, packet + 12u);
    game_draw_pause_ship_preview();
}


void game_draw_pause_ship_preview(void)
{
    VECTOR offset = {0}, position;
    MATRIX translation, scaled = {0}, combined = {0}, object_light = {0};
    uint32 model_index, scale, x, y, z, camera, magnitude_x, magnitude_y, magnitude_z;
    uint32 shift, products[9], index, flags, previous_flags, object, resource, table_entry;
    sint32 model;
    FUNCTION_MARKER(0x8008BF84, "GAME.OVL");
    model_index = r_u32(0x800ECBD0u);
    scale = 0u;
    switch (model_index) {
    case 0u:
    case 6u:
        scale = 0xB00u;
        break;
    case 1u:
    case 2u:
        scale = 0x1300u;
        break;
    case 3u:
        scale = 0xC00u;
        break;
    case 4u:
        scale = 0xD00u;
        break;
    case 5u:
        offset.vz = -7000;
        scale = 0xE00u;
        break;
    case 7u:
    case 8u:
    case 9u:
        scale = 0x1500u;
        break;
    }
    if (video_standard != 0u)
        scale -= (uint32)((sint32)scale >> 3);
    ApplyMatrixLV(&pause_preview.rotation, &offset, &offset);
    x = (uint32)pause_preview.position.vx;
    camera = (uint32)pause_preview.camera.vx;
    position.vx = (sint32)(x - camera + (uint32)offset.vx);
    y = (uint32)pause_preview.position.vy;
    camera = (uint32)pause_preview.camera.vy;
    position.vy = (sint32)(y - camera + (uint32)offset.vy);
    z = (uint32)pause_preview.position.vz;
    camera = (uint32)pause_preview.camera.vz;
    position.vz = (sint32)(z - camera + (uint32)offset.vz);
    ApplyMatrixLV(&pause_preview.view, &position, &position);
    shift = 0u;
    for (;;) {
        x = (uint32)position.vx;
        y = (uint32)position.vy;
        z = (uint32)position.vz;
        magnitude_x = (sint32)x < 0 ? 0u - x : x;
        magnitude_y = (sint32)y < 0 ? 0u - y : y;
        magnitude_z = (sint32)z < 0 ? 0u - z : z;
        if ((sint32)magnitude_x < 16385 && (sint32)magnitude_y < 16385 && (sint32)magnitude_z < 16385)
            break;
        ++shift;
        position.vx >>= 1;
        position.vy >>= 1;
        position.vz >>= 1;
    }
    translation.t[0] = position.vx;
    translation.t[1] = position.vy;
    translation.t[2] = position.vz;
    matrix_shift(&pause_preview.rotation, &scaled, shift);
    for (index = 0u; index < 8u; ++index)
    {
        products[index] = (uint32)scaled.m[index / 3][index % 3] * scale;
    }
    scaled.m[0][0] = (sint16)((sint32)products[0] >> 12);
    scaled.m[0][1] = (sint16)((sint32)products[1] >> 12);
    products[8] = (uint32)scaled.m[2][2] * scale;
    for (index = 2u; index < 9u; ++index)
    {
        scaled.m[index / 3][index % 3] = (sint16)((sint32)products[index] >> 12);
    }
    MulMatrix0(&camera_state.view,
        &scaled, &combined);
    MulMatrix0(&lighting.directions,
        &pause_preview.rotation, &object_light);
    SetRotMatrix(&combined);
    SetLightMatrix(&object_light);
    SetTransMatrix(&translation);
    camera = r_u32(0x80040FDCu);
    flags = r_u32(camera + 0x70u);
    mesh_draw_state.depth_mode = 0xFFFFFFFFu;
    mesh_draw_state.primitive_flags = (flags & 4u) != 0u ? 0x01000000u : 0u;
    if (mesh_draw_state.next_semitransparency != 0u) {
        flags = mesh_draw_state.primitive_flags;
        mesh_draw_state.primitive_flags = flags | 0x02000000u;
    }
    object = r_u32(0x8003FE74u);
    model_index = r_u32(0x800ECBD0u);
    camera = r_u32(0x80040FDCu);
    flags = r_u32(camera + 0x70u);
    previous_flags = r_u32(camera + 0x70u);
    table_entry = 0x800ECBECu + model_index * 44u;
    model = r_s16(table_entry);
    mesh_draw_state.cull_backfaces = flags & 2u;
    w_u32(object + 0x74u, (uint32)model);
    model = r_s16(table_entry);
    XASSERT((uint32)model < MODEL_CAPACITY);
    resource = model_table.records[(uint32)model].mesh;
    mesh_draw_state.next_semitransparency = (previous_flags >> 12) & 2u;
    w_u32(object + 0x64u, resource);
    object_draw_primitives(object);
}
