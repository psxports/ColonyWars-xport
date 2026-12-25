#include "game_functions.h"

typedef char sky_cell_layout_check[sizeof(SVECTOR) == 4 * sizeof(sint16) && offsetof(SVECTOR, pad) == 6 ? 1 : -1];

SKY_MESH sky_mesh;
sint16 radial_mesh_active;

static void game_scale_sky_cell(uint32 *cell, uint32 factor)
{
    uint32 color, red, green, blue;
    color = *cell;
    red = (uint32)((sint32)((color & 0xFF) * factor) >> 8);
    green = (uint32)((sint32)(((color & 0xFF00) >> 8) * factor) >> 8);
    blue = (uint32)((sint32)((uint32)((sint32)color >> 16) * factor) >> 8);
    *cell = red + (green << 8) + (blue << 16);
}

static void game_add_sky_cell_color(uint32 *cell, uint32 addition)
{
    uint32 color, red, green, blue;
    color = *cell;
    red = (addition & 0xFF) + (color & 0xFF);
    green = ((addition & 0xFF00) + (color & 0xFF00)) >> 8;
    blue = ((addition & 0xFF0000) + (color & 0xFF0000)) >> 16;
    if (red >= 256) red = 255;
    if (green >= 256) green = 255;
    if (blue >= 256) blue = 255;
    *cell = red + (green << 8) + (blue << 16);
}

