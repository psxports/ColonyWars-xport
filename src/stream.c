#include <string.h>

#include "game_functions.h"

typedef char stream_position_size[(sizeof(CdlLOC) == sizeof(uint32)) ? 1 : -1];

STREAM_CONTROL stream_control;
STREAM_REQUEST stream_requests[4], stream_queue[8];
STREAM_SLOTS stream_slots;

uint32 stream_stop(void)
{
    STREAM_REQUEST *current;
    STREAM_REQUEST *pending;
    uint32 state;
    STREAM_REQUEST *result;
    STREAM_REQUEST *buffer;
    FUNCTION_MARKER(0x80027934, "SLUS_005.43");
    buffer = stream_slots.ready;
    stream_control.stop_active = (uint32)(1);
    buffer->state = (uint32)(0);
    stream_slots.ready->text[0] = (uint8)(0);
    stream_slots.active->text[0] = (uint8)(0);
    current = stream_slots.cur;
    pending = stream_slots.active;
    if (current == pending)
    {
        state = stream_control.state;
        if (state - 6 < 2 || state - 2 < 2)
        {
            stream_control.state = (uint32)(7);
            return 7;
        }
        result = stream_slots.background;
        if (result)
            current->state = (uint32)(0);
        return result ? 0x8004100C + (uint32)(result - stream_requests) * 316 : 0;
    }
    if (stream_control.state == 7)
        stream_control.state = (uint32)(6);
    pending->state = (uint32)(0);
    return 6;
}

sint32 stream_init(void)
{
    FUNCTION_MARKER(0x800277D0, "SLUS_005.43");
    disc_wait_valid();
    stream_control.paused = (uint32)(0);
    stream_control.message_ticks = (uint32)(0);
    stream_control.check_cd_status = (uint32)(0);
    stream_control.queue_read = (uint32)(0);
    stream_control.queue_write = (uint32)(0);
    stream_queue[0].state = (uint32)(0);
    stream_requests[0].state = (uint32)(0);
    stream_requests[1].state = (uint32)(0);
    stream_requests[2].state = (uint32)(0);
    stream_requests[3].state = (uint32)(0);
    stream_slots.background = (STREAM_REQUEST *)(&stream_requests[0]);
    stream_slots.next_background = (STREAM_REQUEST *)(&stream_requests[1]);
    stream_slots.ready = (STREAM_REQUEST *)(&stream_requests[3]);
    stream_slots.active = (STREAM_REQUEST *)(&stream_requests[2]);
    stream_control.stop_active = (uint32)(0);
    stream_control.stop_background = (uint32)(0);
    stream_slots.cur = (STREAM_REQUEST *)(0);
    stream_control.retries = (uint32)(0);
    stream_control.state = (uint32)(0);
    stream_control.device_status = (uint32)(12);
    SsSetSerialVol(0, 0, 0);
    stream_control.frame_ticks = (uint32)(video_standard ? 6 : 5);
    return disc_wait_stream();
}

uint32 stream_clear_queue(void)
{
    uint32 producer;
    sint32 offset;
    FUNCTION_MARKER(0x80027A08, "SLUS_005.43");
    producer = stream_control.queue_write;
    stream_control.queue_read = (uint32)(producer);
    stream_queue[producer].state = (uint32)(0);
    for (offset = 2212; offset >= 0; offset -= 316)
        stream_queue[(uint32)offset / 316].text[0] = (uint8)(0);
    return stream_stop();
}

sint32 stream_enqueue(uint32 asset, uint32 value, const char *text)
{
    uint32 producer;
    STREAM_REQUEST *record;
    STREAM_REQUEST *current;
    FUNCTION_MARKER(0x80027B04, "SLUS_005.43");
    if (((stream_control.queue_write + 1) & 7) == stream_control.queue_read)
        return 0;
    if (!stream_slots.active->state && !stream_slots.ready->state)
    {
        stream_request(asset, 20000, value, text);
        return 1;
    }
    producer = stream_control.queue_write;
    record = &stream_queue[producer];
    record->state = (uint32)(0);
    record->priority = (uint32)(20000);
    record->duration = (uint32)(asset);
    record->elapsed = (uint32)(0);
    record->remaining = (uint32)(0);
    if (text)
        strcpy((char *)record->text, text);
    else
        record->text[0] = (uint8)(0);
    record->carrier = (uint32)(value);
    record->state = (uint32)(1);
    current = stream_slots.cur;
    if (!current || !current->state)
        stream_control.state = (uint32)(4);
    stream_control.queue_write = (uint32)((producer + 1) & 7);
    return 1;
}

