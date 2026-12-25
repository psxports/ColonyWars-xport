#include "game_functions.h"
#include <stdio.h>
#include <string.h>

uint32 render_set_blend_mode(uint32 blend, sint32 depth)
{
    uint32 packet;
    uint32 result;
    uint16 page;
    FUNCTION_MARKER(0x800221A8, "SLUS_005.43");
    packet = r_u32(0x80040690);
    page = GetTPage(0, (sint32)blend, 0, 0);
    SetDrawMode((DR_MODE *)psx_addr(packet, sizeof(DR_MODE)), 1, 1, page, 0);
    result = render_insert_primitive(depth >> 4, packet);
    w_u32(0x80040690, packet + 12);
    return result;
}

sint32 texture_upload_at(uint32 source, sint16 x, sint16 y, sint16 clut_x, sint16 clut_y)
{
    TEX_INFO info;
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x80022224, "SLUS_005.43");
    if (r_u32(source) != 16)
        return 0;
    texture_read_info(source + 4, &info);
    rectangle.x = x;
    rectangle.y = y;
    rectangle.w = info.pixel.w;
    rectangle.h = info.pixel.h;
    LoadImagePSX(&rectangle, (uint32 *)psx_addr(info.pixel_data, (uint32)(uint16)rectangle.w * (uint16)rectangle.h * 2));
    DrawSync(0);
    if (info.mode & 8)
    {
        rectangle.x = clut_x;
        rectangle.y = clut_y;
        rectangle.w = info.clut.w;
        rectangle.h = info.clut.h;
        LoadImagePSX(&rectangle, (uint32 *)psx_addr(info.clut_data, (uint32)(uint16)rectangle.w * (uint16)rectangle.h * 2));
        DrawSync(0);
    }
    return 1;
}

sint32 texture_upload(uint32 source, TEX_INFO *info, uint32 mode)
{
    PSX_RECT rectangle;
    uint32 index;
    uint32 color;
    FUNCTION_MARKER(0x800222FC, "SLUS_005.43");
    if (r_u32(source) != 16)
        return 0;
    if (mode - 1 < 2)
    {
        rectangle.x = info->pixel.x;
        rectangle.y = info->pixel.y;
        rectangle.w = info->pixel.w;
        rectangle.h = info->pixel.h;
        LoadImagePSX(&rectangle, (uint32 *)psx_addr(info->pixel_data, (uint32)(uint16)rectangle.w * (uint16)rectangle.h * 2));
        DrawSync(0);
    }
    if (!(info->mode & 8))
        return 1;
    if (mode && mode != 2)
        return 1;
    rectangle.x = info->clut.x;
    rectangle.y = info->clut.y;
    rectangle.w = info->clut.w;
    rectangle.h = info->clut.h;
    if (video_texture_blend)
    {
        for (index = 0; index < (uint16)info->clut.w; ++index)
        {
            color = info->clut_data + (index << 1);
            w_u16(color, r_u16(color) | 0x8000);
        }
    }
    LoadImagePSX(&rectangle, (uint32 *)psx_addr(info->clut_data, (uint32)(uint16)rectangle.w * (uint16)rectangle.h * 2));
    DrawSync(0);
    return 1;
}

sint32 texture_read_info(uint32 source, TEX_INFO *info)
{
    uint32 format;
    FUNCTION_MARKER(0x8002244C, "SLUS_005.43");
    texture_decode_tim_native(source, info);
    format = info->mode & 3;
    if (format == 0)
        info->clut.w = 16;
    else if (format == 1)
        info->clut.w = 256;
    else
        info->clut.w = 0;
    info->clut.h = 1;
    return 1;
}













