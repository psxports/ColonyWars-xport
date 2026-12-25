#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

SCENE_LOADING scene_loading;
PsxInterruptCallback scene_loading_callback;

const SCENE_LOADING scene_loading_defaults = {
    0, 0, 0, 0, 0,
    0, 0x12345678u, 64u, 0,
    0, 20u, 45u,
    {0, 0, 8000, 0},
    {0, 0, 0, 0},
    0, 0, NULL
};

const sint16 loading_light_colors[3][3] = {
    {96, 0, 0}, {0, 0, 224}, {0, 0, 224}
};

typedef struct MOD_HEADER
{
    uint32 vertex_address, vertex_count;
    uint32 normal_address, normal_data;
    uint32 face_address, face_count;
    uint32 triangles, quads;
    uint32 triangle_address, quad_address;
    uint32 unused[3];
} MOD_HEADER;

typedef struct MOD_FACE
{
    uint32 corners, vertex[4], normal;
    uint16 clut, page;
    UV uv[4];
    uint32 color;
    sint16 neighbor[4];
    SVECTOR center;
    uint32 trailing_word;
} MOD_FACE;

typedef char mod_layout_check[
    sizeof(MOD_HEADER) == 52 && offsetof(MOD_HEADER, face_count) == 20 &&
    sizeof(SVECTOR) == 8 && sizeof(MOD_FACE) == 60 &&
    offsetof(MOD_FACE, vertex) == 4 && offsetof(MOD_FACE, normal) == 20 ? 1 : -1];

static const char *const loading_ship_names[] = {
    "LVAMPIRE", "LANGEL", "LHYDRA", "LCHIMERA", "LDEMON",
    "LECLIPSE", "NTHUNDER", "PDRONEA", "PDRONEB", "PDRONEC"
};

static void mesh_rebuild_normals(const SVECTOR *vertices, const MOD_FACE *faces, uint32 count,
    uint32 destination_faces, uint32 normals)
{
    VECTOR first = {0};
    VECTOR second = {0};
    uint32 index;
    FUNCTION_MARKER(0x80016930, "SLUS_005.43");
    for (index = 0; index < count; ++index)
    {
        const MOD_FACE *face = &faces[index];
        const SVECTOR *a = &vertices[face->vertex[0]];
        const SVECTOR *b = &vertices[face->vertex[1]];
        const SVECTOR *c = &vertices[face->vertex[2]];
        uint32 destination = normals + index * 8;
        w_u32(destination_faces + index * 60 + 20, index);
        first.vx = a->vx - b->vx;
        first.vy = a->vy - b->vy;
        first.vz = a->vz - b->vz;
        second.vx = a->vx - c->vx;
        second.vy = a->vy - c->vy;
        second.vz = a->vz - c->vz;
        vector_normalize(&first, &first);
        vector_normalize(&second, &second);
        OuterProduct12(&first, &second, &first);
        vector_normalize(&first, &first);
        w_u16(destination, 0 - (uint32)first.vx);
        w_u16(destination + 2, 0 - (uint32)first.vy);
        w_u16(destination + 4, 0 - (uint32)first.vz);
    }
}

static void texture_load_page(uint32 page, const char *name)
{
    uint32 reservation;
    uint32 *pixels;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x80016B50, "SLUS_005.43");
    reservation = heap_alloc_back(0x20000);
    pixels = malloc(0x20000);
    if (!reservation || !pixels || resource_load_into_native(name, pixels, 0x20000) < 64 * 256 * 2)
        abort();
    rectangle.w = 64;
    rectangle.x = (sint16)((page & 15) << 6);
    rectangle.y = (sint16)(((page & 31) >= 16) << 8);
    rectangle.h = 256;
    LoadImagePSX(&rectangle, pixels);
    DrawSync(0);
    free(pixels);
    heap_free(reservation);
}

