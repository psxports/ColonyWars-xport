#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static void scene_free_res(void);
static void scene_hangar_frame(void);
static void scene_start_hangar(void);
static void scene_start_stars(void);
static void game_wait_hangar_departure(void);

SCENE_LOADING scene_loading;
static sint32 loading_hangar;

const SCENE_LOADING scene_loading_defaults = {
    0,
    0,
    0,
    0,
    0,
    0,
    0x12345678,
    64,
    0,
    0,
    20,
    45,
    {0, 0, 8000, 0},
    {0, 0, 0, 0},
    {{0}, 0, NULL, NULL, {0}, 0, {0}, {0}},
    {{0}, 0, NULL, NULL, {0}, 0, {0}, {0}},
    NULL
};

static const sint16 loading_light_colors[3][3] = {
    {96, 0, 0  },
    {0,  0, 224},
    {0,  0, 224},
};

typedef struct MOD_HEADER
{
    uint32 vertex_address, vertex_count;
    uint32 n_address, n_data;
    uint32 face_address, face_count;
    uint32 triangles, quads;
    uint32 triangle_address, quad_address;
    uint32 unused[3];
} MOD_HEADER;

typedef char mod_layout_check[sizeof(MOD_HEADER) == 52 && offsetof(MOD_HEADER, face_count) == 20 && sizeof(SVECTOR) == 8 && sizeof(MOD_FACE) == 60 && offsetof(MOD_FACE, vertex) == 4 && offsetof(MOD_FACE, n_idx) == 20 ? 1 : -1];

static const char *const loading_ship_names[] = {"LVAMPIRE", "LANGEL", "LHYDRA", "LCHIMERA", "LDEMON", "LECLIPSE", "NTHUNDER", "PDRONEA", "PDRONEB", "PDRONEC"};

static void mesh_rebuild_face_n(MODEL_GEOMETRY *mesh)
{
    const SVECTOR *vertices = mesh->vertices;
    VECTOR edge_cross = {0};
    VECTOR edge_to_v0 = {0};
    uint32 face_idx;
    FUNCTION_MARKER(0x80016930, "SLUS_005.43");
    for (face_idx = 0; face_idx < mesh->face_count; ++face_idx)
    {
        MOD_FACE *face = &mesh->faces[face_idx];
        const SVECTOR *v0 = &vertices[face->vertex[0]];
        const SVECTOR *v1 = &vertices[face->vertex[1]];
        const SVECTOR *v2 = &vertices[face->vertex[2]];
        SVECTOR *n = &mesh->n_vectors[face_idx];
        face->n_idx = face_idx;
        edge_cross.vx = v0->vx - v1->vx;
        edge_cross.vy = v0->vy - v1->vy;
        edge_cross.vz = v0->vz - v1->vz;
        edge_to_v0.vx = v0->vx - v2->vx;
        edge_to_v0.vy = v0->vy - v2->vy;
        edge_to_v0.vz = v0->vz - v2->vz;
        vector_normalize(&edge_cross, &edge_cross);
        vector_normalize(&edge_to_v0, &edge_to_v0);
        OuterProduct12(&edge_cross, &edge_to_v0, &edge_cross);
        vector_normalize(&edge_cross, &edge_cross);
        n->vx = (sint16)(0u - edge_cross.vx);
        n->vy = (sint16)(0u - edge_cross.vy);
        n->vz = (sint16)(0u - edge_cross.vz);
    }
}

static void loading_load_tex_page(uint32 page, const char *name)
{
    uint32 reservation;
    uint32 *pix;
    PSX_RECT img_rect;
    FUNCTION_MARKER(0x80016B50, "SLUS_005.43");
    reservation = heap_alloc_back(0x20000);
    pix = malloc(0x20000);
    if (!reservation || !pix || res_load_into(name, pix, 0x20000) < 32768)
        abort();
    img_rect.w = 64;
    img_rect.x = (sint16)((page & 15) << 6);
    img_rect.y = (sint16)(((page & 31) >= 16) << 8);
    img_rect.h = 256;
    LoadImagePSX(&img_rect, pix);
    DrawSync(0);
    free(pix);
    heap_free(reservation);
}

