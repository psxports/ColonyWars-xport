#include "game_functions.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "psx_gpu.h"

sint32 disc_draw_notice(uint32 image)
{
    static struct
    {
        uint32 ordering_table;
        POLY_FT4 polygon;
    } dma;
    PSX_RECT rectangle;
    TEX_INFO info;
    uint32 format;
    uint32 width;
    uint32 height;
    uint32 left;
    uint32 right;
    uint16 page;
    uint16 clut;
    FUNCTION_MARKER(0x8002848C, "SLUS_005.43");
    VSync(0);
    rectangle.x = 128;
    rectangle.y = 96;
    rectangle.w = 64;
    rectangle.h = 64;
    ClearImage(&rectangle, 0, 0, 0);
    DrawSync(0);
    texture_read_info(image + 4, &info);
    format = info.mode & 3;
    texture_upload_at(image, 0, 256, 0, 320);
    gpu_register_packet_range(&dma, sizeof(dma));
    ClearOTag(&dma.ordering_table, 1);
    SetPolyFT4(&dma.polygon);
    width = (uint32)(uint16)info.pixel.w << ((2 - format) & 31);
    height = (uint16)info.pixel.h;
    left = 160u - (uint32)((sint32)width / 2);
    right = left + width;
    dma.polygon.rgbc.r = 128;
    dma.polygon.rgbc.g = 128;
    dma.polygon.rgbc.b = 128;
    dma.polygon.p[0].xy.y = 96;
    dma.polygon.p[1].xy.y = 96;
    dma.polygon.p[0].uv.u = 0;
    dma.polygon.p[0].uv.v = 0;
    dma.polygon.p[1].uv.v = 0;
    dma.polygon.p[2].uv.u = 0;
    dma.polygon.p[0].xy.x = (sint16)left;
    dma.polygon.p[1].xy.x = (sint16)right;
    dma.polygon.p[2].xy.x = (sint16)left;
    dma.polygon.p[2].xy.y = (sint16)(height + 96);
    dma.polygon.p[3].xy.x = (sint16)right;
    dma.polygon.p[3].xy.y = (sint16)(height + 96);
    dma.polygon.p[1].uv.u = (uint8)width;
    dma.polygon.p[2].uv.v = (uint8)height;
    dma.polygon.p[3].uv.u = (uint8)width;
    dma.polygon.p[3].uv.v = (uint8)height;
    page = GetTPage((sint32)format, 1, 0, 256);
    dma.polygon.p[1].attr = page;
    clut = GetClut(0, 320);
    dma.polygon.p[0].attr = clut;
    AddPrim(&dma.ordering_table, &dma.polygon);
    DrawOTag(&dma.ordering_table);
    DrawSync(0);
    return VSync(0);
}

sint32 disc_prompt(void)
{
    sint32 was_ready;
    sint32 result;
    FUNCTION_MARKER(0x80028628, "SLUS_005.43");
    was_ready = stream_control.device_status == 12;
    scene_suspend_loading();
    CdDataCallback(NULL);
    CdReadyCallback(NULL);
    result = game_mount_stream_source() ? game_validate_data_disc() : 0;
    scene_resume_loading();
    return result && !was_ready ? result : 0;
}

sint32 disc_set_filter(uint32 channel)
{
    uint8 filter[2];
    sint32 result;
    FUNCTION_MARKER(0x80029A94, "SLUS_005.43");
    filter[0] = 1;
    filter[1] = (uint8)channel;
    do
        result = CdControl(13, filter, NULL);
    while (!result);
    return result;
}

sint32 disc_start_stream(uint32 position, sint32 mode)
{
    sint32 result;
    FUNCTION_MARKER(0x80029AD0, "SLUS_005.43");
    CdControl(2, (uint8 *)psx_addr(position, 3), NULL);
    do
        result = CdRead2(mode);
    while (!result);
    return result;
}

void object_check_model_address(uint32 object)
{
    uint32 relative;
    FUNCTION_MARKER(0x8002B8AC, "SLUS_005.43");
    relative = r_u32(object + 100) + 0x7FFF0000u;
    if (relative > 0x001EF000u)
        diagnostic_report(210, 0x80011EAC, (intptr)0x80011EC0);
}

