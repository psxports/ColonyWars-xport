#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "game_functions.h"

SCENE_FILES scene_files;
ATLAS_ENTRY texture_atlas[ATLAS_CAPACITY];
typedef char atlas_record_size_check[sizeof(ATLAS_ENTRY) == 16 ? 1 : -1];

/* Serialized GAME.RSC header, little endian on all supported targets */
typedef struct RESOURCE_ARCHIVE_ENTRY {
    char name[16];
    uint32 offset;
    uint8 format_tail[12];
} RESOURCE_ARCHIVE_ENTRY;

typedef struct RESOURCE_ARCHIVE_HEADER {
    uint32 count;
    RESOURCE_ARCHIVE_ENTRY entries[511];
    uint8 format_tail[28];
} RESOURCE_ARCHIVE_HEADER;

typedef char resource_entry_size[(sizeof(RESOURCE_ARCHIVE_ENTRY) == 32) ? 1 : -1];
typedef char resource_entry_offset[(offsetof(RESOURCE_ARCHIVE_ENTRY, offset) == 16) ? 1 : -1];
typedef char resource_header_size[(sizeof(RESOURCE_ARCHIVE_HEADER) == 16384) ? 1 : -1];

static RESOURCE_ARCHIVE_HEADER archive_header;
static uint32 archive_ready;

void resource_init_index(void)
{
    FILE *file;
    long length;
    uint32 index;
    RESOURCE_ARCHIVE_ENTRY *entry;
    uint32 count;
    uint32 offset;
    uint32 previous = 0;
    FUNCTION_MARKER(0x8001F320, "SLUS_005.43");
    archive_ready = 0;
    archive_header.entries[0].name[0] = 0;
    /* The resource archive is identical on both discs */
    file = xport_fopen("DATA/1/GAME.RSC", "rb");
    if (!file)
        return;
    if (stream_control.device_status != 12)
    {
        stream_control.device_status = (uint32)(12);
        stream_control.state = (uint32)(4);
    }
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) < 0 || fseek(file, 0, SEEK_SET))
    {
        int error = errno;
        fclose(file);
        errno = error ? error : EIO;
        return;
    }
    if ((uint64)length > 0xFFFFFFFF)
    {
        fclose(file);
        errno = EINVAL;
        return;
    }
    errno = 0;
    if (xport_fread(&archive_header, 1, 16384, file) != 16384)
    {
        int error = errno;
        fclose(file);
        archive_header.entries[0].name[0] = 0;
        errno = error ? error : EIO;
        return;
    }
    fclose(file);
    count = archive_header.count + 1;
    archive_header.count = count;
    if (count == 0 || count >= 511)
    {
        diagnostic_report(count, 0x80011AC4, (intptr)0x80011ADC);
        archive_header.entries[0].name[0] = 0;
        errno = EINVAL;
        return;
    }
    for (index = 0; index < count; ++index)
    {
        entry = &archive_header.entries[index];
        offset = entry->offset;
        if (offset < previous || offset > (uint32)length || offset < 4 + count * 32 ||
            (index + 1 == count ? entry->name[0] != 0 :
             entry->name[0] == 0 || !memchr(entry->name, 0, 16)))
        {
            archive_header.entries[0].name[0] = 0;
            errno = EINVAL;
            return;
        }
        previous = offset;
    }
    archive_ready = 1;
#ifndef NDEBUG
    printf("There are %d files in resource file\n", (sint32)count);
#endif
}

uint32 resource_find_entry(const char *name)
{
    uint32 index = 0;
    const RESOURCE_ARCHIVE_ENTRY *entry;
    FUNCTION_MARKER(0x80020DB4, "SLUS_005.43");
    for (;;)
    {
        entry = &archive_header.entries[index];
        if (!entry->name[0])
            break;
        entry = &archive_header.entries[index];
        if (!strcmp(name, entry->name))
            return index;
        ++index;
    }
    diagnostic_report(444, 0x80011B74, (intptr)name);
    return 0;
}

sint32 resource_exists(const char *name)
{
    sint32 found = 0;
    const RESOURCE_ARCHIVE_ENTRY *entry;
    FUNCTION_MARKER(0x80021278, "SLUS_005.43");
    entry = archive_header.entries;
    while (entry->name[0] && !found)
    {
        found = strcmp(name, entry->name) == 0;
        ++entry;
    }
    return found;
}

