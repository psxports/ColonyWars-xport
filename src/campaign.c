#include <stddef.h>
#include <string.h>

#include "game_functions.h"

static void front_encode_settings_code(const SETTINGS_RECORD *settings);
static void front_xor_bytes(uint8 *bytes, uint32 len, uint32 command);
static uint32 front_validate_settings_bits(const uint32 *bits);

typedef char settings_layout_check[sizeof(PLAYER_DEFAULTS) == 20 && offsetof(SETTINGS_RECORD, player) == 12 && sizeof(DISPLAY_OPTIONS) == 6 && offsetof(SETTINGS_RECORD, disp) == 32 && sizeof(MISSION_OPTIONS) == 8 && offsetof(SETTINGS_RECORD, mission) == 88 && sizeof(SETTINGS_RECORD) == 540 && offsetof(SETTINGS_RECORD, code) == 519 && offsetof(SETTINGS_RECORD, music) == 38 && offsetof(SETTINGS_RECORD, losses) == 48 && offsetof(SETTINGS_RECORD, profiles) == 96 && offsetof(SETTINGS_RECORD, standard) == 336 && offsetof(SETTINGS_RECORD, mission_flags) == 360 && offsetof(SETTINGS_RECORD, chapter_flags) == 493 && offsetof(SETTINGS_RECORD, unlock_flags) == 512 ? 1 : -1];

TRAINING_STATE training;

void training_reset(void)
{
    memset(&training, 0, sizeof(training));
    training.prev_target_count = 0xFFFFFFFF;
}

DISPLAY_OPTIONS disp_options;
MISSION_OPTIONS mission_options;
FRONT_SETTINGS front_settings;
SETTINGS_RECORD campaign_snapshot;
uint32 missions_since_snapshot;

CAMPAIGN_PROGRESS campaign_progress;

sint32 campaign_clear_mission_flags(void)
{
    uint32 chapter_idx;
    sint32 mission_idx;
    FUNCTION_MARKER(0x800101D0, "SLUS_005.43");
    for (chapter_idx = 0; chapter_idx < 19; ++chapter_idx)
    {
        for (mission_idx = 6; mission_idx >= 0; --mission_idx)
        {
            campaign_progress.mission_flags[chapter_idx][(uint32)mission_idx] = (uint8)0;
        }
    }
    return 0;
}

void campaign_reset(void)
{
    uint32 idx;
    sint32 mission_idx;
    FUNCTION_MARKER(0x8008B154, "FRONT.OVL");
    campaign_progress.checkpoint.chapter = (uint16)1;
    campaign_progress.next.chapter = (uint16)1;
    campaign_progress.cur.chapter = (uint16)1;
    campaign_progress.last.chapter = (uint16)1;
    campaign_progress.checkpoint.mission = (uint16)1;
    campaign_progress.next.mission = (uint16)1;
    campaign_progress.cur.mission = (uint16)1;
    campaign_progress.last.mission = (uint16)1;
    for (idx = 0; idx < 4; ++idx)
    {
        mission_stats.losses[idx] = 0;
        campaign_stats.losses[idx] = 0;
    }
    for (idx = 0; idx < 4; ++idx)
    {
        mission_stats.credited_losses[idx] = 0;
        campaign_stats.credited_losses[idx] = 0;
    }
    mission_stats.ticks = 0;
    campaign_stats.ticks = 0;
    campaign_stats.failure_streak = (uint16)0;
    campaign_stats.ejections = 0;
    for (idx = 0; idx < 19; ++idx)
    {
        campaign_progress.chapter_flags[idx] = (uint8)0;
        for (mission_idx = 6; mission_idx >= 0; --mission_idx)
        {
            campaign_progress.mission_flags[idx][mission_idx] = (uint8)0;
        }
    }
    for (sint32 ending_idx = 6; ending_idx >= 0; --ending_idx)
    {
        campaign_progress.unlock_flags[ending_idx] = (uint8)0;
    }
    front_flow.entry_scr = 0;
    front_flow.campaign_ended = 0;
    front_snapshot_settings();
}

