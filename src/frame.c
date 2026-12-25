#include "game_functions.h"

FRAME_BUTTONS frame_buttons;
FRONT_TIMING front_timing;
uint32 frame_number;
uint32 frame_reset_origin;

uint32 game_reset_clock_after_600_ticks(void)
{
    uint32 clock, started;
    FUNCTION_MARKER(0x8009A99C, "GAME.OVL");
    clock = frame_number;
    started = frame_reset_origin;
    if (clock - started < 601)
        return 0;
    frame_reset_origin = (uint32)(0);
    frame_number = (uint32)(0);
    return 1;
}

uint32 game_poll_frame_input(void)
{
    uint32 current, previous, pressed;
    FUNCTION_MARKER(0x80082A48, "GAME.OVL");
    if (r_u32(0x8001020Cu) == 1u)
    {
        frame_buttons.previous = 0u;
        frame_buttons.held = 0u;
    }
    else
    {
        previous = frame_buttons.held;
        frame_buttons.previous = previous;
        current = (uint32)pad_update(0u);
        frame_buttons.held = current;
    }
    if (demo_input.finished == 1u)
        w_u32(0x800ECEA8u, 3u);
    current = frame_buttons.held;
    previous = frame_buttons.previous;
    pressed = (current ^ previous) & current;
    frame_buttons.pressed = pressed;
    return pressed;
}

void game_update_exit_request(void)
{
    uint32 start, current;
    FUNCTION_MARKER(0x8008776C, "GAME.OVL");
    start = r_u32(0x800EEF14u);
    current = frame_number;
    if (start + 150u < current && (frame_buttons.pressed & 0x840u) != 0u)
        w_u32(0x800ECEA8u, 3u);
}
