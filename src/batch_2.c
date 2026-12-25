#include "game_functions.h"
#include <stdlib.h>
#include <string.h>

uint32 vector_pack_xy(uint32 vector)
{
    uint32 y;
    uint32 x;
    FUNCTION_MARKER(0x80016E58, "SLUS_005.43");
    y = r_u16(vector + 2);
    x = r_u16(vector);
    return x | (y << 16);
}

void object_draw_mesh(uint32 object)
{
    FUNCTION_MARKER(0x8001690C, "SLUS_005.43");
    mesh_render_fixed(r_u32(object + 100));
}

sint32 vector_normalize(VECTOR *source, VECTOR *destination)
{
    sint32 *input[3] = {&source->vx, &source->vy, &source->vz};
    sint32 *output[3] = {&destination->vx, &destination->vy, &destination->vz};
    uint32 squared;
    uint32 value;
    uint32 component;
    sint32 length;
    sint32 numerator;
    sint32 result;
    FUNCTION_MARKER(0x800233A4, "SLUS_005.43");
    squared = 0;
    for (component = 0; component < 3; ++component)
    {
        value = (uint32)*input[component];
        squared += value * value;
    }
    length = (sint32)SquareRoot0((sint32)squared);
    if (!length)
        length = 1;
    for (component = 0; component < 3; ++component)
    {
        numerator = (sint32)((uint32)*input[component] << 12);
        if (length == -1 && numerator == (sint32)0x80000000)
            trap(0x5D);
        result = (sint32)((sint64)numerator / length);
        *output[component] = result;
    }
    return result;
}

sint32 triangle_max_edge(uint32 first, uint32 second, uint32 third)
{
    sint32 x0, x1, y0, y1, z0, z1;
    sint32 a, b, c;
    FUNCTION_MARKER(0x80016248, "SLUS_005.43");
    x0 = r_s16(first);
    x1 = r_s16(second);
    y0 = r_s16(first + 2);
    y1 = r_s16(second + 2);
    z1 = r_s16(second + 4);
    z0 = r_s16(first + 4);
    a = vector_length_approx(x0 - x1, y0 - y1, z0 - z1);
    x0 = r_s16(second);
    x1 = r_s16(third);
    y1 = r_s16(third + 2);
    z0 = r_s16(second + 4);
    z1 = r_s16(third + 4);
    y0 = r_s16(second + 2);
    b = vector_length_approx(x0 - x1, y0 - y1, z0 - z1);
    x0 = r_s16(third);
    x1 = r_s16(first);
    y0 = r_s16(third + 2);
    y1 = r_s16(first + 2);
    z1 = r_s16(first + 4);
    z0 = r_s16(third + 4);
    c = vector_length_approx(x0 - x1, y0 - y1, z0 - z1);
    if (a < b)
        a = b;
    if (a < c)
        a = c;
    return a;
}

sint32 quad_max_edge(uint32 first, uint32 second, uint32 third, uint32 fourth)
{
    sint32 x0, x1, y0, y1, z0, z1;
    sint32 a, b, c, d;
    FUNCTION_MARKER(0x80016334, "SLUS_005.43");
    x0 = r_s16(first);
    x1 = r_s16(second);
    y0 = r_s16(first + 2);
    y1 = r_s16(second + 2);
    z1 = r_s16(second + 4);
    z0 = r_s16(first + 4);
    a = vector_length_approx(x0 - x1, y0 - y1, z0 - z1);
    x0 = r_s16(second);
    x1 = r_s16(third);
    y1 = r_s16(third + 2);
    z0 = r_s16(second + 4);
    z1 = r_s16(third + 4);
    y0 = r_s16(second + 2);
    b = vector_length_approx(x0 - x1, y0 - y1, z0 - z1);
    x0 = r_s16(third);
    x1 = r_s16(fourth);
    y0 = r_s16(third + 2);
    y1 = r_s16(fourth + 2);
    z1 = r_s16(fourth + 4);
    z0 = r_s16(third + 4);
    c = vector_length_approx(x0 - x1, y0 - y1, z0 - z1);
    x0 = r_s16(fourth);
    x1 = r_s16(first);
    y0 = r_s16(fourth + 2);
    y1 = r_s16(first + 2);
    z1 = r_s16(first + 4);
    z0 = r_s16(fourth + 4);
    d = vector_length_approx(x0 - x1, y0 - y1, z0 - z1);
    if (a < b)
        a = b;
    if (a < c)
        a = c;
    if (a < d)
        a = d;
    return a;
}

