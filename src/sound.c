#include <stdio.h>
#include <string.h>

#include "game_functions.h"

SOUND_CONTROL sound_control;
SOUND_HANGAR sound_hangar;
SOUND_SCENE sound_scene;
SOUND_FRONTEND sound_frontend;

static const uint8 sound_pan_front[31] = {
    255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179,
    167, 155, 143, 131, 119, 107, 95, 83, 71, 60, 48, 35, 23, 12, 0,
};

static const uint8 sound_pan_rear[31] = {
    255, 255, 255, 255, 255, 255, 255, 255, 243, 243, 230, 230, 218, 218, 205, 179,
    167, 167, 155, 155, 143, 143, 131, 131, 119, 119, 107, 107, 95, 95, 83,
};

static const uint8 sound_pan_quad[124] = {
    255, 0, 0, 255, 255, 0, 0, 230, 255, 0, 0, 191, 255, 0, 0, 160,
    255, 0, 0, 119, 255, 0, 0, 67, 255, 0, 0, 36, 255, 26, 0, 8,
    243, 51, 0, 3, 243, 77, 0, 1, 230, 102, 0, 0, 230, 128, 0, 0,
    218, 141, 0, 0, 218, 154, 0, 0, 205, 166, 0, 0, 179, 179, 0, 0,
    166, 205, 0, 0, 154, 218, 0, 0, 141, 218, 0, 0, 128, 230, 0, 0,
    102, 230, 0, 0, 77, 243, 1, 0, 51, 243, 3, 0, 26, 255, 8, 0,
    0, 255, 36, 0, 0, 255, 67, 0, 0, 255, 119, 0, 0, 255, 160, 0,
    0, 255, 191, 0, 0, 255, 230, 0, 0, 255, 255, 0,
};

SOUND_VOICE sound_voices[24];
SOUND_SAMPLE sound_samples[128];
sint32 sound_sample_handles[30];
SOUND_CHANNEL sound_channels[24];
SOUND_SAVED_VOLUME sound_saved_volume[24];
SpuMallocRecord sound_heap_records[129];

void sound_disable_sample(uint32 index)
{
    FUNCTION_MARKER(0x800267BC, "SLUS_005.43");
    sound_voices[index].reserved = (uint8)(0);
}

sint32 sound_set_voice_left(uint32 voice, uint32 level)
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
    sound_voices[voice].pan = (uint8)((uint8)level);
    return sound_update_voice(voice);
}

sint32 sound_set_voice_right(uint32 voice, uint32 level)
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
    sound_voices[voice].depth = (uint8)((uint8)level);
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
        result = sound_set_mode((sint32)(mode & 255));
        sound_control.output_mode = (uint8)((uint8)mode);
    }
    return result;
}

sint32 sound_free_sample(uint32 sample)
{
    SOUND_SAMPLE *record;
    uint32 address;
    FUNCTION_MARKER(0x80025108, "SLUS_005.43");
    FUNCTION_MARKER(0x80025110, "SLUS_005.43");
    if ((uint32)sample >= 128)
        return -1;
    if (!sound_control.enabled)
        return -1;
    record = &sound_samples[sample];
    if (!record->address)
        return -1;
    address = record->secondary_address;
    if (address)
    {
        SpuFree(address);
        record->secondary_size = (uint32)(0);
        record->pitch = (uint32)(0);
    }
    SpuFree(record->address);
    record->size = (uint32)(0);
    record->pitch = (uint32)(0);
    return 1;
}

void sound_shutdown(void)
{
    FUNCTION_MARKER(0x80024C54, "SLUS_005.43");
    FUNCTION_MARKER(0x80024C5C, "SLUS_005.43");
    if (sound_control.enabled)
    {
        SpuSetKey(0, 0xFFFFFF);
        SpuQuit();
        sound_control.enabled = (uint8)(0);
    }
}

sint32 sound_init_heap(void)
{
    FUNCTION_MARKER(0x80024A60, "SLUS_005.43");
    return SpuInitMalloc(128, (char *)sound_heap_records);
}

uint32 sound_init(uint32 mode)
{
    SpuCommonAttr attribute;
    uint32 index;
    uint32 offset;
    FUNCTION_MARKER(0x80024A88, "SLUS_005.43");
    sound_set_mode((sint32)(mode & 255));
    SpuInit();
    SpuInitMalloc(128, (char *)sound_heap_records);
    attribute.mask = 3;
    attribute.mvol.left = 0x3FC0;
    attribute.mvol.right = 0x3FC0;
    SpuSetCommonAttr(&attribute);
    SpuSetReverb(0);
    for (index = 0, offset = 0; index < 128; ++index, offset += 20)
    {
        sound_samples[offset / 20].address = (uint32)(0);
        sound_samples[offset / 20].size = (uint32)(0);
        sound_samples[offset / 20].secondary_address = (uint32)(0);
        sound_samples[offset / 20].secondary_size = (uint32)(0);
    }
    for (index = 0, offset = 0; index < 24; ++index, offset += 28)
    {
        sound_channels[offset / 28].flags = (uint32)(0);
        sound_channels[offset / 28].countdown = (uint32)(0);
        sound_voices[offset / 28].flags = (uint32)(0);
        sound_voices[offset / 28].primary_channel = (uint8)(255);
        sound_voices[offset / 28].secondary_channel = (uint8)(255);
        sound_voices[index].reserved = (uint8)(0);
    }
    sound_control.init_reserved[1] = (uint8)(0);
    sound_control.enabled = (uint8)(1);
    sound_control.output_mode = (uint8)(mode);
    sound_control.init_reserved[0] = (uint8)(0);
    sound_control.playing = (uint8)(0);
    return 1;
}