uint32 campaign_apply_code(void)
{
    static const uint8 early_chapter_shifts[11] = {0, 2, 4, 10, 12, 14, 16, 22, 24, 26, 28};
    static const uint8 late_chapter_shifts[8] = {4, 6, 8, 14, 16, 18, 24, 26};
    static const uint8 training_shifts[5] = {4, 6, 16, 18, 24};
    uint32 idx, mission_idx, chapter;
    FUNCTION_MARKER(0x800AB94C, "FRONT.OVL");
    if (!front_validate_settings_bits(front_settings.packed))
        return 0;
    for (idx = 0; idx < 19; ++idx)
    {
        for (mission_idx = 0; mission_idx < 7; ++mission_idx)
        {
            campaign_progress.mission_flags[idx][mission_idx] = (uint8)0;
        }
    }
    for (idx = 0; idx < 4; ++idx)
    {
        mission_stats.losses[idx] = 0;
    }
    for (idx = 0; idx < 4; ++idx)
    {
        mission_stats.credited_losses[idx] = 0;
    }
    mission_stats.ticks = 0;
    for (idx = 0; idx < 4; ++idx)
    {
        campaign_stats.losses[idx] = 0;
    }
    for (idx = 0; idx < 4; ++idx)
    {
        campaign_stats.credited_losses[idx] = 0;
    }
    campaign_stats.ticks = 0;
    campaign_stats.ejections = 0;
    chapter = (uint8)(front_settings.packed[2] >> 8);
    campaign_progress.checkpoint.chapter = (uint16)chapter;
    campaign_progress.next.chapter = (uint16)chapter;
    campaign_progress.cur.chapter = (uint16)chapter;
    campaign_progress.checkpoint.mission = (uint16)1;
    campaign_progress.next.mission = (uint16)1;
    campaign_progress.cur.mission = (uint16)1;
    for (idx = 0; idx < 11; ++idx)
    {
        campaign_progress.chapter_flags[idx] = (uint8)(front_settings.packed[0] >> early_chapter_shifts[idx] & 3);
    }
    for (idx = 0; idx < 8; ++idx)
    {
        campaign_progress.chapter_flags[idx + 11] = (uint8)(front_settings.packed[1] >> late_chapter_shifts[idx] & 3);
    }
    campaign_progress.unlock_flags[1] = (uint8)(campaign_progress.chapter_flags[3] & 1 || campaign_progress.chapter_flags[4] & 1);
    campaign_progress.unlock_flags[2] = (uint8)(campaign_progress.chapter_flags[10] & 1 || campaign_progress.chapter_flags[12] & 1);
    campaign_progress.unlock_flags[3] = (uint8)(campaign_progress.chapter_flags[11] & 2 || campaign_progress.chapter_flags[12] & 2);
    campaign_progress.unlock_flags[4] = (uint8)(campaign_progress.chapter_flags[14] & 1 || campaign_progress.chapter_flags[16] & 1 || campaign_progress.chapter_flags[17] & 1);
    campaign_progress.unlock_flags[5] = (uint8)((campaign_progress.chapter_flags[18] & 1) != 0);
    campaign_progress.unlock_flags[6] = (uint8)((campaign_progress.chapter_flags[18] & 2) != 0);
    campaign_progress.mission_flags[0][1] = (uint8)(front_settings.packed[1] >> 28 & 3);
    for (idx = 0; idx < 5; ++idx)
    {
        campaign_progress.mission_flags[0][idx + 2] = (uint8)(front_settings.packed[2] >> training_shifts[idx] & 3);
    }
    front_snapshot_settings();
    if ((sint16)campaign_progress.checkpoint.chapter >= 91)
    {
        campaign_progress.filename[0] = 0;
        front_flow.campaign_ended = 1;
    }
    else
        front_flow.campaign_ended = 0;
    if ((sint16)campaign_progress.cur.chapter == 0 && (sint16)campaign_progress.cur.mission == 0 || (sint16)campaign_progress.cur.chapter == 90)
    {
        campaign_progress.next.chapter = (uint16)0;
        campaign_progress.cur.chapter = (uint16)0;
        campaign_progress.checkpoint.chapter = (uint16)1;
        campaign_progress.checkpoint.mission = (uint16)1;
        campaign_progress.next.mission = (uint16)1;
        campaign_progress.cur.mission = (uint16)1;
    }
    return 1;
}

