// player.c
#include <math.h>
#include <SDL2/SDL.h>
#include <float.h>
#include <stdlib.h>
#include <string.h>
#include "player.h"
#include "collision.h"
#include "../engine/basic.h"

void player_apply_ground_pound(Player* player) {
    float radius = 100.0f;
    for (int i = 0; i < player->engine->wad_data->thing_count; i++) {
        Thing* thing = &player->engine->wad_data->things[i];
        if (thing->type == MT_PLAYER || thing->health <= 0) continue;
        float dist = vec2_dist(player->state.pos, (Vec2){thing->x, thing->y});
        if (dist < radius) {
            thing->health -= 20;
            if (thing->health <= 0) {
                thing->flags |= MF_DEAD;
            }
        }
    }
}



void player_jump(Player* player) {
    float jump_strength = 300.0f;
    if (!player->state.jumping) {
        player->state.jumping = 1;
        player->state.vertical_velocity = jump_strength;
    } else if (!player->state.double_jump) {
        player->state.double_jump = 1;
        player->state.vertical_velocity = jump_strength;
    } else if (player->state.on_wall) {
        player->state.vertical_velocity = jump_strength;
        Vec2 boost = vec2_scale(player->state.wall_normal, WALL_JUMP_BOOST);
        player->state.horizontal_velocity = vec2_add(player->state.horizontal_velocity, boost);
        player->state.on_wall = false;
    }
}

static void handle_player_input(Player* player, float dt, Vec2* out_inc, float* out_speed) {
    float speed = PLAYER_SPEED * dt;
    float rot_speed = PLAYER_ROT_SPEED * dt;
    const Uint8* key_state = SDL_GetKeyboardState(NULL);
    Vec2 inc = {0, 0};

    bool ctrl_down = key_state[SDL_SCANCODE_C];
    if (ctrl_down && !player->last_ctrl_down && !player->state.jumping) {
        if (player->state.is_sprinting) {
            player->state.is_sliding = true;
            player->state.slide_timer = 0.5f;
            player->state.is_crouching = true;
            speed *= 2;
        } else {
            player->state.is_crouching = !player->state.is_crouching;
        }
    }
    
    if (player->state.is_crouching && player->state.jumping) {
        player->state.is_crouching = false;
        player->state.is_sliding = false;
        player->state.slide_timer = 0;
    }
    
    if (ctrl_down && player->state.jumping && !player->last_ctrl_down) {
        player->state.ground_pound = true;
        player->state.vertical_velocity = -2500.0f;
        player->state.double_jump = false;
        player->state.dash_timer = 0;
    }
    player->last_ctrl_down = ctrl_down;
    
    if (player->state.is_crouching) speed *= 0.5f;
    if (player->state.is_sliding && player->state.slide_timer > 0) {
        speed *= 2.0f;
        player->state.slide_timer -= dt;
        if (player->state.slide_timer <= 0) {
            player->state.is_sliding = false;
            player->state.is_crouching = false;
        }
    }
    
    bool space_down = key_state[SDL_SCANCODE_SPACE];
    if (space_down && !player->last_space_down) player_jump(player);
    player->last_space_down = space_down;
    
    bool shift_down = key_state[SDL_SCANCODE_LSHIFT] || key_state[SDL_SCANCODE_RSHIFT];
    player->state.is_sprinting = shift_down;
    if (shift_down && !player->state.is_sliding) speed *= 2.0f;
    if (shift_down && !player->last_shift_down && !player->state.is_sliding) {
        player->state.dash_timer = 0.2f;
    }
    player->last_shift_down = shift_down;
    
    if (player->state.dash_timer > 0) {
        speed *= 1.5f;
        player->state.dash_timer -= dt;
    }
    
    if (key_state[SDL_SCANCODE_LEFT]) player->state.angle += rot_speed;
    if (key_state[SDL_SCANCODE_RIGHT]) player->state.angle -= rot_speed;
    if (key_state[SDL_SCANCODE_W]) inc.y += 1.0f;
    if (key_state[SDL_SCANCODE_S]) inc.y -= 1.0f;
    if (key_state[SDL_SCANCODE_A]) inc.x -= 1.0f;
    if (key_state[SDL_SCANCODE_D]) inc.x += 1.0f;
    
    if (inc.x != 0 && inc.y != 0) {
        inc.x *= player->diag_move_corr;
        inc.y *= player->diag_move_corr;
    }
    
    int mx, my;
    SDL_GetRelativeMouseState(&mx, &my);
    if (abs(mx) > 0) player->state.angle -= mx * MOUSE_SENSITIVITY;
    if (player->state.angle < 0) player->state.angle += 360.0f;
    else if (player->state.angle >= 360.0f) player->state.angle -= 360.0f;
    
    Uint32 mouse = SDL_GetMouseState(NULL, NULL);
    if (mouse & SDL_BUTTON(SDL_BUTTON_LEFT)) {
        player_fire_weapon(player, SDL_GetTicks() / 1000.0f);
    }
    if (key_state[SDL_SCANCODE_R]) {player_realod_weapon(player, SDL_GetTicks() / 1000.0f);}
    for (int i = SDL_SCANCODE_1; i <= SDL_SCANCODE_9; i++) {
        if (key_state[i]) {
            int weapon_index = i - SDL_SCANCODE_1;
            player_switch_weapon(player, weapon_index);
        }
    }

    *out_inc = inc;
    *out_speed = speed;
}