sint32 matrix_from_trigonometry(MATRIX *matrix, uint32 sx, uint32 cx, uint32 sy, uint32 cy, uint32 sz, uint32 cz)
{
    uint32 xy;
    uint32 yy;
    sint32 first;
    sint32 second;
    sint32 third;
    sint32 width;
    uint32 mode;
    uint32 scale;
    sint32 result;
    FUNCTION_MARKER(0x8002BA04, "SLUS_005.43");
    xy = (uint32)((sint32)(sy * sx) >> 15);
    yy = (uint32)((sint32)(sy * cx) >> 15);
    matrix->m[0][1] = (sint16)(0u - (uint32)((sint32)(sz * cy) >> 15));
    matrix->m[1][1] = (sint16)((sint32)(cz * cy) >> 15);
    matrix->m[2][0] = (sint16)(0u - (uint32)((sint32)(cy * sx) >> 15));
    matrix->m[2][2] = (sint16)((sint32)(cy * cx) >> 15);
    matrix->m[0][0] = (sint16)((uint32)((sint32)(cz * cx) >> 15) - (uint32)((sint32)(sz * xy) >> 15));
    matrix->m[0][2] = (sint16)((uint32)((sint32)(cz * sx) >> 15) + (uint32)((sint32)(sz * yy) >> 15));
    matrix->m[1][0] = (sint16)((uint32)((sint32)(sz * cx) >> 15) + (uint32)((sint32)(cz * xy) >> 15));
    result = (sint32)((uint32)((sint32)(sz * sx) >> 15) - (uint32)((sint32)(cz * yy) >> 15));
    width = (sint32)video_view.width;
    matrix->m[2][1] = (sint16)sy;
    matrix->m[1][2] = (sint16)result;
    if (width == 640)
    {
        first = (uint16)matrix->m[0][0];
        third = (uint16)matrix->m[0][2];
        matrix->m[0][0] = (sint16)((uint32)first << 1);
        second = (uint16)matrix->m[0][1];
        matrix->m[0][2] = (sint16)((uint32)third << 1);
        matrix->m[0][1] = (sint16)((uint32)second << 1);
    }
    else if (width == 256 || width == 512)
    {
        scale = width == 256 ? 4 : 8;
        first = matrix->m[0][0] * (sint32)scale;
        second = matrix->m[0][1] * (sint32)scale;
        third = matrix->m[0][2] * (sint32)scale;
        matrix->m[0][0] = (sint16)(first / 5);
        matrix->m[0][1] = (sint16)(second / 5);
        matrix->m[0][2] = (sint16)(third / 5);
    }
    mode = video_standard;
    result = (sint32)mode;
    if (mode)
    {
        first = matrix->m[1][0];
        scale = video_pal_scale_numerator;
        first = (sint32)((uint32)first * scale);
        second = (sint32)((uint32)matrix->m[1][1] * scale);
        third = (sint32)((uint32)matrix->m[1][2] * scale);
        matrix->m[1][0] = (sint16)(first / 240);
        matrix->m[1][1] = (sint16)(second / 240);
        result = third / 240;
        matrix->m[1][2] = (sint16)result;
    }
    return result;
}

sint32 matrix_from_angles(MATRIX *matrix, uint32 transform)
{
    uint32 cx;
    uint32 sx;
    uint32 cy;
    uint32 sy;
    uint32 cz;
    uint32 sz;
    FUNCTION_MARKER(0x8002B948, "SLUS_005.43");
    cx = (uint32)angle_cosine(r_u32(transform + 12));
    sx = 0u - (uint32)angle_sine(r_u32(transform + 12));
    cy = (uint32)angle_cosine(r_u32(transform + 16));
    sy = 0u - (uint32)angle_sine(r_u32(transform + 16));
    cz = (uint32)angle_cosine(r_u32(transform + 20));
    sz = 0u - (uint32)angle_sine(r_u32(transform + 20));
    return matrix_from_trigonometry(matrix, sx, cx, sy, cy, sz, cz);
}

