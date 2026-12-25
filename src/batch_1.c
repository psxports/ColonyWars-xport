#include <string.h>
#include <errno.h>

#include "game_functions.h"
#include "native_dispatch.h"

sint32 heap_init(void)
{
    uint32 base;
    uint32 header;
    FUNCTION_MARKER(0x80029B54, "SLUS_005.43");
    base = r_u32(0x80031154);
    header = ((0x801FF5F8 - base) & 0xFFFFFFFC) | 1;
    w_u32(0x80040F4C, base);
    w_u32(base, header);
    w_u32(base + (header & 0xFFFFFFFC) + 4, 0xFFFFFFFE);
    return -2;
}

uint32 heap_free_bytes(void)
{
    uint32 block;
    uint32 header;
    uint32 total = 0;
    FUNCTION_MARKER(0x80029E00, "SLUS_005.43");
    block = r_u32(0x80040F4C);
    header = r_u32(block);
    while ((sint32)header > 0)
    {
        if (header & 1)
            total = total - 1 + header;
        block += (header & 0xFFFFFFFC) + 4;
        header = r_u32(block);
    }
    return total;
}

uint32 heap_alloc_front(uint32 size)
{
    uint32 best = 0;
    sint32 best_header = 0x7FFFFFFF;
    uint32 block;
    uint32 header;
    uint32 needed;
    FUNCTION_MARKER(0x80029C40, "SLUS_005.43");
    size = (size + 3) & 0xFFFFFFFC;
    block = r_u32(0x80040F4C);
    needed = size + 1;
    w_u32(0x800313B4, r_u32(0x800313B4) + 1);
    for (;;)
    {
        header = r_u32(block);
        if ((sint32)header <= 0)
            break;
        if (header & 1)
        {
            if (header == needed)
            {
                w_u32(block, size);
                return block + 4;
            }
            if ((sint32)needed < (sint32)header && (sint32)header < best_header)
            {
                best = block;
                best_header = (sint32)header;
            }
        }
        block += (header & 0xFFFFFFFC) + 4;
    }
    if (best)
    {
        w_u32(best, size);
        w_u32(best + size + 4, (uint32)best_header - size - 4);
        return best + 4;
    }
    heap_report_failure(0);
    return 0;
}

uint32 heap_alloc_back(uint32 size)
{
    uint32 best = 0;
    sint32 best_header = 0x7FFFFFFF;
    uint32 block;
    uint32 header;
    uint32 needed;
    uint32 remainder;
    FUNCTION_MARKER(0x80029D1C, "SLUS_005.43");
    size = (size + 3) & 0xFFFFFFFC;
    block = r_u32(0x80040F4C);
    needed = size + 1;
    w_u32(0x800313B4, r_u32(0x800313B4) + 1);
    for (;;)
    {
        header = r_u32(block);
        if ((sint32)header <= 0)
            break;
        if (header & 1)
        {
            if (header == needed)
            {
                w_u32(block, size);
                return block + 4;
            }
            if ((sint32)needed < (sint32)header && (sint32)header < best_header)
            {
                best = block;
                best_header = (sint32)header;
            }
        }
        block += (header & 0xFFFFFFFC) + 4;
    }
    if (best)
    {
        remainder = (uint32)best_header - size - 4;
        w_u32(best, remainder);
        block = best + (remainder & 0xFFFFFFFC) + 4;
        w_u32(block, size);
        return block + 4;
    }
    heap_report_failure(0);
    return 0;
}

void heap_free(uint32 address)
{
    uint32 prev = 0;
    uint32 block;
    uint32 header;
    FUNCTION_MARKER(0x80029B9C, "SLUS_005.43");
    if (!address)
        return;
    w_u32(address - 4, r_u32(address - 4) | 1);
    block = r_u32(0x80040F4C);
    w_u32(0x800313B4, r_u32(0x800313B4) - 1);
    header = r_u32(block);
    while ((sint32)header > 0)
    {
        if (header & 1)
        {
            if (prev)
            {
                header += r_u32(prev) + 3;
                block = prev;
                w_u32(prev, header);
            }
            else
                prev = block;
        }
        else
            prev = 0;
        block += (header & 0xFFFFFFFC) + 4;
        header = r_u32(block);
    }
}

void heap_report_failure(uint32 size)
{
    FUNCTION_MARKER(0x80029B18, "SLUS_005.43");
    if (size + 1 < 2)
        diagnostic_report(200, 0x80011E6C, 0x80011E80);
}

void diagnostic_report(uint32 code, intptr message, intptr detail)
{
    FUNCTION_MARKER(0x8001F9A4, "SLUS_005.43");
    /* Original release body only spills arguments and returns */
}