static uint32 model_load_bundle(const char *name, uint32 page, uint32 clut_x)
{
    char path[256];
    uint32 palette[256];
    PSX_RECT rectangle;
    MOD_HEADER *file;
    const SVECTOR *vertices;
    const MOD_FACE *faces;
    uint32 word;
    uint32 file_size, reservation, mesh;
    uint32 vertex_count, face_count, triangles, quads;
    uint32 destination_faces, destination_vertices, normals;
    uint32 index, component;
    FUNCTION_MARKER(0x80016BEC, "SLUS_005.43");
    sprintf(path, "%s.TPG", name);
    texture_load_page(page, path);
    sprintf(path, "%s.CLT", name);
    if (resource_load_into_native(path, palette, sizeof(palette)) != sizeof(palette))
        abort();
    rectangle.y = 224;
    rectangle.w = 16;
    rectangle.x = (sint16)clut_x;
    rectangle.h = 32;
    LoadImagePSX(&rectangle, palette);
    DrawSync(0);
    sprintf(path, "%s.MOD", name);
    file_size = disc_file_size(path);
    if (file_size < sizeof(*file) || file_size > 0x7FFFFFFC)
        abort();
    reservation = heap_alloc_back(file_size);
    if (!reservation)
        abort();
    file = malloc(file_size);
    if (!file || resource_load_into_native(path, file, file_size) != file_size)
        abort();

    face_count = file->face_count;
    triangles = file->triangles;
    quads = file->quads;
    vertex_count = file->vertex_count;
    if (52 + (uint64)vertex_count * 8 + (uint64)face_count * 68 > file_size ||
        triangles > face_count || quads != face_count - triangles)
        abort();
    vertices = (const SVECTOR *)(file + 1);
    faces = (const MOD_FACE *)(vertices + vertex_count + face_count);
    for (index = 0; index < face_count; ++index)
    {
        uint32 corners = index < triangles ? 3 : 4;
        for (component = 0; component < corners; ++component)
        {
            if (faces[index].vertex[component] >= vertex_count)
                abort();
        }
    }

    mesh = heap_alloc_back(52);
    if (!mesh)
        abort();
    w_u32(mesh + 20, face_count);
    w_u32(mesh + 12, file->normal_data);
    w_u32(mesh + 24, triangles);
    w_u32(mesh + 28, quads);
    w_u32(mesh + 4, vertex_count);
    destination_faces = heap_alloc_back(face_count * 60);
    if (!destination_faces)
        abort();
    w_u32(mesh + 16, destination_faces);
    destination_vertices = heap_alloc_back(vertex_count * 8);
    if (!destination_vertices)
        abort();
    w_u32(mesh, destination_vertices);
    normals = heap_alloc_back(face_count * 8);
    if (!normals)
        abort();
    w_u32(mesh + 8, normals);
    for (index = 0; index < vertex_count * 8; index += 4)
    {
        memcpy(&word, (const uint8 *)vertices + index, sizeof(word));
        w_u32(destination_vertices + index, word);
    }
    for (index = 0; index < face_count * 60; index += 4)
    {
        memcpy(&word, (const uint8 *)faces + index, sizeof(word));
        w_u32(destination_faces + index, word);
    }
    w_u32(mesh + 32, destination_faces);
    w_u32(mesh + 36, destination_faces + triangles * 60);
    heap_free(reservation);
    mesh_rebuild_normals(vertices, faces, face_count, destination_faces, normals);
    free(file);
    return mesh;
}

