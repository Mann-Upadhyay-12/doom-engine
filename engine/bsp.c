// engine/bsp.c
#include <stdlib.h>
#include <math.h>
#include "bsp.h"
#include "../render/renderer.h"
#include "../engine/utils.h"
#include "traverse_bsp.h"

#define SUB_SECTOR_IDENTIFIER 0x8000

// ----------------------------------------------

BSP* create_bsp(DoomEngine* engine) {
    BSP* bsp = malloc(sizeof(BSP));
    if (!bsp) return NULL;
    bsp->engine = engine;
    bsp->player_pos = &engine->player->state.pos;
    bsp->player_angle = &engine->player->state.angle;
    bsp->player_pitch = &engine->player->state.pitch; // Add pitch reference
    bsp->player_height = engine->player->state.height;
    bsp->nodes = engine->wad_data->nodes;
    bsp->sub_sectors = engine->wad_data->sub_sectors;
    bsp->segs = engine->wad_data->segments;
    bsp->node_count = engine->wad_data->node_count;
    bsp->sub_sector_count = engine->wad_data->sub_sector_count;
    bsp->segment_count = engine->wad_data->segment_count;
    bsp->root_node_id = bsp->node_count - 1;
    bsp->is_traverse_bsp = true;
    return bsp;
}

void free_bsp(BSP* bsp) {
    free(bsp);
}

void bsp_update(BSP* bsp) {
    bsp->is_traverse_bsp = true;
    render_bsp_node(bsp, bsp->root_node_id);
}

float bsp_get_sub_sector_height(BSP* bsp) {
    int sub_sector_id = bsp->root_node_id;

    while (!(sub_sector_id & SUB_SECTOR_IDENTIFIER)) {
        Node* node = &bsp->nodes[sub_sector_id];
        if (is_on_back_side(bsp, node)) {
            sub_sector_id = node->back_child_id;
        } else {
            sub_sector_id = node->front_child_id;
        }
    }

    SubSector* sub_sector = &bsp->sub_sectors[sub_sector_id & ~SUB_SECTOR_IDENTIFIER];
    Seg* seg = &bsp->segs[sub_sector->first_seg_id];

    if (!seg || !seg->front_sector)
        return 0.0f;

    return seg->front_sector->floor_height;
}

float bsp_get_sub_sector_ceil_height(BSP* bsp) {
    int sub_sector_id = bsp->root_node_id;

    while (!(sub_sector_id & SUB_SECTOR_IDENTIFIER)) {
        Node* node = &bsp->nodes[sub_sector_id];
        if (is_on_back_side(bsp, node)) {
            sub_sector_id = node->back_child_id;
        } else {
            sub_sector_id = node->front_child_id;
        }
    }
    SubSector* sub_sector = &bsp->sub_sectors[sub_sector_id & ~SUB_SECTOR_IDENTIFIER];
    Seg* seg = &bsp->segs[sub_sector->first_seg_id];
    if (!seg || !seg->front_sector)
        return 0.0f;

    return seg->front_sector->ceil_height;
}

// Convert a view angle (relative to the player's view) to an x-coordinate on the screen.
int angle_to_x(float angle) {
    return (int)(H_WIDTH - tanf(angle * M_PI / 180.0f) * SCREEN_DIST);
}

bool add_segment_to_fov(BSP* bsp, Vec2 vertex1, Vec2 vertex2, int* x1, int* x2, float* rw_angle1) {
    float angle1 = point_to_angle(vertex1, *bsp->player_pos);
    float angle2 = point_to_angle(vertex2, *bsp->player_pos);
    float span = norm_angle(angle1 - angle2);

    if (span >= 180.0) return false;

    *rw_angle1 = angle1;
    
    angle1 -= *bsp->player_angle;
    angle2 -= *bsp->player_angle;
    
    angle1 = norm_angle(angle1 + 180.0) - 180.0;
    angle2 = norm_angle(angle2 + 180.0) - 180.0;

    float span1 = norm_angle(angle1 + H_FOV);
    if (span1 > FOV) {
        if (span1 >= span + FOV) return false;
        angle1 = H_FOV;
    }

    float span2 = norm_angle(H_FOV - angle2);
    if (span2 > FOV) {
        if (span2 >= span + FOV) return false;
        angle2 = -H_FOV;
    }

    *x1 = angle_to_x(angle1);
    *x2 = angle_to_x(angle2);

    if (*x1 < 0) *x1 = 0;
    if (*x1 >= WIDTH) *x1 = WIDTH - 1;
    if (*x2 < 0) *x2 = 0;
    if (*x2 >= WIDTH) *x2 = WIDTH - 1;

    if (*x1 >= *x2) return false;

    return true;
}

