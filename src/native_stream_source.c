#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "game_functions.h"

#ifndef CW_EXTRACTED_XA
typedef struct NATIVE_STREAM_ASSET
{
    const char *path;
    const char *name;
    uint32 first_sector;
    uint32 sectors;
    uint32 logical_bytes;
    CdlFILE metadata;
    FILE *file;
} NATIVE_STREAM_ASSET;

/* Original extents and logical lengths from startup-extraction.json */
static NATIVE_STREAM_ASSET native_stream_assets[] = {
    {"DATA/1/DATABASE.PAK", "DATABASE.PAK", 6239,  55350, 113356800},
    {"DATA/1/MISSIONS.PAK", "MISSIONS.PAK", 61589, 83491, 170989568},
};
static sint32 native_stream_mounted;

static void native_stream_close(void *unused_mount)
{
    uint32 asset_idx;
    for (asset_idx = 0; asset_idx < 2; ++asset_idx)
    {
        if (native_stream_assets[asset_idx].file)
            fclose(native_stream_assets[asset_idx].file);
        native_stream_assets[asset_idx].file = NULL;
    }
    native_stream_mounted = 0;
}

static sint32 native_stream_read_sector(void *unused_mount, uint32 disc_sector, uint8 raw_sector[2352], uint32 *sector_bytes)
{
    uint32 asset_idx;
    for (asset_idx = 0; asset_idx < 2; ++asset_idx)
    {
        NATIVE_STREAM_ASSET *asset = &native_stream_assets[asset_idx];
        uint32 asset_sector = disc_sector - asset->first_sector;
        if (disc_sector < asset->first_sector || asset_sector >= asset->sectors)
            continue;
        if (!asset->file)
            asset->file = xport_fopen(asset->path, "rb");
        if (!asset->file || fseek(asset->file, (long)(asset_sector * 2352), SEEK_SET) != 0)
            return 0;
        if (xport_fread(raw_sector, 1, 2352, asset->file) != 2352)
            return 0;
        *sector_bytes = 2352;
        return 1;
    }
    errno = ERANGE;
    return 0;
}

static CdlFILE *native_stream_search_file(void *unused_mount, CdlFILE *file_info, const char *path)
{
    uint32 asset_idx;
    size_t name_len;
    if (!file_info || !path)
        return NULL;
    while (*path == '/' || *path == '\\')
    {
        ++path;
    }
    name_len = strcspn(path, ";");
    if (path[name_len] && strcmp(path + name_len, ";1") != 0)
        return NULL;
    for (asset_idx = 0; asset_idx < 2; ++asset_idx)
    {
        NATIVE_STREAM_ASSET *asset = &native_stream_assets[asset_idx];
        size_t file_bytes;
        if (strlen(asset->name) != name_len || strncmp(path, asset->name, name_len) != 0)
            continue;
        if (!xport_file_size(asset->path, &file_bytes))
            return NULL;
        if (file_bytes != (size_t)asset->sectors * 2352u)
        {
            errno = EINVAL;
            return NULL;
        }
        *file_info = asset->metadata;
        return file_info;
    }
    errno = ENOENT;
    return NULL;
}

#endif

sint32 stream_mount_xa(void)
{
#ifdef CW_EXTRACTED_XA
    return game_stream_files_reset();
#else
    XPORT_CD_SOURCE cd_src;
    uint32 asset_idx;
    uint8 cd_mode = 0xC8;
    if (native_stream_mounted)
        return CdControl(CdlSetmode, &cd_mode, NULL);
    for (asset_idx = 0; asset_idx < 2; ++asset_idx)
    {
        NATIVE_STREAM_ASSET *asset = &native_stream_assets[asset_idx];
        memset(&asset->metadata, 0, sizeof(asset->metadata));
        CdIntToPos((sint32)asset->first_sector, &asset->metadata.pos);
        asset->metadata.size = asset->logical_bytes;
        strcpy(asset->metadata.name, asset->name);
        strcat(asset->metadata.name, ";1");
    }
    memset(&cd_src, 0, sizeof(cd_src));
    cd_src.sectors = 145080;
    cd_src.read_sector = native_stream_read_sector;
    cd_src.search_file = native_stream_search_file;
    cd_src.close = native_stream_close;
    if (!xport_cd_mount_source(&cd_src))
        return 0;
    native_stream_mounted = 1;
    return CdControl(CdlSetmode, &cd_mode, NULL);
#endif
}

sint32 game_validate_data_disc(void)
{
    if (!res_data_present())
        return 0;
    if (stream_control.device_status != 12)
    {
        stream_control.device_status = 12;
        stream_control.state = STREAM_SEEK;
    }
    CdControl(CdlPause, NULL, NULL);
    return 1;
}
