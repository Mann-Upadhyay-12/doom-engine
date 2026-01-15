//render/renderer.c
#include <SDL2/SDL.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include "renderer.h"
#include "../engine/utils.h"

float remap_x(MapRenderer* renderer, float n) {
    SDL_Rect vp;
    SDL_RenderGetViewport(renderer->engine->view_renderer->renderer, &vp);
    float out_min = renderer->engine->view_2d ? REMAP_OUT_MIN_2D : REMAP_OUT_MIN_3D;
    float out_max = vp.w - out_min;
    n = fmax(renderer->x_min, fmin(n, renderer->x_max));
    return (n - renderer->x_min) * (out_max - out_min) / (renderer->x_max - renderer->x_min) + out_min;
}
float remap_y(MapRenderer* renderer, float n) {
    SDL_Rect vp;
    SDL_RenderGetViewport(renderer->engine->view_renderer->renderer, &vp);
    float out_min = renderer->engine->view_2d ? REMAP_OUT_MIN_2D : REMAP_OUT_MIN_3D;
    float out_max = vp.h - out_min;
    n = fmax(renderer->y_min, fmin(n, renderer->y_max));
    return vp.h - ((n - renderer->y_min) * (out_max - out_min) / (renderer->y_max - renderer->y_min) + out_min);
}
MapRenderer* create_map_renderer(DoomEngine* engine) {
    printf("LOG: Entering create_map_renderer.\n");
    MapRenderer* renderer = malloc(sizeof(MapRenderer));
    if (!renderer) {
        perror("Failed to allocate MapRenderer");
        return NULL;
    }
    renderer->engine = engine;
    renderer->vertexes = malloc(engine->wad_data->vertex_count * sizeof(Vec2));
    if (!renderer->vertexes) {
        perror("Failed to allocate vertexes");
        free(renderer);
        return NULL;
    }
    renderer->vertex_count = engine->wad_data->vertex_count;
    // Find map bounds
    float x_min = engine->wad_data->vertexes[0].x;
    float x_max = x_min;
    float y_min = engine->wad_data->vertexes[0].y;
    float y_max = y_min;
    for (int i = 1; i < renderer->vertex_count; i++) {
        float x = engine->wad_data->vertexes[i].x;
        float y = engine->wad_data->vertexes[i].y;
        if (x < x_min) x_min = x;
        if (x > x_max) x_max = x;
        if (y < y_min) y_min = y;
        if (y > y_max) y_max = y;
    }
    renderer->x_min = x_min;
    renderer->x_max = x_max;
    renderer->y_min = y_min;
    renderer->y_max = y_max;
    printf("LOG: Map bounds calculated: X=[%f, %f], Y=[%f, %f].\n", x_min, x_max, y_min, y_max);
    // Copy vertexes
    for (int i = 0; i < renderer->vertex_count; i++) {
        renderer->vertexes[i].x = engine->wad_data->vertexes[i].x;
        renderer->vertexes[i].y = engine->wad_data->vertexes[i].y;
    }
    printf("LOG: Vertexes copied. Exiting create_map_renderer.\n");
    return renderer;
}
void free_map_renderer(MapRenderer* renderer) {
    printf("LOG: Freeing MapRenderer.\n");
    free(renderer->vertexes);
    free(renderer);
}

void get_color(int seed, uint16_t light_level, Uint8* r, Uint8* g, Uint8* b) {
    float l = light_level / MAX_LIGHT_LEVEL;
    unsigned int hash = (unsigned int)seed * HASH_PRIME;
    *r = (Uint8)(((hash) % COLOR_RANGE + COLOR_OFFSET) * l);
    *g = (Uint8)(((hash >> G_SHIFT) % COLOR_RANGE + COLOR_OFFSET) * l);
    *b = (Uint8)(((hash >> B_SHIFT) % COLOR_RANGE + COLOR_OFFSET) * l);
}

