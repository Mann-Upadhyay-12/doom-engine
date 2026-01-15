//engine/traverse_bsp.h
#ifndef TRAVERSE_BSP_H
#define TRAVERSE_BSP_H

#include "basic.h"

SegHandler* create_seg_handler(DoomEngine* engine);
void free_seg_handler(SegHandler* handler);
void seg_handler_update(SegHandler* handler);
float scale_from_global_angle(SegHandler* handler, int x, float rw_normal_angle, float rw_distance);
void draw_solid_wall_range(SegHandler* handler, int x1, int x2) ;
void draw_portal_wall_range(SegHandler* handler, int x1, int x2); // Add pitch_offset
void clip_solid_walls(SegHandler* handler, int x1, int x2);
void clip_portal_walls(SegHandler* handler, int x1, int x2);
void classify_segment(SegHandler* handler, Seg* segment, int x1, int x2, float rw_angle1); // Add pitch_offset
#endif
