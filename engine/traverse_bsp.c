//engine/traverse_bsp.c
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "traverse_bsp.h"
#include "../render/renderer.h"

#define PLAYER_HEIGHT_UPDATE_SPEED 200.0f

SegHandler* create_seg_handler(DoomEngine* engine) {
    SegHandler* handler = malloc(sizeof(SegHandler));
    if (!handler) return NULL;
    
    handler->engine = engine;
    handler->wad_data = engine->wad_data;
    handler->player_pos = &engine->player->state.pos;
    handler->player_angle = &engine->player->state.angle;
    handler->player_height = engine->player->state.height;
    handler->seg = NULL;
    handler->rw_angle1 = 0.0;
    handler->screen_range = malloc((WIDTH + 1) * sizeof(bool));
    handler->x_to_angle = malloc((WIDTH + 1) * sizeof(float));
    handler->upper_clip = malloc((WIDTH + 1) * sizeof(int));
    handler->lower_clip = malloc((WIDTH + 1)* sizeof(int));

    for (int i = 0; i <= WIDTH; i++) {
        handler->x_to_angle[i] = atan((H_WIDTH - i) / SCREEN_DIST) * 180.0 / M_PI;
    }
    
    printf("LOG: SegHandler created\n");
    return handler;
}

void free_seg_handler(SegHandler* handler) {
    if (!handler) return;
    free(handler->screen_range);
    free(handler->x_to_angle);
    free(handler->upper_clip);
    free(handler->lower_clip);
    free(handler);
}

void seg_handler_update(SegHandler* handler) {
    float target_height = handler->engine->player->state.height;
    float speed = PLAYER_HEIGHT_UPDATE_SPEED * handler->engine->dt;
    
    if (fabs(handler->player_height - target_height) < speed) {
        handler->player_height = target_height;
    } else if (handler->player_height < target_height) {
        handler->player_height += speed;
    } else {
        handler->player_height -= speed;
    }

    for (int i = 0; i < WIDTH; i++) {
        handler->upper_clip[i] = -1;
        handler->lower_clip[i] = HEIGHT;
        handler->screen_range[i] = true;
    }
}

float scale_from_global_angle(SegHandler* handler, int x, float rw_normal_angle, float rw_distance) {
    float x_angle = handler->x_to_angle[x];
    float num = SCREEN_DIST * cos((rw_normal_angle - x_angle - *handler->player_angle) * M_PI / 180.0);
    float den = rw_distance * cos(x_angle * M_PI / 180.0);
    float scale = num / den;
    return fmin(MAX_SCALE, fmax(MIN_SCALE, scale));
}

void draw_solid_wall_range(SegHandler* handler, int x1, int x2) {
    Seg* seg = handler->seg;
    Sector* front_sector = seg->front_sector;
    Sidedef* side = seg->linedef->front_sidedef;
    float seg_angle_deg = (float)seg->angle * (360.0f / 65536.0f);
    seg_angle_deg = norm_angle(seg_angle_deg);

    float rw_normal_angle = norm_angle(seg_angle_deg + 90.0f);
    float offset_angle = rw_normal_angle - handler->rw_angle1;
    float hypotenuse = vec2_dist(*handler->player_pos, *seg->start_vertex);
    float rw_distance = hypotenuse * cos(offset_angle * M_PI / 180.0);
    if (rw_distance < 0.001f) return;
    float rw_scale1 = scale_from_global_angle(handler, x1, rw_normal_angle, rw_distance);
    float rw_scale_step = (x2 > x1)
        ? (scale_from_global_angle(handler, x2, rw_normal_angle, rw_distance) - rw_scale1) / (x2 - x1)
        : 0;

    float world_front_z1 = front_sector->ceil_height - handler->player_height;
    float world_front_z2 = front_sector->floor_height - handler->player_height;

    bool b_draw_wall = strcmp(side->middle_texture, "-") != 0;
    bool b_draw_ceil = world_front_z1 >= 0;
    bool b_draw_floor = world_front_z2 <= 0;

    float wall_y1 = H_HEIGHT - world_front_z1 * rw_scale1;
    float wall_y1_step = -rw_scale_step * world_front_z1;
    float wall_y2 = H_HEIGHT - world_front_z2 * rw_scale1;
    float wall_y2_step = -rw_scale_step * world_front_z2;

    for (int x = x1; x < x2; x++) {
        int draw_wall_y1 = (int)wall_y1 - 1;
        int draw_wall_y2 = (int)wall_y2;

        if (b_draw_ceil) {
            int cy1 = handler->upper_clip[x] + 1;
            int cy2 = (int)fmin(draw_wall_y1 - 1, handler->lower_clip[x] - 1);
            draw_vline(handler->engine->view_renderer, x, cy1, cy2,
                       front_sector->ceil_texture, front_sector->light_level);
        }

        if (b_draw_wall) {
            int wy1 = (int)fmax(draw_wall_y1, handler->upper_clip[x] + 1);
            int wy2 = (int)fmin(draw_wall_y2, handler->lower_clip[x] - 1);
            draw_vline(handler->engine->view_renderer, x, wy1, wy2,
                       side->middle_texture, front_sector->light_level);
        }

        if (b_draw_floor) {
            int fy1 = (int)fmax(draw_wall_y2 + 1, handler->upper_clip[x] + 1);
            int fy2 = handler->lower_clip[x] - 1;
            draw_vline(handler->engine->view_renderer, x, fy1, fy2,
                       front_sector->floor_texture, front_sector->light_level);
        }

        wall_y1 += wall_y1_step;
        wall_y2 += wall_y2_step;
    }
}

