#include "game_functions.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

uint32 resource_load_front(const char *name)
{
    uint32 size;
    uint32 buffer;
    FUNCTION_MARKER(0x8001ED48, "SLUS_005.43");
    size = disc_file_size(name);
    buffer = heap_alloc_front(size);
    if (buffer)
        resource_load_into(name, buffer);
    return buffer;
}

sint32 disc_wait_valid(void)
{
    FUNCTION_MARKER(0x80028ADC, "SLUS_005.43");
    return game_validate_data_disc();
}



void overlay_check_heap(void)
{
    char detail[104];
    uint32 expected;
    uint32 before;
    uint32 loaded;
    uint32 allocations;
    uint32 after;
    FUNCTION_MARKER(0x8001F758, "SLUS_005.43");
    expected = r_u32(0x8004EAC4);
    expected += r_u32(0x8004EACC);
    before = r_u32(0x8004EAC0);
    if (before != expected)
    {
        before = r_u32(0x8004EAC0);
        allocations = r_u32(0x8004EACC);
        after = r_u32(0x8004EAC4);
        sprintf(detail, "\n%d", (sint32)(after - (before + allocations)));
        diagnostic_report(100, 0x80011B14, (intptr)detail);
        return;
    }
    before = r_u32(0x8004EAB8);
    loaded = r_u32(0x8004EAC8);
    allocations = r_u32(0x8004EACC);
    after = r_u32(0x8004EABC);
    if (after < before + loaded - (allocations << 2))
    {
        diagnostic_report(100, 0x80011B2C, 0);
        return;
    }
    before = r_u32(0x8004EAB8);
    loaded = r_u32(0x8004EAC8);
    allocations = r_u32(0x8004EACC);
    after = r_u32(0x8004EABC);
    if (before + loaded + (allocations << 2) < after)
        diagnostic_report(100, 0x80011B2C, 0);
}

void disc_set_event_result(uint32 result)
{
    FUNCTION_MARKER(0x8001FD04, "SLUS_005.43");
    w_u32(0x80031178, result);
}

uint32 disc_poll_event_result(void)
{
    FUNCTION_MARKER(0x8001FD14, "SLUS_005.43");
    if (TestEvent(r_s32(0x800428C4)))
        return r_u32(0x80031178);
    return 0;
}

uint32 disc_sector_position(uint32 sector, CdlLOC *position)
{
    uint32 minute;
    uint32 minute_tens;
    uint32 second;
    uint32 second_tens;
    uint32 frame;
    uint32 frame_tens;
    FUNCTION_MARKER(0x8001FE0C, "SLUS_005.43");
    sector += r_u32(0x8004068C);
    minute = sector / 4500;
    minute_tens = sector / 45000;
    second = (sector % 4500) / 75;
    second_tens = (sector % 4500) / 750;
    frame = sector % 75;
    frame_tens = frame / 10;
    position->track = 1;
    position->minute = (uint8)((minute_tens << 4) + minute - minute_tens * 10);
    position->second = (uint8)((second_tens << 4) + second - second_tens * 10);
    position->sector = (uint8)((frame_tens << 4) + frame - frame_tens * 10);
    return frame_tens * 10;
}

sint32 disc_read_pair(uint32 sector, uint32 destination)
{
    CdlLOC position;
    FUNCTION_MARKER(0x8001FF24, "SLUS_005.43");
    disc_sector_position(sector, &position);
    disc_set_event_result(0x1000);
    CdControlF(21, (uint8 *)&position);
    while (disc_poll_event_result() != 0x1000)
    {
    }
    CdRead(2, (uint32 *)psx_addr(destination, 4096), 128);
    return CdReadSync(0, 0);
}