uint32 stream_request(uint32 asset, sint32 priority, uint32 value, const char *text)
{
    STREAM_REQUEST *buffer;
    STREAM_REQUEST *current;
    uint32 result;
    sint32 accept;
    FUNCTION_MARKER(0x80027CC0, "SLUS_005.43");
    buffer = stream_slots.ready;
    result = buffer->state;
    accept = 0;
    if (result)
    {
        result = priority < (sint32)buffer->priority;
        if (!result)
            accept = 1;
    }
    else
    {
        result = stream_slots.active->state;
        if (!result)
            accept = 1;
    }
    if (!accept)
    {
        current = stream_slots.active;
        result = current->state;
        if (result)
        {
            result = priority < (sint32)current->priority;
            if (!result)
                accept = 1;
        }
    }
    if (!accept)
        return result;
    stream_slots.ready->priority = (uint32)((uint32)priority);
    stream_slots.ready->duration = (uint32)(asset);
    stream_slots.ready->elapsed = (uint32)(0);
    stream_slots.ready->remaining = (uint32)(0);
    buffer = stream_slots.ready;
    if (text)
        strcpy((char *)buffer->text, text);
    else
        stream_slots.ready->text[0] = (uint8)(0);
    stream_slots.ready->carrier = (uint32)(value);
    stream_slots.ready->state = (uint32)(1);
    current = stream_slots.cur;
    if (current)
    {
        result = current->state;
        if (result)
            return result;
    }
    stream_control.state = (uint32)(4);
    return 4;
}

uint32 stream_request_segments(uint32 position, uint32 sectors, uint32 asset, const uint16 *segments, sint32 priority, uint32 value, const char *text)
{
    STREAM_REQUEST *buffer;
    STREAM_REQUEST *current;
    uint32 result;
    uint32 word;
    sint32 accept;
    FUNCTION_MARKER(0x800280C4, "SLUS_005.43");
    buffer = stream_slots.ready;
    result = buffer->state;
    accept = 0;
    if (result)
    {
        result = priority < (sint32)buffer->priority;
        if (!result)
            accept = 1;
    }
    else
    {
        result = stream_slots.active->state;
        if (!result)
            accept = 1;
    }
    if (!accept)
    {
        current = stream_slots.active;
        result = current->state;
        if (result)
        {
            result = priority < (sint32)current->priority;
            if (!result)
                accept = 1;
        }
    }
    if (!accept)
        return result;
    if (!(sint16)*segments)
        return stream_request(asset, priority, value, text);
    stream_slots.ready->priority = (uint32)((uint32)priority);
    buffer = stream_slots.ready;
    word = r_u32(position);
    memcpy(&buffer->position, &word, sizeof(word));
    result = (uint32)CdPosToInt((CdlLOC *)psx_addr(position, sizeof(CdlLOC)));
    stream_slots.ready->sector = (uint32)(result);
    stream_slots.ready->channel = (uint32)(sectors);
    stream_slots.ready->target_volume = (const uint16 *)(segments);
    stream_slots.ready->fade_ticks = (uint32)(75);
    stream_slots.ready->duration = (uint32)(asset);
    stream_slots.ready->elapsed = (uint32)(0);
    stream_slots.ready->remaining = (uint32)(0);
    buffer = stream_slots.ready;
    if (text)
        strcpy((char *)buffer->text, text);
    else
        stream_slots.ready->text[0] = (uint8)(0);
    stream_slots.ready->carrier = (uint32)(value);
    buffer = stream_slots.ready;
    stream_control.stop_active = (uint32)(0);
    buffer->state = (uint32)(2);
    current = stream_slots.cur;
    if (current)
    {
        result = current->state;
        if (result)
            return result;
    }
    stream_control.state = (uint32)(4);
    return 4;
}