void draw_portal_wall_range(SegHandler* handler, int x1, int x2) {
    Seg* seg = handler->seg;
    Sector* front_sector = seg->front_sector;
    float seg_angle_deg = (float)seg->angle * (360.0f / 65536.0f);
    seg_angle_deg = norm_angle(seg_angle_deg);
    Sector* back_sector = seg->back_sector;
    Sidedef* side = seg->linedef->front_sidedef;
    
    float rw_normal_angle = norm_angle(seg_angle_deg + 90.0f);
    float offset_angle = rw_normal_angle - handler->rw_angle1;
    float hypotenuse = vec2_dist(*handler->player_pos, *seg->start_vertex);
    float rw_distance = hypotenuse * cos(offset_angle * M_PI / 180.0);
    if (rw_distance < 0.001f) return;
    float rw_scale = scale_from_global_angle(handler, x1, rw_normal_angle, rw_distance);
    float rw_scale_step = (x2 > x1) 
        ? (scale_from_global_angle(handler, x2, rw_normal_angle, rw_distance) - rw_scale) / (x2 - x1) 
        : 0;
    
    float world_front_z1 = front_sector->ceil_height - handler->player_height;
    float world_back_z1 = back_sector->ceil_height - handler->player_height;
    float world_front_z2 = front_sector->floor_height - handler->player_height;
    float world_back_z2 = back_sector->floor_height - handler->player_height;
    
    bool b_draw_upper_wall = strcmp(side->upper_texture, "-") != 0 && world_back_z1 < world_front_z1;
    bool b_draw_ceil = world_front_z1 >= 0 && 
                      (world_front_z1 != world_back_z1 || 
                       front_sector->light_level != back_sector->light_level || 
                       strcmp(front_sector->ceil_texture, back_sector->ceil_texture) != 0);
    bool b_draw_lower_wall = strcmp(side->lower_texture, "-") != 0 && world_back_z2 > world_front_z2;
    bool b_draw_floor = world_front_z2 <= 0 && 
                       (world_front_z2 != world_back_z2 || 
                        strcmp(front_sector->floor_texture, back_sector->floor_texture) != 0 || 
                        front_sector->light_level != back_sector->light_level);
    
    if (!b_draw_upper_wall && !b_draw_ceil && !b_draw_lower_wall && !b_draw_floor) return;
    
    float wall_y1 = H_HEIGHT - world_front_z1 * rw_scale;
    float wall_y1_step = -rw_scale_step * world_front_z1;
    float wall_y2 = H_HEIGHT - world_front_z2 * rw_scale;
    float wall_y2_step = -rw_scale_step * world_front_z2;
    float portal_y1 = b_draw_upper_wall 
        ? (world_back_z1 > world_front_z2 ? H_HEIGHT - world_back_z1 * rw_scale : wall_y2) 
        : 0;
    float portal_y1_step = b_draw_upper_wall 
        ? (world_back_z1 > world_front_z2 ? -rw_scale_step * world_back_z1 : wall_y2_step) 
        : 0;
    float portal_y2 = b_draw_lower_wall 
        ? (world_back_z2 < world_front_z1 ? H_HEIGHT - world_back_z2 * rw_scale : wall_y1) 
        : 0;
    float portal_y2_step = b_draw_lower_wall 
        ? (world_back_z2 < world_front_z1 ? -rw_scale_step * world_back_z2 : wall_y1_step) 
        : 0;

    for (int x = x1; x < x2; x++) {
        int draw_wall_y1 = (int)wall_y1 - 1;
        int draw_wall_y2 = (int)wall_y2;
        
        if (b_draw_upper_wall) {
            int draw_upper_wall_y1 = (int)wall_y1 - 1;
            int draw_upper_wall_y2 = (int)portal_y1;
            
            if (b_draw_ceil) {
                int cy1 = handler->upper_clip[x] + 1;
                int cy2 = (int)fmin(draw_wall_y1 - 1, handler->lower_clip[x] - 1);
                draw_vline(handler->engine->view_renderer, x, cy1, cy2, 
                          front_sector->ceil_texture, front_sector->light_level);
            }
            
            int wy1 = (int)fmax(draw_upper_wall_y1, handler->upper_clip[x] + 1);
            int wy2 = (int)fmin(draw_upper_wall_y2, handler->lower_clip[x] - 1);
            draw_vline(handler->engine->view_renderer, x, wy1, wy2, 
                      side->upper_texture, front_sector->light_level);
            
            if (handler->upper_clip[x] < wy2) handler->upper_clip[x] = wy2;
            portal_y1 += portal_y1_step;
            
        } else if (b_draw_ceil) {
            int cy1 = handler->upper_clip[x] + 1;
            int cy2 = (int)fmin(draw_wall_y1 - 1, handler->lower_clip[x] - 1);
            draw_vline(handler->engine->view_renderer, x, cy1, cy2,
                      front_sector->ceil_texture, front_sector->light_level);
            if (handler->upper_clip[x] < cy2) handler->upper_clip[x] = cy2;
        }
        
        if (b_draw_lower_wall) {
            if (b_draw_floor) {
                int fy1 = (int)fmax(draw_wall_y2 + 1, handler->upper_clip[x] + 1);
                int fy2 = handler->lower_clip[x] - 1;
                draw_vline(handler->engine->view_renderer, x, fy1, fy2, 
                          front_sector->floor_texture, front_sector->light_level);
            }
            
            int draw_lower_wall_y1 = (int)portal_y2 - 1;
            int draw_lower_wall_y2 = (int)wall_y2;
            int wy1 = (int)fmax(draw_lower_wall_y1, handler->upper_clip[x] + 1);
            int wy2 = (int)fmin(draw_lower_wall_y2, handler->lower_clip[x] - 1);
            draw_vline(handler->engine->view_renderer, x, wy1, wy2, 
                      side->lower_texture, front_sector->light_level);
            
            if (handler->lower_clip[x] > wy1) handler->lower_clip[x] = wy1;
            portal_y2 += portal_y2_step;
            
        } else if (b_draw_floor) {
            int fy1 = (int)fmax(draw_wall_y2 + 1, handler->upper_clip[x] + 1);
            int fy2 = handler->lower_clip[x] - 1;
            draw_vline(handler->engine->view_renderer, x, fy1, fy2, 
                      front_sector->floor_texture, front_sector->light_level);
            if (handler->lower_clip[x] > fy1) handler->lower_clip[x] = fy1;
        }
        
        wall_y1 += wall_y1_step;
        wall_y2 += wall_y2_step;
    }
}