static void update_player_movement(Player* player, float dt, Vec2 inc) {
    float angle_rad = player->state.angle * M_PI / 180.0f;
    float cos_a = cosf(angle_rad);
    float sin_a = sinf(angle_rad);
    float new_x_move = inc.y * cos_a + inc.x * sin_a;
    float new_y_move = inc.y * sin_a - inc.x * cos_a;
    Vec2 move_inc = {new_x_move, new_y_move};
    move_inc = vec2_add(move_inc, vec2_scale(player->state.horizontal_velocity, dt));
    Vec2 new_pos = vec2_add(player->state.pos, move_inc);
    
    float player_radius = player->state.is_sliding ? 6.0f : player->state.is_crouching ? 8.0f : 16.0f;
    player->thing.z = player->state.height - player->thing.height;
    
    if (P_TryMove(player, new_pos.x, new_pos.y)) {
        player->state.pos.x = player->thing.x;
        player->state.pos.y = player->thing.y;
        
        float new_target_height = player->thing.floorz + player->thing.height;
        if (!player->state.jumping && !player->state.ground_pound) {
            if (player->state.ground_pound) {
                player_apply_ground_pound(player);
                player->state.ground_pound = false;
            }
            player->state.height = new_target_height;
        }
        player->state.on_wall = false;
        
    } else if (!(player->thing.flags & MF_NOCLIP)) {
        const float WALL_CHECK_RADIUS = 32.0f;
        Vec2 closest_wall_normal = {0};
        float min_dist = FLT_MAX;
        bool wall_detected = false;
        
        int ss_id = find_subsector(player->engine->bsp, player->state.pos);
        if (ss_id >= 0 && ss_id < player->engine->wad_data->sub_sector_count) {
            SubSector* ss = &player->engine->wad_data->sub_sectors[ss_id];
            
            for (int i = 0; i < ss->seg_count; i++) {
                Seg* seg = &player->engine->wad_data->segments[ss->first_seg_id + i];
                if (!seg->is_solid) continue;
                
                float dist = point_to_segment_dist(player->state.pos, *seg->start_vertex, *seg->end_vertex);
                if (dist > WALL_CHECK_RADIUS) continue;
                
                if (dist < min_dist) {
                    min_dist = dist;
                    Vec2 seg_dir = vec2_sub(*seg->end_vertex, *seg->start_vertex);
                    Vec2 normal = {-seg_dir.y, seg_dir.x};
                    float len = hypotf(normal.x, normal.y);
                    if (len > 1e-6f) { 
                        normal.x /= len; 
                        normal.y /= len; 
                    }
                    int side = P_PointOnLineSide(player->state.pos.x, player->state.pos.y, 
                                                 seg->linedef, player->engine->wad_data);
                    if (side == 1) { 
                        normal.x = -normal.x; 
                        normal.y = -normal.y; 
                    }
                    closest_wall_normal = normal;
                    wall_detected = true;
                }
            }
        }
        
        if (wall_detected && min_dist < player_radius) {
            if (player->state.jumping && !player->state.on_wall) {
                player->state.accel = GRAVITY_WALL;
                player->state.on_wall = true;
                player->state.wall_stick_timer = WALL_STICK_TIME;
                player->state.wall_normal = closest_wall_normal;
                player->state.double_jump = false;
            }
            
            Vec2 tangent = {closest_wall_normal.y, -closest_wall_normal.x};
            float proj = move_inc.x * tangent.x + move_inc.y * tangent.y;
            Vec2 slide_inc = {proj * tangent.x, proj * tangent.y};
            new_pos = vec2_add(player->state.pos, slide_inc);
            
            if (P_TryMove(player, new_pos.x, new_pos.y)) {
                player->state.pos.x = player->thing.x;
                player->state.pos.y = player->thing.y;
            } else {
                Vec2 nudge = vec2_scale(closest_wall_normal, 1.0f);
                new_pos = vec2_add(player->state.pos, nudge);
                P_TryMove(player, new_pos.x, new_pos.y);
                player->state.pos.x = player->thing.x;
                player->state.pos.y = player->thing.y;
            }
            
            if (player->state.dash_timer > 0) {
                Vec2 dash_push = vec2_scale(closest_wall_normal, 100.0f * dt);
                player->state.horizontal_velocity = vec2_add(player->state.horizontal_velocity, dash_push);
            }
        }
    }
}