uint32 stream_request_position(uint32 position, uint32 sectors, uint32 asset)
{
    STREAM_REQUEST *current;
    STREAM_REQUEST *buffer;
    uint32 result;
    uint32 word;
    uint32 shift;
    uint32 mask;
    uint32 destination;
    FUNCTION_MARKER(0x800282F4, "SLUS_005.43");
    buffer = stream_slots.next_background;
    FUNCTION_MARKER(0x800282FC, "SLUS_005.43");
    buffer->state = (uint32)(0);
    stream_slots.next_background->priority = (uint32)(0);
    buffer = stream_slots.next_background;
    shift = ((position + 3) & 3) * 8;
    word = r_u32((position + 3) & 0xFFFFFFFC) << (24 - shift);
    shift = (position & 3) * 8;
    mask = 0xFFFFFFFF;
    mask >>= shift;
    word = (word & ~mask) | (r_u32(position & 0xFFFFFFFC) >> shift);
    memcpy(&buffer->position, &word, sizeof(word));
    result = (uint32)CdPosToInt((CdlLOC *)psx_addr(position, sizeof(CdlLOC)));
    stream_slots.next_background->sector = (uint32)(result);
    stream_slots.next_background->channel = (uint32)(sectors);
    stream_slots.next_background->target_volume = (const uint16 *)(&audio_settings.music);
    stream_slots.next_background->fade_ticks = (uint32)(75);
    stream_slots.next_background->duration = (uint32)(asset);
    stream_slots.next_background->elapsed = (uint32)(0);
    stream_slots.next_background->remaining = (uint32)(0);
    stream_slots.next_background->text[0] = (uint8)(0);
    stream_slots.next_background->carrier = (uint32)(0);
    buffer = stream_slots.next_background;
    stream_control.stop_background = (uint32)(0);
    buffer->state = (uint32)(3);
    current = stream_slots.cur;
    if (current)
    {
        result = current->state;
        if (result)
            return result;
    }
    stream_control.state = (uint32)(4);
    return 4;
}

sint32 stream_enqueue_segments(uint32 position, uint32 sectors, uint32 asset, const uint16 *segments, uint32 value, const char *text)
{
    STREAM_REQUEST *current;
    uint32 initial;
    uint32 consumer;
    uint32 producer;
    STREAM_REQUEST *record;
    uint32 word;
    uint32 shift;
    uint32 mask;
    uint32 destination;
    uint32 result;
    FUNCTION_MARKER(0x80027E2C, "SLUS_005.43");
    initial = stream_control.queue_write;
    FUNCTION_MARKER(0x80027E34, "SLUS_005.43");
    consumer = stream_control.queue_read;
    if (((initial + 1) & 7) == consumer)
        return 0;
    if (!(sint16)*segments)
    {
        stream_enqueue(asset, value, text);
        return 1;
    }
    if (!stream_slots.active->state && !stream_slots.ready->state)
    {
        stream_request_segments(position, sectors, asset, segments, 20000, value, text);
        return 1;
    }
    producer = stream_control.queue_write;
    record = &stream_queue[producer];
    record->priority = (uint32)(20000);
    record->state = (uint32)(0);
    shift = ((position + 3) & 3) * 8;
    word = r_u32((position + 3) & 0xFFFFFFFC) << (24 - shift);
    shift = (position & 3) * 8;
    mask = 0xFFFFFFFF;
    mask >>= shift;
    word = (word & ~mask) | (r_u32(position & 0xFFFFFFFC) >> shift);
    memcpy(&record->position, &word, sizeof(word));
    result = (uint32)CdPosToInt((CdlLOC *)psx_addr(position, sizeof(CdlLOC)));
    record->sector = (uint32)(result);
    record->channel = (uint32)(sectors);
    record->target_volume = (const uint16 *)(segments);
    record->fade_ticks = (uint32)(75);
    record->duration = (uint32)(asset);
    record->elapsed = (uint32)(0);
    record->remaining = (uint32)(0);
    if (text)
        strcpy((char *)record->text, text);
    else
        record->text[0] = (uint8)(0);
    record->carrier = (uint32)(value);
    record->state = (uint32)(2);
    current = stream_slots.cur;
    if (!current || !current->state)
        stream_control.state = (uint32)(4);
    stream_control.queue_write = (uint32)((producer + 1) & 7);
    return 1;
}

