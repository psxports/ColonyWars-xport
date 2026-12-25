#include "game_functions.h"
#include <stddef.h>
#include <string.h>

typedef char settings_layout_check[
    sizeof(PLAYER_DEFAULTS) == 20 && offsetof(SETTINGS_RECORD, player) == 12 &&
    sizeof(DISPLAY_OPTIONS) == 6 && offsetof(SETTINGS_RECORD, display) == 32 &&
    sizeof(MISSION_OPTIONS) == 8 && offsetof(SETTINGS_RECORD, mission) == 88 &&
    sizeof(SETTINGS_RECORD) == 540 && offsetof(SETTINGS_RECORD, code) == 519 &&
    offsetof(SETTINGS_RECORD, music) == 38 && offsetof(SETTINGS_RECORD, losses) == 48 &&
    offsetof(SETTINGS_RECORD, profiles) == 96 && offsetof(SETTINGS_RECORD, standard) == 336 &&
    offsetof(SETTINGS_RECORD, mission_flags) == 360 && offsetof(SETTINGS_RECORD, chapter_flags) == 493 &&
    offsetof(SETTINGS_RECORD, unlock_flags) == 512 ? 1 : -1];

TRAINING_STATE training;

void training_reset(void)
{
    memset(&training, 0, sizeof(training));
    training.previous_target_count = 0xFFFFFFFFu;
}

DISPLAY_OPTIONS display_options;
MISSION_OPTIONS mission_options;
FRONT_SETTINGS front_settings;
SETTINGS_RECORD campaign_snapshot;
uint32 missions_since_snapshot;

CAMPAIGN_PROGRESS campaign_progress;

sint32 campaign_clear_mission_flags(void)
{
    uint32 entry;
    sint32 index;
    FUNCTION_MARKER(0x800101D0, "SLUS_005.43");
    for (entry = 0; entry < 19; ++entry)
        for (index = 6; index >= 0; --index)
            campaign_progress.mission_flags[entry][(uint32)index] = (uint8)(0);
    return 0;
}

void campaign_reset(void)
{
    uint32 index;
    sint32 byte;
    FUNCTION_MARKER(0x8008B154, "FRONT.OVL");
    campaign_progress.checkpoint.chapter = (uint16)(1);
    campaign_progress.next.chapter = (uint16)(1);
    campaign_progress.current.chapter = (uint16)(1);
    campaign_progress.last.chapter = (uint16)(1);
    campaign_progress.checkpoint.mission = (uint16)(1);
    campaign_progress.next.mission = (uint16)(1);
    campaign_progress.current.mission = (uint16)(1);
    campaign_progress.last.mission = (uint16)(1);
    for (index = 0; index < 4; ++index)
    {
        mission_stats.losses[index] = 0;
        campaign_stats.losses[index] = 0;
    }
    for (index = 0; index < 4; ++index)
    {
        mission_stats.credited_losses[index] = 0;
        campaign_stats.credited_losses[index] = 0;
    }
    mission_stats.ticks = (uint32)(0);
    campaign_stats.ticks = (uint32)(0);
    campaign_stats.failure_streak = (uint16)(0);
    campaign_stats.ejections = (uint32)(0);
    for (index = 0; index < 19; ++index)
    {
        campaign_progress.chapter_flags[index] = (uint8)(0);
        for (byte = 6; byte >= 0; --byte)
            campaign_progress.mission_flags[index][byte] = (uint8)(0);
    }
    for (byte = 6; byte >= 0; --byte)
        campaign_progress.unlock_flags[byte] = (uint8)(0);
    w_u32(0x800F3158, 0);
    w_u32(0x800F3150, 0);
    front_snapshot_settings();
}

