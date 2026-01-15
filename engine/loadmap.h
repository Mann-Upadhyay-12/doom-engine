//engine/loadmap.h
#ifndef LOADMAP_H
#define LOADMAP_H

#include "basic.h"

typedef struct {
    char wad_type[5];
    int32_t lump_count, init_offset;
} WADHeader;

typedef struct {
    uint32_t lump_offset;
    uint32_t lump_size;
    char lump_name[9];
} LumpInfo;

typedef struct {
    FILE* wad_file;
    LumpInfo* directory;
    int dir_count;
} WADReader;

WADData* load_wad_data(const char* path, const char* map_name);
void free_wad_data(WADData* data);
void load_textures(WADReader* reader, WADData* data);

#endif
