#include "game_functions.h"
#include <stdlib.h>
#include <string.h>
#include "psx_press.h"
#include "psx_stream.h"
#include "psx_gpu.h"

uint32 heap_coalesce_largest(void)
{
    uint32 block;
    uint32 previous = 0;
    uint32 header;
    uint32 largest = 0;
    uint32 advance;
    FUNCTION_MARKER(0x80029E54, "SLUS_005.43");
    block = r_u32(0x80040F4C);
    header = r_u32(block);
    while ((sint32)header > 0)
    {
        if (header & 1)
        {
            if (previous)
            {
                header = r_u32(previous) + 3 + header;
                block = previous;
                w_u32(previous, header);
            }
            else
                previous = block;
            if ((sint32)largest < (sint32)header)
                largest = header - 1;
        }
        else
            previous = 0;
        advance = (uint32)((sint32)header >> 2) << 2;
        block += advance + 4;
        header = r_u32(block);
    }
    return largest;
}

sint32 vector_cross_fixed(uint32 first, uint32 second, uint32 destination)
{
    uint32 left;
    uint32 right;
    uint32 product;
    uint32 other;
    sint32 result;
    FUNCTION_MARKER(0x8002C818, "SLUS_005.43");
    left = r_u32(first + 4);
    right = r_u32(second + 8);
    product = left * right;
    left = r_u32(first + 8);
    right = r_u32(second + 4);
    other = left * right;
    result = (sint32)(product - other) >> 12;
    w_u32(destination, result);
    left = r_u32(first + 8);
    right = r_u32(second);
    product = left * right;
    left = r_u32(first);
    right = r_u32(second + 8);
    other = left * right;
    result = (sint32)(product - other) >> 12;
    w_u32(destination + 4, result);
    left = r_u32(first);
    right = r_u32(second + 4);
    product = left * right;
    left = r_u32(first + 4);
    right = r_u32(second);
    other = left * right;
    result = (sint32)(product - other) >> 12;
    w_u32(destination + 8, result);
    return result;
}

sint32 vector_multiply_fixed(uint32 first, uint32 second, uint32 destination)
{
    uint32 left;
    uint32 right;
    uint32 product;
    sint32 result;
    FUNCTION_MARKER(0x8002C8B8, "SLUS_005.43");
    left = r_u32(first);
    right = r_u32(second);
    product = left * right;
    result = (sint32)product >> 12;
    w_u32(destination, result);
    left = r_u32(first + 4);
    right = r_u32(second + 4);
    product = left * right;
    result = (sint32)product >> 12;
    w_u32(destination + 4, result);
    left = r_u32(first + 8);
    right = r_u32(second + 8);
    product = left * right;
    result = (sint32)product >> 12;
    w_u32(destination + 8, result);
    return result;
}

sint32 vector_dot_fixed(uint32 first, uint32 second)
{
    uint32 left;
    uint32 right;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 result;
    FUNCTION_MARKER(0x8002C950, "SLUS_005.43");
    left = r_u32(first);
    right = r_u32(second);
    x = left * right;
    left = r_u32(first + 4);
    right = r_u32(second + 4);
    y = left * right;
    left = r_u32(first + 8);
    right = r_u32(second + 8);
    z = left * right;
    result = (uint32)((sint32)x >> 12) + (uint32)((sint32)y >> 12);
    result += (uint32)((sint32)z >> 12);
    return (sint32)result;
}

static sint32 vector_dot_s16_s32_body(uint32 first, uint32 second, const VECTOR *native_second)
{
    uint32 left;
    uint32 right;
    uint32 x;
    uint32 y;
    uint32 z;
    left = (uint32)r_s16(first);
    right = native_second != NULL ? (uint32)native_second->vx : r_u32(second);
    x = left * right;
    left = (uint32)r_s16(first + 2);
    right = native_second != NULL ? (uint32)native_second->vy : r_u32(second + 4);
    y = left * right;
    left = (uint32)r_s16(first + 4);
    right = native_second != NULL ? (uint32)native_second->vz : r_u32(second + 8);
    z = left * right;
    return (sint32)(x + y + z);
}

sint32 vector_dot_s16_s32_raw(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x8002C9EC, "SLUS_005.43");
    return vector_dot_s16_s32_body(first, second, NULL);
}

sint32 vector_dot_s16_s32_native(uint32 first, const VECTOR *second)
{
    return vector_dot_s16_s32_body(first, 0, second);
}

sint32 scalar_abs_wrap(sint32 value)
{
    FUNCTION_MARKER(0x8002E0B0, "SLUS_005.43");
    if (value < 0)
        return (sint32)(0 - (uint32)value);
    return value;
}

void config_noop(void)
{
    FUNCTION_MARKER(0x8003045C, "SLUS_005.43");
    /* Original body is JR RA followed by NOP */
}

uint32 config_read_line(uint32 source, uint32 destination)
{
    uint32 character;
    FUNCTION_MARKER(0x80030464, "SLUS_005.43");
    do
    {
        character = r_u8(source++);
        w_u8(destination++, character);
    } while (character != 13 && character != 10 && character != 0 && character != 26);
    w_u8(destination - 1, 0);
    character = r_u8(source);
    if (character == 13 || character == 10)
        ++source;
    return source;
}

uint32 config_split_arguments(uint32 line, uint32 *arguments)
{
    uint32 character;
    uint32 count = 0;
    FUNCTION_MARKER(0x800304CC, "SLUS_005.43");
    for (;;)
    {
        character = r_u8(line++);
        if (character == '=')
        {
            w_u8(line - 1, ' ');
            character = ' ';
        }
        if (character == ' ' || character == 9)
            continue;
        if (!character)
            break;
        *arguments++ = line - 1;
        ++count;
        do
        {
            character = r_u8(line++);
            if (character == '=')
            {
                w_u8(line - 1, ' ');
                character = ' ';
            }
        } while (character && character != ' ' && character != 9);
        w_u8(line - 1, 0);
        if (!character)
            break;
    }
    *arguments = 0x80011F04;
    return count;
}

void front_set_movie_limit(const char *path)
{
    const char *tail;
    const char *name;
    size_t length;
    uint32 entry;
    uint32 pointer;
    uint32 index;
    sint32 limit;
    FUNCTION_MARKER(0x800895C8, "FRONT.OVL");
    tail = path + strlen(path) - 8;
    for (index = 0; index < 25; ++index)
    {
        entry = 0x800B727C + index * 8;
        pointer = r_u32(entry);
        name = (const char *)psx_addr(pointer, 12);
        length = strlen(name);
        pointer = r_u32(entry);
        name = (const char *)psx_addr(pointer, 12);
        if (strcmp(tail, name + length - 8) == 0)
        {
            if (video_standard)
                limit = r_u16(entry + 4);
            else
                limit = r_s16(entry + 4) * 30 / 25;
            w_u16(0x8011329A, limit);
            return;
        }
    }
    w_u16(0x8011329A, 20000);
}