sint32 message_add(char *text, uint32 style, uint32 duration)
{
    uint32 length;
    uint32 consumed;
    uint32 next;
    uint32 split;
    uint32 product;
    uint32 offset;
    uint32 divisor;
    uint32 frames;
    uint32 color;
    sint32 enabled;
    sint32 previous;
    sint32 numerator;
    sint32 quotient;
    sint32 index;
    uint8 saved;
    char *chunk;
    FUNCTION_MARKER(0x8001507C, "SLUS_005.43");
    enabled = (sint16)display_options.messages;
    if (!enabled)
        return enabled;
    length = (uint32)strlen(text);
    if ((sint16)length >= 76)
    {
        consumed = 0;
        previous = 0;
        for (;;)
        {
            next = consumed + 75;
            consumed = next;
            split = 75;
            if ((sint16)length < (sint16)next)
            {
                split = 75 - (next - length);
                consumed = length;
            }
            product = duration * ((uint32)(sint32)(sint16)consumed - (uint32)previous);
            quotient = (sint32)((sint64)(sint32)product / (sint16)length);
            if ((sint16)consumed >= (sint16)length)
                return message_add(text, style, (uint32)quotient);
            if ((uint8)text[(sint16)split] != 32)
            {
                do
                    --split;
                while ((uint8)text[(sint16)split] != 32);
            }
            chunk = text;
            saved = (uint8)text[(sint16)split];
            text += (sint16)split;
            *text = 0;
            message_add(chunk, style, (uint32)quotient);
            *text = (char)saved;
            previous = (sint16)consumed;
        }
    }
    offset = (uint32)r_s16(0x80031124) * 288;
    sprintf((char *)psx_addr(0x80042440 + offset, (size_t)length + 1), "%s", text);
    offset = (uint32)r_s16(0x80031124) * 288;
    w_u16(0x80042552 + offset, length);
    if (style == 1)
        color = 0x80FF;
    else if (style == 2)
        color = 0x20E020;
    else
    {
        color = 0xFF8020;
        offset = (uint32)r_s16(0x80031124) * 288;
    }
    w_u32(0x8004254C + offset, color);
    offset = (uint32)r_s16(0x80031124) * 288;
    w_u16(0x80042550 + offset, 0);
    w_u16(0x80042554 + offset, 0);
    w_u32(0x8004255C + offset, 0);
    if (duration)
    {
        frames = video_standard ? 25 : 30;
        numerator = (sint32)((uint32)r_s16(0x80042552 + offset) << 8);
        divisor = frames * duration;
        if (!divisor)
        {
            trap(7);
            quotient = numerator < 0 ? 1 : -1;
        }
        else
            quotient = (sint32)((sint64)numerator / (sint32)divisor);
        offset = (uint32)r_s16(0x80031124) * 288;
        w_u32(0x80042558 + offset, (uint32)quotient);
    }
    else
        w_u32(0x80042558 + offset, 512);
    index = r_s16(0x80031128);
    if (index < 4)
        w_u16(0x80031128, index + 1);
    else
    {
        index = r_s16(0x80031126) + 1;
        w_u16(0x80031126, index % 4);
    }
    index = (r_s16(0x80031124) + 1) % 4;
    w_u16(0x80031124, index);
    return index;
}

