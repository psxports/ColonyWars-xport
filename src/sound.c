#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "game_functions.h"

static sint32 sound_set_mode(sint32 mode);
static sint32 sound_resume(void);
static uint32 sound_set_master(uint32 volume);
static sint32 sound_lock_voice_slot(uint32 voice);
static sint32 sound_stop_all(void);
static sint32 sound_load_samples(void);
static sint32 sound_update_voice(uint32 voice);
static uint32 sound_find_voice(void);

SOUND_CONTROL sound_control;
SOUND_HANGAR sound_hangar;
SOUND_SCENE sound_scene;
SOUND_FRONTEND sound_frontend;

typedef struct SOUND_SAMPLE
{
    uint32 address, size, secondary_address, secondary_size, pitch;
} SOUND_SAMPLE;

typedef struct SOUND_CHANNEL
{
    uint32 flags, countdown, left, right, pitch, owner;
} SOUND_CHANNEL;

typedef struct SOUND_VOICE
{
    uint32 base_pitch, flags, mode_flags, pitch, linked_voice;
    uint8 primary_channel, secondary_channel, volume, pan, depth, reserved;
} SOUND_VOICE;

static const uint8 sound_pan_front[31] = {
    255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179, 167, 155, 143, 131, 119, 107, 95, 83, 71, 60, 48, 35, 23, 12, 0,
};

static const uint8 sound_pan_rear[31] = {
    255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179, 167, 167, 155, 155, 143, 143, 131, 131, 119, 119, 107, 107, 95, 95, 83,
};

static const uint8 sound_pan_quad[124] = {
    255, 0, 0, 255, 255, 0, 0, 230, 255, 0, 0, 191, 255, 0, 0, 160, 255, 0, 0, 119, 255, 0, 0, 67, 255, 0, 0, 36, 255, 26, 0, 8, 243, 51, 0, 3, 243, 77, 0, 1, 230, 102, 0, 0, 230, 128, 0, 0, 218, 141, 0, 0, 218, 154, 0, 0, 205, 166, 0, 0, 179, 179, 0, 0, 166, 205, 0, 0, 154, 218, 0, 0, 141, 218, 0, 0, 128, 230, 0, 0, 102, 230, 0, 0, 77, 243, 1, 0, 51, 243, 3, 0, 26, 255, 8, 0, 0, 255, 36, 0, 0, 255, 67, 0, 0, 255, 119, 0, 0, 255, 160, 0, 0, 255, 191, 0, 0, 255, 230, 0, 0, 255, 255, 0,
};

static SOUND_VOICE sound_voices[24];
static SOUND_SAMPLE sound_samples[128];
sint32 sound_sample_handles[30];
static SOUND_CHANNEL sound_channels[24];
static SpuMallocRecord sound_heap_recs[129];

sint32 sound_set_voice_pan(uint32 voice, uint32 pan)
{
    uint32 enabled;
    FUNCTION_MARKER(0x800259D8, "SLUS_005.43");
    enabled = sound_control.enabled;
    FUNCTION_MARKER(0x800259E0, "SLUS_005.43");
    if (!enabled || voice == 0xFFFFFFFF)
        return 0;
    if (voice >= 24)
        return (sint32)(voice << 3);
    if (!(sound_voices[voice].flags & 2))
        return 0;
    sound_voices[voice].pan = ((uint8)pan);
    return sound_update_voice(voice);
}

sint32 sound_set_voice_depth(uint32 voice, uint32 depth)
{
    uint32 enabled;
    FUNCTION_MARKER(0x80025A50, "SLUS_005.43");
    enabled = sound_control.enabled;
    FUNCTION_MARKER(0x80025A58, "SLUS_005.43");
    if (!enabled || voice == 0xFFFFFFFF)
        return 0;
    if (voice >= 24)
        return (sint32)(voice << 3);
    if (!(sound_voices[voice].flags & 2))
        return 0;
    sound_voices[voice].depth = ((uint8)depth);
    return sound_update_voice(voice);
}

sint32 sound_select_mode(uint32 mode)
{
    sint32 result;
    FUNCTION_MARKER(0x80024C14, "SLUS_005.43");
    result = sound_control.enabled;
    FUNCTION_MARKER(0x80024C1C, "SLUS_005.43");
    if (result)
    {
        result = sound_set_mode(mode & 255);
        sound_control.output_mode = ((uint8)mode);
    }
    return result;
}

static uint32 sound_init(uint32 mode)
{
    SpuCommonAttr attr;
    uint32 idx;
    FUNCTION_MARKER(0x80024A88, "SLUS_005.43");
    sound_set_mode(mode & 255);
    SpuInit();
    SpuInitMalloc(128, (char *)sound_heap_recs);
    attr.mask = 3;
    attr.mvol.left = 0x3FC0;
    attr.mvol.right = 0x3FC0;
    SpuSetCommonAttr(&attr);
    SpuSetReverb(0);
    for (idx = 0; idx < 128; ++idx)
    {
        sound_samples[idx].address = 0;
        sound_samples[idx].size = 0;
        sound_samples[idx].secondary_address = 0;
        sound_samples[idx].secondary_size = 0;
    }
    for (idx = 0; idx < 24; ++idx)
    {
        sound_channels[idx].flags = 0;
        sound_channels[idx].countdown = 0;
        sound_voices[idx].flags = 0;
        sound_voices[idx].primary_channel = (uint8)255;
        sound_voices[idx].secondary_channel = (uint8)255;
        sound_voices[idx].reserved = (uint8)0;
    }
    sound_control.init_reserved[1] = (uint8)0;
    sound_control.enabled = (uint8)1;
    sound_control.output_mode = (uint8)mode;
    sound_control.init_reserved[0] = (uint8)0;
    sound_control.playing = (uint8)0;
    return 1;
}

typedef struct VAG_SAMPLE
{
    const uint8 *payload;
    uint32 size, frequency;
} VAG_SAMPLE;

static sint32 sound_transfer_vag(const VAG_SAMPLE *data, const VAG_SAMPLE *secondary_data)
{
    uint32 size;
    uint32 frequency;
    uint32 slot;
    SOUND_SAMPLE *entry;
    uint32 secondary_size;
    sint32 address;
    FUNCTION_MARKER(0x80024F08, "SLUS_005.43");
    if (!sound_control.enabled)
        return -1;
    size = data->size;
    address = SpuMalloc((sint32)size);
    if (address == -1)
        return -2;
    for (slot = 0; slot < 128; ++slot)
    {
        if (!sound_samples[slot].size)
            break;
    }
    if (slot == 128)
        return -3;
    frequency = data->frequency;
    entry = &sound_samples[slot];
    entry->address = address;
    entry->size = size;
    entry->pitch = (sint32)(frequency << 12) / 44100;
    SpuSetTransferStartAddr(address);
    SpuWrite(data->payload, (size > 0x7EFF0 ? 0x7EFF0 : size));
    SpuIsTransferCompleted(1);
    if (secondary_data)
    {
        secondary_size = secondary_data->size;
        address = SpuMalloc((sint32)secondary_size);
        if (address == -1)
            return -2;
        if (secondary_data->frequency != frequency)
            return -4;
        entry->secondary_address = address;
        entry->secondary_size = secondary_size;
        SpuSetTransferStartAddr(address);
        SpuWrite(secondary_data->payload, (secondary_size > 0x7EFF0 ? 0x7EFF0 : secondary_size));
        SpuIsTransferCompleted(1);
    }
    return (sint32)slot;
}