sint32 level_load_callback(sint32 mode)
{
    uint32 owner;
    uint32 base;
    uint32 model;
    uint32 index;
    uint32 random;
    FUNCTION_MARKER(0x800149BC, "SLUS_005.43");
    SetDispMask(0);
    render_set_width(320);
    render_set_clear_color(0, 0, 0);
    SetDispMask(0);
    scene_loading.fade = (uint32)(0);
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
    base = r_u32(0x8004608C);
    w_u32(0x80040690, r_u32(base + 0x45F0));
    w_u32(0x8004217C, r_u32(0x80040690));
    render_present_frame();
    render_swap_buffers();
    render_present_frame();
    render_swap_buffers();
    sound_init_loops();
    if (!mode)
    {
        model = model_load_bundle("HANGAR", 6, 464);
        scene_loading.hangar_bundle = model;
        index = (uint32)(sint32)(sint16)mission_options.loading_model;
        if (index >= sizeof(loading_ship_names) / sizeof(loading_ship_names[0]))
            abort();
        model = model_load_bundle(loading_ship_names[index], 5, 448);
        scene_loading.ship_bundle = model;
        camera_reset_follow();
        camera_set_target(0x80034DE0);
        camera_set_follow_distance(50000, 0);
        r_u32(0x80040C94);
        camera_update_modes();
        camera_set_position_native(&scene_loading.camera_position);
        object_init(0x80034DE0);
        object_init(0x80040798);
        w_u32(0x80034E44, scene_loading.ship_bundle);
        w_u32(0x80034E18, 0x8001690C);
        w_u32(0x80034E64, 0xFFFFFFFB);
        w_u32(0x80034DE8, 0);
        w_u32(0x80034DEC, 2500);
        w_u32(0x80034DF0, 0);
        w_u32(0x800407FC, scene_loading.hangar_bundle);
        w_u32(0x800407D0, 0x8001690C);
        w_u32(0x8004081C, 0xFFFFFFFF);
        w_u32(0x800407A0, 0);
        w_u32(0x800407A4, 500);
        w_u32(0x800407A8, 0);
        scene_loading.forward_step = (uint32)(0);
        scene_loading.descent_step = (uint32)(20);
        scene_loading.shake_strength = (uint32)(45);
        render_set_semi_trans(0);
        render_init_lights();
        scene_start_hangar();
        scene_loading.active = (uint32)(1);
    }
    else if (mode == 10)
    {
        index = (uint32)(sint32)(sint16)mission_options.loading_model;
        if (index >= sizeof(loading_ship_names) / sizeof(loading_ship_names[0]))
            abort();
        model = model_load_bundle(loading_ship_names[index], 5, 448);
        scene_loading.ship_bundle = model;
        camera_reset_follow();
        camera_set_target(0x80034DE0);
        camera_set_follow_distance(50000, 0);
        r_u32(0x80040C94);
        camera_update_modes();
        camera_set_position_native(&scene_loading.camera_position);
        object_init(0x80034DE0);
        w_u32(0x80034E44, scene_loading.ship_bundle);
        w_u32(0x80034E18, 0x8001690C);
        w_u32(0x80034E64, 0xFFFFFFFD);
        scene_loading.star_projection = &projection_workspace;
        for (index = 0; index < LOADING_STAR_COUNT; ++index)
        {
            random = randPSX();
            scene_loading.star_projection->stars[index].x = (uint16)((random & 0x3FFF) - 0x2000);
            random = randPSX();
            scene_loading.star_projection->stars[index].y = (uint16)((random & 0x1FFF) - 2048);
            random = randPSX();
            scene_loading.star_projection->stars[index].z = (uint16)((random & 0x3FFF) - 0x2000);
        }
        camera_set_target(0x80034DE0);
        render_init_lights();
        scene_start_stars();
        scene_loading.active = (uint32)(1);
    }
#ifndef NDEBUG
    return printf("LOAD_CALLBACK : callback started\n");
#else
    return 33;
#endif
}

void scene_suspend_loading(void)
{
    FUNCTION_MARKER(0x80014EC0, "SLUS_005.43");
    if (!scene_loading.active)
        return;
    psx_bios_vsync_callback(NULL);
    sound_set_voice_volume(sound_hangar.voice[1], 0);
    sound_set_voice_volume(sound_hangar.voice[0], 0);
    sound_set_voice_volume(sound_hangar.voice[2], 0);
    sound_tick();
    sound_tick();
    sound_tick();
    sound_tick();
}

PsxInterruptCallback scene_resume_loading(void)
{
    FUNCTION_MARKER(0x80014F64, "SLUS_005.43");
    if (!scene_loading.active)
        return NULL;
    return psx_bios_vsync_callback(scene_loading_callback);
}

sint32 scene_stop_loading(void)
{
    FUNCTION_MARKER(0x80012E44, "SLUS_005.43");
    if (!scene_loading.active)
        return 0;
    game_wait_hangar_departure();
    scene_loading.fade = (uint32)(1);
    while ((sint32)scene_loading.updates < 3000)
    {
        VSync(0);
    }
    SetDispMask(0);
    sound_stop_loops();
    psx_bios_vsync_callback(NULL);
    VSync(0);
    DrawSync(0);
    scene_loading.active = (uint32)(0);
    scene_free_resources();
#ifndef NDEBUG
    return printf("LOAD_CALLBACK : stopped\n");
#else
    return 24;
#endif
}