uint32 mesh_import_primitives(uint32 source)
{
    static const uint32 texture_offsets[6] = {6, 10, 4, 8, 12, 16};
    uint32 primitives;
    uint32 vertices;
    uint32 normals;
    uint32 vertex_count;
    uint32 normal_count;
    uint32 primitive_count;
    uint32 mesh;
    uint32 allocation;
    uint32 destination;
    uint32 data;
    uint32 opcode;
    uint32 triangles;
    uint32 quads;
    uint32 written;
    uint32 offset;
    uint32 pass;
    uint32 corners;
    uint32 component;
    uint32 value;
    uint32 index_offset;
    uint32 index_step;
    sint32 index;
    FUNCTION_MARKER(0x80015BF4, "SLUS_005.43");
    primitives = r_u32(source + 16);
    vertices = r_u32(source);
    normals = r_u32(source + 8);
    vertex_count = r_u32(source + 4);
    primitive_count = r_u32(source + 20);
    normal_count = r_u32(source + 12);
    mesh = heap_alloc_back(52);
    w_u16(mesh + 40, 0);
    w_u16(mesh + 42, 0);
    w_u16(mesh + 44, 0);
    w_u32(mesh + 4, vertex_count);
    allocation = heap_alloc_back(vertex_count << 3);
    w_u32(mesh, allocation);
    allocation = heap_alloc_back(primitive_count * 60);
    w_u32(mesh + 16, allocation);
    allocation = heap_alloc_back(normal_count << 3);
    destination = r_u32(mesh + 16);
    w_u32(mesh + 8, allocation);
    w_u32(mesh + 12, 0);
    w_u32(mesh + 32, destination);
    for (index = 0; index < (sint32)vertex_count; ++index)
    {
        for (component = 0; component < 3; ++component)
        {
            destination = r_u32(mesh) + (uint32)index * 8;
            value = r_u16(vertices + (uint32)index * 8 + component * 2);
            w_u16(destination + component * 2, value);
        }
    }
    for (index = 0; index < (sint32)normal_count; ++index)
    {
        for (component = 0; component < 3; ++component)
        {
            destination = r_u32(mesh + 8) + (uint32)index * 8;
            value = r_u16(normals + (uint32)index * 8 + component * 2);
            w_u16(destination + component * 2, value);
        }
    }
    triangles = 0;
    quads = 0;
    data = primitives;
    for (index = 0; index < (sint32)primitive_count; ++index)
    {
        opcode = r_u8(data + 3) & 0xFC;
        if (opcode == 0x24 || opcode == 0x34)
            ++triangles;
        else if (opcode == 0x2C || opcode == 0x3C)
            ++quads;
        data += ((uint32)r_u8(data + 1) << 2) + 4;
    }
    w_u32(mesh + 20, triangles + quads);
    w_u32(mesh + 24, triangles);
    w_u32(mesh + 28, quads);
    offset = 0;
    written = 0;
    for (pass = 0; pass < 2; ++pass)
    {
        if (pass)
        {
            offset = written * 60;
            w_u32(mesh + 36, r_u32(mesh + 16) + offset);
        }
        corners = pass ? 4 : 3;
        data = primitives;
        for (index = 0; index < (sint32)primitive_count; ++index)
        {
            opcode = r_u8(data + 3) & 0xFC;
            if ((!pass && (opcode == 0x24 || opcode == 0x34)) || (pass && (opcode == 0x2C || opcode == 0x3C)))
            {
                destination = r_u32(mesh + 16) + offset;
                w_u32(destination, corners);
                for (component = 0; component < corners + 2; ++component)
                {
                    destination = r_u32(mesh + 16) + offset;
                    value = r_u16(data + texture_offsets[component]);
                    w_u16(destination + 24 + component * 2, value);
                }
                index_offset = pass ? 22 : 18;
                index_step = (opcode == 0x34 || opcode == 0x3C) ? 4 : 2;
                for (component = 0; component < corners; ++component)
                {
                    destination = r_u32(mesh + 16) + offset;
                    value = (uint32)r_s16(data + index_offset + component * index_step);
                    w_u32(destination + 4 + component * 4, value);
                }
                if (!pass)
                {
                    destination = r_u32(mesh + 16) + offset;
                    w_u32(destination + 16, 0xFFFFFFFF);
                }
                destination = r_u32(mesh + 16) + offset;
                value = (uint32)r_s16(data + (pass ? 20 : 16));
                w_u32(destination + 20, value);
                destination = r_u32(mesh + 16) + offset;
                w_u32(destination + 36, 0x808080);
                offset += 60;
                if (!pass)
                    ++written;
            }
            data += ((uint32)r_u8(data + 1) << 2) + 4;
        }
    }
    mesh_build_adjacency(mesh);
    return mesh;
}

