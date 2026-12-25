#ifndef STREAM_H
#define STREAM_H

#include "psx.h"

typedef struct STREAM_REQUEST {
    uint32 state;
    uint32 priority;
    CdlLOC position;
    uint32 channel;
    uint32 volume;
    const uint16 *target_volume;
    uint32 fade_ticks;
    uint32 sector;
    uint32 duration;
    uint32 elapsed;
    uint32 remaining;
    uint32 carrier;
    char text[268];
} STREAM_REQUEST;

typedef struct STREAM_SLOTS {
    STREAM_REQUEST *cur;
    STREAM_REQUEST *background;
    STREAM_REQUEST *next_background;
    STREAM_REQUEST *active;
    STREAM_REQUEST *ready;
} STREAM_SLOTS;

extern STREAM_REQUEST stream_requests[4], stream_queue[8];
extern STREAM_SLOTS stream_slots;

typedef struct STREAM_CONTROL {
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

uint32 stream_stop(void);
sint32 stream_init(void);
uint32 stream_clear_queue(void);
sint32 stream_enqueue(uint32 asset, uint32 value, const char *text);
uint32 stream_request(uint32 asset, sint32 priority, uint32 value, const char *text);
uint32 stream_request_segments(uint32 position, uint32 sectors, uint32 asset, const uint16 *segments, sint32 priority, uint32 value, const char *text);
uint32 stream_request_position(uint32 position, uint32 sectors, uint32 asset);
sint32 stream_enqueue_segments(uint32 position, uint32 sectors, uint32 asset, const uint16 *segments, uint32 value, const char *text);
uint32 stream_update(void);
uint32 stream_reset_all_queues(void);
uint32 stream_cancel_current(void);

#endif