void sound_tick(void)
{
    uint32 voice;
    SOUND_CHANNEL *entry;
    uint32 countdown;
    uint32 key_mask;
    SOUND_VOICE *owner;
    uint32 linked_idx;
    SOUND_VOICE *linked;
    uint32 linked_channel;
    uint32 owner_voice;
    sint32 status;
    sint32 secondary_channel;
    sint32 direct_countdown;
    FUNCTION_MARKER(0x800251E4, "SLUS_005.43");
    if (!sound_control.enabled)
        return;
    key_mask = 0;
    for (voice = 0; voice < 24; ++voice)
    {
        entry = &sound_channels[voice];
        countdown = entry->countdown;
        if (countdown == 1)
            key_mask |= 1u << voice;
        direct_countdown = entry->flags & 1 && countdown;
        if (entry->flags & 1 && !countdown)
        {
            status = SpuGetKeyStatus(1u << voice);
            if (status == 0 || status == 3)
            {
                owner_voice = entry->owner;
                entry->flags = 0;
                owner = &sound_voices[owner_voice];
                if (!(owner->flags & 2))
                    owner->flags = 0;
                else if (owner->flags & 4)
                {
                    linked_idx = owner->linked_voice;
                    linked = &sound_voices[linked_idx];
                    linked_channel = ((uint32)(sint8)linked->primary_channel);
                    {
                        if (linked_channel == 0xFFFFFFFF)
                            sound_samples[126].secondary_size &= 0xFFFFFFFB;
                        else
                            sound_channels[linked_channel].flags &= 0xFFFFFFFB;
                    }
                    secondary_channel = (sint8)linked->secondary_channel;
                    if (secondary_channel >= 0)
                    {
                        linked_channel = secondary_channel;
                        {
                            if (linked_channel == 0xFFFFFFFF)
                                sound_samples[126].secondary_size &= 0xFFFFFFFB;
                            else
                                sound_channels[linked_channel].flags &= 0xFFFFFFFB;
                        }
                    }
                }
            }
        }
        if (direct_countdown || entry->countdown)
        {
            if (!(entry->flags & 4))
                entry->countdown -= 1;
        }
    }
    if ((sint32)key_mask > 0)
        SpuSetKey(1, key_mask);
}

static sint32 sound_trigger_voice(sint32 sample, uint32 volume, sint32 pan, sint32 depth, uint32 pitch, uint32 flags, uint32 voice)
{
    uint32 base_pitch;
    uint32 pitch_product;
    uint32 scaled_volume;
    SpuVoiceAttr attr;

    scaled_volume = (volume & 255) * sound_control.master / 255;
    base_pitch = sound_samples[(uint32)sample].pitch;
    sound_voices[voice].flags = 1;
    pitch_product = pitch * base_pitch;
    sound_voices[voice].mode_flags = flags;
    sound_voices[voice].pan = (uint8)pan;
    sound_voices[voice].depth = (uint8)depth;
    sound_voices[voice].pitch = pitch;
    sound_voices[voice].primary_channel = (uint8)voice;
    sound_channels[voice].flags = 1;
    sound_channels[voice].countdown = 1;
    sound_voices[voice].base_pitch = base_pitch;
    sound_voices[voice].volume = (uint8)scaled_volume;
    if ((sint32)pitch_product < 0)
        pitch_product += 255;
    sound_channels[voice].pitch = (sint32)(pitch_product << 8) >> 16;
    sound_channels[voice].owner = voice;
    attr.voice = 1u << (voice & 31);
    attr.mask = 0x90;
    attr.addr = sound_samples[(uint32)sample].address;
    attr.pitch = (uint16)sound_channels[voice].pitch;
    SpuSetVoiceAttr(&attr);
    sound_voices[voice].secondary_channel = (uint8)255;
    return sound_update_voice(voice);
}

static sint32 sound_start_voice(sint32 sample, uint32 volume, sint32 pan, sint32 depth, uint32 pitch, uint32 flags)
{
    uint32 voice;
    FUNCTION_MARKER(0x8002543C, "SLUS_005.43");
    if ((uint32)sample >= 128 || !sound_control.enabled || !sound_control.playing)
        return 0;
    voice = sound_find_voice();
    return sound_trigger_voice(sample, volume, pan, depth, pitch, flags, voice);
}

static void sound_apply_channel_volume(SpuVoiceAttr *attr, uint32 channel, uint32 left, uint32 right)
{
    attr->voice = 1u << (channel & 31);
    attr->mask = 3;
    attr->volume.left = (sint16)left;
    attr->volume.right = (sint16)right;
    {
        if (channel == 0xFFFFFFFF)
            sound_samples[127].address = left;
        else
            sound_channels[channel].left = left;
    }
    {
        if (channel == 0xFFFFFFFF)
            sound_samples[127].size = right;
        else
            sound_channels[channel].right = right;
    }
    SpuSetVoiceAttr(attr);
}

static sint32 sound_update_voice_mode1(uint32 voice)
{
    SpuVoiceAttr attr;
    uint32 channel;
    uint32 volume;
    FUNCTION_MARKER(0x80025DB4, "SLUS_005.43");
    channel = (uint32)(sint8)sound_voices[voice].primary_channel;
    volume = sound_voices[voice].volume;
    if ((channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[channel].owner) != voice)
        return (sint32)volume;
    volume <<= 6;
    sound_apply_channel_volume(&attr, channel, volume, volume);
    return 0;
}

static sint32 sound_update_voice_mode2(uint32 voice)
{
    SpuVoiceAttr attr;
    uint32 channel;
    uint32 pan;
    uint32 volume;
    uint32 left;
    uint32 right;
    FUNCTION_MARKER(0x80025E68, "SLUS_005.43");
    volume = sound_voices[voice].volume;
    pan = sound_voices[voice].pan;
    volume <<= 6;
    if (sound_voices[voice].mode_flags & 2)
    {
        left = volume;
        right = 0 - volume;
    }
    else
    {
        left = (volume * sound_pan_front[pan]) >> 8;
        right = (volume * sound_pan_front[30 - pan]) >> 8;
    }
    channel = (uint32)(sint8)sound_voices[voice].primary_channel;
    if ((channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[channel].owner) != voice)
        return 1;
    sound_apply_channel_volume(&attr, channel, left, right);
    return 0;
}

static sint32 sound_update_voice_mode3(uint32 voice)
{
    SpuVoiceAttr attr;
    uint32 pan;
    uint32 volume;
    uint32 left;
    uint32 right;
    uint32 secondary_left;
    uint32 secondary_right;
    uint32 channel;
    sint32 secondary_channel;
    FUNCTION_MARKER(0x80025F9C, "SLUS_005.43");
    volume = sound_voices[voice].volume;
    pan = sound_voices[voice].pan;
    volume <<= 6;
    secondary_left = 0;
    if (((sint8)sound_voices[voice].secondary_channel) != -1)
    {
        pan <<= 2;
        left = (sound_pan_quad[pan] * volume) >> 8;
        right = (sound_pan_quad[pan + 1] * volume) >> 8;
        secondary_left = (sound_pan_quad[pan + 2] * volume) >> 8;
        secondary_right = (sound_pan_quad[pan + 3] * volume) >> 8;
    }
    else
    {
        left = (volume * sound_pan_front[pan]) >> 8;
        right = (volume * sound_pan_front[30 - pan]) >> 8;
        secondary_right = 0;
    }
    if (sound_voices[voice].mode_flags & 2)
    {
        left = volume;
        right = 0 - volume;
        secondary_left = 0;
        secondary_right = 0;
    }
    channel = (uint32)(sint8)sound_voices[voice].primary_channel;
    if ((channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[channel].owner) == voice)
    {
        sound_apply_channel_volume(&attr, channel, left, right);
    }
    secondary_channel = (sint8)sound_voices[voice].secondary_channel;
    if (secondary_channel == -1)
        return -8;
    channel = secondary_channel;
    if ((channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[channel].owner) != voice)
        return 1;
    sound_apply_channel_volume(&attr, channel, secondary_left, secondary_right);
    return 0;
}