uint32 campaign_apply_code(void)
{
    static const uint8 first_shifts[11] = {0, 2, 4, 10, 12, 14, 16, 22, 24, 26, 28};
    static const uint8 second_shifts[8] = {4, 6, 8, 14, 16, 18, 24, 26};
    static const uint8 third_shifts[5] = {4, 6, 16, 18, 24};
    uint32 index, byte, value;
    FUNCTION_MARKER(0x800AB94C, "FRONT.OVL");
    if (!front_validate_settings_bits(front_settings.packed))
        return 0;
    for (index = 0; index < 19; ++index)
        for (byte = 0; byte < 7; ++byte)
            campaign_progress.mission_flags[index][byte] = (uint8)(0);
    for (index = 0; index < 4; ++index)
        mission_stats.losses[index] = 0;
    for (index = 0; index < 4; ++index)
        mission_stats.credited_losses[index] = 0;
    mission_stats.ticks = (uint32)(0);
    for (index = 0; index < 4; ++index)
        campaign_stats.losses[index] = 0;
    for (index = 0; index < 4; ++index)
        campaign_stats.credited_losses[index] = 0;
    campaign_stats.ticks = (uint32)(0);
    campaign_stats.ejections = (uint32)(0);
    value = (uint8)(front_settings.packed[2] >> 8);
    campaign_progress.checkpoint.chapter = (uint16)(value);
    campaign_progress.next.chapter = (uint16)(value);
    campaign_progress.current.chapter = (uint16)(value);
    campaign_progress.checkpoint.mission = (uint16)(1);
    campaign_progress.next.mission = (uint16)(1);
    campaign_progress.current.mission = (uint16)(1);
    for (index = 0; index < 11; ++index)
        campaign_progress.chapter_flags[index] = (uint8)((front_settings.packed[0] >> first_shifts[index]) & 3);
    for (index = 0; index < 8; ++index)
        campaign_progress.chapter_flags[index + 11] = (uint8)((front_settings.packed[1] >> second_shifts[index]) & 3);
    campaign_progress.unlock_flags[1] = (uint8)((campaign_progress.chapter_flags[3] & 1) || (campaign_progress.chapter_flags[4] & 1));
    campaign_progress.unlock_flags[2] = (uint8)((campaign_progress.chapter_flags[10] & 1) || (campaign_progress.chapter_flags[12] & 1));
    campaign_progress.unlock_flags[3] = (uint8)((campaign_progress.chapter_flags[11] & 2) || (campaign_progress.chapter_flags[12] & 2));
    campaign_progress.unlock_flags[4] = (uint8)((campaign_progress.chapter_flags[14] & 1) || (campaign_progress.chapter_flags[16] & 1) || (campaign_progress.chapter_flags[17] & 1));
    campaign_progress.unlock_flags[5] = (uint8)((campaign_progress.chapter_flags[18] & 1) != 0);
    campaign_progress.unlock_flags[6] = (uint8)((campaign_progress.chapter_flags[18] & 2) != 0);
    campaign_progress.mission_flags[0][1] = (uint8)((front_settings.packed[1] >> 28) & 3);
    for (index = 0; index < 5; ++index)
        campaign_progress.mission_flags[0][index + 2] = (uint8)((front_settings.packed[2] >> third_shifts[index]) & 3);
    front_snapshot_settings();
    if ((sint16)campaign_progress.checkpoint.chapter >= 91)
    {
        campaign_progress.filename[0] = 0;
        w_u32(0x800F3150, 1);
    }
    else
        w_u32(0x800F3150, 0);
    if (((sint16)campaign_progress.current.chapter == 0 && (sint16)campaign_progress.current.mission == 0) || (sint16)campaign_progress.current.chapter == 90)
    {
        campaign_progress.next.chapter = (uint16)(0);
        campaign_progress.current.chapter = (uint16)(0);
        campaign_progress.checkpoint.chapter = (uint16)(1);
        campaign_progress.checkpoint.mission = (uint16)(1);
        campaign_progress.next.mission = (uint16)(1);
        campaign_progress.current.mission = (uint16)(1);
    }
    return 1;
}

static void capture_menu_options(SETTINGS_RECORD *settings)
{
    settings->display = display_options;
    settings->music = audio_settings.music;
    settings->effects = audio_settings.effects;
    settings->voice = audio_settings.voice;
    settings->output = audio_settings.output;
    memcpy(settings->profiles, controllers.profiles, sizeof(settings->profiles));
    settings->standard = video_standard;
    settings->pal_x = video_saved_origin[VIDEO_PAL].x;
    settings->pal_y = video_saved_origin[VIDEO_PAL].y;
    settings->ntsc_x = video_saved_origin[VIDEO_NTSC].x;
    settings->ntsc_y = video_saved_origin[VIDEO_NTSC].y;
    settings->language = language_index;
}

void campaign_capture_settings(SETTINGS_RECORD *settings)
{
    settings->current = campaign_progress.current;
    settings->next = campaign_progress.next;
    settings->checkpoint = campaign_progress.checkpoint;
    settings->player = player_defaults;
    capture_menu_options(settings);
    settings->failure_streak = campaign_stats.failure_streak;
    memcpy(settings->losses, campaign_stats.losses, sizeof(settings->losses));
    memcpy(settings->credited_losses, campaign_stats.credited_losses, sizeof(settings->credited_losses));
    settings->ejections = campaign_stats.ejections;
    settings->ticks = campaign_stats.ticks;
    settings->mission = mission_options;
    memcpy(settings->mission_flags, campaign_progress.mission_flags, sizeof(settings->mission_flags));
    memcpy(settings->chapter_flags, campaign_progress.chapter_flags, sizeof(settings->chapter_flags));
    memcpy(settings->unlock_flags, campaign_progress.unlock_flags, sizeof(settings->unlock_flags));
}

