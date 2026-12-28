#include <stdlib.h>

#include "game_functions.h"

static void game_draw_debris_fragment(GAME_OBJECT *object);

static void game_handle_debris_hit(GAME_OBJECT *object, VECTOR *pos, VECTOR *vel, GAME_OBJECT *other, EFFECT *projectile, uint32 kind, DAMAGE_SOURCE damage_src)
{
    FUNCTION_MARKER(0x800BF5FC, "GAME.OVL");
    if (object->kind == 0)
        return;
    if (other != NULL && other->kind == 0)
        return;
    if (object->identifier == (uint32)mining_ship)
    {
        game_emit_vel_fragments(pos, vel, random_between(6, 14));
    }
    game_emit_projectile_fragments(pos, object, 10, NULL);
}

static void game_update_debris_fragment(GAME_OBJECT *object)
{
    GAME_OBJECT *player;
    uint32 timer, max_xy_distance, delta;
    SVECTOR angles;
    MATRIX spin_matrix = {0};
    FUNCTION_MARKER(0x800BF458, "GAME.OVL");
    object->motion.coords[0] += object->motion.vel.x;
    object->motion.coords[1] += object->motion.vel.y;
    object->motion.coords[2] += object->motion.vel.z;
    if ((sint32)object->action_timer < 0)
    {
        angles.vx = (sint16)object->action.debris.pitch;
        angles.vy = (sint16)object->action.debris.yaw;
        angles.vz = (sint16)object->action.debris.roll;
        RotMatrix(&angles, &spin_matrix);
        MulMatrix0(&object->rot, &spin_matrix, &object->rot);
        matrix_normalize(&object->rot, 1);
    }
    timer = object->action_timer - 1;
    object->action_timer = timer;
    if (timer == 0)
    {
        object->motion.vel.coords[0] += object->action.debris.acceleration_x;
        object->motion.vel.coords[1] += object->action.debris.acceleration_y;
        object->motion.vel.coords[2] += object->action.debris.acceleration_z;
    }
    player = object_pool.player;
    delta = object->motion.coords[0] - player->motion.coords[0];
    if ((sint32)delta < 0)
        delta = 0 - delta;
    max_xy_distance = (sint32)delta > 0 ? delta : 0;
    delta = object->motion.coords[1] - player->motion.coords[1];
    if ((sint32)delta < 0)
        delta = 0 - delta;
    if ((sint32)max_xy_distance < (sint32)delta)
        max_xy_distance = delta;
    if ((sint32)((uint32)object->motion.acceleration.vz) < (sint32)(0 - object->action_timer) && game_flight.sequence.control_mode == 0)
    {
        game_emit_debris_expiration_effects(object);
        object_mark_for_removal(object);
    }
}