sint32 mesh_build_adjacency(uint32 mesh)
{
    static const uint32 triangle_edges[3] = {4, 8, 12};
    static const uint32 quad_edges[4] = {4, 8, 16, 12};
    const uint32 *edges;
    uint32 offset;
    uint32 face;
    uint32 faces;
    uint32 vertices;
    uint32 first;
    uint32 second;
    uint32 edge;
    uint32 axis;
    uint32 corners;
    uint32 a;
    uint32 b;
    uint32 c;
    uint32 d;
    sint32 count;
    sint32 index;
    sint32 neighbor;
    sint32 sum;
    FUNCTION_MARKER(0x80015888, "SLUS_005.43");
    count = r_s32(mesh + 20);
    if (count <= 0)
        return count;
    offset = 0;
    index = 0;
    do
    {
        face = r_u32(mesh + 16) + offset;
        if (r_u32(face) == 3)
        {
            corners = 3;
            edges = triangle_edges;
        }
        else
        {
            corners = 4;
            edges = quad_edges;
        }
        for (edge = 0; edge < corners; ++edge)
        {
            faces = r_u32(mesh + 16);
            count = r_s32(mesh + 20);
            first = r_u32(face + edges[edge]);
            second = r_u32(face + edges[(edge + 1) % corners]);
            neighbor = mesh_find_face_pair(faces, count, first, second, index);
            w_u16(face + 40 + edge * 2, neighbor);
        }
        for (axis = 0; axis < 3; ++axis)
        {
            a = r_u32(face + 4) << 3;
            vertices = r_u32(mesh);
            b = r_u32(face + 8) << 3;
            c = r_u32(face + 12) << 3;
            sum = r_s16(vertices + a + axis * 2);
            sum += r_s16(vertices + b + axis * 2);
            sum += r_s16(vertices + c + axis * 2);
            if (corners == 3)
                sum /= 3;
            else
            {
                d = r_u32(face + 16) << 3;
                sum += r_s16(vertices + d + axis * 2);
                sum >>= 2;
            }
            w_u16(face + 48 + axis * 2, sum);
        }
        count = r_s32(mesh + 20);
        ++index;
        offset += 60;
    } while (index < count);
    return 0;
}

sint32 palette_register(uint32 code)
{
    uint32 offset;
    uint32 counter;
    FUNCTION_MARKER(0x80015660, "SLUS_005.43");
    for (offset = 0; offset < 32 * 0x34; offset += 0x34)
    {
        if (r_u16(0x800521A8 + offset) == (code & 0xFFFF))
            return (sint32)(code & 0xFFFF);
    }
    counter = r_u32(0x8003114C);
    offset = counter * 0x34;
    counter += 1;
    w_u32(0x8003114C, counter);
    w_u16(0x800521A8 + offset, code);
    if ((sint32)counter >= 32)
#ifndef NDEBUG
        return printf("Error:  this model has too many cluts\n");
#else
        return 38;
#endif
    return (sint32)offset;
}

uint32 palette_find_remap(uint32 code)
{
    uint32 index;
    FUNCTION_MARKER(0x80015704, "SLUS_005.43");
    code &= 0xFFFF;
    for (index = 0; index < 32; ++index)
    {
        if (r_u16(0x800521A8 + index * 0x34) == code)
            return ((0x3800 + index * 0x40) | 0x1D) & 0xFFFF;
    }
#ifndef NDEBUG
    printf("clut not found %d\n", (sint32)code);
#endif
    return 0;
}