sint32 sound_mute_voices(void)
{
    SpuVoiceAttr attribute;
    uint32 voice;
    uint32 bit;
    uint32 offset;
    FUNCTION_MARKER(0x80024D64, "SLUS_005.43");
    for (voice = 0, offset = 0; voice < 24; ++voice, offset += 28)
    {
        bit = 1u << voice;
        attribute.voice = bit;
        attribute.mask = 3;
        SpuGetVoiceAttr(&attribute);
        sound_saved_volume[voice].left = (uint32)((uint32)attribute.volume.left);
        sound_saved_volume[voice].right = (uint32)((uint32)attribute.volume.right);
        attribute.voice = bit;
        attribute.mask = 3;
        attribute.volume.left = 0;
        attribute.volume.right = 0;
        sound_channels[offset / 28].left = (uint32)(0);
        sound_channels[offset / 28].right = (uint32)(0);
        SpuSetVoiceAttr(&attribute);
    }
    return 0;
}

sint32 sound_restore_voices(void)
{
    SpuVoiceAttr attribute;
    uint32 voice;
    uint32 offset;
    FUNCTION_MARKER(0x80024E44, "SLUS_005.43");
    for (voice = 0, offset = 0; voice < 24; ++voice, offset += 28)
    {
        attribute.voice = 1u << voice;
        attribute.mask = 3;
        attribute.volume.left = (sint16)sound_saved_volume[voice].left;
        attribute.volume.right = (sint16)sound_saved_volume[voice].right;
        sound_channels[offset / 28].left = (uint32)((uint32)attribute.volume.left);
        sound_channels[offset / 28].right = (uint32)((uint32)attribute.volume.right);
        SpuSetVoiceAttr(&attribute);
    }
    return 0;
}

sint32 sound_transfer_vag(uint32 data, uint32 second_data)
{
    uint32 size;
    uint32 frequency;
    uint32 slot;
    SOUND_SAMPLE *entry;
    uint32 count;
    uint32 second_size;
    sint32 address;
    FUNCTION_MARKER(0x80024F08, "SLUS_005.43");
    if (!sound_control.enabled)
        return -1;
    size = data_swap_endian(r_u32(data + 12));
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
    frequency = data_swap_endian(r_u32(data + 16));
    entry = &sound_samples[slot];
    entry->address = (uint32)((uint32)address);
    entry->size = (uint32)(size);
    entry->pitch = (uint32)((uint32)((sint32)(frequency << 12) / 44100));
    SpuSetTransferStartAddr((uint32)address);
    count = size > 0x7EFF0 ? 0x7EFF0 : size;
    SpuWrite(psx_addr(data + 48, count), count);
    SpuIsTransferCompleted(1);
    if (second_data)
    {
        second_size = data_swap_endian(r_u32(second_data + 12));
        address = SpuMalloc((sint32)second_size);
        if (address == -1)
            return -2;
        if (data_swap_endian(r_u32(second_data + 16)) != frequency)
            return -4;
        entry->secondary_address = (uint32)((uint32)address);
        entry->secondary_size = (uint32)(second_size);
        SpuSetTransferStartAddr((uint32)address);
        count = second_size > 0x7EFF0 ? 0x7EFF0 : second_size;
        SpuWrite(psx_addr(second_data + 48, count), count);
        SpuIsTransferCompleted(1);
    }
    return (sint32)slot;
}

void sound_tick(void)
{
    uint32 voice;
    SOUND_CHANNEL *entry;
    uint32 countdown;
    uint32 flags;
    uint32 key_mask;
    SOUND_VOICE *metadata;
    uint32 linked_index;
    SOUND_VOICE *linked;
    uint32 target;
    uint32 value;
    sint32 status;
    sint32 second_voice;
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
        flags = entry->flags;
        direct_countdown = (flags & 1) && countdown;
        if ((flags & 1) && !countdown)
        {
            status = SpuGetKeyStatus(1u << voice);
            if (status == 0 || status == 3)
            {
                value = entry->owner;
                entry->flags = (uint32)(0);
                metadata = &sound_voices[value];
                flags = metadata->flags;
                if (!(flags & 2))
                    metadata->flags = 0;
                else if (flags & 4)
                {
                    linked_index = metadata->linked_voice;
                    linked = &sound_voices[linked_index];
                    value = (uint32)(sint8)linked->primary_channel;
                    target = value;
                    {
                        if (target == 0xFFFFFFFF)
                            sound_samples[126].secondary_size = (uint32)(sound_samples[126].secondary_size & 0xFFFFFFFB);
                        else
                            sound_channels[target].flags &= 0xFFFFFFFB;
                    }
                    second_voice = (sint8)linked->secondary_channel;
                    if (second_voice >= 0)
                    {
                        target = (uint32)second_voice;
                        {
                        if (target == 0xFFFFFFFF)
                            sound_samples[126].secondary_size = (uint32)(sound_samples[126].secondary_size & 0xFFFFFFFB);
                        else
                            sound_channels[target].flags &= 0xFFFFFFFB;
                    }
                    }
                }
            }
        }
        if (direct_countdown || entry->countdown)
        {
            if (!(entry->flags & 4))
                entry->countdown = (uint32)(entry->countdown - 1);
        }
    }
    if ((sint32)key_mask > 0)
        SpuSetKey(1, key_mask);
}

