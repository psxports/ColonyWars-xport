#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

static uint32 stream_request_text(uint32 duration, sint32 priority, uint32 request_tag, const char *text);

typedef char stream_position_size[(sizeof(CdlLOC) == sizeof(uint32)) ? 1 : -1];

STREAM_CONTROL stream_control;
STREAM_REQUEST stream_requests[4], stream_queue[STREAM_QUEUE_SIZE];
STREAM_SLOTS stream_slots;
STREAM_INDEX menu_database, scr_database, menu_missions;
STREAM_CLIP mission_music, options_voice, briefing_voice;

void stream_free_idx(STREAM_INDEX *idx)
{
    heap_free(idx->reservation);
    free(idx->clips);
    idx->clips = NULL;
    idx->count = 0;
    idx->reservation = 0;
}

STREAM_CLIP stream_clip(const STREAM_INDEX *idx, uint32 clip_idx)
{
    if (clip_idx >= idx->count)
        abort();
    return idx->clips[clip_idx];
}

STREAM_CLIP database_clip(uint32 clip_idx)
{
    return stream_clip(scr_database.clips ? &scr_database : &menu_database, clip_idx);
}

void stream_stop(void)
{
    STREAM_REQUEST *cur;
    STREAM_REQUEST *active;
    STREAM_REQUEST *ready;
    FUNCTION_MARKER(0x80027934, "SLUS_005.43");
    ready = stream_slots.ready;
    stream_control.stop_active = 1;
    ready->state = STREAM_IDLE;
    stream_slots.ready->text[0] = (uint8)0;
    stream_slots.active->text[0] = (uint8)0;
    cur = stream_slots.cur;
    active = stream_slots.active;
    if (cur == active)
    {
        if (stream_control.state - STREAM_FADE_IN < 2 || stream_control.state - STREAM_VOICE < 2)
        {
            stream_control.state = STREAM_FADE_OUT;
            return;
        }
        if (stream_slots.background)
            cur->state = STREAM_IDLE;
        return;
    }
    if (stream_control.state == STREAM_FADE_OUT)
        stream_control.state = STREAM_FADE_IN;
    active->state = STREAM_IDLE;
}

sint32 stream_init(void)
{
    FUNCTION_MARKER(0x800277D0, "SLUS_005.43");
    disc_wait_valid();
    stream_control.paused = 0;
    stream_control.message_ticks = 0;
    stream_control.check_cd_status = 0;
    stream_control.queue_read = 0;
    stream_control.queue_write = 0;
    stream_queue[0].state = STREAM_IDLE;
    stream_requests[0].state = STREAM_IDLE;
    stream_requests[1].state = STREAM_IDLE;
    stream_requests[2].state = STREAM_IDLE;
    stream_requests[3].state = STREAM_IDLE;
    stream_slots.background = &stream_requests[0];
    stream_slots.next_background = &stream_requests[1];
    stream_slots.ready = &stream_requests[3];
    stream_slots.active = &stream_requests[2];
    stream_control.stop_active = 0;
    stream_control.stop_background = 0;
    stream_slots.cur = NULL;
    stream_control.retries = 0;
    stream_control.state = STREAM_IDLE;
    stream_control.device_status = 12;
    SsSetSerialVol(0, 0, 0);
    stream_control.frame_ticks = (video_standard ? 6 : 5);
    return disc_wait_stream();
}

void stream_clear_queue(void)
{
    uint32 write_idx;
    sint32 slot_idx;
    FUNCTION_MARKER(0x80027A08, "SLUS_005.43");
    write_idx = stream_control.queue_write;
    stream_control.queue_read = write_idx;
    stream_queue[write_idx].state = STREAM_IDLE;
    for (slot_idx = STREAM_QUEUE_MASK; slot_idx >= 0; --slot_idx)
    {
        stream_queue[slot_idx].text[0] = (uint8)0;
    }
    stream_stop();
}

