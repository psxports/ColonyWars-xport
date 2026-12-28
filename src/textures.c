#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

sint32 tex_upload_at(const uint8 *tim_src, size_t tim_size, sint16 x, sint16 y, sint16 clut_x, sint16 clut_y)
{
    TEX_INFO tex;
    PSX_RECT upload_rect;
    FUNCTION_MARKER(0x80022224, "SLUS_005.43");
    if (!tex_read_info(tim_src, tim_size, &tex))
        return 0;
    upload_rect.x = x;
    upload_rect.y = y;
    upload_rect.w = tex.img_rect.w;
    upload_rect.h = tex.img_rect.h;
    gpu_load_image_span(&upload_rect, tex.pix, tex.pix_bytes);
    DrawSync(0);
    if (tex.mode & 8)
    {
        upload_rect.x = clut_x;
        upload_rect.y = clut_y;
        upload_rect.w = tex.clut.w;
        upload_rect.h = tex.clut.h;
        gpu_load_image_span(&upload_rect, tex.clut_data, sizeof(tex.clut_data));
        DrawSync(0);
    }
    return 1;
}

sint32 tex_upload(TEX_INFO *tex, uint32 upload_mode)
{
    PSX_RECT upload_rect;
    uint32 color_idx;
    FUNCTION_MARKER(0x800222FC, "SLUS_005.43");
    if (upload_mode - 1 < 2)
    {
        upload_rect.x = tex->img_rect.x;
        upload_rect.y = tex->img_rect.y;
        upload_rect.w = tex->img_rect.w;
        upload_rect.h = tex->img_rect.h;
        gpu_load_image_span(&upload_rect, tex->pix, tex->pix_bytes);
        DrawSync(0);
    }
    if (!(tex->mode & 8) || upload_mode && upload_mode != 2)
        return 1;
    upload_rect.x = tex->clut.x;
    upload_rect.y = tex->clut.y;
    upload_rect.w = tex->clut.w;
    upload_rect.h = tex->clut.h;
    if (video_tex_blend)
    {
        for (color_idx = 0; color_idx < (uint16)tex->clut.w; ++color_idx)
        {
            tex->clut_data[color_idx] |= 0x8000;
        }
    }
    gpu_load_image_span(&upload_rect, tex->clut_data, sizeof(tex->clut_data));
    DrawSync(0);
    return 1;
}

sint32 tex_read_info(const uint8 *tim_src, size_t tim_size, TEX_INFO *tex)
{
    uint32 format;
    FUNCTION_MARKER(0x8002244C, "SLUS_005.43");
    if (!tex_decode_tim(tim_src, tim_size, tex))
        return 0;
    format = tex->mode & 3;
    if (format == 0)
        tex->clut.w = 16;
    else if (format == 1)
        tex->clut.w = 256;
    else
        tex->clut.w = 0;
    tex->clut.h = 1;
    return 1;
}

sint32 tex_decode_tim(const uint8 *tim_src, size_t tim_size, TEX_INFO *tex)
{
    GpuTimImage decoded_tim;
    uint32 tim_magic;
    if (tim_size < 8)
        return 0;
    memcpy(&tim_magic, tim_src, sizeof(tim_magic));
    if (tim_magic != 16 || !gpu_decode_tim_body(tim_src + 4, tim_size - 4, &decoded_tim))
        return 0;
    *tex = (TEX_INFO){0};
    tex->mode = decoded_tim.mode;
    if (decoded_tim.mode & 8)
    {
        uint32 format = decoded_tim.mode & 3;
        uint32 color_count = format == 0 ? 16 : format == 1 ? 256 : 0;
        if ((uint32)decoded_tim.clut.w * decoded_tim.clut.h < color_count)
            return 0;
        tex->clut = decoded_tim.clut;
        memcpy(tex->clut_data, decoded_tim.clut_data, color_count * sizeof(uint16));
    }
    tex->img_rect = decoded_tim.pixels;
    tex->pix = decoded_tim.pixel_data;
    tex->pix_bytes = (size_t)decoded_tim.pixels.w * decoded_tim.pixels.h * 2;
    return 1;
}