static sint32 sound_update_voice_mode4(uint32 voice)
{
    SpuVoiceAttr attr;
    uint32 volume;
    uint32 flags;
    uint32 pan;
    uint32 depth;
    uint32 front;
    uint32 back;
    uint32 left;
    uint32 right;
    uint32 back_left;
    uint32 back_right;
    uint32 channel;
    uint32 owner;
    FUNCTION_MARKER(0x80026228, "SLUS_005.43");
    volume = sound_voices[voice].volume;
    flags = sound_voices[voice].mode_flags;
    pan = sound_voices[voice].pan;
    depth = sound_voices[voice].depth;
    volume <<= 6;
    front = volume;
    back = volume;
    if (flags & 4)
    {
        if (depth < 15)
            front = volume * depth / 15;
        else if (depth >= 16)
            back = (sint32)(volume * (31 - depth)) / 15;
    }
    left = (sint32)(front * sound_pan_front[pan]) >> 8;
    right = (sint32)(front * sound_pan_front[30 - pan]) >> 8;
    back_left = (sint32)(back * sound_pan_rear[pan]) >> 8;
    back_right = (sint32)(back * sound_pan_rear[30 - pan]) >> 8;
    if ((flags & 6) == 2 && sound_control.output_mode != 1)
    {
        left = back_left;
        right = 0 - back_right;
    }
    channel = (uint32)(sint8)sound_voices[voice].primary_channel;
    if ((channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[channel].owner) == voice)
    {
        sound_apply_channel_volume(&attr, channel, left, right);
    }
    if (sound_control.output_mode != 4 || !(flags & 4))
        return flags & 4;
    channel = (uint32)(sint8)sound_voices[voice].secondary_channel;
    if ((sint32)channel < 0)
        return 0;
    owner = (channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[channel].owner);
    if (owner != voice)
        return (sint32)owner;
    sound_apply_channel_volume(&attr, channel, back_left, 0 - back_right);
    return 0;
}

sint32 sound_start_voice_at(sint32 sample, uint32 volume, sint32 pan, sint32 depth, uint32 pitch, uint32 flags, uint32 voice)
{
    FUNCTION_MARKER(0x800265B8, "SLUS_005.43");
    if ((uint32)sample >= 128 || !sound_control.enabled || !sound_control.playing)
        return 0;
    return sound_trigger_voice(sample, volume, pan, depth, pitch, flags, voice);
}

void sound_init_level(uint32 variant, uint32 level)
{
    uint32 reservation;
    FUNCTION_MARKER(0x80026978, "SLUS_005.43");
    reservation = heap_alloc_back(0x7D000);
    if (!reservation)
        diagnostic_report(100, 0x80011DEC, (intptr)0x80011E14);
    sound_stop_all();
    sound_init(2);
    sound_load_samples();
    sound_resume();
    sound_set_master(255);
    sound_lock_voice_slot(20);
    sound_set_level(level);
    disc_set_cd_volume((sint16)audio_settings.music);
    heap_free(reservation);
}

static sint32 sound_offset_to_pan(sint32 offset)
{
    uint32 pan;
    uint32 mag;
    FUNCTION_MARKER(0x80026A34, "SLUS_005.43");
    if (offset > 0)
    {
        pan = (offset >> 8) + 15;
        if (pan >= 31)
            pan = 30;
    }
    else
    {
        mag = offset;
        if (offset < 0)
            mag = 0 - mag;
        pan = 15 - (mag >> 8);
        if ((sint32)pan < 0)
            pan = 0;
    }
    return (sint8)pan;
}

static sint32 sound_play_at_listener_body(const VECTOR *pos, uint32 sample, OBJECT_MOTION *listener)
{
    VECTOR delta;
    sint32 axis_mag;
    sint32 distance;
    sint32 delta_len;
    sint32 pan;
    sint32 depth;
    sint32 volume;
    sint32 attenuation;
    sint32 level;
    sint32 silent_result;
    uint32 range_left, packed_level;
    uint32 sq_len;
    pan = 0;
    depth = 0;
    delta.vx = (sint32)(pos->vx - listener->coords[0]) >> 2;
    delta.vy = (sint32)(pos->vy - listener->coords[1]) >> 2;
    delta.vz = (sint32)(pos->vz - listener->coords[2]) >> 2;
    ApplyMatrixLV(&object_pool.player->rot, &delta, &delta);
    axis_mag = delta.vx;
    if (axis_mag < 0)
        axis_mag = 0u - axis_mag;
    if (axis_mag >= 0x4000)
        return 0;
    axis_mag = delta.vy;
    if (axis_mag < 0)
        axis_mag = 0u - axis_mag;
    if (axis_mag >= 0x4000)
        return 0;
    axis_mag = delta.vz;
    if (axis_mag < 0)
        axis_mag = 0u - axis_mag;
    if (axis_mag >= 0x4000)
        return 0;
    distance = vector_len_approx(delta.vx, delta.vy, delta.vz);
    if (distance)
    {
        sq_len = delta.vx * (uint32)delta.vx;
        sq_len += delta.vy * (uint32)delta.vy;
        sq_len += delta.vz * (uint32)delta.vz;
        delta_len = SquareRoot0((sint32)sq_len);
        if (!delta_len)
            delta_len = 1;
        pan = (sint32)((uint32)delta.vx << 12) / delta_len;
        depth = (sint32)((uint32)delta.vz << 12) / delta_len;
        pan = (sint8)sound_offset_to_pan(pan);
        depth = (sint8)sound_offset_to_pan(depth);
        range_left = 0x4000u - distance;
        attenuation = (sint32)range_left >> 6;
        if ((sint32)range_left < 0)
            attenuation = 0;
        if (attenuation >= 256)
            attenuation = 255;
        level = (sint16)audio_settings.effects;
        silent_result = level;
        volume = (sint32)((uint32)level * (uint32)attenuation) >> 9;
    }
    else
    {
        packed_level = audio_settings.effects << 16;
        silent_result = packed_level;
        volume = (sint32)packed_level >> 17;
    }
    if (volume > 0)
        return sound_start_voice(sound_sample_handles[sample & 255], volume & 255, pan & 255, depth & 255, 256, sound_control.default_flags);
    return silent_result;
}

sint32 sound_play_at_listener(const VECTOR *pos, uint32 sample, OBJECT_MOTION *listener)
{
    FUNCTION_MARKER(0x80026AA0, "SLUS_005.43");
    return sound_play_at_listener_body(pos, sample, listener);
}