void render_sub_sector(BSP* bsp, int sub_sector_id) {
    SubSector* sub_sector = &bsp->sub_sectors[sub_sector_id];
    
    // Calculate vertical offset based on pitch
    float pitch_rad = *bsp->player_pitch * M_PI / 180.0f;
    float pitch_offset = tanf(pitch_rad) * SCREEN_DIST; // Vertical shift in pixels
    #ifdef DEBUG_PLAYER_HEIGHT
    printf("Rendering subsector %d with pitch=%.2f, offset=%.2f\n", sub_sector_id, *bsp->player_pitch, pitch_offset);
    #endif
    
    for (int i = 0; i < sub_sector->seg_count; i++) {
        Seg* seg = &bsp->segs[sub_sector->first_seg_id + i];
        int x1, x2;
        float rw_angle1;
        
        if (add_segment_to_fov(bsp, *seg->start_vertex, *seg->end_vertex, &x1, &x2, &rw_angle1)) {
            if (bsp->engine->view_2d) {
                draw_seg(bsp->engine->map_renderer, seg, sub_sector_id);
            } else {
                // Pass pitch_offset to classify_segment for vertical adjustment
                classify_segment(bsp->engine->seg_handler, seg, x1, x2, rw_angle1 );
            }
        }
    }
}

bool check_bbox(BSP* bsp, BBox bbox) {
    // Check if player is inside the bbox, if so, it's always visible
    if (bsp->player_pos->x >= bbox.left && bsp->player_pos->x <= bbox.right &&
        bsp->player_pos->y >= bbox.bottom && bsp->player_pos->y <= bbox.top) {
        return true;
    }

    // Frustum planes
    float angle1 = (*bsp->player_angle - H_FOV) * M_PI / 180.0f;
    float angle2 = (*bsp->player_angle + H_FOV) * M_PI / 180.0f;

    Vec2 n1 = {-sinf(angle1), cosf(angle1)}; // Normal for left plane
    Vec2 n2 = {sinf(angle2), -cosf(angle2)}; // Normal for right plane

    Vec2 corners[4] = {
        {bbox.left, bbox.bottom},
        {bbox.right, bbox.bottom},
        {bbox.left, bbox.top},
        {bbox.right, bbox.top}
    };

    // Check against left plane
    int out1 = 0;
    for (int i = 0; i < 4; i++) {
        Vec2 p = vec2_sub(corners[i], *bsp->player_pos);
        if (vec2_dot(p, n1) < 0) {
            out1++;
        }
    }
    if (out1 == 4) return false; // All corners outside left plane

    // Check against right plane
    int out2 = 0;
    for (int i = 0; i < 4; i++) {
        Vec2 p = vec2_sub(corners[i], *bsp->player_pos);
        if (vec2_dot(p, n2) < 0) {
            out2++;
        }
    }
    if (out2 == 4) return false; // All corners outside right plane

    return true;
}

void render_bsp_node(BSP* bsp, int node_id) {
    if (!bsp->is_traverse_bsp) return;

    if (node_id >= SUB_SECTOR_IDENTIFIER) {
        render_sub_sector(bsp, node_id - SUB_SECTOR_IDENTIFIER);
        return;
    }

    Node* node = &bsp->nodes[node_id];
    if (is_on_back_side(bsp, node)) {
        render_bsp_node(bsp, node->back_child_id);
        if (check_bbox(bsp, node->bbox[0])) {
            render_bsp_node(bsp, node->front_child_id);
        }
    } else {
        render_bsp_node(bsp, node->front_child_id);
        if (check_bbox(bsp, node->bbox[1])) {
            render_bsp_node(bsp, node->back_child_id);
        }
    }
}

bool is_on_back_side(BSP* bsp, Node* node) {
    float px = bsp->player_pos->x;
    float py = bsp->player_pos->y;
    float dx = px - node->x_partition;
    float dy = py - node->y_partition;

    float nx = node->dy_partition;
    float ny = -node->dx_partition;

    float side = dx * nx + dy * ny;
    return (side <= 0);
}

int find_subsector(BSP* bsp, Vec2 pos) {
    int node_id = bsp->root_node_id;
    while (!(node_id & SUB_SECTOR_IDENTIFIER)) {
        Node* node = &bsp->nodes[node_id];
        float dx = pos.x - node->x_partition;
        float dy = pos.y - node->y_partition;
        float side = dx * node->dy_partition - dy * node->dx_partition;
        node_id = (side < 0) ? node->back_child_id : node->front_child_id;
    }
    return node_id & ~SUB_SECTOR_IDENTIFIER;
}

Sector* get_subsector_sector(BSP* bsp, int subsector_id) {
    SubSector* sub = &bsp->sub_sectors[subsector_id];
    if (sub->seg_count > 0) {
        Seg* seg = &bsp->segs[sub->first_seg_id];
        return seg->front_sector;
    }
    return NULL;
}