void scene_free_resources(void)
{
    FUNCTION_MARKER(0x80012F0C, "SLUS_005.43");
    resource_free_bundle(scene_loading.ship_bundle);
    if (scene_loading_callback == scene_hangar_frame)
        resource_free_bundle(scene_loading.hangar_bundle);
}

void scene_stars_update(void)
{
    uint32 fade;
    uint32 product;
    uint32 phase;
    uint32 value;
    uint32 index;
    uint32 band;
    uint32 segment;
    uint32 camera;
    uint32 packet;
    uint32 color;
    uint32 depth;
    sint32 projected_depth;
    sint32 projection;
    sint32 flags;
    SVECTOR point = {0};
    FUNCTION_MARKER(0x80013A48, "SLUS_005.43");
    if ((sint32)scene_loading.updates >= 4 && (sint32)scene_loading.updates < 6)
        SetDispMask(1);
    sound_hangar.volume[0] = (uint32)((sint16)audio_settings.effects >> 2);
    sound_hangar.volume[2] = (uint32)((sint16)audio_settings.effects >> 2);
    sound_hangar.volume[1] = (uint32)(0);
    sound_hangar.pitch[1] = (uint32)(64);
    sound_hangar.pitch[0] = (uint32)(64);
    fade = 255 - scene_loading.fade;
    product = sound_hangar.volume[0] * fade;
    sound_set_voice_volume(sound_hangar.voice[0], (product >> 8) & 255);
    product = sound_hangar.volume[2] * fade;
    sound_set_voice_volume(sound_hangar.voice[2], (product >> 8) & 255);
    product = sound_hangar.volume[1] * fade;
    sound_set_voice_volume(sound_hangar.voice[1], (product >> 8) & 255);
    sound_set_voice_pitch(sound_hangar.voice[0], sound_hangar.pitch[0]);
    sound_set_voice_pitch(sound_hangar.voice[2], sound_hangar.pitch[1]);
    sound_tick();
    scene_loading.angles.vx = (sint16)(0);
    scene_loading.angles.vy = (sint16)(0);
    scene_loading.angles.vz = (sint16)(0);
    RotMatrixYXZ(&scene_loading.angles, (MATRIX *)psx_addr(0x80034EFC, sizeof(MATRIX)));
    phase = scene_loading.phase << 2;
    value = (uint32)rsin((sint32)phase >> 2) << 6;
    w_u32(0x80034DE8, (sint32)value >> 12);
    value = (uint32)rcos((sint32)phase >> 1) << 6;
    w_u32(0x80034DE8, r_u32(0x80034DE8) + (uint32)((sint32)value >> 12));
    value = (uint32)rcos((sint32)phase >> 2) << 6;
    w_u32(0x80034DEC, (sint32)value >> 12);
    value = (uint32)rsin((sint32)phase) << 6;
    w_u32(0x80034DEC, r_u32(0x80034DEC) - (uint32)((sint32)value >> 12));
    value = (uint32)rsin((sint32)phase >> 1) << 6;
    w_u32(0x80034DF0, (sint32)value >> 12);
    value = (uint32)rcos((sint32)phase) << 6;
    w_u32(0x80034DF0, r_u32(0x80034DF0) - (uint32)((sint32)value >> 12));
    value = (uint32)rsin((sint32)scene_loading.phase) * 5000;
    scene_loading.camera_position.vx = (sint32)((sint32)value >> 12);
    value = (uint32)rcos((sint32)scene_loading.phase) * 6500;
    scene_loading.camera_position.vz = (sint32)((sint32)value >> 12);
    scene_loading.camera_position.vy = (sint32)(-3000);
    scene_loading.phase = (uint32)(scene_loading.phase + 15);
    camera_set_position_native(&scene_loading.camera_position);
    camera_set_up(0, (uint32)-4096, 0);
    r_u32(0x80040C94);
    camera_update_modes();
    object_draw_transformed(0x80034DE0);
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    for (index = 0; index < LOADING_STAR_COUNT; ++index)
    {
        band = index >> 6;
        depth = 0;
        for (segment = 0; segment < 2; ++segment)
        {
            camera = r_u32(0x80040C94);
            value = (uint32)(r_s32(camera + 8) >> 2);
            point.vx = (sint16)(scene_loading.star_projection->stars[index].x - value);
            camera = r_u32(0x80040C94);
            value = (uint32)(r_s32(camera + 12) >> 2);
            point.vy = (sint16)(scene_loading.star_projection->stars[index].y - value);
            if (!segment)
            {
                camera = r_u32(0x80040C94);
                value = (uint32)(r_s32(camera + 16) >> 2);
                point.vz = (sint16)(scene_loading.star_projection->stars[index].z - value);
            }
            else
            {
                value = scene_loading.star_projection->stars[index].z + (1024 >> band);
                camera = r_u32(0x80040C94);
                point.vz = (sint16)(value - (uint32)(r_s32(camera + 16) >> 2));
            }
            projected_depth = RotTransPers(&point, &geometry_workspace.screen[segment], &projection, &flags);
            depth = (uint32)projected_depth;
            if (segment)
                depth <<= band;
            if ((sint32)depth <= 0)
                break;
        }
        if ((sint32)depth > 0)
        {
            color = depth >> 9;
            if (color >= 256)
                color = 255;
            color = 255 - color;
            color = (color << 8) + color + (color << 16);
            packet = r_u32(0x80040690);
            w_u32(packet + 4, color);
            packet = r_u32(0x80040690);
            w_u32(packet + 12, 0);
            packet = r_u32(0x80040690);
            w_u16(packet + 8, (uint16)geometry_workspace.points[0].x);
            packet = r_u32(0x80040690);
            w_u16(packet + 10, (uint16)geometry_workspace.points[0].y);
            packet = r_u32(0x80040690);
            w_u16(packet + 16, (uint16)geometry_workspace.points[1].x);
            packet = r_u32(0x80040690);
            w_u16(packet + 18, (uint16)geometry_workspace.points[1].y);
            packet = r_u32(0x80040690);
            setLineG2((LINE_G2 *)psx_addr(packet, sizeof(LINE_G2)));
            packet = r_u32(0x80040690);
            SetSemiTrans((LINE_G2 *)psx_addr(packet, sizeof(LINE_G2)), 1);
            render_insert_primitive((sint32)(depth << 4), r_u32(0x80040690));
            w_u32(0x80040690, r_u32(0x80040690) + 20);
        }
        scene_loading.star_projection->stars[index].z = (uint16)(scene_loading.star_projection->stars[index].z - (512 >> band));
        if ((sint16)scene_loading.star_projection->stars[index].z < -8192)
        {
            scene_loading.star_projection->stars[index].z = (uint16)(scene_loading.star_projection->stars[index].z + 0x4000);
        }
    }
}