sint32 matrix_shift(const MATRIX *source, MATRIX *destination, uint32 shift)
{
    uint32 offset;
    sint32 result;
    FUNCTION_MARKER(0x8002BDDC, "SLUS_005.43");
    shift &= 31;
    for (offset = 0; offset < 9; ++offset)
    {
        result = source->m[offset / 3][offset % 3];
        result >>= shift;
        destination->m[offset / 3][offset % 3] = (sint16)result;
    }
    return result;
}

uint32 matrix_rotate_x_before(uint32 destination, uint32 source, uint32 angle)
{
    FUNCTION_MARKER(0x8002BD50, "SLUS_005.43");
    matrix_rotate_x_before_native((MATRIX *)psx_addr(destination, 20), (MATRIX *)psx_addr(source, 20), angle);
    return destination;
}

void matrix_rotate_x_before_native(MATRIX *destination, MATRIX *source, uint32 angle)
{
    MATRIX rotation = {0};
    sint16 c;
    sint16 s;
    angle &= 0xFFF;
    c = (sint16)rcos((sint32)angle);
    s = (sint16)rsin((sint32)angle);
    rotation.m[0][0] = 4096;
    rotation.m[1][1] = c;
    rotation.m[1][2] = -s;
    rotation.m[2][1] = s;
    rotation.m[2][2] = c;
    MulMatrix0(&rotation, source, destination);
}

void matrix_rotate_y_before(MATRIX *destination, MATRIX *source, uint32 angle)
{
    MATRIX rotation = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002BEFC, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos((sint32)angle);
    s = (sint16)rsin((sint32)angle);
    rotation.m[0][2] = -s;
    rotation.m[0][0] = c;
    rotation.m[1][1] = 4096;
    rotation.m[2][0] = s;
    rotation.m[2][2] = c;
    MulMatrix0(&rotation, source, destination);
}

uint32 matrix_rotate_z_before(uint32 destination, uint32 source, uint32 angle)
{
    FUNCTION_MARKER(0x8002C014, "SLUS_005.43");
    matrix_rotate_z_before_native((MATRIX *)psx_addr(destination, 20), (MATRIX *)psx_addr(source, 20), angle);
    return destination;
}

void matrix_rotate_z_before_native(MATRIX *destination, MATRIX *source, uint32 angle)
{
    MATRIX rotation = {0};
    sint16 c;
    sint16 s;
    angle &= 0xFFF;
    c = (sint16)rcos((sint32)angle);
    s = (sint16)rsin((sint32)angle);
    rotation.m[0][1] = s;
    rotation.m[1][0] = -s;
    rotation.m[0][0] = c;
    rotation.m[1][1] = c;
    rotation.m[2][2] = 4096;
    MulMatrix0(&rotation, source, destination);
}

uint32 matrix_apply_vector(uint32 destination, MATRIX *matrix, VECTOR *vector)
{
    FUNCTION_MARKER(0x8002C0A0, "SLUS_005.43");
    ApplyMatrixLV(matrix, vector, (VECTOR *)psx_addr(destination, 12));
    return destination;
}

static uint32 matrix_copy_rotation_body(uint32 destination, MATRIX *native_destination, const MATRIX *source)
{
    uint32 offset;
    uint32 result;
    for (offset = 0; offset < 18; offset += 2)
    {
        result = (uint16)source->m[offset / 6u][(offset / 2u) % 3u];
        if (native_destination != NULL)
            native_destination->m[offset / 6u][(offset / 2u) % 3u] = (sint16)result;
        else
            w_u16(destination + offset, (uint16)result);
    }
    return result;
}

uint32 matrix_copy_rotation(uint32 destination, uint32 source)
{
    FUNCTION_MARKER(0x8002C7AC, "SLUS_005.43");
    return matrix_copy_rotation_native(destination, (const MATRIX *)psx_addr(source, 18u));
}

uint32 matrix_copy_rotation_native(uint32 destination, const MATRIX *source)
{
    return matrix_copy_rotation_body(destination, NULL, source);
}

uint32 matrix_copy_rotation_to_native(MATRIX *destination, uint32 source)
{
    return matrix_copy_rotation_body(0u, destination, (const MATRIX *)psx_addr(source, 18u));
}

sint32 vector_magnitude(uint32 vector)
{
    uint32 value;
    uint32 squared;
    FUNCTION_MARKER(0x8002CA34, "SLUS_005.43");
    value = r_u32(vector);
    squared = value * value;
    value = r_u32(vector + 4);
    squared += value * value;
    value = r_u32(vector + 8);
    squared += value * value;
    return (sint32)SquareRoot0((sint32)squared);
}