static void capture_menu_options(SETTINGS_RECORD *settings)
{
    settings->disp = disp_options;
    settings->music = audio_settings.music;
    settings->effects = audio_settings.effects;
    settings->voice = audio_settings.voice;
    settings->output = audio_settings.output;
    memcpy(settings->profiles, pads.profiles, sizeof(settings->profiles));
    settings->standard = video_standard;
    settings->pal_x = video_saved_origin[VIDEO_PAL].x;
    settings->pal_y = video_saved_origin[VIDEO_PAL].y;
    settings->ntsc_x = video_saved_origin[VIDEO_NTSC].x;
    settings->ntsc_y = video_saved_origin[VIDEO_NTSC].y;
    settings->language = language_idx;
}

void campaign_capture_settings(SETTINGS_RECORD *settings)
{
    settings->cur = campaign_progress.cur;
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
    uint32 cur_standard;
    sint32 pal_x, pal_y, ntsc_x, ntsc_y;
    FUNCTION_MARKER(0x8009E50C, "FRONT.OVL");
    campaign_progress.cur = settings->cur;
    campaign_progress.next = settings->next;
    campaign_progress.checkpoint = settings->checkpoint;
    player_defaults = settings->player;
    disp_options = settings->disp;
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
    memcpy(pads.profiles, settings->profiles, sizeof(pads.profiles));
    pal_x = settings->pal_x;
    cur_standard = video_standard;
    video_saved_origin[VIDEO_PAL].x = pal_x;
    pal_y = settings->pal_y;
    video_saved_origin[VIDEO_PAL].y = pal_y;
    ntsc_x = settings->ntsc_x;
    video_saved_origin[VIDEO_NTSC].x = ntsc_x;
    ntsc_y = settings->ntsc_y;
    video_saved_origin[VIDEO_NTSC].y = ntsc_y;
    if (cur_standard != settings->standard)
    {
        if (settings->standard != 0)
            front_select_pal_disp();
        else
            front_select_ntsc_disp();
    }
    else
    {
        if (cur_standard != 0)
        {
            video_origin.x = pal_x;
            video_origin.y = pal_y;
        }
        else
        {
            video_origin.x = ntsc_x;
            video_origin.y = ntsc_y;
        }
        front_apply_disp_origin();
    }
    language_idx = settings->language;
    memcpy(campaign_progress.chapter_flags, settings->chapter_flags, sizeof(settings->chapter_flags));
    memcpy(campaign_progress.mission_flags, settings->mission_flags, sizeof(settings->mission_flags));
    memcpy(campaign_progress.unlock_flags, settings->unlock_flags, sizeof(settings->unlock_flags));
    if ((sint16)campaign_progress.cur.chapter >= 91)
    {
        campaign_progress.filename[0] = 0;
        front_flow.campaign_ended = 1;
    }
    else
    {
        front_flow.campaign_ended = 0;
    }
    if ((campaign_progress.cur.chapter | (uint32)campaign_progress.cur.mission << 16) == 0 || (sint16)campaign_progress.cur.chapter == 90)
    {
        campaign_progress.next.chapter = (uint16)0;
        campaign_progress.cur.chapter = (uint16)0;
        campaign_progress.checkpoint.chapter = (uint16)1;
        campaign_progress.checkpoint.mission = (uint16)1;
        campaign_progress.next.mission = (uint16)1;
        campaign_progress.cur.mission = (uint16)1;
    }
}