static MODEL_GEOMETRY loading_load_mod(const char *name, uint32 page, uint32 clut_x)
{
    char path[256];
    uint32 pal[256];
    PSX_RECT clut_rect;
    MOD_HEADER *file;
    const SVECTOR *vertices;
    const MOD_FACE *faces;
    MODEL_GEOMETRY result = {0};
    uint32 file_size, file_reservation, mesh_reservation;
    uint32 vertex_count, face_count, triangles;
    uint32 face_budget, vertex_budget, n_budget;
    uint32 face_idx, corner;
    FUNCTION_MARKER(0x80016BEC, "SLUS_005.43");
    sprintf(path, "%s.TPG", name);
    loading_load_tex_page(page, path);
    sprintf(path, "%s.CLT", name);
    if (res_load_into(path, pal, sizeof(pal)) != sizeof(pal))
        abort();
    clut_rect.y = 224;
    clut_rect.w = 16;
    clut_rect.x = (sint16)clut_x;
    clut_rect.h = 32;
    LoadImagePSX(&clut_rect, pal);
    DrawSync(0);
    sprintf(path, "%s.MOD", name);
    file_size = disc_file_size(path);
    if (file_size < sizeof(*file) || file_size > 0x7FFFFFFC)
        abort();
    file_reservation = heap_alloc_back(file_size);
    if (!file_reservation)
        abort();
    file = malloc(file_size);
    if (!file || res_load_into(path, file, file_size) != file_size)
        abort();

    face_count = file->face_count;
    triangles = file->triangles;
    vertex_count = file->vertex_count;
    if (52 + (uint64)vertex_count * 8 + (uint64)face_count * 68 > file_size || triangles > face_count || file->quads != face_count - triangles)
        abort();
    vertices = (const SVECTOR *)(file + 1);
    faces = (const MOD_FACE *)(vertices + vertex_count + face_count);
    for (face_idx = 0; face_idx < face_count; ++face_idx)
    {
        uint32 corners = face_idx < triangles ? 3 : 4;
        for (corner = 0; corner < corners; ++corner)
        {
            if (faces[face_idx].vertex[corner] >= vertex_count)
                abort();
        }
    }

    mesh_reservation = heap_alloc_back(52);
    if (!mesh_reservation)
        abort();
    result.triangle_count = triangles;
    face_budget = heap_alloc_back(face_count * 60);
    if (!face_budget)
        abort();
    result.face_reservation = face_budget;
    vertex_budget = heap_alloc_back(vertex_count * 8);
    if (!vertex_budget)
        abort();
    result.vertex_reservation = vertex_budget;
    n_budget = heap_alloc_back(face_count * 8);
    if (!n_budget)
        abort();
    result.n_reservation = n_budget;
    result.reservation = mesh_reservation;
    result.vertex_count = vertex_count;
    result.n_count = face_count;
    result.face_count = face_count;
    result.vertices = malloc((vertex_count ? vertex_count : 1) * sizeof(SVECTOR));
    if (!result.vertices)
        abort();
    result.faces = malloc((face_count ? face_count : 1) * sizeof(MOD_FACE));
    if (!result.faces)
        abort();
    result.n_vectors = malloc((face_count ? face_count : 1) * sizeof(SVECTOR));
    if (!result.n_vectors)
        abort();
    memset(result.n_vectors, 0, face_count * sizeof(SVECTOR));
    memcpy(result.vertices, vertices, vertex_count * sizeof(SVECTOR));
    memcpy(result.faces, faces, face_count * sizeof(MOD_FACE));
    heap_free(file_reservation);
    mesh_rebuild_face_n(&result);
    free(file);
    return result;
}

