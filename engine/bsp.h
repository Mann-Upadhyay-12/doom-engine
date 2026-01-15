//engine/bsp.h
#ifndef BSP_H
#define BSP_H

#include "basic.h"
#include "utils.h"

#define SUB_SECTOR_IDENTIFIER 0x8000

BSP* create_bsp(DoomEngine* engine);
void free_bsp(BSP* bsp);
void bsp_update(BSP* bsp);
float bsp_get_sub_sector_height(BSP* bsp);
int angle_to_x(float angle);
bool add_segment_to_fov(BSP* bsp, Vec2 vertex1, Vec2 vertex2, int* x1, int* x2, float* rw_angle1);
void render_sub_sector(BSP* bsp, int sub_sector_id);
bool check_bbox(BSP* bsp, BBox bbox);
void render_bsp_node(BSP* bsp, int node_id);
bool is_on_back_side(BSP* bsp, Node* node);
int find_subsector(BSP* bsp, Vec2 pos);
Sector* get_subsector_sector(BSP* bsp, int subsector_id);
float bsp_get_sub_sector_ceil_height(BSP* bsp) ;
#endif