sint32 sound_start_voice(sint32 sample, uint32 volume, sint32 left, sint32 right, uint32 pitch, uint32 flags)
{
    uint32 voice;
    uint32 offset;
    uint32 sample_offset;
    uint32 base_pitch;
    uint32 product;
    uint32 scaled;
    SpuVoiceAttr attribute;
    FUNCTION_MARKER(0x8002543C, "SLUS_005.43");
    if ((uint32)sample >= 128)
        return 0;
    if (!sound_control.enabled)
        return 0;
    if (!sound_control.playing)
        return 0;
    voice = sound_find_voice();
    product = (volume & 255) * sound_control.master;
    scaled = product / 255;
    sample_offset = (uint32)sample * 20;
    offset = voice * 28;
    base_pitch = sound_samples[(uint32)sample].pitch;
    sound_voices[offset / 28].flags = (uint32)(1);
    product = pitch * base_pitch;
    sound_voices[offset / 28].mode_flags = (uint32)(flags);
    sound_voices[offset / 28].pan = (uint8)((uint32)left);
    sound_voices[offset / 28].depth = (uint8)((uint32)right);
    sound_voices[offset / 28].pitch = (uint32)(pitch);
    sound_voices[offset / 28].primary_channel = (uint8)(voice);
    sound_channels[offset / 28].flags = (uint32)(1);
    sound_channels[offset / 28].countdown = (uint32)(1);
    sound_voices[offset / 28].base_pitch = (uint32)(base_pitch);
    sound_voices[offset / 28].volume = (uint8)(scaled);
    if ((sint32)product < 0)
        product += 255;
    sound_channels[offset / 28].pitch = (uint32)((uint32)((sint32)(product << 8) >> 16));
    sound_channels[offset / 28].owner = (uint32)(voice);
    attribute.voice = 1u << (voice & 31);
    attribute.mask = 0x90;
    attribute.addr = sound_samples[(uint32)sample].address;
    attribute.pitch = (uint16)sound_channels[offset / 28].pitch;
    SpuSetVoiceAttr(&attribute);
    sound_voices[offset / 28].secondary_channel = (uint8)(255);
    return sound_update_voice(voice);
}

sint32 sound_update_voice_mode1(uint32 voice)
{
    SpuVoiceAttr attribute;
    uint32 offset;
    uint32 channel;
    uint32 channel_offset;
    uint32 volume;
    FUNCTION_MARKER(0x80025DB4, "SLUS_005.43");
    offset = voice * 28;
    channel = (uint32)(sint8)sound_voices[offset / 28].primary_channel;
    channel_offset = channel * 28;
    volume = sound_voices[offset / 28].volume;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) != voice)
        return (sint32)volume;
    volume <<= 6;
    attribute.voice = 1u << (channel & 31);
    attribute.mask = 3;
    attribute.volume.left = (sint16)volume;
    attribute.volume.right = (sint16)volume;
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].address = (uint32)(volume);
        else
            sound_channels[(uint32)channel].left = (uint32)(volume);
    }
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].size = (uint32)(volume);
        else
            sound_channels[(uint32)channel].right = (uint32)(volume);
    }
    SpuSetVoiceAttr(&attribute);
    return 0;
}

sint32 sound_update_voice_mode2(uint32 voice)
{
    SpuVoiceAttr attribute;
    uint32 offset;
    uint32 channel;
    uint32 channel_offset;
    uint32 pan;
    uint32 volume;
    uint32 left;
    uint32 right;
    uint32 flags;
    FUNCTION_MARKER(0x80025E68, "SLUS_005.43");
    offset = voice * 28;
    volume = sound_voices[offset / 28].volume;
    flags = sound_voices[offset / 28].mode_flags;
    pan = sound_voices[offset / 28].pan;
    volume <<= 6;
    if (flags & 2)
    {
        left = volume;
        right = 0u - volume;
    }
    else
    {
        left = (volume * sound_pan_front[pan]) >> 8;
        right = (volume * sound_pan_front[30 - pan]) >> 8;
    }
    channel = (uint32)(sint8)sound_voices[offset / 28].primary_channel;
    channel_offset = channel * 28;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) != voice)
        return 1;
    attribute.voice = 1u << (channel & 31);
    attribute.mask = 3;
    attribute.volume.left = (sint16)left;
    attribute.volume.right = (sint16)right;
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].address = (uint32)(left);
        else
            sound_channels[(uint32)channel].left = (uint32)(left);
    }
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].size = (uint32)(right);
        else
            sound_channels[(uint32)channel].right = (uint32)(right);
    }
    SpuSetVoiceAttr(&attribute);
    return 0;
}

sint32 sound_update_voice_mode3(uint32 voice)
{
    SpuVoiceAttr attribute;
    uint32 offset;
    uint32 pan;
    uint32 volume;
    uint32 left;
    uint32 right;
    uint32 second_left;
    uint32 second_right;
    uint32 channel;
    uint32 channel_offset;
    sint32 second;
    FUNCTION_MARKER(0x80025F9C, "SLUS_005.43");
    offset = voice * 28;
    volume = sound_voices[offset / 28].volume;
    pan = sound_voices[offset / 28].pan;
    volume <<= 6;
    second = (sint8)sound_voices[offset / 28].secondary_channel;
    second_left = 0;
    if (second != -1)
    {
        pan <<= 2;
        left = (sound_pan_quad[pan + 0] * volume) >> 8;
        right = (sound_pan_quad[pan + 1] * volume) >> 8;
        second_left = (sound_pan_quad[pan + 2] * volume) >> 8;
        second_right = (sound_pan_quad[pan + 3] * volume) >> 8;
    }
    else
    {
        left = (volume * sound_pan_front[pan]) >> 8;
        right = (volume * sound_pan_front[30 - pan]) >> 8;
        second_right = 0;
    }
    if (sound_voices[offset / 28].mode_flags & 2)
    {
        left = volume;
        right = 0u - volume;
        second_left = 0;
        second_right = 0;
    }
    channel = (uint32)(sint8)sound_voices[offset / 28].primary_channel;
    channel_offset = channel * 28;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) == voice)
    {
        attribute.voice = 1u << (channel & 31);
        attribute.mask = 3;
        attribute.volume.left = (sint16)left;
        attribute.volume.right = (sint16)right;
        {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].address = (uint32)(left);
        else
            sound_channels[(uint32)channel].left = (uint32)(left);
    }
        {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].size = (uint32)(right);
        else
            sound_channels[(uint32)channel].right = (uint32)(right);
    }
        SpuSetVoiceAttr(&attribute);
    }
    second = (sint8)sound_voices[offset / 28].secondary_channel;
    if (second == -1)
        return -8;
    channel = (uint32)second;
    channel_offset = channel * 28;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) != voice)
        return 1;
    attribute.voice = 1u << (channel & 31);
    attribute.mask = 3;
    attribute.volume.left = (sint16)second_left;
    attribute.volume.right = (sint16)second_right;
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].address = (uint32)(second_left);
        else
            sound_channels[(uint32)channel].left = (uint32)(second_left);
    }
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].size = (uint32)(second_right);
        else
            sound_channels[(uint32)channel].right = (uint32)(second_right);
    }
    SpuSetVoiceAttr(&attribute);
    return 0;
}

