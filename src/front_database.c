#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_functions.h"

uint32 front_init_database_audio(void)
{
    uint32 effects_before_mute, intro_sector, intro_duration;
    CdlFILE intro_file;
    CdlLOC end_pos;
    FUNCTION_MARKER(0x800B4868, "FRONT.OVL");
    stream_init();
    effects_before_mute = (uint32)(sint16)audio_settings.effects;
    audio_settings.effects = (uint16)0;
    front_database_audio.timer = 0;
    front_database_audio.saved_effects = effects_before_mute;
    if (CdSearchFile(&intro_file, "\\INTRO.STX;1") != NULL)
    {
        intro_sector = disc_pos_to_sector(&intro_file.pos);
        CdIntToPos((sint32)(intro_sector + (intro_file.size >> 11)), &end_pos);
        intro_duration = intro_file.size >> 10;
        STREAM_CLIP intro = {intro_file.pos, 1, intro_duration};
        stream_request_music(intro);
    }
    else
    {
#ifndef NDEBUG
        printf("no xa file\n");
#endif
    }
    scr_database = stream_load_sector_idx("DATABASE.INF", "DATABASE.PAK");
    return scr_database.reservation;
}

void front_update_database_audio_timer(void)
{
    uint32 timer;
    FUNCTION_MARKER(0x800B496C, "FRONT.OVL");
    if ((frame_buttons.pressed & 0x100) != 0)
    {
        front_database_audio.paused = (front_database_audio.paused == 0 ? 1 : 0);
        stream_control.paused = front_database_audio.paused;
    }
    if (front_database_audio.paused != 0)
        return;
    if (stream_slots.active->state != 0)
        return;
    timer = front_database_audio.timer;
    front_database_audio.timer = timer + 1;
    if (timer == front_database_audio.deadline)
        front_database_audio.deadline = timer + 240;
}

void front_free_database_audio(void)
{
    FUNCTION_MARKER(0x800B4A08, "FRONT.OVL");
    stream_reset_all_queues();
    stream_free_idx(&scr_database);
    audio_settings.effects = (uint16)front_database_audio.saved_effects;
}

void front_select_database_mission(void)
{
    sint32 mission_number;
    char mission_filename[16];
    FUNCTION_MARKER(0x800B4A4C, "FRONT.OVL");
    mission_number = (sint16)front_flow.sel_action - 30;
    sprintf(mission_filename, "0_%d.CW", mission_number);
    memcpy(campaign_progress.filename, mission_filename, strlen(mission_filename) + 1u);
    campaign_progress.cur.chapter = (uint16)0;
    campaign_progress.cur.mission = (uint16)mission_number;
    front_briefing.from_database = 1;
    front_clear_menu_transition();
}

void front_init_database_mission_list(void)
{
    uint32 mission_idx, training_flags;
    FUNCTION_MARKER(0x800B4ABC, "FRONT.OVL");
    if (!cheat_enabled[1])
    {
        for (mission_idx = 0; mission_idx < 6; ++mission_idx)
        {
            front_menu.action_state[5 - mission_idx] = (uint8)1;
        }
        for (mission_idx = 0; mission_idx < 6; ++mission_idx)
        {
            training_flags = campaign_progress.mission_flags[0][mission_idx + 1];
            front_menu.action_state[mission_idx] = (uint8)0;
            if (training_flags == 0)
                break;
        }
    }
    for (mission_idx = 0; mission_idx < 6; ++mission_idx)
    {
        if (campaign_progress.mission_flags[0][mission_idx + 1] == 0)
        {
            front_flow.sel_action = (uint16)(mission_idx + 31);
            break;
        }
    }
    front_reset_menu_logo();
}

void front_draw_database_mission_list(void)
{
    uint32 mission_idx, voice_id;
    FUNCTION_MARKER(0x800B4B84, "FRONT.OVL");
    mission_idx = ((sint16)front_flow.sel_action) - 31u;
    if (mission_idx != front_briefing.prev_mission_idx)
    {
        front_briefing.prev_mission_idx = mission_idx;
        voice_id = briefing_mission(0, mission_idx + 1)->voice;
        stream_request_voice(database_clip(voice_id), &audio_settings.voice, 1, 0, NULL);
    }
    front_font.bank = 253;
    // all six training captions start empty and have no FRONT writer
    front_draw_colored_text("", 46, 64, 0x808080);
    front_reset_text_emphasis();
    front_font.bank = 83;
}

void front_database_mission_idle(void)
{
    FUNCTION_MARKER(0x800B4C90, "FRONT.OVL");
}
