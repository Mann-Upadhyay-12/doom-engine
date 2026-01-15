// render/rendererUI.c
#include <SDL2/SDL.h>
#include <stdio.h>
#include "rendererUI.h"
#include "renderer.h"

#define HUD_PADDING 10
#define HUD_BAR_WIDTH 200
#define HUD_BAR_HEIGHT 20
#define CROSSHAIR_SIZE 10

// Draw a simple health bar
static void draw_health_bar(ViewRenderer* renderer, int health, int max_health) {
    if (!renderer || !renderer->renderer) return;

    float ratio = (float)health / max_health;
    int bar_width = (int)(HUD_BAR_WIDTH * ratio);

    SDL_Rect bg = {HUD_PADDING, HEIGHT - HUD_PADDING - HUD_BAR_HEIGHT, HUD_BAR_WIDTH, HUD_BAR_HEIGHT};
    SDL_Rect fg = {HUD_PADDING, HEIGHT - HUD_PADDING - HUD_BAR_HEIGHT, bar_width, HUD_BAR_HEIGHT};

    // Background
    SDL_SetRenderDrawColor(renderer->renderer, 50, 50, 50, 255);
    SDL_RenderFillRect(renderer->renderer, &bg);

    // Foreground (health)
    SDL_SetRenderDrawColor(renderer->renderer, 200, 0, 0, 255);
    SDL_RenderFillRect(renderer->renderer, &fg);

    // Border
    SDL_SetRenderDrawColor(renderer->renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer->renderer, &bg);
}

// Draw ammo bar
static void draw_ammo_bar(ViewRenderer* renderer, int ammo, int max_ammo) {
    if (!renderer || !renderer->renderer) return;

    float ratio = max_ammo > 0 ? (float)ammo / max_ammo : 0;
    int bar_width = (int)(HUD_BAR_WIDTH * ratio);

    SDL_Rect bg = {WIDTH - HUD_PADDING - HUD_BAR_WIDTH, HEIGHT - HUD_PADDING - HUD_BAR_HEIGHT, HUD_BAR_WIDTH, HUD_BAR_HEIGHT};
    SDL_Rect fg = {WIDTH - HUD_PADDING - HUD_BAR_WIDTH, HEIGHT - HUD_PADDING - HUD_BAR_HEIGHT, bar_width, HUD_BAR_HEIGHT};

    // Background
    SDL_SetRenderDrawColor(renderer->renderer, 50, 50, 50, 255);
    SDL_RenderFillRect(renderer->renderer, &bg);

    // Foreground (ammo)
    SDL_SetRenderDrawColor(renderer->renderer, 0, 150, 255, 255);
    SDL_RenderFillRect(renderer->renderer, &fg);

    // Border
    SDL_SetRenderDrawColor(renderer->renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer->renderer, &bg);
}

// Draw a simple crosshair in the center
static void draw_crosshair(ViewRenderer* renderer) {
    if (!renderer || !renderer->renderer) return;

    int cx = WIDTH / 2;
    int cy = HEIGHT / 2;

    SDL_SetRenderDrawColor(renderer->renderer, 255, 255, 0, 255);

    // Horizontal line
    SDL_RenderDrawLine(renderer->renderer, cx - CROSSHAIR_SIZE, cy, cx + CROSSHAIR_SIZE, cy);
    // Vertical line
    SDL_RenderDrawLine(renderer->renderer, cx, cy - CROSSHAIR_SIZE, cx, cy + CROSSHAIR_SIZE);
}

// Small top-left minimap using your MapRenderer
static void draw_minimap(ViewRenderer* renderer, MapRenderer* map_renderer) {
    if (!renderer || !renderer->renderer || !map_renderer) return;

    int map_size = 150;
    int offset = 10;

    // Background
    SDL_Rect bg = {offset, offset, map_size, map_size};
    SDL_SetRenderDrawColor(renderer->renderer, 30, 30, 30, 200);
    SDL_RenderFillRect(renderer->renderer, &bg);
    SDL_SetRenderDrawColor(renderer->renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer->renderer, &bg);

    // Draw lines (simplified)
    for (int i = 0; i < map_renderer->engine->wad_data->linedef_count; i++) {
        Linedef* line = &map_renderer->engine->wad_data->linedefs[i];
        float x1 = map_renderer->vertexes[line->start_vertex_id].x;
        float y1 = map_renderer->vertexes[line->start_vertex_id].y;
        float x2 = map_renderer->vertexes[line->end_vertex_id].x;
        float y2 = map_renderer->vertexes[line->end_vertex_id].y;

        float scale_x = map_size / (map_renderer->x_max - map_renderer->x_min);
        float scale_y = map_size / (map_renderer->y_max - map_renderer->y_min);

        SDL_RenderDrawLine(renderer->renderer,
            offset + (int)((x1 - map_renderer->x_min) * scale_x),
            offset + (int)((y1 - map_renderer->y_min) * scale_y),
            offset + (int)((x2 - map_renderer->x_min) * scale_x),
            offset + (int)((y2 - map_renderer->y_min) * scale_y));
    }

    // Player position
    float px = map_renderer->engine->player->state.pos.x;
    float py = map_renderer->engine->player->state.pos.y;
    int px_s = offset + (int)((px - map_renderer->x_min) * map_size / (map_renderer->x_max - map_renderer->x_min));
    int py_s = offset + (int)((py - map_renderer->y_min) * map_size / (map_renderer->y_max - map_renderer->y_min));

    SDL_SetRenderDrawColor(renderer->renderer, 255, 165, 0, 255);
    SDL_Rect prect = {px_s - 3, py_s - 3, 6, 6};
    SDL_RenderFillRect(renderer->renderer, &prect);
}

// Main UI draw call (merged version)
void renderer_draw_ui(ViewRenderer* view_renderer, MapRenderer* map_renderer, int health, int max_health, int ammo, int max_ammo) {
    if (!view_renderer || !view_renderer->renderer) return;

    draw_health_bar(view_renderer, health, max_health);
    draw_ammo_bar(view_renderer, ammo, max_ammo);
    draw_crosshair(view_renderer);
    draw_minimap(view_renderer, map_renderer);
}
