//App.c
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include "engine/basic.h"
#include "engine/loadmap.h"
#include "gameplay/player.h"
#include "engine/bsp.h"
#include "engine/traverse_bsp.h"
#include "render/renderer.h"
#include "render/rendererUI.h"
DoomEngine* cleanup_and_fail(DoomEngine* engine, const char* message) {
    printf("ERROR: %s\n", message);
    if (engine) {
        if (engine->seg_handler) free_seg_handler(engine->seg_handler);
        if (engine->bsp) free_bsp(engine->bsp);
        if (engine->player) free_player(engine->player);
        if (engine->map_renderer) free_map_renderer(engine->map_renderer);
        if (engine->wad_data) free_wad_data(engine->wad_data);
        if (engine->view_renderer) free_view_renderer(engine->view_renderer);
        if (engine->window) SDL_DestroyWindow(engine->window);
        free(engine);
    }
    SDL_Quit();
    return NULL;
}

DoomEngine* create_doom_engine(const char* wad_path) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL Init failed: %s\n", SDL_GetError());
        return NULL;
    }
    DoomEngine* engine = calloc(1, sizeof(DoomEngine));
    if (!engine) return cleanup_and_fail(NULL, "Failed to allocate DoomEngine");

    engine->window = SDL_CreateWindow("Doom Engine", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, 0);
    if (!engine->window) return cleanup_and_fail(engine, "SDL Window creation failed");

    engine->view_renderer = create_view_renderer(engine);
    if (!engine->view_renderer) return cleanup_and_fail(engine, "Failed to create view renderer");

    engine->wad_data = load_wad_data(wad_path, "E1M1");
    if (!engine->wad_data) return cleanup_and_fail(engine, "Failed to load WAD data");

    engine->map_renderer = create_map_renderer(engine);
    if (!engine->map_renderer) return cleanup_and_fail(engine, "Failed to create map renderer");

    engine->player = create_player(engine);
    if (!engine->player) return cleanup_and_fail(engine, "Failed to create player");

    engine->bsp = create_bsp(engine);
    if (!engine->bsp) return cleanup_and_fail(engine, "Failed to create BSP");

    engine->seg_handler = create_seg_handler(engine);
    if (!engine->seg_handler) return cleanup_and_fail(engine, "Failed to create seg handler");

    engine->dt = 1.0 / 60.0;
    engine->running = true;
    engine->view_2d = true;
    return engine;
}
void free_doom_engine(DoomEngine* engine) {
    if (!engine) return;
    if (engine->seg_handler) free_seg_handler(engine->seg_handler);
    if (engine->bsp) free_bsp(engine->bsp);
    if (engine->player) free_player(engine->player);
    if (engine->map_renderer) free_map_renderer(engine->map_renderer);
    if (engine->wad_data) free_wad_data(engine->wad_data);
    if (engine->view_renderer) free_view_renderer(engine->view_renderer);
    if (engine->window) SDL_DestroyWindow(engine->window);
   
    free(engine);
    SDL_Quit();
}
void check_events(DoomEngine* engine) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            engine->running = false;
        }
        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_TAB) {
            engine->view_2d = !engine->view_2d;
            printf("Switched to %s view\n", engine->view_2d ? "2D" : "3D");
        }
    }
}
void update(DoomEngine* engine) {
    // Only update game state here - NO DRAWING
    if (engine->player) player_update(engine->player);
    if (engine->seg_handler) seg_handler_update(engine->seg_handler);
   
    // Update FPS counter
    char title[64];
    snprintf(title, 64, "Doom Engine - %.1f FPS", 1.0 / engine->dt);
    SDL_SetWindowTitle(engine->window, title);
}
void draw(DoomEngine* engine) {
    // Clear screen
    SDL_SetRenderDrawColor(engine->view_renderer->renderer, 0, 0, 0, 255);
    SDL_RenderClear(engine->view_renderer->renderer);
    if (engine->view_2d) {
        // Draw full 2D map
        if (engine->map_renderer)
            map_renderer_draw(engine->map_renderer);
    } else {
        // Draw 3D scene via BSP traversal
        if (engine->bsp)
            bsp_update(engine->bsp);
        // Draw mini-map overlay in top-right corner
        if (engine->map_renderer) {
            SDL_Rect old_viewport;
            SDL_RenderGetViewport(engine->view_renderer->renderer, &old_viewport);
            const int map_w = 200;
            const int map_h = 200;
            SDL_Rect map_viewport = {
                WIDTH - map_w - 10, // right corner
                10, // top
                map_w,
                map_h
            };
            SDL_RenderSetViewport(engine->view_renderer->renderer, &map_viewport);
            map_renderer_draw(engine->map_renderer);
            SDL_RenderSetViewport(engine->view_renderer->renderer, &old_viewport);
        }
    }
    // Sprite rendering here :
  // hud here:
    int health = 0;
    int max_health = 100;
    int ammo = 0;
    int max_ammo = 0;
    if (engine->player) {
        Player* p = engine->player;
        health = p->stats.health;
        max_health = p->stats.max_health;
        Gun* gun = p->inventory.inventory[p->inventory.ready_weapon];
        if (gun) {
            ammo = p->stats.ammo[gun->ammo_type];
            max_ammo = p->stats.max_ammo[gun->ammo_type];
        }
    }
    // Updated: pass current + max ammo (or any other new UI fields)
    renderer_draw_ui(
        engine->view_renderer,
        engine->map_renderer,
        health,
        max_health,
        ammo,
        max_ammo
    );
    // Present final frame
            
                    SDL_RenderPresent(engine->view_renderer->renderer);
            
                }int main(int argc, char* argv[]) {
    DoomEngine* engine = create_doom_engine("assets/map.wad");
    if (!engine) {
        printf("ERROR: Failed to initialize Doom engine\n");
        return 1;
    }
   
    Uint32 last_time = SDL_GetTicks();
    SDL_SetRelativeMouseMode(SDL_TRUE);
    while(engine->running) {
        Uint32 current_time = SDL_GetTicks();
        engine->dt = (current_time - last_time) / 1000.0;
        last_time = current_time;
       
        check_events(engine);
        update(engine);
        draw(engine);
        SDL_Delay(16);
    }
   
    free_doom_engine(engine);
    return 0;
}