void game_emit_model_breakup(GAME_OBJECT *object)
{
    const MODEL_GEOMETRY *mesh;
    const MODEL_FRAGMENT *part;
    GAME_OBJECT *fragment;
    uint32 model_idx, scale_shift, fragment_idx, parent_angle;
    uint32 flags, fragment_count, amplitude, lifetime_seed, amplitude_seed, pitch_seed, yaw_seed, roll_seed;
    uint32 parent_timer, impulse_z_product;
    VECTOR fragment_offset;
    FUNCTION_MARKER(0x800BF6A4, "GAME.OVL");
    model_idx = object->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    if ((sint32)model_table.recs[model_idx].fragment_count <= 0)
        return;
    sound_play_distant_at_camera(object->motion.coords, 4, 64);
    model_idx = object->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    if ((sint32)model_table.recs[model_idx].fragment_count <= 0)
        return;
    fragment_idx = 0;
    do
    {
        XASSERT(model_idx < MODEL_CAPACITY);
        XASSERT(fragment_idx < MODEL_FRAGMENT_CAPACITY);
        scale_shift = object->render.scale_shift;
        part = &model_table.recs[model_idx].fragments[fragment_idx];
        if ((sint32)scale_shift > 0)
        {
            fragment_offset.vx = (uint32)part->origin.x << (scale_shift & 31);
            fragment_offset.vy = ((uint32)(sint32)part->origin.y) << (object->render.scale_shift & 31);
            fragment_offset.vz = ((uint32)(sint32)part->origin.z) << (object->render.scale_shift & 31);
        }
        else
        {
            fragment_offset.vx = (sint32)(uint32)part->origin.x >> (((sint32)scale_shift < 0 ? 0 - scale_shift : scale_shift) & 31);
            fragment_offset.vy = (sint32)((uint32)(sint32)part->origin.y) >> (((sint32)object->render.scale_shift < 0 ? 0 - object->render.scale_shift : object->render.scale_shift) & 31);
            fragment_offset.vz = (sint32)((uint32)(sint32)part->origin.z) >> (((sint32)object->render.scale_shift < 0 ? 0 - object->render.scale_shift : object->render.scale_shift) & 31);
        }
        ApplyMatrixLV(&object->rot, &fragment_offset, &fragment_offset);
        fragment = object_create(0, object->motion.coords[0] + fragment_offset.vx, object->motion.coords[1] + fragment_offset.vy, object->motion.coords[2] + fragment_offset.vz, 6);
        fragment->model_idx = object->model_idx;
        model_idx = object->model_idx;
        XASSERT(model_idx < MODEL_CAPACITY);
        mesh = &model_table.recs[model_idx].fragments[fragment_idx].geometry;
        fragment->imported = 1;
        fragment->mesh = mesh;
        scale_shift = object->render.scale_shift;
        flags = fragment->flags;
        fragment->update = (OBJECT_CALLBACK){game_update_debris_fragment, NULL, NULL};
        fragment->on_hit = game_handle_debris_hit;
        fragment->on_contact = (OBJECT_CALLBACK){NULL, NULL, object_noop};
        fragment->fragment_idx = fragment_idx;
        fragment->hull = 9999;
        fragment->shield = 0;
        fragment->flags = flags | 0x2894;
        fragment->render.scale_shift = scale_shift;
        vector_normalize(&fragment_offset, &fragment_offset);
        if ((sint32)object->render.scale_shift > 0)
        {
            amplitude_seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
            amplitude = ((amplitude_seed & 31) + 4) << (object->render.scale_shift & 31);
        }
        else
        {
            amplitude_seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
            amplitude = (amplitude_seed & 31) + 4;
        }
        random_streams.scene_seed = amplitude_seed;
        lifetime_seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        fragment->motion.vel.x = object->motion.vel.x >> 8;
        fragment->motion.vel.y = object->motion.vel.y >> 8;
        fragment->motion.vel.z = object->motion.vel.z >> 8;
        fragment->motion.acceleration.vx = 255;
        fragment->motion.acceleration.vy = 0;
        fragment->motion.acceleration.vz = (lifetime_seed & 255) + 90;
        fragment->action.debris.acceleration_x = (sint32)(fragment_offset.vx * amplitude) >> 12;
        fragment->action.debris.acceleration_y = (sint32)(fragment_offset.vy * amplitude) >> 12;
        impulse_z_product = fragment_offset.vz * amplitude;
        random_streams.scene_seed = lifetime_seed;
        fragment->lod_distances = NULL;
        fragment->draw_distance = 5000000;
        fragment->identifier = 0;
        fragment->action_timer = 60;
        fragment->action.debris.acceleration_z = (sint32)impulse_z_product >> 12;
        matrix_copy_rot(&fragment->rot, &object->rot);
        parent_angle = object->motion.angles[OBJECT_YAW];
        fragment->motion.angles[OBJECT_YAW] = parent_angle;
        pitch_seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        parent_angle = object->motion.angles[OBJECT_PITCH];
        fragment->motion.angles[OBJECT_PITCH] = parent_angle;
        parent_angle = object->motion.angles[OBJECT_ROLL];
        fragment->motion.angles[OBJECT_ROLL] = parent_angle;
        parent_timer = object->action_timer;
        fragment->draw = (OBJECT_CALLBACK){game_draw_debris_fragment, NULL, NULL};
        yaw_seed = (sint32)pitch_seed >> 1 ^ pitch_seed << 3;
        fragment->damage_src = DAMAGE_SMALL_SHIP;
        fragment->normalization_ticks = (uint16)parent_timer;
        roll_seed = (sint32)yaw_seed >> 1 ^ yaw_seed << 3;
        fragment->action.debris.pitch = (pitch_seed & 0x7FFF) % 5 - 2;
        fragment->action.debris.yaw = (yaw_seed & 0x7FFF) % 5 - 2;
        fragment->action.debris.roll = (roll_seed & 0x7FFF) % 5 - 2;
        model_idx = object->model_idx;
        XASSERT(model_idx < MODEL_CAPACITY);
        fragment_count = model_table.recs[model_idx].fragment_count;
        ++fragment_idx;
        random_streams.scene_seed = pitch_seed;
        random_streams.scene_seed = yaw_seed;
        random_streams.scene_seed = roll_seed;
    } while ((sint32)fragment_idx < (sint32)fragment_count);
}