void game_generate_scene_sky(uint32 seed, uint32 color, uint32 second_color, uint32 third_color, uint32 fourth_color)
{
    uint32 colors[4], sums[4], heights[4];
    sint16 *cell;
    const sint16 *first, *second, *third, *fourth;
    SVECTOR *vertex;
    uint32 row, column, step, end_row, end_column, fill_row, fill_column, channel, component;
    uint32 random, mask, half, value, mode, level, initial_mode, stripe, stripe_count, offset;
    uint32 palette[6], factor, cosine, product, x, y, z;
    sint32 contributions[3], height, result, elevation, azimuth;
    VECTOR up;
    SVECTOR angles;
    MATRIX rotation;
    FUNCTION_MARKER(0x800E2E70, "GAME.OVL");
    initial_mode = sky_mesh.sun_type;
    if (initial_mode != 0) {
        x = (uint32)sky_mesh.sun_position.vx; y = (uint32)sky_mesh.sun_position.vy; z = (uint32)sky_mesh.sun_position.vz;
        game_orient_radial_mesh(0 - x, 0 - y, 0 - z);
    }
    sky_projection = &projection_workspace;
    for (row = 0; row < 32; ++row) {
        for (column = 0; column < 32; ++column) {
            cell = sky_mesh.heights[row * 32 + column];
            cell[0] = 0;
            cell[1] = 0;
            cell[2] = 0;
            cell[3] = 0;
        }
    }
    random_streams.scene_seed = (uint32)(seed);
    for (step = 16; step != 0; step >>= 1) {
        mask = (step << 4) & 0x7FFF; half = (step << 4) >> 1;
        for (row = 0; row < 32; row += step) {
            end_row = row + step;
            for (column = 0; column < 32; column += step) {
                end_column = column + step;
                first = sky_mesh.heights[row * 32 + column];
                second = sky_mesh.heights[(end_row & 31) * 32 + column];
                third = sky_mesh.heights[(end_row & 31) * 32 + (end_column & 31)];
                fourth = sky_mesh.heights[row * 32 + (end_column & 31)];
                sums[0] = (uint32)first[0]; value = (uint32)second[0]; sums[0] += value;
                value = (uint32)third[0]; sums[0] += value; value = (uint32)fourth[0];
                sums[0] += value;
                sums[1] = (uint32)first[1]; value = (uint32)second[1];
                sums[1] += value; value = (uint32)fourth[1];
                height = third[1]; sums[1] += (uint32)height + value;
                sums[2] = (uint32)fourth[2]; value = (uint32)first[2];
                height = second[2]; sums[2] += value + (uint32)height;
                value = (uint32)third[2]; sums[2] += value;
                sums[3] = (uint32)first[3]; value = (uint32)second[3];
                height = third[3]; sums[3] += value + (uint32)height;
                value = (uint32)fourth[3]; sums[3] += value;
                random = random_streams.scene_seed;
                for (channel = 0; channel < 4; ++channel) {
                    random = (uint32)((sint32)random >> 1) ^ (random << 3);
                    heights[channel] = (uint32)((sint32)sums[channel] >> 2) + (random & mask) - half;
                }
                random_streams.scene_seed = (uint32)(random);
                for (fill_row = row; fill_row < end_row; ++fill_row) {
                    for (fill_column = column; fill_column < end_column; ++fill_column) {
                        cell = sky_mesh.heights[fill_row * 32 + fill_column];
                        cell[0] = (sint16)heights[0]; cell[1] = (sint16)heights[1];
                        cell[2] = (sint16)heights[2]; cell[3] = (sint16)heights[3];
                    }
                }
            }
        }
    }
    colors[0] = color; colors[1] = second_color; colors[2] = third_color; colors[3] = fourth_color;
    for (row = 0; row < 32; ++row) {
        for (column = 0; column < 32; ++column) {
            cell = sky_mesh.heights[row * 32 + column];
            contributions[0] = 0; contributions[1] = 0; contributions[2] = 0;
            for (channel = 0; channel < 4; ++channel) {
                height = cell[channel];
                height >>= 1;
                cell[channel] = (sint16)height;
                if (channel != 3) height = cell[channel];
                for (component = 0; component < 3; ++component) {
                    product = ((colors[channel] >> (component * 8)) & 0xFF) * (uint32)height;
                    contributions[component] += (sint32)product >> 8;
                }
            }
            value = 0;
            for (component = 0; component < 3; ++component) {
                result = contributions[component] >> 1;
                if (result >= 256) result = 255;
                if (result < 0) result = 0;
                value += (uint32)result << (component * 8);
            }
            sky_mesh.colors[row * 32 + column] = value;
        }
    }
    for (channel = 0; channel < 6; ++channel)
    {
        palette[channel] = 0;
    }
    level = sky_mesh.sun_size; mode = sky_mesh.sun_type;
    for (column = 0; column < 32; ++column) {
        if (mode == 0) {
            for (row = 0; row < 5; ++row)
            {
                game_scale_sky_cell(&sky_mesh.colors[row * 32 + column], row * 51);
            }
        } else {
            if (mode == 1) {
                palette[0] = 0xFFFFFF; palette[1] = 0xFFFF; palette[2] = 0x80FF;
                palette[3] = 0xFF; palette[4] = 0x80; palette[5] = 0x50;
            }
            if (mode == 2) {
                palette[0] = 0xFFFFFF; palette[1] = 0x20FF; palette[2] = 0xE0;
                palette[3] = 0x80; palette[4] = 0x40; palette[5] = 0x10;
            }
            if (mode == 3) {
                palette[0] = 0xFFFFFF; palette[1] = 0xFF00FF; palette[2] = 0xE000E0;
                palette[3] = 0x800080; palette[4] = 0x400040; palette[5] = 0x100010;
            }
            stripe_count = (sint32)level >= 151 ? 10 : ((sint32)level >= 121 ? 8 : ((sint32)level >= 80 ? 6 : 0));
            for (row = 0; row < stripe_count; ++row) {
                if (stripe_count == 10) {
                    stripe = row < 4 ? palette[0] : (row == 9 ? 0 : palette[row - 3]);
                } else if (stripe_count == 8) {
                    stripe = row < 2 ? palette[0] : (row == 7 ? 0 : palette[row - 1]);
                } else {
                    stripe = row < 2 ? palette[0] : (row == 2 ? palette[1] : (row == 3 ? palette[3] : (row == 4 ? palette[5] : 0)));
                }
                game_add_sky_cell_color(&sky_mesh.colors[row * 32 + column], stripe);
            }
        }
        offset = radial_mesh_active == 0 ? 31 : 23;
        for (row = 0; row < 7; ++row) {
            factor = (row * 255) / 7;
            game_scale_sky_cell(&sky_mesh.colors[(offset - row) * 32 + column], factor);
        }
        if (offset == 23) {
            for (row = 0; row < 8; ++row)
            {
                sky_mesh.colors[(31 - row) * 32 + column] = 0;
            }
        }
    }
    for (row = 0; row < 32; ++row) {
        elevation = -1024 + (sint32)row * 64;
        for (column = 0; column < 32; ++column) {
            azimuth = (sint32)column * 128;
            vertex = &sky_mesh.environment[row * 32 + column];
            cosine = (uint32)((sint32)((uint32)rcos(elevation) << 12) >> 12);
            product = cosine * (uint32)rsin(azimuth);
            vertex->vx = (sint16)((sint32)product >> 12);
            vertex->vy = (sint16)rsin(elevation);
            cosine = (uint32)((sint32)((uint32)rcos(elevation) << 12) >> 12);
            product = cosine * (uint32)rcos(azimuth);
            vertex->vz = (sint16)((sint32)product >> 12);
        }
    }
    up.vx = 0; up.vy = 4096; up.vz = 0;
    matrix_basis_from_vectors(&sky_mesh.radial_offset, &up, &sky_mesh.environment_rotation);
    angles.vx = 1024; angles.vy = 0; angles.vz = 0;
    RotMatrixYXZ(&angles, &rotation);
    MulMatrix0(&sky_mesh.environment_rotation, &rotation, &sky_mesh.environment_rotation);
}