uint32 disc_count_files(uint32 sector, uint32 buffer)
{
    uint32 cursor;
    uint32 count;
    uint32 total;
    uint32 window;
    uint32 limit;
    uint32 high;
    uint32 next;
    FUNCTION_MARKER(0x8001FF98, "SLUS_005.43");
    cursor = buffer;
    count = 0;
    total = 0;
    disc_read_pair(sector, buffer);
    window = 4096;
    high = r_u16(buffer + 12);
    limit = r_u16(buffer + 10) | (high << 16);
    for (;;)
    {
        if (!(r_u8(cursor + 25) & 2))
            ++count;
        cursor += r_u8(cursor);
        next = r_u8(cursor);
        total += next;
        if (total >= limit)
            break;
        if (cursor - buffer < 4096)
        {
            if (next)
                continue;
            if (window >= limit)
                break;
        }
        ++sector;
        disc_read_pair(sector, buffer);
        window += 4096;
    }
    return count;
}

uint32 disc_build_file_table(uint32 sector, uint32 buffer)
{
    uint32 cursor;
    uint32 count;
    uint32 table;
    uint32 entry;
    uint32 total;
    uint32 window;
    uint32 limit;
    uint32 high;
    uint32 low;
    uint32 length;
    uint32 next;
    FUNCTION_MARKER(0x8002009C, "SLUS_005.43");
    cursor = buffer;
    total = 0;
    count = disc_count_files(sector, buffer);
    table = heap_alloc_back((count - 1) * 24 + 28);
    if (!table)
        return 0;
    w_u32(table, count);
    disc_read_pair(sector, buffer);
    window = 4096;
    entry = table;
    high = r_u16(buffer + 12);
    limit = r_u16(buffer + 10) | (high << 16);
    for (;;)
    {
        if (!(r_u8(cursor + 25) & 2))
        {
            length = r_u8(cursor + 32);
            memcpy(psx_addr(entry + 4, length), psx_addr(cursor + 33, length), length);
            length = r_u8(cursor + 32);
            w_u8(entry + length + 5, 0);
            high = r_u16(cursor + 12);
            low = r_u16(cursor + 10);
            w_u32(entry + 20, low | (high << 16));
            high = r_u16(cursor + 4);
            low = r_u16(cursor + 2);
            w_u32(entry + 24, low | (high << 16));
            entry += 24;
        }
        cursor += r_u8(cursor);
        next = r_u8(cursor);
        total += next;
        if (total >= limit)
            break;
        if (cursor - buffer < 4096)
        {
            if (next)
                continue;
            if (window >= limit)
                break;
        }
        ++sector;
        disc_read_pair(sector, buffer);
        window += 4096;
    }
    return table;
}

uint32 disc_build_directory_tables(uint32 records, uint32 buffer)
{
    uint32 record;
    uint32 high;
    uint32 sector;
    uint32 length;
    uint16 parent;
    uint32 table;
    FUNCTION_MARKER(0x80020264, "SLUS_005.43");
    record = records + 4;
    while (record - records < r_u32(records))
    {
        high = r_u16(record + 4);
        sector = r_u16(record + 2) | (high << 16);
        length = r_u8(record);
        parent = r_u16(record + 6);
        if (!(record & 3))
        {
            w_u16(record, length);
            w_u16(record + 2, parent);
            table = disc_build_file_table(sector, buffer);
            w_u32(record + 4, table);
        }
        else
        {
            w_u16(record, length);
            table = disc_build_file_table(sector, buffer);
            w_u32(record + 2, table);
            w_u16(record + 6, parent);
        }
        record += length + 8;
        if (length & 1)
            ++record;
    }
    return 0;
}

sint32 disc_event_fatal(void)
{
    FUNCTION_MARKER(0x8001FDD4, "SLUS_005.43");
    diagnostic_report(666, 0x80011B44, (intptr)0x80011B4C);
    exit(-1);
}