uint32 front_snapshot_basic_settings(void)
{
    FUNCTION_MARKER(0x8009E0E8, "FRONT.OVL");
    capture_menu_options(&campaign_snapshot);
    return campaign_snapshot.language;
}

void front_snapshot_settings(void)
{
    FUNCTION_MARKER(0x8009E27C, "FRONT.OVL");
    campaign_capture_settings(&campaign_snapshot);
    front_encode_settings_code(&campaign_snapshot);
    strcpy(campaign_snapshot.code, front_settings.code);
    missions_since_snapshot = 0;
}

void front_restore_settings(const SETTINGS_RECORD *settings)
{
    uint32 current_mode, requested_mode;
    sint32 pal_x, pal_y, ntsc_x, ntsc_y;
    FUNCTION_MARKER(0x8009E50C, "FRONT.OVL");
    campaign_progress.current = settings->current;
    campaign_progress.next = settings->next;
    campaign_progress.checkpoint = settings->checkpoint;
    player_defaults = settings->player;
    display_options = settings->display;
    audio_settings.music = settings->music;
    audio_settings.effects = settings->effects;
    audio_settings.voice = settings->voice;
    audio_settings.output = settings->output;
    campaign_stats.failure_streak = settings->failure_streak;
    memcpy(campaign_stats.losses, settings->losses, sizeof(settings->losses));
    memcpy(campaign_stats.credited_losses, settings->credited_losses, sizeof(settings->credited_losses));
    campaign_stats.ejections = settings->ejections;
    campaign_stats.ticks = settings->ticks;
    mission_options = settings->mission;
    memcpy(controllers.profiles, settings->profiles, sizeof(controllers.profiles));
    pal_x = settings->pal_x;
    current_mode = video_standard;
    video_saved_origin[VIDEO_PAL].x = pal_x;
    pal_y = settings->pal_y;
    video_saved_origin[VIDEO_PAL].y = pal_y;
    ntsc_x = settings->ntsc_x;
    video_saved_origin[VIDEO_NTSC].x = ntsc_x;
    ntsc_y = settings->ntsc_y;
    video_saved_origin[VIDEO_NTSC].y = ntsc_y;
    requested_mode = settings->standard;
    if (current_mode != requested_mode) {
        if (requested_mode != 0u)
            front_select_pal_display();
        else
            front_select_ntsc_display();
    } else {
        if (current_mode != 0u) {
            video_origin.x = (sint32)(pal_x);
            video_origin.y = (sint32)(pal_y);
        } else {
            video_origin.x = (sint32)(ntsc_x);
            video_origin.y = (sint32)(ntsc_y);
        }
        front_apply_display_origin();
    }
    language_index = settings->language;
    memcpy(campaign_progress.chapter_flags, settings->chapter_flags, sizeof(settings->chapter_flags));
    memcpy(campaign_progress.mission_flags, settings->mission_flags, sizeof(settings->mission_flags));
    memcpy(campaign_progress.unlock_flags, settings->unlock_flags, sizeof(settings->unlock_flags));
    if ((sint16)campaign_progress.current.chapter >= 91) {
        campaign_progress.filename[0] = 0;
        w_u32(0x800F3150u, 1u);
    } else {
        w_u32(0x800F3150u, 0u);
    }
    if (((uint32)campaign_progress.current.chapter | ((uint32)campaign_progress.current.mission << 16)) == 0u || (sint16)campaign_progress.current.chapter == 90) {
        campaign_progress.next.chapter = (uint16)(0u);
        campaign_progress.current.chapter = (uint16)(0u);
        campaign_progress.checkpoint.chapter = (uint16)(1u);
        campaign_progress.checkpoint.mission = (uint16)(1u);
        campaign_progress.next.mission = (uint16)(1u);
        campaign_progress.current.mission = (uint16)(1u);
    }
}

