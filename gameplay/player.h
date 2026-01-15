//gameplay/player.h
#ifndef PLAYER_H
#define PLAYER_H

#include "../engine/basic.h"
#include "../engine/bsp.h"


#define PLAYER_HEAD_HEIGHT PLAYER_HEIGHT
#define WALL_JUMP_BOOST 500.0f
#define WALL_STICK_TIME 0.05f
#define GRAVITY_NORMAL 800.0f
#define GRAVITY_WALL 400.0f
#define PLAYER_START_HEALTH 100
#define PLAYER_START_AMMO 50
#define MAX_MOUSE_DELTA 20
#define MOUSE_SENSITIVITY 1.15f
#define PLAYER_HEIGHT_CROUCH (PLAYER_HEIGHT * 0.5f)
#define MAX_STEP_HEIGHT 24.0f
#define DEBUG_PLAYER_HEIGHT 1
#define GRAVITY GRAVITY_NORMAL
#define MF_NOCLIP 0x0001

Player* create_player(DoomEngine* engine);
void free_player(Player* player);
void player_update(Player* player);
void player_control(Player* player, float dt);
void player_realod_weapon(Player* player, float current_time); 
#endif