uint32 data_swap_endian(uint32 value)
{
    FUNCTION_MARKER(0x80026500, "SLUS_005.43");
    return (value >> 24) | ((value >> 8) & 0xFF00) |
        ((value & 0xFF00) << 8) | (value << 24);
}

uint32 game_init_defaults(void)
{
    uint32 result;
    FUNCTION_MARKER(0x80010030, "SLUS_005.43");
    campaign_progress.current.chapter = (uint16)(0);
    campaign_progress.next.chapter = (uint16)(0);
    campaign_progress.current.mission = (uint16)(0);
    campaign_progress.next.mission = (uint16)(0);
    campaign_progress.checkpoint.chapter = (uint16)(0);
    campaign_progress.checkpoint.mission = (uint16)(0);
    campaign_progress.filename[0] = 0;
    scene_files.texture_page = "ONE.BOT";
    scene_files.texture_info = "ONE.INF";
    scene_files.object_list = "OBJECTS.ZER";
    scene_files.intro_pending = 1;

    result = video_standard;
    video_saved_origin[VIDEO_PAL].x = (sint32)(8);
    video_saved_origin[VIDEO_PAL].y = (sint32)(20);
    video_saved_origin[VIDEO_NTSC].x = (sint32)(0);
    video_saved_origin[VIDEO_NTSC].y = (sint32)(0);
    if (result)
    {
        video_origin.x = (sint32)(8);
        video_origin.y = (sint32)(20);
    }
    else
    {
        video_origin.x = (sint32)(0);
        video_origin.y = (sint32)(0);
    }
    language_index = (uint32)(0);
    return result;
}

sint32 game_init_services(void)
{
    FUNCTION_MARKER(0x8001F440, "SLUS_005.43");
    ResetCallback();
    InitGeom();
    CdInit();
    game_init_defaults();
    return heap_init();
}

uint32 resource_load_file(const char *name)
{
    FUNCTION_MARKER(0x800216A4, "SLUS_005.43");
    return disc_load_file(name);
}

sint32 disc_check_lid(void)
{
    FUNCTION_MARKER(0x80028440, "SLUS_005.43");
    /* Extracted-file access has no physical drive lid */
    return 0;
}

sint32 disc_read_sectors(const CdlLOC *position, uint32 sectors, uint32 destination)
{
    sint32 done = 0;
    sint32 attempt;
    sint32 remaining;
    sint32 ticks;
    FUNCTION_MARKER(0x80020FD8, "SLUS_005.43");
    while (!done)
    {
        attempt = 0;
        while (!done && attempt < 15)
        {
            ticks = 0;
            if (CdControlB(2, (uint8 *)position, 0))
            {
                VSync(0);
                if (CdRead((sint32)sectors, (uint32 *)psx_addr(destination, (size_t)sectors * 2048), 128))
                {
                    VSync(0);
                    remaining = (sint32)sectors;
                    while ((uint32)remaining == sectors && ticks < 1750)
                    {
                        remaining = CdReadSync(1, 0);
                        ++ticks;
                        VSync(0);
                        if (ticks == 1750)
                        {
                            CdControlF(1, 0);
                            if (!(CdStatus() & 0x10))
                                ticks = 0;
                        }
                    }
                    if ((uint32)remaining < sectors)
                        ticks = 0;
                    while (remaining > 0 && ticks < 300)
                    {
                        remaining = CdReadSync(1, 0);
                        VSync(0);
                        if ((uint32)remaining == sectors)
                            ++ticks;
                    }
                    if (!remaining)
                        done = 1;
                }
            }
            if (!done)
                ++attempt;
        }
        if (!done)
            disc_read_error();
    }
    return done;
}

sint32 disc_read_error(void)
{
    FUNCTION_MARKER(0x80028C54, "SLUS_005.43");
    if (!disc_check_lid())
        stream_control.device_status = (uint32)(21);
    return disc_prompt();
}

sint32 overlay_run(sint32 (*entry)(void), uint32 allocation)
{
    sint16 result;
    FUNCTION_MARKER(0x8001F8BC, "SLUS_005.43");
    w_u32(0x8004EAB8, heap_free_bytes());
    w_u32(0x8004EAC0, r_u32(0x800313B4));
    result = (sint16)entry();
    w_u32(0x8004EABC, heap_free_bytes());
    w_u32(0x8004EAC4, r_u32(0x800313B4));
    heap_free(allocation);
    return result;
}

