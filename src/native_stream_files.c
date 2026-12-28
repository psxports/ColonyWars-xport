#include <stdio.h>
#include <string.h>

#include "game_functions.h"

#ifdef CW_EXTRACTED_XA
typedef struct GAME_STREAM_TRACK
{
    uint32 sector;
    uint32 frames;
    uint16 id;
    uint8 channel;
    uint8 package;
    uint8 music;
} GAME_STREAM_TRACK;

    #include "native_stream_tracks.inc"

static const GAME_STREAM_TRACK *active_track;
static uint32 last_file_ticks;

sint32 game_stream_package_base(const char *package_name, uint32 *sector)
{
    if (strcmp(package_name, "MISSIONS.PAK") == 0)
        *sector = 61589;
    else if (strcmp(package_name, "DATABASE.PAK") == 0)
        *sector = 6239;
    else
        return 0;
    return 1;
}

sint32 game_stream_files_reset(void)
{
    sint32 had_track = active_track != NULL;
    active_track = NULL;
    last_file_ticks = 0;
    return had_track ? CdControl(CdlStop, NULL, NULL) : 1;
}

sint32 game_stream_file_start(STREAM_REQUEST *request)
{
    const GAME_STREAM_TRACK *track = NULL;
    uint32 track_idx;
    uint32 sector = request->sector;
    uint32 channel = request->channel;
    char xa_path[64];
    for (track_idx = 0; track_idx < sizeof(game_stream_tracks) / sizeof(game_stream_tracks[0]); ++track_idx)
    {
        if (game_stream_tracks[track_idx].sector == sector && game_stream_tracks[track_idx].channel == channel)
        {
            track = &game_stream_tracks[track_idx];
            break;
        }
    }
    if (track == NULL)
        return 0;
    if (track->music)
        snprintf(xa_path, sizeof(xa_path), "MUSIC/CW_MISSIONS_%04u.XA", (uint32)track->id);
    else
    #ifdef AP_WEB
        snprintf(xa_path, sizeof(xa_path), "MUSIC/CW_VOICE_%s_%04u.XA", track->package ? "DATABASE" : "MISSIONS", (uint32)track->id);
    #else
        snprintf(xa_path, sizeof(xa_path), "DATA/1/%s/%04u.xa", track->package ? "DATABASE" : "MISSIONS", (uint32)track->id);
    #endif
    if (!xport_xa_play_file_at(xa_path, 0, (sint32)(sector + (sint32)request->elapsed / 2)))
    {
        game_stream_files_reset();
        return 0;
    }
    active_track = track;
    last_file_ticks = 0;
    return 1;
}

sint32 game_stream_file_ready(void)
{
    return active_track != NULL && xport_xa_file_position(NULL, NULL);
}

uint32 game_stream_file_remaining(void)
{
    uint32 frames;
    if (active_track == NULL || !xport_xa_file_position(NULL, &frames))
        return 0;
    last_file_ticks = (uint32)((uint64)frames * 300 / 44100);
    if (frames >= active_track->frames)
        return 0;
    return (uint32)(((uint64)(active_track->frames - frames) * 300 + 44099) / 44100);
}

void game_stream_file_advance(STREAM_REQUEST *request)
{
    uint32 frames, ticks, ticks_left;
    if (active_track == NULL || !xport_xa_file_position(NULL, &frames))
        return;
    ticks = (uint32)((uint64)frames * 300 / 44100);
    ticks_left = request->remaining - (ticks - last_file_ticks);
    last_file_ticks = ticks;
    if (frames >= active_track->frames)
        ticks_left = 0xFFFFFFFF;
    request->remaining = ticks_left;
}
#endif