sint32 vector_make_unit(uint32 source, uint32 destination)
{
    sint32 length;
    sint32 result;
    FUNCTION_MARKER(0x8002CA88, "SLUS_005.43");
    length = vector_magnitude(source);
    if (!length)
        length = 1;
    result = (sint32)(r_u32(source) << 12) / length;
    w_u32(destination, (uint32)result);
    result = (sint32)(r_u32(source + 4) << 12) / length;
    w_u32(destination + 4, (uint32)result);
    result = (sint32)(r_u32(source + 8) << 12) / length;
    w_u32(destination + 8, (uint32)result);
    return result;
}

sint32 matrix_orthonormalize(uint32 matrix)
{
    VECTOR first;
    VECTOR second;
    VECTOR third;
    VECTOR first_unit;
    VECTOR second_unit;
    VECTOR third_unit;
    VECTOR projection_first;
    VECTOR projection_second;
    VECTOR difference;
    FUNCTION_MARKER(0x8002CC08, "SLUS_005.43");
    first.vx = r_s16(matrix);
    first.vy = r_s16(matrix + 2);
    first.vz = r_s16(matrix + 4);
    second.vx = r_s16(matrix + 6);
    second.vy = r_s16(matrix + 8);
    second.vz = r_s16(matrix + 10);
    third.vx = r_s16(matrix + 12);
    third.vy = r_s16(matrix + 14);
    third.vz = r_s16(matrix + 16);
    VectorNormal(&first, &first_unit);
    vector_project_native(&second, &first_unit, &projection_first);
    vector_subtract_native(&second, &projection_first, &projection_second);
    VectorNormal(&projection_second, &second_unit);
    vector_project_native(&third, &first_unit, &projection_first);
    vector_project_native(&third, &second_unit, &projection_second);
    vector_subtract_native(&third, &projection_first, &difference);
    vector_subtract_native(&difference, &projection_second, &projection_first);
    VectorNormal(&projection_first, &third_unit);
    w_u16(matrix, (uint16)first_unit.vx);
    w_u16(matrix + 2, (uint16)first_unit.vy);
    w_u16(matrix + 4, (uint16)first_unit.vz);
    w_u16(matrix + 6, (uint16)second_unit.vx);
    w_u16(matrix + 8, (uint16)second_unit.vy);
    w_u16(matrix + 10, (uint16)second_unit.vz);
    w_u16(matrix + 12, (uint16)third_unit.vx);
    w_u16(matrix + 14, (uint16)third_unit.vy);
    w_u16(matrix + 16, (uint16)third_unit.vz);
    return third_unit.vz;
}

void matrix_normalize_rotation(MATRIX *rotation)
{
    VECTOR first, second, third, first_unit, second_unit, cross;
    first.vx = rotation->m[0][0];
    first.vy = rotation->m[0][1];
    first.vz = rotation->m[0][2];
    second.vx = rotation->m[1][0];
    second.vy = rotation->m[1][1];
    second.vz = rotation->m[1][2];
    VectorNormal(&first, &first_unit);
    VectorNormal(&second, &second_unit);
    OuterProduct12(&first_unit, &second_unit, &cross);
    VectorNormal(&cross, &third);
    OuterProduct12(&first_unit, &third, &second_unit);
    VectorNormal(&second_unit, &second);
    rotation->m[0][0] = (sint16)first_unit.vx;
    rotation->m[0][1] = (sint16)first_unit.vy;
    rotation->m[0][2] = (sint16)first_unit.vz;
    rotation->m[1][0] = (sint16)(0u - (uint32)second.vx);
    rotation->m[1][1] = (sint16)(0u - (uint32)second.vy);
    rotation->m[1][2] = (sint16)(0u - (uint32)second.vz);
    rotation->m[2][0] = (sint16)third.vx;
    rotation->m[2][1] = (sint16)third.vy;
    rotation->m[2][2] = (sint16)third.vz;
}