sint32 mesh_find_face_pair(uint32 faces, sint32 count, uint32 first, uint32 second, sint32 skip)
{
    sint32 index;
    uint32 value;
    FUNCTION_MARKER(0x800157D0, "SLUS_005.43");
    for (index = 0; index < count; ++index, faces += 60)
    {
        value = r_u32(faces + 4);
        if (value != first)
        {
            if (r_u32(faces + 8) != first && r_u32(faces + 12) != first && r_u32(faces + 16) != first)
                continue;
            value = r_u32(faces + 4);
        }
        if (value == second || r_u32(faces + 8) == second || r_u32(faces + 12) == second || r_u32(faces + 16) == second)
        {
            if (index != skip)
                return index;
        }
    }
    return -1;
}

sint32 palette_save_all(void)
{
    uint32 offset;
    uint32 code;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8001558C, "SLUS_005.43");
    for (offset = 0; offset < 32 * 0x34; offset += 0x34)
    {
        code = r_u16(0x800521A8 + offset);
        rectangle.w = 16;
        rectangle.h = 1;
        rectangle.x = (sint16)((code & 0x3F) << 4);
        rectangle.y = (sint16)(code >> 6);
        StoreImage(&rectangle, (uint32 *)psx_addr(0x800521AC + offset, 32));
        DrawSync(0);
    }
    return 0;
}





sint32 message_init(void)
{
    uint32 offset;
    FUNCTION_MARKER(0x80014FB0, "SLUS_005.43");
    w_u16(0x80031124, 0);
    w_u16(0x80031126, 0);
    w_u16(0x80031128, 0);
    for (offset = 0; offset < 4 * 0x120; offset += 0x120)
    {
        sprintf((char *)psx_addr(0x80042440 + offset, 0x10C), " ");
        w_u32(0x8004254C + offset, 0xFF8020);
        w_u16(0x80042554 + offset, 0);
        w_u16(0x80042550 + offset, 0);
        w_u16(0x80042552 + offset, 0);
    }
    return 0;
}

void scene_present_fade(void)
{
    uint32 owner;
    uint32 packet;
    uint32 tile;
    uint32 ot;
    uint16 page;
    FUNCTION_MARKER(0x80012BB4, "SLUS_005.43");
    owner = r_u32(0x8004608C);
    PutDrawEnv((DRAWENV *)psx_addr(owner, sizeof(DRAWENV)));
    owner = r_u32(0x8004608C);
    PutDispEnv((DISPENV *)psx_addr(owner + 92, sizeof(DISPENV)));
    packet = r_u32(0x80040690);
    page = GetTPage(0, 3, 0, 0);
    SetDrawMode((DR_MODE *)psx_addr(packet, sizeof(DR_MODE)), 1, 1, page, 0);
    owner = r_u32(0x8004608C);
    AddPrim(psx_addr(owner + 0x45A0, 4), psx_addr(packet, 4));
    packet += 12;
    w_u32(0x80040690, packet);
    tile = r_u32(0x80040690);
    w_u32(0x80040690, r_u32(0x80040690) + 16);
    SetTile((TILE *)psx_addr(tile, sizeof(TILE)));
    w_u8(tile + 4, 32);
    w_u8(tile + 5, 32);
    w_u8(tile + 6, 32);
    w_u16(tile + 8, 0);
    w_u16(tile + 10, 0);
    w_u16(tile + 12, 320);
    w_u16(tile + 14, 256);
    w_u8(tile + 7, r_u8(tile + 7) | 2);
    owner = r_u32(0x8004608C);
    AddPrim(psx_addr(owner + 0x45A4, 4), psx_addr(tile, 4));
    owner = r_u32(0x80042170);
    w_u8(owner + 24, 0);
    owner = r_u32(0x80042170);
    w_u8(owner + 0x45F4 + 24, 0);
    packet = r_u32(0x80040690);
    page = GetTPage(0, 2, 0, 0);
    SetDrawMode((DR_MODE *)psx_addr(packet, sizeof(DR_MODE)), 1, 1, page, 0);
    owner = r_u32(0x8004608C);
    AddPrim(psx_addr(owner + 0x45A8, 4), psx_addr(packet, 4));
    packet += 12;
    w_u32(0x80040690, packet);
    ot = (r_u32(0x80034D78) << 2) + 112;
    owner = r_u32(0x8004608C);
    DrawOTag((uint32 *)psx_addr(ot + owner, 4));
}