uint32 disc_file_size(const char *name)
{
    size_t archive_size;
    uint32 index;
    uint32 end;
    uint32 start;
    uint32 length;
    FUNCTION_MARKER(0x80021568, "SLUS_005.43");
    if (archive_ready == 1)
    {
        if (!resource_exists(name))
        {
            errno = ENOENT;
            return 0;
        }
        index = resource_find_entry(name);
        end = archive_header.entries[index + 1].offset;
        start = archive_header.entries[index].offset;
        if (!xport_file_size("DATA/1/GAME.RSC", &archive_size))
            return 0;
        if (end < start || end > archive_size)
        {
            errno = EINVAL;
            return 0;
        }
        return end - start;
    }
    if (game_extracted_file_size(name, &length))
        return length;
    diagnostic_report(100, 0x80011BCC, (intptr)name);
    return 0;
}

uint32 resource_file_size(const char *name)
{
    FUNCTION_MARKER(0x8002173C, "SLUS_005.43");
    return disc_file_size(name);
}

static uint32 resource_load_into_buffer(const char *name, uint32 destination, uint8 *native, size_t capacity)
{
    FILE *file;
    long length;
    uint32 index;
    uint32 total;
    uint32 first;
    uint32 offset;
    uint32 copied;
    uint32 middle;
    uint32 read;
    uint32 end;
    int error;
    if (stream_control.device_status != 12)
    {
        stream_control.device_status = (uint32)(12);
        stream_control.state = (uint32)(4);
    }
    if (archive_ready != 1)
    {
        errno = EINVAL;
        return 0;
    }
    if (!resource_exists(name))
    {
        errno = ENOENT;
        return 0;
    }
    index = resource_find_entry(name);
    end = archive_header.entries[index + 1].offset;
    offset = archive_header.entries[index].offset;
    file = xport_fopen("DATA/1/GAME.RSC", "rb");
    if (!file)
        return 0;
    if (fseek(file, 0, SEEK_END) || (length = ftell(file)) < 0)
    {
        error = errno;
        fclose(file);
        errno = error ? error : EIO;
        return 0;
    }
    if (end < offset || (uint64)end > (uint64)length)
    {
        fclose(file);
        errno = EINVAL;
        return 0;
    }
    if (fseek(file, (long)offset, SEEK_SET))
    {
        error = errno;
        fclose(file);
        errno = error ? error : EIO;
        return 0;
    }
    total = end - offset;
    if (native && total > capacity)
    {
        fclose(file);
        errno = ERANGE;
        return 0;
    }
    first = 2048 - (offset & 0x7FF);
    if (total < first)
        first = total;
    errno = 0;
    copied = (uint32)xport_fread(native ? native + destination : psx_addr(destination, first), 1, first, file);
    if (copied != first)
        goto read_error;
    destination += copied;
    middle = (total - copied) / 2048 * 2048;
    VSync(0);
    if (middle)
    {
        read = (uint32)xport_fread(native ? native + destination : psx_addr(destination, middle), 1, middle, file);
        destination += read;
        copied += read;
        if (read != middle)
            goto read_error;
    }
    VSync(0);
    if (total != copied)
    {
        read = (uint32)xport_fread(native ? native + destination : psx_addr(destination, total - copied), 1, total - copied, file);
        copied += read;
        if (copied != total)
            goto read_error;
    }
    fclose(file);
    CdDataCallback(0);
    CdReadyCallback(0);
    return total;

read_error:
    error = errno;
    fclose(file);
    CdDataCallback(0);
    CdReadyCallback(0);
    errno = error ? error : EIO;
    return copied;
}

uint32 resource_load_into(const char *name, uint32 destination)
{
    FUNCTION_MARKER(0x80021784, "SLUS_005.43");
    return resource_load_into_buffer(name, destination, NULL, 0);
}

uint32 resource_load_into_native(const char *name, void *destination, size_t capacity)
{
    if (!destination)
    {
        errno = EINVAL;
        return 0;
    }
    return resource_load_into_buffer(name, 0, (uint8 *)destination, capacity);
}

sint32 resource_list_files(const char *suffix, const char **files, sint32 capacity)
{
    const RESOURCE_ARCHIVE_ENTRY *entry;
    uint32 count = 0;
    const char *name, *dot;
    FUNCTION_MARKER(0x8008F3F8, "FRONT.OVL");
    if ((sint32)(uint32)strlen(suffix) >= 4)
    {
#ifndef NDEBUG
        printf("filelist:error invalid suffix");
#endif
        return 0;
    }
    entry = archive_header.entries;
    while (entry->name[0])
    {
        name = entry->name;
        dot = strchr(name, '.');
        if (dot && !strcmp(dot + 1, suffix))
        {
            if ((sint32)count < capacity)
                files[count] = name;
            ++count;
        }
        ++entry;
    }
    return (sint32)count;
}