sint32 front_play_movie_with_sound_reset(const char *path, uint32 parameter)
{
    FUNCTION_MARKER(0x8008ABA4, "FRONT.OVL");
    sound_reset_voices();
    w_u32(0x800B7344, parameter);
    w_u32(0x8011320C, 0xFFFFFFFF);
    w_u32(0x800FB808, 0);
    w_u32(0x80113220, 0);
    w_u32(0x8010DA68, VSync(-1));
    w_u8(0x800FB93C, 1);
    w_u32(0x8011321C, 0);
    front_play_movie(path);
    return r_s16(0x800FB808);
}

uint32 front_play_movie_delayed(const char *path)
{
    FUNCTION_MARKER(0x8008AC44, "FRONT.OVL");
    w_u8(0x800FB93C, 1);
    w_u32(0x8011321C, 55);
    return front_play_movie(path);
}

uint32 front_play_movie_preserve_display(const char *path)
{
    FUNCTION_MARKER(0x8008AC7C, "FRONT.OVL");
    w_u8(0x800FB93C, 0);
    w_u32(0x8011321C, 0);
    return front_play_movie(path);
}

void front_clear_vram_regions(uint32 mode)
{
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8008AF70, "FRONT.OVL");
    rectangle.x = mode ? 320 : 0;
    rectangle.y = 0;
    rectangle.w = mode ? 192 : 512;
    rectangle.h = 256;
    ClearImage(&rectangle, 0, 0, 0);
    DrawSync(0);
    rectangle.x = mode ? 320 : 0;
    rectangle.y = 256;
    rectangle.w = mode ? 192 : 512;
    rectangle.h = 256;
    ClearImage(&rectangle, 0, 0, 0);
    DrawSync(0);
    rectangle.x = 512;
    rectangle.y = 0;
    rectangle.w = 512;
    rectangle.h = 256;
    ClearImage(&rectangle, 0, 0, 0);
    DrawSync(0);
    rectangle.x = 512;
    rectangle.y = 256;
    rectangle.w = 512;
    rectangle.h = 256;
    ClearImage(&rectangle, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
}

uint32 front_initialize_video(void)
{
    uint32 pal;
    uint32 x;
    uint32 y;
    FUNCTION_MARKER(0x8008B0BC, "FRONT.OVL");
    ResetCallback();
    InitGeom();
    pal = video_standard;
    if (pal)
    {
        SetVideoMode(1);
        VSync(30);
        pal = video_standard;
    }
    if (pal)
    {
        x = (uint32)video_saved_origin[VIDEO_PAL].x;
        y = (uint32)video_saved_origin[VIDEO_PAL].y;
    }
    else
    {
        x = (uint32)video_saved_origin[VIDEO_NTSC].x;
        y = (uint32)video_saved_origin[VIDEO_NTSC].y;
    }
    video_origin.x = (sint32)(x);
    video_origin.y = (sint32)(y);
    return x;
}

void front_decode_still(uint32 *bitstream, const PSX_RECT *input, uint32 format)
{
    sint32 height;
    uint32 x, y;
    sint32 width, factor, output_width;
    uint32 vlc_bytes, band_bytes, allocation;
    sint32 right, current, words;
    uint32 next, step;
    PSX_RECT band;
    FUNCTION_MARKER(0x8008ACAC, "FRONT.OVL");
#ifndef NDEBUG
    printf("STILL: starting\n");
#endif
    height = input->h;
    x = (uint16)input->x;
    y = (uint16)input->y;
    width = input->w;
    if (height >= 301)
        w_u16(0x800FB818, video_standard ? 512 : 480);
    else
        w_u16(0x800FB818, video_standard ? 256 : 240);
    if (format == 1)
    {
        w_u16(0x8010CDA8, 1);
        factor = 3;
    }
    else
    {
        w_u16(0x8010CDA8, 0);
        factor = 2;
    }
    output_width = width * factor / 2;
    w_u32(0x800FB098, 0);
    w_u16(0x800FB0A0, x);
    w_u16(0x800FB0A8, x);
    w_u16(0x800FB0B4, x);
    w_u32(0x800FB0B0, 0);
    w_u32(0x800FB0BC, 0);
    w_u16(0x800FB0A2, y);
    w_u16(0x800FB0A6, height);
    w_u16(0x800FB0AA, y);
    w_u16(0x800FB0AE, height);
    w_u16(0x800FB0B6, y);
    w_u16(0x800FB0B8, factor * 8);
    w_u16(0x800FB0BA, height);
    w_u16(0x800FB0A4, output_width);
    w_u16(0x800FB0AC, output_width);
    vlc_bytes = (uint32)DecDCTBufSize(bitstream) * 5;
    allocation = heap_alloc_back(vlc_bytes);
    w_u32(0x800FB810, allocation);
    w_u32(0x800FB090, allocation);
    w_u32(0x800FB814, allocation);
    w_u32(0x800FB094, allocation);
    band_bytes = (uint32)(factor * height * 8) * 2;
    allocation = heap_alloc_back(band_bytes);
    w_u32(0x800FB7A8, allocation);
    w_u32(0x800FB09C, allocation);
    DecDCTReset(0);
    DecDCToutCallback(NULL);
    DecDCTvlc(bitstream, (uint32 *)psx_addr(r_u32(0x800FB090), vlc_bytes));
    allocation = r_u32(0x800FB090);
    format = r_u16(0x8010CDA8);
    DecDCTin((uint32 *)psx_addr(allocation, vlc_bytes), format);
    right = r_s16(0x800FB0A0);
    right += r_s16(0x800FB0A4);
    current = r_s16(0x800FB0B4);
    if (current < right)
    {
        do
        {
            words = r_s16(0x800FB0B8);
            words = words * r_s16(0x800FB0BA) / 2;
            allocation = r_u32(0x800FB09C);
            DecDCTout((uint32 *)psx_addr(allocation, band_bytes), words);
            DecDCToutSync(0);
            allocation = r_u32(0x800FB09C);
            band.x = r_s16(0x800FB0B4);
            band.y = r_s16(0x800FB0B6);
            band.w = r_s16(0x800FB0B8);
            band.h = r_s16(0x800FB0BA);
            LoadImagePSX(&band, (uint32 *)psx_addr(allocation, band_bytes));
            DrawSync(0);
            next = r_u16(0x800FB0B4);
            step = r_u16(0x800FB0B8);
            width = r_s16(0x800FB0A4);
            next += step;
            w_u16(0x800FB0B4, next);
            right = r_s16(0x800FB0A0) + width;
            current = (sint16)next;
        } while (current < right);
    }
    heap_free(r_u32(0x800FB810));
    heap_free(r_u32(0x800FB7A8));
#ifndef NDEBUG
    printf("STILL: complete\n");
#endif
}

