#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "game_functions.h"

static void heap_report_failure(uint32 size);

static sint32 disc_extracted_file_size(const char *name, uint32 *file_size);

#include "native_dispatch.h"

SCENE_FILES scene_files;
ATLAS_ENTRY tex_atlas[ATLAS_CAPACITY];
typedef char atlas_record_size_check[sizeof(ATLAS_ENTRY) == 16 ? 1 : -1];

typedef struct RESOURCE_ENTRY
{
    const char *name;
    uint32 size;
    uint32 first_read_bytes;
} RESOURCE_ENTRY;

// extracted assets retain their original sector split for loading callbacks
static const RESOURCE_ENTRY res_catalog[] = {
#include "resource_catalog.inc"
};

enum
{
    RESOURCE_COUNT = sizeof(res_catalog) / sizeof(res_catalog[0])
};

static uint32 catalog_ready;

static void res_path(char path[32], const RESOURCE_ENTRY *entry)
{
    strcpy(path, "DATA/1/GAME/");
    strcat(path, entry->name);
}

sint32 res_data_present(void)
{
    char path[32];
    size_t bytes;
    res_path(path, &res_catalog[0]);
    if (!xport_file_size(path, &bytes))
        return 0;
    if (bytes != res_catalog[0].size)
    {
        errno = EINVAL;
        return 0;
    }
    return 1;
}

void res_init_catalog(void)
{
    FUNCTION_MARKER(0x8001F320, "SLUS_005.43");
    catalog_ready = res_data_present();
    if (catalog_ready && stream_control.device_status != 12)
    {
        stream_control.device_status = 12;
        stream_control.state = STREAM_SEEK;
    }
}

static uint32 res_find_entry(const char *name)
{
    FUNCTION_MARKER(0x80020DB4, "SLUS_005.43");
    if (catalog_ready)
    {
        for (uint32 idx = 0; idx < RESOURCE_COUNT; ++idx)
        {
            if (!strcmp(res_catalog[idx].name, name))
                return idx;
        }
    }
    diagnostic_report(444, 0x80011B74, (intptr)name);
    return 0;
}

sint32 res_exists(const char *name)
{
    FUNCTION_MARKER(0x80021278, "SLUS_005.43");
    if (!catalog_ready)
        return 0;
    for (uint32 idx = 0; idx < RESOURCE_COUNT; ++idx)
    {
        if (!strcmp(res_catalog[idx].name, name))
            return 1;
    }
    return 0;
}

uint32 disc_file_size(const char *name)
{
    uint32 file_size;
    FUNCTION_MARKER(0x80021568, "SLUS_005.43");
    if (catalog_ready)
    {
        char path[32];
        size_t bytes;
        const RESOURCE_ENTRY *entry;
        if (!res_exists(name))
        {
            errno = ENOENT;
            return 0;
        }
        entry = &res_catalog[res_find_entry(name)];
        res_path(path, entry);
        if (!xport_file_size(path, &bytes))
            return 0;
        if (bytes != entry->size)
        {
            errno = EINVAL;
            return 0;
        }
        return entry->size;
    }
    if (disc_extracted_file_size(name, &file_size))
        return file_size;
    diagnostic_report(100, 0x80011BCC, (intptr)name);
    return 0;
}

uint32 res_file_size(const char *name)
{
    FUNCTION_MARKER(0x8002173C, "SLUS_005.43");
    return disc_file_size(name);
}

uint32 res_load_into(const char *name, void *dst, size_t capacity)
{
    uint8 *cursor = (uint8 *)dst;
    FILE *file;
    long file_len;
    char path[32];
    const RESOURCE_ENTRY *entry;
    uint32 total_bytes;
    uint32 first_bytes;
    uint32 bytes_copied;
    uint32 sector_bytes;
    uint32 bytes_read;
    int saved_errno;
    FUNCTION_MARKER(0x80021784, "SLUS_005.43");
    if (!cursor)
    {
        errno = EINVAL;
        return 0;
    }
    if (stream_control.device_status != 12)
    {
        stream_control.device_status = 12;
        stream_control.state = STREAM_SEEK;
    }
    if (catalog_ready != 1)
    {
        errno = EINVAL;
        return 0;
    }
    if (!res_exists(name))
    {
        errno = ENOENT;
        return 0;
    }
    entry = &res_catalog[res_find_entry(name)];
    res_path(path, entry);
    file = xport_fopen(path, "rb");
    if (!file)
        return 0;
    if (fseek(file, 0, SEEK_END) || (file_len = ftell(file)) < 0)
    {
        saved_errno = errno;
        fclose(file);
        errno = saved_errno ? saved_errno : EIO;
        return 0;
    }
    if ((uint64)file_len != entry->size)
    {
        fclose(file);
        errno = EINVAL;
        return 0;
    }
    if (fseek(file, 0, SEEK_SET))
    {
        saved_errno = errno;
        fclose(file);
        errno = saved_errno ? saved_errno : EIO;
        return 0;
    }
    total_bytes = entry->size;
    if (total_bytes > capacity)
    {
        fclose(file);
        errno = ERANGE;
        return 0;
    }
    first_bytes = entry->first_read_bytes;
    errno = 0;
    bytes_copied = (uint32)xport_fread(cursor, 1, first_bytes, file);
    if (bytes_copied != first_bytes)
        goto read_error;
    cursor += bytes_copied;
    sector_bytes = (total_bytes - bytes_copied) / 2048 * 2048;
    frame_advance(1);
    if (sector_bytes)
    {
        bytes_read = (uint32)xport_fread(cursor, 1, sector_bytes, file);
        cursor += bytes_read;
        bytes_copied += bytes_read;
        if (bytes_read != sector_bytes)
            goto read_error;
    }
    frame_advance(1);
    if (total_bytes != bytes_copied)
    {
        bytes_read = (uint32)xport_fread(cursor, 1, total_bytes - bytes_copied, file);
        bytes_copied += bytes_read;
        if (bytes_copied != total_bytes)
            goto read_error;
    }
    fclose(file);
    CdDataCallback(0);
    CdReadyCallback(0);
    return total_bytes;

read_error:
    saved_errno = errno;
    fclose(file);
    CdDataCallback(0);
    CdReadyCallback(0);
    errno = saved_errno ? saved_errno : EIO;
    return bytes_copied;
}