sint32 stream_enqueue_text(uint32 duration, uint32 request_tag, const char *text)
{
    uint32 write_idx;
    STREAM_REQUEST *queued;
    FUNCTION_MARKER(0x80027B04, "SLUS_005.43");
    if ((stream_control.queue_write + 1 & STREAM_QUEUE_MASK) == stream_control.queue_read)
        return 0;
    if (!stream_slots.active->state && !stream_slots.ready->state)
    {
        stream_request_text(duration, 20000, request_tag, text);
        return 1;
    }
    write_idx = stream_control.queue_write;
    queued = &stream_queue[write_idx];
    queued->state = STREAM_IDLE;
    queued->priority = 20000;
    queued->duration = duration;
    queued->elapsed = 0;
    queued->remaining = 0;
    if (text)
        strcpy(queued->text, text);
    else
        queued->text[0] = (uint8)0;
    queued->request_tag = request_tag;
    queued->state = STREAM_TEXT;
    if (!stream_slots.cur || !stream_slots.cur->state)
        stream_control.state = STREAM_SEEK;
    stream_control.queue_write = write_idx + 1 & STREAM_QUEUE_MASK;
    return 1;
}

static sint32 stream_accepts_priority(sint32 priority, uint32 *rejection)
{
    STREAM_REQUEST *ready, *active;
    uint32 priority_result;
    sint32 accept;

    ready = stream_slots.ready;
    priority_result = ready->state;
    accept = 0;
    if (priority_result)
    {
        priority_result = priority < (sint32)ready->priority;
        if (!priority_result)
            accept = 1;
    }
    else
    {
        priority_result = stream_slots.active->state;
        if (!priority_result)
            accept = 1;
    }
    if (!accept)
    {
        active = stream_slots.active;
        priority_result = active->state;
        if (priority_result)
        {
            priority_result = priority < (sint32)active->priority;
            if (!priority_result)
                accept = 1;
        }
    }
    if (!accept)
        *rejection = priority_result;
    return accept;
}

static uint32 stream_schedule_request(void)
{
    STREAM_REQUEST *cur;
    uint32 cur_state;

    cur = stream_slots.cur;
    if (cur)
    {
        cur_state = cur->state;
        if (cur_state)
            return cur_state;
    }
    stream_control.state = STREAM_SEEK;
    return 4;
}

static uint32 stream_request_text(uint32 duration, sint32 priority, uint32 request_tag, const char *text)
{
    STREAM_REQUEST *ready;
    uint32 priority_result;
    FUNCTION_MARKER(0x80027CC0, "SLUS_005.43");
    if (!stream_accepts_priority(priority, &priority_result))
        return priority_result;
    stream_slots.ready->priority = priority;
    stream_slots.ready->duration = duration;
    stream_slots.ready->elapsed = 0;
    stream_slots.ready->remaining = 0;
    ready = stream_slots.ready;
    if (text)
        strcpy(ready->text, text);
    else
        stream_slots.ready->text[0] = (uint8)0;
    stream_slots.ready->request_tag = request_tag;
    stream_slots.ready->state = STREAM_TEXT;
    return stream_schedule_request();
}

uint32 stream_request_voice(STREAM_CLIP clip, const uint16 *voice_volume, sint32 priority, uint32 request_tag, const char *text)
{
    STREAM_REQUEST *ready;
    uint32 priority_result, start_sector;
    FUNCTION_MARKER(0x800280C4, "SLUS_005.43");
    if (!stream_accepts_priority(priority, &priority_result))
        return priority_result;
    if (!(sint16)*voice_volume)
        return stream_request_text(clip.duration, priority, request_tag, text);
    stream_slots.ready->priority = priority;
    ready = stream_slots.ready;
    ready->pos = clip.pos;
    start_sector = CdPosToInt(&clip.pos);
    stream_slots.ready->sector = start_sector;
    stream_slots.ready->channel = clip.channel;
    stream_slots.ready->target_volume = voice_volume;
    stream_slots.ready->fade_ticks = 75;
    stream_slots.ready->duration = clip.duration;
    stream_slots.ready->elapsed = 0;
    stream_slots.ready->remaining = 0;
    ready = stream_slots.ready;
    if (text)
        strcpy(ready->text, text);
    else
        stream_slots.ready->text[0] = (uint8)0;
    stream_slots.ready->request_tag = request_tag;
    ready = stream_slots.ready;
    stream_control.stop_active = 0;
    ready->state = STREAM_VOICE;
    return stream_schedule_request();
}