uint32 overlay_load(const char *name, sint32 load_scene)
{
    char path[32];
    uint32 free_before;
    uint32 count_before;
    uint32 allocation;
    FUNCTION_MARKER(0x8001F4DC, "SLUS_005.43");
    strcpy(path, name);
    strcat(path, ".OVL");
    free_before = heap_free_bytes();
    count_before = r_u32(0x800313B4);
    if (load_scene)
        level_load_callback((sint16)mission_options.loading_variant >= 9 ? 10 : 0);
    w_u32(0x8004EAC8, free_before - heap_free_bytes());
    w_u32(0x8004EACC, r_u32(0x800313B4) - count_before);
    allocation = resource_load_file(path);
    if (allocation != 0)
        game_select_native_overlay(name);
    return allocation;
}

char *resource_make_path(char *destination, const char *name)
{
    FUNCTION_MARKER(0x80020F5C, "SLUS_005.43");
    if (*name != '\\')
        *destination++ = '\\';
    return strcpy(destination, name);
}

sint32 table_clear_column(uint32 column)
{
    uint32 row;
    FUNCTION_MARKER(0x80030BF4, "SLUS_005.43");
    for (row = 0; row < 64; ++row)
        w_u16(0x80057B50 + row * 64 + column * 2, 255);
    return 0;
}

sint32 table_fill_rows(uint32 first, sint32 end, uint32 value, uint32 column)
{
    uint32 row_address;
    FUNCTION_MARKER(0x80030C28, "SLUS_005.43");
    if ((sint32)first >= end)
        return (sint32)(first << 6);
    row_address = 0x80057B50 + (first << 6);
    do
    {
        w_u16(row_address + column * 2, value);
        ++first;
        row_address += 64;
    } while ((sint32)first < end);
    return 0;
}

sint32 table_max_rows(uint32 first, sint32 count, uint32 column)
{
    uint32 row;
    sint32 maximum = 0;
    sint32 value;
    FUNCTION_MARKER(0x80030A30, "SLUS_005.43");
    for (row = 0; (sint32)row < count; ++row)
    {
        value = r_s16(0x80057B50 + ((first + row) << 6) + column * 2);
        if (maximum < value)
            maximum = value;
    }
    return maximum;
}

sint32 table_find_rows(sint32 count, sint32 height, sint32 column)
{
    uint32 row = 0;
    uint32 offset;
    uint32 span;
    sint32 ceiling = column < 16 ? 256 : 242;
    sint32 last = (sint32)(64 - (uint32)count);
    sint32 value;
    sint32 failed;
    FUNCTION_MARKER(0x80030968, "SLUS_005.43");
    if (last < 0)
        return -1;
    offset = (uint32)column * 2;
    for (;;)
    {
        value = r_s16(0x80057B50 + row * 64 + offset);
        if (ceiling - value >= height)
        {
            failed = 0;
            span = 0;
            while ((sint32)span < count)
            {
                value = r_s16(0x80057B50 + ((row + span) << 6) + offset);
                ++span;
                if (ceiling - value < height)
                {
                    failed = 1;
                    break;
                }
            }
            if (!failed)
                return (sint32)row;
        }
        ++row;
        if (last < (sint32)row)
            return -1;
    }
}

sint32 disc_wait_stream(void)
{
    FUNCTION_MARKER(0x80027764, "SLUS_005.43");
    CdDataCallback(NULL);
    CdReadyCallback(NULL);
    return game_mount_stream_source();
}

sint32 game_init_options(void)
{
    sint32 level;
    FUNCTION_MARKER(0x8001F9D0, "SLUS_005.43");
    player_defaults.weapon_defaults[0] = 1;
    audio_settings.music = (uint16)(24575);
    audio_settings.effects = (uint16)(191);
    audio_settings.voice = (uint16)(24575);
    display_options.chapter_movies = 1;
    display_options.messages = 1;
    audio_settings.output = (uint16)(2);
    display_options.view_mode = 0;
    campaign_stats.losses[0] = (uint32)(0);
    campaign_stats.losses[1] = (uint32)(0);
    campaign_stats.losses[2] = (uint32)(0);
    campaign_stats.losses[3] = (uint32)(0);
    campaign_stats.credited_losses[0] = (uint32)(0);
    campaign_stats.credited_losses[1] = (uint32)(0);
    campaign_stats.credited_losses[2] = (uint32)(0);
    campaign_stats.credited_losses[3] = (uint32)(0);
    campaign_stats.ejections = (uint32)(0);
    campaign_stats.ticks = (uint32)(0);
    campaign_stats.failure_streak = (uint16)(0);
    mission_options.loading_model = 0;
    campaign_clear_mission_flags();
    level = (sint16)audio_settings.effects;
    sound_set_level((uint32)level);
    return level;
}

