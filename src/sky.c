#include <stdlib.h>
#include <string.h>

#include "game_functions.h"
#include "hd.h"

static void sky_orient_radial_mesh(uint32 x, uint32 y, uint32 z);

typedef char sky_cell_layout_check[sizeof(SVECTOR) == 4 * sizeof(sint16) && offsetof(SVECTOR, pad) == 6 ? 1 : -1];

SKY_MESH sky_mesh;
sint16 radial_mesh_active;

static void sky_scale_cell(uint32 *cell, uint32 factor)
{
    uint32 color, r, g, b;
    color = *cell;
    r = (sint32)((color & 0xFF) * factor) >> 8;
    g = (sint32)(((color & 0xFF00) >> 8) * factor) >> 8;
    b = (sint32)(((sint32)color >> 16) * factor) >> 8;
    *cell = r + (g << 8) + (b << 16);
}

static void sky_add_cell_color(uint32 *cell, uint32 addition)
{
    uint32 color, r, g, b;
    color = *cell;
    r = (addition & 0xFF) + (color & 0xFF);
    g = ((addition & 0xFF00) + (color & 0xFF00)) >> 8;
    b = ((addition & 0xFF0000) + (color & 0xFF0000)) >> 16;
    if (r >= 256)
        r = 255;
    if (g >= 256)
        g = 255;
    if (b >= 256)
        b = 255;
    *cell = r + (g << 8) + (b << 16);
}