static const MODEL_FRAGMENT *debris_get_fragment(GAME_OBJECT *object)
{
    uint32 model_idx = object->model_idx;
    uint32 fragment_idx = object->fragment_idx;
    XASSERT(model_idx < MODEL_CAPACITY);
    XASSERT(fragment_idx < model_table.recs[model_idx].fragment_count);
    const MODEL_FRAGMENT *part = &model_table.recs[model_idx].fragments[fragment_idx];
    XASSERT(&part->geometry == object->mesh);
    return part;
}

static sint16 debris_extend_edge(sint16 point, sint16 pivot, uint32 weight)
{
    return (sint16)((uint16)point + ((sint32)((point - pivot) * weight) >> 8));
}

static void game_draw_debris_fragment(GAME_OBJECT *object)
{
    const MODEL_FRAGMENT *part;
    const MODEL_GEOMETRY *mesh;
    const sint32 *mesh_scr;
    uint32 draw_result, coord, edge_limit, visible_edges, color, face_idx, seed, edge_extension, blend_weight;
    uint32 side, vertex_idx, packet_offset, scale_shift, shift_left, component;
    sint32 proj, flags, tip_scr0, tip_scr1, depth;
    FUNCTION_MARKER(0x800BD868, "GAME.OVL");
    part = debris_get_fragment(object);
    mesh = &part->geometry;
    draw_result = object_draw_visible(object);
    if (((sint32)object->action_timer) < -49)
        goto emit_particles;
    if ((frame_number & 1) == 0)
    {
        object->motion.acceleration.vy = ((uint32)object->motion.acceleration.vy) + 1;
    }
    edge_limit = part->edge_count;
    if ((sint32)edge_limit < (sint32)((uint32)object->motion.acceleration.vy))
    {
        object->motion.acceleration.vy = edge_limit;
        if (object->action_timer + 9 < 9)
        {
            game_set_scr_tint(255, 255, 255);
            if (((sint32)object->action_timer) >= -2)
            {
                sound_play_distant_at_camera(object->motion.coords, 4, 128);
                sound_play_distant_at_camera(object->motion.coords, 4, 64);
            }
        }
    }
    if (draw_result != 0)
        return;
    if ((sint32)object->action_timer > 0)
        color = 0xFFFFFF;
    else
    {
        color = ((uint32)(sint32)object->action_timer + 50) * 5;
        color = color + (color << 8) + (color << 16);
    }
    if (object->motion.acceleration.vy <= 0)
        return;
    face_idx = 0;
    do
    {
        const MOD_FACE *face = &mesh->faces[face_idx];
        const SVECTOR *pivot = &mesh->vertices[face->vertex[2]];
        SVECTOR tips[2] = {0};
        POLY_G4 *poly;
        seed = random_streams.scene_seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = seed;
        if ((seed & 7) == 0 && (face_idx & 1) != 0)
            edge_extension = 350;
        else
            edge_extension = 300 - ((frame_number & 1) << 2);
        for (side = 0; side < 2; ++side)
        {
            const SVECTOR *point = &mesh->vertices[face->vertex[side]];
            tips[side].vx = debris_extend_edge(point->vx, pivot->vx, edge_extension);
            tips[side].vy = debris_extend_edge(point->vy, pivot->vy, edge_extension);
            tips[side].vz = debris_extend_edge(point->vz, pivot->vz, edge_extension);
        }
        RotTransPers(&tips[0], &tip_scr0, &proj, &flags);
        depth = RotTransPers(&tips[1], &tip_scr1, &proj, &flags);
        packet_offset = render_state.list->used;
        depth = (uint32)depth << (mesh_draw_state.depth_shift + 2 & 31);
        render_state.list->used = packet_offset + sizeof(POLY_G4);
        poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
        poly->p[0].rgbc.rgbc = 0;
        poly->p[1].rgbc.rgbc = 0;
        poly->p[2].rgbc.rgbc = color;
        poly->p[3].rgbc.rgbc = color;
        setPolyG4(poly);
        setSemiTrans(poly, 1);
        poly->p[0].xy.xy = tip_scr0;
        poly->p[1].xy.xy = tip_scr1;
        mesh_scr = geometry_workspace.mesh_scr;
        XASSERT(mesh_scr != NULL);
        vertex_idx = face->vertex[0];
        XASSERT(vertex_idx < mesh->vertex_count);
        poly->p[2].xy.xy = mesh_scr[vertex_idx];
        vertex_idx = face->vertex[1];
        XASSERT(vertex_idx < mesh->vertex_count);
        poly->p[3].xy.xy = mesh_scr[vertex_idx];
        render_insert_prim(depth, poly);
        visible_edges = object->motion.acceleration.vy;
        ++face_idx;
    } while ((sint32)face_idx < (sint32)visible_edges);
    return;
emit_particles:
    if (draw_result != 0)
        return;
    if (!part->edge_count)
        return;
    face_idx = 0;
    do
    {
        seed = random_streams.scene_seed;
        seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = seed;
        if ((seed & 3) != 0)
            goto next_face;
        seed = (sint32)seed >> 1 ^ seed << 3;
        blend_weight = seed & 0x7FF;
        random_streams.scene_seed = seed;
        {
            const MOD_FACE *face = &mesh->faces[face_idx];
            VECTOR pos = {0}, t;
            SVECTOR dir;
            uint32 coords[6];
            scale_shift = object->render.scale_shift;
            shift_left = (sint32)scale_shift > 0;
            for (component = 0; component < 6; ++component)
            {
                const SVECTOR *point = &mesh->vertices[face->vertex[component < 3 ? 0 : 2]];
                uint32 axis = component % 3;
                if (!shift_left && component != 0)
                    scale_shift = object->render.scale_shift;
                coord = (axis == 0 ? point->vx : axis == 1 ? point->vy : point->vz);
                if (shift_left && component != 0)
                    scale_shift = object->render.scale_shift;
                if (shift_left)
                    coord <<= scale_shift & 31;
                else
                {
                    coord = (sint32)coord >> (((sint32)scale_shift < 0 ? 0 - scale_shift : scale_shift) & 31);
                }
                coords[component] = coord;
            }
            pos.vx = (sint32)(coords[0] * blend_weight + coords[3] * (4096 - blend_weight)) >> 12;
            pos.vy = (sint32)(coords[1] * blend_weight + coords[4] * (4096 - blend_weight)) >> 12;
            pos.vz = (sint32)(coords[2] * blend_weight + coords[5] * (4096 - blend_weight)) >> 12;
            ApplyMatrixLV(&object->rot, &pos, &t);
            ApplyMatrixSV(&object->rot, &mesh->n_vectors[face->n_idx], &dir);
            game_emit_slow_particles(1, t.vx + object->motion.coords[0], t.vy + object->motion.coords[1], t.vz + object->motion.coords[2], dir.vx, dir.vy, dir.vz);
        }
    next_face:
        edge_limit = part->edge_count;
        ++face_idx;
    } while ((sint32)face_idx < (sint32)edge_limit);
}

