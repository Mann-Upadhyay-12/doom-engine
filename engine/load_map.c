//engine/load_map.c
#include "loadmap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "basic.h"

#define ML_BLOCKING      0x0001 
#define ML_TWO_SIDED     0x0002 
#define ML_DONT_PEG_TOP  0x0004
#define ML_DONT_PEG_BOTTOM 0x0008
#define ML_SECRET        0x0010
#define ML_BLOCK_MONSTERS 0x0020
#define ML_SOUND_BLOCK   0x0040
#define ML_DONT_DRAW     0x0080
#define ML_MAPPED        0x0100
// Define a debug flag. Comment this out to disable logging.
#define WAD_DEBUG 

#ifdef WAD_DEBUG
#define DEBUG_LOG(...) printf("WAD DEBUG: " __VA_ARGS__)
#else
#define DEBUG_LOG(...)
#endif



/* ------------------------
   Safe helpers for reading
   ------------------------ */
static int16_t read_i16(FILE* file, int offset) {
    int16_t val;
    fseek(file, offset, SEEK_SET);
    fread(&val, sizeof(int16_t), 1, file);
    return val;
}

static uint16_t read_u16(FILE* file, int offset) {
    uint16_t val;
    fseek(file, offset, SEEK_SET);
    fread(&val, sizeof(uint16_t), 1, file);
    return val;
}

static void read_string(FILE* file, int offset, char* dest, int num_bytes) {
    fseek(file, offset, SEEK_SET);
    fread(dest, 1, num_bytes, file);
    dest[num_bytes] = '\0';
}

/* ------------------------
   WAD Reader
   ------------------------ */
WADReader* create_wad_reader(const char* path, uint32_t* lump_count_out, uint32_t* dir_offset_out) {
    DEBUG_LOG("Attempting to open WAD file: %s\n", path);
    FILE* f = fopen(path, "rb");
    if (!f) {
        DEBUG_LOG("ERROR: Failed to open file: %s\n", path);
        return NULL;
    }

    char wad_type[5];
    uint32_t lump_count, dir_offset;

    // Read WAD header
    fread(wad_type, 1, 4, f);
    wad_type[4] = '\0';
    fread(&lump_count, 4, 1, f);
    fread(&dir_offset, 4, 1, f);

    DEBUG_LOG("WAD Header read: Type='%s', Lump Count=%u, Directory Offset=%u\n", wad_type, lump_count, dir_offset);

    // Basic validation
    if (strcmp(wad_type, "IWAD") != 0 && strcmp(wad_type, "PWAD") != 0) {
        DEBUG_LOG("ERROR: Invalid WAD type: %s\n", wad_type);
        fclose(f);
        return NULL;
    }

    LumpInfo* dir = malloc(lump_count * sizeof(LumpInfo));
    if (!dir) {
        DEBUG_LOG("ERROR: Failed to allocate memory for WAD directory (%u lumps).\n", lump_count);
        fclose(f);
        return NULL;
    }

    DEBUG_LOG("Reading %u lump entries from offset %u...\n", lump_count, dir_offset);
    fseek(f, dir_offset, SEEK_SET);
    for (uint32_t i = 0; i < lump_count; i++) {
        // Read lump info
        if (fread(&dir[i].lump_offset, 4, 1, f) != 1 ||
            fread(&dir[i].lump_size, 4, 1, f) != 1 ||
            fread(dir[i].lump_name, 1, 8, f) != 8) 
        {
            DEBUG_LOG("ERROR: Failed to read lump entry %u from directory.\n", i);
            free(dir);
            fclose(f);
            return NULL;
        }

        dir[i].lump_name[8] = '\0';
        // Only log a few entries for brevity
        if (i < 5 || i > lump_count - 5) { 
            DEBUG_LOG("Lump %u: Name='%s', Offset=%u, Size=%u\n", 
                      i, dir[i].lump_name, dir[i].lump_offset, dir[i].lump_size);
        }
    }
    DEBUG_LOG("Finished reading WAD directory.\n");


    WADReader* reader = malloc(sizeof(WADReader));
    if (!reader) {
        DEBUG_LOG("ERROR: Failed to allocate WADReader structure.\n");
        free(dir);
        fclose(f);
        return NULL;
    }
    reader->wad_file = f;
    reader->directory = dir;
    reader->dir_count = lump_count;

    if (lump_count_out) *lump_count_out = lump_count;
    if (dir_offset_out) *dir_offset_out = dir_offset;
    DEBUG_LOG("WAD Reader created successfully.\n");
    return reader;
}