static sint32 loading_draw_model(LOADING_MODEL *model)
{
    VECTOR relative, t;
    MATRIX matrix = {0}, scaled_matrix = {0}, light_matrix = {0};
    uint32 rot_shift;
    uint32 flags;
    OBJECT_MOTION *camera;
    uint32 dx;
    uint32 dy, ty;
    uint32 dz, tz;
    uint32 z_shift, camera_shift;
    uint32 prev_depth_shift;
    sint32 abs_x, abs_y, abs_z, reduced_x;
    sint32 reduced_y;
    sint32 reduced_z;
    FUNCTION_MARKER(0x8002DA68, "SLUS_005.43");
    flags = model->render.flags;
    rot_shift = 0;
    model->render.camera_z = -10000;
    mesh_draw_state.depth_mode = model->render.depth_mode;
    mesh_draw_state.prim_flags = (flags & 4) ? 0x01000000 : 0;
    if (mesh_draw_state.next_semitransparency)
        mesh_draw_state.prim_flags |= 0x02000000;
    camera = camera_state.active;
    dx = model->pos.x - camera->coords[0];
    mesh_draw_state.cull_backfaces = model->render.flags & 2;
    relative.vx = dx;
    dy = model->pos.y - camera->coords[1];
    mesh_draw_state.next_semitransparency = model->render.flags >> 12 & 2;
    relative.vy = dy;
    dz = model->pos.z - camera->coords[2];
    relative.vz = dz;
    if ((sint32)model->render.scale_shift > 0)
    {
        relative.vx = (sint32)dx >> (model->render.scale_shift & 31);
        relative.vy = (sint32)dy >> (model->render.scale_shift & 31);
        z_shift = model->render.scale_shift & 31;
        mesh_draw_state.depth_shift = model->render.scale_shift;
        relative.vz = (sint32)dz >> z_shift;
    }
    else
        mesh_draw_state.depth_shift = 0;
    abs_x = relative.vx;
    if (abs_x < 0)
        abs_x = 0u - abs_x;
    if (abs_x >= 16385)
        goto reduce;
    abs_y = relative.vy;
    if (abs_y < 0)
        abs_y = 0u - abs_y;
    if (abs_y >= 16385)
        goto reduce;
    abs_z = relative.vz;
    if (abs_z < 0)
        abs_z = 0u - abs_z;
    if (abs_z < 16385)
        goto reduced;
reduce:
    prev_depth_shift = mesh_draw_state.depth_shift;
    reduced_x = relative.vx >> 1;
    relative.vx = reduced_x;
    if (reduced_x < 0)
        reduced_x = 0u - reduced_x;
    mesh_draw_state.depth_shift = prev_depth_shift + 1;
    reduced_z = relative.vz;
    rot_shift += 1;
    reduced_y = relative.vy;
    reduced_z >>= 1;
    relative.vz = reduced_z;
    reduced_y >>= 1;
    relative.vy = reduced_y;
    if (reduced_x >= 16385)
        goto reduce;
    if (reduced_y < 0)
        reduced_y = 0u - reduced_y;
    if (reduced_y >= 16385)
        goto reduce;
    if (reduced_z < 0)
        reduced_z = 0u - reduced_z;
    if (reduced_z >= 16385)
        goto reduce;
reduced:;
    if ((sint32)model->render.scale_shift < 0)
        rot_shift += 0 - model->render.scale_shift;
    ApplyMatrixLV(&camera_state.view, &relative, &t);
    camera_shift = mesh_draw_state.depth_shift & 31;
    model->render.camera_x = ((uint32)t.vx) << camera_shift;
    model->render.camera_y = (uint32)t.vy << camera_shift;
    model->render.camera_z = (uint32)t.vz << camera_shift;
    matrix_copy_rot(&matrix, &model->matrix);
    matrix_shift(&matrix, &scaled_matrix, rot_shift);
    MulMatrix0(&camera_state.view, &scaled_matrix, &geometry_workspace.object_matrix);
    MulMatrix0(&lighting.dir_matrix, &model->matrix, &light_matrix);
    SetRotMatrix(&geometry_workspace.object_matrix);
    SetLightMatrix(&light_matrix);
    ty = t.vy;
    tz = t.vz;
    camera_state.render.t[0] = ((uint32)t.vx);
    camera_state.render.t[1] = ty;
    camera_state.render.t[2] = tz;
    SetTransMatrix(&camera_state.render);
    if (hd_active())
        hd_capture_loading(model);
    else
        mesh_render_lit(&model->geometry);
    return 0;
}

static void loading_init_model(LOADING_MODEL *model)
{
    FUNCTION_MARKER(0x80012530, "SLUS_005.43");
    model->pos.x = 0;
    model->pos.y = 0;
    model->pos.z = 0;
    model->flags = 0;
    model->draw = loading_draw_model;
    model->render.scale_shift = -3;
    model->render.flags |= 0x100000;
    model->normalization_ticks = 60;
    matrix_set_identity(&model->matrix);
}

