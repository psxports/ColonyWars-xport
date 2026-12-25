#ifndef SOUND_H
#define SOUND_H

#include "psx_spu.h"

typedef struct SOUND_SCENE {
    uint32 effect_voice[8], engine_voice[2];
    uint32 engine_level[2], suspended_engine_level[2];
    uint32 effect_sum[3], effect_weight;
    uint32 radio_voice_variant, stream_callback_active;
} SOUND_SCENE;

typedef struct SOUND_FRONTEND {
    uint32 voice[2];
} SOUND_FRONTEND;

typedef struct SOUND_HANGAR {
    uint32 voice[3], volume[3], pitch[2];
} SOUND_HANGAR;

typedef struct SOUND_CONTROL {
    uint32 next_voice, default_flags;
    uint8 enabled, init_reserved[2], master, playing, output_mode;
} SOUND_CONTROL;

typedef struct SOUND_SAMPLE {
    uint32 address, size, secondary_address, secondary_size, pitch;
} SOUND_SAMPLE;

typedef struct SOUND_CHANNEL {
    uint32 flags, countdown, left, right, pitch, owner;
} SOUND_CHANNEL;

typedef struct SOUND_VOICE {
    uint32 base_pitch, flags, mode_flags, pitch, linked_voice;
    uint8 primary_channel, secondary_channel, volume, pan, depth, reserved;
} SOUND_VOICE;

typedef struct SOUND_SAVED_VOLUME {
    uint32 left, right;
} SOUND_SAVED_VOLUME;

extern SOUND_SCENE sound_scene;
extern SOUND_FRONTEND sound_frontend;
extern SOUND_HANGAR sound_hangar;
extern SOUND_CONTROL sound_control;
extern SOUND_VOICE sound_voices[24];
extern SOUND_SAMPLE sound_samples[128];
extern sint32 sound_sample_handles[30];
extern SOUND_CHANNEL sound_channels[24];
extern SOUND_SAVED_VOLUME sound_saved_volume[24];
extern SpuMallocRecord sound_heap_records[129];

sint32 sound_set_mode(sint32 mode);
sint32 sound_resume(void);
uint32 sound_set_master(uint32 volume);
sint32 sound_enable_sample(uint32 index);
void sound_set_level(uint32 level);
sint32 sound_stop_all(void);
sint32 sound_reset_voices(void);
sint32 sound_load_samples(uint32 buffer);
sint32 sound_transfer_vag(uint32 data, uint32 second_data);
sint32 sound_set_voice_volume(uint32 voice, uint32 volume);
sint32 sound_update_voice(uint32 voice);
sint32 sound_update_voice_mode1(uint32 voice);
sint32 sound_update_voice_mode2(uint32 voice);
sint32 sound_update_voice_mode3(uint32 voice);
sint32 sound_update_voice_mode4(uint32 voice);
uint32 sound_find_voice(void);
sint32 sound_play_sample(uint32 sample);
sint32 sound_play_sample_pitch(uint32 sample, uint32 pitch);
sint32 sound_start_voice(sint32 sample, uint32 volume, sint32 left, sint32 right, uint32 pitch, uint32 flags);
sint32 sound_init_loops(void);
sint32 sound_stop_loops(void);
sint32 sound_stop_voice(uint32 voice);
void sound_set_voice_pitch(uint32 voice, uint32 pitch);
sint32 sound_reserve_voice(sint32 sample, uint32 volume, sint32 left, sint32 right, uint32 pitch, uint32 flags);
sint32 sound_init_heap(void);
uint32 sound_init(uint32 mode);
sint32 sound_mute_voices(void);
sint32 sound_restore_voices(void);
void sound_tick(void);
sint32 sound_start_voice_at(sint32 sample, uint32 volume, sint32 left, sint32 right, uint32 pitch, uint32 flags, uint32 voice);
void sound_init_level(uint32 variant, uint32 level);
sint32 sound_offset_to_pan(sint32 offset);
sint32 sound_play_at_listener(uint32 position, uint32 sample, uint32 unused, uint32 listener);
sint32 sound_play_at_camera(uint32 position, uint32 sample, uint32 pitch);
sint32 sound_play_distant_at_camera(uint32 position, uint32 sample, uint32 pitch);
sint32 sound_play_quiet_at_listener(uint32 position, uint32 sample, uint32 unused, uint32 listener);
sint32 sound_play_sample_full(uint32 sample);
sint32 sound_set_voice_left(uint32 voice, uint32 level);
sint32 sound_set_voice_right(uint32 voice, uint32 level);
sint32 sound_select_mode(uint32 mode);
sint32 sound_free_sample(uint32 sample);
void sound_shutdown(void);
void sound_disable_sample(uint32 index);
sint32 sound_play_at_listener_native(const VECTOR *position, uint32 sample, uint32 unused, uint32 listener);

#endif