static void front_pack_settings_bits(const SETTINGS_RECORD *settings)
{
    static const uint8 early_chapter_shifts[11] = {0, 2, 4, 10, 12, 14, 16, 22, 24, 26, 28};
    static const uint8 late_chapter_shifts[8] = {4, 6, 8, 14, 16, 18, 24, 26};
    static const uint8 training_shifts[5] = {4, 6, 16, 18, 24};
    uint32 flag_idx, bit_offset;
    uint32 *code_words = front_settings.packed;
    FUNCTION_MARKER(0x800AAEF8, "FRONT.OVL");
    code_words[0] = 0x000C03C0;
    code_words[1] = 0x00B01406;
    code_words[2] = 0x00E00007 | (uint32)(uint8)settings->checkpoint.chapter << 8;
    for (flag_idx = 0; flag_idx < 11; ++flag_idx)
    {
        bit_offset = early_chapter_shifts[flag_idx];
        code_words[0] = code_words[0] & ~(3u << bit_offset) | (uint32)(settings->chapter_flags[flag_idx] & 3) << bit_offset;
    }
    for (flag_idx = 0; flag_idx < 8; ++flag_idx)
    {
        bit_offset = late_chapter_shifts[flag_idx];
        code_words[1] = code_words[1] & ~(3u << bit_offset) | (uint32)(settings->chapter_flags[11 + flag_idx] & 3) << bit_offset;
    }
    code_words[1] = code_words[1] & 0xCFFFFFFF | (settings->mission_flags[0][1] & 3) << 28;
    for (flag_idx = 0; flag_idx < 5; ++flag_idx)
    {
        bit_offset = training_shifts[flag_idx];
        code_words[2] = code_words[2] & ~(3u << bit_offset) | (uint32)(settings->mission_flags[0][2 + flag_idx] & 3) << bit_offset;
    }
}

static void front_encode_settings_code(const SETTINGS_RECORD *settings)
{
    const uint8 *packed_bytes = (const uint8 *)front_settings.packed;
    char *code_chars = front_settings.code;
    uint32 bits_left = 96;
    uint8 input_byte, symbol_bits = 0, bits_read = 0, symbol_width = 0;
    FUNCTION_MARKER(0x800AB578, "FRONT.OVL");
    front_pack_settings_bits(settings);
    front_xor_bytes((uint8 *)front_settings.packed, sizeof(front_settings.packed), 1);
    input_byte = *packed_bytes++;
    while (bits_left--)
    {
        symbol_bits = (uint8)(symbol_bits << 1) | input_byte >> 7;
        input_byte = (uint8)(input_byte << 1);
        ++bits_read;
        ++symbol_width;
        if (bits_read == 8)
        {
            if (bits_left)
                input_byte = *packed_bytes++;
            bits_read = 0;
        }
        if (symbol_width == 6)
        {
            *code_chars++ = (char)front_settings_code_character(symbol_bits);
            symbol_width = 0;
            symbol_bits = 0;
        }
    }
    if (symbol_width)
        *code_chars++ = (char)symbol_bits;
    *code_chars = 0;
}

static void front_xor_bytes(uint8 *bytes, uint32 len, uint32 command)
{
    sint32 byte_count = (sint16)len;
    uint8 byte_idx = 0, prev_byte = 0x55, encoded_byte;
    FUNCTION_MARKER(0x800AC1EC, "FRONT.OVL");
    if ((uint8)command == 1)
    {
        while (byte_idx < byte_count)
        {
            prev_byte ^= *bytes;
            *bytes++ = prev_byte;
            ++byte_idx;
        }
    }
    else if ((uint8)command == 2)
    {
        while (byte_idx < byte_count)
        {
            encoded_byte = *bytes;
            *bytes ^= prev_byte;
            prev_byte = encoded_byte;
            ++bytes;
            ++byte_idx;
        }
    }
    else
        diagnostic_report(1, 0x80086C70, 0);
}

uint32 front_decode_settings_code(const char *code)
{
    uint8 *packed_bytes = (uint8 *)front_settings.packed;
    uint32 bits_left = 96;
    uint8 input_symbol, decoded_byte = 0, bits_read = 0, byte_width = 0;
    FUNCTION_MARKER(0x800AB75C, "FRONT.OVL");
    if (strlen(code) != 16)
        return 0;
    input_symbol = front_settings_code_val((uint8)*code++);
    while (bits_left--)
    {
        decoded_byte = (uint8)(decoded_byte << 1) | (input_symbol & 0x20) >> 5;
        input_symbol = (uint8)(input_symbol << 1);
        ++bits_read;
        ++byte_width;
        if (bits_read == 6)
        {
            input_symbol = front_settings_code_val((uint8)*code++);
            bits_read = 0;
        }
        if (byte_width == 8)
        {
            *packed_bytes++ = decoded_byte;
            byte_width = 0;
            decoded_byte = 0;
        }
    }
    front_xor_bytes((uint8 *)front_settings.packed, sizeof(front_settings.packed), 2);
    return front_validate_settings_bits(front_settings.packed);
}

