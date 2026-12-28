#ifndef SOUND_H
#define SOUND_H

#include "psx_spu.h"

struct OBJECT_MOTION;

typedef struct NEARBY_SOUND
{
    struct GAME_OBJECT *object;
    sint32 distance;
} NEARBY_SOUND;

typedef struct SOUND_SCENE
{
    NEARBY_SOUND nearby[2];
    uint32 link_active;
    uint32 effect_voice[8], engine_voice[2];
    uint32 engine_level[2], suspended_engine_level[2];
    uint32 effect_sum[3], effect_weight;
    uint32 radio_voice_variant, stream_callback_active;
    uint8 hull_reported, arrival_reported, shield_reported;
    uint8 destruction_reported, player_kill_reported;
} SOUND_SCENE;

typedef struct SOUND_FRONTEND
{
    uint32 voice[2];
} SOUND_FRONTEND;

typedef struct SOUND_HANGAR
{
    uint32 voice[3], volume[3], pitch[2];
} SOUND_HANGAR;

typedef struct SOUND_CONTROL
{
    uint32 next_voice, default_flags;
    uint8 enabled, init_reserved[2], master, playing, output_mode;
} SOUND_CONTROL;

extern SOUND_SCENE sound_scene;
extern SOUND_FRONTEND sound_frontend;
extern SOUND_HANGAR sound_hangar;
extern SOUND_CONTROL sound_control;
extern sint32 sound_sample_handles[30];

void sound_set_level(uint32 level);
sint32 sound_reset_voices(void);
sint32 sound_set_voice_volume(uint32 voice, uint32 volume);
sint32 sound_play_sample(uint32 sample);
sint32 sound_play_sample_pitch(uint32 sample, uint32 pitch);
sint32 sound_init_loops(void);
sint32 sound_stop_loops(void);
sint32 sound_stop_voice(uint32 voice);
void sound_set_voice_pitch(uint32 voice, uint32 pitch);
sint32 sound_reserve_voice(sint32 sample, uint32 volume, sint32 pan, sint32 depth, uint32 pitch, uint32 flags);
void sound_tick(void);
sint32 sound_start_voice_at(sint32 sample, uint32 volume, sint32 pan, sint32 depth, uint32 pitch, uint32 flags, uint32 voice);
void sound_init_level(uint32 variant, uint32 level);
sint32 sound_play_at_listener(const VECTOR *pos, uint32 sample, struct OBJECT_MOTION *listener);
sint32 sound_play_at_camera(const uint32 pos[3], uint32 sample, uint32 pitch);
sint32 sound_play_distant_at_camera(const uint32 pos[3], uint32 sample, uint32 pitch);
sint32 sound_play_sample_full(uint32 sample);
sint32 sound_set_voice_pan(uint32 voice, uint32 pan);
sint32 sound_set_voice_depth(uint32 voice, uint32 depth);
sint32 sound_select_mode(uint32 mode);

#endif