void matrix_normalize(uint32 matrix, uint32 technique)
{
    MATRIX rotation;
    uint32 row, column;
    FUNCTION_MARKER(0x8002CDC0, "SLUS_005.43");
    if (!technique)
    {
        matrix_orthonormalize(matrix);
        return;
    }
    if (technique != 1)
    {
        diagnostic_report(210, 0x80011EDC, (intptr)0x80011EC0);
        return;
    }
    for (row = 0; row < 2; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            rotation.m[row][column] = r_s16(matrix + row * 6 + column * 2);
        }
    }
    matrix_normalize_rotation(&rotation);
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            w_u16(matrix + row * 6 + column * 2, (uint16)rotation.m[row][column]);
        }
    }
}

sint32 object_angles_from_basis(uint32 object, uint32 basis)
{
    uint32 component;
    sint32 square;
    sint32 root;
    sint32 result;
    FUNCTION_MARKER(0x8002D0E4, "SLUS_005.43");
    result = angle_atan2(r_s32(basis + 24), r_s32(basis + 32));
    w_u32(object + 32, (uint32)result);
    component = r_u32(basis + 28);
    square = (sint32)(0x00FFE001u - component * component);
    if (square < 0)
        square = 0;
    root = (sint32)SquareRoot0(square);
    result = angle_atan2((sint32)(0u - r_u32(basis + 28)), root);
    w_u32(object + 36, (uint32)result);
    result = angle_atan2(r_s32(basis + 4), r_s32(basis + 16));
    w_u32(object + 40, (uint32)result);
    return result;
}

uint32 object_camera_relative(uint32 object, uint32 destination, uint32 unused, uint32 reference)
{
    VECTOR relative;
    FUNCTION_MARKER(0x8002D188, "SLUS_005.43");
    relative.vx = (sint32)(r_u32(object + 8) - r_u32(reference + 8));
    relative.vy = (sint32)(r_u32(object + 12) - r_u32(reference + 12));
    relative.vz = (sint32)(r_u32(object + 16) - r_u32(reference + 16));
    return matrix_apply_vector(destination, &camera_state.view, &relative);
}

sint32 object_select_model(uint32 object, sint32 distance)
{
    uint32 entries;
    uint32 offset = 0;
    uint32 index;
    uint32 second_index;
    uint32 attributes;
    FUNCTION_MARKER(0x8002D1F8, "SLUS_005.43");
    entries = r_u32(object + 108);
    if (!entries)
        return 1;
    w_u8(object + 628, 0);
    if (r_u32(entries) == 0xFFFFFFFFu)
        return 0;
    for (;;)
    {
        if (r_s32(entries) >= distance)
        {
            index = r_u32(object + 116) + offset;
            second_index = r_u32(object + 116) + offset;
            XASSERT(index < MODEL_CAPACITY);
            attributes = model_table.records[index].imported;
            w_u32(object + 104, attributes);
            XASSERT(second_index < MODEL_CAPACITY);
            w_u32(object + 100, model_table.records[second_index].mesh);
            return 1;
        }
        entries += 8;
        w_u8(object + 628, (uint8)(r_u8(object + 628) + 1));
        ++offset;
        if (r_u32(entries) == 0xFFFFFFFFu)
            return 0;
    }
}

