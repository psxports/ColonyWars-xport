#ifndef RESOURCES_H
#define RESOURCES_H

#include <stddef.h>

#include "xport.h"

// little-endian records shared by FEGFX.INF and ONE.INF
typedef struct ATLAS_ENTRY
{
    sint16 x, y;
    sint16 clut_x, clut_y;
    sint16 width, height;
    sint16 depth, advance;
} ATLAS_ENTRY;

enum
{
    ATLAS_CAPACITY = 600
};

extern ATLAS_ENTRY tex_atlas[ATLAS_CAPACITY];

typedef struct SCENE_FILES
{
    const char *tex_page;
    const char *tex_info;
    const char *object_list;
    uint8 intro_pending;
} SCENE_FILES;

extern SCENE_FILES scene_files;

sint32 res_data_present(void);
void res_init_catalog(void);
sint32 res_exists(const char *name);
uint32 disc_file_size(const char *name);
uint32 res_file_size(const char *name);
uint32 res_load_into(const char *name, void *dst, size_t capacity);
sint32 res_list_files(const char *suffix, const char **files, sint32 capacity);

sint32 heap_init(void);
uint32 heap_free_bytes(void);
uint32 heap_alloc_front(uint32 size);
uint32 heap_alloc_back(uint32 size);
void heap_free(uint32 reservation);
uint32 data_swap_endian(uint32 word);
sint32 overlay_run(sint32 (*entry)(void), uint32 scene_reservation);
uint32 overlay_reserve_front(void);
uint32 overlay_prepare_scene(sint32 game_scene);
uint32 heap_coalesce_largest(void);

#endif