static sint32 sound_play_in_range(const uint32 pos[3], uint32 sample, uint32 pitch, sint32 axis_limit, uint32 range)
{
    VECTOR delta;
    OBJECT_MOTION *listener;
    sint32 axis_mag;
    sint32 distance;
    sint32 delta_len;
    sint32 pan;
    sint32 depth;
    sint32 volume;
    sint32 attenuation;
    sint32 level;
    sint32 silent_result;
    uint32 range_left;
    uint32 sq_len;

    listener = camera_state.active;
    pan = 0;
    depth = 0;
    delta.vx = (sint32)(pos[0] - listener->coords[0]) >> 2;
    delta.vy = (sint32)(pos[1] - listener->coords[1]) >> 2;
    delta.vz = (sint32)(pos[2] - listener->coords[2]) >> 2;
    ApplyMatrixLV(&object_pool.player->rot, &delta, &delta);
    axis_mag = delta.vx;
    if (axis_mag < 0)
        axis_mag = 0u - axis_mag;
    if (axis_mag > axis_limit)
        return 1;
    axis_mag = delta.vy;
    if (axis_mag < 0)
        axis_mag = 0u - axis_mag;
    if (axis_mag > axis_limit)
        return 1;
    axis_mag = delta.vz;
    if (axis_mag < 0)
        axis_mag = 0u - axis_mag;
    if (axis_mag > axis_limit)
        return 1;
    distance = vector_len_approx(delta.vx, delta.vy, delta.vz);
    if (distance)
    {
        sq_len = delta.vx * (uint32)delta.vx;
        sq_len += delta.vy * (uint32)delta.vy;
        sq_len += delta.vz * (uint32)delta.vz;
        delta_len = SquareRoot0((sint32)sq_len);
        if (!delta_len)
            delta_len = 1;
        pan = (sint32)((uint32)delta.vx << 12) / delta_len;
        depth = (sint32)((uint32)delta.vz << 12) / delta_len;
        pan = (sint8)sound_offset_to_pan(pan);
        depth = (sint8)sound_offset_to_pan(depth);
        range_left = range - distance;
        attenuation = (sint32)range_left >> 7;
        if ((sint32)range_left < 0)
            attenuation = 0;
        if (attenuation >= 256)
            attenuation = 255;
        level = (sint16)audio_settings.effects;
        silent_result = level;
        volume = (sint32)((uint32)level * (uint32)attenuation) >> 8;
    }
    else
    {
        volume = (sint16)audio_settings.effects;
        silent_result = 0;
    }
    if (volume > 0)
        return sound_start_voice(sound_sample_handles[sample & 255], volume & 255, pan & 255, depth & 255, pitch, sound_control.default_flags);
    return silent_result;
}

sint32 sound_play_at_camera(const uint32 pos[3], uint32 sample, uint32 pitch)
{
    FUNCTION_MARKER(0x80026D28, "SLUS_005.43");
    return sound_play_in_range(pos, sample, pitch, 199999, 200000);
}

sint32 sound_play_distant_at_camera(const uint32 pos[3], uint32 sample, uint32 pitch)
{
    FUNCTION_MARKER(0x80026FC4, "SLUS_005.43");
    return sound_play_in_range(pos, sample, pitch, 399999, 400000);
}

sint32 sound_play_sample_full(uint32 sample)
{
    FUNCTION_MARKER(0x80027550, "SLUS_005.43");
    return sound_start_voice(sound_sample_handles[sample & 255], ((uint8)audio_settings.effects), 15, 15, 256, sound_control.default_flags);
}

sint32 sound_stop_voice(uint32 voice)
{
    uint32 voice_byte_offset;
    uint32 mask;
    sint32 channel;
    FUNCTION_MARKER(0x8002589C, "SLUS_005.43");
    if (!sound_control.enabled || voice == 0xFFFFFFFF)
        return 0;
    if (voice >= 24)
        return (sint32)(voice << 3);
    voice_byte_offset = voice * 28;
    if (!(sound_voices[voice].flags & 2))
        return 0;
    mask = 0;
    channel = (sint8)sound_voices[voice].primary_channel;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) == voice)
    {
        mask = (uint32)1 << ((uint32)channel & 31);
        {
            if ((uint32)channel == 0xFFFFFFFF)
                sound_samples[126].secondary_size = 0;
            else
                sound_channels[(uint32)channel].flags = 0;
        }
    }
    channel = (sint8)sound_voices[voice].secondary_channel;
    if (channel >= 0)
    {
        if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) == voice)
        {
            mask |= (uint32)1 << ((uint32)channel & 31);
            {
                if ((uint32)channel == 0xFFFFFFFF)
                    sound_samples[126].secondary_size = 0;
                else
                    sound_channels[(uint32)channel].flags = 0;
            }
        }
    }
    SpuSetKey(0, mask);
    sound_voices[voice].flags = 0;
    return (sint32)voice_byte_offset;
}

void sound_set_voice_pitch(uint32 voice, uint32 pitch)
{
    uint32 base_pitch;
    uint32 pitch_product;
    sint32 channel;
    SpuVoiceAttr attr = {0};
    FUNCTION_MARKER(0x80025B6C, "SLUS_005.43");
    if (!sound_control.enabled || voice == 0xFFFFFFFF || voice >= 24)
        return;
    if (!(sound_voices[voice].flags & 2))
        return;
    channel = (sint8)sound_voices[voice].primary_channel;
    sound_voices[voice].pitch = pitch;
    base_pitch = sound_voices[voice].base_pitch;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) == voice)
    {
        pitch_product = pitch * base_pitch;
        attr.voice = (uint32)1 << ((uint32)channel & 31);
        attr.mask = 0x10;
        if ((sint32)pitch_product < 0)
            pitch_product += 255;
        attr.pitch = (uint16)((sint32)pitch_product >> 8);
        {
            if ((uint32)channel == 0xFFFFFFFF)
                sound_samples[127].secondary_address = attr.pitch;
            else
                sound_channels[(uint32)channel].pitch = attr.pitch;
        }
        SpuSetVoiceAttr(&attr);
    }
    channel = (sint8)sound_voices[voice].secondary_channel;
    if (channel < 0)
        return;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) != voice)
        return;
    pitch_product = pitch * base_pitch;
    attr.voice = (uint32)1 << ((uint32)channel & 31);
    attr.mask = 0x10;
    if ((sint32)pitch_product < 0)
        pitch_product += 255;
    attr.pitch = (uint16)((sint32)pitch_product >> 8);
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].secondary_address = attr.pitch;
        else
            sound_channels[(uint32)channel].pitch = attr.pitch;
    }
    SpuSetVoiceAttr(&attr);
}

sint32 sound_stop_loops(void)
{
    FUNCTION_MARKER(0x8001200C, "SLUS_005.43");
    sound_stop_voice(sound_hangar.voice[1]);
    sound_stop_voice(sound_hangar.voice[0]);
    sound_stop_voice(sound_hangar.voice[2]);
    return sound_reset_voices();
}

sint32 sound_init_loops(void)
{
    sint32 voice;
    FUNCTION_MARKER(0x80011F4C, "SLUS_005.43");
    sound_reset_voices();
    voice = sound_reserve_voice(sound_sample_handles[0], 0, 15, 15, 128, 0);
    sound_hangar.voice[0] = voice;
    voice = sound_reserve_voice(sound_sample_handles[22], 0, 15, 15, 128, 0);
    sound_hangar.voice[1] = voice;
    voice = sound_reserve_voice(sound_sample_handles[9], 0, 15, 15, 128, 0);
    sound_hangar.voice[2] = voice;
    return voice;
}