sint32 object_draw_transformed(uint32 object)
{
    VECTOR relative, projected;
    MATRIX model_rotation = {0}, scaled_rotation = {0}, object_light = {0};
    uint32 rotation_shift;
    uint32 flags;
    uint32 camera;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 shift;
    uint32 count;
    uint32 scale;
    sint32 check;
    sint32 check_y;
    sint32 check_z;
    FUNCTION_MARKER(0x8002DA68, "SLUS_005.43");
    scale = r_u32(object + 164);
    flags = r_u32(object + 112);
    rotation_shift = 0;
    w_u32(object + 128, (uint32)-10000);
    mesh_draw_state.depth_mode = scale;
    mesh_draw_state.primitive_flags = (flags & 4) ? 0x01000000 : 0;
    if (mesh_draw_state.next_semitransparency)
        mesh_draw_state.primitive_flags = mesh_draw_state.primitive_flags | 0x02000000;
    flags = r_u32(object + 112);
    camera = r_u32(0x80040C94);
    x = r_u32(object + 8) - r_u32(camera + 8);
    mesh_draw_state.cull_backfaces = flags & 2;
    flags = r_u32(object + 112);
    relative.vx = (sint32)x;
    y = r_u32(object + 12) - r_u32(camera + 12);
    mesh_draw_state.next_semitransparency = (flags >> 12) & 2;
    relative.vy = (sint32)y;
    z = r_u32(object + 16) - r_u32(camera + 16);
    relative.vz = (sint32)z;
    scale = r_u32(object + 132);
    if ((sint32)scale > 0)
    {
        shift = r_u32(object + 132) & 31;
        relative.vx = ((sint32)x >> shift);
        shift = r_u32(object + 132) & 31;
        relative.vy = ((sint32)y >> shift);
        shift = r_u32(object + 132) & 31;
        mesh_draw_state.depth_shift = scale;
        relative.vz = ((sint32)z >> shift);
    }
    else
        mesh_draw_state.depth_shift = 0;
    check = relative.vx;
    if (check < 0)
        check = (sint32)(0u - (uint32)check);
    if (check >= 16385)
        goto reduce;
    check = relative.vy;
    if (check < 0)
        check = (sint32)(0u - (uint32)check);
    if (check >= 16385)
        goto reduce;
    check = relative.vz;
    if (check < 0)
        check = (sint32)(0u - (uint32)check);
    if (check < 16385)
        goto reduced;
reduce:
    count = mesh_draw_state.depth_shift;
    check = relative.vx >> 1;
    relative.vx = (sint32)check;
    if (check < 0)
        check = (sint32)(0u - (uint32)check);
    mesh_draw_state.depth_shift = count + 1;
    count = rotation_shift;
    check_z = relative.vz;
    rotation_shift = count + 1;
    check_y = relative.vy;
    check_z >>= 1;
    relative.vz = (sint32)check_z;
    check_y >>= 1;
    relative.vy = (sint32)check_y;
    if (check >= 16385)
        goto reduce;
    if (check_y < 0)
        check_y = (sint32)(0u - (uint32)check_y);
    if (check_y >= 16385)
        goto reduce;
    if (check_z < 0)
        check_z = (sint32)(0u - (uint32)check_z);
    if (check_z >= 16385)
        goto reduce;
reduced:
    scale = r_u32(object + 132);
    if ((sint32)scale < 0)
        rotation_shift = rotation_shift + (0u - scale);
    ApplyMatrixLV(&camera_state.view, &relative, &projected);
    x = (uint32)projected.vx;
    shift = mesh_draw_state.depth_shift & 31;
    w_u32(object + 120, x << shift);
    w_u32(object + 124, (uint32)projected.vy << shift);
    w_u32(object + 128, (uint32)projected.vz << shift);
    matrix_copy_rotation_to_native(&model_rotation, object + 284);
    matrix_shift(&model_rotation, &scaled_rotation, rotation_shift);
    MulMatrix0(&camera_state.view, &scaled_rotation, &geometry_workspace.object_rotation);
    MulMatrix0(&lighting.directions, (MATRIX *)psx_addr(object + 284, 20), &object_light);
    SetRotMatrix(&geometry_workspace.object_rotation);
    SetLightMatrix(&object_light);
    x = (uint32)projected.vx;
    y = (uint32)projected.vy;
    z = (uint32)projected.vz;
    camera_state.render.t[0] = (sint32)x;
    camera_state.render.t[1] = (sint32)y;
    camera_state.render.t[2] = (sint32)z;
    SetTransMatrix(&camera_state.render);
    mesh_render_fixed(r_u32(object + 100));
    return 0;
}

sint32 object_basis_from_vectors(VECTOR *forward, VECTOR *up, uint32 object)
{
    VECTOR forward_unit;
    VECTOR up_unit;
    VECTOR side;
    VECTOR vertical;
    FUNCTION_MARKER(0x8002DE60, "SLUS_005.43");
    vector_normalize(forward, &forward_unit);
    vector_normalize(up, &up_unit);
    OuterProduct12(&forward_unit, &up_unit, &side);
    vector_normalize(&side, &side);
    OuterProduct12(&forward_unit, &side, &vertical);
    vector_normalize(&vertical, &vertical);
    w_u16(object + 284, (uint16)side.vx);
    w_u16(object + 290, (uint16)side.vy);
    w_u16(object + 296, (uint16)side.vz);
    w_u16(object + 286, (uint16)vertical.vx);
    w_u16(object + 292, (uint16)vertical.vy);
    w_u16(object + 298, (uint16)vertical.vz);
    w_u16(object + 288, (uint16)forward_unit.vx);
    w_u16(object + 294, (uint16)forward_unit.vy);
    w_u16(object + 300, (uint16)forward_unit.vz);
    return forward_unit.vz;
}