static void sky_generate(uint32 seed, uint32 color0, uint32 color1, uint32 color2, uint32 color3)
{
    uint32 colors[4], sums[4], heights[4];
    sint16 *cell;
    const sint16 *cell00, *cell10, *cell11, *cell01;
    SVECTOR *vertex;
    uint32 row, column, step, end_row, end_column, fill_row, fill_column, channel, component;
    uint32 random, packed_color, sun_type, sun_size, stripe_color, stripe_count, fade_row;
    uint32 sun_pal[6], fade, c, weighted_height, radial_xz;
    sint32 contributions[3], height, intensity, elevation, azimuth;
    VECTOR up;
    SVECTOR angles;
    MATRIX matrix;
    FUNCTION_MARKER(0x800E2E70, "GAME.OVL");
    if (sky_mesh.sun_type != 0)
    {
        sky_orient_radial_mesh(0 - ((uint32)sky_mesh.sun_pos.vx), 0 - ((uint32)sky_mesh.sun_pos.vy), 0 - ((uint32)sky_mesh.sun_pos.vz));
    }
    sky_proj = &proj_workspace;
    for (row = 0; row < 32; ++row)
    {
        for (column = 0; column < 32; ++column)
        {
            cell = sky_mesh.heights[row * 32 + column];
            cell[0] = 0;
            cell[1] = 0;
            cell[2] = 0;
            cell[3] = 0;
        }
    }
    random_streams.scene_seed = seed;
    for (step = 16; step != 0; step >>= 1)
    {
        for (row = 0; row < 32; row += step)
        {
            end_row = row + step;
            for (column = 0; column < 32; column += step)
            {
                end_column = column + step;
                cell00 = sky_mesh.heights[row * 32 + column];
                cell10 = sky_mesh.heights[(end_row & 31) * 32 + column];
                cell11 = sky_mesh.heights[(end_row & 31) * 32 + (end_column & 31)];
                cell01 = sky_mesh.heights[row * 32 + (end_column & 31)];
                sums[0] = cell00[0];
                sums[0] += cell10[0];
                sums[0] += cell11[0];
                sums[0] += cell01[0];
                sums[1] = cell00[1];
                sums[1] += cell10[1];
                sums[1] += cell11[1] + cell01[1];
                sums[2] = cell01[2];
                sums[2] += cell00[2] + cell10[2];
                sums[2] += cell11[2];
                sums[3] = cell00[3];
                sums[3] += cell10[3] + cell11[3];
                sums[3] += cell01[3];
                random = random_streams.scene_seed;
                for (channel = 0; channel < 4; ++channel)
                {
                    random = (sint32)random >> 1 ^ random << 3;
                    heights[channel] = ((sint32)sums[channel] >> 2) + (random & (step << 4 & 0x7FFF)) - ((step << 4) >> 1);
                }
                random_streams.scene_seed = random;
                for (fill_row = row; fill_row < end_row; ++fill_row)
                {
                    for (fill_column = column; fill_column < end_column; ++fill_column)
                    {
                        cell = sky_mesh.heights[fill_row * 32 + fill_column];
                        cell[0] = (sint16)heights[0];
                        cell[1] = (sint16)heights[1];
                        cell[2] = (sint16)heights[2];
                        cell[3] = (sint16)heights[3];
                    }
                }
            }
        }
    }
    colors[0] = color0;
    colors[1] = color1;
    colors[2] = color2;
    colors[3] = color3;
    for (row = 0; row < 32; ++row)
    {
        for (column = 0; column < 32; ++column)
        {
            cell = sky_mesh.heights[row * 32 + column];
            contributions[0] = 0;
            contributions[1] = 0;
            contributions[2] = 0;
            for (channel = 0; channel < 4; ++channel)
            {
                height = cell[channel];
                height >>= 1;
                cell[channel] = (sint16)height;
                if (channel != 3)
                    height = cell[channel];
                for (component = 0; component < 3; ++component)
                {
                    weighted_height = (colors[channel] >> (component * 8) & 0xFF) * height;
                    contributions[component] += (sint32)weighted_height >> 8;
                }
            }
            packed_color = 0;
            for (component = 0; component < 3; ++component)
            {
                intensity = contributions[component] >> 1;
                if (intensity >= 256)
                    intensity = 255;
                if (intensity < 0)
                    intensity = 0;
                packed_color += (uint32)intensity << (component * 8);
            }
            sky_mesh.colors[row * 32 + column] = packed_color;
        }
    }
    for (channel = 0; channel < 6; ++channel)
    {
        sun_pal[channel] = 0;
    }
    sun_size = sky_mesh.sun_size;
    sun_type = sky_mesh.sun_type;
    for (column = 0; column < 32; ++column)
    {
        if (sun_type == 0)
        {
            for (row = 0; row < 5; ++row)
            {
                sky_scale_cell(&sky_mesh.colors[row * 32 + column], row * 51);
            }
        }
        else
        {
            if (sun_type == 1)
            {
                sun_pal[0] = 0xFFFFFF;
                sun_pal[1] = 0xFFFF;
                sun_pal[2] = 0x80FF;
                sun_pal[3] = 0xFF;
                sun_pal[4] = 0x80;
                sun_pal[5] = 0x50;
            }
            if (sun_type == 2)
            {
                sun_pal[0] = 0xFFFFFF;
                sun_pal[1] = 0x20FF;
                sun_pal[2] = 0xE0;
                sun_pal[3] = 0x80;
                sun_pal[4] = 0x40;
                sun_pal[5] = 0x10;
            }
            if (sun_type == 3)
            {
                sun_pal[0] = 0xFFFFFF;
                sun_pal[1] = 0xFF00FF;
                sun_pal[2] = 0xE000E0;
                sun_pal[3] = 0x800080;
                sun_pal[4] = 0x400040;
                sun_pal[5] = 0x100010;
            }
            stripe_count = (sint32)sun_size >= 151 ? 10 : ((sint32)sun_size >= 121 ? 8 : ((sint32)sun_size >= 80 ? 6 : 0));
            for (row = 0; row < stripe_count; ++row)
            {
                if (stripe_count == 10)
                {
                    stripe_color = row < 4 ? sun_pal[0] : (row == 9 ? 0 : sun_pal[row - 3]);
                }
                else if (stripe_count == 8)
                {
                    stripe_color = row < 2 ? sun_pal[0] : (row == 7 ? 0 : sun_pal[row - 1]);
                }
                else
                {
                    stripe_color = row < 2 ? sun_pal[0] : (row == 2 ? sun_pal[1] : (row == 3 ? sun_pal[3] : (row == 4 ? sun_pal[5] : 0)));
                }
                sky_add_cell_color(&sky_mesh.colors[row * 32 + column], stripe_color);
            }
        }
        fade_row = radial_mesh_active == 0 ? 31 : 23;
        for (row = 0; row < 7; ++row)
        {
            fade = row * 255 / 7;
            sky_scale_cell(&sky_mesh.colors[(fade_row - row) * 32 + column], fade);
        }
        if (fade_row == 23)
        {
            for (row = 0; row < 8; ++row)
            {
                sky_mesh.colors[(31 - row) * 32 + column] = 0;
            }
        }
    }
    for (row = 0; row < 32; ++row)
    {
        elevation = -1024 + (sint32)row * 64;
        for (column = 0; column < 32; ++column)
        {
            azimuth = (sint32)column * 128;
            vertex = &sky_mesh.environment[row * 32 + column];
            c = (sint32)((uint32)rcos(elevation) << 12) >> 12;
            radial_xz = c * rsin(azimuth);
            vertex->vx = (sint16)((sint32)radial_xz >> 12);
            vertex->vy = (sint16)rsin(elevation);
            c = (sint32)((uint32)rcos(elevation) << 12) >> 12;
            radial_xz = c * rcos(azimuth);
            vertex->vz = (sint16)((sint32)radial_xz >> 12);
        }
    }
    up.vx = 0;
    up.vy = ONE;
    up.vz = 0;
    matrix_basis_from_vectors(&sky_mesh.radial_offset, &up, &sky_mesh.environment_matrix);
    angles.vx = 1024;
    angles.vy = 0;
    angles.vz = 0;
    RotMatrixYXZ(&angles, &matrix);
    MulMatrix0(&sky_mesh.environment_matrix, &matrix, &sky_mesh.environment_matrix);
}