sint32 sound_reserve_voice(sint32 sample, uint32 volume, sint32 pan, sint32 depth, uint32 pitch, uint32 flags)
{
    uint32 voice;
    uint32 base_pitch;
    uint32 pitch_product;
    uint32 scaled_volume;
    SpuVoiceAttr attr = {0};
    FUNCTION_MARKER(0x80025664, "SLUS_005.43");
    if ((uint32)sample >= 128)
        return -1;
    if (!sound_control.enabled || !sound_control.playing)
        return -1;
    voice = sound_find_voice();
    scaled_volume = (uint32)(((uint64)((volume & 255) * sound_control.master) * 0x80808081) >> 32) >> 7;
    base_pitch = sound_samples[(uint32)sample].pitch;
    sound_voices[voice].flags = 3;
    pitch_product = pitch * base_pitch;
    sound_voices[voice].mode_flags = flags;
    sound_voices[voice].pan = (uint8)pan;
    sound_voices[voice].depth = (uint8)depth;
    sound_voices[voice].pitch = pitch;
    sound_voices[voice].primary_channel = (uint8)voice;
    sound_channels[voice].flags = 1;
    sound_channels[voice].countdown = 1;
    sound_voices[voice].base_pitch = base_pitch;
    sound_voices[voice].volume = (uint8)scaled_volume;
    if ((sint32)pitch_product < 0)
        pitch_product += 255;
    pitch_product = (sint32)(pitch_product << 8) >> 16;
    sound_channels[voice].pitch = pitch_product;
    sound_channels[voice].owner = voice;
    attr.voice = (uint32)1 << (voice & 31);
    attr.mask = 0x90;
    attr.addr = sound_samples[(uint32)sample].address;
    attr.pitch = sound_channels[voice].pitch;
    SpuSetVoiceAttr(&attr);
    sound_voices[voice].secondary_channel = (uint8)255;
    sound_update_voice(voice);
    return (sint32)voice;
}

static sint32 sound_set_mode(sint32 mode)
{
    FUNCTION_MARKER(0x80027624, "SLUS_005.43");
    if (mode == 2 || mode == 1)
    {
        sound_control.default_flags = 0;
        return 1;
    }
    if (mode < 3)
        return 1;
    if (mode == 4)
        sound_control.default_flags = 2;
    return 4;
}

static sint32 sound_resume(void)
{
    FUNCTION_MARKER(0x80024C98, "SLUS_005.43");
    if (sound_control.enabled)
        sound_control.playing = (uint8)1;
    return 1;
}

static uint32 sound_set_master(uint32 volume)
{
    uint32 enabled;
    FUNCTION_MARKER(0x80024BF0, "SLUS_005.43");
    enabled = sound_control.enabled;
    if (enabled)
        sound_control.master = (uint8)volume;
    return enabled;
}

static sint32 sound_lock_voice_slot(uint32 voice)
{
    FUNCTION_MARKER(0x800267A0, "SLUS_005.43");
    sound_voices[voice].reserved = (uint8)1;
    return 1;
}

void sound_set_level(uint32 level)
{
    FUNCTION_MARKER(0x80027604, "SLUS_005.43");
    audio_settings.effects = (uint16)level;
    audio_settings.effects_quarter_level = (sint32)(level << 16) >> 18;
}

static void sound_clear_channels(void)
{
    uint32 voice;

    for (voice = 0; voice < 24; ++voice)
    {
        sound_channels[voice].flags = 0;
        sound_channels[voice].countdown = 0;
        sound_voices[voice].flags = 0;
        sound_voices[voice].primary_channel = (uint8)255;
        sound_voices[voice].secondary_channel = (uint8)255;
    }
}

static sint32 sound_stop_all(void)
{
    FUNCTION_MARKER(0x80024CBC, "SLUS_005.43");
    if (!sound_control.enabled)
        return 0;
    SpuSetKey(0, 0xFFFFFF);
    sound_clear_channels();
    sound_control.playing = (uint8)0;
    return 0;
}

sint32 sound_reset_voices(void)
{
    sint32 i;
    FUNCTION_MARKER(0x800267D4, "SLUS_005.43");
    sound_clear_channels();
    SpuSetKey(0, 0xFFFFFF);
    sound_control.next_voice = 0;
    for (i = 0; i < 4; ++i)
    {
        sound_tick();
        frame_advance(1);
    }
    return 0;
}

static sint32 sound_load_samples(void)
{
    FUNCTION_MARKER(0x80026898, "SLUS_005.43");
    uint32 size = res_file_size("VAG.WAD");
    uint8 *bytes = malloc(size);
    if (!bytes || res_load_into("VAG.WAD", bytes, size) != size)
        abort();
    uint32 offset = 0;
    for (uint32 sample_idx = 0; sample_idx < 30; ++sample_idx)
    {
        uint32 extent, payload_size, frequency;
        VAG_SAMPLE vag;
        if (size - offset < 16)
            abort();
        memcpy(&extent, bytes + offset + 12, sizeof(extent));
        offset += 16;
        if (extent < 48 || extent > size - offset)
            abort();
        const uint8 *header = bytes + offset;
        memcpy(&payload_size, header + 12, sizeof(payload_size));
        memcpy(&frequency, header + 16, sizeof(frequency));
        vag.size = data_swap_endian(payload_size);
        vag.frequency = data_swap_endian(frequency);
        if (vag.size > extent - 48)
            abort();
        vag.payload = header + 48;
        sint32 sample = sound_transfer_vag(&vag, NULL);
        sound_sample_handles[sample_idx] = sample;
        if (sample < 0)
        {
#ifndef NDEBUG
            printf("qsfx - failed to transfer vag to spu ram\n");
#endif
        }
        // advance by the archive extent even when the sample ends earlier
        offset += extent;
    }
    free(bytes);
    return 0;
}

sint32 sound_set_voice_volume(uint32 voice, uint32 volume)
{
    uint32 scaled_volume;
    FUNCTION_MARKER(0x80025AC8, "SLUS_005.43");
    if (!sound_control.enabled || voice == 0xFFFFFFFF)
        return 0;
    if (voice >= 24)
        return (sint32)(voice << 3);
    volume &= 255;
    if (!(sound_voices[voice].flags & 2))
        return (sint32)volume;
    scaled_volume = (uint32)(((uint64)(volume * sound_control.master) * 0x80808081) >> 32) >> 7;
    sound_voices[voice].volume = (uint8)scaled_volume;
    return sound_update_voice(voice);
}

static sint32 sound_update_voice(uint32 voice)
{
    uint32 mode;
    FUNCTION_MARKER(0x80025D1C, "SLUS_005.43");
    mode = sound_control.output_mode;
    switch (mode)
    {
        case 1:
            return sound_update_voice_mode1(voice);
        case 2:
            return sound_update_voice_mode2(voice);
        case 3:
            return sound_update_voice_mode3(voice);
        case 4:
            return sound_update_voice_mode4(voice);
        default:
            return mode < 3 ? 1 : 4;
    }
}

static uint32 sound_find_voice(void)
{
    uint32 voice;
    FUNCTION_MARKER(0x80026528, "SLUS_005.43");
    for (;;)
    {
        voice = sound_control.next_voice + 1;
        sound_control.next_voice = voice;
        if ((sint32)voice >= 24)
            sound_control.next_voice = 0;
        voice = sound_control.next_voice;
        if (sound_voices[voice].flags & 2)
            continue;
        if (sound_voices[voice].reserved)
            continue;
        return sound_control.next_voice;
    }
}