sint32 matrix_basis_from_vectors(VECTOR *forward, VECTOR *up, MATRIX *matrix)
{
    VECTOR forward_unit;
    VECTOR up_unit;
    VECTOR side;
    VECTOR vertical;
    FUNCTION_MARKER(0x8002DF54, "SLUS_005.43");
    vector_normalize(forward, &forward_unit);
    vector_normalize(up, &up_unit);
    OuterProduct12(&forward_unit, &up_unit, &side);
    vector_normalize(&side, &side);
    OuterProduct12(&forward_unit, &side, &vertical);
    vector_normalize(&vertical, &vertical);
    matrix->m[0][0] = (sint16)side.vx;
    matrix->m[1][0] = (sint16)side.vy;
    matrix->m[2][0] = (sint16)side.vz;
    matrix->m[0][1] = (sint16)vertical.vx;
    matrix->m[1][1] = (sint16)vertical.vy;
    matrix->m[2][1] = (sint16)vertical.vz;
    matrix->m[0][2] = (sint16)forward_unit.vx;
    matrix->m[1][2] = (sint16)forward_unit.vy;
    matrix->m[2][2] = (sint16)forward_unit.vz;
    return forward_unit.vz;
}

sint32 integer_sign(sint32 value)
{
    FUNCTION_MARKER(0x8002E09C, "SLUS_005.43");
    return value > 0 ? 1 : value >> 31;
}

sint32 integer_shift_away(sint32 value, uint32 shift)
{
    sint32 sign;
    uint32 magnitude;
    sint32 shifted;
    FUNCTION_MARKER(0x8002E048, "SLUS_005.43");
    sign = integer_sign(value);
    magnitude = value < 0 ? 0u - (uint32)value : (uint32)value;
    shifted = (sint32)(0u - magnitude) >> (shift & 31);
    return (sint32)((0u - (uint32)sign) * (uint32)shifted);
}

sint32 square_root_refined(sint32 value)
{
    sint32 root;
    sint32 remainder;
    sint32 correction;
    FUNCTION_MARKER(0x8002E258, "SLUS_005.43");
    root = (sint32)SquareRoot0(value);
    remainder = (sint32)((uint32)value - (uint32)root * (uint32)root);
    if (!root)
        trap(7);
    if (root == -1 && remainder == (sint32)0x80000000u)
        trap(0x5D);
    correction = remainder / root;
    return (sint32)((uint32)root + (uint32)(correction >> 1));
}

void mesh_project_vertices(uint32 vertices, sint32 *screen, uint16 *depth, sint32 count)
{
    uint32 index;
    uint32 first;
    uint32 second;
    uint32 third;
    FUNCTION_MARKER(0x8002F180, "SLUS_005.43");
    do
    {
        for (index = 0; index < 6; ++index)
        {
            xport_gte_write_data(index, r_u32(vertices + index * 4));
        }
        xport_gte_execute(0x280030);
        vertices += 24;
        count = (sint32)((uint32)count - 3);
        screen[0] = (sint32)xport_gte_read_data(12);
        screen[1] = (sint32)xport_gte_read_data(13);
        screen[2] = (sint32)xport_gte_read_data(14);
        first = xport_gte_read_data(17);
        second = xport_gte_read_data(18);
        third = xport_gte_read_data(19);
        depth[0] = (uint16)first;
        depth[1] = (uint16)second;
        depth[2] = (uint16)third;
        screen += 3;
        depth += 3;
    }
    while (count > 0);
}

sint32 string_to_integer(const char *text)
{
    FUNCTION_MARKER(0x800305F0, "SLUS_005.43");
    return atoi(text);
}