void front_pack_settings_bits(const SETTINGS_RECORD *settings)
{
    static const uint8 first_shifts[11] = {0, 2, 4, 10, 12, 14, 16, 22, 24, 26, 28};
    static const uint8 second_shifts[8] = {4, 6, 8, 14, 16, 18, 24, 26};
    static const uint8 third_shifts[5] = {4, 6, 16, 18, 24};
    uint32 index, shift, value, packed;
    uint32 *words = front_settings.packed;
    FUNCTION_MARKER(0x800AAEF8, "FRONT.OVL");
    words[0] = 0x000C03C0;
    words[1] = 0x00B01406;
    words[2] = 0x00E00007 | ((uint32)(uint8)settings->checkpoint.chapter << 8);
    for (index = 0; index < 11; ++index)
    {
        value = settings->chapter_flags[index] & 3;
        shift = first_shifts[index];
        packed = words[0];
        words[0] = (packed & ~(3u << shift)) | (value << shift);
    }
    for (index = 0; index < 8; ++index)
    {
        value = settings->chapter_flags[11 + index] & 3;
        shift = second_shifts[index];
        packed = words[1];
        words[1] = (packed & ~(3u << shift)) | (value << shift);
    }
    value = (settings->mission_flags[0][1] & 3) << 28;
    packed = words[1];
    words[1] = (packed & 0xCFFFFFFF) | value;
    for (index = 0; index < 5; ++index)
    {
        value = settings->mission_flags[0][2 + index] & 3;
        shift = third_shifts[index];
        packed = words[2];
        words[2] = (packed & ~(3u << shift)) | (value << shift);
    }
}

void front_encode_settings_code(const SETTINGS_RECORD *settings)
{
    const uint8 *input = (const uint8 *)front_settings.packed;
    char *output = front_settings.code;
    uint32 remaining = 96;
    uint8 value, packed = 0, bits_read = 0, packed_bits = 0;
    FUNCTION_MARKER(0x800AB578, "FRONT.OVL");
    front_pack_settings_bits(settings);
    front_xor_bytes((uint8 *)front_settings.packed, sizeof(front_settings.packed), 1);
    value = *input++;
    while (remaining--)
    {
        packed = (uint8)(packed << 1) | (value >> 7);
        value = (uint8)(value << 1);
        ++bits_read;
        ++packed_bits;
        if (bits_read == 8)
        {
            if (remaining)
                value = *input++;
            bits_read = 0;
        }
        if (packed_bits == 6)
        {
            *output++ = (char)front_settings_code_character(packed);
            packed_bits = 0;
            packed = 0;
        }
    }
    if (packed_bits)
        *output++ = (char)packed;
    *output = 0;
}

void front_xor_bytes(uint8 *bytes, uint32 length, uint32 command)
{
    sint32 count = (sint16)length;
    uint8 index = 0, previous = 0x55, value;
    FUNCTION_MARKER(0x800AC1EC, "FRONT.OVL");
    if ((uint8)command == 1)
    {
        while (index < count)
        {
            previous ^= *bytes;
            *bytes++ = previous;
            ++index;
        }
    }
    else if ((uint8)command == 2)
    {
        while (index < count)
        {
            value = *bytes;
            *bytes ^= previous;
            previous = value;
            ++bytes;
            ++index;
        }
    }
    else
        diagnostic_report(1, 0x80086C70, 0);
}

uint32 front_decode_settings_code(const char *code)
{
    uint8 *output = (uint8 *)front_settings.packed;
    uint32 remaining = 96;
    uint8 value, packed = 0, bits_read = 0, packed_bits = 0;
    FUNCTION_MARKER(0x800AB75C, "FRONT.OVL");
    if (strlen(code) != 16)
        return 0;
    value = front_settings_code_value((uint8)*code++);
    while (remaining--)
    {
        packed = (uint8)(packed << 1) | ((value & 0x20) >> 5);
        value = (uint8)(value << 1);
        ++bits_read;
        ++packed_bits;
        if (bits_read == 6)
        {
            value = front_settings_code_value((uint8)*code++);
            bits_read = 0;
        }
        if (packed_bits == 8)
        {
            *output++ = packed;
            packed_bits = 0;
            packed = 0;
        }
    }
    front_xor_bytes((uint8 *)front_settings.packed, sizeof(front_settings.packed), 2);
    return front_validate_settings_bits(front_settings.packed);
}

uint32 front_validate_settings_bits(const uint32 *bits)
{
    FUNCTION_MARKER(0x800AC0C8, "FRONT.OVL");
    if ((bits[0] & 0x3C0) != 0x3C0)
        return 0;
    if ((bits[0] & 0x003C0000) != 0x000C0000)
        return 0;
    if ((bits[1] & 0xF) != 6)
        return 0;
    if ((bits[1] & 0x3C00) != 0x1400)
        return 0;
    if ((bits[1] & 0x00F00000) != 0x00B00000)
        return 0;
    if ((bits[2] & 0xF) != 7)
        return 0;
    if ((bits[2] & 0x00F00000) != 0x00E00000)
        return 0;
    return 1;
}

void front_reset_code_text(void)
{
    FUNCTION_MARKER(0x800AAEB8, "FRONT.OVL");
    strcpy(front_settings.code, campaign_snapshot.code);
}