sint32 sound_play_sample(uint32 sample)
{
    FUNCTION_MARKER(0x800274F0, "SLUS_005.43");
    return sound_start_voice(sound_sample_handles[sample & 255], (uint32)audio_settings.effects >> 2 & 255, 15, 15, 256, sound_control.default_flags);
}

sint32 sound_play_sample_pitch(uint32 sample, uint32 pitch)
{
    FUNCTION_MARKER(0x800275A8, "SLUS_005.43");
    return sound_start_voice(sound_sample_handles[sample & 255], (uint32)audio_settings.effects >> 2 & 255, 15, 15, pitch, sound_control.default_flags);
}

static void sound_update_weighted_effect(void)
{
    VECTOR relative;
    GAME_OBJECT *player;
    uint32 volume, sq_len, numerator, nx, nz, pan, depth, weighted_level;
    sint32 len, master;
    FUNCTION_MARKER(0x800E07FC, "GAME.OVL");
    if (sound_scene.effect_weight == 0)
        goto effect_audio_mute;
    relative.vx = sound_scene.effect_sum[0];
    relative.vy = sound_scene.effect_sum[1];
    player = object_pool.player;
    relative.vz = sound_scene.effect_sum[2];
    ApplyMatrixLV(&player->rot, &relative, &relative);
    if (relative.vx > 65535 || relative.vy > 65535 || relative.vz > 65535)
        goto effect_audio_mute;
    if (vector_len_approx(relative.vx, relative.vy, relative.vz) == 0)
    {
        master = (sint16)audio_settings.effects;
        sound_set_voice_pan(sound_scene.effect_voice[0], 15);
        sound_set_voice_pan(sound_scene.effect_voice[1], 15);
        volume = master & 255;
    }
    else
    {
        sq_len = relative.vx * (uint32)relative.vx;
        sq_len += relative.vy * (uint32)relative.vy;
        sq_len += relative.vz * (uint32)relative.vz;
        len = SquareRoot0((sint32)sq_len);
        if (len == 0)
            len = 1;
        numerator = (uint32)relative.vx << 12;
        if (len == -1 && numerator == 0x80000000)
            xport_mips_break(0x5D);
        nx = (uint32)((sint64)(sint32)numerator / len);
        numerator = (uint32)relative.vz << 12;
        if (len == -1 && numerator == 0x80000000)
            xport_mips_break(0x5D);
        nz = (uint32)((sint64)(sint32)numerator / len);
        pan = sound_offset_to_pan((sint32)nx) & 255;
        sound_set_voice_pan(sound_scene.effect_voice[0], pan);
        sound_set_voice_pan(sound_scene.effect_voice[1], pan);
        depth = sound_offset_to_pan((sint32)nz) & 255;
        sound_set_voice_depth(sound_scene.effect_voice[0], depth);
        sound_set_voice_depth(sound_scene.effect_voice[1], depth);
        if ((sint32)sound_scene.effect_weight >= 256)
            sound_scene.effect_weight = 255;
        weighted_level = sound_scene.effect_weight;
        weighted_level = ((sint16)audio_settings.effects) * weighted_level;
        volume = (sint32)weighted_level >> 8 & 255u;
    }
    sound_set_voice_volume(sound_scene.effect_voice[0], volume);
    sound_set_voice_volume(sound_scene.effect_voice[1], volume);
    return;
effect_audio_mute:;
    sound_set_voice_volume(sound_scene.effect_voice[0], 0);
    sound_set_voice_volume(sound_scene.effect_voice[1], 0);
}

static uint32 sound_nearby_volume(const uint32 *voice_slot, uint32 dx, uint32 dy, uint32 dz, uint32 cur_distance, uint32 pitch)
{
    VECTOR relative;
    GAME_OBJECT *player;
    uint32 voice, volume, scaled_gain, sq_len;
    uint32 numerator, nx, nz, pan, depth, gain;
    sint32 distance, len, master;

    if ((sint32)pitch < 10)
        pitch = 10;
    voice = *voice_slot;
    sound_set_voice_pitch(voice, pitch);
    player = object_pool.player;
    relative.vx = (sint32)dx >> 1;
    relative.vz = (sint32)dz >> 1;
    relative.vy = (sint32)dy >> 1;
    ApplyMatrixLV(&player->rot, &relative, &relative);
    distance = vector_len_approx(relative.vx, relative.vy, relative.vz);
    target_geometry.distance = distance;
    if (distance == 0)
        goto nearby_audio_center;
    sq_len = relative.vx * (uint32)relative.vx;
    sq_len += relative.vy * (uint32)relative.vy;
    sq_len += relative.vz * (uint32)relative.vz;
    len = SquareRoot0((sint32)sq_len);
    if (len == 0)
        len = 1;
    numerator = (uint32)relative.vx << 12;
    if (len == -1 && numerator == 0x80000000)
        xport_mips_break(0x5D);
    nx = (uint32)((sint64)(sint32)numerator / len);
    distance = target_geometry.distance;
    numerator = (uint32)relative.vz << 12;
    if (len == -1 && numerator == 0x80000000)
        xport_mips_break(0x5D);
    nz = (uint32)((sint64)(sint32)numerator / len);
    if (distance == 0)
        goto nearby_audio_center;
    pan = sound_offset_to_pan((sint32)nx) & 255;
    voice = *voice_slot;
    sound_set_voice_pan(voice, pan);
    distance = target_geometry.distance;
    (void)distance;
    depth = sound_offset_to_pan((sint32)nz) & 255;
    voice = *voice_slot;
    sound_set_voice_depth(voice, depth);
    gain = 32768 - (cur_distance << 1);
    if ((sint32)gain < 0)
        gain = 0;
    gain = (sint32)gain >> 8;
    if ((sint32)gain >= 256)
        gain = 255;
    scaled_gain = ((sint16)audio_settings.effects) * gain;
    scaled_gain = (sint32)scaled_gain >> 8;
    scaled_gain *= 170;
    return (sint32)scaled_gain >> 8 & 255u;
nearby_audio_center:
    master = (sint16)audio_settings.effects;
    voice = *voice_slot;
    volume = (sint32)(master * 85u) >> 7 & 255u;
    sound_set_voice_pan(voice, 15);
    return volume;
}