uint32 stream_request_music(STREAM_CLIP clip)
{
    STREAM_REQUEST *pending_music;
    uint32 start_sector;
    FUNCTION_MARKER(0x800282F4, "SLUS_005.43");
    pending_music = stream_slots.next_background;
    FUNCTION_MARKER(0x800282FC, "SLUS_005.43");
    pending_music->state = STREAM_IDLE;
    stream_slots.next_background->priority = 0;
    pending_music = stream_slots.next_background;
    pending_music->pos = clip.pos;
    start_sector = CdPosToInt(&clip.pos);
    stream_slots.next_background->sector = start_sector;
    stream_slots.next_background->channel = clip.channel;
    stream_slots.next_background->target_volume = (&audio_settings.music);
    stream_slots.next_background->fade_ticks = 75;
    stream_slots.next_background->duration = clip.duration;
    stream_slots.next_background->elapsed = 0;
    stream_slots.next_background->remaining = 0;
    stream_slots.next_background->text[0] = (uint8)0;
    stream_slots.next_background->request_tag = 0;
    pending_music = stream_slots.next_background;
    stream_control.stop_background = 0;
    pending_music->state = STREAM_BACKGROUND;
    return stream_schedule_request();
}

sint32 stream_enqueue_voice(STREAM_CLIP clip, const uint16 *voice_volume, uint32 request_tag, const char *text)
{
    uint32 initial_write;
    uint32 write_idx;
    STREAM_REQUEST *queued;
    FUNCTION_MARKER(0x80027E2C, "SLUS_005.43");
    initial_write = stream_control.queue_write;
    FUNCTION_MARKER(0x80027E34, "SLUS_005.43");
    if ((initial_write + 1 & STREAM_QUEUE_MASK) == stream_control.queue_read)
        return 0;
    if (!(sint16)*voice_volume)
    {
        stream_enqueue_text(clip.duration, request_tag, text);
        return 1;
    }
    if (!stream_slots.active->state && !stream_slots.ready->state)
    {
        stream_request_voice(clip, voice_volume, 20000, request_tag, text);
        return 1;
    }
    write_idx = stream_control.queue_write;
    queued = &stream_queue[write_idx];
    queued->priority = 20000;
    queued->state = STREAM_IDLE;
    queued->pos = clip.pos;
    queued->sector = CdPosToInt(&clip.pos);
    queued->channel = clip.channel;
    queued->target_volume = voice_volume;
    queued->fade_ticks = 75;
    queued->duration = clip.duration;
    queued->elapsed = 0;
    queued->remaining = 0;
    if (text)
        strcpy(queued->text, text);
    else
        queued->text[0] = (uint8)0;
    queued->request_tag = request_tag;
    queued->state = STREAM_VOICE;
    if (!stream_slots.cur || !stream_slots.cur->state)
        stream_control.state = STREAM_SEEK;
    stream_control.queue_write = write_idx + 1 & STREAM_QUEUE_MASK;
    return 1;
}

static void stream_show_text(STREAM_REQUEST *cur)
{
    if ((uint8)cur->text[0])
    {
        stream_control.message_ticks = cur->duration - cur->elapsed;
        message_add(cur->text, 0, (uint32)((sint32)stream_control.message_ticks / 300));
        cur->text[0] = (uint8)0;
    }
    cur->state = STREAM_IDLE;
}