sint32 video_clear_vram(uint32 left, uint32 right)
{
    PSX_RECT rect;
    FUNCTION_MARKER(0x80030C64, "SLUS_005.43");
    if (left)
    {
        rect.x = 0;
        rect.y = 0;
        rect.w = 512;
        rect.h = 256;
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
        rect.x = 0;
        rect.y = 256;
        rect.w = 512;
        rect.h = 256;
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
    }
    if (right)
    {
        rect.x = 512;
        rect.y = 0;
        rect.w = 512;
        rect.h = 256;
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
        rect.x = 512;
        rect.y = 256;
        rect.w = 512;
        rect.h = 256;
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
    }
    SetDispMask(1);
    return 3;
}

sint32 system_enter_critical(void)
{
    FUNCTION_MARKER(0x8005A280, "SLUS_005.43");
    return EnterCriticalSectionPSX();
}

void system_exit_critical(void)
{
    FUNCTION_MARKER(0x8005A290, "SLUS_005.43");
    ExitCriticalSection();
}

uint32 system_pad_init(uint32 first, uint32 first_size, uint32 second, uint32 second_size)
{
    FUNCTION_MARKER(0x8005A638, "SLUS_005.43");
    return InitPAD(first, first_size, second, second_size);
}

uint32 system_pad_start(void)
{
    FUNCTION_MARKER(0x8005A648, "SLUS_005.43");
    return StartPAD();
}

uint32 system_pad_stop(void)
{
    FUNCTION_MARKER(0x8005A658, "SLUS_005.43");
    return xport_bios_stop_pad();
}

uint32 system_pad_init_legacy(uint32 mode, uint32 destination)
{
    FUNCTION_MARKER(0x8005A668, "SLUS_005.43");
    return PAD_init2(mode, destination);
}

uint32 system_card_init(uint32 mode)
{
    FUNCTION_MARKER(0x8005B5C8, "SLUS_005.43");
    return xport_bios_init_card(mode);
}

uint32 system_card_start_bios(void)
{
    FUNCTION_MARKER(0x8005B5D8, "SLUS_005.43");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

uint32 system_card_stop(void)
{
    FUNCTION_MARKER(0x8005B5E8, "SLUS_005.43");
    return xport_bios_stop_card();
}

void system_run_initializers(void)
{
    FUNCTION_MARKER(0x8005B960, "SLUS_005.43");
    /* The original initializer count is zero */
}

sint32 system_cd_mix(uint32 volume)
{
    FUNCTION_MARKER(0x8005C7E4, "SLUS_005.43");
    return CdMix((CdlATV *)psx_addr(volume, sizeof(CdlATV)));
}

sint32 system_cd_get_sector(void *destination, sint32 words)
{
    FUNCTION_MARKER(0x8005C804, "SLUS_005.43");
    return CdGetSector(destination, words);
}

sint32 system_cd_position_to_sector(CdlLOC *position)
{
    FUNCTION_MARKER(0x8005C96C, "SLUS_005.43");
    return CdPosToInt(position);
}

sint32 system_stream_clear_disabled(void)
{
    FUNCTION_MARKER(0x8005F5F8, "SLUS_005.43");
    /* The original entry bypasses the ring update */
    return 1;
}

sint32 system_read_counter_one(void)
{
    FUNCTION_MARKER(0x80062C30, "SLUS_005.43");
    return GetRCnt(0xF2000001);
}

sint32 system_reset_counter_one(void)
{
    FUNCTION_MARKER(0x80062C54, "SLUS_005.43");
    return ResetRCnt(0xF2000001);
}

void system_spu_init(void)
{
    FUNCTION_MARKER(0x8006F398, "SLUS_005.43");
    SpuInit();
}

void system_spu_quit(void)
{
    FUNCTION_MARKER(0x800700FC, "SLUS_005.43");
    SpuQuit();
}

uint32 system_spu_write(const void *source, uint32 bytes)
{
    FUNCTION_MARKER(0x80070AA8, "SLUS_005.43");
    if (bytes > 0x7EFF0)
        bytes = 0x7EFF0;
    return SpuWrite(source, bytes);
}

sint32 system_get_video_mode(void)
{
    FUNCTION_MARKER(0x8007338C, "SLUS_005.43");
    return GetVideoMode();
}
