#ifndef COLLISION_H
#define COLLISION_H

#include "basic.h"

// Exports for player.c + basic.h
int P_PointOnLineSide(float x, float y, Linedef* ld, WADData* wad);
Sector* BSP_GetSectorAt(BSP* bsp, float x, float y);
bool P_TryMove(Player* player, float x, float y);
bool P_CheckPosition(Player* player, float x, float y, CollisionState* state);
AABB get_entity_aabb(Vec2 pos, float width, float height);
AABB segment_to_aabb(Vec2 start, Vec2 end, float thickness);
bool aabb_intersects(AABB a, AABB b);

#endif