sint32 res_list_files(const char *suffix, const char **files, sint32 capacity)
{
    uint32 count = 0;
    const char *name, *extension_dot;
    FUNCTION_MARKER(0x8008F3F8, "FRONT.OVL");
    if ((sint32)(uint32)strlen(suffix) >= 4)
    {
#ifndef NDEBUG
        printf("filelist:error invalid suffix");
#endif
        return 0;
    }
    if (!catalog_ready)
        return 0;
    for (uint32 idx = 0; idx < RESOURCE_COUNT; ++idx)
    {
        name = res_catalog[idx].name;
        extension_dot = strchr(name, '.');
        if (extension_dot && !strcmp(extension_dot + 1, suffix))
        {
            if ((sint32)count < capacity)
                files[count] = name;
            ++count;
        }
    }
    return (sint32)count;
}

// reservations account for the original memory budget without storing game data
typedef struct HEAP_BLOCK
{
    struct HEAP_BLOCK *next;
    uint32 offset, size;
    uint32 available;
} HEAP_BLOCK;

enum
{
    HEAP_BUDGET = 1618260,
    HEAP_HEADER_BYTES = 4
};

static struct
{
    HEAP_BLOCK head;
    uint32 allocations;
    uint32 free_before, free_after;
    uint32 count_before, count_after;
    uint32 loading_bytes, loading_allocations;
} res_heap;

sint32 heap_init(void)
{
    HEAP_BLOCK *block = res_heap.head.next;
    FUNCTION_MARKER(0x80029B54, "SLUS_005.43");
    while (block)
    {
        HEAP_BLOCK *next = block->next;
        free(block);
        block = next;
    }
    res_heap.head = (HEAP_BLOCK){NULL, HEAP_HEADER_BYTES, HEAP_BUDGET, 1};
    return -2;
}

// a zero-size allocated block ends the original traversal
static sint32 heap_has_block(const HEAP_BLOCK *block)
{
    return block && (block->available || block->size);
}

uint32 heap_free_bytes(void)
{
    uint32 total = 0;
    FUNCTION_MARKER(0x80029E00, "SLUS_005.43");
    for (HEAP_BLOCK *block = &res_heap.head; heap_has_block(block); block = block->next)
    {
        if (block->available)
            total += block->size;
    }
    return total;
}

static uint32 heap_reserve(uint32 size, sint32 from_back)
{
    HEAP_BLOCK *best_fit = NULL;
    HEAP_BLOCK *split_block;
    uint32 remainder;
    size = size + 3 & ~3;
    ++res_heap.allocations;
    for (HEAP_BLOCK *block = &res_heap.head; heap_has_block(block); block = block->next)
    {
        if (!block->available || block->size < size)
            continue;
        if (block->size == size)
        {
            block->available = 0;
            return block->offset;
        }
        if (!best_fit || block->size < best_fit->size)
            best_fit = block;
    }
    if (!best_fit)
    {
        heap_report_failure(0);
        return 0;
    }

    split_block = malloc(sizeof(*split_block));
    if (!split_block)
        abort();
    remainder = best_fit->size - size - HEAP_HEADER_BYTES;
    split_block->next = best_fit->next;
    best_fit->next = split_block;
    best_fit->size = from_back ? remainder : size;
    best_fit->available = from_back;
    split_block->offset = best_fit->offset + best_fit->size + HEAP_HEADER_BYTES;
    split_block->size = from_back ? size : remainder;
    split_block->available = !from_back;
    return from_back ? split_block->offset : best_fit->offset;
}

uint32 heap_alloc_front(uint32 size)
{
    FUNCTION_MARKER(0x80029C40, "SLUS_005.43");
    return heap_reserve(size, 0);
}