uint32 stream_update(void)
{
#ifndef CW_EXTRACTED_XA
    CdlLOC position;
    uint8 filter[2];
#endif
    uint32 has_text;
    uint32 standard;
    uint32 pause;
    uint32 state;
    STREAM_REQUEST *current;
    STREAM_REQUEST *ready;
    STREAM_REQUEST *active;
    STREAM_REQUEST *background;
    STREAM_REQUEST *previous;
    STREAM_REQUEST *source;
    STREAM_REQUEST *destination;
    uint32 offset;
    uint32 first;
    uint32 second;
    uint32 third;
    uint32 fourth;
    uint32 count;
    uint32 result;
    const uint16 *target;
    sint32 remaining;
    sint32 divisor;
    sint32 quotient;
    sint32 numerator;
    sint32 increment;
    sint32 volume;
    sint32 duration;
#ifndef CW_EXTRACTED_XA
    uint8 status;
#endif
    FUNCTION_MARKER(0x80028C8C, "SLUS_005.43");
    standard = video_standard;
    FUNCTION_MARKER(0x80028C94, "SLUS_005.43");
    stream_control.frame_ticks = (uint32)(standard ? 6 : 5);
    pause = stream_control.paused;
    if (pause == 1 && stream_control.state == 8)
        return 8;
    state = stream_control.state;
    if (state == 21)
        return 8;
    if (state == 8)
        stream_control.state = (uint32)(4);
    else if (!pause && stream_control.was_paused == 1)
        stream_control.state = (uint32)(6);
    pause = stream_control.paused;
    stream_control.was_paused = (uint32)(pause == 1 ? pause : 0);
    remaining = (sint32)stream_control.message_ticks;
    if (remaining > 0)
    {
        result = (uint32)remaining - stream_control.frame_ticks;
        stream_control.message_ticks = (uint32)(result);
        if ((sint32)result < 0)
            stream_control.message_ticks = (uint32)(0);
        current = stream_slots.background;
        if (stream_slots.cur != current)
            stream_control.state = (uint32)(4);
        goto select_current;
    }
    ready = stream_slots.ready;
    stream_control.message_ticks = (uint32)(0xFFFFFFFF);
    state = ready->state;
    if (state)
    {
        current = ready;
        if (state == 1 && !stream_slots.active->state)
        {
            if ((uint8)current->text[0])
            {
                result = current->duration - current->elapsed;
                stream_control.message_ticks = (uint32)(result);
                message_add((char *)current->text, 0, (uint32)((sint32)result / 300));
                current->text[0] = (uint8)(0);
            }
            current->state = (uint32)(0);
            if (stream_control.queue_read == stream_control.queue_write)
                goto select_background;
            goto consume_pending;
        }
        previous = stream_slots.cur;
        if (previous)
        {
            state = stream_control.state;
            if (state - 6 < 2 || state - 2 < 2)
            {
                current = previous;
                stream_control.state = (uint32)(7);
                goto select_current;
            }
        }
        goto swap_ready;
    }
    active = stream_slots.active;
    state = active->state;
    current = active;
    if (state)
    {
        if (state == 1)
        {
            if ((uint8)current->text[0])
            {
                result = current->duration - current->elapsed;
                stream_control.message_ticks = (uint32)(result);
                message_add((char *)current->text, 0, (uint32)((sint32)result / 300));
                current->text[0] = (uint8)(0);
            }
            current->state = (uint32)(0);
            if (stream_control.queue_read == stream_control.queue_write)
                goto select_background;
            goto consume_pending;
        }
        previous = stream_slots.cur;
        if (previous == current || !previous)
            goto select_current;
        state = stream_control.state;
        if (state - 6 >= 2 && state - 2 >= 2)
            goto select_current;
        current = previous;
        stream_control.state = (uint32)(7);
        goto select_current;
    }
    background = stream_slots.next_background;
    if (!background->state)
        goto select_background;
    previous = stream_slots.cur;
    if (previous)
    {
        state = stream_control.state;
        if (state - 6 < 2 || state - 2 < 2)
        {
            current = previous;
            stream_control.state = (uint32)(7);
            goto select_current;
        }
    }
    previous = stream_slots.background;
    current = background;
    stream_slots.background = (STREAM_REQUEST *)(current);
    stream_slots.next_background = (STREAM_REQUEST *)(previous);
    previous->state = (uint32)(0);
    stream_control.state = (uint32)(4);
    goto select_current;

consume_pending:
    destination = stream_slots.ready;
    source = &stream_queue[stream_control.queue_read];
    *destination = *source;
    stream_queue[stream_control.queue_read].state = (uint32)(0);
    count = stream_control.queue_read;
    current = stream_slots.ready;
    active = stream_slots.active;
    stream_control.queue_read = (uint32)((count + 1) & 7);
    stream_slots.ready = (STREAM_REQUEST *)(active);
    stream_slots.active = (STREAM_REQUEST *)(current);
    active->state = (uint32)(0);
    goto select_background;

swap_ready:
    active = stream_slots.active;
    current = stream_slots.ready;
    stream_slots.ready = (STREAM_REQUEST *)(active);
    previous = stream_slots.ready;
    stream_slots.active = (STREAM_REQUEST *)(current);
    previous->state = (uint32)(0);
    stream_control.state = (uint32)(4);
    goto select_current;

select_background:
    current = stream_slots.background;
select_current:
    pause = stream_control.paused;
    stream_slots.cur = (STREAM_REQUEST *)(current);
    if (pause == 1)
    {
        state = stream_control.state;
        if (state - 6 < 2 || state - 2 < 2)
            stream_control.state = (uint32)(7);
        else
        {
            SsSetSerialVol(0, 0, 0);
            CdControlF(9, NULL);
            stream_control.state = (uint32)(8);
            return 8;
        }
    }
    if (!current->state)
    {
        stream_slots.cur = (STREAM_REQUEST *)(0);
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
        stream_control.state = (uint32)(21);
        stream_control.device_status = (uint32)(11);
        return 11;
#endif
    }
    state = stream_control.state;
    switch (state)
    {
    case 4:
        SsSetSerialVol(0, 0, 0);
#ifndef CW_EXTRACTED_XA
        result = current->elapsed;
        if (result)
        {
            result = current->sector + (uint32)((sint32)result / 2);
            CdIntToPos((sint32)result, &position);
            CdControlF(2, (uint8 *)&position);
        }
        else
            CdControlF(2, (uint8 *)&current->position);
#endif
        stream_control.state = (uint32)(9);
        return 9;
    case 9:
#ifndef CW_EXTRACTED_XA
        filter[0] = 1;
        filter[1] = (uint8)current->channel;
        CdControlF(13, filter);
#endif
        stream_control.state = (uint32)(10);
        return 10;
    case 10:
#ifdef CW_EXTRACTED_XA
        if (!game_stream_file_start(current)) {
            stream_control.state = (uint32)(21);
            stream_control.device_status = (uint32)(11);
            return 11;
        }
#else
        CdControlF(27, NULL);
#endif
        current->remaining = (uint32)(5);
        stream_control.state = (uint32)(5);
        stream_control.ready_timeout = (uint32)(3000);
        return 3000;
    case 5:
#ifdef CW_EXTRACTED_XA
        if (game_stream_file_ready())
#else
        CdControlF(1, NULL);
        status = CdStatus();
        if ((status & 0x60) == 0x20)
#endif
        {
            result = current->remaining - 1;
            current->remaining = (uint32)(result);
            if ((sint32)result > 0)
                return result;
            stream_control.state = (uint32)(6);
            previous = current->elapsed;
            result = current->duration;
            has_text = (uint8)current->text[0];
            current->volume = (uint32)(0);
            current->elapsed = (uint32)(0);
            result -= previous;
            current->remaining = (uint32)(result);
#ifdef CW_EXTRACTED_XA
            current->remaining = (uint32)(game_stream_file_remaining());
#endif
            if (has_text)
            {
                result = (uint32)message_add((char *)current->text, 0,
                    (uint32)((sint32)current->remaining / 300));
                current->text[0] = (uint8)(0);
            }
            return result;
        }
#ifdef CW_EXTRACTED_XA
        return 0;
#else
        if (status & 0x10)
        {
            stream_control.state = (uint32)(21);
            stream_control.device_status = (uint32)(11);
            return 11;
        }
        result = stream_control.ready_timeout - stream_control.frame_ticks;
        stream_control.ready_timeout = (uint32)(result);
        if ((sint32)result > 0)
            return result;
        result = stream_control.retries + 1;
        stream_control.retries = (uint32)(result);
        if ((sint32)result < 16)
            stream_control.state = (uint32)(4);
        else
        {
            stream_control.state = (uint32)(21);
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
            stream_control.state = (uint32)(7);
            stream_control.device_status = (uint32)(11);
            current->volume = (uint32)(0);
        }
    }
    current->remaining = (uint32)(current->remaining - stream_control.frame_ticks);
#else
    game_stream_file_advance(current);
#endif
    state = stream_control.state;
    if (state == 6 || state == 7)
    {
        duration = (sint32)current->fade_ticks;
        divisor = (sint32)stream_control.frame_ticks;
        if (divisor)
            quotient = (sint32)((sint64)duration / divisor);
        else
            quotient = duration < 0 ? 1 : -1;
        if (!divisor)
            trap(7);
        if (duration == (sint32)0x80000000 && divisor == -1)
            trap(0x5D);
        numerator = (sint16)*current->target_volume;
        if (quotient)
            increment = (sint32)((sint64)numerator / quotient);
        else
            increment = numerator < 0 ? 1 : -1;
        if (!quotient)
            trap(7);
        increment >>= 7;
        if (!increment)
            increment = 1;
        if (state == 6)
        {
            result = current->volume;
            target = current->target_volume;
            result += (uint32)increment;
            current->volume = (uint32)(result);
            volume = (sint32)((uint32)*target << 16) >> 23;
            if ((sint32)result >= volume)
            {
                state = current->state;
                current->volume = (uint32)((uint32)volume);
                stream_control.state = (uint32)(state);
            }
            volume = (sint16)current->volume;
            SsSetSerialVol(0, (sint16)volume, (sint16)volume);
            /* Original serial mode zero leaves v0 as flags & 0x2000 */
            return 0;
        }
        result = current->volume - (uint32)increment;
        current->volume = (uint32)(result);
        if ((sint32)result < 0)
            current->volume = (uint32)(0);
        volume = (sint16)current->volume;
        SsSetSerialVol(0, (sint16)volume, (sint16)volume);
        if ((sint32)current->remaining < 0 || !current->volume)
        {
            if (stream_control.paused == 1) {
                stream_control.state = (uint32)(8);
#ifdef CW_EXTRACTED_XA
                CdControlF(CdlPause, NULL);
#endif
            }
            first = current->fade_ticks << 1;
            second = current->remaining;
            result = current->duration;
            if ((sint32)first < (sint32)second)
                result -= second;
            current->elapsed = (uint32)(result);
            if (current->state == 3)
            {
                if (!stream_control.paused)
                {
                    current->elapsed = (uint32)(0);
                    stream_control.state = (uint32)(4);
                }
                if (stream_control.stop_active == 1)
                {
                    stream_slots.active->state = (uint32)(0);
                    stream_control.stop_active = (uint32)(0);
                }
                if (stream_control.stop_background == 1)
                {
                    stream_slots.background->state = (uint32)(0);
                    stream_control.stop_background = (uint32)(0);
                }
            }
            else if (current->elapsed == current->duration ||
                (!stream_control.paused && stream_control.device_status != 11))
            {
                current->state = (uint32)(0);
                stream_control.state = (uint32)(4);
            }
            ready = stream_slots.ready;
            if (ready->state)
            {
                active = stream_slots.active;
                current = stream_slots.ready;
                stream_slots.ready = (STREAM_REQUEST *)(active);
                previous = stream_slots.ready;
                stream_slots.active = (STREAM_REQUEST *)(current);
                previous->state = (uint32)(0);
            }
            else if (stream_control.queue_read != stream_control.queue_write &&
                (sint32)stream_control.message_ticks < 0 && !stream_control.paused)
            {
                destination = ready;
                source = &stream_queue[stream_control.queue_read];
                *destination = *source;
                stream_queue[stream_control.queue_read].state = (uint32)(0);
                count = stream_control.queue_read;
                current = stream_slots.ready;
                active = stream_slots.active;
                stream_control.queue_read = (uint32)((count + 1) & 7);
                stream_slots.ready = (STREAM_REQUEST *)(active);
                stream_slots.active = (STREAM_REQUEST *)(current);
                active->state = (uint32)(0);
            }
            if (stream_slots.next_background->state)
            {
                background = stream_slots.background;
                current = stream_slots.next_background;
                stream_slots.next_background = (STREAM_REQUEST *)(background);
                previous = stream_slots.next_background;
                stream_slots.background = (STREAM_REQUEST *)(current);
                previous->state = (uint32)(0);
            }
            if (!stream_slots.active->state && !stream_slots.background->state &&
                stream_control.state != 8)
            {
                if (stream_control.device_status == 11)
                {
                    stream_control.state = (uint32)(21);
                    return 21;
                }
                CdControlF(9, NULL);
            }
        }
        if (stream_control.device_status != 11)
            return 11;
        stream_control.state = (uint32)(21);
        return 21;
    }
    volume = (sint32)((uint32)*current->target_volume << 16) >> 23;
    if ((uint32)volume != current->volume)
    {
        current->volume = (uint32)((uint32)volume);
        SsSetSerialVol(0, (sint16)volume, (sint16)volume);
    }
    if ((sint32)current->remaining < (sint32)current->fade_ticks)
    {
        stream_control.state = (uint32)(7);
        return 1;
    }
    if (!(sint16)*current->target_volume && current->state != 3)
        stream_control.state = (uint32)(7);
    return 3;
}

uint32 stream_reset_all_queues(void)
{
    FUNCTION_MARKER(0x800278D0, "SLUS_005.43");
    stream_slots.next_background->state = (uint32)(0);
    stream_slots.background->state = (uint32)(0);
    stream_slots.ready->state = (uint32)(0);
    stream_slots.active->state = (uint32)(0);
    stream_slots.cur->state = (uint32)(2);
    stream_control.state = (uint32)(7);
    return 7;
}

uint32 stream_cancel_current(void)
{
    STREAM_REQUEST *buffer;
    uint32 mode;
    STREAM_REQUEST *current;
    STREAM_REQUEST *result;
    FUNCTION_MARKER(0x80027A7C, "SLUS_005.43");
    buffer = stream_slots.next_background;
    stream_control.stop_background = (uint32)(1);
    buffer->state = (uint32)(0);
    mode = stream_control.state;
    if (mode - 6 < 2 || mode - 2 < 2)
    {
        current = stream_slots.cur;
        result = stream_slots.background;
        if (current == result)
        {
            stream_control.state = (uint32)(7);
            return 7;
        }
    }
    else
        result = stream_slots.background;
    result->state = (uint32)(0);
    return result ? 0x8004100C + (uint32)(result - stream_requests) * 316 : 0;
}