void game_emit_vel_fragments(const VECTOR *pos, const VECTOR *vel, uint32 count)
{
    FUNCTION_MARKER(0x800A31C0, "GAME.OVL");
    uint32 fragment_idx, jitter, spin_step, vel_scale, axis, scaled_vel;
    EFFECT *effect;
    if ((sint32)mission_limits.asteroid_fragments < (sint32)frame_vsync_sample)
        count = (sint32)count >> 1;
    for (fragment_idx = 0; (sint32)fragment_idx < (sint32)count; ++fragment_idx)
    {
        effect = effects_create_model(pos, (sint16)(model_indices.astera + 3));
        effect->category = (uint16)107;
        effect->flags = (uint16)0;
        effect->model.detail_distances = NULL;
        effect->scale = (uint16)random_between(-4, -3);
        vel_scale = random_between(54, 114);
        for (axis = 0; axis < 3; ++axis)
        {
            jitter = random_between(-50, 50);
            scaled_vel = (sint32)(vel_scale * (axis == 0 ? vel->vx : axis == 1 ? vel->vy : vel->vz)) >> 6;
            if (axis == 0)
                effect->vel.vx = jitter - scaled_vel;
            else if (axis == 1)
                effect->vel.vy = jitter - scaled_vel;
            else
                effect->vel.vz = jitter - scaled_vel;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            spin_step = random_signed_between(3, 24);
            effect->model.spin[axis] = (sint16)spin_step;
        }
        effect->contact = NULL;
        effect->lifetime = 210;
        effect->prev_distance = 0x07FFFFFF;
        active_fragments += 1;
    }
}

void game_emit_destruction_debris(GAME_OBJECT *object)
{
    FUNCTION_MARKER(0x800C2428, "GAME.OVL");
    if (object->imported != 0)
        game_emit_model_breakup(object);
    else
        game_emit_object_debris(object);
}