void game_draw_environment_mesh(void)
{
    MATRIX rotation;
    sint32 screen[3], depths[3], flags, projection, last_depth;
    PROJECTION_WORKSPACE *projection_data;
    uint32 batch, index, row, column, rows, next_row, next_column;
    uint32 first, second, third, fourth, first_color, second_color, third_color, fourth_color;
    uint32 packet, value, ordering;
    POLY_G4 *primitive;
    FUNCTION_MARKER(0x800E3C58, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    MulMatrix0(&camera_state.view,
        &sky_mesh.environment_rotation, &rotation);
    SetRotMatrix(&rotation);
    SetTransMatrix(&camera_state.render);
    projection_data = sky_projection;
    for (batch = 0u; batch < 341u; ++batch) {
        gte_project3_full_depth(&sky_mesh.environment[batch * 3], screen, depths, &flags);
        for (index = 0u; index < 3u; ++index)
        {
            geometry_workspace.screen[batch * 3 + index] = screen[index];
        }
        for (index = 0u; index < 3u; ++index)
        {
            projection_data->vertex_depth[batch * 3 + index] = (uint16)depths[index];
        }
        projection_flags.groups[batch] = (uint16)((uint32)flags >> 12);
    }
    last_depth = RotTransPers(&sky_mesh.environment[1023],
        &geometry_workspace.screen[1023], &projection, &flags);
    sky_projection->vertex_depth[1023] = (uint16)((uint32)last_depth << 2);
    rows = radial_mesh_active != 0 ? 23u : 31u;
    for (row = 0u; row < rows; ++row) {
        next_row = (row + 1u) & 31u;
        for (column = 0u; column < 32u; ++column) {
            first = row * 32u + column;
            if ((sint16)sky_projection->vertex_depth[first] < 2401)
                continue;
            next_column = (column + 1u) & 31u;
            second = row * 32u + next_column;
            third = next_row * 32u + column;
            fourth = next_row * 32u + next_column;
            second_color = sky_mesh.colors[second];
            first_color = sky_mesh.colors[first];
            third_color = sky_mesh.colors[third];
            fourth_color = sky_mesh.colors[fourth];
            if ((sint32)(first_color | second_color | third_color | fourth_color) <= 0)
                continue;
            packet = r_u32(0x80040690u);
            w_u32(0x80040690u, packet + 36u);
            primitive = psx_addr(packet, sizeof(*primitive));
            value = geometry_workspace.points[first].xy;
            primitive->p[0].xy.xy = value;
            value = geometry_workspace.points[second].xy;
            primitive->p[1].xy.xy = value;
            value = geometry_workspace.points[third].xy;
            primitive->p[2].xy.xy = value;
            value = geometry_workspace.points[fourth].xy;
            primitive->p[0].rgbc.rgbc = first_color;
            primitive->p[1].rgbc.rgbc = second_color;
            primitive->p[2].rgbc.rgbc = third_color;
            primitive->p[3].rgbc.rgbc = fourth_color;
            primitive->p[3].xy.xy = value;
            SetPolyG4(primitive);
            ordering = r_u32(0x8004608Cu);
            AddPrim(psx_addr(ordering + 0x45ACu, 4u), primitive);
        }
    }
}
