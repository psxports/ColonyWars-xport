#ifndef GAME_FONT_H
#define GAME_FONT_H

#include "xport.h"

typedef struct GAME_FONT
{
    uint32 x, y;
    uint32 bank;
    uint32 end_x;
} GAME_FONT;

extern GAME_FONT game_font;

void game_font_reset(void);
sint32 font_init(void);
uint32 font_draw(const char *text, uint32 x, uint32 y);
sint32 font_center_x(const char *text);
uint32 font_draw_current(const char *text);
uint32 font_draw_centered(const char *text, uint32 y);
uint32 font_draw_integer(sint32 value);
uint32 font_draw_outline(const char *text, uint32 x, uint32 y, uint32 radius);
uint32 font_draw_centered_outline(const char *text, uint32 y, sint32 radius);
sint32 font_draw_justified(const char *text, uint32 layout);
sint32 font_draw_justified_native(const char *text, uint32 layout[6]);
sint32 text_measure_width(uint32 text);
sint32 text_measure_width_without_brackets(uint32 text);

#endif
