#ifndef GAME_FONT_H
#define GAME_FONT_H

#include "xport.h"

typedef struct GAME_FONT
{
    uint32 x, y;
    uint32 bank;
    uint32 end_x;
} GAME_FONT;

typedef struct GAME_TEXT_LAYOUT
{
    uint32 x, y;
    uint32 extra, spaces, characters;
} GAME_TEXT_LAYOUT;

extern GAME_FONT game_font;
extern uint32 message_baseline;

void font_register_sprs(void);
sint32 font_init(void);
uint32 font_draw_cur(const char *text);
uint32 font_draw_centered_outline(const char *text, uint32 y, sint32 radius);
sint32 font_draw_justified(const char *text, GAME_TEXT_LAYOUT *layout);
sint32 text_measure_width(const char *text);
sint32 text_measure_width_without_brackets(const char *text);

#endif