sint32 sound_update_voice_mode4(uint32 voice)
{
    SpuVoiceAttr attribute;
    uint32 offset;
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
    uint32 channel_offset;
    uint32 owner;
    FUNCTION_MARKER(0x80026228, "SLUS_005.43");
    offset = voice * 28;
    volume = sound_voices[offset / 28].volume;
    flags = sound_voices[offset / 28].mode_flags;
    pan = sound_voices[offset / 28].pan;
    depth = sound_voices[offset / 28].depth;
    volume <<= 6;
    front = volume;
    back = volume;
    if (flags & 4)
    {
        if (depth < 15)
            front = (volume * depth) / 15;
        else if (depth >= 16)
            back = (uint32)((sint32)(volume * (31u - depth)) / 15);
    }
    left = (uint32)((sint32)(front * sound_pan_front[pan]) >> 8);
    right = (uint32)((sint32)(front * sound_pan_front[30 - pan]) >> 8);
    back_left = (uint32)((sint32)(back * sound_pan_rear[pan]) >> 8);
    back_right = (uint32)((sint32)(back * sound_pan_rear[30 - pan]) >> 8);
    if ((flags & 6) == 2 && sound_control.output_mode != 1)
    {
        left = back_left;
        right = 0u - back_right;
    }
    channel = (uint32)(sint8)sound_voices[offset / 28].primary_channel;
    channel_offset = channel * 28;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) == voice)
    {
        attribute.voice = 1u << (channel & 31);
        attribute.mask = 3;
        attribute.volume.left = (sint16)left;
        attribute.volume.right = (sint16)right;
        {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].address = (uint32)(left);
        else
            sound_channels[(uint32)channel].left = (uint32)(left);
    }
        {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].size = (uint32)(right);
        else
            sound_channels[(uint32)channel].right = (uint32)(right);
    }
        SpuSetVoiceAttr(&attribute);
    }
    if (sound_control.output_mode != 4 || !(flags & 4))
        return (sint32)(flags & 4);
    channel = (uint32)(sint8)sound_voices[offset / 28].secondary_channel;
    if ((sint32)channel < 0)
        return 0;
    channel_offset = channel * 28;
    owner = ((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner);
    if (owner != voice)
        return (sint32)owner;
    right = 0u - back_right;
    attribute.voice = 1u << (channel & 31);
    attribute.mask = 3;
    attribute.volume.left = (sint16)back_left;
    attribute.volume.right = (sint16)right;
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].address = (uint32)(back_left);
        else
            sound_channels[(uint32)channel].left = (uint32)(back_left);
    }
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].size = (uint32)(right);
        else
            sound_channels[(uint32)channel].right = (uint32)(right);
    }
    SpuSetVoiceAttr(&attribute);
    return 0;
}

sint32 sound_start_voice_at(sint32 sample, uint32 volume, sint32 left, sint32 right, uint32 pitch, uint32 flags, uint32 voice)
{
    uint32 offset;
    uint32 sample_offset;
    uint32 base_pitch;
    uint32 product;
    uint32 scaled;
    SpuVoiceAttr attribute;
    FUNCTION_MARKER(0x800265B8, "SLUS_005.43");
    if ((uint32)sample >= 128)
        return 0;
    if (!sound_control.enabled)
        return 0;
    if (!sound_control.playing)
        return 0;
    product = (volume & 255) * sound_control.master;
    scaled = product / 255;
    sample_offset = (uint32)sample * 20;
    offset = voice * 28;
    base_pitch = sound_samples[(uint32)sample].pitch;
    sound_voices[offset / 28].flags = (uint32)(1);
    product = pitch * base_pitch;
    sound_voices[offset / 28].mode_flags = (uint32)(flags);
    sound_voices[offset / 28].pan = (uint8)((uint32)left);
    sound_voices[offset / 28].depth = (uint8)((uint32)right);
    sound_voices[offset / 28].pitch = (uint32)(pitch);
    sound_voices[offset / 28].primary_channel = (uint8)(voice);
    sound_channels[offset / 28].flags = (uint32)(1);
    sound_channels[offset / 28].countdown = (uint32)(1);
    sound_voices[offset / 28].base_pitch = (uint32)(base_pitch);
    sound_voices[offset / 28].volume = (uint8)(scaled);
    if ((sint32)product < 0)
        product += 255;
    sound_channels[offset / 28].pitch = (uint32)((uint32)((sint32)(product << 8) >> 16));
    sound_channels[offset / 28].owner = (uint32)(voice);
    attribute.voice = 1u << (voice & 31);
    attribute.mask = 0x90;
    attribute.addr = sound_samples[(uint32)sample].address;
    attribute.pitch = (uint16)sound_channels[offset / 28].pitch;
    SpuSetVoiceAttr(&attribute);
    sound_voices[offset / 28].secondary_channel = (uint8)(255);
    return sound_update_voice(voice);
}

void sound_init_level(uint32 variant, uint32 level)
{
    uint32 buffer;
    FUNCTION_MARKER(0x80026978, "SLUS_005.43");
    buffer = heap_alloc_back(0x7D000);
    if (!buffer)
        diagnostic_report(100, 0x80011DEC, (intptr)0x80011E14);
    sound_stop_all();
    sound_init(2);
    sound_load_samples(buffer);
    sound_resume();
    sound_set_master(255);
    sound_enable_sample(20);
    sound_set_level(level);
    disc_set_cd_volume((sint16)audio_settings.music);
    heap_free(buffer);
}