void free_wad_reader(WADReader* reader) {
    if (!reader) return;
    DEBUG_LOG("Closing WAD file and freeing WADReader resources.\n");
    fclose(reader->wad_file);
    free(reader->directory);
    free(reader);
}

int get_lump_index(WADReader* reader, const char* name) {
    DEBUG_LOG("Searching for lump: %s\n", name);
    for (int i = 0; i < reader->dir_count; i++) {
        if (strncmp(reader->directory[i].lump_name, name, 8) == 0) {
            DEBUG_LOG("Found lump '%s' at index %d.\n", name, i);
            return i;
        }
    }
    DEBUG_LOG("Lump '%s' not found.\n", name);
    return -1;
}

/* ------------------------
   Binary Dump Utility
   ------------------------ */
void dump_lump_to_file(FILE* wad_file, const LumpInfo* lump, const char* filename) {
    if (lump->lump_size == 0) {
        DEBUG_LOG("Lump '%s' has zero size, skipping binary dump.\n", lump->lump_name);
        return;
    }

    FILE* dump_f = fopen(filename, "w");
    if (!dump_f) {
        DEBUG_LOG("ERROR: Could not open dump file '%s' for writing.\n", filename);
        return;
    }

    DEBUG_LOG("Dumping lump '%s' (%u bytes) to file '%s'...\n", lump->lump_name, lump->lump_size, filename);

    // Read the lump data into a buffer
    uint8_t* buffer = malloc(lump->lump_size);
    if (!buffer) {
        DEBUG_LOG("ERROR: Failed to allocate buffer for lump dump.\n");
        fclose(dump_f);
        return;
    }

    fseek(wad_file, lump->lump_offset, SEEK_SET);
    size_t bytes_read = fread(buffer, 1, lump->lump_size, wad_file);
    if (bytes_read != lump->lump_size) {
        DEBUG_LOG("WARNING: Only read %zu of %u bytes for lump '%s'.\n", bytes_read, lump->lump_size, lump->lump_name);
    }

    // Write a standard hex dump to the file
    fprintf(dump_f, "--- Hex Dump of Lump '%s' (Size: %u bytes, Offset: %u) ---\n", 
            lump->lump_name, lump->lump_size, lump->lump_offset);
    
    for (uint32_t i = 0; i < bytes_read; i += 16) {
        // Print offset
        fprintf(dump_f, "%08X: ", i);

        // Print hex bytes (16 bytes per line)
        for (int j = 0; j < 16; j++) {
            if (i + j < bytes_read) {
                fprintf(dump_f, "%02X ", buffer[i + j]);
            } else {
                fprintf(dump_f, "   "); // Padding
            }
        }
        
        fprintf(dump_f, " "); // Separator

        // Print ASCII characters
        for (int j = 0; j < 16; j++) {
            if (i + j < bytes_read) {
                // Printable character check
                if (buffer[i + j] >= 32 && buffer[i + j] <= 126) {
                    fprintf(dump_f, "%c", buffer[i + j]);
                } else {
                    fprintf(dump_f, "."); // Non-printable
                }
            }
        }
        fprintf(dump_f, "\n");
    }

    free(buffer);
    fclose(dump_f);
    DEBUG_LOG("Successfully dumped lump to '%s'.\n", filename);
}

/* ------------------------

   Individual Lump Loaders

   ------------------------ */



static void load_vertexes(WADReader* reader, WADData* data, LumpInfo* lump) {

    data->vertex_count = lump->lump_size / 4;

    data->vertexes = malloc(sizeof(Vec2) * data->vertex_count);

    for (int i = 0; i < data->vertex_count; i++) {

        int off = lump->lump_offset + i * 4;

        data->vertexes[i].x = (float)read_i16(reader->wad_file, off);

        data->vertexes[i].y = (float)read_i16(reader->wad_file, off + 2);

    }

}