uint32 render_init_buffers(void)
{
    uint32 active;
    uint32 owner;
    uint32 video;
    uint32 coordinate;
    uint32 offset;
    sint32 height;
    FUNCTION_MARKER(0x8002261C, "SLUS_005.43");
    active = scene_loading.active;
    if (active)
        return active;
    w_u32(0x8005283C, video_view.height);
    ResetGraph(1);
    video = video_standard;
    video_skip_submission = 1;
    w_u32(0x80042170, 0x80035080);
    SetVideoMode(video != 0);
    height = (sint32)video_view.height;
    if (height >= 480)
    {
        owner = r_u32(0x80042170);
        SetDefDrawEnv((DRAWENV *)psx_addr(owner, sizeof(DRAWENV)), 0, 0, (sint32)video_view.width, height);
        owner = r_u32(0x80042170);
        SetDefDrawEnv((DRAWENV *)psx_addr(owner + 0x45F4, sizeof(DRAWENV)), 0, 0, (sint32)video_view.width, (sint32)video_view.height);
        owner = r_u32(0x80042170);
        SetDefDispEnv((DISPENV *)psx_addr(owner + 92, sizeof(DISPENV)), 0, 0, (sint32)video_view.width, (sint32)video_view.height);
        owner = r_u32(0x80042170);
        SetDefDispEnv((DISPENV *)psx_addr(owner + 0x4650, sizeof(DISPENV)), 0, 0, (sint32)video_view.width, (sint32)video_view.height);
        w_u8(r_u32(0x80042170) + 108, 1);
        w_u8(r_u32(0x80042170) + 0x4660, 1);
    }
    else
    {
        owner = r_u32(0x80042170);
        w_u32(0x8005283C, 256);
        SetDefDrawEnv((DRAWENV *)psx_addr(owner, sizeof(DRAWENV)), 0, 0, (sint32)video_view.width, height);
        owner = r_u32(0x80042170);
        SetDefDrawEnv((DRAWENV *)psx_addr(owner + 0x45F4, sizeof(DRAWENV)), 0, r_s32(0x8005283C), (sint32)video_view.width, (sint32)video_view.height);
        owner = r_u32(0x80042170);
        SetDefDispEnv((DISPENV *)psx_addr(owner + 92, sizeof(DISPENV)), 0, r_s32(0x8005283C), (sint32)video_view.width, (sint32)video_view.height);
        owner = r_u32(0x80042170);
        SetDefDispEnv((DISPENV *)psx_addr(owner + 0x4650, sizeof(DISPENV)), 0, 0, (sint32)video_view.width, (sint32)video_view.height);
        w_u8(r_u32(0x80042170) + 108, 0);
        w_u8(r_u32(0x80042170) + 0x4660, 0);
    }
    height = (sint32)video_view.height;
    if (height < 240)
    {
        video = video_standard;
        owner = r_u32(0x80042170);
        coordinate = (uint16)video_origin.x;
        w_u16(owner + 0x4658, coordinate);
        w_u16(owner + 100, coordinate);
        offset = (uint32)video_origin.y;
        w_u16(owner + 0x465E, (uint32)height);
        w_u16(owner + 106, (uint32)height);
        coordinate = (video ? 256u : 240u) - (uint32)height;
        offset += (uint32)((sint32)coordinate >> 1);
        w_u16(owner + 0x465A, offset);
        w_u16(owner + 102, offset);
    }
    else
    {
        owner = r_u32(0x80042170);
        coordinate = (uint16)video_origin.x;
        w_u16(owner + 0x4658, coordinate);
        w_u16(owner + 100, coordinate);
        coordinate = (uint16)video_origin.y;
        w_u16(owner + 0x465E, (uint32)height);
        w_u16(owner + 106, (uint32)height);
        w_u16(owner + 0x465A, coordinate);
        w_u16(owner + 102, coordinate);
    }
    if (video_standard)
    {
        owner = r_u32(0x80042170);
        coordinate = (uint16)video_view.height;
        w_u16(owner + 0x4656, coordinate);
        w_u16(owner + 98, coordinate);
    }
    w_u8(r_u32(0x80042170) + 110, video_standard);
    w_u8(r_u32(0x80042170) + 0x4662, video_standard);
    w_u8(r_u32(0x80042170) + 109, 0);
    w_u8(r_u32(0x80042170) + 0x4661, 0);
    w_u8(r_u32(0x80042170) + 24, 1);
    w_u8(r_u32(0x80042170) + 25, 0);
    w_u8(r_u32(0x80042170) + 26, 0);
    w_u8(r_u32(0x80042170) + 27, 0);
    w_u8(r_u32(0x80042170) + 0x460C, 1);
    w_u8(r_u32(0x80042170) + 0x460D, 0);
    w_u8(r_u32(0x80042170) + 0x460E, 0);
    w_u8(r_u32(0x80042170) + 0x460F, 0);
    owner = r_u32(0x80042170);
    w_u32(0x8004608C, owner);
    return owner;
}



void render_set_fog_far(sint32 distance, sint32 projection)
{
    FUNCTION_MARKER(0x80023268, "SLUS_005.43");
    SetFogFar(distance, projection);
}

uint32 resource_load_sector_index(const char *index_name, const char *data_name)
{
#ifndef CW_EXTRACTED_XA
    char path[64];
    CdlFILE file;
#endif
    uint32 size;
    uint32 buffer;
    uint32 entry;
    uint32 base_sector;
    uint32 sector;
    uint32 end_sector;
    sint32 index;
    FUNCTION_MARKER(0x8002767C, "SLUS_005.43");
    size = resource_file_size(index_name);
    buffer = heap_alloc_back(size);
    resource_load_into(index_name, buffer);
#ifdef CW_EXTRACTED_XA
    if (!game_stream_package_base(data_name, &base_sector))
        return buffer;
    entry = buffer + 8;
#else
    sprintf(path, "\\%s;1", data_name);
    entry = buffer + 8;
    if (!CdSearchFile(&file, path))
        return buffer;
    base_sector = (uint32)CdPosToInt(&file.pos);
#endif
    if (r_s32(buffer + 4) <= 0)
        return buffer;
    index = 0;
    do
    {
        ++index;
        w_u32(entry, r_u32(entry) + base_sector);
        end_sector = r_u32(entry + 4) + base_sector;
        sector = r_u32(entry);
        w_u32(entry + 4, end_sector);
        CdIntToPos((sint32)sector, (CdlLOC *)psx_addr(entry + 8, sizeof(CdlLOC)));
        entry += 24;
    } while (index < r_s32(buffer + 4));
    return buffer;
}
