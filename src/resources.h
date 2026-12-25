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

enum { ATLAS_CAPACITY = 600 };
extern ATLAS_ENTRY texture_atlas[ATLAS_CAPACITY];

typedef struct SCENE_FILES
{
    const char *texture_page;
    const char *texture_info;
    const char *object_list;
    uint8 intro_pending;
} SCENE_FILES;

extern SCENE_FILES scene_files;

void resource_init_index(void);
uint32 resource_find_entry(const char *name);
sint32 resource_exists(const char *name);
uint32 disc_file_size(const char *name);
uint32 resource_file_size(const char *name);
uint32 resource_load_into(const char *name, uint32 destination);
uint32 resource_load_into_native(const char *name, void *destination, size_t capacity);
sint32 resource_list_files(const char *suffix, const char **files, sint32 capacity);

#endif