void draw_linedefs(MapRenderer* renderer) {
     SDL_SetRenderDrawColor(renderer->engine->view_renderer->renderer, LINEDEF_COLOR_R, LINEDEF_COLOR_G, LINEDEF_COLOR_B, 255);
     for (int i = 0; i < renderer->engine->wad_data->linedef_count; i++) {
        Linedef* line = &renderer->engine->wad_data->linedefs[i];
        float x1 = remap_x(renderer, renderer->vertexes[line->start_vertex_id].x);
        float y1 = remap_y(renderer, renderer->vertexes[line->start_vertex_id].y);
        float x2 = remap_x(renderer, renderer->vertexes[line->end_vertex_id].x);
        float y2 = remap_y(renderer, renderer->vertexes[line->end_vertex_id].y);
        SDL_RenderDrawLine(renderer->engine->view_renderer->renderer, (int)x1, (int)y1, (int)x2, (int)y2);
    }
}

void draw_player_pos(MapRenderer* renderer) {
    // Player Position
    float px = remap_x(renderer, renderer->engine->player->state.pos.x);
    float py = remap_y(renderer, renderer->engine->player->state.pos.y);
   
    SDL_SetRenderDrawColor(renderer->engine->view_renderer->renderer, PLAYER_COLOR_R, PLAYER_COLOR_G, PLAYER_COLOR_B, 255);
    SDL_Rect rect = { (int)px - (PLAYER_RECT_SIZE / 2), (int)py - (PLAYER_RECT_SIZE / 2), PLAYER_RECT_SIZE, PLAYER_RECT_SIZE };
    SDL_RenderFillRect(renderer->engine->view_renderer->renderer, &rect);

    // Draw FOV
    float angle_degrees = -renderer->engine->player->state.angle + ANGLE_OFFSET;
    float len_ray = HEIGHT;
    float angle1_rad = (angle_degrees - H_FOV) * M_PI / 180.0;
    float sin_a1 = sin(angle1_rad);
    float cos_a1 = cos(angle1_rad);
   
    float map_x1 = renderer->engine->player->state.pos.x + len_ray * sin_a1;
    float map_y1 = renderer->engine->player->state.pos.y + len_ray * cos_a1;
    float x1 = remap_x(renderer, map_x1);
    float y1 = remap_y(renderer, map_y1);
    float angle2_rad = (angle_degrees + H_FOV) * M_PI / 180.0;
    float sin_a2 = sin(angle2_rad);
    float cos_a2 = cos(angle2_rad);
    float map_x2 = renderer->engine->player->state.pos.x + len_ray * sin_a2;
    float map_y2 = renderer->engine->player->state.pos.y + len_ray * cos_a2;
    float x2 = remap_x(renderer, map_x2);
    float y2 = remap_y(renderer, map_y2);
    SDL_SetRenderDrawColor(renderer->engine->view_renderer->renderer, FOV_COLOR_R, FOV_COLOR_G, FOV_COLOR_B, 255);
    SDL_RenderDrawLine(renderer->engine->view_renderer->renderer, (int)px, (int)py, (int)x1, (int)y1);
    SDL_RenderDrawLine(renderer->engine->view_renderer->renderer, (int)px, (int)py, (int)x2, (int)y2);
}

void draw_seg(MapRenderer* renderer, Seg* seg, int sub_sector_id) {
    SDL_SetRenderDrawColor(renderer->engine->view_renderer->renderer, SEG_COLOR_R, SEG_COLOR_G, SEG_COLOR_B, 255);
   
    // Use the world coordinates from the seg and remap them
    float x1 = remap_x(renderer, seg->start_vertex->x);
    float y1 = remap_y(renderer, seg->start_vertex->y);
    float x2 = remap_x(renderer, seg->end_vertex->x);
    float y2 = remap_y(renderer, seg->end_vertex->y);
   
    SDL_RenderDrawLine(renderer->engine->view_renderer->renderer,
                       (int)x1, (int)y1, (int)x2, (int)y2);
}