static void stream_consume_pending(STREAM_REQUEST *dst)
{
    STREAM_REQUEST *src, *cur, *active;

    src = &stream_queue[stream_control.queue_read];
    *dst = *src;
    stream_queue[stream_control.queue_read].state = STREAM_IDLE;
    cur = stream_slots.ready;
    active = stream_slots.active;
    stream_control.queue_read = stream_control.queue_read + 1 & STREAM_QUEUE_MASK;
    stream_slots.ready = active;
    stream_slots.active = cur;
    active->state = STREAM_IDLE;
}

static STREAM_REQUEST *stream_activate_ready(void)
{
    STREAM_REQUEST *cur, *prev;

    cur = stream_slots.ready;
    stream_slots.ready = stream_slots.active;
    prev = stream_slots.ready;
    stream_slots.active = cur;
    prev->state = STREAM_IDLE;
    return cur;
}

uint32 stream_update(void)
{
#ifndef CW_EXTRACTED_XA
    CdlLOC resume_pos;
    uint8 filter[2];
#endif
    uint32 has_text;
    uint32 standard;
    uint32 paused;
    uint32 playback_state, request_state;
    STREAM_REQUEST *cur;
    STREAM_REQUEST *ready;
    STREAM_REQUEST *active;
    STREAM_REQUEST *background;
    STREAM_REQUEST *prev;
    uint32 resume_threshold;
    uint32 ticks_left;
    uint32 next_message_ticks, ready_countdown, start_result;
    uint32 fade_volume, resume_ticks;
#ifndef CW_EXTRACTED_XA
    uint32 elapsed_ticks, resume_sector, timeout_ticks, retry_count;
#endif
    const uint16 *volume_setting;
    sint32 message_ticks;
    sint32 ticks_per_frame;
    sint32 fade_frames;
    sint32 target_level;
    sint32 volume_inc;
    sint32 volume;
    sint32 fade_ticks;
#ifndef CW_EXTRACTED_XA
    uint8 status;
#endif
    FUNCTION_MARKER(0x80028C8C, "SLUS_005.43");
    standard = video_standard;
    FUNCTION_MARKER(0x80028C94, "SLUS_005.43");
    stream_control.frame_ticks = (standard ? 6 : 5);
    paused = stream_control.paused;
    if (paused == 1 && stream_control.state == STREAM_PAUSED)
        return 8;
    playback_state = stream_control.state;
    if (playback_state == STREAM_HALTED)
        return 8;
    if (playback_state == STREAM_PAUSED)
        stream_control.state = STREAM_SEEK;
    else if (!paused && stream_control.was_paused == 1)
        stream_control.state = STREAM_FADE_IN;
    paused = stream_control.paused;
    stream_control.was_paused = (paused == 1 ? paused : 0);
    message_ticks = stream_control.message_ticks;
    if (message_ticks > 0)
    {
        next_message_ticks = message_ticks - stream_control.frame_ticks;
        stream_control.message_ticks = (next_message_ticks);
        if ((sint32)next_message_ticks < 0)
            stream_control.message_ticks = (0);
        cur = stream_slots.background;
        if (stream_slots.cur != cur)
            stream_control.state = STREAM_SEEK;
        goto select_current;
    }
    ready = stream_slots.ready;
    stream_control.message_ticks = (0xFFFFFFFF);
    request_state = ready->state;
    if (request_state)
    {
        cur = ready;
        if (request_state == STREAM_TEXT && !stream_slots.active->state)
        {
            stream_show_text(cur);
            if (stream_control.queue_read == stream_control.queue_write)
                goto select_background;
            goto consume_pending;
        }
        prev = stream_slots.cur;
        if (prev)
        {
            playback_state = stream_control.state;
            if (playback_state - STREAM_FADE_IN < 2 || playback_state - STREAM_VOICE < 2)
            {
                cur = prev;
                stream_control.state = STREAM_FADE_OUT;
                goto select_current;
            }
        }
        goto swap_ready;
    }
    active = stream_slots.active;
    request_state = active->state;
    cur = active;
    if (request_state)
    {
        if (request_state == STREAM_TEXT)
        {
            stream_show_text(cur);
            if (stream_control.queue_read == stream_control.queue_write)
                goto select_background;
            goto consume_pending;
        }
        prev = stream_slots.cur;
        if (prev == cur || !prev)
            goto select_current;
        playback_state = stream_control.state;
        if (playback_state - STREAM_FADE_IN >= 2 && playback_state - STREAM_VOICE >= 2)
            goto select_current;
        cur = prev;
        stream_control.state = STREAM_FADE_OUT;
        goto select_current;
    }
    background = stream_slots.next_background;
    if (!background->state)
        goto select_background;
    prev = stream_slots.cur;
    if (prev)
    {
        playback_state = stream_control.state;
        if (playback_state - STREAM_FADE_IN < 2 || playback_state - STREAM_VOICE < 2)
        {
            cur = prev;
            stream_control.state = STREAM_FADE_OUT;
            goto select_current;
        }
    }
    prev = stream_slots.background;
    cur = background;
    stream_slots.background = cur;
    stream_slots.next_background = prev;
    prev->state = STREAM_IDLE;
    stream_control.state = STREAM_SEEK;
    goto select_current;

consume_pending:
    stream_consume_pending(stream_slots.ready);
    goto select_background;

swap_ready:
    cur = stream_activate_ready();
    stream_control.state = STREAM_SEEK;
    goto select_current;

select_background:
    cur = stream_slots.background;
select_current:
    paused = stream_control.paused;
    stream_slots.cur = cur;
    if (paused == 1)
    {
        playback_state = stream_control.state;
        if (playback_state - STREAM_FADE_IN < 2 || playback_state - STREAM_VOICE < 2)
            stream_control.state = STREAM_FADE_OUT;
        else
        {
            SsSetSerialVol(0, 0, 0);
            CdControlF(9, NULL);
            stream_control.state = STREAM_PAUSED;
            return 8;
        }
    }
    if (!cur->state)
    {
        stream_slots.cur = NULL;
        SsSetSerialVol(0, 0, 0);
#ifdef CW_EXTRACTED_XA
        game_stream_files_reset();
        return stream_control.check_cd_status != 1 ? 1 : 21;
#else
        if (stream_control.check_cd_status != 1)
            return 1;
        CdControlF(1, NULL);
        if (!(CdStatus() & 0x10))
            return 21;
        stream_control.state = STREAM_HALTED;
        stream_control.device_status = (uint32)(11);
        return 11;
#endif
    }
    playback_state = stream_control.state;
    switch (playback_state)
    {
        case STREAM_SEEK:
            SsSetSerialVol(0, 0, 0);
#ifndef CW_EXTRACTED_XA
            elapsed_ticks = cur->elapsed;
            if (elapsed_ticks)
            {
                resume_sector = cur->sector + (uint32)((sint32)elapsed_ticks / 2);
                CdIntToPos((sint32)resume_sector, &resume_pos);
                CdControlF(2, (uint8 *)&resume_pos);
            }
            else
                CdControlF(2, (uint8 *)&cur->pos);
#endif
            stream_control.state = STREAM_SET_FILTER;
            return 9;
        case STREAM_SET_FILTER:
#ifndef CW_EXTRACTED_XA
            filter[0] = 1;
            filter[1] = (uint8)cur->channel;
            CdControlF(13, filter);
#endif
            stream_control.state = STREAM_START;
            return 10;
        case STREAM_START:
#ifdef CW_EXTRACTED_XA
            if (!game_stream_file_start(cur))
            {
                stream_control.state = STREAM_HALTED;
                stream_control.device_status = (uint32)(11);
                return 11;
            }
#else
            CdControlF(27, NULL);
#endif
            cur->remaining = (5);
            stream_control.state = STREAM_WAIT_READY;
            stream_control.ready_timeout = (3000);
            return 3000;
        case STREAM_WAIT_READY:
#ifdef CW_EXTRACTED_XA
            if (game_stream_file_ready())
#else
            CdControlF(1, NULL);
            status = CdStatus();
            if ((status & 0x60) == 0x20)
#endif
            {
                ready_countdown = cur->remaining - 1;
                cur->remaining = (ready_countdown);
                if ((sint32)ready_countdown > 0)
                    return ready_countdown;
                stream_control.state = STREAM_FADE_IN;
                uint32 prev_elapsed = cur->elapsed;
                start_result = cur->duration;
                has_text = (uint8)cur->text[0];
                cur->volume = (0);
                cur->elapsed = (0);
                start_result -= prev_elapsed;
                cur->remaining = (start_result);
#ifdef CW_EXTRACTED_XA
                cur->remaining = (uint32)(game_stream_file_remaining());
#endif
                if (has_text)
                {
                    start_result = message_add(cur->text, 0, (uint32)((sint32)cur->remaining / 300));
                    cur->text[0] = (uint8)(0);
                }
                return start_result;
            }
#ifdef CW_EXTRACTED_XA
            return 0;
#else
            if (status & 0x10)
            {
                stream_control.state = STREAM_HALTED;
                stream_control.device_status = (uint32)(11);
                return 11;
            }
            timeout_ticks = stream_control.ready_timeout - stream_control.frame_ticks;
            stream_control.ready_timeout = (uint32)(timeout_ticks);
            if ((sint32)timeout_ticks > 0)
                return timeout_ticks;
            retry_count = stream_control.retries + 1;
            stream_control.retries = (uint32)(retry_count);
            if ((sint32)retry_count < 16)
                stream_control.state = STREAM_SEEK;
            else
            {
                stream_control.state = STREAM_HALTED;
                stream_control.device_status = (uint32)(21);
                stream_control.retries = (uint32)(0);
            }
            return 21;
#endif
        default:
            break;
    }
#ifndef CW_EXTRACTED_XA
    if (stream_control.check_cd_status == 1)
    {
        CdControlF(1, NULL);
        if (CdStatus() & 0x10)
        {
            stream_control.state = STREAM_FADE_OUT;
            stream_control.device_status = (uint32)(11);
            cur->volume = (uint32)(0);
        }
    }
    cur->remaining = (uint32)(cur->remaining - stream_control.frame_ticks);
#else
    game_stream_file_advance(cur);
#endif
    playback_state = stream_control.state;
    if (playback_state == STREAM_FADE_IN || playback_state == STREAM_FADE_OUT)
    {
        fade_ticks = cur->fade_ticks;
        ticks_per_frame = stream_control.frame_ticks;
        if (ticks_per_frame)
            fade_frames = (sint32)((sint64)fade_ticks / ticks_per_frame);
        else
            fade_frames = fade_ticks < 0 ? 1 : -1;
        if (!ticks_per_frame)
            trap(7);
        if (fade_ticks == (sint32)0x80000000 && ticks_per_frame == -1)
            trap(0x5D);
        target_level = (sint16)*cur->target_volume;
        if (fade_frames)
            volume_inc = (sint32)((sint64)target_level / fade_frames);
        else
            volume_inc = target_level < 0 ? 1 : -1;
        if (!fade_frames)
            trap(7);
        volume_inc >>= 7;
        if (!volume_inc)
            volume_inc = 1;
        if (playback_state == STREAM_FADE_IN)
        {
            fade_volume = cur->volume;
            volume_setting = cur->target_volume;
            fade_volume += volume_inc;
            cur->volume = (fade_volume);
            volume = (sint32)((uint32)*volume_setting << 16) >> 23;
            if ((sint32)fade_volume >= volume)
            {
                request_state = cur->state;
                cur->volume = (volume);
                stream_control.state = (request_state);
            }
            volume = (sint16)cur->volume;
            SsSetSerialVol(0, (sint16)volume, (sint16)volume);
            /* Original serial mode zero leaves v0 as flags & 0x2000 */
            return 0;
        }
        fade_volume = cur->volume - volume_inc;
        cur->volume = (fade_volume);
        if ((sint32)fade_volume < 0)
            cur->volume = (0);
        volume = (sint16)cur->volume;
        SsSetSerialVol(0, (sint16)volume, (sint16)volume);
        if ((sint32)cur->remaining < 0 || !cur->volume)
        {
            if (stream_control.paused == 1)
            {
                stream_control.state = STREAM_PAUSED;
#ifdef CW_EXTRACTED_XA
                CdControlF(CdlPause, NULL);
#endif
            }
            resume_threshold = cur->fade_ticks << 1;
            ticks_left = cur->remaining;
            resume_ticks = cur->duration;
            if ((sint32)resume_threshold < (sint32)ticks_left)
                resume_ticks -= ticks_left;
            cur->elapsed = (resume_ticks);
            if (cur->state == STREAM_BACKGROUND)
            {
                if (!stream_control.paused)
                {
                    cur->elapsed = (0);
                    stream_control.state = STREAM_SEEK;
                }
                if (stream_control.stop_active == 1)
                {
                    stream_slots.active->state = STREAM_IDLE;
                    stream_control.stop_active = (0);
                }
                if (stream_control.stop_background == 1)
                {
                    stream_slots.background->state = STREAM_IDLE;
                    stream_control.stop_background = (0);
                }
            }
            else if (cur->elapsed == cur->duration || (!stream_control.paused && stream_control.device_status != 11))
            {
                cur->state = STREAM_IDLE;
                stream_control.state = STREAM_SEEK;
            }
            ready = stream_slots.ready;
            if (ready->state)
            {
                stream_activate_ready();
            }
            else if (stream_control.queue_read != stream_control.queue_write && (sint32)stream_control.message_ticks < 0 && !stream_control.paused)
            {
                stream_consume_pending(ready);
            }
            if (stream_slots.next_background->state)
            {
                background = stream_slots.background;
                cur = stream_slots.next_background;
                stream_slots.next_background = background;
                prev = stream_slots.next_background;
                stream_slots.background = cur;
                prev->state = STREAM_IDLE;
            }
            if (!stream_slots.active->state && !stream_slots.background->state && stream_control.state != STREAM_PAUSED)
            {
                if (stream_control.device_status == 11)
                {
                    stream_control.state = STREAM_HALTED;
                    return 21;
                }
                CdControlF(9, NULL);
            }
        }
        if (stream_control.device_status != 11)
            return 11;
        stream_control.state = STREAM_HALTED;
        return 21;
    }
    volume = (sint32)((uint32)*cur->target_volume << 16) >> 23;
    if ((uint32)volume != cur->volume)
    {
        cur->volume = (volume);
        SsSetSerialVol(0, (sint16)volume, (sint16)volume);
    }
    if ((sint32)cur->remaining < (sint32)cur->fade_ticks)
    {
        stream_control.state = STREAM_FADE_OUT;
        return 1;
    }
    if (!(sint16)*cur->target_volume && cur->state != STREAM_BACKGROUND)
        stream_control.state = STREAM_FADE_OUT;
    return 3;
}