void disc_init_events(void)
{
    sint32 handle;
    FUNCTION_MARKER(0x80020328, "SLUS_005.43");
    EnterCriticalSectionPSX();
    handle = OpenEvent(0xF0000003, 0x20, 0x2000, 0);
    w_u32(0x800428C4, (uint32)handle);
    handle = OpenEvent(0xF0000003, 0x8000, 0x1000, disc_event_fatal);
    w_u32(0x800520F8, (uint32)handle);
    EnableEvent(r_s32(0x800428C4));
    EnableEvent(r_s32(0x800520F8));
    ExitCriticalSection();
}

uint32 disc_toc_raw_ticks(uint32 position)
{
    uint32 second;
    uint32 frame;
    uint32 minute;
    FUNCTION_MARKER(0x800203B4, "SLUS_005.43");
    second = r_u8(position + 1);
    frame = r_u8(position + 2);
    minute = r_u8(position);
    return frame + second * 75 + minute * 4500;
}

sint32 disc_init_directory(sint32 toc_only)
{
    uint32 scratch;
    uint32 entry;
    uint32 index;
    uint32 value;
    uint32 lead;
    uint32 size;
    uint32 table;
    sint32 handle;
    sint32 sectors;
    sint32 slot;
    CdlLOC position;
    FUNCTION_MARKER(0x800203F8, "SLUS_005.43");
    scratch = heap_alloc_back(0x1060);
    EnterCriticalSectionPSX();
    handle = OpenEvent(0xF0000003, 0x20, 0x2000, 0);
    w_u32(0x800428C4, (uint32)handle);
    handle = OpenEvent(0xF0000003, 0x8000, 0x1000, disc_event_fatal);
    w_u32(0x800520F8, (uint32)handle);
    EnableEvent(r_s32(0x800428C4));
    entry = 0x800422B0;
    EnableEvent(r_s32(0x800520F8));
    ExitCriticalSection();
    CdGetToc2(1, (CdlLOC *)psx_addr(0x800422B0, 400));
    for (index = 0; index < 100; ++index)
    {
        if (!disc_toc_raw_ticks(entry))
        {
            value = r_u32(0x800422B0);
            w_u32(entry, value);
            break;
        }
        entry += 4;
    }
    if (toc_only)
        return 0;
    value = r_u8(0x800422B5);
    lead = ((value >> 4) * 10 + (value & 15)) * 75;
    value = r_u8(0x800422B6);
    lead += (value >> 4) * 10 + (value & 15);
    w_u32(0x8004068C, lead);
    disc_sector_position(16, &position);
    disc_set_event_result(0x1000);
    CdControlF(21, (uint8 *)&position);
    while (disc_poll_event_result() != 0x1000)
    {
    }
    CdRead(1, (uint32 *)psx_addr(scratch, 2048), 128);
    CdReadSync(0, 0);
    if (r_u8(scratch) != 1)
        return 0;
    size = r_u32(scratch + 132);
    table = heap_alloc_back(size + 4);
    w_u32(0x80031170, table);
    if (!table)
        return 0;
    w_u32(table, size);
    value = r_u32(scratch + 140);
    disc_sector_position(value, &position);
    disc_set_event_result(0x1001);
    CdControlF(21, (uint8 *)&position);
    while (disc_poll_event_result() != 0x1001)
    {
    }
    sectors = (sint32)((uint32)((sint32)size >> 11) + 1);
    CdRead(sectors, (uint32 *)psx_addr(scratch, sectors > 0 ? (size_t)sectors * 2048 : 0), 128);
    CdReadSync(0, 0);
    table = r_u32(0x80031170);
    memcpy(psx_addr(table + 4, size), psx_addr(scratch, size), size);
    table = r_u32(0x80031170);
    disc_build_directory_tables(table, scratch);
    w_u32(0x80031174, 0);
    for (slot = 240; slot >= 0; slot -= 16)
        w_u32(0x80040698 + (uint32)slot, 0);
    heap_free(scratch);
    return 1;
}