void texture_load_status(void)
{
    uint32 size;
    uint32 buffer;
    TEX_INFO info;
    FUNCTION_MARKER(0x80012188, "SLUS_005.43");
    size = disc_file_size("LOADTEXT.TIM");
    buffer = heap_alloc_back(size);
    resource_load_into("LOADTEXT.TIM", buffer);
    texture_read_info(buffer + 4, &info);
    info.pixel.x = 320;
    info.pixel.y = 32;
    texture_upload(buffer, &info, 1);
    w_u32(0x80041EF8, info.pixel.x);
    w_u32(0x80041F20, info.pixel.y);
    w_u32(0x8003FE78, (r_u32(0x80041EF8) & 0x3F) << 2);
    w_u32(0x80040684, r_u32(0x80041F20) & 255);
    w_u32(0x80040680, ((uint32)(uint16)info.pixel.w << 2) + r_u32(0x8003FE78) - 1);
    w_u32(0x80040688, (uint16)info.pixel.h + r_u32(0x80040684) - 1);
    info.clut.x = 336;
    info.clut.y = 0;
    texture_upload(buffer, &info, 0);
    w_u32(0x80040F70, info.clut.x);
    w_u32(0x80040F74, info.clut.y);
    heap_free(buffer);
}

uint32 render_insert_primitive(sint32 depth, uint32 packet)
{
    uint32 base;
    uint32 slot;
    FUNCTION_MARKER(0x8002F0BC, "SLUS_005.43");
    base = r_u32(0x800421AC);
    if (depth < 0x4000)
    {
        if (depth < 0)
            depth = 0;
        slot = base + (((uint32)depth >> 6) + 64) * 4;
    }
    else
        slot = base + ((((uint32)depth & 0x3FFFFE) >> 11) + 320) * 4;
    AddPrim(psx_addr(slot, 4), psx_addr(packet, 4));
    return r_u32(slot);
}







void scene_status_disabled(void)
{
    FUNCTION_MARKER(0x8001231C, "SLUS_005.43");
    /* Original entry jumps over the entire drawing block */
}





void gte_save_data(uint32 destination)
{
    uint32 index;
    FUNCTION_MARKER(0x8001DF64, "SLUS_005.43");
    for (index = 0; index < 32; ++index)
        w_u32(destination + index * 4, xport_gte_read_data(index));
}

void gte_restore_data(uint32 source)
{
    uint32 index;
    FUNCTION_MARKER(0x8001E048, "SLUS_005.43");
    for (index = 0; index < 32; ++index)
        xport_gte_write_data(index, r_u32(source + index * 4));
}

uint32 render_swap_buffers(void)
{
    uint32 owner;
    uint32 base;
    uint32 packet;
    FUNCTION_MARKER(0x800127C0, "SLUS_005.43");
    scene_loading.buffer_phase = (uint32)(scene_loading.buffer_phase ^ 1);
    base = r_u32(0x80042170);
    owner = r_u32(0x8004608C);
    if (owner == r_u32(0x80042170))
        base += 0x45F4;
    w_u32(0x8004608C, base);
    owner = r_u32(0x8004608C);
    ClearOTagR((uint32 *)psx_addr(owner + 112, 4448 * 4), 4448);
    w_u32(0x80034D78, 4447);
    w_u32(0x800520FC, 0xFFFFFFFF);
    w_u32(0x800421AC, r_u32(0x8004608C) + 116);
    owner = r_u32(0x8004608C);
    w_u32(0x80040690, r_u32(owner + 0x45F0));
    packet = r_u32(0x80040690);
    w_u32(0x8004217C, packet);
    return packet;
}