void player_control(Player* player, float dt) {
    Vec2 inc;
    float speed;
    handle_player_input(player, dt, &inc, &speed);
    inc = vec2_scale(inc, speed);
    update_player_movement(player, dt, inc);
}

Player* create_player(DoomEngine* engine) {
    Player* player = malloc(sizeof(Player));
    if (!player) return NULL;
    memset(player, 0, sizeof(Player));

    player->engine = engine;
    player->thing = engine->wad_data->things[0];
    player->state.pos = player->thing.pos;
    player->state.angle = player->thing.angle;
    player->state.height = PLAYER_HEIGHT;
    player->thing.height = PLAYER_HEIGHT;
    player->thing.x = player->state.pos.x;
    player->thing.y = player->state.pos.y;
    player->thing.z = 0.0f;
    player->thing.floorz = 0.0f;
    player->thing.ceilingz = 0.0f;
    player->thing.flags = MF_SOLID | MF_SHOOTABLE | MF_DROPOFF | MF_PICKUP;
    player->state.vertical_velocity = 0.0f;
    player->diag_move_corr = 1.0f / sqrtf(2.0f);
    player->state.accel = GRAVITY_NORMAL;
    player->mx = player->my = 0;
    player->state.horizontal_velocity = (Vec2){0, 0};
    player->stats.health = PLAYER_START_HEALTH;
    player->stats.max_health = PLAYER_START_HEALTH;
    player->stats.armor_points = 0;
    player->stats.armor_type = 0;
    player->stats.backpack = false;
    for (int i = 0; i < NUM_AMMO; i++) {
        player->stats.ammo[i] = 0;
        player->stats.max_ammo[i] = 50;
    }
    player->stats.ammo[AM_CLIP] = PLAYER_START_AMMO;
    for (int i = 0; i < NUM_POWERS; i++) {
        player->stats.powers[i] = 0;
    }
    for (int i = 0; i < NUM_WEAPONS; i++) {
        player->inventory.inventory[i] = NULL;
        player->inventory.weapon_owned[i] = false;
    }
    Gun* pistol = malloc(sizeof(Gun));
    if (pistol) {
        memset(pistol, 0, sizeof(Gun));
        strcpy(pistol->name, "Pistol");
        pistol->type = WP_PISTOL;
        pistol->ammo_type = AM_CLIP;
        pistol->ammo = PLAYER_START_AMMO;
        pistol->max_ammo = 50;
        pistol->fire_rate = 0.3f;
        pistol->reload_time = 1.0f;
        pistol->last_shot_time = 0.0f;
        pistol->is_reloading = false;
        pistol->damage = 20;
        pistol->automatic = false;
        pistol->projectile_type = 0;
        pistol->projectile_speed = 0.0f;
        pistol->owned = true;
        player->inventory.inventory[WP_PISTOL] = pistol;
        player->inventory.weapon_owned[WP_PISTOL] = true;
    }
    player->inventory.ready_weapon = WP_PISTOL;
    player->inventory.pending_weapon = WP_NOCHANGE;
    return player;
}