static void sound_update_nearby_objects(void)
{
    const uint32 *camera_coords;
    uint32 *voice_slot;
    GAME_OBJECT *target;
    OBJECT_MOTION *camera;
    uint32 channel;
    uint32 dx, dy, dz, prev_distance, cur_distance, voice, volume;
    FUNCTION_MARKER(0x800E0ABC, "GAME.OVL");
    for (channel = 0; channel < 2; ++channel)
    {
        voice_slot = &sound_scene.effect_voice[2 + channel];
        volume = 0;
        if (sound_scene.nearby[channel].distance > 32768)
            goto nearby_audio_volume;
        if (game_flight.sequence.control_mode != 0)
            goto nearby_audio_volume;
        target = sound_scene.nearby[channel].object;
        if (target == NULL)
            goto nearby_audio_volume;
        camera = camera_state.active;
        camera_coords = camera->coords;
        dx = (sint32)(target->motion.coords[0] - target->motion.acceleration.vx - (camera_coords[0] - camera->acceleration.vx)) >> 1;
        dy = (sint32)(target->motion.coords[1] - target->motion.acceleration.vy - (camera_coords[1] - camera->acceleration.vy)) >> 1;
        dz = (sint32)(target->motion.coords[2] - target->motion.acceleration.vz - (camera_coords[2] - camera->acceleration.vz)) >> 1;
        prev_distance = SquareRoot0((sint32)(dx * dx + dy * dy + dz * dz));
        camera_coords = (camera_state.active)->coords;
        dx = (sint32)(target->motion.coords[0] - camera_coords[0]) >> 1;
        dy = (sint32)(target->motion.coords[1] - camera_coords[1]) >> 1;
        dz = (sint32)(target->motion.coords[2] - camera_coords[2]) >> 1;
        cur_distance = SquareRoot0((sint32)(dx * dx + dy * dy + dz * dz));
        volume = sound_nearby_volume(voice_slot, dx, dy, dz, cur_distance, ((sint32)(prev_distance - cur_distance) >> 4) + 200u);
    nearby_audio_volume:
        voice = *voice_slot;
        sound_set_voice_volume(voice, volume);
    }
}

static void sound_update_nearby_effects(void)
{
    const uint32 *camera_coords;
    uint32 *voice_slot;
    OBJECT_MOTION *camera;
    uint32 channel;
    EFFECT *target;
    uint32 dx, dy, dz, prev_distance, cur_distance, voice, volume;
    FUNCTION_MARKER(0x800E1250, "GAME.OVL");
    for (channel = 0; channel < 2; ++channel)
    {
        voice_slot = &sound_scene.effect_voice[4 + channel];
        volume = 0;
        if ((sint32)effect_pool.distance[channel] > 32768)
            goto nearby_audio_volume;
        if (game_flight.sequence.control_mode != 0)
            goto nearby_audio_volume;
        camera = camera_state.active;
        camera_coords = camera->coords;
        target = effect_pool.nearby[channel];
        dx = (sint32)(((uint32)target->pos.vx) - ((uint32)target->vel.vx) - (camera_coords[0] - camera->acceleration.vx)) >> 1;
        dy = (sint32)(((uint32)target->pos.vy) - ((uint32)target->vel.vy) - (camera_coords[1] - camera->acceleration.vy)) >> 1;
        dz = (sint32)(((uint32)target->pos.vz) - ((uint32)target->vel.vz) - (camera_coords[2] - camera->acceleration.vz)) >> 1;
        prev_distance = SquareRoot0((sint32)(dx * dx + dy * dy + dz * dz));
        target = effect_pool.nearby[channel];
        camera_coords = (camera_state.active)->coords;
        dx = (sint32)(target->pos.vx - camera_coords[0]) >> 1;
        dy = (sint32)(target->pos.vy - camera_coords[1]) >> 1;
        dz = (sint32)(target->pos.vz - camera_coords[2]) >> 1;
        cur_distance = SquareRoot0((sint32)(dx * dx + dy * dy + dz * dz));
        volume = sound_nearby_volume(voice_slot, dx, dy, dz, cur_distance, ((sint32)(prev_distance - cur_distance) >> 3) + 200u);
    nearby_audio_volume:
        voice = *voice_slot;
        sound_set_voice_volume(voice, volume);
    }
}

sint32 sound_update_scene(void)
{
    const uint32 *camera_coords;
    uint32 x, y, z, distance, voice, alert, pal_mode, volume;
    EFFECT *effect;
    sint32 category;
    FUNCTION_MARKER(0x800E19E4, "GAME.OVL");
    effect = effect_pool.active_head;
    effect_pool.distance[0] = 0x7FFFFFFF;
    effect_pool.distance[1] = 0x7FFFFFFF;
    effect_pool.nearby[0] = NULL;
    effect_pool.nearby[1] = NULL;
    while (effect != NULL)
    {
        if ((sint16)effect->flags != 0)
        {
            category = (sint16)effect->category;
            if (category != 0 && category != 100 && category != 105)
            {
                x = effect->pos.vx;
                camera_coords = (camera_state.active)->coords;
                x = (sint32)(x - camera_coords[0]) >> 2;
                y = effect->pos.vy;
                y = (sint32)(y - camera_coords[1]) >> 2;
                z = effect->pos.vz;
                z = (sint32)(z - camera_coords[2]) >> 2;
                if ((sint32)((sint32)x < 0 ? 0 - x : x) >= 16768)
                    goto nearby_effect_next;
                if ((sint32)((sint32)y < 0 ? 0 - y : y) >= 16768)
                    goto nearby_effect_next;
                if ((sint32)((sint32)z < 0 ? 0 - z : z) >= 16768)
                    goto nearby_effect_next;
                distance = (uint32)vector_len_approx((sint32)x, (sint32)y, (sint32)z) << 2;
                if ((sint32)distance < (sint32)effect_pool.distance[0])
                {
                    effect_pool.distance[0] = distance;
                    effect_pool.nearby[0] = effect;
                }
                else
                {
                    if ((sint32)distance < (sint32)effect_pool.distance[1])
                    {
                        effect_pool.distance[1] = distance;
                        effect_pool.nearby[1] = effect;
                    }
                }
            }
        }
    nearby_effect_next:
        effect = effect->next;
    }
    if (sound_scene.link_active == 0)
    {
        sound_set_voice_volume(sound_scene.effect_voice[6], 0);
    }
    sound_update_weighted_effect();
    sound_update_nearby_objects();
    sound_update_nearby_effects();
    alert = scene_state.incoming_alert;
    sound_scene.effect_sum[0] = 0;
    sound_scene.effect_sum[1] = 0;
    sound_scene.effect_sum[2] = 0;
    sound_scene.effect_weight = 0;
    sound_scene.nearby[0].distance = 0x7FFFFFFF;
    sound_scene.nearby[1].distance = 0x7FFFFFFF;
    sound_scene.nearby[0].object = NULL;
    sound_scene.nearby[1].object = NULL;
    sound_scene.link_active = 0;
    if (alert != 0 && (frame_number & 3) < 2 && game_flight.sequence.control_mode == 0)
    {
        pal_mode = video_standard;
        draw_color.r = 255;
        draw_color.g = 48;
        draw_color.b = 48;
        game_font.x = 203;
        game_font.bank = 0;
        game_font.y = 220;
        if (pal_mode != 0)
            game_font.y = 233;
        font_draw_cur("INCOMING");
        voice = sound_scene.effect_voice[7];
        volume = (uint8)audio_settings.effects;
    }
    else
    {
        voice = sound_scene.effect_voice[7];
        volume = 0;
    }
    return sound_set_voice_volume(voice, volume);
}