static uint32 front_validate_settings_bits(const uint32 *bits)
{
    FUNCTION_MARKER(0x800AC0C8, "FRONT.OVL");
    if ((bits[0] & 0x3C0) != 0x3C0 || (bits[0] & 0x003C0000) != 0x000C0000 || (bits[1] & 0xF) != 6 || (bits[1] & 0x3C00) != 0x1400 || (bits[1] & 0x00F00000) != 0x00B00000 || (bits[2] & 0xF) != 7 || (bits[2] & 0x00F00000) != 0x00E00000)
        return 0;
    return 1;
}

void front_reset_code_text(void)
{
    FUNCTION_MARKER(0x800AAEB8, "FRONT.OVL");
    strcpy(front_settings.code, campaign_snapshot.code);
}

uint32 game_reset_player_ring_limits(void)
{
    GAME_OBJECT *player;
    FUNCTION_MARKER(0x800E7F44, "GAME.OVL");
    player = object_pool.player;
    player->hull = 10000;
    player->shield = 10000;
    return 10000;
}

void game_reset_object_ring_limits(void)
{
    GAME_OBJECT *object;
    uint32 category_idx;
    FUNCTION_MARKER(0x800E7F5C, "GAME.OVL");
    for (category_idx = 0; category_idx < 2; ++category_idx)
    {
        object = object_lookup(category_idx == 0 ? 3 : 1);
        while (object != NULL)
        {
            if ((object->flags & 16) != 0)
            {
                object->shield = 10000;
                object->hull = 10000;
            }
            object = object->category_next;
        }
    }
}

void game_emit_ring_fragments(GAME_OBJECT *object, VECTOR *hit_pos, VECTOR *hit_vel, GAME_OBJECT *other, EFFECT *projectile, uint32 kind, DAMAGE_SOURCE damage_src)
{
    FUNCTION_MARKER(0x800E56CC, "GAME.OVL");
    training.ring_hits += 1;
    game_emit_projectile_fragments(hit_pos, object, 1, hit_vel);
}

static void game_process_ring_crossing(GAME_OBJECT *object, uint32 crossing_dir)
{
    uint32 ring_idx, cur_frame;
    FUNCTION_MARKER(0x800E5710, "GAME.OVL");
    ring_idx = object->action.ring.identifier - 1;
    XASSERT(ring_idx < 60);
    if (training.ring_crossed[ring_idx] != 0)
        return;
    cur_frame = frame_number;
    if (cur_frame - object->action.ring.frame < 60)
        return;
    object->action.ring.frame = cur_frame;
    if (crossing_dir == 0)
    {
        if (object->action.ring.identifier != training.ring_order[training.ring_cursor])
            return;
        if (cur_frame - training.ring_warning_frame < 91)
            return;
        training.ring_warning_frame = cur_frame;
        radio_request_message(0x145, "Wrong way : fly through the hoop from the opposite side.");
    }
    else if (crossing_dir == 1)
    {
        if (object->action.ring.identifier != training.ring_order[training.ring_cursor])
            return;
        training.ring_crossed[ring_idx] = crossing_dir;
        object->render.color = 0x808080;
        object->flags |= 0x80;
        if (training.ring_cursor == 0)
        {
            radio_request_message(0x144, "Head for the next ring.");
        }
        training.ring_cursor += 1;
    }
}