void game_emit_model_fragments(const VECTOR *pos, sint32 count, uint32 large_lead_fragment)
{
    FUNCTION_MARKER(0x800A2F58, "GAME.OVL");
    MATRIX yaw_matrix, yaw_pitch_matrix;
    uint32 fragment_idx, speed;
    EFFECT *effect;
    sint32 spin_step, yaw, pitch, roll;
    if (large_lead_fragment != 0)
    {
        if ((sint32)mission_limits.asteroid_fragments < (sint32)frame_vsync_sample)
            count >>= 1;
    }
    else
    {
        if ((sint32)mission_limits.asteroid_fragments < (sint32)frame_vsync_sample)
            return;
        if ((sint32)(mission_limits.asteroid_fragments - 100) < (sint32)frame_vsync_sample)
            count = 1;
    }
    for (fragment_idx = 0; (sint32)fragment_idx < count; ++fragment_idx)
    {
        effect = effects_create_model(pos, (sint32)(sint16)(model_indices.astera + 3));
        effect->category = (uint16)0x6B;
        effect->flags = (uint16)0;
        effect->model.detail_distances = NULL;
        spin_step = random_signed_between(3, 24);
        effect->model.spin[0] = (sint16)spin_step;
        spin_step = random_signed_between(3, 24);
        effect->model.spin[1] = (sint16)spin_step;
        spin_step = random_signed_between(3, 24);
        effect->model.spin[2] = (sint16)spin_step;
        yaw = random_between(0, 0xFFF);
        matrix_rotate_y(&yaw_matrix, &effect->model.rot, 0 - (uint32)yaw);
        pitch = random_between(0, 0xFFF);
        matrix_rotate_x(&yaw_pitch_matrix, &yaw_matrix, pitch);
        roll = random_between(0, 0xFFF);
        matrix_rotate_z(&effect->model.rot, &yaw_pitch_matrix, 0 - (uint32)roll);
        if (fragment_idx == 0 && large_lead_fragment != 0)
        {
            effect->scale = (uint16)-2;
            speed = 0x226;
        }
        else
        {
            effect->scale = (uint16)-3;
            speed = random_between(0x172, 0x1F4);
        }
        effect->vel.vx = (sint32)((uint32)effect->model.rot.m[0][2] * speed) >> 12;
        effect->vel.vy = (sint32)((uint32)effect->model.rot.m[1][2] * speed) >> 12;
        effect->prev_distance = 0x7FFFFFF;
        effect->contact = NULL;
        effect->lifetime = 0x96;
        effect->vel.vz = (sint32)((uint32)effect->model.rot.m[2][2] * speed) >> 12;
        active_fragments += 1;
    }
}

static void debris_init_face(GAME_OBJECT *object, const MOD_FACE *face, uint32 corners)
{
    DEBRIS_PARTICLE *particle = &scene_state.debris[scene_state.next_debris];
    uint32 seed, fade_seed, parent_vel;
    seed = random_streams.scene_seed;
    seed = (sint32)seed >> 1 ^ seed << 3;
    particle->lifetime = (sint16)((seed & 63) + 32);
    particle->corners = (uint16)corners;
    particle->clut = face->clut;
    random_streams.scene_seed = seed;
    particle->page = face->page;
    for (uint32 corner = 0; corner < corners; ++corner)
    {
        particle->uv[corner] = face->uv[corner];
    }
    seed = random_streams.scene_seed;
    seed = (sint32)seed >> 1 ^ seed << 3;
    parent_vel = object->motion.vel.x;
    random_streams.scene_seed = seed;
    particle->vel.x = (sint16)((uint32)((sint32)parent_vel >> 8));
    fade_seed = (sint32)seed >> 1 ^ seed << 3;
    parent_vel = object->motion.vel.y;
    random_streams.scene_seed = fade_seed;
    particle->vel.y = (sint16)((uint32)((sint32)parent_vel >> 8));
    particle->vel.z = (sint16)((uint32)(object->motion.vel.z >> 8));
    particle->fade = (sint16)((fade_seed & 63) + 192);
    particle->mask = (sint16)511;
}