void clip_solid_walls(SegHandler* handler, int x_start, int x_end) {
    bool any_visible = false;
    for (int x = x_start; x < x_end; x++) {
        if (handler->screen_range[x]) {
            any_visible = true;
            break;
        }
    }
    if (!any_visible) {
        return;
    }
    
    if (x_start == x_end) {
        draw_solid_wall_range(handler, x_start, x_end);
    } else {
        int first_x = -1;
        for (int x = x_start; x < x_end; x++) {
            if (handler->screen_range[x]) {
                if (first_x == -1) first_x = x;
            } else if (first_x != -1) {
                draw_solid_wall_range(handler, first_x, x);
                first_x = -1;
            }
        }
        if (first_x != -1) {
            draw_solid_wall_range(handler, first_x, x_end);
        }
    }
    
    for (int x = x_start; x < x_end; x++) {
        handler->screen_range[x] = false;
    }
}

void clip_portal_walls(SegHandler* handler, int x_start, int x_end) {
    bool any_visible = false;
    for (int x = x_start; x < x_end; x++) {
        if (handler->screen_range[x]) {
            any_visible = true;
            break;
        }
    }
    if (!any_visible) return;
    
    if (x_start == x_end) {
        draw_portal_wall_range(handler, x_start, x_end);
    } else {
        int first_x = -1;
        for (int x = x_start; x < x_end; x++) {
            if (handler->screen_range[x]) {
                if (first_x == -1) first_x = x;
            } else if (first_x != -1) {
                draw_portal_wall_range(handler, first_x, x);
                first_x = -1;
            }
        }
        if (first_x != -1) {
            draw_portal_wall_range(handler, first_x, x_end);
        }
    }
}

void classify_segment(SegHandler* handler, Seg* segment, int x1, int x2, float rw_angle1) {
    handler->seg = segment;
    handler->rw_angle1 = rw_angle1;

    if (x1 < 0) x1 = 0;
    if (x2 >= WIDTH) x2 = WIDTH - 1;
    if (x1 >= x2) return;

    if (!segment->back_sector) {
        clip_solid_walls(handler, x1, x2);
        return;
    }
    
    if (segment->front_sector->ceil_height != segment->back_sector->ceil_height ||
        segment->front_sector->floor_height != segment->back_sector->floor_height) {
        clip_portal_walls(handler, x1, x2);
        return;
    }
    
    if (strcmp(segment->back_sector->ceil_texture, segment->front_sector->ceil_texture) == 0 &&
        strcmp(segment->back_sector->floor_texture, segment->front_sector->floor_texture) == 0 &&
        segment->back_sector->light_level == segment->front_sector->light_level &&
        strcmp(segment->linedef->front_sidedef->middle_texture, "-") == 0) {
        return;
    }
    
    clip_portal_walls(handler, x1, x2);
}