static void load_things(WADReader* reader, WADData* data, LumpInfo* lump) {

    data->thing_count = lump->lump_size / 10;

    data->things = malloc(sizeof(Thing) * data->thing_count);

    for (int i = 0; i < data->thing_count; i++) {

        int off = lump->lump_offset + i * 10;

        data->things[i].pos.x = (float)read_i16(reader->wad_file, off);

        data->things[i].pos.y = (float)read_i16(reader->wad_file, off + 2);

        data->things[i].angle = read_u16(reader->wad_file, off + 4);

        data->things[i].type = read_u16(reader->wad_file, off + 6);

        data->things[i].flags = read_u16(reader->wad_file, off + 8);

    }

}



static void load_linedefs(WADReader* reader, WADData* data, LumpInfo* lump) {

    data->linedef_count = lump->lump_size / 14;

    data->linedefs = malloc(sizeof(Linedef) * data->linedef_count);

    for (int i = 0; i < data->linedef_count; i++) {

        int off = lump->lump_offset + i * 14;

        data->linedefs[i].start_vertex_id = read_u16(reader->wad_file, off);

        data->linedefs[i].end_vertex_id = read_u16(reader->wad_file, off + 2);

        data->linedefs[i].flags = read_u16(reader->wad_file, off + 4);

        data->linedefs[i].line_type = read_u16(reader->wad_file, off + 6);

        data->linedefs[i].sector_tag = read_u16(reader->wad_file, off + 8);

        data->linedefs[i].front_sidedef_id = read_u16(reader->wad_file, off + 10);

        data->linedefs[i].back_sidedef_id = read_u16(reader->wad_file, off + 12);

        data->linedefs[i].front_sidedef = NULL;

        data->linedefs[i].back_sidedef = NULL;

    }

}



static void load_sidedefs(WADReader* reader, WADData* data, LumpInfo* lump) {

    data->sidedef_count = lump->lump_size / 30;

    data->sidedefs = malloc(sizeof(Sidedef) * data->sidedef_count);

    for (int i = 0; i < data->sidedef_count; i++) {

        int off = lump->lump_offset + i * 30;

        data->sidedefs[i].x_offset = read_i16(reader->wad_file, off);

        data->sidedefs[i].y_offset = read_i16(reader->wad_file, off + 2);

        read_string(reader->wad_file, off + 4, data->sidedefs[i].upper_texture, 8);

        read_string(reader->wad_file, off + 12, data->sidedefs[i].lower_texture, 8);

        read_string(reader->wad_file, off + 20, data->sidedefs[i].middle_texture, 8);

        data->sidedefs[i].sector_id = read_u16(reader->wad_file, off + 28);

        data->sidedefs[i].sector = NULL;

    }

}



static void load_sectors(WADReader* reader, WADData* data, LumpInfo* lump) {

    data->sector_count = lump->lump_size / 26;

    data->sectors = malloc(sizeof(Sector) * data->sector_count);

    for (int i = 0; i < data->sector_count; i++) {

        int off = lump->lump_offset + i * 26;

        data->sectors[i].floor_height = read_i16(reader->wad_file, off);

        data->sectors[i].ceil_height = read_i16(reader->wad_file, off + 2);

        read_string(reader->wad_file, off + 4, data->sectors[i].floor_texture, 8);

        read_string(reader->wad_file, off + 12, data->sectors[i].ceil_texture, 8);

        data->sectors[i].light_level = read_u16(reader->wad_file, off + 20);

        data->sectors[i].type = read_u16(reader->wad_file, off + 22);

        data->sectors[i].tag = read_u16(reader->wad_file, off + 24);

    }

}



static void load_segs(WADReader* reader, WADData* data, LumpInfo* lump) {

    data->segment_count = lump->lump_size / 12;

    data->segments = malloc(sizeof(Seg) * data->segment_count);

    for (int i = 0; i < data->segment_count; i++) {

        int off = lump->lump_offset + i * 12;

        data->segments[i].start_vertex_id = read_u16(reader->wad_file, off);

        data->segments[i].end_vertex_id = read_u16(reader->wad_file, off + 2);

        data->segments[i].angle = read_i16(reader->wad_file, off + 4);

        data->segments[i].linedef_id = read_u16(reader->wad_file, off + 6);

        data->segments[i].direction = read_i16(reader->wad_file, off + 8);

        data->segments[i].offset = read_i16(reader->wad_file, off + 10);

    }

}