sint32 disc_find_directory(const char *name, uint32 parent, uint32 *directory_number, uint32 *file_table)
{
    uint32 root;
    uint32 record;
    uint32 number;
    uint32 length;
    uint32 record_parent;
    uint32 table;
    uint32 index;
    uint32 character;
    sint32 mismatch;
    FUNCTION_MARKER(0x800206A4, "SLUS_005.43");
    root = r_u32(0x80031170);
    record = root + 4;
    number = 0;
    while (record - root < r_u32(root))
    {
        length = r_u16(record);
        if (!(record & 3))
        {
            record_parent = r_u16(record + 2);
            table = r_u32(record + 4);
        }
        else
        {
            table = r_u32(record + 2);
            record_parent = r_u16(record + 6);
        }
        ++number;
        if (record_parent == parent)
        {
            mismatch = 0;
            for (index = 0; index < length; ++index)
            {
                character = r_u8(record + 8 + index);
                if (character != (uint8)name[index])
                {
                    mismatch = 1;
                    break;
                }
            }
            if (!mismatch)
            {
                character = (uint8)name[index];
                if ((character == '\\' || !character) && index == length)
                {
                    *file_table = table;
                    *directory_number = number;
                    return 1;
                }
            }
        }
        record += length + 8;
        if (length & 1)
            ++record;
        root = r_u32(0x80031170);
    }
    return 0;
}

const char *disc_next_component(const char *path)
{
    uint8 character;
    FUNCTION_MARKER(0x800207CC, "SLUS_005.43");
    for (;; ++path)
    {
        character = (uint8)*path;
        if (!character)
            return 0;
        if (character == '\\')
            return path + 1;
    }
}

sint32 disc_find_file(const char *name, uint32 *sector_size)
{
    const char *leaf;
    const char *input;
    uint32 parent;
    uint32 table;
    uint32 entry;
    uint32 offset;
    uint32 matched;
    uint32 character;
    uint32 initial;
    sint32 count;
    sint32 index;
    sint32 equal;
    FUNCTION_MARKER(0x80020804, "SLUS_005.43");
    if ((uint8)*name == '\\')
        ++name;
    if (!disc_next_component(name))
    {
        leaf = name;
        table = r_u32(r_u32(0x80031170) + 8);
    }
    else
    {
        parent = 1;
        for (;;)
        {
            if (!disc_find_directory(name, parent, &parent, &table))
                return 0;
            leaf = disc_next_component(name);
            if (!disc_next_component(leaf))
                break;
            name = leaf;
            if (!(uint8)*name)
                break;
        }
    }
    count = r_s32(table);
    if (count <= 0)
        return 0;
    initial = (uint8)*leaf;
    offset = 4;
    for (index = 0; index < count; ++index, offset += 24)
    {
        entry = table + offset;
        matched = 0;
        equal = 1;
        if (initial)
        {
            input = leaf;
            while (equal)
            {
                character = r_u8(entry + matched);
                if (character != (uint8)*input)
                    equal = 0;
                ++input;
                character = (uint8)*input;
                ++matched;
                if (!character)
                    break;
            }
        }
        if (equal && r_u8(entry + matched) == ';')
        {
            entry = table + (uint32)index * 24;
            sector_size[0] = r_u32(entry + 24);
            sector_size[1] = r_u32(entry + 20);
            return 1;
        }
    }
    return 0;
}

uint32 path_uppercase_ascii(char *path)
{
    uint32 character;
    FUNCTION_MARKER(0x800209E0, "SLUS_005.43");
    character = (uint8)*path;
    while (character)
    {
        if (character - 97 < 26)
            *path = (char)(uint8)(character + 224);
        ++path;
        character = (uint8)*path;
    }
    return (uint32)-97;
}