uint32 heap_alloc_back(uint32 size)
{
    FUNCTION_MARKER(0x80029D1C, "SLUS_005.43");
    return heap_reserve(size, 1);
}

void heap_free(uint32 reservation)
{
    HEAP_BLOCK *block = &res_heap.head;
    FUNCTION_MARKER(0x80029B9C, "SLUS_005.43");
    if (!reservation)
        return;
    while (block && block->offset != reservation)
    {
        block = block->next;
    }
    XASSERT(block && !block->available);
    if (!block || block->available)
        return;
    block->available = 1;
    --res_heap.allocations;
    heap_coalesce_largest();
}

sint32 overlay_run(sint32 (*entry)(void), uint32 scene_reservation)
{
    sint16 next_mode;
    FUNCTION_MARKER(0x8001F8BC, "SLUS_005.43");
    res_heap.free_before = heap_free_bytes();
    res_heap.count_before = res_heap.allocations;
    next_mode = (sint16)entry();
    res_heap.free_after = heap_free_bytes();
    res_heap.count_after = res_heap.allocations;
    heap_free(scene_reservation);
    return next_mode;
}

uint32 overlay_reserve_front(void)
{
    uint32 scene_reservation;
    FUNCTION_MARKER(0x8001F4DC, "SLUS_005.43");
    res_heap.loading_bytes = 0;
    res_heap.loading_allocations = 0;
    // preserve the initial FRONT reservation of 320 sectors
    scene_reservation = heap_alloc_front(655360);
    if (scene_reservation != 0)
        game_reset_overlay_state("FRONT");
    return scene_reservation;
}

uint32 overlay_prepare_scene(sint32 game_scene)
{
    uint32 scene_reservation;
    uint32 free_before;
    uint32 count_before;
    FUNCTION_MARKER(0x8001F5F4, "SLUS_005.43");
    // retain the sector budget for the active scene
    scene_reservation = heap_alloc_front((game_scene ? 358 : 320) * 2048);
    free_before = heap_free_bytes();
    count_before = res_heap.allocations;
    if (game_scene)
        level_load_callback((sint16)mission_options.loading_variant >= 9 ? 10 : 0);
    res_heap.loading_bytes = free_before - heap_free_bytes();
    res_heap.loading_allocations = res_heap.allocations - count_before;
    if (!catalog_ready || !scene_reservation)
        return scene_reservation;
    if (stream_control.device_status != 12)
    {
        stream_control.device_status = 12;
        stream_control.state = STREAM_SEEK;
    }
    // keep the two field waits and callback release of the archive transfer
    frame_advance(1);
    frame_advance(1);
    CdDataCallback(0);
    CdReadyCallback(0);
    game_reset_overlay_state(game_scene ? "GAME" : "FRONT");
    return scene_reservation;
}

uint32 heap_coalesce_largest(void)
{
    uint32 largest = 0;
    FUNCTION_MARKER(0x80029E54, "SLUS_005.43");
    for (HEAP_BLOCK *block = &res_heap.head; heap_has_block(block); block = block->next)
    {
        if (!block->available)
            continue;
        while (block->next && block->next->available)
        {
            HEAP_BLOCK *next = block->next;
            block->size += HEAP_HEADER_BYTES + next->size;
            block->next = next->next;
            free(next);
        }
        if (largest < block->size)
            largest = block->size;
    }
    return largest;
}

static void heap_report_failure(uint32 size)
{
    FUNCTION_MARKER(0x80029B18, "SLUS_005.43");
    if (size + 1 < 2)
        diagnostic_report(200, 0x80011E6C, 0x80011E80);
}

uint32 data_swap_endian(uint32 word)
{
    FUNCTION_MARKER(0x80026500, "SLUS_005.43");
    return word >> 24 | word >> 8 & 0xFF00 | (word & 0xFF00) << 8 | word << 24;
}

static sint32 disc_extracted_file_path(char *path, size_t capacity, const char *name)
{
    size_t name_len, idx;
    if (!name)
    {
        errno = EINVAL;
        return 0;
    }
    while (*name == '\\' || *name == '/')
    {
        ++name;
    }
    name_len = strcspn(name, ";");
    if (name_len == 0 || name[name_len] != 0 && strcmp(name + name_len, ";1") != 0)
    {
        errno = ENOENT;
        return 0;
    }
    if (capacity < 8 || name_len > capacity - 8)
    {
        errno = ENAMETOOLONG;
        return 0;
    }
    memcpy(path, "DATA/1/", 7);
    for (idx = 0; idx < name_len; ++idx)
    {
        path[idx + 7] = name[idx] == '\\' ? '/' : name[idx];
    }
    path[name_len + 7] = 0;
    return 1;
}

static sint32 disc_extracted_file_size(const char *name, uint32 *file_size)
{
    char path[132];
    size_t bytes;
    if (!disc_extracted_file_path(path, sizeof(path), name) || !xport_file_size(path, &bytes))
        return 0;
    if (bytes > 0xFFFFFFFF)
    {
        errno = EFBIG;
        return 0;
    }
    *file_size = (uint32)bytes;
    return 1;
}