static void load_subsectors(WADReader* reader, WADData* data, LumpInfo* lump) {

    data->sub_sector_count = lump->lump_size / 4;

    data->sub_sectors = malloc(sizeof(SubSector) * data->sub_sector_count);

    for (int i = 0; i < data->sub_sector_count; i++) {

        int off = lump->lump_offset + i * 4;

        data->sub_sectors[i].seg_count = read_u16(reader->wad_file, off);

        data->sub_sectors[i].first_seg_id = read_u16(reader->wad_file, off + 2);

    }

}



static void load_nodes(WADReader* reader, WADData* data, LumpInfo* lump) {

    data->node_count = lump->lump_size / 28;

    data->nodes = malloc(sizeof(Node) * data->node_count);

    for (int i = 0; i < data->node_count; i++) {

        int off = lump->lump_offset + i * 28;

        data->nodes[i].x_partition = read_i16(reader->wad_file, off);

        data->nodes[i].y_partition = read_i16(reader->wad_file, off + 2);

        data->nodes[i].dx_partition = read_i16(reader->wad_file, off + 4);

        data->nodes[i].dy_partition = read_i16(reader->wad_file, off + 6);

        data->nodes[i].bbox[0].top = read_i16(reader->wad_file, off + 8);

        data->nodes[i].bbox[0].bottom = read_i16(reader->wad_file, off + 10);

        data->nodes[i].bbox[0].left = read_i16(reader->wad_file, off + 12);

        data->nodes[i].bbox[0].right = read_i16(reader->wad_file, off + 14);

        data->nodes[i].bbox[1].top = read_i16(reader->wad_file, off + 16);

        data->nodes[i].bbox[1].bottom = read_i16(reader->wad_file, off + 18);

        data->nodes[i].bbox[1].left = read_i16(reader->wad_file, off + 20);

        data->nodes[i].bbox[1].right = read_i16(reader->wad_file, off + 22);

        data->nodes[i].front_child_id = read_u16(reader->wad_file, off + 24);

        data->nodes[i].back_child_id = read_u16(reader->wad_file, off + 26);

    }

}



static void load_palettes(WADReader* reader, WADData* data) {

    int palette_idx = get_lump_index(reader, "PLAYPAL");

    if (palette_idx < 0) return;

    LumpInfo* lump = &reader->directory[palette_idx];

    data->palette_count = lump->lump_size / sizeof(Palette);

    data->palettes = malloc(lump->lump_size);

    fseek(reader->wad_file, lump->lump_offset, SEEK_SET);

    fread(data->palettes, lump->lump_size, 1, reader->wad_file);

}



static void load_colormaps(WADReader* reader, WADData* data) {

    int colormap_idx = get_lump_index(reader, "COLORMAP");

    if (colormap_idx < 0) return;

    LumpInfo* lump = &reader->directory[colormap_idx];

    data->colormap_count = lump->lump_size / sizeof(ColorMap);

    data->colormaps = malloc(lump->lump_size);

    fseek(reader->wad_file, lump->lump_offset, SEEK_SET);

    fread(data->colormaps, lump->lump_size, 1, reader->wad_file);

}