uint32 scene_hangar_update(void)
{
    uint32 fade;
    uint32 product;
    uint32 intensity;
    uint32 red;
    uint32 green;
    uint32 blue;
    uint32 sine;
    uint32 cosine;
    FUNCTION_MARKER(0x80012F6C, "SLUS_005.43");
    if ((sint32)sound_hangar.pitch[1] < 256)
        sound_hangar.pitch[1] = (uint32)(sound_hangar.pitch[1] + 2);
    else if ((sint32)sound_hangar.pitch[0] < 128 && (scene_loading.updates & 1))
        sound_hangar.pitch[0] = (uint32)(sound_hangar.pitch[0] + 1);
    if ((sint32)sound_hangar.volume[1] > 0)
        sound_hangar.volume[1] = (uint32)(sound_hangar.volume[1] - 1);
    fade = 255 - scene_loading.fade;
    product = sound_hangar.volume[1] * fade;
    sound_set_voice_volume(sound_hangar.voice[1], (product >> 8) & 255);
    product = sound_hangar.volume[0] * fade;
    sound_set_voice_volume(sound_hangar.voice[0], (product >> 8) & 255);
    product = sound_hangar.volume[2] * fade;
    sound_set_voice_volume(sound_hangar.voice[2], (product >> 8) & 255);
    sound_set_voice_pitch(sound_hangar.voice[0], sound_hangar.pitch[0]);
    sound_set_voice_pitch(sound_hangar.voice[2], sound_hangar.pitch[1]);
    sound_tick();
    if ((sint32)scene_loading.updates >= 4 && (sint32)scene_loading.updates < 6)
        SetDispMask(1);
    scene_loading.phase = (uint32)(scene_loading.phase + 256);
    if (scene_loading.camera_position.vx > 0)
    {
        red = loading_light_colors[0][0];
        green = loading_light_colors[0][1];
        blue = loading_light_colors[0][2];
        light_set_color(0, red, green, blue);
        sine = (uint32)rsin((sint32)scene_loading.phase) << 12;
        sine = (uint32)((sint32)sine >> 12);
        cosine = (uint32)rcos((sint32)scene_loading.phase) << 12;
        cosine = (uint32)((sint32)cosine >> 12);
        light_set_direction(0, sine, 0, cosine);
        intensity = 255 - (scene_loading.light_phase << 1);
        if ((sint32)intensity < 0)
            intensity = 0;
        scene_loading.light_phase = (uint32)((scene_loading.light_phase + 10) & 0x1FF);
        product = (uint32)loading_light_colors[1][0] * intensity;
        red = (uint32)((sint32)product >> 8);
        product = (uint32)loading_light_colors[1][1] * intensity;
        green = (uint32)((sint32)product >> 8);
        product = (uint32)loading_light_colors[1][2] * intensity;
        blue = (uint32)((sint32)product >> 8);
        light_set_color(1, red, green, blue);
        light_set_direction(1, 0, 4096, 0);
        intensity = 0;
        product = (uint32)loading_light_colors[2][0] * intensity;
        red = (uint32)((sint32)product >> 8);
        product = (uint32)loading_light_colors[2][1] * intensity;
        green = (uint32)((sint32)product >> 8);
        product = (uint32)loading_light_colors[2][2] * intensity;
        blue = (uint32)((sint32)product >> 8);
        light_set_color(2, red, green, blue);
        light_set_direction(2, 0, 0, 4096);
    }
    else
    {
        light_set_color(0, 0, 0, 0);
        light_set_direction(0, 4096, 0, 0);
        light_set_color(1, 0, 0, 0);
        light_set_direction(1, 0, 4096, 0);
        light_set_color(2, 0, 0, 0);
        light_set_direction(2, 0, 0, 4096);
    }
    cosine = (uint32)rcos((sint32)scene_loading.phase >> 2);
    product = cosine * scene_loading.shake_strength;
    scene_loading.angles.vx = (sint16)((sint32)product >> 12);
    scene_loading.angles.vy = (sint16)(0);
    sine = (uint32)rsin((sint32)scene_loading.phase >> 3);
    product = sine * scene_loading.shake_strength;
    scene_loading.angles.vz = (sint16)((sint32)product >> 12);
    RotMatrixYXZ(&scene_loading.angles, (MATRIX *)psx_addr(0x80034EFC, sizeof(MATRIX)));
    scene_loading.angles.vx = (sint16)(0);
    scene_loading.angles.vy = (sint16)(-1024);
    scene_loading.angles.vz = (sint16)(0);
    RotMatrixYXZ(&scene_loading.angles, (MATRIX *)psx_addr(0x800408B4, sizeof(MATRIX)));
    if (r_s32(0x800407A4) < r_s32(0x80034DEC))
    {
        camera_set_target(0x80040798);
        scene_loading.camera_position.vx = (sint32)(2000);
        scene_loading.camera_position.vy = (sint32)(-1250);
        scene_loading.camera_position.vz = (sint32)(1000);
    }
    else
    {
        camera_set_target(0x80034DE0);
        if (scene_loading.camera_position.vx > 0)
        {
            scene_loading.camera_position.vx = (sint32)((uint32)scene_loading.camera_position.vx - 10);
            if (scene_loading.updates & 1)
                scene_loading.camera_position.vy = (sint32)((uint32)scene_loading.camera_position.vy + 1);
            product = (uint32)((sint32)scene_loading.forward_step >> 2);
            scene_loading.camera_position.vz = (sint32)((uint32)scene_loading.camera_position.vz + product);
        }
        else
        {
            w_u32(0x80034DF0, r_u32(0x80034DF0) + 50);
            product = (uint32)scene_loading.camera_position.vz + 45;
            scene_loading.camera_position.vz = (sint32)(product + scene_loading.forward_step);
            if ((sint32)scene_loading.shake_strength > 0)
                scene_loading.shake_strength = (uint32)(scene_loading.shake_strength - 1);
            if (scene_loading.camera_position.vz < r_s32(0x80034DF0))
                scene_loading.camera_position.vz = (sint32)((uint32)scene_loading.camera_position.vz + 4);
            if (scene_loading.camera_position.vy < r_s32(0x80034DEC))
                scene_loading.camera_position.vy = (sint32)((uint32)scene_loading.camera_position.vy + 1);
        }
    }
    w_u32(0x80034DF0, r_u32(0x80034DF0) + scene_loading.forward_step);
    w_u32(0x80034DEC, r_u32(0x80034DEC) - scene_loading.descent_step);
    if (r_s32(0x80034DEC) < -500)
    {
        if ((sint32)scene_loading.descent_step > 0)
            scene_loading.descent_step = (uint32)(scene_loading.descent_step - 1);
        if (!(scene_loading.updates & 3))
            scene_loading.forward_step = (uint32)(scene_loading.forward_step + 1);
    }
    camera_enable_flag20();
    camera_set_up(0, (uint32)-4096, 0);
    r_u32(0x80040C94);
    camera_update_modes();
    camera_set_position_native(&scene_loading.camera_position);
    if ((sint32)scene_loading.updates < 400)
        object_draw_transformed(0x80040798);
    return object_draw_transformed(0x80034DE0);
}

