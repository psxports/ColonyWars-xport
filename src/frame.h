#ifndef FRAME_H
#define FRAME_H

#include "xport.h"
#include "psx.h"

typedef struct FRONT_TIMING {
    uint32 frame_counter, elapsed_seconds, origin_counter;
    uint16 field_rate;
} FRONT_TIMING;

typedef struct FRAME_BUTTONS
{
    uint32 previous;
    uint32 held;
    uint32 pressed;
} FRAME_BUTTONS;

extern FRAME_BUTTONS frame_buttons;
extern FRONT_TIMING front_timing;
extern uint32 frame_number;
extern uint32 frame_reset_origin;

uint32 game_poll_frame_input(void);
void game_update_exit_request(void);

#endif