void render_init_lights(void)
{
    MATRIX light = {0};
    FUNCTION_MARKER(0x8001206C, "SLUS_005.43");
    light.m[0][0] = 4096;
    light.m[1][0] = 0;
    light.m[2][0] = 0;
    light.m[0][1] = 0;
    light.m[1][1] = 4096;
    light.m[2][1] = 0;
    light.m[0][2] = 0;
    light.m[1][2] = 0;
    light.m[2][2] = 4096;
    SetLightMatrix(&light);
    render_set_clear_color(0, 0, 0);
    SetBackColor(48, 48, 48);
    light_set_color(0, 192, 64, 0);
    light_set_direction(0, 4096, 0, 0);
    light_set_color(1, 192, 64, 0);
    light_set_direction(1, 0, 4096, 0);
    light_set_color(2, 192, 64, 0);
    light_set_direction(2, 0, 0, 4096);
}

void render_present_frame(void)
{
    uint32 owner;
    uint32 mode_packet;
    uint32 tile;
    uint32 color;
    uint32 value;
    uint32 ot;
    uint16 page;
    FUNCTION_MARKER(0x800128B0, "SLUS_005.43");
    owner = r_u32(0x8004608C);
    PutDrawEnv((DRAWENV *)psx_addr(owner, sizeof(DRAWENV)));
    owner = r_u32(0x8004608C);
    PutDispEnv((DISPENV *)psx_addr(owner + 92, sizeof(DISPENV)));
    mode_packet = r_u32(0x80040690);
    page = GetTPage(0, 3, 0, 0);
    SetDrawMode((DR_MODE *)psx_addr(mode_packet, sizeof(DR_MODE)), 1, 1, page, 0);
    owner = r_u32(0x8004608C);
    AddPrim(psx_addr(owner + 0x45A0, 4), psx_addr(mode_packet, 4));
    mode_packet += 12;
    w_u32(0x80040690, mode_packet);
    if ((sint32)scene_loading.fade > 0)
    {
        tile = r_u32(0x80040690);
        w_u32(0x80040690, r_u32(0x80040690) + 64);
        value = scene_loading.fade;
        color = (value << 8) + scene_loading.fade;
        color += scene_loading.fade << 16;
        w_u32(tile + 4, color);
        w_u16(tile + 8, 0);
        w_u16(tile + 10, 0);
        w_u16(tile + 12, 320);
        w_u16(tile + 14, video_standard ? 256 : 240);
        SetTile((TILE *)psx_addr(tile, sizeof(TILE)));
        owner = r_u32(0x8004608C);
        AddPrim(psx_addr(owner + 112, 4), psx_addr(tile, 4));
        SetSemiTrans((TILE *)psx_addr(tile, sizeof(TILE)), 1);
        mode_packet = r_u32(0x80040690);
        page = GetTPage(0, 2, 0, 0);
        SetDrawMode((DR_MODE *)psx_addr(mode_packet, sizeof(DR_MODE)), 1, 1, page, 0);
        owner = r_u32(0x8004608C);
        AddPrim(psx_addr(owner + 112, 4), psx_addr(mode_packet, 4));
        mode_packet += 12;
        w_u32(0x80040690, mode_packet);
        scene_loading.fade = (uint32)(scene_loading.fade + 5);
        if ((sint32)scene_loading.fade >= 256)
        {
            scene_loading.updates = (uint32)(3000);
            scene_loading.fade = (uint32)(255);
        }
    }
    value = r_u32(0x80034D78);
    owner = r_u32(0x8004608C);
    ot = (value << 2) + 112 + owner;
    DrawOTag((uint32 *)psx_addr(ot, 4));
}