static void link_map_data(WADData* data) {

    for (int i = 0; i < data->sidedef_count; i++) {

        uint16_t sid = data->sidedefs[i].sector_id;

        if (sid < data->sector_count) {

            data->sidedefs[i].sector = &data->sectors[sid];

        }

    }



    for (int i = 0; i < data->linedef_count; i++) {

        uint16_t f_id = data->linedefs[i].front_sidedef_id;

        uint16_t b_id = data->linedefs[i].back_sidedef_id;

        if (f_id != 0xFFFF) data->linedefs[i].front_sidedef = &data->sidedefs[f_id];

        if (b_id != 0xFFFF) data->linedefs[i].back_sidedef = &data->sidedefs[b_id];

    }



    for (int i = 0; i < data->segment_count; i++) {

        Seg* seg = &data->segments[i];

        seg->start_vertex = &data->vertexes[seg->start_vertex_id];

        seg->end_vertex = &data->vertexes[seg->end_vertex_id];

                Linedef* linedef = &data->linedefs[seg->linedef_id];

                seg->linedef = linedef;

                seg->is_solid = (linedef->back_sidedef_id == 0xFFFF);

        

        



        if (seg->direction == 0) {

            seg->front_sector = linedef->front_sidedef ? linedef->front_sidedef->sector : NULL;

            seg->back_sector = linedef->back_sidedef ? linedef->back_sidedef->sector : NULL;

        } else {

            seg->front_sector = linedef->back_sidedef ? linedef->back_sidedef->sector : NULL;

            seg->back_sector = linedef->front_sidedef ? linedef->front_sidedef->sector : NULL;

        }

    }

}



/* ------------------------

   Main loader

   ------------------------ */

WADData* load_wad_data(const char* path, const char* map_name) {

    WADReader* reader = create_wad_reader(path, NULL, NULL);

    if (!reader) return NULL;



    int map_index = get_lump_index(reader, map_name);

    if (map_index < 0) {

        free_wad_reader(reader);

        return NULL;

    }



    WADData* data = calloc(1, sizeof(WADData));

    if (!data) {

        free_wad_reader(reader);

        return NULL;

    }



    typedef void (*LoadFunc)(WADReader*, WADData*, LumpInfo*);

    struct {

        const char* name;

        LoadFunc func;

    } map_lumps[] = {

        {"VERTEXES", load_vertexes},

        {"THINGS", load_things},

        {"LINEDEFS", load_linedefs},

        {"SIDEDEFS", load_sidedefs},

        {"SECTORS", load_sectors},

        {"SEGS", load_segs},

        {"SSECTORS", load_subsectors},

        {"NODES", load_nodes},

    };



    for (int i = 0; i < sizeof(map_lumps) / sizeof(map_lumps[0]); i++) {

        int lump_idx = get_lump_index(reader, map_lumps[i].name);

        if (lump_idx < 0) {

            DEBUG_LOG("ERROR: Required map lump '%s' not found.\n", map_lumps[i].name);

            free_wad_data(data);

            free_wad_reader(reader);

            return NULL;

        }

        map_lumps[i].func(reader, data, &reader->directory[lump_idx]);

    }



    link_map_data(data);

    load_palettes(reader, data);

    load_colormaps(reader, data);

    load_textures(reader, data);



    free_wad_reader(reader);

    return data;

}

void free_wad_data(WADData* data) {
    if (!data) return;
    DEBUG_LOG("Freeing WADData structures...\n");
    free(data->vertexes);
    free(data->linedefs);
    free(data->sidedefs);
    free(data->nodes);
    free(data->sub_sectors);
    free(data->segments);
    free(data->things);
    free(data->sectors);

    if (data->textures) {
        for (int i = 0; i < data->texture_count; i++) {
            if (data->textures[i].data) {
                free(data->textures[i].data);
            }
        }
        free(data->textures);
    }

    free(data->palettes);
    free(data->colormaps);

    free(data);
    DEBUG_LOG("WADData freed.\n");
}

typedef struct {
    int16_t origin_x;
    int16_t origin_y;
    uint16_t patch;
    uint16_t stepdir;
    uint16_t colormap;
} MapPatch;

typedef struct {
    char name[9];
    uint16_t width;
    uint16_t height;
    uint16_t patch_count;
    MapPatch* patches;
} MapTexture;