void sky_draw_environment(void)
{
    MATRIX matrix;
    sint32 scr[3], depths[3], flags, proj, last_depth;
    PROJECTION_WORKSPACE *proj_data;
    uint32 batch, lane, row, column, rows, next_row, next_column;
    uint32 v0, v1, v2, v3, color0, color1, color2, color3;
    uint32 packet_offset, xy;
    uint32 *ot;
    POLY_G4 *poly;
    FUNCTION_MARKER(0x800E3C58, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    if (hd_active())
    {
        hd_capture_sky();
        return;
    }
    MulMatrix0(&camera_state.view, &sky_mesh.environment_matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&camera_state.render);
    proj_data = sky_proj;
    for (batch = 0; batch < 341; ++batch)
    {
        gte_project3_full_depth(&sky_mesh.environment[batch * 3], scr, depths, &flags);
        for (lane = 0; lane < 3; ++lane)
        {
            geometry_workspace.scr[batch * 3 + lane] = scr[lane];
        }
        for (lane = 0; lane < 3; ++lane)
        {
            proj_data->vertex_depth[batch * 3 + lane] = (uint16)depths[lane];
        }
        proj_flags.grps[batch] = (uint16)((uint32)flags >> 12);
    }
    last_depth = RotTransPers(&sky_mesh.environment[1023], &geometry_workspace.scr[1023], &proj, &flags);
    sky_proj->vertex_depth[1023] = (uint16)((uint32)last_depth << 2);
    rows = radial_mesh_active != 0 ? 23 : 31;
    for (row = 0; row < rows; ++row)
    {
        next_row = row + 1 & 31;
        for (column = 0; column < 32; ++column)
        {
            v0 = row * 32 + column;
            if ((sint16)sky_proj->vertex_depth[v0] < 2401)
                continue;
            next_column = column + 1 & 31;
            v1 = row * 32 + next_column;
            v2 = next_row * 32 + column;
            v3 = next_row * 32 + next_column;
            color1 = sky_mesh.colors[v1];
            color0 = sky_mesh.colors[v0];
            color2 = sky_mesh.colors[v2];
            color3 = sky_mesh.colors[v3];
            if ((sint32)(color0 | color1 | color2 | color3) <= 0)
                continue;
            packet_offset = render_state.list->used;
            render_state.list->used = packet_offset + 36;
            poly = render_packet_at(render_state.list, packet_offset, sizeof(*poly));
            xy = geometry_workspace.points[v0].xy;
            poly->p[0].xy.xy = xy;
            xy = geometry_workspace.points[v1].xy;
            poly->p[1].xy.xy = xy;
            xy = geometry_workspace.points[v2].xy;
            poly->p[2].xy.xy = xy;
            xy = geometry_workspace.points[v3].xy;
            poly->p[0].rgbc.rgbc = color0;
            poly->p[1].rgbc.rgbc = color1;
            poly->p[2].rgbc.rgbc = color2;
            poly->p[3].rgbc.rgbc = color3;
            poly->p[3].xy.xy = xy;
            SetPolyG4(poly);
            ot = hd_active() ? NULL : render_state.active->ot;
            render_enqueue(hd_active() ? NULL : ot + 4431, poly, LAYER_SKY);
        }
    }
}

static void sky_orient_radial_mesh(uint32 x, uint32 y, uint32 z)
{
    VECTOR dir = {0}, reference = {0}, reference_n = {0}, basis_x = {0}, basis_y = {0};
    FUNCTION_MARKER(0x800907D0, "GAME.OVL");
    for (;;)
    {
        if ((sint32)((sint32)x < 0 ? 0 - x : x) <= 32000 && (sint32)((sint32)y < 0 ? 0 - y : y) <= 32000 && (sint32)((sint32)z < 0 ? 0 - z : z) <= 32000)
            break;
        x = (sint32)x >> 1;
        y = (sint32)y >> 1;
        z = (sint32)z >> 1;
    }
    dir.vx = x;
    dir.vy = y;
    dir.vz = z;
    vector_normalize(&dir, &dir);
    sky_mesh.radial_offset.vx = (sint32)((uint32)dir.vx * 1500) >> 12;
    sky_mesh.radial_offset.vy = (sint32)((uint32)dir.vy * 1500) >> 12;
    sky_mesh.radial_offset.vz = (sint32)((uint32)dir.vz * 1500) >> 12;
    dir.vx = 0 - (uint32)dir.vx;
    dir.vy = 0 - (uint32)dir.vy;
    dir.vz = 0 - (uint32)dir.vz;
    reference.vx = dir.vz;
    reference.vy = dir.vx;
    reference.vz = dir.vy;
    vector_normalize(&reference, &reference_n);
    OuterProduct12(&dir, &reference_n, &basis_x);
    vector_normalize(&basis_x, &basis_x);
    OuterProduct12(&dir, &basis_x, &basis_y);
    vector_normalize(&basis_y, &basis_y);
    sky_mesh.radial_matrix.t[0] = 0;
    sky_mesh.radial_matrix.t[1] = 0;
    sky_mesh.radial_matrix.t[2] = 0;
    sky_mesh.radial_matrix.m[0][0] = (sint16)basis_x.vx;
    sky_mesh.radial_matrix.m[1][0] = (sint16)basis_x.vy;
    sky_mesh.radial_matrix.m[2][0] = (sint16)basis_x.vz;
    sky_mesh.radial_matrix.m[0][1] = (sint16)basis_y.vx;
    sky_mesh.radial_matrix.m[1][1] = (sint16)basis_y.vy;
    sky_mesh.radial_matrix.m[2][1] = (sint16)basis_y.vz;
    sky_mesh.radial_matrix.m[0][2] = (sint16)dir.vx;
    sky_mesh.radial_matrix.m[1][2] = (sint16)dir.vy;
    sky_mesh.radial_matrix.m[2][2] = (sint16)dir.vz;
}

static sint32 sky_radial_tex_coord(uint32 coord)
{
    return (sint32)((((coord << 3) - coord) << 5) - coord) / 2048;
}

void sky_init_radial_mesh(uint32 x, uint32 y, uint32 z)
{
    SVECTOR *vertex, *next_sector;
    POLY_GT4 *poly;
    uint32 reservation, sector, ring, bank, base_u, base_v;
    uint32 radius, jittered_radius, radial_xy, seed, page_x, page_y, clut_x, clut_y;
    sint32 height, rise, inner_r, inner_g, inner_b, outer_r, outer_g, outer_b;
    sint32 uv[8];
    FUNCTION_MARKER(0x80090A38, "GAME.OVL");
    reservation = heap_alloc_back(0x6800);
    if (!reservation)
        abort();
    sky_mesh.radial_reservation = reservation;
    sky_mesh.warphole_ticks = 0;
    sky_orient_radial_mesh(x, y, z);
    base_u = mesh_effect_tex[31].u;
    base_v = mesh_effect_tex[31].v;
    for (sector = 0; sector < 16; ++sector)
    {
        height = 0;
        rise = 150;
        radius = 64;
        for (ring = 0; ring < 16; ++ring)
        {
            vertex = &sky_mesh.radial_vertices[sector][ring];
            radial_xy = radius * rsin(sector * 0x100);
            vertex->vx = (sint16)((sint32)radial_xy >> 12);
            radial_xy = radius * rcos(sector * 0x100);
            vertex->vz = (sint16)height;
            height += rise;
            rise -= 16;
            vertex->vy = (sint16)((sint32)radial_xy >> 12);
            if (rise < 0)
                rise = 0;
            radius += 64;
        }
    }
    for (sector = 0; sector < 16; ++sector)
    {
        for (ring = 0; ring < 15; ++ring)
        {
            for (bank = 0; bank < 2; ++bank)
            {
                vertex = &sky_mesh.radial_vertices[sector][ring];
                next_sector = &sky_mesh.radial_vertices[sector + 1 & 15][ring];
                uv[0] = vertex->vx + 1024;
                uv[2] = next_sector->vx + 1024;
                uv[3] = next_sector->vy + 1024;
                uv[4] = vertex[1].vx + 1024;
                uv[6] = next_sector[1].vx + 1024;
                uv[7] = next_sector[1].vy + 1024;
                uv[1] = vertex->vy + 1024;
                uv[5] = vertex[1].vy + 1024;
                poly = &sky_mesh.radial_packets[sector][ring][bank];
                uv[0] = sky_radial_tex_coord(uv[0]);
                uv[2] = sky_radial_tex_coord(uv[2]);
                uv[4] = sky_radial_tex_coord(uv[4]);
                uv[6] = sky_radial_tex_coord(uv[6]);
                uv[1] = sky_radial_tex_coord(uv[1]);
                uv[3] = sky_radial_tex_coord(uv[3]);
                uv[5] = sky_radial_tex_coord(uv[5]);
                uv[7] = sky_radial_tex_coord(uv[7]);
                SetPolyGT4(poly);
                if (ring == 0)
                {
                    inner_r = inner_g = inner_b = 0;
                }
                else
                {
                    inner_r = (16 - ring) * (111 - ring) / 16;
                    if (inner_r >= 256)
                        inner_r = 255;
                    inner_b = (16 - ring) * (ring * 16 + 96) / 16;
                    if (inner_b >= 256)
                        inner_b = 255;
                    inner_g = (inner_r + inner_b) >> 1;
                }
                poly->p[0].rgbc.r = (uint8)inner_r;
                poly->p[0].rgbc.g = (uint8)inner_g;
                poly->p[0].rgbc.b = (uint8)inner_b;
                poly->p[1].rgbc.r = (uint8)inner_r;
                poly->p[1].rgbc.g = (uint8)inner_g;
                poly->p[1].rgbc.b = (uint8)inner_b;
                if (ring == 14)
                {
                    outer_r = outer_g = outer_b = 0;
                }
                else
                {
                    outer_r = (15 - ring) * (110 - ring) / 16;
                    if (outer_r >= 256)
                        outer_r = 255;
                    outer_b = (15 - ring) * ((ring + 1) * 16 + 96) / 16;
                    if (outer_b >= 256)
                        outer_b = 255;
                    outer_g = (outer_r + outer_b) >> 1;
                }
                poly->p[2].rgbc.r = (uint8)outer_r;
                poly->p[2].rgbc.g = (uint8)outer_g;
                poly->p[2].rgbc.b = (uint8)outer_b;
                poly->p[3].rgbc.r = (uint8)outer_r;
                poly->p[3].rgbc.g = (uint8)outer_g;
                poly->p[3].rgbc.b = (uint8)outer_b;
                poly->p[0].uv.u = (uint8)(base_u + uv[0]);
                poly->p[0].uv.v = (uint8)(base_v + uv[1]);
                poly->p[1].uv.u = (uint8)(base_u + uv[2]);
                poly->p[1].uv.v = (uint8)(base_v + uv[3]);
                poly->p[2].uv.u = (uint8)(base_u + uv[4]);
                poly->p[2].uv.v = (uint8)(base_v + uv[5]);
                poly->p[3].uv.u = (uint8)(base_u + uv[6]);
                poly->p[3].uv.v = (uint8)(base_v + uv[7]);
                page_x = mesh_effect_tex[31].page_x;
                page_y = mesh_effect_tex[31].page_y;
                poly->p[1].attr = GetTPage(0, 1, page_x, page_y);
                clut_x = mesh_effect_tex[31].clut_x;
                clut_y = mesh_effect_tex[31].clut_y;
                poly->p[0].attr = GetClut(clut_x, clut_y);
            }
        }
    }
    for (sector = 0; sector < 16; ++sector)
    {
        height = 0;
        rise = 150;
        radius = 64;
        for (ring = 0; ring < 16; ++ring)
        {
            seed = random_streams.scene_seed;
            seed = (sint32)seed >> 1 ^ seed << 3;
            jittered_radius = radius + (seed & 0x7FFF) % (radius >> 4);
            random_streams.scene_seed = seed;
            radial_xy = jittered_radius * rsin(sector * 0x100);
            vertex = &sky_mesh.radial_vertices[sector][ring];
            vertex->vx = (sint16)((sint32)radial_xy >> 12);
            radial_xy = jittered_radius * rcos(sector * 0x100);
            vertex->vz = (sint16)height;
            height += rise;
            rise -= 16;
            vertex->vy = (sint16)((sint32)radial_xy >> 12);
            if (rise < 0)
                rise = 0;
            radius += 64;
        }
    }
}

void sky_draw_radial_mesh(uint32 phase)
{
    SVECTOR spin_angles, origin;
    MATRIX matrix, view;
    VECTOR translation;
    sint32 origin_scr, proj, flags;
    uint32 frame, offset_y, sector, ring, v0, v1, v2, v3;
    POLY_GT4 *poly;
    uint32 scr_coord;
    uint32 *ot;
    FUNCTION_MARKER(0x80090434, "GAME.OVL");
    spin_angles.vx = 256;
    frame = frame_number;
    spin_angles.vy = 128;
    spin_angles.vz = (sint16)(frame << 1);
    if ((sint32)phase >= 16)
        phase = 30 - phase;
    if ((sint32)phase <= 0)
        return;
    RotMatrix(&spin_angles, &matrix);
    MulMatrix0(&camera_state.view, &sky_mesh.radial_matrix, &view);
    MulMatrix0(&view, &matrix, &view);
    offset_y = sky_mesh.radial_offset.vy;
    translation.vx = (sint32)(sky_mesh.radial_offset.vx * 300u) >> 8;
    translation.vy = (sint32)(offset_y * 300) >> 8;
    translation.vz = (sint32)(sky_mesh.radial_offset.vz * 300u) >> 8;
    ApplyMatrixLV(&camera_state.view, &translation, &translation);
    camera_state.render.t[0] = translation.vx;
    camera_state.render.t[1] = translation.vy;
    camera_state.render.t[2] = translation.vz;
    SetRotMatrix(&view);
    SetTransMatrix(&camera_state.render);
    origin.vx = 0;
    origin.vy = 0;
    origin.vz = 0;
    if (RotTransPers(&origin, &origin_scr, &proj, &flags) < 32)
        return;
    for (sector = 0; sector < 16; ++sector)
    {
        for (ring = 0; ring <= phase; ++ring)
        {
            RotTransPers(&sky_mesh.radial_vertices[sector][ring], &geometry_workspace.scr[sector * 16 + ring], &proj, &flags);
        }
    }
    for (sector = 0; sector < 16; ++sector)
    {
        for (ring = 0; ring < phase; ++ring)
        {
            v0 = sector * 16 + ring;
            v1 = (sector + 1 & 15) * 16 + ring;
            v2 = v0 + 1;
            v3 = v1 + 1;
            frame = frame_number;
            poly = &sky_mesh.radial_packets[sector][ring + 15 - phase][frame & 1];
            scr_coord = (uint16)geometry_workspace.points[v0].x;
            poly->p[0].xy.x = (sint16)scr_coord;
            scr_coord = (uint16)geometry_workspace.points[v0].y;
            ot = hd_active() ? NULL : render_state.active->ot;
            poly->p[0].xy.y = (sint16)scr_coord;
            scr_coord = (uint16)geometry_workspace.points[v1].x;
            poly->p[1].xy.x = (sint16)scr_coord;
            scr_coord = (uint16)geometry_workspace.points[v1].y;
            poly->p[1].xy.y = (sint16)scr_coord;
            scr_coord = (uint16)geometry_workspace.points[v2].x;
            poly->p[2].xy.x = (sint16)scr_coord;
            scr_coord = (uint16)geometry_workspace.points[v2].y;
            poly->p[2].xy.y = (sint16)scr_coord;
            scr_coord = (uint16)geometry_workspace.points[v3].x;
            poly->p[3].xy.x = (sint16)scr_coord;
            scr_coord = (uint16)geometry_workspace.points[v3].y;
            poly->p[3].xy.y = (sint16)scr_coord;
            render_enqueue(hd_active() ? NULL : ot + 4430, poly, LAYER_BACKGROUND);
            if (hd_active())
                hd_polygon(LAYER_BACKGROUND, hd_project_vector(&sky_mesh.radial_vertices[v0 / 16][v0 % 16]), hd_project_vector(&sky_mesh.radial_vertices[v1 / 16][v1 % 16]), hd_project_vector(&sky_mesh.radial_vertices[v2 / 16][v2 % 16]), hd_project_vector(&sky_mesh.radial_vertices[v3 / 16][v3 % 16]));
        }
    }
}

static void sky_free_radial_mesh(void)
{
    FUNCTION_MARKER(0x800911DC, "GAME.OVL");
    if (sky_mesh.radial_reservation)
        heap_free(sky_mesh.radial_reservation);
}

uint32 sky_create_gradient(uint32 color0, uint32 color1, uint32 color2)
{
    uint32 bank, section, sector, variant;
    POLY_G4 *poly;
    uint32 colors[5];
    FUNCTION_MARKER(0x800E25DC, "GAME.OVL");
    if (sky_mesh.variant_count >= SKY_VARIANTS)
        return 0;
    colors[0] = 0;
    colors[1] = color0;
    colors[2] = color1;
    colors[3] = color2;
    colors[4] = 0;
    for (bank = 0; bank < 2; ++bank)
    {
        poly = sky_mesh.packets[bank][sky_mesh.variant_count];
        for (section = 0; section < 4; ++section)
        {
            for (sector = 0; sector < 32; ++sector)
            {
                poly->p[0].rgbc.rgbc = colors[section];
                poly->p[1].rgbc.rgbc = colors[section];
                poly->p[2].rgbc.rgbc = colors[section + 1];
                poly->p[3].rgbc.rgbc = colors[section + 1];
                setPolyG4(poly);
                SetSemiTrans(poly, 1);
                ++poly;
            }
        }
    }
    variant = sky_mesh.variant_count;
    sky_mesh.variant_count = variant + 1;
    return variant;
}

static void sky_project_gradient(void)
{
    uint32 vertex_idx, mac0;
    sint32 scr, depth, flags;
    for (vertex_idx = 0; vertex_idx < 160; ++vertex_idx)
    {
        depth = gte_project_full_depth(&sky_mesh.vertices[vertex_idx], &scr, &flags);
        geometry_workspace.scratch.scr[vertex_idx] = scr;
        mac0 = xport_gte_read_data(24);
        geometry_workspace.depth[vertex_idx] = (uint16)depth;
        proj_workspace.mac0[vertex_idx] = (uint16)mac0;
        proj_flags.grps[vertex_idx] = (uint16)((uint32)flags >> 12);
    }
}

static sint32 sky_draw_gradient(uint32 variant)
{
    uint32 quad_idx, bank;
    uint32 *ot_entry;
    POLY_G4 *poly;
    sint32 scr, proj, flags, origin_depth;
    SVECTOR origin;
    FUNCTION_MARKER(0x800E2BD4, "GAME.OVL");
    origin.vx = 0;
    origin.vy = 0;
    origin.vz = 0;
    SetRotMatrix(&geometry_workspace.object_matrix);
    SetTransMatrix(&camera_state.render);
    origin_depth = RotTransPers(&origin, &scr, &proj, &flags);
    geometry_workspace.scratch.scr[0] = scr;
    sky_project_gradient();
    bank = frame_number & 1;
    if (variant >= SKY_VARIANTS)
        abort();
    poly = sky_mesh.packets[bank][variant];
    for (quad_idx = 0; quad_idx < SKY_QUADS; ++quad_idx)
    {
        const uint8 *corners = sky_mesh.corners[quad_idx];
        poly->p[0].xy.xy = geometry_workspace.scratch.scr[corners[0]];
        poly->p[1].xy.xy = geometry_workspace.scratch.scr[corners[1]];
        poly->p[2].xy.xy = geometry_workspace.scratch.scr[corners[2]];
        poly->p[3].xy.xy = geometry_workspace.scratch.scr[corners[3]];
        ot_entry = hd_active() ? NULL : render_state.active->ot;
        ot_entry += ((sint16)geometry_workspace.depth[corners[0]]) < (sint32)((uint32)origin_depth << 2) ? 4415 : 4429;
        render_enqueue(ot_entry, poly, LAYER_BACKGROUND);
        ++poly;
    }
    return 0;
}

void sky_draw_planet_gradient(GAME_OBJECT *object)
{
    uint32 draw_status;
    MATRIX matrix;
    FUNCTION_MARKER(0x800C682C, "GAME.OVL");
    draw_status = object_draw_visible(object);
    if ((sint32)object->render.camera_z < 101 || draw_status != 0)
        return;
    if (object->action.planet.gradient == 0)
        return;
    if (hd_active())
    {
        hd_planet_ring(object, object->action.planet.strips);
        return;
    }
    matrix_rotate_x(&matrix, &geometry_workspace.object_matrix, -1024);
    memcpy(geometry_workspace.object_matrix.m, matrix.m, sizeof(matrix.m));
    sky_draw_gradient(object->action.planet.strips);
}

void sky_init_scene(void)
{
    sint32 chapter;
    uint32 seed, color0, color1;
    FUNCTION_MARKER(0x800E42AC, "GAME.OVL");
    chapter = (sint16)campaign_progress.cur.chapter;
    if ((uint32)chapter <= 2)
    {
        seed = 0x44AF5EF7;
        color0 = 0xFF;
        color1 = 0x80;
    }
    else if ((uint32)chapter <= 4)
    {
        seed = 0x34EE9A9B;
        color0 = 0xFF;
        color1 = 0xFF0000;
    }
    else if ((uint32)chapter <= 8)
    {
        seed = 0xAAF44639;
        color0 = 0xFF8000;
        color1 = 0x804000;
    }
    else if ((uint32)chapter <= 12)
    {
        seed = 0xAC30FA53;
        color0 = 0xFFFFFF;
        color1 = 0x808080;
    }
    else
    {
        seed = 0x3FEE00E6;
        color0 = 0xE03000;
        color1 = 0x800030;
    }
    sky_generate(seed, color0, color1, 0, 0);
}

static void sky_init_geometry(void)
{
    uint32 bank, ring, variant, sector, s, c, reservation, v0, next_sector;
    uint8 *corners;
    FUNCTION_MARKER(0x800E27A4, "GAME.OVL");
    for (bank = 0; bank < 2; ++bank)
    {
        for (variant = 0; variant < SKY_VARIANTS; ++variant)
        {
            reservation = heap_alloc_back(0x1200);
            if (!reservation)
                abort();
            sky_mesh.reservations[bank][variant] = reservation;
        }
    }
    for (sector = 0; sector < 32; ++sector)
    {
        s = rsin(sector << 7);
        c = rcos(sector << 7);
        sky_mesh.vertices[sector].vx = (sint16)((s * 375) >> 9);
        sky_mesh.vertices[sector].vy = (sint16)((c * 375) >> 9);
        sky_mesh.vertices[32 + sector].vx = (sint16)((s * 875) >> 10);
        sky_mesh.vertices[32 + sector].vy = (sint16)((c * 875) >> 10);
        sky_mesh.vertices[96 + sector].vx = (sint16)((s * 1125) >> 10);
        sky_mesh.vertices[96 + sector].vy = (sint16)((c * 1125) >> 10);
        sky_mesh.vertices[128 + sector].vx = (sint16)((s * 675) >> 9);
        sky_mesh.vertices[sector].vz = 0;
        sky_mesh.vertices[32 + sector].vz = 0;
        sky_mesh.vertices[64 + sector].vx = (sint16)((s * 525) >> 9);
        sky_mesh.vertices[64 + sector].vy = (sint16)((c * 525) >> 9);
        sky_mesh.vertices[64 + sector].vz = 0;
        sky_mesh.vertices[96 + sector].vz = 0;
        sky_mesh.vertices[128 + sector].vy = (sint16)((c * 675) >> 9);
        sky_mesh.vertices[128 + sector].vz = 0;
    }
    for (sector = 0; sector < 32; ++sector)
    {
        next_sector = sector + 1 & 31;
        for (ring = 0; ring < 3; ++ring)
        {
            v0 = ring * 32 + sector;
            corners = sky_mesh.corners[v0];
            corners[0] = (uint8)v0;
            corners[1] = (uint8)(ring * 32 + next_sector);
            corners[2] = (uint8)(v0 + 32);
            corners[3] = (uint8)((ring + 1) * 32 + next_sector);
        }
        corners = sky_mesh.corners[96 + sector];
        corners[1] = (uint8)(96 + next_sector);
        corners[0] = (uint8)(96 + sector);
        corners[2] = (uint8)(128 + sector);
        corners[3] = (uint8)(128 + next_sector);
    }
}

void sky_init_res(void)
{
    FUNCTION_MARKER(0x800E2DA8, "GAME.OVL");
    sky_mesh.variant_count = 0;
    sky_init_geometry();
}

static void sky_free_gradient_banks(void)
{
    uint32 bank, variant;
    FUNCTION_MARKER(0x800E2DD0, "GAME.OVL");
    for (bank = 0; bank < 2; ++bank)
    {
        for (variant = 0; variant < SKY_VARIANTS; ++variant)
        {
            heap_free(sky_mesh.reservations[bank][variant]);
        }
    }
}

void sky_free_buffers(void)
{
    FUNCTION_MARKER(0x800E2E48, "GAME.OVL");
    sky_free_radial_mesh();
    sky_free_gradient_banks();
}