static void debris_rotate_face_vertex(GAME_OBJECT *object, const MOD_FACE *face, const MODEL_GEOMETRY *geometry, uint32 corner, VECTOR *output)
{
    uint32 half_coords[3], vertex_idx, axis, scale_shift, shift_left, scaled_coord;
    SVECTOR input;
    vertex_idx = face->vertex[corner];
    if (vertex_idx >= geometry->vertex_count)
        abort();
    const SVECTOR *point = &geometry->vertices[vertex_idx];
    half_coords[0] = point->vx >> 1;
    half_coords[1] = point->vy >> 1;
    half_coords[2] = point->vz >> 1;
    scale_shift = object->render.scale_shift;
    shift_left = (sint32)scale_shift > 0;
    for (axis = 0; axis < 3; ++axis)
    {
        if (axis != 0)
            scale_shift = object->render.scale_shift;
        if (shift_left)
            scaled_coord = half_coords[axis] << (scale_shift & 31);
        else
        {
            scaled_coord = (sint32)half_coords[axis] >> (((sint32)scale_shift < 0 ? 0 - scale_shift : scale_shift) & 31);
        }
        if (axis == 0)
            input.vx = (sint16)scaled_coord;
        else if (axis == 1)
            input.vy = (sint16)scaled_coord;
        else
            input.vz = (sint16)scaled_coord;
    }
    ApplyRotMatrix(&input, output);
    /* use the SDK's signed IR outputs */
    output->vx = xport_gte_read_data(9);
    output->vy = xport_gte_read_data(10);
    output->vz = xport_gte_read_data(11);
}

void game_emit_debris_expiration_effects(GAME_OBJECT *object)
{
    const MODEL_GEOMETRY *geometry;
    DEBRIS_PARTICLE *particle;
    const MOD_FACE *face;
    uint32 vel_shift, face_idx, corners, object_coord, face_limit, slot, axis, corner;
    uint32 x, y, z, len, vel_delta, world[4][3], center[3], sum, next_slot;
    VECTOR rotated_points[4];
    FUNCTION_MARKER(0x800BE09C, "GAME.OVL");
    geometry = object->mesh;
    vel_shift = (uint32)((sint32)object->render.scale_shift >> 1) + 6;
    sound_play_at_camera(object->motion.coords, 4, 128);
    sound_play_at_camera(object->motion.coords, 4, 128);
    x = object->motion.coords[0];
    y = object->motion.coords[1];
    z = object->motion.coords[2];
    game_emit_projectile_impact(x, y, z);
    if ((sint32)geometry->face_count <= 0)
        return;
    face_idx = 0;
    do
    {
        face = &geometry->faces[face_idx];
        corners = face->corners == 3 ? 3 : 4;
        debris_init_face(object, face, corners);
        SetRotMatrix(&object->rot);
        SetTransMatrix(&object->rot);
        debris_rotate_face_vertex(object, face, geometry, 0, &rotated_points[0]);
        len = vector_len_approx(rotated_points[0].vx, rotated_points[0].vy, rotated_points[0].vz);
        if (len == 0)
            len = 1;
        vel_delta = math_divide_checked((uint32)rotated_points[0].vx << (vel_shift & 31), len);
        slot = scene_state.next_debris;
        particle = &scene_state.debris[slot];
        particle->vel.x = (sint16)((uint32)((uint16)particle->vel.x) + vel_delta);
        vel_delta = math_divide_checked((uint32)rotated_points[0].vy << (vel_shift & 31), len);
        particle->vel.y = (sint16)((uint32)((uint16)particle->vel.y) + vel_delta);
        vel_delta = math_divide_checked((uint32)rotated_points[0].vz << (vel_shift & 31), len);
        particle->vel.z = (sint16)((uint32)((uint16)particle->vel.z) + vel_delta);
        for (corner = 1; corner < corners; ++corner)
        {
            debris_rotate_face_vertex(object, face, geometry, corner, &rotated_points[corner]);
        }
        for (corner = 0; corner < corners; ++corner)
        {
            world[corner][0] = (uint32)rotated_points[corner].vx << 1;
            world[corner][1] = (uint32)rotated_points[corner].vy << 1;
            world[corner][2] = (uint32)rotated_points[corner].vz << 1;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            sum = 0;
            for (corner = 0; corner < corners; ++corner)
            {
                object_coord = object->motion.coords[axis];
                world[corner][axis] += object_coord;
                sum += world[corner][axis];
            }
            center[axis] = corners == 3 ? (uint32)((sint32)sum / 3) : (uint32)((sint32)sum >> 2);
        }
        for (corner = 0; corner < corners; ++corner)
        {
            for (axis = 0; axis < 3; ++axis)
            {
                if (corner == corners - 1 && axis == 2)
                    continue;
                particle->offsets[corner].coords[axis] = (sint16)(world[corner][axis] - center[axis]);
            }
        }
        particle->coords[0] = center[0];
        particle->coords[1] = center[1];
        particle->coords[2] = center[2];
        particle->offsets[corners - 1].z = (sint16)(world[corners - 1][2] - center[2]);
        next_slot = slot + 1;
        scene_state.next_debris = (sint32)next_slot % 256;
        face_limit = geometry->face_count;
        ++face_idx;
    } while ((sint32)face_idx < (sint32)face_limit);
}