sint32 disc_file_seek_step(uint32 handle, uint32 offset)
{
    uint32 entry;
    uint32 sector;
    CdlLOC position;
    FUNCTION_MARKER(0x80020B00, "SLUS_005.43");
    entry = 0x800406A4 + ((handle - 1) << 4);
    sector = r_u32(entry) + offset;
    w_u32(entry, sector);
    disc_sector_position(sector, &position);
    TestEvent(r_s32(0x800428C4));
    w_u32(entry, r_u32(entry) + 1);
    if (CdControlF(21, (uint8 *)&position))
        return 1;
    diagnostic_report(666, 0x80011B50, (intptr)0x80011B4C);
    return 0;
}

sint32 disc_file_seek_span(uint32 handle, uint32 sectors)
{
    uint32 entry;
    CdlLOC position;
    FUNCTION_MARKER(0x80020BC0, "SLUS_005.43");
    entry = 0x800406A4 + ((handle - 1) << 4);
    disc_sector_position(r_u32(entry), &position);
    TestEvent(r_s32(0x800428C4));
    w_u32(entry, r_u32(entry) + sectors);
    if (CdControlF(21, (uint8 *)&position))
        return 1;
    diagnostic_report(666, 0x80011B64, (intptr)0x80011B4C);
    return 0;
}

uint32 disc_load_file_back(const char *name)
{
    FUNCTION_MARKER(0x80020CC4, "SLUS_005.43");
    return disc_load_named_file_back(name);
}

void disc_set_cd_volume(sint16 volume)
{
    SpuCommonAttr attribute;
    FUNCTION_MARKER(0x80020D40, "SLUS_005.43");
    attribute.mask = 0x3C0;
    attribute.cd.volume.left = volume;
    attribute.cd.volume.right = volume;
    attribute.cd.reverb = 0;
    attribute.cd.mix = 1;
    SpuSetCommonAttr(&attribute);
}

char *path_build_data_filename(char *destination, const char *name)
{
    const char *leaf;
    const char *separator;
    FUNCTION_MARKER(0x80020EA0, "SLUS_005.43");
    leaf = name;
    separator = strchr(name, '\\');
    while (separator)
    {
        leaf = separator + 1;
        separator = strchr(leaf, '\\');
    }
    strcpy(destination, "..\\DATA\\");
    return strcat(destination, leaf);
}

sint32 disc_file_exists(const char *name)
{
    uint32 length;
    FUNCTION_MARKER(0x80021338, "SLUS_005.43");
    return game_extracted_file_size(name, &length);
}

uint32 render_select_buffer(uint32 entries)
{
    uint32 owner;
    uint32 packet;
    FUNCTION_MARKER(0x80021AE8, "SLUS_005.43");
    owner = r_u32(0x80042170);
    if (r_u32(0x8004608C) == owner)
        owner += 0x45F4;
    w_u32(0x8004608C, owner);
    ClearOTagR((uint32 *)psx_addr(owner + 112, (sint32)entries > 0 ? entries * 4 : 4), (sint32)entries);
    w_u32(0x80034D78, entries - 1);
    owner = r_u32(0x8004608C);
    w_u32(0x800520FC, 0xFFFFFFFF);
    packet = r_u32(owner + 0x45F0);
    w_u32(0x800421AC, owner + 116);
    w_u32(0x80040690, packet);
    w_u32(0x8004217C, packet);
    return owner + 116;
}

void render_draw_complete(void)
{
    uint32 counter;
    FUNCTION_MARKER(0x80021B7C, "SLUS_005.43");
    counter = (uint32)VSync(1);
    w_u32(0x80042180, counter - r_u32(0x8004EAF0));
    DrawSyncCallback(0);
}

void render_check_lists(void)
{
    FUNCTION_MARKER(0x80021DAC, "SLUS_005.43");
    if (r_u32(r_u32(r_u32(0x80042170) + 0x45F0) + 0x18FFC) != 0x12345678)
        diagnostic_report(330, 0x80011BE0, (intptr)0x80011BF8);
    if (r_u32(r_u32(r_u32(0x80042170) + 0x8BE4) + 0x18FFC) != 0x12345678)
        diagnostic_report(330, 0x80011BFC, (intptr)0x80011BF8);
}

