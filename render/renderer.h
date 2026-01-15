//render/renderer.h
#ifndef RENDERER_H
#define RENDERER_H

#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdbool.h>
#include "basic.h"  // Contains Vec2, Seg, Sector, etc.
#include "loadmap.h"

// Forward declarations
typedef struct DoomEngine DoomEngine;

// ====== DEFINES ======
// --- Color Generation ---
// Use a prime number for hashing to distribute colors. 16777619 is a good choice.
#define HASH_PRIME 16777619u
// Control the range and brightness of the generated colors.
#define COLOR_RANGE 156
#define COLOR_OFFSET 100
// Define bit shifts for generating different color components from the same hash.
#define G_SHIFT 8
#define B_SHIFT 16
#define MAX_LIGHT_LEVEL 255.0f

// --- 2D Map Colors ---
#define LINEDEF_COLOR_R 255
#define LINEDEF_COLOR_G 0
#define LINEDEF_COLOR_B 0
#define PLAYER_COLOR_R 255
#define PLAYER_COLOR_G 165
#define PLAYER_COLOR_B 0
#define FOV_COLOR_R 255
#define FOV_COLOR_G 255
#define FOV_COLOR_B 0
#define SEG_COLOR_R 0
#define SEG_COLOR_G 255
#define SEG_COLOR_B 0
#define BBOX_FRONT_COLOR_R 0
#define BBOX_FRONT_COLOR_G 255
#define BBOX_FRONT_COLOR_B 0
#define BBOX_BACK_COLOR_R 255
#define BBOX_BACK_COLOR_G 0
#define BBOX_BACK_COLOR_B 0
#define NODE_LINE_COLOR_R 0
#define NODE_LINE_COLOR_G 0
#define NODE_LINE_COLOR_B 255

// --- 2D Map Geometry ---
#define PLAYER_RECT_SIZE 10
#define ANGLE_OFFSET 90.0f
#define REMAP_OUT_MIN_2D 30
#define REMAP_OUT_MIN_3D 10


// ====== FUNCTION DECLARATIONS ======
float remap_x(MapRenderer* renderer, float n);
float remap_y(MapRenderer* renderer, float n);
MapRenderer* create_map_renderer(DoomEngine* engine);
void free_map_renderer(MapRenderer* renderer);
void get_color(int seed, uint16_t light_level, Uint8* r, Uint8* g, Uint8* b);
void draw_linedefs(MapRenderer* renderer);
void draw_player_pos(MapRenderer* renderer);
void draw_seg(MapRenderer* renderer, Seg* seg, int sub_sector_id);


void draw_bbox(MapRenderer* renderer, BBox* bbox, Uint8 r, Uint8 g, Uint8 b);
void draw_node(MapRenderer* renderer, int node_id);
void map_renderer_draw(MapRenderer* renderer);
ViewRenderer* create_view_renderer(DoomEngine* engine);
void free_view_renderer(ViewRenderer* renderer);

void draw_vline(ViewRenderer* renderer, int x, int y1, int y2, const char* tex, uint16_t light) ;
Texture* get_texture_by_name(WADData* wad_data, const char* name);
unsigned int hash_string(const char* str);
#endif // RENDERER_H