uint32 stream_reset_all_queues(void)
{
    FUNCTION_MARKER(0x800278D0, "SLUS_005.43");
    stream_slots.next_background->state = STREAM_IDLE;
    stream_slots.background->state = STREAM_IDLE;
    stream_slots.ready->state = STREAM_IDLE;
    stream_slots.active->state = STREAM_IDLE;
    stream_slots.cur->state = STREAM_VOICE;
    stream_control.state = STREAM_FADE_OUT;
    return 7;
}

void stream_cancel_background(void)
{
    STREAM_REQUEST *pending;
    STREAM_REQUEST *background;
    FUNCTION_MARKER(0x80027A7C, "SLUS_005.43");
    pending = stream_slots.next_background;
    stream_control.stop_background = 1;
    pending->state = STREAM_IDLE;
    if (stream_control.state - STREAM_FADE_IN < 2 || stream_control.state - STREAM_VOICE < 2)
    {
        background = stream_slots.background;
        if (stream_slots.cur == background)
        {
            stream_control.state = STREAM_FADE_OUT;
            return;
        }
    }
    else
        background = stream_slots.background;
    background->state = STREAM_IDLE;
}

void stream_stop_scene(void)
{
    uint32 wait_idx;
    FUNCTION_MARKER(0x80082F8C, "GAME.OVL");
    stream_stop();
    stream_cancel_background();
    stream_free_idx(&scene_state.mission_sector_idx);
    for (wait_idx = 0; wait_idx < 20; ++wait_idx)
    {
        frame_advance(1);
    }
    frame_set_service(FIELD_NONE);
}