uint32 render_alloc_buffers(void)
{
    uint32 buffer;
    uint32 owner;
    uint32 first;
    uint32 second;
    FUNCTION_MARKER(0x80021CF4, "SLUS_005.43");
    w_u32(0x80042170, 0x80035080);
    buffer = heap_alloc_back(0x32800);
    owner = r_u32(0x80042170);
    w_u32(owner + 0x45F0, buffer);
    first = r_u32(owner + 0x45F0);
    second = buffer + 0x19400;
    w_u32(owner + 0x8BE4, second);
    w_u32(first + 0x18FFC, 0x12345678);
    w_u32(r_u32(owner + 0x8BE4) + 0x18FFC, 0x12345678);
    return second;
}

void render_free_buffers(void)
{
    FUNCTION_MARKER(0x80021D80, "SLUS_005.43");
    heap_free(r_u32(r_u32(0x80042170) + 0x45F0));
}

sint32 matrix_set_identity(uint32 matrix)
{
    return matrix_set_identity_native((MATRIX *)psx_addr(matrix, 18u));
}

sint32 matrix_set_identity_native(MATRIX *matrix)
{
    FUNCTION_MARKER(0x8002C0CC, "SLUS_005.43");
    matrix->m[0][0] = 4096;
    matrix->m[1][0] = 0;
    matrix->m[2][0] = 0;
    matrix->m[0][1] = 0;
    matrix->m[1][1] = 4096;
    matrix->m[2][1] = 0;
    matrix->m[0][2] = 0;
    matrix->m[1][2] = 0;
    matrix->m[2][2] = 4096;
    return 4096;
}

void resource_free_bundle(uint32 bundle)
{
    FUNCTION_MARKER(0x8001577C, "SLUS_005.43");
    if (bundle)
    {
        heap_free(r_u32(bundle + 16));
        heap_free(r_u32(bundle));
        heap_free(r_u32(bundle + 8));
        heap_free(bundle);
    }
}

sint32 render_reset(void)
{
    FUNCTION_MARKER(0x8001F970, "SLUS_005.43");
    return ResetGraph(3);
}

sint32 table_column_empty(uint32 column)
{
    uint32 row;
    FUNCTION_MARKER(0x80030754, "SLUS_005.43");
    for (row = 0; row < 64; ++row)
        if (r_s16(0x80057B50 + row * 64 + column * 2))
            return 0;
    return 1;
}

uint32 tex_alloc_region(sint32 width, sint32 height)
{
    uint32 column;
    sint32 row;
    sint32 y;
    sint32 pages;
    sint32 i;
    FUNCTION_MARKER(0x80030794, "SLUS_005.43");
    if (width < 64)
    {
        for (column = 0; column < 32; ++column)
        {
            row = table_find_rows(width, height, (sint32)column);
            if (row != -1)
            {
                y = table_max_rows((uint32)row, width, column);
                table_fill_rows((uint32)row, (sint32)((uint32)row + (uint32)width), (uint32)y + (uint32)height, column);
                return ((uint32)row + ((column & 15) << 6)) |
                    (((uint32)y + ((column >> 4) << 8)) << 16);
            }
        }
        return 0xFFFFFFFF;
    }
    for (column = 0; column < 15; ++column)
    {
        if (table_column_empty(column) && table_column_empty(column + 1))
        {
            y = table_max_rows(0, width, column);
            table_fill_rows(0, width, (uint32)y + (uint32)height, column);
            return ((column & 15) << 6) | ((column / 16) << 16);
        }
    }
    column = 16;
    for (;;)
    {
        if (table_column_empty(column) && table_column_empty(column + 1))
            break;
        if (++column >= 31)
            return 0xFFFFFFFF;
    }
    pages = (sint32)((uint32)width + 63) >> 6;
    for (i = 0; i < pages; ++i)
        table_clear_column(column + (uint32)i);
    return ((column & 15) << 6) | ((column / 16) << 24);
}

sint32 tex_reset_regions(void)
{
    uint32 row;
    sint32 column;
    uint32 address;
    uint32 level;
    FUNCTION_MARKER(0x80030A94, "SLUS_005.43");
    w_u32(0x80031454, 0);
    for (row = 0; row < 64; ++row)
        for (column = 31; column >= 0; --column)
            w_u16(0x80057B50 + row * 64 + (uint32)column * 2, 0);
    address = 0x80042950;
    for (column = 32; column >= 0; --column)
    {
        w_u16(address, 512);
        address -= 2;
    }
    for (column = 0; column < 8; ++column)
    {
        table_clear_column(column);
        table_clear_column(column + 16);
    }
    table_clear_column(21);
    table_clear_column(22);
    table_clear_column(23);
    table_clear_column(24);
    table_clear_column(25);
    table_clear_column(26);
    if ((sint16)campaign_progress.current.chapter == 2)
        return table_clear_column(27);
    level = ((uint32)campaign_progress.current.chapter | ((uint32)campaign_progress.current.mission << 16));
    switch (level)
    {
    case 0x10003:
    case 0x20003:
    case 0x40006:
    case 0x30007:
    case 0x10009:
    case 0x50009:
    case 0x4000B:
    case 0x1000D:
    case 0x20011:
        return table_clear_column(27);
    default:
        return 0x20011;
    }
}