sint32 sound_offset_to_pan(sint32 offset)
{
    uint32 value;
    uint32 magnitude;
    FUNCTION_MARKER(0x80026A34, "SLUS_005.43");
    if (offset > 0)
    {
        value = (uint32)(offset >> 8) + 15;
        if (value >= 31)
            value = 30;
    }
    else
    {
        magnitude = (uint32)offset;
        if (offset < 0)
            magnitude = 0u - magnitude;
        value = 15u - (magnitude >> 8);
        if ((sint32)value < 0)
            value = 0;
    }
    return (sint8)value;
}

static sint32 sound_play_at_listener_body(uint32 position, const VECTOR *native_position, uint32 sample, uint32 unused, uint32 listener)
{
    VECTOR delta;
    sint32 magnitude;
    sint32 distance;
    sint32 divisor;
    sint32 pan;
    sint32 depth;
    sint32 volume;
    sint32 attenuation;
    sint32 level;
    sint32 result;
    uint32 value;
    uint32 squared;
    pan = 0;
    depth = 0;
    value = (native_position ? (uint32)native_position->vx : r_u32(position)) - r_u32(listener + 8);
    delta.vx = (sint32)value >> 2;
    value = (native_position ? (uint32)native_position->vy : r_u32(position + 4)) - r_u32(listener + 12);
    delta.vy = (sint32)value >> 2;
    value = (native_position ? (uint32)native_position->vz : r_u32(position + 8)) - r_u32(listener + 16);
    delta.vz = (sint32)value >> 2;
    ApplyMatrixLV((MATRIX *)psx_addr(r_u32(0x80040FDC) + 284, sizeof(MATRIX)), &delta, &delta);
    magnitude = delta.vx;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude >= 0x4000)
        return 0;
    magnitude = delta.vy;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude >= 0x4000)
        return 0;
    magnitude = delta.vz;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude >= 0x4000)
        return 0;
    distance = vector_length_approx(delta.vx, delta.vy, delta.vz);
    if (distance)
    {
        squared = (uint32)delta.vx * (uint32)delta.vx;
        squared += (uint32)delta.vy * (uint32)delta.vy;
        squared += (uint32)delta.vz * (uint32)delta.vz;
        divisor = (sint32)SquareRoot0((sint32)squared);
        if (!divisor)
            divisor = 1;
        pan = (sint32)((uint32)delta.vx << 12) / divisor;
        depth = (sint32)((uint32)delta.vz << 12) / divisor;
        pan = (sint8)sound_offset_to_pan(pan);
        depth = (sint8)sound_offset_to_pan(depth);
        value = 0x4000u - (uint32)distance;
        attenuation = (sint32)value >> 6;
        if ((sint32)value < 0)
            attenuation = 0;
        if (attenuation >= 256)
            attenuation = 255;
        level = (sint16)audio_settings.effects;
        result = level;
        volume = (sint32)((uint32)level * (uint32)attenuation) >> 9;
    }
    else
    {
        value = audio_settings.effects << 16;
        result = (sint32)value;
        volume = (sint32)value >> 17;
    }
    if (volume > 0)
        return sound_start_voice(sound_sample_handles[sample & 255], (uint32)volume & 255, (uint32)pan & 255, (uint32)depth & 255, 256, sound_control.default_flags);
    return result;
}

sint32 sound_play_at_listener(uint32 position, uint32 sample, uint32 unused, uint32 listener)
{
    FUNCTION_MARKER(0x80026AA0, "SLUS_005.43");
    return sound_play_at_listener_body(position, NULL, sample, unused, listener);
}

sint32 sound_play_at_listener_native(const VECTOR *position, uint32 sample, uint32 unused, uint32 listener)
{
    return sound_play_at_listener_body(0, position, sample, unused, listener);
}

sint32 sound_play_at_camera(uint32 position, uint32 sample, uint32 pitch)
{
    VECTOR delta;
    uint32 listener;
    sint32 magnitude;
    sint32 distance;
    sint32 divisor;
    sint32 pan;
    sint32 depth;
    sint32 volume;
    sint32 attenuation;
    sint32 level;
    sint32 result;
    uint32 value;
    uint32 squared;
    FUNCTION_MARKER(0x80026D28, "SLUS_005.43");
    listener = r_u32(0x80040C94);
    pan = 0;
    depth = 0;
    value = r_u32(position) - r_u32(listener + 8);
    delta.vx = (sint32)value >> 2;
    value = r_u32(position + 4) - r_u32(listener + 12);
    delta.vy = (sint32)value >> 2;
    value = r_u32(position + 8) - r_u32(listener + 16);
    delta.vz = (sint32)value >> 2;
    ApplyMatrixLV((MATRIX *)psx_addr(r_u32(0x80040FDC) + 284, sizeof(MATRIX)), &delta, &delta);
    magnitude = delta.vx;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude > 199999)
        return 1;
    magnitude = delta.vy;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude > 199999)
        return 1;
    magnitude = delta.vz;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude > 199999)
        return 1;
    distance = vector_length_approx(delta.vx, delta.vy, delta.vz);
    if (distance)
    {
        squared = (uint32)delta.vx * (uint32)delta.vx;
        squared += (uint32)delta.vy * (uint32)delta.vy;
        squared += (uint32)delta.vz * (uint32)delta.vz;
        divisor = (sint32)SquareRoot0((sint32)squared);
        if (!divisor)
            divisor = 1;
        pan = (sint32)((uint32)delta.vx << 12) / divisor;
        depth = (sint32)((uint32)delta.vz << 12) / divisor;
        pan = (sint8)sound_offset_to_pan(pan);
        depth = (sint8)sound_offset_to_pan(depth);
        value = 200000u - (uint32)distance;
        attenuation = (sint32)value >> 7;
        if ((sint32)value < 0)
            attenuation = 0;
        if (attenuation >= 256)
            attenuation = 255;
        level = (sint16)audio_settings.effects;
        result = level;
        volume = (sint32)((uint32)level * (uint32)attenuation) >> 8;
    }
    else
    {
        volume = (sint16)audio_settings.effects;
        result = 0;
    }
    if (volume > 0)
        return sound_start_voice(sound_sample_handles[sample & 255], (uint32)volume & 255, (uint32)pan & 255, (uint32)depth & 255, pitch, sound_control.default_flags);
    return result;
}