void sound_update_link(const VECTOR *pos)
{
    VECTOR relative;
    OBJECT_MOTION *camera;
    GAME_OBJECT *player;
    uint32 link_y, axis_mag, scaled_volume, camera_y, sq_len, numerator, denominator, pan = 15, volume;
    sint32 distance, len;
    FUNCTION_MARKER(0x800E05E0, "GAME.OVL");
    camera = camera_state.active;
    relative.vx = (sint32)(pos->vx - camera->coords[0]) >> 2;
    link_y = pos->vy;
    camera_y = camera->coords[1];
    sound_scene.link_active = 1;
    relative.vy = (sint32)(link_y - camera_y) >> 2;
    player = object_pool.player;
    relative.vz = (sint32)(pos->vz - camera->coords[2]) >> 2;
    ApplyMatrixLV(&player->rot, &relative, &relative);
    axis_mag = relative.vx;
    axis_mag = (sint32)axis_mag < 0 ? 0 - axis_mag : axis_mag;
    if ((sint32)axis_mag > 199999)
        return;
    axis_mag = relative.vy;
    axis_mag = (sint32)axis_mag < 0 ? 0 - axis_mag : axis_mag;
    if ((sint32)axis_mag > 199999)
        return;
    axis_mag = relative.vz;
    axis_mag = (sint32)axis_mag < 0 ? 0 - axis_mag : axis_mag;
    if ((sint32)axis_mag > 199999)
        return;
    distance = vector_len_approx(relative.vx, relative.vy, relative.vz);
    if (distance == 0)
    {
        volume = (sint32)(sint16)audio_settings.effects;
    }
    else
    {
        sq_len = relative.vx * (uint32)relative.vx;
        sq_len += relative.vy * (uint32)relative.vy;
        sq_len += relative.vz * (uint32)relative.vz;
        len = SquareRoot0((sint32)sq_len);
        if (len == 0)
            len = 1;
        denominator = len;
        numerator = (uint32)relative.vx << 12;
        if (denominator == 0)
            xport_mips_break(7);
        if (denominator == 0xFFFFFFFF && numerator == 0x80000000)
            xport_mips_break(0x5D);
        pan = (sint32)(sint8)sound_offset_to_pan((sint32)((uint32)((sint64)(sint32)numerator / (sint32)denominator)));
        volume = 200000 - (uint32)distance;
        if ((sint32)volume < 0)
            volume = 0;
        volume = (sint32)volume >> 9;
        if ((sint32)volume >= 256)
            volume = 255;
        scaled_volume = (sint32)(sint16)audio_settings.effects;
        scaled_volume *= volume;
        volume = (sint32)scaled_volume >> 8;
    }
    sound_set_voice_pan(sound_scene.effect_voice[6], pan & 255);
    sound_set_voice_volume(sound_scene.effect_voice[6], volume & 255);
}

void sound_mute_effect_voices(void)
{
    uint32 slot;
    FUNCTION_MARKER(0x800E1CCC, "GAME.OVL");
    for (slot = 0; slot < 8; ++slot)
    {
        sound_set_voice_volume(sound_scene.effect_voice[slot], 0);
    }
}

void sound_suspend_engines(void)
{
    FUNCTION_MARKER(0x800DFFE8, "GAME.OVL");
    sound_scene.suspended_engine_level[0] = sound_scene.engine_level[0];
    sound_scene.suspended_engine_level[1] = sound_scene.engine_level[1];
    sound_set_voice_volume(sound_scene.engine_voice[0], 0);
    sound_set_voice_volume(sound_scene.engine_voice[1], 0);
    sound_tick();
}

static void sound_init_engines(void)
{
    sint32 sample, voice;
    FUNCTION_MARKER(0x800DFF1C, "GAME.OVL");
    voice = sound_reserve_voice(sound_sample_handles[9], 0, 15, 15, 256, 0);
    sample = sound_sample_handles[13];
    sound_scene.engine_voice[0] = voice;
    voice = sound_reserve_voice(sample, 0, 15, 15, 256, 0);
    sound_scene.engine_voice[1] = voice;
    sound_scene.engine_level[0] = 0;
    sound_scene.engine_level[1] = 0;
}

void sound_init_scene_voices(void)
{
    static const uint8 sample_ids[8] = {12, 12, 0, 0, 1, 1, 16, 22};
    uint32 slot, flags;
    sint32 sample, voice = 0;
    FUNCTION_MARKER(0x800E02A4, "GAME.OVL");
    for (slot = 0; slot < 8; ++slot)
    {
        sample = sound_sample_handles[sample_ids[slot]];
        flags = slot < 6 ? sound_control.default_flags : 0;
        if (slot != 0)
            sound_scene.effect_voice[slot - 1] = voice;
        voice = sound_reserve_voice(sample, 0, 15, 15, slot < 6 ? 128 : 255, flags);
    }
    sound_scene.effect_voice[7] = voice;
    sound_init_engines();
    sound_scene.effect_sum[0] = 0;
    sound_scene.effect_sum[1] = 0;
    sound_scene.effect_sum[2] = 0;
    sound_scene.effect_weight = 0;
}

static void sound_stop_engines(void)
{
    FUNCTION_MARKER(0x800DFFA0, "GAME.OVL");
    sound_stop_voice(sound_scene.engine_voice[0]);
    sound_tick();
    sound_stop_voice(sound_scene.engine_voice[1]);
    sound_tick();
}

void sound_stop_scene_voices(void)
{
    FUNCTION_MARKER(0x800E1D64, "GAME.OVL");
    sound_stop_voice(sound_scene.effect_voice[0]);
    sound_stop_voice(sound_scene.effect_voice[1]);
    sound_tick();
    sound_stop_voice(sound_scene.effect_voice[2]);
    sound_tick();
    sound_stop_voice(sound_scene.effect_voice[3]);
    sound_tick();
    sound_stop_voice(sound_scene.effect_voice[4]);
    sound_tick();
    sound_stop_voice(sound_scene.effect_voice[5]);
    sound_tick();
    sound_stop_voice(sound_scene.effect_voice[6]);
    sound_tick();
    sound_stop_voice(sound_scene.effect_voice[7]);
    sound_tick();
    sound_stop_engines();
    sound_reset_voices();
}

static void sound_accumulate_from_camera(const uint32 pos[3], uint32 intensity, OBJECT_MOTION *camera)
{
    const uint32 *camera_coords;
    uint32 range_left, gain, weight, axis, axis_sum;
    sint32 distance;
    FUNCTION_MARKER(0x800E045C, "GAME.OVL");
    camera_coords = camera->coords;
    distance = vector_len_approx((sint32)(pos[0] - camera_coords[0]), (sint32)(pos[1] - camera_coords[1]), (sint32)(pos[2] - camera_coords[2]));
    target_geometry.distance = distance;
    if (distance < 0)
        target_geometry.distance = 0;
    range_left = target_geometry.distance;
    weight = 0;
    if ((sint32)range_left <= 65536)
    {
        range_left = 65536 - range_left;
        target_geometry.distance = range_left;
        range_left <<= 12;
        if ((sint32)range_left < 0)
            range_left += 65535;
        camera = camera_state.active;
        weight = (sint32)range_left >> 16;
        for (axis = 0; axis < 3; ++axis)
        {
            axis_sum = sound_scene.effect_sum[axis];
            axis_sum += (uint32)((sint32)((pos[axis] - camera->coords[axis]) * weight) >> 12);
            sound_scene.effect_sum[axis] = axis_sum;
        }
    }
    intensity = (sint32)intensity >> 7;
    if ((sint32)intensity >= 256)
        intensity = 255;
    gain = (sint32)(((sint32)((weight << 8) - weight) >> 12) * intensity) >> 8;
    if ((sint32)gain > 0)
    {
        sound_scene.effect_weight += gain;
    }
}

void sound_accumulate_effect(const uint32 pos[3], uint32 intensity)
{
    FUNCTION_MARKER(0x800E0454, "GAME.OVL");
    sound_accumulate_from_camera(pos, intensity, camera_state.active);
}