sint32 level_load_callback(sint32 mode)
{
    uint32 ship_idx, star_idx;
    uint32 star_random;
    FUNCTION_MARKER(0x800149BC, "SLUS_005.43");
    SetDispMask(0);
    render_set_width(320);
    render_set_clear_color(0, 0, 0);
    SetDispMask(0);
    scene_loading.fade = 0;
    frame_select_renderer();
    render_begin_buffer(RENDER_BUCKETS);
    render_present_frame();
    render_swap_buffers();
    render_present_frame();
    render_swap_buffers();
    sound_init_loops();
    if (!mode)
    {
        model_discard_arrays(&scene_loading.hangar.geometry);
        scene_loading.hangar.geometry = loading_load_mod("HANGAR", 6, 464);
        ship_idx = (sint32)(sint16)mission_options.loading_model;
        if (ship_idx >= sizeof(loading_ship_names) / sizeof(loading_ship_names[0]))
            abort();
        model_discard_arrays(&scene_loading.ship.geometry);
        scene_loading.ship.geometry = loading_load_mod(loading_ship_names[ship_idx], 5, 448);
        camera_reset_follow();
        camera_set_target(0, &scene_loading.ship);
        camera_set_follow_distance(50000, 0);
        camera_update_modes();
        camera_set_pos(&scene_loading.camera_pos);
        loading_init_model(&scene_loading.ship);
        loading_init_model(&scene_loading.hangar);
        scene_loading.ship.draw_mesh = object_draw_mesh;
        scene_loading.ship.render.scale_shift = 0xFFFFFFFB;
        scene_loading.ship.pos.x = 0;
        scene_loading.ship.pos.y = 2500;
        scene_loading.ship.pos.z = 0;
        scene_loading.hangar.draw_mesh = object_draw_mesh;
        scene_loading.hangar.render.scale_shift = 0xFFFFFFFF;
        scene_loading.hangar.pos.x = 0;
        scene_loading.hangar.pos.y = 500;
        scene_loading.hangar.pos.z = 0;
        scene_loading.forward_step = 0;
        scene_loading.descent_step = 20;
        scene_loading.shake_strength = 45;
        render_set_semi_trans(0);
        render_init_lights();
        scene_start_hangar();
        scene_loading.active = 1;
    }
    else if (mode == 10)
    {
        ship_idx = (sint32)(sint16)mission_options.loading_model;
        if (ship_idx >= sizeof(loading_ship_names) / sizeof(loading_ship_names[0]))
            abort();
        model_discard_arrays(&scene_loading.ship.geometry);
        scene_loading.ship.geometry = loading_load_mod(loading_ship_names[ship_idx], 5, 448);
        camera_reset_follow();
        camera_set_target(0, &scene_loading.ship);
        camera_set_follow_distance(50000, 0);
        camera_update_modes();
        camera_set_pos(&scene_loading.camera_pos);
        loading_init_model(&scene_loading.ship);
        scene_loading.ship.draw_mesh = object_draw_mesh;
        scene_loading.ship.render.scale_shift = 0xFFFFFFFD;
        scene_loading.star_proj = &proj_workspace;
        for (star_idx = 0; star_idx < LOADING_STAR_COUNT; ++star_idx)
        {
            star_random = randPSX();
            scene_loading.star_proj->stars[star_idx].x = (uint16)((star_random & 0x3FFF) - 0x2000);
            star_random = randPSX();
            scene_loading.star_proj->stars[star_idx].y = (uint16)((star_random & 0x1FFF) - 2048);
            star_random = randPSX();
            scene_loading.star_proj->stars[star_idx].z = (uint16)((star_random & 0x3FFF) - 0x2000);
        }
        camera_set_target(0, &scene_loading.ship);
        render_init_lights();
        scene_start_stars();
        scene_loading.active = 1;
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
    frame_set_service(FIELD_NONE);
    sound_set_voice_volume(sound_hangar.voice[1], 0);
    sound_set_voice_volume(sound_hangar.voice[0], 0);
    sound_set_voice_volume(sound_hangar.voice[2], 0);
    sound_tick();
    sound_tick();
    sound_tick();
    sound_tick();
}

void scene_resume_loading(void)
{
    FUNCTION_MARKER(0x80014F64, "SLUS_005.43");
    if (scene_loading.active)
        frame_set_service(FIELD_LOADING);
}

sint32 scene_stop_loading(void)
{
    FUNCTION_MARKER(0x80012E44, "SLUS_005.43");
    if (!scene_loading.active)
        return 0;
    game_wait_hangar_departure();
    scene_loading.fade = 1;
    while ((sint32)scene_loading.updates < 3000)
    {
        frame_advance(1);
    }
    SetDispMask(0);
    sound_stop_loops();
    frame_set_service(FIELD_NONE);
    frame_advance(1);
    DrawSync(0);
    frame_release_renderer();
    scene_loading.active = 0;
    scene_free_res();
#ifndef NDEBUG
    return printf("LOAD_CALLBACK : stopped\n");
#else
    return 24;
#endif
}

static void scene_free_res(void)
{
    FUNCTION_MARKER(0x80012F0C, "SLUS_005.43");
    model_free_converted_mesh(&scene_loading.ship.geometry);
    if (loading_hangar)
        model_free_converted_mesh(&scene_loading.hangar.geometry);
}

static void scene_stars_update(void)
{
    LINE_G2 *line;
    uint32 fade;
    uint32 ship_phase;
    uint32 ship_wave, orbit_offset;
    uint32 star_idx;
    uint32 band;
    uint32 endpoint;
    uint32 color;
    uint32 depth;
    sint32 proj;
    sint32 flags;
    SVECTOR point = {0};
    FUNCTION_MARKER(0x80013A48, "SLUS_005.43");
    if ((sint32)scene_loading.updates >= 4 && (sint32)scene_loading.updates < 6)
        SetDispMask(1);
    sound_hangar.volume[0] = (sint16)audio_settings.effects >> 2;
    sound_hangar.volume[2] = (sint16)audio_settings.effects >> 2;
    sound_hangar.volume[1] = 0;
    sound_hangar.pitch[1] = 64;
    sound_hangar.pitch[0] = 64;
    fade = 255 - scene_loading.fade;
    sound_set_voice_volume(sound_hangar.voice[0], (sound_hangar.volume[0] * fade) >> 8 & 255);
    sound_set_voice_volume(sound_hangar.voice[2], (sound_hangar.volume[2] * fade) >> 8 & 255);
    sound_set_voice_volume(sound_hangar.voice[1], (sound_hangar.volume[1] * fade) >> 8 & 255);
    sound_set_voice_pitch(sound_hangar.voice[0], sound_hangar.pitch[0]);
    sound_set_voice_pitch(sound_hangar.voice[2], sound_hangar.pitch[1]);
    sound_tick();
    scene_loading.angles.vx = (sint16)0;
    scene_loading.angles.vy = (sint16)0;
    scene_loading.angles.vz = (sint16)0;
    RotMatrixYXZ(&scene_loading.angles, &scene_loading.ship.matrix);
    ship_phase = scene_loading.phase << 2;
    ship_wave = (uint32)rsin((sint32)ship_phase >> 2) << 6;
    scene_loading.ship.pos.x = (sint32)ship_wave >> 12;
    ship_wave = (uint32)rcos((sint32)ship_phase >> 1) << 6;
    scene_loading.ship.pos.coords[0] += (uint32)((sint32)ship_wave >> 12);
    ship_wave = (uint32)rcos((sint32)ship_phase >> 2) << 6;
    scene_loading.ship.pos.y = (sint32)ship_wave >> 12;
    ship_wave = (uint32)rsin((sint32)ship_phase) << 6;
    scene_loading.ship.pos.coords[1] -= (uint32)((sint32)ship_wave >> 12);
    ship_wave = (uint32)rsin((sint32)ship_phase >> 1) << 6;
    scene_loading.ship.pos.z = (sint32)ship_wave >> 12;
    ship_wave = (uint32)rcos((sint32)ship_phase) << 6;
    scene_loading.ship.pos.coords[2] -= (uint32)((sint32)ship_wave >> 12);
    orbit_offset = (uint32)rsin((sint32)scene_loading.phase) * 5000;
    scene_loading.camera_pos.vx = (sint32)orbit_offset >> 12;
    orbit_offset = (uint32)rcos((sint32)scene_loading.phase) * 6500;
    scene_loading.camera_pos.vz = (sint32)orbit_offset >> 12;
    scene_loading.camera_pos.vy = -3000;
    scene_loading.phase += 15;
    camera_set_pos(&scene_loading.camera_pos);
    camera_set_up(0, (uint32)-ONE, 0);
    camera_update_modes();
    scene_loading.ship.draw(&scene_loading.ship);
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    for (star_idx = 0; star_idx < LOADING_STAR_COUNT; ++star_idx)
    {
        float points[8] = {0};
        band = star_idx >> 6;
        depth = 0;
        for (endpoint = 0; endpoint < 2; ++endpoint)
        {
            point.vx = (sint16)(scene_loading.star_proj->stars[star_idx].x - ((uint32)((sint32)(camera_state.active)->coords[0] >> 2)));
            point.vy = (sint16)(scene_loading.star_proj->stars[star_idx].y - ((uint32)((sint32)(camera_state.active)->coords[1] >> 2)));
            if (!endpoint)
            {
                point.vz = (sint16)(scene_loading.star_proj->stars[star_idx].z - ((uint32)((sint32)(camera_state.active)->coords[2] >> 2)));
            }
            else
            {
                point.vz = (sint16)((uint32)(scene_loading.star_proj->stars[star_idx].z + (1024 >> band)) - (uint32)((sint32)(camera_state.active)->coords[2] >> 2));
            }
            if (hd_active())
            {
                float *xy = points + 2 * endpoint;
                depth = (uint32)(hd_project_point(&point, xy) * 0.25f);
                geometry_workspace.points[endpoint].x = (sint16)xy[0];
                geometry_workspace.points[endpoint].y = (sint16)xy[1];
            }
            else
                depth = RotTransPers(&point, &geometry_workspace.scr[endpoint], &proj, &flags);
            if (endpoint)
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
            line = render_packet_at(render_state.list, render_state.list->used, sizeof(*line));
            line->p[0].rgbc.rgbc = color;
            line->p[1].rgbc.rgbc = 0;
            line->p[0].xy.x = (sint16)(uint16)geometry_workspace.points[0].x;
            line->p[0].xy.y = (sint16)(uint16)geometry_workspace.points[0].y;
            line->p[1].xy.x = (sint16)(uint16)geometry_workspace.points[1].x;
            line->p[1].xy.y = (sint16)(uint16)geometry_workspace.points[1].y;
            setLineG2(line);
            SetSemiTrans(line, 1);
            render_insert_prim((sint32)(depth << 4), line);
            if (hd_active())
                hd_screen_points(LAYER_EFFECT, points);
            render_state.list->used += (uint32)sizeof(*line);
        }
        scene_loading.star_proj->stars[star_idx].z = (uint16)(scene_loading.star_proj->stars[star_idx].z - (512 >> band));
        if ((sint16)scene_loading.star_proj->stars[star_idx].z < -8192)
        {
            scene_loading.star_proj->stars[star_idx].z = (uint16)(scene_loading.star_proj->stars[star_idx].z + 0x4000);
        }
    }
}

static uint32 scene_hangar_update(void)
{
    uint32 fade;
    uint32 intensity;
    uint32 s;
    uint32 c;
    FUNCTION_MARKER(0x80012F6C, "SLUS_005.43");
    if ((sint32)sound_hangar.pitch[1] < 256)
        sound_hangar.pitch[1] += 2;
    else if ((sint32)sound_hangar.pitch[0] < 128 && scene_loading.updates & 1)
        sound_hangar.pitch[0] += 1;
    if ((sint32)sound_hangar.volume[1] > 0)
        sound_hangar.volume[1] -= 1;
    fade = 255 - scene_loading.fade;
    sound_set_voice_volume(sound_hangar.voice[1], (sound_hangar.volume[1] * fade) >> 8 & 255);
    sound_set_voice_volume(sound_hangar.voice[0], (sound_hangar.volume[0] * fade) >> 8 & 255);
    sound_set_voice_volume(sound_hangar.voice[2], (sound_hangar.volume[2] * fade) >> 8 & 255);
    sound_set_voice_pitch(sound_hangar.voice[0], sound_hangar.pitch[0]);
    sound_set_voice_pitch(sound_hangar.voice[2], sound_hangar.pitch[1]);
    sound_tick();
    if ((sint32)scene_loading.updates >= 4 && (sint32)scene_loading.updates < 6)
        SetDispMask(1);
    scene_loading.phase += 256;
    if (scene_loading.camera_pos.vx > 0)
    {
        light_set_color(0, loading_light_colors[0][0], loading_light_colors[0][1], loading_light_colors[0][2]);
        s = (uint32)rsin((sint32)scene_loading.phase) << 12;
        s = (sint32)s >> 12;
        c = (uint32)rcos((sint32)scene_loading.phase) << 12;
        c = (sint32)c >> 12;
        light_set_dir(0, s, 0, c);
        intensity = 255 - (scene_loading.light_phase << 1);
        if ((sint32)intensity < 0)
            intensity = 0;
        scene_loading.light_phase = scene_loading.light_phase + 10 & 0x1FF;
        light_set_color(1, ((uint32)((sint32)((uint32)loading_light_colors[1][0] * intensity) >> 8)), ((uint32)((sint32)((uint32)loading_light_colors[1][1] * intensity) >> 8)), ((uint32)((sint32)((uint32)loading_light_colors[1][2] * intensity) >> 8)));
        light_set_dir(1, 0, ONE, 0);
        intensity = 0;
        light_set_color(2, ((uint32)((sint32)((uint32)loading_light_colors[2][0] * intensity) >> 8)), ((uint32)((sint32)((uint32)loading_light_colors[2][1] * intensity) >> 8)), ((uint32)((sint32)((uint32)loading_light_colors[2][2] * intensity) >> 8)));
        light_set_dir(2, 0, 0, ONE);
    }
    else
    {
        light_set_color(0, 0, 0, 0);
        light_set_dir(0, ONE, 0, 0);
        light_set_color(1, 0, 0, 0);
        light_set_dir(1, 0, ONE, 0);
        light_set_color(2, 0, 0, 0);
        light_set_dir(2, 0, 0, ONE);
    }
    c = rcos((sint32)scene_loading.phase >> 2);
    scene_loading.angles.vx = (sint16)((sint32)(c * scene_loading.shake_strength) >> 12);
    scene_loading.angles.vy = (sint16)0;
    s = rsin((sint32)scene_loading.phase >> 3);
    scene_loading.angles.vz = (sint16)((sint32)(s * scene_loading.shake_strength) >> 12);
    RotMatrixYXZ(&scene_loading.angles, &scene_loading.ship.matrix);
    scene_loading.angles.vx = (sint16)0;
    scene_loading.angles.vy = (sint16)-1024;
    scene_loading.angles.vz = (sint16)0;
    RotMatrixYXZ(&scene_loading.angles, &scene_loading.hangar.matrix);
    if (scene_loading.hangar.pos.y < scene_loading.ship.pos.y)
    {
        camera_set_target(0, &scene_loading.hangar);
        scene_loading.camera_pos.vx = 2000;
        scene_loading.camera_pos.vy = -1250;
        scene_loading.camera_pos.vz = 1000;
    }
    else
    {
        camera_set_target(0, &scene_loading.ship);
        if (scene_loading.camera_pos.vx > 0)
        {
            scene_loading.camera_pos.vx = (uint32)scene_loading.camera_pos.vx - 10;
            if (scene_loading.updates & 1)
                scene_loading.camera_pos.vy = (uint32)scene_loading.camera_pos.vy + 1;
            scene_loading.camera_pos.vz = (uint32)scene_loading.camera_pos.vz + ((uint32)((sint32)scene_loading.forward_step >> 2));
        }
        else
        {
            scene_loading.ship.pos.coords[2] += 50;
            scene_loading.camera_pos.vz = (uint32)scene_loading.camera_pos.vz + 45 + scene_loading.forward_step;
            if ((sint32)scene_loading.shake_strength > 0)
                scene_loading.shake_strength -= 1;
            if (scene_loading.camera_pos.vz < scene_loading.ship.pos.z)
                scene_loading.camera_pos.vz = (uint32)scene_loading.camera_pos.vz + 4;
            if (scene_loading.camera_pos.vy < scene_loading.ship.pos.y)
                scene_loading.camera_pos.vy = (uint32)scene_loading.camera_pos.vy + 1;
        }
    }
    scene_loading.ship.pos.coords[2] += scene_loading.forward_step;
    scene_loading.ship.pos.coords[1] -= scene_loading.descent_step;
    if (scene_loading.ship.pos.y < -500)
    {
        if ((sint32)scene_loading.descent_step > 0)
            scene_loading.descent_step -= 1;
        if (!(scene_loading.updates & 3))
            scene_loading.forward_step += 1;
    }
    camera_lock_up();
    camera_set_up(0, (uint32)-ONE, 0);
    camera_update_modes();
    camera_set_pos(&scene_loading.camera_pos);
    if ((sint32)scene_loading.updates < 400)
        scene_loading.hangar.draw(&scene_loading.hangar);
    return scene_loading.ship.draw(&scene_loading.ship);
}

static void scene_draw_hangar_stars(void)
{
    TILE_1 *tile;
    uint32 star_idx;
    uint32 star_y;
    uint32 color;
    uint32 *ot;
    SVECTOR point = {0};
    sint32 scr;
    sint32 proj;
    sint32 flags;
    FUNCTION_MARKER(0x800137D8, "SLUS_005.43");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    SetRotMatrix(&camera_state.render);
    SetTransMatrix(&camera_state.render);
    scene_loading.star_seed = 0x56785678;
    for (star_idx = 0; star_idx < 175; ++star_idx)
    {
        scene_loading.star_seed = scene_loading.star_seed >> 1 ^ scene_loading.star_seed << 3;
        point.vx = (sint16)((scene_loading.star_seed & 0x7FF) - 1024);
        scene_loading.star_seed = scene_loading.star_seed >> 1 ^ scene_loading.star_seed << 3;
        star_y = (scene_loading.star_seed & 0x3FF) - 512;
        point.vy = (sint16)(((star_y << 1) + star_y) >> 1);
        scene_loading.star_seed = scene_loading.star_seed >> 1 ^ scene_loading.star_seed << 3;
        point.vz = (sint16)((scene_loading.star_seed & 0x3FF) + 512);
        color = (star_idx >> 2) + 32;
        color *= 0x010101;
        if (hd_active())
        {
            hd_star(&point, color, 0);
            continue;
        }
        RotTransPers(&point, &scr, &proj, &flags);
        tile = render_packet_at(render_state.list, render_state.list->used, sizeof(*tile));
        tile->rgbc.rgbc = color;
        tile->p[0].xy = scr;
        SetTile1(tile);
        ot = hd_active() ? NULL : render_state.active->ot;
        render_enqueue(hd_active() ? NULL : ot + 4428, tile, LAYER_BACKGROUND);
        render_state.list->used += (uint32)sizeof(*tile);
    }
    hd_clear_origin();
}

static uint32 scene_draw_star_background(void)
{
    POLY_G4 *poly;
    uint32 packet_offset;
    uint32 corner;
    uint32 channel_wave;
    FUNCTION_MARKER(0x80014354, "SLUS_005.43");
    packet_offset = render_state.list->used;
    poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
    render_state.list->used += 36;
    for (corner = 0; corner < 4; ++corner)
    {
        channel_wave = (uint32)rsin((sint32)(scene_loading.phase + corner * 333)) << 5;
        poly->p[corner].rgbc.r = (uint8)(((sint32)channel_wave >> 12) + 32);
        poly->p[corner].rgbc.g = 0;
        channel_wave = (uint32)rcos((sint32)(scene_loading.phase + corner * 333)) << 5;
        poly->p[corner].rgbc.b = (uint8)(((sint32)channel_wave >> 12) + 32);
    }
    poly->p[0].xy.x = (sint16)0;
    poly->p[0].xy.y = (sint16)0;
    poly->p[1].xy.x = (sint16)320;
    poly->p[1].xy.y = (sint16)0;
    poly->p[2].xy.x = (sint16)0;
    poly->p[2].xy.y = (sint16)256;
    poly->p[3].xy.x = (sint16)320;
    poly->p[3].xy.y = (sint16)256;
    SetPolyG4(poly);
    return render_insert_prim(999999, poly);
}

static void scene_hangar_frame(void)
{
    uint32 registers[32];
    FUNCTION_MARKER(0x800145FC, "SLUS_005.43");
    scene_loading.field_phase ^= 1;
    if (scene_loading.dispatching)
        return;
    scene_loading.dispatching = 1;
    gte_save_data(registers);
    if (!scene_loading.field_phase)
    {
        scene_loading.updates += 1;
        frame_select_renderer();
        if (hd_selected())
            hd_begin_step();
        render_swap_buffers();
        scene_hangar_update();
        scene_draw_hangar_stars();
        render_present_frame();
    }
    scene_status_disabled();
    gte_restore_data(registers);
    scene_loading.dispatching = 0;
}

static void scene_stars_frame(void)
{
    uint32 registers[32];
    FUNCTION_MARKER(0x80014704, "SLUS_005.43");
    scene_loading.field_phase ^= 1;
    if (scene_loading.dispatching)
        return;
    scene_loading.dispatching = 1;
    gte_save_data(registers);
    if (!scene_loading.field_phase)
    {
        scene_loading.updates += 1;
        frame_select_renderer();
        if (hd_selected())
            hd_begin_step();
        render_swap_buffers();
        scene_stars_update();
        scene_draw_star_background();
        render_present_frame();
    }
    scene_status_disabled();
    gte_restore_data(registers);
    scene_loading.dispatching = 0;
}

void scene_tick_loading(void)
{
    if (loading_hangar)
        scene_hangar_frame();
    else
        scene_stars_frame();
}

static void scene_start_hangar(void)
{
    FUNCTION_MARKER(0x8001480C, "SLUS_005.43");
    scene_loading.dispatching = 0;
    scene_loading.updates = 0;
    loading_hangar = 1;
    scene_loading.camera_pos.vz = 8000;
    sound_hangar.volume[0] = (sint16)audio_settings.effects >> 1;
    sound_hangar.volume[2] = (sint16)audio_settings.effects >> 1;
    sound_hangar.volume[1] = (sint16)audio_settings.effects >> 1;
    sound_hangar.pitch[0] = 64;
    sound_hangar.pitch[1] = 64;
    frame_set_service(FIELD_LOADING);
}

static void scene_start_stars(void)
{
    FUNCTION_MARKER(0x800148F0, "SLUS_005.43");
    scene_loading.dispatching = 0;
    scene_loading.updates = 0;
    loading_hangar = 0;
    scene_loading.camera_pos.vz = 8000;
    sound_hangar.volume[0] = (sint16)audio_settings.effects >> 1;
    sound_hangar.volume[2] = (sint16)audio_settings.effects >> 1;
    sound_hangar.volume[1] = 0;
    sound_hangar.pitch[0] = 64;
    sound_hangar.pitch[1] = 64;
    frame_set_service(FIELD_LOADING);
}

static void game_wait_hangar_departure(void)
{
    uint32 prev_buttons, cur_buttons;
    uint32 min_updates = video_standard ? 300 : 360;
    if (!loading_hangar)
        return;
    prev_buttons = pad_update(0);
    while ((sint32)scene_loading.updates < (sint32)min_updates)
    {
        frame_advance(1);
        cur_buttons = pad_update(0);
        if ((cur_buttons & ~prev_buttons & (0x40 | 0x800)) != 0)
            break;
        prev_buttons = cur_buttons;
    }
}