sint32 sound_play_distant_at_camera(uint32 position, uint32 sample, uint32 pitch)
{
    VECTOR delta;
    uint32 listener;
    sint32 magnitude;
    sint32 distance;
    sint32 divisor;
    sint32 pan;
    sint32 depth;
    sint32 volume;
    sint32 attenuation;
    sint32 level;
    sint32 result;
    uint32 value;
    uint32 squared;
    FUNCTION_MARKER(0x80026FC4, "SLUS_005.43");
    listener = r_u32(0x80040C94);
    pan = 0;
    depth = 0;
    value = r_u32(position) - r_u32(listener + 8);
    delta.vx = (sint32)value >> 2;
    value = r_u32(position + 4) - r_u32(listener + 12);
    delta.vy = (sint32)value >> 2;
    value = r_u32(position + 8) - r_u32(listener + 16);
    delta.vz = (sint32)value >> 2;
    ApplyMatrixLV((MATRIX *)psx_addr(r_u32(0x80040FDC) + 284, sizeof(MATRIX)), &delta, &delta);
    magnitude = delta.vx;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude > 399999)
        return 1;
    magnitude = delta.vy;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude > 399999)
        return 1;
    magnitude = delta.vz;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude > 399999)
        return 1;
    distance = vector_length_approx(delta.vx, delta.vy, delta.vz);
    if (distance)
    {
        squared = (uint32)delta.vx * (uint32)delta.vx;
        squared += (uint32)delta.vy * (uint32)delta.vy;
        squared += (uint32)delta.vz * (uint32)delta.vz;
        divisor = (sint32)SquareRoot0((sint32)squared);
        if (!divisor)
            divisor = 1;
        pan = (sint32)((uint32)delta.vx << 12) / divisor;
        depth = (sint32)((uint32)delta.vz << 12) / divisor;
        pan = (sint8)sound_offset_to_pan(pan);
        depth = (sint8)sound_offset_to_pan(depth);
        value = 400000u - (uint32)distance;
        attenuation = (sint32)value >> 7;
        if ((sint32)value < 0)
            attenuation = 0;
        if (attenuation >= 256)
            attenuation = 255;
        level = (sint16)audio_settings.effects;
        result = level;
        volume = (sint32)((uint32)level * (uint32)attenuation) >> 8;
    }
    else
    {
        volume = (sint16)audio_settings.effects;
        result = 0;
    }
    if (volume > 0)
        return sound_start_voice(sound_sample_handles[sample & 255], (uint32)volume & 255, (uint32)pan & 255, (uint32)depth & 255, pitch, sound_control.default_flags);
    return result;
}

sint32 sound_play_quiet_at_listener(uint32 position, uint32 sample, uint32 unused, uint32 listener)
{
    VECTOR delta;
    sint32 magnitude;
    sint32 distance;
    sint32 divisor;
    sint32 pan;
    sint32 depth;
    sint32 volume;
    sint32 attenuation;
    sint32 level;
    sint32 result;
    uint32 value;
    uint32 squared;
    FUNCTION_MARKER(0x80027268, "SLUS_005.43");
    pan = 0;
    depth = 0;
    value = r_u32(position) - r_u32(listener + 8);
    delta.vx = (sint32)value >> 2;
    value = r_u32(position + 4) - r_u32(listener + 12);
    delta.vy = (sint32)value >> 2;
    value = r_u32(position + 8) - r_u32(listener + 16);
    delta.vz = (sint32)value >> 2;
    ApplyMatrixLV((MATRIX *)psx_addr(r_u32(0x80040FDC) + 284, sizeof(MATRIX)), &delta, &delta);
    magnitude = delta.vx;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude >= 0x4000)
        return 0;
    magnitude = delta.vy;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude >= 0x4000)
        return 0;
    magnitude = delta.vz;
    if (magnitude < 0)
        magnitude = (sint32)(0u - (uint32)magnitude);
    if (magnitude >= 0x4000)
        return 0;
    distance = vector_length_approx(delta.vx, delta.vy, delta.vz);
    if (distance)
    {
        squared = (uint32)delta.vx * (uint32)delta.vx;
        squared += (uint32)delta.vy * (uint32)delta.vy;
        squared += (uint32)delta.vz * (uint32)delta.vz;
        divisor = (sint32)SquareRoot0((sint32)squared);
        if (!divisor)
            divisor = 1;
        pan = (sint32)((uint32)delta.vx << 12) / divisor;
        depth = (sint32)((uint32)delta.vz << 12) / divisor;
        pan = (sint8)sound_offset_to_pan(pan);
        depth = (sint8)sound_offset_to_pan(depth);
        value = 0x4000u - (uint32)distance;
        attenuation = (sint32)value >> 6;
        if ((sint32)value < 0)
            attenuation = 0;
        if (attenuation >= 256)
            attenuation = 255;
        level = (sint16)audio_settings.effects;
        result = level;
        volume = (sint32)((uint32)level * (uint32)attenuation) >> 10;
    }
    else
    {
        value = audio_settings.effects << 16;
        result = (sint32)value;
        volume = (sint32)value >> 18;
    }
    if (volume > 0)
        return sound_start_voice(sound_sample_handles[sample & 255], (uint32)volume & 255, (uint32)pan & 255, (uint32)depth & 255, 256, sound_control.default_flags);
    return result;
}

sint32 sound_play_sample_full(uint32 sample)
{
    uint32 flags;
    uint32 volume;
    sint32 sound;
    FUNCTION_MARKER(0x80027550, "SLUS_005.43");
    flags = sound_control.default_flags;
    volume = (uint8)audio_settings.effects;
    sound = sound_sample_handles[sample & 255];
    return sound_start_voice(sound, volume, 15, 15, 256, flags);
}

