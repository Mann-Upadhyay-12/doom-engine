#ifndef RENDERERUI_H
#define RENDERERUI_H

#include <SDL2/SDL.h>
#include "renderer.h"

void renderer_draw_ui(ViewRenderer* view_renderer, MapRenderer* map_renderer, int health, int max_health, int ammo, int max_ammo);

#endif // RENDERERUI_H