void stream_tick_field(void)
{
    uint32 callback_active;
    callback_active = sound_scene.stream_callback_active;
    FUNCTION_MARKER(0x80092B3C, "GAME.OVL");
    if (callback_active != 0)
        return;
    sound_scene.stream_callback_active = 1;
    stream_update();
    sound_scene.stream_callback_active = 0;
}

STREAM_INDEX stream_load_sector_idx(const char *idx_name, const char *data_name)
{
    typedef struct
    {
        uint32 first_sector, last_sector;
        CdlLOC pos;
        uint32 channel, blocks, duration;
    } SECTOR_ENTRY;

    typedef struct
    {
        char magic[4];
        uint32 count;
        SECTOR_ENTRY entries[];
    } SECTOR_FILE;

    typedef char sector_entry_size[sizeof(SECTOR_ENTRY) == 24 ? 1 : -1];
    typedef char sector_header_size[sizeof(SECTOR_FILE) == 8 ? 1 : -1];
    STREAM_INDEX idx;
    uint32 base_sector = 0;
    sint32 package_found;
    FUNCTION_MARKER(0x8002767C, "SLUS_005.43");
    uint32 file_bytes = res_file_size(idx_name);
    idx.reservation = heap_alloc_back(file_bytes);
    SECTOR_FILE *file = malloc(file_bytes);
    if (!file || file_bytes < sizeof(*file) || res_load_into(idx_name, file, file_bytes) != file_bytes || memcmp(file->magic, "STDT", 4) != 0 || !file->count || file->count > (file_bytes - sizeof(*file)) / sizeof(SECTOR_ENTRY))
        abort();
#ifdef CW_EXTRACTED_XA
    package_found = game_stream_package_base(data_name, &base_sector);
#else
    char path[64];
    CdlFILE package;
    sprintf(path, "\\%s;1", data_name);
    package_found = CdSearchFile(&package, path) != NULL;
    if (package_found)
        base_sector = (uint32)CdPosToInt(&package.pos);
#endif
    idx.count = file->count;
    idx.clips = malloc(idx.count * sizeof(*idx.clips));
    if (!idx.clips)
        abort();
    for (uint32 i = 0; i < idx.count; ++i)
    {
        const SECTOR_ENTRY *entry = &file->entries[i];
        STREAM_CLIP *clip = &idx.clips[i];
        clip->pos = entry->pos;
        if (package_found)
            CdIntToPos((sint32)(entry->first_sector + base_sector), &clip->pos);
        clip->channel = entry->channel;
        clip->duration = entry->duration;
    }
    free(file);
    return idx;
}