void draw_bbox(MapRenderer* renderer, BBox* bbox, Uint8 r, Uint8 g, Uint8 b) {
    float x = remap_x(renderer, bbox->left);
    float y = remap_y(renderer, bbox->top);
    float x_right = remap_x(renderer, bbox->right);
    float y_bottom = remap_y(renderer, bbox->bottom);
   
    float screen_x = x;
    float screen_y = (y < y_bottom) ? y : y_bottom;
    float w = x_right - x;
    float h = fabsf(y - y_bottom);
   
    if (w < 0 || h < 0) return;
    SDL_SetRenderDrawColor(renderer->engine->view_renderer->renderer, r, g, b, 255);
    SDL_Rect rect = { (int)screen_x, (int)screen_y, (int)w, (int)h };
    SDL_RenderDrawRect(renderer->engine->view_renderer->renderer, &rect);
}

void draw_node(MapRenderer* renderer, int node_id) {
    Node* node = &renderer->engine->wad_data->nodes[node_id];
   
    draw_bbox(renderer, &node->bbox[0], BBOX_FRONT_COLOR_R, BBOX_FRONT_COLOR_G, BBOX_FRONT_COLOR_B); // Green for front
    draw_bbox(renderer, &node->bbox[1], BBOX_BACK_COLOR_R, BBOX_BACK_COLOR_G, BBOX_BACK_COLOR_B); // Red for back
   
    float x1 = remap_x(renderer, node->x_partition);
    float y1 = remap_y(renderer, node->y_partition);
    float x2 = remap_x(renderer, node->x_partition + node->dx_partition);
    float y2 = remap_y(renderer, node->y_partition + node->dy_partition);
          
    SDL_SetRenderDrawColor(renderer->engine->view_renderer->renderer, NODE_LINE_COLOR_R, NODE_LINE_COLOR_G, NODE_LINE_COLOR_B, 255);
    SDL_RenderDrawLine(renderer->engine->view_renderer->renderer, (int)x1, (int)y1, (int)x2, (int)y2);
}
void map_renderer_draw(MapRenderer* renderer) {
    draw_player_pos(renderer);
    draw_linedefs(renderer); // Show the map outline
}
unsigned int hash_string(const char* str) {
    unsigned int hash = 0;
    while (*str) {
        hash = hash * 31 + (unsigned char)*str++;
    }
    return hash;
}
ViewRenderer* create_view_renderer(DoomEngine* engine) {
    printf("LOG: Entering create_view_renderer.\n");
    ViewRenderer* renderer = malloc(sizeof(ViewRenderer));
    if (!renderer) return NULL;
    renderer->window = SDL_CreateWindow(
        "Doom Engine",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIDTH, HEIGHT, 0
    );
    if (!renderer->window) {
        printf("ERROR: SDL_CreateWindow failed: %s\n", SDL_GetError());
        free(renderer);
        return NULL;
    }
   
    renderer->renderer = SDL_CreateRenderer(renderer->window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer->renderer) {
        printf("ERROR: SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(renderer->window);
        free(renderer);
        return NULL;
    }
    printf("LOG: ViewRenderer created successfully.\n");
    return renderer;
}
void free_view_renderer(ViewRenderer* renderer) {
    printf("LOG: Freeing ViewRenderer.\n");
    if (!renderer) return;
    if (renderer->renderer)
        SDL_DestroyRenderer(renderer->renderer);
    if (renderer->window)
        SDL_DestroyWindow(renderer->window);
    free(renderer);
}

void draw_vline(ViewRenderer* renderer, int x, int y1, int y2, const char* tex, uint16_t light) {
    if (y1 >= y2) return;

    // Hash the texture name to get a color
    unsigned int color_seed = hash_string(tex);
    Uint8 r, g, b;
    get_color(color_seed, light, &r, &g, &b);

    SDL_SetRenderDrawColor(renderer->renderer, r, g, b, 255);
    SDL_RenderDrawLine(renderer->renderer, x, y1, x, y2);
}

Texture* get_texture_by_name(WADData* wad_data, const char* name) {
    for (int i = 0; i < wad_data->texture_count; i++) {
        if (strncmp(wad_data->textures[i].name, name, 8) == 0) {
            return &wad_data->textures[i];
        }
    }
    return NULL;
}