static uint32 game_test_ring_crossing(GAME_OBJECT *object, GAME_OBJECT *target)
{
    const COLLISION_LEAF *ring_leaf;
    const MODEL_COLLISION *ring_col;
    VECTOR cur_offset, prev_offset, local_cur, local_prev;
    uint32 model_idx, radius_limit, scale_shift;
    uint32 x, y, z, prev_x, prev_y, prev_z, leaf_face_idx, face_idx;
    FUNCTION_MARKER(0x800E5F48, "GAME.OVL");
    model_idx = object->model_idx;
    XASSERT(model_idx < MODEL_CAPACITY - 1u);
    ring_col = model_table.recs[model_idx + 1].col;
    if (ring_col == NULL)
        return 0;
    radius_limit = ring_col->radius;
    x = target->motion.coords[0] - object->motion.coords[0];
    y = target->motion.coords[1] - object->motion.coords[1];
    z = target->motion.coords[2] - object->motion.coords[2];
    prev_x = target->motion.coords[0] - (target->motion.vel.x >> 6) - object->motion.coords[0];
    prev_y = target->motion.coords[1] - (target->motion.vel.y >> 6) - object->motion.coords[1];
    prev_z = target->motion.coords[2] - (target->motion.vel.z >> 6) - object->motion.coords[2];
    scale_shift = object->render.scale_shift;
    radius_limit <<= 1;
    if ((sint32)scale_shift > 0)
    {
        x = (sint32)x >> (scale_shift & 31);
        y = (sint32)y >> (scale_shift & 31);
        z = (sint32)z >> (scale_shift & 31);
        prev_x = (sint32)prev_x >> (scale_shift & 31);
        prev_y = (sint32)prev_y >> (scale_shift & 31);
        prev_z = (sint32)prev_z >> (scale_shift & 31);
    }
    else if ((sint32)scale_shift < 0)
    {
        scale_shift = 0 - scale_shift;
        x <<= scale_shift & 31;
        y <<= scale_shift & 31;
        z <<= scale_shift & 31;
        prev_x <<= scale_shift & 31;
        prev_y <<= scale_shift & 31;
        prev_z <<= scale_shift & 31;
    }
    if ((sint32)radius_limit < (sint32)((sint32)x < 0 ? 0 - x : x) || (sint32)radius_limit < (sint32)((sint32)y < 0 ? 0 - y : y) || (sint32)radius_limit < (sint32)((sint32)z < 0 ? 0 - z : z) || (sint32)radius_limit < (sint32)((sint32)prev_x < 0 ? 0 - prev_x : prev_x) || (sint32)radius_limit < (sint32)((sint32)prev_y < 0 ? 0 - prev_y : prev_y) || (sint32)radius_limit < (sint32)((sint32)prev_z < 0 ? 0 - prev_z : prev_z))
        return 0;
    cur_offset.vx = x;
    cur_offset.vy = y;
    cur_offset.vz = z;
    prev_offset.vx = prev_x;
    prev_offset.vy = prev_y;
    prev_offset.vz = prev_z;
    matrix_apply_transposed(&object->rot, &cur_offset, &local_cur);
    matrix_apply_transposed(&object->rot, &prev_offset, &local_prev);
    ring_leaf = &ring_col->grps[0].leaves[0];
    leaf_face_idx = 0;
    while ((sint32)leaf_face_idx < ((sint32)ring_leaf->face_count))
    {
        const COLLISION_FACE *face;
        face_idx = ring_leaf->face_indices[leaf_face_idx];
        face = &ring_col->faces[face_idx];
        if (col_crosses_face(face, &local_cur, &local_prev) != 0)
            return 1;
        if (col_crosses_face(face, &local_prev, &local_cur) != 0)
            return 2;
        ++leaf_face_idx;
    }
    return 0;
}