void scene_hangar_draw(void)
{
    uint32 index;
    uint32 value;
    uint32 next;
    uint32 color;
    uint32 packet;
    uint32 owner;
    SVECTOR point = {0};
    sint32 screen;
    sint32 projection;
    sint32 flags;
    FUNCTION_MARKER(0x800137D8, "SLUS_005.43");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    scene_loading.star_seed = (uint32)(0x56785678);
    for (index = 0; index < 175; ++index)
    {
        value = scene_loading.star_seed >> 1;
        next = value ^ (scene_loading.star_seed << 3);
        scene_loading.star_seed = (uint32)(next);
        point.vx = (sint16)((next & 0x7FF) - 1024);
        value = scene_loading.star_seed >> 1;
        next = value ^ (scene_loading.star_seed << 3);
        scene_loading.star_seed = (uint32)(next);
        value = (next & 0x3FF) - 512;
        point.vy = (sint16)(((value << 1) + value) >> 1);
        value = scene_loading.star_seed >> 1;
        next = value ^ (scene_loading.star_seed << 3);
        scene_loading.star_seed = (uint32)(next);
        point.vz = (sint16)((next & 0x3FF) + 512);
        RotTransPers(&point, &screen, &projection, &flags);
        color = (index >> 2) + 32;
        color = (color << 8) + color + (color << 16);
        packet = r_u32(0x80040690);
        w_u32(packet + 4, color);
        packet = r_u32(0x80040690);
        w_u16(packet + 8, (uint32)screen);
        packet = r_u32(0x80040690);
        w_u16(packet + 10, (uint32)screen >> 16);
        packet = r_u32(0x80040690);
        SetTile1((TILE_1 *)psx_addr(packet, sizeof(TILE_1)));
        owner = r_u32(0x8004608C);
        packet = r_u32(0x80040690);
        AddPrim(psx_addr(owner + 0x45A0, 4), psx_addr(packet, 4));
        w_u32(0x80040690, r_u32(0x80040690) + 12);
    }
}

