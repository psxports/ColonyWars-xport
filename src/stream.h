#ifndef STREAM_H
#define STREAM_H

#include "psx.h"

typedef struct STREAM_CLIP
{
    CdlLOC pos;
    uint32 channel, duration;
} STREAM_CLIP;

typedef struct STREAM_INDEX
{
    STREAM_CLIP *clips;
    uint32 count, reservation;
} STREAM_INDEX;

extern STREAM_INDEX menu_database, scr_database, menu_missions;
extern STREAM_CLIP mission_music, options_voice, briefing_voice;

STREAM_INDEX stream_load_sector_idx(const char *idx_name, const char *data_name);
void stream_free_idx(STREAM_INDEX *idx);
STREAM_CLIP stream_clip(const STREAM_INDEX *idx, uint32 clip_idx);
STREAM_CLIP database_clip(uint32 clip_idx);

// the request state becomes the playback state when fade-in completes
enum
{
    STREAM_IDLE = 0,
    STREAM_TEXT = 1,
    STREAM_VOICE = 2,
    STREAM_BACKGROUND = 3,
    STREAM_SEEK = 4,
    STREAM_WAIT_READY = 5,
    STREAM_FADE_IN = 6,
    STREAM_FADE_OUT = 7,
    STREAM_PAUSED = 8,
    STREAM_SET_FILTER = 9,
    STREAM_START = 10,
    STREAM_HALTED = 21
};

enum
{
    STREAM_QUEUE_SIZE = 8,
    STREAM_QUEUE_MASK = STREAM_QUEUE_SIZE - 1
};

typedef struct STREAM_REQUEST
{
    uint32 state;
    uint32 priority;
    CdlLOC pos;
    uint32 channel;
    uint32 volume;
    const uint16 *target_volume;
    uint32 fade_ticks;
    uint32 sector;
    uint32 duration;
    uint32 elapsed;
    uint32 remaining;
    uint32 request_tag;
    char text[268];
} STREAM_REQUEST;

typedef struct STREAM_SLOTS
{
    STREAM_REQUEST *cur;
    STREAM_REQUEST *background;
    STREAM_REQUEST *next_background;
    STREAM_REQUEST *active;
    STREAM_REQUEST *ready;
} STREAM_SLOTS;

extern STREAM_REQUEST stream_requests[4], stream_queue[STREAM_QUEUE_SIZE];
extern STREAM_SLOTS stream_slots;

typedef struct STREAM_CONTROL
{
    uint32 frame_ticks;
    uint32 state;
    uint32 device_status;
    uint32 paused;
    uint32 was_paused;
    uint32 queue_read;
    uint32 queue_write;
    uint32 stop_active;
    uint32 stop_background;
    uint32 message_ticks;
    uint32 check_cd_status;
    uint32 retries;
    uint32 ready_timeout;
} STREAM_CONTROL;

extern STREAM_CONTROL stream_control;

void stream_stop(void);
sint32 stream_init(void);
void stream_clear_queue(void);
sint32 stream_enqueue_text(uint32 duration, uint32 request_tag, const char *text);
uint32 stream_request_voice(STREAM_CLIP clip, const uint16 *voice_volume, sint32 priority, uint32 request_tag, const char *text);
uint32 stream_request_music(STREAM_CLIP clip);
sint32 stream_enqueue_voice(STREAM_CLIP clip, const uint16 *voice_volume, uint32 request_tag, const char *text);
uint32 stream_update(void);
uint32 stream_reset_all_queues(void);
void stream_cancel_background(void);

#endif