uint32 front_open_card_events(void)
{
    FUNCTION_MARKER(0x8009CE80, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

uint32 front_close_card_events(void)
{
    FUNCTION_MARKER(0x8009D030, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

uint32 front_initialize_card(void)
{
    FUNCTION_MARKER(0x8009E034, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    w_u8(0x800F2D8C, 2);
    w_u8(0x800F2D8D, 2);
    w_u8(0x800F2D8A, 0);
    w_u8(0x800F2D8B, 0);
    w_u32(0x800F315C, 0xFFFFFFFF);
    w_u32(0x800F2F64, 1);
    return 0;
}

uint32 front_shutdown_card(void)
{
    FUNCTION_MARKER(0x8009E084, "FRONT.OVL");
    /* Memory card disabled pending xport_save/load */
    return 0;
}

sint32 front_run(void)
{
    uint32 mode, chapter_word, stage_word, first, second;
    uint32 total_a, total_b, total_c, delta_a, delta_b;
    uint8 *address;
    sint32 chapter, stage, selected;
    uint32 save_changed = 0;
    FUNCTION_MARKER(0x8008B2D0, "FRONT.OVL");
    front_initialize_video();
    front_initialize_card();
    front_initialize_character_map();
    if (game_restore_startup_save())
        goto run_menu;
    mode = campaign_progress.result;
    if (mode >= 1 && mode <= 4)
    {
        chapter_word = campaign_progress.current.chapter;
        delta_a = (uint32)(sint16)mission_stats.losses[0];
        total_a = campaign_stats.losses[0];
        stage_word = campaign_progress.current.mission;
        total_a += delta_a;
        campaign_progress.last.chapter = (uint16)(chapter_word);
        campaign_progress.last.mission = (uint16)(stage_word);
        campaign_stats.losses[0] = (uint32)(total_a);
        delta_a = (uint32)(sint16)mission_stats.losses[1];
        total_a = campaign_stats.losses[1];
        delta_b = (uint32)(sint16)mission_stats.losses[2];
        total_b = campaign_stats.losses[2];
        total_a += delta_a;
        delta_a = (uint32)(sint16)mission_stats.losses[3];
        total_b += delta_b;
        campaign_stats.losses[1] = (uint32)(total_a);
        total_a = campaign_stats.losses[3];
        delta_b = (uint32)(sint16)mission_stats.credited_losses[0];
        campaign_stats.losses[2] = (uint32)(total_b);
        total_b = campaign_stats.credited_losses[0];
        total_a += delta_a;
        total_b += delta_b;
        delta_a = (uint32)(sint16)mission_stats.credited_losses[1];
        delta_b = (uint32)(sint16)mission_stats.credited_losses[2];
        campaign_stats.credited_losses[0] = (uint32)(total_b);
        total_b = campaign_stats.credited_losses[2];
        campaign_stats.losses[3] = (uint32)(total_a);
        total_a = campaign_stats.credited_losses[1];
        total_b += delta_b;
        delta_b = (uint32)(sint16)mission_stats.credited_losses[3];
        total_a += delta_a;
        campaign_stats.credited_losses[1] = (uint32)(total_a);
        total_a = campaign_stats.credited_losses[3];
        campaign_stats.credited_losses[2] = (uint32)(total_b);
        total_b = campaign_stats.ticks;
        total_c = mission_stats.ticks;
        total_a += delta_b;
        total_b += total_c;
        campaign_stats.credited_losses[3] = (uint32)(total_a);
        campaign_stats.ticks = (uint32)(total_b);
    }
    if ((sint16)campaign_progress.result == 2 && (sint16)campaign_progress.next.chapter == 95 &&
        (campaign_progress.chapter_flags[7] & 2) && (campaign_progress.chapter_flags[15] & 2))
        campaign_progress.next.chapter = (uint16)(96);
    mode = (uint32)(sint16)campaign_progress.result;
    w_u32(0x800F3154, 0);
    if (mode == 0)
    {
        campaign_progress.checkpoint.chapter = (uint16)(1);
        campaign_progress.checkpoint.mission = (uint16)(1);
        front_snapshot_settings();
        goto run_menu;
    }
    if (mode == 8)
    {
        campaign_reset();
        goto run_menu;
    }
    if (mode == 7)
    {
        stage_word = campaign_progress.checkpoint.mission;
        chapter_word = campaign_progress.checkpoint.chapter;
        campaign_progress.next.mission = (uint16)(stage_word);
        campaign_progress.current.mission = (uint16)(stage_word);
        selected = (sint16)mission_options.demo_from_menu;
        campaign_progress.next.chapter = (uint16)(chapter_word);
        campaign_progress.current.chapter = (uint16)(chapter_word);
        if (selected == 1)
            w_u32(0x800F3158, demo_input.selection == 0xFFFFFFFF ? 23 : 37);
        else
            w_u32(0x800F3158, 0);
        goto run_menu;
    }
    w_u32(0x800F3158, 38);
    first = missions_since_snapshot;
    chapter = (sint16)campaign_progress.current.chapter;
    missions_since_snapshot = first + 1;
    if (chapter == 0)
    {
        stage_word = campaign_progress.current.mission;
        campaign_progress.next.chapter = (uint16)(0);
        w_u32(0x800F3158, 35);
        campaign_progress.next.mission = (uint16)(stage_word + 1);
        if (mode == 5)
        {
            campaign_progress.mission_flags[0][(uint32)(sint32)(sint16)stage_word] = (uint8)(1);
            if ((sint16)campaign_progress.current.mission == 6)
            {
                first = campaign_progress.checkpoint.chapter;
                w_u32(0x800F3158, mode);
                if (first - 1 >= 89)
                {
                    campaign_progress.checkpoint.chapter = (uint16)(1);
                    campaign_progress.checkpoint.mission = (uint16)(1);
                }
                first = campaign_progress.checkpoint.chapter;
                second = campaign_progress.checkpoint.mission;
                campaign_progress.next.chapter = (uint16)(first);
                campaign_progress.next.mission = (uint16)(second);
            }
        }
    }
    else if (chapter < 90)
    {
        address = campaign_progress.mission_flags[(uint32)chapter];
        stage = (sint16)campaign_progress.current.mission;
        address += (uint32)stage;
        *address = (uint8)(*address | (mode == 2 ? 2 : 1));
        selected = (sint16)campaign_progress.next.chapter;
        chapter = (sint16)campaign_progress.current.chapter;
        if (selected != chapter)
        {
            mode = (uint32)(sint16)campaign_progress.result;
            save_changed = 1;
            address = campaign_progress.chapter_flags + (uint32)chapter;
            *address = (uint8)(*address | (mode == 2 ? 2 : 1));
        }
        if ((sint16)campaign_stats.failure_streak >= 2)
        {
            campaign_progress.next.chapter = (uint16)(90);
            campaign_stats.failure_streak = (uint16)(0);
        }
        first = campaign_progress.next.chapter;
        second = campaign_progress.next.mission;
        campaign_progress.checkpoint.chapter = (uint16)(first);
        campaign_progress.checkpoint.mission = (uint16)(second);
    }
    if ((sint16)campaign_progress.next.chapter == 90)
    {
        w_u32(0x800F3158, 41);
        w_u32(0x800F3154, 1);
    }
    stage_word = campaign_progress.next.mission;
    chapter_word = campaign_progress.next.chapter;
    campaign_progress.current.mission = (uint16)(stage_word);
    campaign_progress.current.chapter = (uint16)(chapter_word);
    if (save_changed == 1)
        front_snapshot_settings();
run_menu:
    game_autosave();
    front_reset_code_text();
    front_flow.result = (uint32)(1);
    sound_reset_voices();
    front_menu_loop();
    front_shutdown_card();
    render_reset();
    return (sint16)front_flow.result;
}

void front_free_text_panel(FRONT_TEXT_PANEL *panel)
{
    uint32 index;
    char **lines;
    char *line;
    FUNCTION_MARKER(0x80097FF8, "FRONT.OVL");
    if (!panel)
        return;
    lines = panel->lines;
    if (lines)
    {
        index = 0;
        if ((sint32)panel->line_count > 0)
        {
            do
            {
                lines = panel->lines;
                line = lines[index];
                if (line)
                    free(line);
                ++index;
            } while ((sint32)index < (sint32)panel->line_count);
        }
        free(panel->lines);
    }
    free(panel);
}

FRONT_TEXT_PANEL *front_create_text_panel(const PSX_RECT *rectangle, uint32 style, uint32 color)
{
    FRONT_TEXT_PANEL *panel;
    char **lines, **slot;
    char *line;
    uint32 index;
    sint32 height, line_height, count;
    uint32 failed = 0;
    FUNCTION_MARKER(0x80098094, "FRONT.OVL");
    panel = malloc(sizeof(*panel));
    if (!panel)
        return 0;
    panel->x = (uint32)((sint32)rectangle->x);
    panel->y = (uint32)((sint32)rectangle->y);
    panel->width = (uint32)((sint32)rectangle->w);
    height = rectangle->h;
    panel->color = (uint32)(color);
    panel->scroll = (uint32)(0);
    panel->line_index = (uint32)(0);
    panel->font = (uint32)(style);
    panel->height = (uint32)(height);
    line_height = texture_atlas[style].height;
    height = (sint32)panel->height;
    ++line_height;
    if (!line_height)
        abort();
    count = height / line_height;
    panel->line_height = (uint32)(line_height);
    panel->visible_lines = (uint32)(count);
    panel->line_count = (uint32)((uint32)count << 1);
    lines = malloc((size_t)panel->line_count * sizeof(*lines));
    panel->lines = (char **)(lines);
    if (!lines)
        failed = 1;
    else if ((sint32)panel->line_count > 0)
    {
        index = 0;
        do
        {
            line = malloc(52);
            lines = panel->lines;
            slot = &lines[index];
            *slot = (char *)(line);
            lines = panel->lines;
            line = lines[index];
            if (!line)
                failed = 1;
            else
                line[0] = 0;
            ++index;
        } while ((sint32)index < (sint32)panel->line_count);
    }
    if (failed == 1)
    {
        front_free_text_panel(panel);
        return 0;
    }
    return panel;
}

void front_menu_loop(void)
{
    const FRONT_CALLBACK *screen_callback;
    char path[32];
    PSX_RECT rectangle;
    uint32 allocation, first, second, movie_path;
    FRONT_LINK *pointer, *object;
    const FRONT_PANE_CALLBACK *target;
    uint32 old_buttons, buttons, controller, voice, flags;
    FRONT_TEXT_PANEL *panel;
    uint32 source_a, source_b, words[3], offset, index;
    sint32 chapter, next_screen, idle_frames, ready;
    sint32 selected, cycle;
    FUNCTION_MARKER(0x8008E504, "FRONT.OVL");
    mesh_draw_state.depth_shift = 0;
    allocation = heap_alloc_back(0x22000);
    w_u32(0x800FB0EC, allocation);
    resource_load_into_native("FEGFX.INF", texture_atlas, sizeof(texture_atlas));
    resource_load_into("FEGFX.BOT", r_u32(0x800FB0EC));
    allocation = resource_load_sector_index("DATABASE.INF", "DATABASE.PAK");
    w_u32(0x800F708C, allocation);
    allocation = resource_load_sector_index("MISSIONS.INF", "MISSIONS.PAK");
    w_u32(0x800FB0E8, allocation);
    front_campaign_map.complete_requested = 0;
    front_attract.idle_frames = (uint32)(0);
    front_flow.chapter_movie_done = (uint32)(0);
    front_flow.attract_requested = (uint32)(0);
    front_flow.result = (uint32)(1);
    stream_init();
    if (!campaign_progress.filename[0])
    {
        front_intro();
        w_u32(0x800BD370, 0);
    }
    else
        w_u32(0x800BD370, 1);
    chapter = (sint16)campaign_progress.current.chapter;
    if (chapter >= 91)
    {
        movie_path = r_u32(0x800B71F4 + (uint32)chapter * 4);
        front_play_movie_with_sound_reset((const char *)psx_addr(movie_path, 16), 30);
        VSync(0);
        SetDispMask(0);
        chapter = (sint16)campaign_progress.current.chapter;
        w_u8(0x80010F02 + (uint32)chapter, 1);
    }
    front_initialize_display();
    front_initialize_screens();
    first = r_u32(0x800F3158);
    second = ((uint32)campaign_progress.current.chapter | ((uint32)campaign_progress.current.mission << 16));
    front_flow.selected_screen = (uint16)(first);
    if (!second || (sint16)campaign_progress.current.chapter == 90)
    {
        campaign_progress.next.chapter = (uint16)(0);
        campaign_progress.current.chapter = (uint16)(0);
        campaign_progress.checkpoint.chapter = (uint16)(1);
        campaign_progress.checkpoint.mission = (uint16)(1);
        campaign_progress.next.mission = (uint16)(1);
        campaign_progress.current.mission = (uint16)(1);
    }
    if ((sint16)campaign_progress.current.chapter >= 91)
    {
        front_snapshot_settings();
        campaign_progress.filename[0] = 0;
        w_u32(0x800F3150, 1);
    }
    else
    {
        chapter = (sint16)campaign_progress.next.chapter;
        selected = (sint16)campaign_progress.next.mission;
        sprintf(path, "%d_%d.CW", chapter, selected);
        if (resource_exists(path) == 1)
        {
            strcpy(campaign_progress.filename, path);
            first = campaign_progress.next.chapter;
            second = campaign_progress.next.mission;
            campaign_progress.current.chapter = (uint16)(first);
            campaign_progress.current.mission = (uint16)(second);
        }
        else
        {
            strcpy(campaign_progress.filename, "1_1.CW");
            campaign_progress.next.chapter = (uint16)(1);
            campaign_progress.current.chapter = (uint16)(1);
            campaign_progress.next.mission = (uint16)(1);
            campaign_progress.current.mission = (uint16)(1);
        }
    }
    front_flow.running = (uint8)(1);
    front_initialize_layers();
    front_configure_layer(0, 0, 0xA9);
    front_configure_layer(1, 3, 0xA8);
    stream_init();
    w_u32(0x800F3080, 1);
    front_flow.screen_changed = (uint16)(1);
    front_flow.navigation_enabled = (uint16)(1);
    front_flow.accept_enabled = (uint16)(1);
    front_flow.transition_pending = (uint16)(1);
    rectangle.x = 424;
    rectangle.y = 42;
    rectangle.w = 194;
    front_timing.frame_counter = (uint32)(0);
    front_flow.menu_transition = (uint16)(0);
    rectangle.h = 38;
    panel = front_create_text_panel(&rectangle, 0, 0x505060);
    front_text_panel = (FRONT_TEXT_PANEL *)(panel);
    front_flow.init_reserved = (uint16)(0);
    first = VSync(-1);
    second = video_standard;
    front_timing.origin_counter = (uint32)(first);
    front_timing.elapsed_seconds = (uint32)(0);
    front_timing.field_rate = (uint16)(second ? 50 : 60);
    first = (uint32)sound_sample_handles[6];
    second = sound_control.default_flags;
    voice = sound_reserve_voice(first, 50, 15, 15, 256, second);
    first = (uint32)sound_sample_handles[6];
    second = sound_control.default_flags;
    sound_frontend.voice[0] = (uint32)(voice);
    voice = sound_reserve_voice(first, 50, 15, 15, 137, second);
    sound_frontend.voice[1] = (uint32)(voice);
    front_font.bank = 253;
    front_initialize_render_buffers(300, 2000);
    front_configure_background(8, 7);
    front_initialize_background();
    front_links.draw_panes = (FRONT_LINK *)(0);
    front_links.panes = (FRONT_LINK *)(0);
    front_flow.all_panes_closed = (uint16)(0);
    front_flow.closing = (uint16)(0);
    front_attract.idle_frames = (uint32)(0);
    front_flow.vsync_active = (uint32)(1);
    psx_bios_vsync_callback(front_vsync);
    disc_wait_stream();
    VSync(0);
    while (front_flow.running == 1)
    {
        if (r_u32(0x800F3150) == 1 && (sint16)front_flow.selected_screen == 26 && !r_u32(0x800BD424))
            front_flow.selected_screen = (uint16)(36);
        front_select_screen((sint16)front_flow.selected_screen);
        if (front_callbacks.has_enter == 1)
        {
            screen_callback = front_callbacks.enter;
            if (screen_callback == NULL)
                abort();
            if (screen_callback->action != NULL)
                screen_callback->action();
            else
                (void)screen_callback->value();
        }
        object = front_links.panes;
        while (object)
        {
            target = object->enter;
            if (target->action != NULL)
                target->action();
            else if (target->receiver_action != NULL)
                target->receiver_action(object);
            else
                (void)target->receiver_value(object);
            object = object->next_pane;
        }
        pointer = front_links.draw_panes;
        object = front_links.panes;
        screen_callback = front_callbacks.update;
        flags = front_callbacks.has_update;
        front_callbacks.has_previous_update = (uint8)(0);
        front_links.draw_panes = (FRONT_LINK *)(object);
        front_callbacks.previous_update = screen_callback;
        front_callbacks.has_previous_update = (uint8)(flags);
        ready = 0;
        if (pointer)
            front_free_screen_list(pointer);
        idle_frames = 0;
        game_frontend_menu_ready();
        front_flow.all_panes_closed = (uint16)(0);
        front_flow.closing = (uint16)(0);
        front_flow.vsync_active = (uint32)(0);
        do
        {
            if (idle_frames == 2)
            {
                screen_callback = front_callbacks.idle;
                if (screen_callback == NULL)
                    abort();
                if (screen_callback->action != NULL)
                    screen_callback->action();
                else
                    (void)screen_callback->value();
            }
            if (!(sint16)front_flow.closing && front_flow.running == 1 && ready == 1 && front_callbacks.has_idle)
            {
                if (idle_frames < 2)
                    ++idle_frames;
            }
            else
                idle_frames = 0;
            first = VSync(-1);
            front_timing.frame_counter = (uint32)(first);
            VSync(0);
            ResetGraph(1);
            PutDrawEnv((DRAWENV *)psx_addr(0x800FB878, sizeof(DRAWENV)));
            front_swap_render_buffers();
            front_update_screen();
            front_font.bank = 253;
            if (stream_control.device_status != 12)
            {
                sound_stop_voice(sound_frontend.voice[0]);
                sound_tick();
                sound_stop_voice(sound_frontend.voice[1]);
                sound_tick();
                disc_prompt();
                first = (uint32)sound_sample_handles[6];
                second = sound_control.default_flags;
                voice = sound_reserve_voice(first, 50, 15, 15, 256, second);
                first = (uint32)sound_sample_handles[6];
                second = sound_control.default_flags;
                sound_frontend.voice[0] = (uint32)(voice);
                voice = sound_reserve_voice(first, 50, 15, 15, 137, second);
                sound_frontend.voice[1] = (uint32)(voice);
            }
            front_render_begin();
            front_draw_text_panel(front_text_panel);
            front_font.bank = 0;
            object = front_links.draw_panes;
            if (object)
                front_draw_screen_list(object);
            front_draw_background();
            if (!(sint16)front_flow.closing && stream_control.device_status == 12)
            {
                object = front_links.draw_panes;
                ready = 1;
                while (object)
                {
                    if ((sint16)object->phase == 1)
                        ready = 0;
                    object = object->next_pane;
                }
                if (ready == 1)
                {
                    next_screen = front_next_screen();
                    if ((sint16)next_screen != -1)
                    {
                        front_flow.selected_screen = (uint16)(next_screen);
                        front_flow.closing = (uint16)(1);
                    }
                }
            }
            if (front_callbacks.has_update == 1)
            {
                screen_callback = front_callbacks.update;
                if (screen_callback == NULL)
                    abort();
                if (screen_callback->action != NULL)
                    screen_callback->action();
                else
                    (void)screen_callback->value();
            }
            if ((sint16)front_flow.closing == 1 || !front_flow.running)
                front_flow.all_panes_closed = (uint16)(1);
            object = front_links.draw_panes;
            while (object)
            {
                target = object->update;
                if (target->action != NULL)
                target->action();
            else if (target->receiver_action != NULL)
                target->receiver_action(object);
            else
                (void)target->receiver_value(object);
                if ((sint16)object->phase != 2)
                    front_flow.all_panes_closed = (uint16)(0);
                object = object->next_pane;
            }
            old_buttons = frame_buttons.held;
            frame_buttons.previous = old_buttons;
            buttons = pad_update(0);
            old_buttons = frame_buttons.previous;
            controller = stream_control.device_status;
            frame_buttons.held = buttons;
            frame_buttons.pressed = (buttons ^ old_buttons) & buttons;
            if (controller != 12)
            {
                frame_buttons.held = 0;
                frame_buttons.pressed = 0;
            }
        } while (!(sint16)front_flow.all_panes_closed);
        flags = front_callbacks.has_leave;
        front_flow.vsync_active = (uint32)(1);
        if (flags == 1)
        {
            screen_callback = front_callbacks.leave;
            if (screen_callback == NULL)
                abort();
            if (screen_callback->action != NULL)
                screen_callback->action();
            else
                (void)screen_callback->value();
        }
        object = front_links.panes;
        while (object)
        {
            target = object->leave;
            if (target->action != NULL)
                target->action();
            else if (target->receiver_action != NULL)
                target->receiver_action(object);
            else
                (void)target->receiver_value(object);
            object = object->next_pane;
        }
        game_autosave();
        if (!(sint16)front_flow.selected_screen && front_flow.attract_requested)
        {
            selected = (sint32)front_attract.cycle;
            if (selected == 4)
            {
                front_play_intro_from_menu();
                campaign_progress.filename[0] = 0;
                campaign_progress.current.chapter = (uint16)(1);
                campaign_progress.current.mission = (uint16)(1);
            }
            else if (selected == 3)
            {
                front_flow.result = (uint32)(7);
                mission_options.loading_model = 0;
                mission_options.loading_variant = 0;
                front_flow.running = (uint8)(0);
            }
            else
            {
                first = front_attract.demo_index + 1;
                mission_options.loading_model = 0;
                mission_options.loading_variant = 0;
                front_flow.running = (uint8)(0);
                front_flow.result = (uint32)(6);
                cycle = (sint32)first % 5;
                front_attract.demo_index = (uint32)(cycle);
                demo_input.selection = cycle;
            }
            first = front_attract.cycle;
            front_flow.attract_requested = (uint32)(0);
            front_attract.idle_frames = (uint32)(0);
            if (first)
                front_attract.cycle = (uint32)(first + 1);
            if ((sint32)front_attract.cycle >= 5)
                front_attract.cycle = (uint32)(1);
            mission_options.demo_from_menu = 0;
        }
    }
    front_close_display();
    front_free_screen_list(front_links.panes);
    front_close_background();
    front_close_render_buffers();
    front_free_text_panel(front_text_panel);
    allocation = r_u32(0x800F708C);
    source_a = r_u32(0x800FB0E8);
    source_b = r_u32(0x800FB0E8);
    for (offset = 0; offset < 24; offset += 12)
    {
        for (index = 0; index < 3; ++index)
            words[index] = r_u32(source_a + 0x1B8 + offset + index * 4);
        for (index = 0; index < 3; ++index)
            w_u32(0x800105B8 + offset + index * 4, words[index]);
    }
    for (offset = 0; offset < 24; offset += 12)
    {
        for (index = 0; index < 3; ++index)
            words[index] = r_u32(source_b + 0x158 + offset + index * 4);
        for (index = 0; index < 3; ++index)
            w_u32(0x800105A0 + offset + index * 4, words[index]);
    }
    heap_free(allocation);
    allocation = r_u32(0x800FB0E8);
    if (allocation != r_u32(0x800F708C))
        heap_free(allocation);
    stream_stop();
    stream_cancel_current();
    for (index = 0; index < 20; ++index)
        VSync(0);
    VSync(0);
    VSync(0);
    psx_bios_vsync_callback(NULL);
    sound_stop_voice(sound_frontend.voice[0]);
    sound_tick();
    sound_stop_voice(sound_frontend.voice[1]);
    sound_tick();
    sound_tick();
    sound_tick();
    stream_control.check_cd_status = (uint32)(0);
}

void front_initialize_layers(void)
{
    FUNCTION_MARKER(0x800B25D0, "FRONT.OVL");
    front_hints.color.bytes[2] = (uint8)(128);
    front_hints.color.bytes[1] = (uint8)(128);
    front_hints.color.bytes[0] = (uint8)(128);
    front_hints.duration = (uint32)(15);
    front_hints.layers[1].texture = (uint32)(0);
    front_hints.layers[0].texture = (uint32)(0);
    front_hints.layers[0].color.bytes[2] = (uint8)(0);
    front_hints.layers[0].color.bytes[1] = (uint8)(0);
    front_hints.layers[0].color.bytes[0] = (uint8)(0);
    front_hints.layers[1].color.bytes[2] = (uint8)(0);
    front_hints.layers[1].color.bytes[1] = (uint8)(0);
    front_hints.layers[1].color.bytes[0] = (uint8)(0);
    front_hints.layers[0].fade = (uint32)(0);
    front_hints.layers[1].fade = (uint32)(0);
    front_hints.layers[1].mode = (uint32)(0);
    front_hints.layers[0].mode = (uint32)(0);
    front_hints.layers[1].text_x = (uint32)(0);
    front_hints.layers[0].text_x = (uint32)(0);
    front_hints.labels = front_hint_label_text;
    return;
}

uint32 front_configure_layer(uint32 layer, uint32 mode, uint32 value)
{
    uint32 offset = layer ? 1 : 0;
    uint32 previous, current;
    FUNCTION_MARKER(0x800B2680, "FRONT.OVL");
    previous = front_hints.layers[offset].mode;
    if (previous != 0xFFFFFFFF)
        front_hints.layers[offset].saved_mode = (uint32)(previous);
    current = front_hints.layers[offset].texture;
    if (value != current)
        front_hints.layers[offset].requested_texture = (uint32)(value);
    if (previous == mode)
        front_hints.layers[offset].mode = (uint32)(mode);
    front_hints.layers[offset].requested_mode = (uint32)(mode);
    return current;
}

void front_free_screen_list(FRONT_LINK *list)
{
    uint32 type = 28;
    uint32 kind;
    FRONT_LINK *next, *old;
    FUNCTION_MARKER(0x8008D418, "FRONT.OVL");
    while (list)
    {
        kind = (uint32)(sint32)(sint16)(type - 19);
        switch (kind)
        {
        case 0:
        case 2:
        case 5:
        case 6:
        case 9:
        case 11:
            old = list;
            type = list->next_type;
            next = list->next;
            free(old);
            list = next;
            break;
        default:
            diagnostic_report(100, 0x80086668, 0);
            break;
        }
    }
}

void front_initialize_screens(void)
{
    uint32 index;
    FUNCTION_MARKER(0x8008D4C0, "FRONT.OVL");
    for (index = 0; index < 44; ++index)
        front_menu.screen_action[43 - index] = (uint16)(31);
}

void front_render_begin(void)
{
    uint32 pal, channel, offset, texture, pending, mode, requested;
    const char *const *table;
    uint32 fade, step, component, intensity, product, colors[3], rgba;
    uint32 x, width;
    const char *pointer;
    sint32 denominator, half_width, label_y, sprite_y;
    uint32 changed;
    FUNCTION_MARKER(0x800B2748, "FRONT.OVL");
    pal = video_standard;
    front_hints.labels = front_hint_label_text;
    sprite_y = pal == 1 ? 453 : 421;
    label_y = pal == 1 ? 448 : 416;
    fade = front_hints.layers[0].fade;
    front_font.bank = 83;
    for (channel = 0; channel < 2; ++channel)
    {
        offset = channel;
        if (channel)
            fade = front_hints.layers[1].fade;
        if (!fade)
        {
            texture = front_hints.layers[offset].requested_texture;
            mode = front_hints.layers[offset].requested_mode;
            front_hints.layers[offset].texture = (uint32)(texture);
            front_hints.layers[offset].mode = (uint32)(mode);
            if ((sint32)mode >= 0)
            {
                table = front_hints.labels;
                pointer = table[mode];
                width = front_text_width_native(pointer);
                half_width = (sint32)width / 2;
                front_hints.layers[offset].text_x = (uint32)((channel ? 459u : 351u) - (uint32)half_width);
            }
        }
        texture = front_hints.layers[offset].texture;
        pending = front_hints.layers[offset].requested_texture;
        changed = texture != pending;
        if (!changed)
        {
            mode = front_hints.layers[offset].mode;
            requested = front_hints.layers[offset].requested_mode;
            changed = mode != requested;
            if (!changed)
                changed = front_hints.labels != front_hint_label_text;
        }
        if (changed)
        {
            fade = front_hints.layers[offset].fade;
            intensity = front_hints.color.bytes[0];
            step = fade - 1;
            product = step * intensity;
            denominator = (sint32)front_hints.duration;
            if (!denominator || (denominator == -1 && product == 0x80000000))
                abort();
            colors[0] = (sint32)product / denominator;
            for (component = 1; component < 3; ++component)
            {
                intensity = front_hints.color.bytes[component];
                product = step * intensity;
                if (!denominator || (denominator == -1 && product == 0x80000000))
                    abort();
                colors[component] = (sint32)product / denominator;
            }
            front_hints.layers[offset].fade = (uint32)(step);
            front_hints.layers[offset].color.bytes[0] = (uint8)(colors[0]);
            front_hints.layers[offset].color.bytes[1] = (uint8)(colors[1]);
            front_hints.layers[offset].color.bytes[2] = (uint8)(colors[2]);
        }
        else
        {
            fade = front_hints.layers[offset].fade;
            denominator = (sint32)front_hints.duration;
            if ((sint32)fade < denominator && texture != 0xFFFFFFFF && mode != 0xFFFFFFFF)
            {
                step = fade + 1;
                for (component = 0; component < 3; ++component)
                {
                    intensity = front_hints.color.bytes[component];
                    product = step * intensity;
                    if (!denominator || (denominator == -1 && product == 0x80000000))
                        abort();
                    colors[component] = (sint32)product / denominator;
                }
                front_hints.layers[offset].fade = (uint32)(step);
                front_hints.layers[offset].color.bytes[0] = (uint8)(colors[0]);
                front_hints.layers[offset].color.bytes[1] = (uint8)(colors[1]);
                front_hints.layers[offset].color.bytes[2] = (uint8)(colors[2]);
            }
        }
    }
    for (channel = 0; channel < 2; ++channel)
    {
        offset = channel;
        texture = front_hints.layers[offset].texture;
        if (texture != 0xFFFFFFFF)
        {
            rgba = front_hints.layers[offset].color.bytes[0];
            rgba |= (uint32)front_hints.layers[offset].color.bytes[1] << 8;
            rgba |= (uint32)front_hints.layers[offset].color.bytes[2] << 16;
            rgba |= (uint32)front_hints.layers[offset].color.bytes[3] << 24;
            front_draw_sprite(texture, channel ? 517 : 292, sprite_y, rgba);
        }
        mode = front_hints.layers[offset].mode;
        if (mode != 0xFFFFFFFF)
        {
            x = front_hints.layers[offset].text_x;
            table = front_hints.labels;
            rgba = front_hints.layers[offset].color.word;
            pointer = table[mode];
            front_draw_colored_text_native(pointer, x, label_y, rgba);
        }
    }
}

typedef struct FRONT_MOVIE_PATH
{
    const char *original_name;
    const char *runtime_path;
} FRONT_MOVIE_PATH;

static const FRONT_MOVIE_PATH front_movie_paths[] = {
    {"ACT/ACT1.STR", "DATA/1/ACT/ACT1.STR"},
    {"ACT/ACT10.STR", "DATA/2/ACT/ACT10.STR"},
    {"ACT/ACT11.STR", "DATA/2/ACT/ACT11.STR"},
    {"ACT/ACT12.STR", "DATA/2/ACT/ACT12.STR"},
    {"ACT/ACT13.STR", "DATA/2/ACT/ACT13.STR"},
    {"ACT/ACT14.STR", "DATA/2/ACT/ACT14.STR"},
    {"ACT/ACT15.STR", "DATA/2/ACT/ACT15.STR"},
    {"ACT/ACT16.STR", "DATA/2/ACT/ACT16.STR"},
    {"ACT/ACT17.STR", "DATA/2/ACT/ACT17.STR"},
    {"ACT/ACT18.STR", "DATA/2/ACT/ACT18.STR"},
    {"ACT/ACT2.STR", "DATA/1/ACT/ACT2.STR"},
    {"ACT/ACT3.STR", "DATA/1/ACT/ACT3.STR"},
    {"ACT/ACT4.STR", "DATA/1/ACT/ACT4.STR"},
    {"ACT/ACT5.STR", "DATA/1/ACT/ACT5.STR"},
    {"ACT/ACT6.STR", "DATA/1/ACT/ACT6.STR"},
    {"ACT/ACT7.STR", "DATA/1/ACT/ACT7.STR"},
    {"ACT/ACT8.STR", "DATA/1/ACT/ACT8.STR"},
    {"ACT/ACT9.STR", "DATA/2/ACT/ACT9.STR"},
    {"END/END1.STR", "DATA/1/END/END1.STR"},
    {"END/END2.STR", "DATA/2/END/END2.STR"},
    {"END/END3.STR", "DATA/2/END/END3.STR"},
    {"END/END4.STR", "DATA/2/END/END4.STR"},
    {"END/END5.STR", "DATA/2/END/END5.STR"},
    {"END/END6.STR", "DATA/2/END/END6.STR"},
    {"INTRO.STR", "DATA/1/INTRO.STR"},
    {"LOGO.STR", "DATA/1/LOGO.STR"},
};

const char *game_movie_resolve_path(const char *path)
{
    char name[64];
    size_t length, index;
    if (path == NULL)
        return NULL;
    while (*path == '/' || *path == '\\')
        ++path;
    length = strcspn(path, ";");
    if (length == 0 || length >= sizeof(name))
        return NULL;
    if (path[length] != 0 && strcmp(path + length, ";1") != 0)
        return NULL;
    for (index = 0; index < length; ++index)
        name[index] = path[index] == '\\' ? '/' : path[index];
    name[length] = 0;
    for (index = 0; index < sizeof(front_movie_paths) / sizeof(front_movie_paths[0]); ++index)
        if (strcmp(name, front_movie_paths[index].original_name) == 0)
            return front_movie_paths[index].runtime_path;
    return NULL;
}

static void front_movie_build_presentation(XportFmvPresentation *presentation)
{
    memset(presentation, 0, sizeof(*presentation));
    presentation->width = 320;
    presentation->height = 240;
    presentation->video_y = 24 + (video_standard != 0 ? 8 : 4);
    presentation->screen_x = (sint16)(uint32)video_origin.x;
    presentation->screen_y = (sint16)(uint32)video_origin.y;
}

typedef struct FRONT_MOVIE_PRESERVED_PAGES
{
    uint32 *pixels;
    uint32 restored;
} FRONT_MOVIE_PRESERVED_PAGES;

static sint32 front_movie_save_pages(FRONT_MOVIE_PRESERVED_PAGES *state, uint32 *pixels)
{
    PSX_RECT rectangle = {0, 0, 480, 496};
    state->pixels = pixels;
    state->restored = 0;
    return StoreImage(&rectangle, pixels) == 0;
}

static sint32 front_movie_restore_background(void *context, uint32 source_number)
{
    FRONT_MOVIE_PRESERVED_PAGES *state = (FRONT_MOVIE_PRESERVED_PAGES *)context;
    PSX_RECT rectangle = {0, 0, 480, 240};
    if (state->restored != 0)
        return 1;
    if (LoadImagePSX(&rectangle, state->pixels) < 0)
        return 0;
    rectangle.y = 240;
    if (LoadImagePSX(&rectangle, state->pixels + 256 * 240) < 0)
        return 0;
    state->restored = 1;
    return 1;
}

static sint32 front_movie_restore_page_layout(FRONT_MOVIE_PRESERVED_PAGES *state)
{
    PSX_RECT rectangle = {0, 0, 480, 240};
    if (state->restored == 0)
        return 1;
    if (StoreImage(&rectangle, state->pixels) < 0)
        return 0;
    rectangle.y = 240;
    if (StoreImage(&rectangle, state->pixels + 256 * 240) < 0)
        return 0;
    rectangle.y = 0;
    if (LoadImagePSX(&rectangle, state->pixels) < 0)
        return 0;
    rectangle.y = 256;
    if (LoadImagePSX(&rectangle, state->pixels + 256 * 240) < 0)
        return 0;
    rectangle.y = 240;
    rectangle.h = 16;
    return LoadImagePSX(&rectangle, state->pixels + 240 * 240) == 0;
}

static void front_movie_clear_after_playback(uint32 height)
{
    PSX_RECT rectangle;
    SetDispMask(0);
    rectangle.x = 0;
    rectangle.y = 0;
    rectangle.w = 640;
    rectangle.h = 256;
    ClearImage(&rectangle, 0, 0, 0);
    DrawSync(0);
    rectangle.x = 0;
    rectangle.y = 256;
    rectangle.w = 640;
    rectangle.h = (sint16)height;
    ClearImage(&rectangle, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
}

typedef struct FRONT_MOVIE_CONTEXT
{
    FRONT_MOVIE_PRESERVED_PAGES pages;
    DISPENV last_display;
    uint32 presented;
    uint32 source_started;
} FRONT_MOVIE_CONTEXT;

static sint32 front_movie_source_frame(void *context, uint32 source_number)
{
    FRONT_MOVIE_CONTEXT *state = (FRONT_MOVIE_CONTEXT *)context;
    if (state->pages.pixels != NULL && !front_movie_restore_background(&state->pages, source_number))
        return 0;
    if (state->source_started == 0) {
        w_u32(0x80113204, VSync(-1));
        state->source_started = 1;
    }
    w_u16(0x80113298, source_number);
    return 1;
}

static sint32 front_movie_capture_display(void *context)
{
    FRONT_MOVIE_CONTEXT *state = (FRONT_MOVIE_CONTEXT *)context;
    if (xport_fmv_ready()) {
        if (!gpu_get_display_env(&state->last_display))
            return 0;
        state->presented = 1;
    }
    return 1;
}

static sint32 front_movie_finish(void *context, uint32 step)
{
    return front_movie_capture_display(context) ? 0 : -1;
}

uint32 front_play_movie(const char *path)
{
    FRONT_MOVIE_CONTEXT state;
    XportFmvPresentation presentation;
    const char *runtime_path = game_movie_resolve_path(path);
    uint32 clear_height = video_standard != 0 ? 256 : 224;
    uint32 final_frame;
    sint32 limit, result;
    if (runtime_path == NULL)
        return 0;
    memset(&state, 0, sizeof(state));
    front_set_movie_limit(path);
    limit = r_s16(0x8011329A);
    final_frame = limit < 0 ? 1 : (uint32)limit + 1;
    w_u16(0x8010CDA8, 1);
    w_u32(0x8010DA6C, 0);
    w_u16(0x80113298, 0);
    front_movie_build_presentation(&presentation);
    presentation.context = &state;
    presentation.frame = front_movie_source_frame;
    presentation.tick = front_movie_capture_display;
    presentation.finish = front_movie_finish;
    presentation.controllers = 1;
    presentation.skip_buttons = PADstart | PADRdown;
    if (r_u8(0x800FB93C) == 0) {
        state.pages.pixels = (uint32 *)malloc(119040 * sizeof(uint32));
        if (state.pages.pixels == NULL)
            return 0;
        DrawSync(0);
        if (!front_movie_save_pages(&state.pages, state.pages.pixels)) {
            free(state.pages.pixels);
            return 0;
        }
    }
    result = xport_fmv_play_presented(runtime_path, final_frame, 0, &presentation);
    if (!game_mount_stream_source())
        result = -1;
    if (state.pages.pixels != NULL) {
        if (!front_movie_restore_page_layout(&state.pages))
            result = -1;
        free(state.pages.pixels);
    }
    if (state.presented != 0) {
        if (state.last_display.disp.y == 240)
            state.last_display.disp.y = 256;
        PutDispEnv(&state.last_display);
        SetDispMask(1);
    }
    if (r_u8(0x800FB93C) != 0 && state.source_started != 0)
        front_movie_clear_after_playback(clear_height);
    if (result < 0)
        return 0;
    w_u32(0x8010DA6C, result == 2 ? 2 : 1);
    return 1;
}