void load_textures(WADReader* reader, WADData* data) {
    int texture1_idx = get_lump_index(reader, "TEXTURE1");
    int pnames_idx = get_lump_index(reader, "PNAMES");

    if (texture1_idx < 0 || pnames_idx < 0) {
        DEBUG_LOG("ERROR: TEXTURE1 or PNAMES lump not found.\n");
        return;
    }

    LumpInfo* texture1_lump = &reader->directory[texture1_idx];
    LumpInfo* pnames_lump = &reader->directory[pnames_idx];

    // Read PNAMES
    fseek(reader->wad_file, pnames_lump->lump_offset, SEEK_SET);
    uint32_t pnames_count;
    fread(&pnames_count, sizeof(uint32_t), 1, reader->wad_file);
    char (*pnames)[9] = malloc(pnames_count * 9);
    for (uint32_t i = 0; i < pnames_count; i++) {
        fread(pnames[i], 8, 1, reader->wad_file);
        pnames[i][8] = '\0';
    }

    // Read TEXTURE1
    fseek(reader->wad_file, texture1_lump->lump_offset, SEEK_SET);
    uint32_t texture_count;
    fread(&texture_count, sizeof(uint32_t), 1, reader->wad_file);
    data->texture_count = texture_count;
    data->textures = malloc(sizeof(Texture) * texture_count);

    uint32_t* texture_offsets = malloc(sizeof(uint32_t) * texture_count);
    fread(texture_offsets, sizeof(uint32_t), texture_count, reader->wad_file);

    for (uint32_t i = 0; i < texture_count; i++) {
        fseek(reader->wad_file, texture1_lump->lump_offset + texture_offsets[i], SEEK_SET);
        
        MapTexture mt;
        fread(mt.name, 8, 1, reader->wad_file);
        mt.name[8] = '\0';
        fseek(reader->wad_file, 4, SEEK_CUR); 
        fread(&mt.width, sizeof(uint16_t), 1, reader->wad_file);
        fread(&mt.height, sizeof(uint16_t), 1, reader->wad_file);
        fseek(reader->wad_file, 4, SEEK_CUR); 
        fread(&mt.patch_count, sizeof(uint16_t), 1, reader->wad_file);

        mt.patches = malloc(sizeof(MapPatch) * mt.patch_count);
        fread(mt.patches, sizeof(MapPatch), mt.patch_count, reader->wad_file);

        data->textures[i].width = mt.width;
        data->textures[i].height = mt.height;
        strncpy(data->textures[i].name, mt.name, 8);
        data->textures[i].name[8] = '\0';
        data->textures[i].data = calloc(1, mt.width * mt.height);

        for (uint16_t j = 0; j < mt.patch_count; j++) {
            MapPatch* mp = &mt.patches[j];
            int patch_idx = get_lump_index(reader, pnames[mp->patch]);
            if (patch_idx < 0) continue;

            LumpInfo* patch_lump = &reader->directory[patch_idx];
            fseek(reader->wad_file, patch_lump->lump_offset, SEEK_SET);

            uint16_t patch_width, patch_height;
            int16_t patch_left, patch_top;
            fread(&patch_width, sizeof(uint16_t), 1, reader->wad_file);
            fread(&patch_height, sizeof(uint16_t), 1, reader->wad_file);
            fread(&patch_left, sizeof(int16_t), 1, reader->wad_file);
            fread(&patch_top, sizeof(int16_t), 1, reader->wad_file);
            
            uint32_t* column_offsets = malloc(sizeof(uint32_t) * patch_width);
            fread(column_offsets, sizeof(uint32_t), patch_width, reader->wad_file);

            for (int k = 0; k < patch_width; k++) {
                fseek(reader->wad_file, patch_lump->lump_offset + column_offsets[k], SEEK_SET);
                
                uint8_t row_start;
                while ((row_start = fgetc(reader->wad_file)) != 0xFF) {
                    uint8_t pixel_count = fgetc(reader->wad_file);
                    fgetc(reader->wad_file); 
                    
                    for (int l = 0; l < pixel_count; l++) {
                        int x = mp->origin_x + k;
                        int y = mp->origin_y + row_start + l;

                        if (x >= 0 && x < mt.width && y >= 0 && y < mt.height) {
                            data->textures[i].data[y * mt.width + x] = fgetc(reader->wad_file);
                        } else {
                            fgetc(reader->wad_file);
                        }
                    }
                    fgetc(reader->wad_file);
                }
            }
            free(column_offsets);
        }
        free(mt.patches);
    }

    free(texture_offsets);
    free(pnames);
}