static void game_set_ring_glow_vertex(GAME_OBJECT *object, const uint8 *vertex_indices, uint32 phase, uint32 color, RING_GLOW *glow)
{
    const MODEL_GEOMETRY *geometry;
    const SVECTOR *vertex;
    uint32 scale_shift, vertex_idx;
    sint32 phase_idx;
    FUNCTION_MARKER(0x800E58CC, "GAME.OVL");
    glow->owner = NULL;
    phase_idx = (sint32)phase % 12;
    if (phase_idx < 0)
        return;
    vertex_idx = vertex_indices[phase_idx];
    geometry = object->mesh;
    if (geometry == NULL || geometry->vertices == NULL || vertex_idx >= geometry->vertex_count)
        return;
    vertex = &geometry->vertices[vertex_idx];
    scale_shift = object->render.scale_shift;
    if ((sint32)scale_shift > 0)
    {
        glow->offset.vx = (uint32)vertex->vx << (scale_shift & 31);
        glow->offset.vy = (uint32)vertex->vy << (scale_shift & 31);
        glow->offset.vz = (uint32)vertex->vz << (scale_shift & 31);
    }
    else
    {
        scale_shift = 0 - scale_shift;
        glow->offset.vx = vertex->vx >> (scale_shift & 31);
        glow->offset.vy = vertex->vy >> (scale_shift & 31);
        glow->offset.vz = vertex->vz >> (scale_shift & 31);
    }
    glow->owner = object;
    glow->color = color;
}

void game_update_ring_glow(GAME_OBJECT *object)
{
    static const uint8 front_vertices[12] = {35, 39, 43, 47, 3, 7, 11, 15, 19, 23, 27, 31};
    static const uint8 back_vertices[12] = {9, 13, 17, 21, 25, 29, 33, 37, 41, 45, 1, 5};
    const uint8 *vertex_indices;
    VECTOR player_offset;
    GAME_OBJECT *player;
    uint32 phase_timer, phase;
    uint32 x, y, z, scale_shift, color;
    FUNCTION_MARKER(0x800E5BD0, "GAME.OVL");
    FUNCTION_MARKER(0x800E5BD8, "GAME.OVL");
    if (object->action.ring.identifier != training.ring_order[training.ring_cursor])
    {
        object->action_timer = 0;
        object->flags |= 0x80;
        return;
    }
    phase_timer = object->action_timer - 1;
    object->action_timer = phase_timer;
    if ((sint32)phase_timer <= 0)
    {
        phase = object->action.ring.phase + 1;
        object->action.ring.phase = phase;
        if (phase == 12)
            object->action.ring.phase = 0;
        player = object_pool.player;
        x = player->motion.coords[0] - object->motion.coords[0];
        y = player->motion.coords[1] - object->motion.coords[1];
        z = player->motion.coords[2] - object->motion.coords[2];
        scale_shift = object->render.scale_shift;
        if ((sint32)scale_shift > 0)
        {
            x = (sint32)x >> (scale_shift & 31);
            y = (sint32)y >> (object->render.scale_shift & 31);
            z = (sint32)z >> (object->render.scale_shift & 31);
        }
        else if ((sint32)scale_shift < 0)
        {
            scale_shift = 0 - scale_shift;
            x <<= scale_shift & 31;
            scale_shift = object->render.scale_shift;
            if ((sint32)scale_shift < 0)
                scale_shift = 0 - scale_shift;
            y <<= scale_shift & 31;
            scale_shift = object->render.scale_shift;
            if ((sint32)scale_shift < 0)
                scale_shift = 0 - scale_shift;
            z <<= scale_shift & 31;
        }
        player_offset.vx = x;
        player_offset.vy = y;
        player_offset.vz = z;
        matrix_apply_transposed(&object->rot, &player_offset, &player_offset);
        for (;;)
        {
            z = player_offset.vz;
            if ((sint32)((sint32)(uint32)player_offset.vx < 0 ? 0u - player_offset.vx : (uint32)player_offset.vx) < 16385 && (sint32)((sint32)(uint32)player_offset.vy < 0 ? 0u - player_offset.vy : (uint32)player_offset.vy) < 16385 && (sint32)((sint32)z < 0 ? 0 - z : z) < 16385)
                break;
            player_offset.vx >>= 1;
            player_offset.vy >>= 1;
            player_offset.vz >>= 1;
        }
        if ((sint32)(z << 12) >> 12 > 0)
        {
            vertex_indices = front_vertices;
            color = 0xFF;
        }
        else
        {
            vertex_indices = back_vertices;
            color = 0xFF00;
        }
        game_set_ring_glow_vertex(object, vertex_indices, object->action.ring.phase, color, &training.glows[0]);
        game_set_ring_glow_vertex(object, vertex_indices, object->action.ring.phase + 6, color, &training.glows[1]);
        object->action_timer = 3;
    }
    if ((object->flags & 0x80) != 0)
        object->flags ^= 0x80;
    object->render.color = 0xFF00;
}