uint32 scene_stars_draw(void)
{
    uint32 packet;
    uint32 vertex;
    uint32 color;
    uint32 phase;
    FUNCTION_MARKER(0x80014354, "SLUS_005.43");
    packet = r_u32(0x80040690);
    w_u32(0x80040690, r_u32(0x80040690) + 36);
    for (vertex = 0; vertex < 4; ++vertex)
    {
        phase = scene_loading.phase + vertex * 333;
        color = (uint32)rsin((sint32)phase) << 5;
        w_u8(packet + 4 + vertex * 8, ((sint32)color >> 12) + 32);
        w_u8(packet + 5 + vertex * 8, 0);
        phase = scene_loading.phase + vertex * 333;
        color = (uint32)rcos((sint32)phase) << 5;
        w_u8(packet + 6 + vertex * 8, ((sint32)color >> 12) + 32);
    }
    w_u16(packet + 8, 0);
    w_u16(packet + 10, 0);
    w_u16(packet + 16, 320);
    w_u16(packet + 18, 0);
    w_u16(packet + 24, 0);
    w_u16(packet + 26, 256);
    w_u16(packet + 32, 320);
    w_u16(packet + 34, 256);
    SetPolyG4((POLY_G4 *)psx_addr(packet, sizeof(POLY_G4)));
    return render_insert_primitive(999999, packet);
}