uint32 overlay_load_resource(const char *name, sint32 load_scene)
{
    char path[32];
    uint32 sectors;
    uint32 size;
    uint32 loaded;
    uint32 allocation;
    uint32 free_before;
    uint32 count_before;
    FUNCTION_MARKER(0x8001F5F4, "SLUS_005.43");
    strcpy(path, name);
    strcat(path, ".OVL");
    size = resource_file_size(path);
    sectors = (uint32)((sint32)(size + 2047) / 2048);
    allocation = heap_alloc_front(sectors << 11);
    free_before = heap_free_bytes();
    count_before = r_u32(0x800313B4);
    if (load_scene)
        level_load_callback((sint16)mission_options.loading_variant >= 9 ? 10 : 0);
    w_u32(0x8004EAC8, free_before - heap_free_bytes());
    w_u32(0x8004EACC, r_u32(0x800313B4) - count_before);
    loaded = resource_read_file(path, allocation);
    if (loaded == size && loaded != 0)
        game_select_native_overlay(name);
    return allocation;
}

uint32 resource_read_file(const char *name, uint32 destination)
{
    FUNCTION_MARKER(0x800216EC, "SLUS_005.43");
    return resource_load_into(name, destination);
}

MATRIX *matrix_rotate_x(MATRIX *destination, MATRIX *source, uint32 angle)
{
    MATRIX rotation = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002BCC4, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos(angle);
    s = (sint16)rsin(angle);
    rotation.m[0][0] = 4096;
    rotation.m[0][1] = 0;
    rotation.m[0][2] = 0;
    rotation.m[1][0] = 0;
    rotation.m[1][1] = c;
    rotation.m[1][2] = -s;
    rotation.m[2][0] = 0;
    rotation.m[2][1] = s;
    rotation.m[2][2] = c;
    MulMatrix0(source, &rotation, destination);
    return destination;
}

MATRIX *matrix_rotate_y(MATRIX *destination, MATRIX *source, uint32 angle)
{
    MATRIX rotation = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002BE70, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos(angle);
    s = (sint16)rsin(angle);
    rotation.m[0][2] = -s;
    rotation.m[0][0] = c;
    rotation.m[0][1] = 0;
    rotation.m[1][0] = 0;
    rotation.m[1][1] = 4096;
    rotation.m[1][2] = 0;
    rotation.m[2][0] = s;
    rotation.m[2][1] = 0;
    rotation.m[2][2] = c;
    MulMatrix0(source, &rotation, destination);
    return destination;
}

MATRIX *matrix_rotate_z(MATRIX *destination, MATRIX *source, uint32 angle)
{
    MATRIX rotation = {0};
    sint16 c;
    sint16 s;
    FUNCTION_MARKER(0x8002BF88, "SLUS_005.43");
    angle &= 0xFFF;
    c = (sint16)rcos(angle);
    s = (sint16)rsin(angle);
    rotation.m[0][1] = s;
    rotation.m[1][0] = -s;
    rotation.m[0][0] = c;
    rotation.m[0][2] = 0;
    rotation.m[1][1] = c;
    rotation.m[1][2] = 0;
    rotation.m[2][0] = 0;
    rotation.m[2][1] = 0;
    rotation.m[2][2] = 4096;
    MulMatrix0(source, &rotation, destination);
    return destination;
}

uint32 render_set_clear_color(uint32 red, uint32 green, uint32 blue)
{
    uint32 base;
    FUNCTION_MARKER(0x80022A3C, "SLUS_005.43");
    base = scene_loading.active;
    if (base)
        return base;
    base = r_u32(0x80042170);
    w_u8(base + 25, red);
    base = r_u32(0x80042170);
    w_u8(base + 26, green);
    base = r_u32(0x80042170);
    w_u8(base + 27, blue);
    base = r_u32(0x80042170);
    w_u8(base + 17933, red);
    base = r_u32(0x80042170);
    w_u8(base + 17934, green);
    base = r_u32(0x80042170);
    w_u8(base + 17935, blue);
    return base;
}