sint32 sound_stop_voice(uint32 voice)
{
    uint32 offset;
    uint32 channel_offset;
    uint32 mask;
    sint32 channel;
    FUNCTION_MARKER(0x8002589C, "SLUS_005.43");
    if (!sound_control.enabled || voice == 0xFFFFFFFF)
        return 0;
    if (voice >= 24)
        return (sint32)(voice << 3);
    offset = voice * 28;
    if (!(sound_voices[offset / 28].flags & 2))
        return 0;
    mask = 0;
    channel = (sint8)sound_voices[offset / 28].primary_channel;
    channel_offset = (uint32)channel * 28;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) == voice)
    {
        mask = (uint32)1 << ((uint32)channel & 31);
        {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[126].secondary_size = (uint32)(0);
        else
            sound_channels[(uint32)channel].flags = (uint32)(0);
    }
    }
    channel = (sint8)sound_voices[offset / 28].secondary_channel;
    if (channel >= 0)
    {
        channel_offset = (uint32)channel * 28;
        if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) == voice)
        {
            mask |= (uint32)1 << ((uint32)channel & 31);
            {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[126].secondary_size = (uint32)(0);
        else
            sound_channels[(uint32)channel].flags = (uint32)(0);
    }
        }
    }
    SpuSetKey(0, mask);
    sound_voices[offset / 28].flags = (uint32)(0);
    return (sint32)offset;
}

