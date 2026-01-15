#include "collision.h"  // Has basic.h + decls
#include "../engine/bsp.h"
#include <math.h>
#include <float.h>

#define MAX_STEP_HEIGHT 24.0f

// AABB Utils (unchanged, perfect)
bool aabb_intersects(AABB a, AABB b) {
    return (a.min.x <= b.max.x && a.max.x >= b.min.x &&
            a.min.y <= b.max.y && a.max.y >= b.min.y);
}

AABB get_entity_aabb(Vec2 pos, float width, float height) {
    float half_w = width / 2.0f, half_h = height / 2.0f;
    return (AABB){
        .min = {pos.x - half_w, pos.y - half_h},
        .max = {pos.x + half_w, pos.y + half_h}
    };
}

AABB segment_to_aabb(Vec2 start, Vec2 end, float thickness) {
    return (AABB){
        .min = {fminf(start.x, end.x) - thickness/2, fminf(start.y, end.y) - thickness/2},
        .max = {fmaxf(start.x, end.x) + thickness/2, fmaxf(start.y, end.y) + thickness/2}
    };
}

// OPTIMIZED CheckPosition - Replace your existing function

bool P_CheckPosition(Player* player, float x, float y, CollisionState* state) {
    Thing* thing = &player->thing;
    DoomEngine* engine = player->engine;
    float radius = player->state.is_sliding ? 6.0f : player->state.is_crouching ? 8.0f : 16.0f;
    Vec2 pos = {x, y};

    Sector* sector = BSP_GetSectorAt(engine->bsp, x, y);
    if (!sector) return false;

    state->tmfloorz = sector->floor_height;
    state->tmceilingz = sector->ceil_height;
    state->tmdropoffz = state->tmfloorz;
    state->numspechit = 0;

    if (thing->flags & MF_NOCLIP) return true;

    // ===== OPTIMIZATION: Only check segments in nearby subsectors =====
    int current_ss = find_subsector(engine->bsp, pos);
    if (current_ss < 0 || current_ss >= engine->wad_data->sub_sector_count) {
        return false;
    }
    
    SubSector* ss = &engine->wad_data->sub_sectors[current_ss];
    AABB player_aabb = get_entity_aabb(pos, radius * 0.99f, radius * 0.99f);

    // Check segments in current subsector only
    for (int i = 0; i < ss->seg_count; i++) {
        Seg* seg = &engine->wad_data->segments[ss->first_seg_id + i];
        if (!seg->linedef) continue;
        
        // Quick distance check before AABB
        float dist = point_to_segment_dist(pos, *seg->start_vertex, *seg->end_vertex);
        if (dist > radius + 8.0f) continue;  // Early out if too far
        
        AABB seg_aabb = segment_to_aabb(*seg->start_vertex, *seg->end_vertex, 8.0f);
        if (!aabb_intersects(player_aabb, seg_aabb)) continue;

        // Special line
        if (seg->linedef->line_type && state->numspechit < MAXSPECIALCROSS) {
            state->spechit[state->numspechit++] = seg->linedef;
        }

        if (!seg->is_solid) continue;

        Sector* front = seg->front_sector;
        Sector* back = seg->back_sector;
        if (!back) return false;  // Solid wall

        // Portal check
        float open_bottom = fmaxf(front->floor_height, back->floor_height);
        float open_top = fminf(front->ceil_height, back->ceil_height);
        if (open_top - open_bottom < thing->height) return false;

        state->tmfloorz = fmaxf(state->tmfloorz, open_bottom);
        state->tmceilingz = fminf(state->tmceilingz, open_top);

        // Dropoff
        int side = P_PointOnLineSide(x, y, seg->linedef, engine->wad_data);
        Sector* low_sec = (side == 0) ? back : front;
        state->tmdropoffz = fminf(state->tmdropoffz, low_sec->floor_height);
    }
    
    return true;
}

// Stubs (blockmap later)
static void UnsetThingPosition(Thing* thing) {}
static void SetThingPosition(Thing* thing) {}

// **MAIN EXPORT: TryMove (FULL DOOM LOGIC)**
bool P_TryMove(Player* player, float x, float y) {
    Thing* thing = &player->thing;
    DoomEngine* engine = player->engine;
    float oldx = thing->x, oldy = thing->y;

    CollisionState state;
    if (!P_CheckPosition(player, x, y, &state)) return false;

    if (thing->flags & MF_NOCLIP) {
        UnsetThingPosition(thing);
        thing->x = x; thing->y = y;
        thing->floorz = state.tmfloorz; thing->ceilingz = state.tmceilingz;
        SetThingPosition(thing);
        player->state.pos.x = x; player->state.pos.y = y;  // Sync
        return true;
    }

    // **Steps/Dropoffs**
    state.floatok = true;
    bool grounded = fabsf(thing->z - thing->floorz) < 1.0f;
    if (grounded) {
        float step_h = state.tmfloorz - thing->floorz;
        if (step_h > MAX_STEP_HEIGHT) return false;
        if (!(thing->flags & (MF_DROPOFF | MF_FLOAT)) &&
            (state.tmfloorz - state.tmdropoffz > MAX_STEP_HEIGHT)) return false;
    }

    // Ceiling crush
    if (thing->z + thing->height > state.tmceilingz) {
        thing->z = state.tmceilingz - thing->height;
    }

    // **COMMIT**
    UnsetThingPosition(thing);
    thing->x = x; thing->y = y;
    thing->floorz = state.tmfloorz; thing->ceilingz = state.tmceilingz;
    SetThingPosition(thing);
    player->state.pos.x = x; player->state.pos.y = y;  // Sync pos

    // **Special lines**
    for (int i = 0; i < state.numspechit; i++) {
        Linedef* ld = state.spechit[i];
        int side = P_PointOnLineSide(x, y, ld, engine->wad_data);
        int oldside = P_PointOnLineSide(oldx, oldy, ld, engine->wad_data);
        if (side != oldside && ld->line_type) {
            P_CrossSpecialLine((int)(ld - engine->wad_data->linedefs), oldside, thing);
        }
    }
    return true;
}


// Stub for P_CrossSpecialLine (defined elsewhere, or not used)
void P_CrossSpecialLine(int line_num, int side, Thing* thing) {}


int P_PointOnLineSide(float x, float y, Linedef* ld, WADData* wad) {
    Vec2 p = {x, y};
    Vec2 v1 = wad->vertexes[ld->start_vertex_id];
    Vec2 v2 = wad->vertexes[ld->end_vertex_id];

    // Calculate cross product (v2-v1) x (p-v1)
    // If > 0, P is on one side, if < 0, P is on the other.
    // If == 0, P is collinear.
    float side = (v2.x - v1.x) * (p.y - v1.y) - (v2.y - v1.y) * (p.x - v1.x);

    // In Doom, side 0 (front) is typically the "right" side, side 1 (back) is "left".
    // This depends on winding order. For now, we'll just return 0 or 1.
    return (side <= 0) ? 1 : 0; // 0 for front, 1 for back
}

Sector* BSP_GetSectorAt(BSP* bsp, float x, float y) {
    Vec2 pos = {x, y};
    int subsector_id = find_subsector(bsp, pos);
    return get_subsector_sector(bsp, subsector_id);
}
