#ifndef FRONT_MOVIES_H
#define FRONT_MOVIES_H

#include "frontend.h"
#include "video.h"

sint32 front_play_movie_with_sound_reset(const char *path, uint32 frame_rate);
void front_intro(void);
void front_play_intro_from_menu(void);
void front_play_requested_intro(void);
uint32 front_request_intro(void);
void front_play_numbered_movie(sint32 movie_number);

#endif
