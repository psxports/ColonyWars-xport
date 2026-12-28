#ifndef TEXTURES_H
#define TEXTURES_H

#include "video.h"

sint32 tex_upload_at(const uint8 *tim_src, size_t tim_size, sint16 x, sint16 y, sint16 clut_x, sint16 clut_y);
sint32 tex_upload(TEX_INFO *tex, uint32 upload_mode);
sint32 tex_read_info(const uint8 *tim_src, size_t tim_size, TEX_INFO *tex);
sint32 tex_decode_tim(const uint8 *tim_src, size_t tim_size, TEX_INFO *tex);

#endif