void free_player(Player* player) {
    if (!player) return;
    for (int i = 0; i < NUM_WEAPONS; i++) {
        if (player->inventory.inventory[i]) free(player->inventory.inventory[i]);
    }
    free(player);
}

void player_switch_weapon(Player* player, WeaponType new_weapon) {
    if (new_weapon >= NUM_WEAPONS) return;
    if (!player->inventory.weapon_owned[new_weapon]) return;
    player->inventory.pending_weapon = new_weapon;
}

void player_fire_weapon(Player* player, float current_time) {
    Gun* gun = player->inventory.inventory[player->inventory.ready_weapon];
    if (!gun || gun->is_reloading) return;
    if (current_time - gun->last_shot_time < gun->fire_rate) return;
    if (gun->ammo_type != AM_NOAMMO && player->stats.ammo[gun->ammo_type] <= 0) return;
    gun->last_shot_time = current_time;
    if (gun->ammo_type != AM_NOAMMO) player->stats.ammo[gun->ammo_type]--;
}

void player_realod_weapon(Player* player, float current_time) {
    Gun* gun = player->inventory.inventory[player->inventory.ready_weapon];
    if (!gun || gun->is_reloading) return;
    if (current_time - gun->last_shot_time < gun->fire_rate) return;
    if (gun->ammo_type != AM_NOAMMO && player->stats.ammo[gun->ammo_type] <= 0) return;
    gun->last_shot_time = current_time;
    if (gun->ammo_type != AM_NOAMMO) player->stats.ammo[gun->ammo_type]=player->stats.max_ammo[gun->ammo_type];
}


void player_update(Player* player) {
    if (!player->engine->bsp) return;
    float dt = player->engine->dt;
    player->thing.height = player->state.is_crouching ? PLAYER_HEIGHT_CROUCH : PLAYER_HEIGHT;
    Sector* current_sector = BSP_GetSectorAt(player->engine->bsp, player->state.pos.x, player->state.pos.y);
    float floor_height = current_sector ? current_sector->floor_height : 0.0f;
    float ceiling_height = current_sector ? current_sector->ceil_height : 1000.0f;
    player_control(player, dt);
    float target_height = floor_height + player->thing.height;
    for (int i = 0; i < NUM_POWERS; i++) {
        if (player->stats.powers[i] > 0) {
            player->stats.powers[i] -= dt * TICRATE;
        }
    }
    if (player->inventory.pending_weapon != WP_NOCHANGE) {
        player->inventory.ready_weapon = player->inventory.pending_weapon;
        player->inventory.pending_weapon = WP_NOCHANGE;
    }
    float current_gravity = player->state.accel;
    if (player->state.ground_pound) {
        current_gravity = GRAVITY_NORMAL * 100.0f;
    }
    player->state.vertical_velocity -= current_gravity * dt;
    player->state.height += player->state.vertical_velocity * dt;
    float height_diff = target_height - player->state.height;
    if (!player->state.jumping && fabsf(height_diff) > 0.01f) {
        player->state.height += height_diff * 0.5f;
    }
    if (player->state.height <= target_height) {
        if (player->state.ground_pound) {
            player_apply_ground_pound(player);
            player->state.ground_pound = false;
        }
        player->state.height = target_height;
        player->state.vertical_velocity = 0.0f;
        player->state.jumping = 0;
        player->state.double_jump = 0;
        player->state.accel = GRAVITY_NORMAL;
        player->state.on_wall = false;
        player->state.wall_stick_timer = 0.0f;
    }
    if (player->state.height + PLAYER_HEAD_HEIGHT >= ceiling_height) {
        player->state.height = ceiling_height - PLAYER_HEAD_HEIGHT;
        player->state.vertical_velocity = 0.0f;
    }
    if (player->state.wall_stick_timer > 0) {
        player->state.wall_stick_timer -= dt;
        if (player->state.wall_stick_timer > 0) {
            player->state.vertical_velocity = 0.0f;
            Vec2 push = vec2_scale(player->state.wall_normal, 50.0f * dt);
            player->state.horizontal_velocity = vec2_add(player->state.horizontal_velocity, push);
        } else {
            player->state.on_wall = false;
        }
    }
    player->state.horizontal_velocity = vec2_scale(player->state.horizontal_velocity, 0.95f);
    player->thing.z = player->state.height - player->thing.height;
}