void scene_hangar_frame(void)
{
    FUNCTION_MARKER(0x800145FC, "SLUS_005.43");
    scene_loading.field_phase = (uint32)(scene_loading.field_phase ^ 1);
    if (scene_loading.dispatching)
        return;
    scene_loading.dispatching = (uint32)(1);
    gte_save_data(0x80052100);
    if (scene_loading.field_phase)
        scene_hangar_draw();
    else
    {
        scene_loading.updates = (uint32)(scene_loading.updates + 1);
        render_present_frame();
        render_swap_buffers();
        scene_hangar_update();
    }
    scene_status_disabled();
    gte_restore_data(0x80052100);
    scene_loading.dispatching = (uint32)(0);
}

void scene_stars_frame(void)
{
    FUNCTION_MARKER(0x80014704, "SLUS_005.43");
    scene_loading.field_phase = (uint32)(scene_loading.field_phase ^ 1);
    if (scene_loading.dispatching)
        return;
    scene_loading.dispatching = (uint32)(1);
    gte_save_data(0x80052100);
    if (scene_loading.field_phase)
        scene_stars_draw();
    else
    {
        scene_loading.updates = (uint32)(scene_loading.updates + 1);
        render_present_frame();
        render_swap_buffers();
        scene_stars_update();
    }
    scene_status_disabled();
    gte_restore_data(0x80052100);
    scene_loading.dispatching = (uint32)(0);
}

PsxInterruptCallback scene_start_hangar(void)
{
    FUNCTION_MARKER(0x8001480C, "SLUS_005.43");
    w_u32(0x8004EB28, 0);
    scene_loading.dispatching = (uint32)(0);
    scene_loading.updates = (uint32)(0);
    scene_loading_callback = scene_hangar_frame;
    scene_loading.camera_position.vz = (sint32)(8000);
    sound_hangar.volume[0] = (uint32)((sint16)audio_settings.effects >> 1);
    sound_hangar.volume[2] = (uint32)((sint16)audio_settings.effects >> 1);
    sound_hangar.volume[1] = (uint32)((sint16)audio_settings.effects >> 1);
    sound_hangar.pitch[0] = (uint32)(64);
    sound_hangar.pitch[1] = (uint32)(64);
    return psx_bios_vsync_callback(scene_hangar_frame);
}

PsxInterruptCallback scene_start_stars(void)
{
    FUNCTION_MARKER(0x800148F0, "SLUS_005.43");
    w_u32(0x8004EB28, 0);
    scene_loading.dispatching = (uint32)(0);
    scene_loading.updates = (uint32)(0);
    scene_loading_callback = scene_stars_frame;
    scene_loading.camera_position.vz = (sint32)(8000);
    sound_hangar.volume[0] = (uint32)((sint16)audio_settings.effects >> 1);
    sound_hangar.volume[2] = (uint32)((sint16)audio_settings.effects >> 1);
    sound_hangar.volume[1] = (uint32)(0);
    sound_hangar.pitch[0] = (uint32)(64);
    sound_hangar.pitch[1] = (uint32)(64);
    return psx_bios_vsync_callback(scene_stars_frame);
}

void game_wait_hangar_departure(void)
{
    uint32 previous, current;
    uint32 minimum = video_standard ? 300 : 360;
    if (scene_loading_callback != scene_hangar_frame)
        return;
    previous = (uint32)pad_update(0);
    while ((sint32)scene_loading.updates < (sint32)minimum) {
        VSync(0);
        current = (uint32)pad_update(0);
        if ((current & ~previous & (0x40 | 0x800)) != 0)
            break;
        previous = current;
    }
}