static void game_draw_paired_glows(void)
{
    const uint32 *camera_coords;
    VECTOR rotated_offset;
    SVECTOR vertex;
    sint32 scr_xy, proj, gte_flags;
    RING_GLOW *glow;
    GAME_OBJECT *object;
    uint32 glow_idx, x, y, z, depth_shift, depth, divisor, glow_size, color;
    uint32 ot_depth;
    FUNCTION_MARKER(0x800E5970, "GAME.OVL");
    camera_state.render.t[0] = 0;
    camera_state.render.t[1] = 0;
    camera_state.render.t[2] = 0;
    for (glow_idx = 0; glow_idx < 2; ++glow_idx)
    {
        glow = &training.glows[glow_idx];
        object = glow->owner;
        SetTransMatrix(&camera_state.render);
        if (object == NULL)
            continue;
        depth_shift = 2;
        ApplyMatrixLV(&object->rot, &glow->offset, &rotated_offset);
        x = rotated_offset.vx + object->motion.coords[0];
        camera_coords = (camera_state.active)->coords;
        x -= camera_coords[0];
        y = camera_coords[1];
        y = rotated_offset.vy + object->motion.coords[1] - y;
        z = camera_coords[2];
        z = rotated_offset.vz + object->motion.coords[2] - z;
        for (;;)
        {
            if ((sint32)((sint32)x < 0 ? 0 - x : x) < 0x3FAD && (sint32)((sint32)y < 0 ? 0 - y : y) < 0x3FAD && (sint32)((sint32)z < 0 ? 0 - z : z) < 0x3FAD)
                break;
            ++depth_shift;
            x = (sint32)x >> 1;
            y = (sint32)y >> 1;
            z = (sint32)z >> 1;
        }
        vertex.vx = (sint16)x;
        vertex.vy = (sint16)y;
        vertex.vz = (sint16)z;
        SetRotMatrix(&camera_state.render);
        depth = RotTransPers(&vertex, &scr_xy, &proj, &gte_flags);
        if (depth == 0)
            continue;
        divisor = depth << (depth_shift & 31);
        if (divisor == 0)
            xport_mips_break(7);
        glow_size = 64000 / divisor;
        color = glow->color & 0xFFFFFF;
        if ((sint32)glow_size < 80)
            glow_size = 80;
        if ((sint32)glow_size >= 225)
            glow_size = 224;
        depth -= 8;
        ot_depth = depth << (depth_shift & 31);
        if ((sint32)glow_size >= 33)
        {
            render_ellipse_fan(((uint32)(sint32)(sint16)scr_xy), ((uint32)(sint32)(sint16)((uint32)scr_xy >> 16)), glow_size >> 3, color, ot_depth);
        }
        glow_draw_rays(((uint32)(sint32)(sint16)scr_xy), ((uint32)(sint32)(sint16)((uint32)scr_xy >> 16)), glow_size << 1, ot_depth, color);
    }
}

void game_update_training_rings(void)
{
    GAME_OBJECT *object;
    uint32 crossing;
    FUNCTION_MARKER(0x800E8114, "GAME.OVL");
    game_reset_player_ring_limits();
    game_reset_object_ring_limits();
    object = object_lookup(3);
    while (object != NULL)
    {
        if (object->action.ring.identifier == training.ring_order[training.ring_cursor])
        {
            crossing = game_test_ring_crossing(object, object_pool.player);
            if (crossing == 1)
            {
                game_process_ring_crossing(object, 1);
                break;
            }
            if (crossing == 2)
            {
                game_process_ring_crossing(object, 0);
                break;
            }
        }
        object = object->category_next;
    }
    if (training.completion == 0)
        game_draw_paired_glows();
}