static void debris_init_packed_face(GAME_OBJECT *object, const TMD_PRIMITIVE *prim, uint32 corners, uint32 mask)
{
    DEBRIS_PARTICLE *particle = &scene_state.debris[scene_state.next_debris];
    uint32 seed, next_seed, tex_page, tex_u, tex_v, parent_vel, corner;
    seed = random_streams.scene_seed;
    seed = (sint32)seed >> 1 ^ seed << 3;
    particle->lifetime = (sint16)((seed & 63) + 32);
    particle->corners = (uint16)3;
    particle->clut = prim->tex[0].attribute;
    tex_page = prim->tex[1].attribute;
    random_streams.scene_seed = seed;
    particle->page = (uint16)tex_page;
    for (corner = 0; corner < corners; ++corner)
    {
        tex_u = prim->tex[corner].uv.u;
        particle->uv[corner].u = (uint8)tex_u;
    }
    for (corner = 0; corner < corners; ++corner)
    {
        tex_v = prim->tex[corner].uv.v;
        particle->uv[corner].v = (uint8)tex_v;
    }
    if (corners == 3)
    {
        seed = random_streams.scene_seed;
        particle->vel.x = (sint16)((uint32)(object->motion.vel.x >> 8));
        particle->vel.y = (sint16)((uint32)(object->motion.vel.y >> 8));
        parent_vel = object->motion.vel.z;
        next_seed = (sint32)seed >> 1 ^ seed << 3;
        random_streams.scene_seed = next_seed;
        particle->vel.z = (sint16)((uint32)((sint32)parent_vel >> 8));
        random_streams.scene_seed = (sint32)next_seed >> 1 ^ next_seed << 3;
        particle->fade = (sint16)((random_streams.scene_seed & 63) + 192);
        particle->mask = (sint16)mask;
    }
    else
    {
        next_seed = (sint32)random_streams.scene_seed >> 1 ^ random_streams.scene_seed << 3;
        random_streams.scene_seed = next_seed;
        particle->vel.x = (sint16)((uint32)(object->motion.vel.x >> 8));
        seed = (sint32)next_seed >> 1 ^ next_seed << 3;
        parent_vel = object->motion.vel.y;
        random_streams.scene_seed = seed;
        particle->vel.y = (sint16)((uint32)((sint32)parent_vel >> 8));
        particle->vel.z = (sint16)((uint32)(object->motion.vel.z >> 8));
        particle->fade = (sint16)((seed & 63) + 192);
        particle->mask = (sint16)mask;
    }
}

static void debris_rotate_packed_vertex(GAME_OBJECT *object, const TMD_PRIMITIVE *prim, const MODEL_GEOMETRY *geometry, uint32 corner, VECTOR *output)
{
    uint32 half_coords[3], vertex_idx, axis, scale_shift, left_shift, scaled_coord;
    SVECTOR input;
    vertex_idx = (uint32)(sint16)prim->vertex[corner];
    if (vertex_idx >= geometry->vertex_count)
        abort();
    const SVECTOR *point = &geometry->vertices[vertex_idx];
    half_coords[0] = point->vx >> 1;
    half_coords[1] = point->vy >> 1;
    half_coords[2] = point->vz >> 1;
    scale_shift = object->render.scale_shift;
    left_shift = (sint32)scale_shift >= 0;
    for (axis = 0; axis < 3; ++axis)
    {
        if (axis != 0)
            scale_shift = object->render.scale_shift;
        if (left_shift)
            scaled_coord = half_coords[axis] << (scale_shift & 31);
        else
        {
            scaled_coord = (sint32)half_coords[axis] >> (((sint32)scale_shift < 0 ? 0 - scale_shift : scale_shift) & 31);
        }
        if (axis == 0)
            input.vx = (sint16)scaled_coord;
        else if (axis == 1)
            input.vy = (sint16)scaled_coord;
        else
            input.vz = (sint16)scaled_coord;
    }
    ApplyRotMatrix(&input, output);
    output->vx = xport_gte_read_data(9);
    output->vy = xport_gte_read_data(10);
    output->vz = xport_gte_read_data(11);
}