void sound_set_voice_pitch(uint32 voice, uint32 pitch)
{
    uint32 offset;
    uint32 channel_offset;
    uint32 base_pitch;
    uint32 product;
    sint32 channel;
    SpuVoiceAttr attr = {0};
    FUNCTION_MARKER(0x80025B6C, "SLUS_005.43");
    if (!sound_control.enabled || voice == 0xFFFFFFFF || voice >= 24)
        return;
    offset = voice * 28;
    if (!(sound_voices[offset / 28].flags & 2))
        return;
    channel = (sint8)sound_voices[offset / 28].primary_channel;
    sound_voices[offset / 28].pitch = (uint32)(pitch);
    channel_offset = (uint32)channel * 28;
    product = ((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner);
    base_pitch = sound_voices[offset / 28].base_pitch;
    if (product == voice)
    {
        product = pitch * base_pitch;
        attr.voice = (uint32)1 << ((uint32)channel & 31);
        attr.mask = 0x10;
        if ((sint32)product < 0)
            product += 255;
        attr.pitch = (uint16)((sint32)product >> 8);
        {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].secondary_address = (uint32)(attr.pitch);
        else
            sound_channels[(uint32)channel].pitch = (uint32)(attr.pitch);
    }
        SpuSetVoiceAttr(&attr);
    }
    channel = (sint8)sound_voices[offset / 28].secondary_channel;
    if (channel < 0)
        return;
    channel_offset = (uint32)channel * 28;
    if (((uint32)channel == 0xFFFFFFFF ? sound_samples[127].secondary_size : sound_channels[(uint32)channel].owner) != voice)
        return;
    product = pitch * base_pitch;
    attr.voice = (uint32)1 << ((uint32)channel & 31);
    attr.mask = 0x10;
    if ((sint32)product < 0)
        product += 255;
    attr.pitch = (uint16)((sint32)product >> 8);
    {
        if ((uint32)channel == 0xFFFFFFFF)
            sound_samples[127].secondary_address = (uint32)(attr.pitch);
        else
            sound_channels[(uint32)channel].pitch = (uint32)(attr.pitch);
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
    sound_hangar.voice[0] = (uint32)(voice);
    voice = sound_reserve_voice(sound_sample_handles[22], 0, 15, 15, 128, 0);
    sound_hangar.voice[1] = (uint32)(voice);
    voice = sound_reserve_voice(sound_sample_handles[9], 0, 15, 15, 128, 0);
    sound_hangar.voice[2] = (uint32)(voice);
    return voice;
}

sint32 sound_reserve_voice(sint32 sample, uint32 volume, sint32 left, sint32 right, uint32 pitch, uint32 flags)
{
    uint32 voice;
    uint32 offset;
    uint32 sample_offset;
    uint32 base_pitch;
    uint32 product;
    uint32 scaled;
    SpuVoiceAttr attr = {0};
    FUNCTION_MARKER(0x80025664, "SLUS_005.43");
    if ((uint32)sample >= 128)
        return -1;
    if (!sound_control.enabled || !sound_control.playing)
        return -1;
    voice = sound_find_voice();
    product = (volume & 255) * sound_control.master;
    scaled = (uint32)(((uint64)product * 0x80808081) >> 32) >> 7;
    sample_offset = (uint32)sample * 20;
    offset = voice * 28;
    base_pitch = sound_samples[(uint32)sample].pitch;
    sound_voices[offset / 28].flags = (uint32)(3);
    product = pitch * base_pitch;
    sound_voices[offset / 28].mode_flags = (uint32)(flags);
    sound_voices[offset / 28].pan = (uint8)(left);
    sound_voices[offset / 28].depth = (uint8)(right);
    sound_voices[offset / 28].pitch = (uint32)(pitch);
    sound_voices[offset / 28].primary_channel = (uint8)(voice);
    sound_channels[offset / 28].flags = (uint32)(1);
    sound_channels[offset / 28].countdown = (uint32)(1);
    sound_voices[offset / 28].base_pitch = (uint32)(base_pitch);
    sound_voices[offset / 28].volume = (uint8)(scaled);
    if ((sint32)product < 0)
        product += 255;
    product = (uint32)((sint32)(product << 8) >> 16);
    sound_channels[offset / 28].pitch = (uint32)(product);
    sound_channels[offset / 28].owner = (uint32)(voice);
    attr.voice = (uint32)1 << (voice & 31);
    attr.mask = 0x90;
    attr.addr = sound_samples[(uint32)sample].address;
    attr.pitch = sound_channels[offset / 28].pitch;
    SpuSetVoiceAttr(&attr);
    sound_voices[offset / 28].secondary_channel = (uint8)(255);
    sound_update_voice(voice);
    return (sint32)voice;
}

sint32 sound_set_mode(sint32 mode)
{
    FUNCTION_MARKER(0x80027624, "SLUS_005.43");
    if (mode == 2 || mode == 1)
    {
        sound_control.default_flags = (uint32)(0);
        return 1;
    }
    if (mode < 3)
        return 1;
    if (mode == 4)
        sound_control.default_flags = (uint32)(2);
    return 4;
}

sint32 sound_resume(void)
{
    FUNCTION_MARKER(0x80024C98, "SLUS_005.43");
    if (sound_control.enabled)
        sound_control.playing = (uint8)(1);
    return 1;
}

uint32 sound_set_master(uint32 volume)
{
    uint32 enabled;
    FUNCTION_MARKER(0x80024BF0, "SLUS_005.43");
    enabled = sound_control.enabled;
    if (enabled)
        sound_control.master = (uint8)(volume);
    return enabled;
}

sint32 sound_enable_sample(uint32 index)
{
    FUNCTION_MARKER(0x800267A0, "SLUS_005.43");
    sound_voices[index].reserved = (uint8)(1);
    return 1;
}

void sound_set_level(uint32 level)
{
    FUNCTION_MARKER(0x80027604, "SLUS_005.43");
    audio_settings.effects = (uint16)(level);
    audio_settings.effects_quarter_level = (uint32)((sint32)(level << 16) >> 18);
}

sint32 sound_stop_all(void)
{
    uint32 offset;
    FUNCTION_MARKER(0x80024CBC, "SLUS_005.43");
    if (!sound_control.enabled)
        return 0;
    SpuSetKey(0, 0xFFFFFF);
    for (offset = 0; offset < 24 * 28; offset += 28)
    {
        sound_channels[offset / 28].flags = (uint32)(0);
        sound_channels[offset / 28].countdown = (uint32)(0);
        sound_voices[offset / 28].flags = (uint32)(0);
        sound_voices[offset / 28].primary_channel = (uint8)(255);
        sound_voices[offset / 28].secondary_channel = (uint8)(255);
    }
    sound_control.playing = (uint8)(0);
    return 0;
}

sint32 sound_reset_voices(void)
{
    uint32 offset;
    sint32 i;
    FUNCTION_MARKER(0x800267D4, "SLUS_005.43");
    for (offset = 0; offset < 24 * 28; offset += 28)
    {
        sound_channels[offset / 28].flags = (uint32)(0);
        sound_channels[offset / 28].countdown = (uint32)(0);
        sound_voices[offset / 28].flags = (uint32)(0);
        sound_voices[offset / 28].primary_channel = (uint8)(255);
        sound_voices[offset / 28].secondary_channel = (uint8)(255);
    }
    SpuSetKey(0, 0xFFFFFF);
    sound_control.next_voice = (uint32)(0);
    for (i = 0; i < 4; ++i)
    {
        sound_tick();
        VSync(0);
    }
    return 0;
}

sint32 sound_load_samples(uint32 buffer)
{
    uint32 index;
    uint32 size;
    uint32 b1;
    uint32 b2;
    uint32 b3;
    sint32 sample;
    FUNCTION_MARKER(0x80026898, "SLUS_005.43");
    resource_load_into("VAG.WAD", buffer);
    for (index = 0; index < 30; ++index)
    {
        buffer += 12;
        size = r_u8(buffer++);
        b1 = r_u8(buffer++);
        b2 = r_u8(buffer++);
        b3 = r_u8(buffer++);
        size += (b1 << 8) + (b2 << 16) + (b3 << 24);
        sample = sound_transfer_vag(buffer, 0);
        sound_sample_handles[index] = (sint32)(sample);
        if (sample < 0)
        {
#ifndef NDEBUG
            printf("qsfx - failed to transfer vag to spu ram\n");
#endif
        }
        buffer += size;
    }
    return 0;
}

sint32 sound_set_voice_volume(uint32 voice, uint32 volume)
{
    uint32 enabled;
    uint32 product;
    uint32 scaled;
    FUNCTION_MARKER(0x80025AC8, "SLUS_005.43");
    enabled = sound_control.enabled;
    if (!enabled)
        return 0;
    if (voice == 0xFFFFFFFF)
        return 0;
    if (voice >= 24)
        return (sint32)(voice << 3);
    volume &= 255;
    if (!(sound_voices[voice].flags & 2))
        return (sint32)volume;
    product = volume * sound_control.master;
    scaled = (uint32)(((uint64)product * 0x80808081) >> 32) >> 7;
    sound_voices[voice].volume = (uint8)(scaled);
    return sound_update_voice(voice);
}

sint32 sound_update_voice(uint32 voice)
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

uint32 sound_find_voice(void)
{
    uint32 voice;
    FUNCTION_MARKER(0x80026528, "SLUS_005.43");
    for (;;)
    {
        voice = sound_control.next_voice + 1;
        sound_control.next_voice = (uint32)(voice);
        if ((sint32)voice >= 24)
            sound_control.next_voice = (uint32)(0);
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
    uint32 volume;
    uint32 flags;
    sint32 sound;
    FUNCTION_MARKER(0x800274F0, "SLUS_005.43");
    volume = audio_settings.effects;
    flags = sound_control.default_flags;
    sound = sound_sample_handles[sample & 255];
    return sound_start_voice(sound, (volume >> 2) & 255, 15, 15, 256, flags);
}

sint32 sound_play_sample_pitch(uint32 sample, uint32 pitch)
{
    uint32 volume;
    uint32 flags;
    sint32 sound;
    FUNCTION_MARKER(0x800275A8, "SLUS_005.43");
    volume = audio_settings.effects;
    flags = sound_control.default_flags;
    sound = sound_sample_handles[sample & 255];
    return sound_start_voice(sound, (volume >> 2) & 255, 15, 15, pitch, flags);
}