uint32 render_draw_centered_sprite(uint32 index, uint32 x, uint32 y)
{
    const ATLAS_ENTRY *texture;
    FUNCTION_MARKER(0x80021E58, "SLUS_005.43");
    XASSERT(index < ATLAS_CAPACITY);
    texture = &texture_atlas[index];
    x -= (uint32)(texture->advance >> 1);
    y -= (uint32)(texture->height >> 1);
    return render_draw_sprite(x, y, texture, texture, 1);
}

uint32 render_draw_line(uint32 x0, uint32 y0, uint32 x1, uint32 y1)
{
    uint32 packet;
    uint32 next;
    FUNCTION_MARKER(0x80021F10, "SLUS_005.43");
    packet = r_u32(0x80040690);
    w_u32(0x80042904, packet);
    setLineF2((LINE_F2 *)psx_addr(packet, sizeof(LINE_F2)));
    packet = r_u32(0x80042904);
    w_u8(packet + 4, draw_color.red);
    packet = r_u32(0x80042904);
    w_u8(packet + 5, draw_color.green);
    packet = r_u32(0x80042904);
    w_u8(packet + 6, draw_color.blue);
    packet = r_u32(0x80042904);
    w_u16(packet + 8, x0);
    w_u16(packet + 10, y0);
    w_u16(packet + 12, x1);
    w_u16(packet + 14, y1);
    render_insert_primitive(r_s32(0x800520FC), packet);
    next = r_u32(0x80042904) + 16;
    w_u32(0x80042904, next);
    w_u32(0x80040690, next);
    return next;
}

uint32 render_draw_sprite(uint32 x, uint32 y, const ATLAS_ENTRY *texture, const ATLAS_ENTRY *palette, uint32 flags)
{
    uint32 packet;
    uint32 mode_packet;
    uint32 shift;
    uint32 owner;
    sint32 format;
    uint16 clut;
    uint16 page;
    FUNCTION_MARKER(0x80021FF8, "SLUS_005.43");
    packet = r_u32(0x80040690);
    format = texture->depth;
    shift = (2 - (uint32)format) & 31;
    SetSprt((SPRT *)psx_addr(packet, sizeof(SPRT)));
    w_u16(packet + 8, x);
    w_u16(packet + 10, y);
    w_u8(packet + 12, ((uint16)texture->x & 63) << shift);
    w_u8(packet + 13, (uint16)texture->y);
    w_u16(packet + 16, (uint32)texture->width << shift);
    w_u16(packet + 18, (uint16)texture->height);
    clut = GetClut(palette->clut_x, palette->clut_y);
    w_u16(packet + 14, clut);
    if (flags & 1)
    {
        w_u8(packet + 4, draw_color.red);
        w_u8(packet + 5, draw_color.green);
        w_u8(packet + 6, draw_color.blue);
    }
    else
        SetShadeTex((SPRT *)psx_addr(packet, sizeof(SPRT)), 1);
    if (flags & 2)
        w_u8(packet + 7, r_u8(packet + 7) | 2);
    mode_packet = packet + 20;
    owner = r_u32(0x8004608C);
    AddPrim(psx_addr(owner + 112, 4), psx_addr(packet, 4));
    w_u32(0x80040690, mode_packet);
    page = GetTPage(format, 1, texture->x, texture->y);
    SetDrawMode((DR_MODE *)psx_addr(mode_packet, sizeof(DR_MODE)), 0, 1, page, 0);
    owner = r_u32(0x8004608C);
    AddPrim(psx_addr(owner + 112, 4), psx_addr(mode_packet, 4));
    w_u32(0x80040690, mode_packet + 12);
    return r_u32(owner + 112);
}