void game_emit_object_debris(GAME_OBJECT *object)
{
    const MODEL_GEOMETRY *geometry;
    DEBRIS_PARTICLE *particle;
    const TMD_PRIMITIVE *prim;
    uint32 mask, vel_shift, prim_count, prim_code, object_coord, x, y, z;
    uint32 prim_idx, corners, corner, axis, len, vel_delta;
    uint32 slot, world[4][3], center[3], sum, next_slot;
    VECTOR rotated_points[4];
    FUNCTION_MARKER(0x800BFC70, "GAME.OVL");
    geometry = object->mesh;
    mask = (sint32)object->render.scale_shift < 0 ? 127 : 511;
    vel_shift = (sint32)object->render.scale_shift < 0 ? 7 : 6;
    sound_play_at_camera(object->motion.coords, 4, 256);
    sound_play_at_camera(object->motion.coords, 4, 128);
    prim_count = geometry->prim_count;
    prim = geometry->prims;
    x = object->motion.coords[0];
    y = object->motion.coords[1];
    z = object->motion.coords[2];
    if ((object->render.flags & 0x10) != 0)
        game_emit_hit_flash(x, y, z);
    else
        game_emit_impact_flash(x, y, z);
    if ((sint32)mission_limits.fragment_limit < (sint32)frame_vsync_sample)
        prim_count = (sint32)prim_count >> 1;
    else
    {
        if ((sint32)mission_limits.fragment_limit < (sint32)render_state.draw_ticks)
            prim_count = (sint32)prim_count >> 1;
        else if ((sint32)(mission_limits.fragment_limit - 30) < (sint32)frame_vsync_sample)
            prim_count = (sint32)(prim_count * 3) >> 2;
    }
    if ((sint32)prim_count <= 0)
        return;
    prim_idx = 0;
    do
    {
        prim_code = prim->code & 0xFC;
        switch (prim_code)
        {
            case 0x24:
                corners = 3;
                break;
            case 0x34:
                corners = 3;
                break;
            case 0x2C:
                corners = 4;
                break;
            case 0x3C:
                corners = 4;
                break;
            default:
                goto next_prim;
        }
        debris_init_packed_face(object, prim, corners, mask);
        SetRotMatrix(&object->rot);
        SetTransMatrix(&object->rot);
        debris_rotate_packed_vertex(object, prim, geometry, 0, &rotated_points[0]);
        len = vector_len_approx(rotated_points[0].vx, rotated_points[0].vy, rotated_points[0].vz);
        if (len == 0)
            len = 1;
        vel_delta = math_divide_checked((uint32)rotated_points[0].vx << vel_shift, len);
        slot = scene_state.next_debris;
        particle = &scene_state.debris[slot];
        particle->vel.x = (sint16)((uint32)((uint16)particle->vel.x) + vel_delta);
        vel_delta = math_divide_checked((uint32)rotated_points[0].vy << vel_shift, len);
        particle->vel.y = (sint16)((uint32)((uint16)particle->vel.y) + vel_delta);
        vel_delta = math_divide_checked((uint32)rotated_points[0].vz << vel_shift, len);
        particle->vel.z = (sint16)((uint32)((uint16)particle->vel.z) + vel_delta);
        for (corner = 1; corner < corners; ++corner)
        {
            debris_rotate_packed_vertex(object, prim, geometry, corner, &rotated_points[corner]);
        }
        for (corner = 0; corner < corners; ++corner)
        {
            world[corner][0] = (uint32)rotated_points[corner].vx << 1;
            world[corner][1] = (uint32)rotated_points[corner].vy << 1;
            world[corner][2] = (uint32)rotated_points[corner].vz << 1;
        }
        for (axis = 0; axis < 3; ++axis)
        {
            sum = 0;
            for (corner = 0; corner < corners; ++corner)
            {
                object_coord = object->motion.coords[axis];
                world[corner][axis] += object_coord;
                sum += world[corner][axis];
            }
            center[axis] = (sint32)sum / (sint32)corners;
        }
        for (corner = 0; corner < corners; ++corner)
        {
            for (axis = 0; axis < 3; ++axis)
            {
                if (corner == corners - 1 && axis == 2)
                    continue;
                particle->offsets[corner].coords[axis] = (sint16)(world[corner][axis] - center[axis]);
            }
        }
        particle->coords[0] = center[0];
        particle->coords[1] = center[1];
        particle->coords[2] = center[2];
        particle->offsets[corners - 1].z = (sint16)(world[corners - 1][2] - center[2]);
        next_slot = slot + 1;
        scene_state.next_debris = (sint32)next_slot % 256;
    next_prim:
        ++prim_idx;
        ++prim;
    } while ((sint32)prim_idx < (sint32)prim_count);
}
