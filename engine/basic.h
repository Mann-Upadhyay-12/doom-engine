//engine/basic.h
#ifndef BASIC_H
#define BASIC_H
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <SDL2/SDL.h>
/* ===============================
   DOOM ENGINE CONSTANTS
   =============================== */
#define NF_SUBSECTOR 0x8000
#define DOOM_W 760
#define DOOM_H 430
#define SCALE 2.5
#define WIDTH (DOOM_W * SCALE)
#define HEIGHT (DOOM_H * SCALE)
#define H_WIDTH (WIDTH / 2)
#define H_HEIGHT (HEIGHT / 2)
#define FOV 90.0
#define H_FOV (FOV / 2)
#define PLAYER_SPEED 100.0
#define PLAYER_ROT_SPEED 200.0
#define PLAYER_HEIGHT 40
#define SCREEN_DIST (H_WIDTH / tan(H_FOV * M_PI / 180.0))
#define MAX_SCALE 64.0
#define MIN_SCALE 0.00390625
#define MAX_STEP_HEIGHT 24.0f
#define SEGMENT_THICKNESS 1.0f  
/* ====================================== *
 * Hulls for decicing what aabb to use *
 * for bsp hitbox and collisions *
 *======================================= */
enum Hulls {
  hull1 , hull2 , hull3
};

typedef enum {
    MT_PLAYER, // Player thing type
    MT_ENEMY,  // Placeholder for enemies
    // Add other thing types as needed
} MobjType;

typedef enum {
    MF_NOCLIP = 1 << 0,
    MF_DEAD = 1 << 1, // Dead state for things
    // Add other flags as needed
} MobjFlag;
/* ===============================
   FORWARD DECLARATIONS
   =============================== */
typedef struct DoomEngine DoomEngine;
typedef struct ViewRenderer ViewRenderer;
typedef struct MapRenderer MapRenderer;
/* ===============================
   BASIC GEOMETRIC TYPES
   =============================== */
typedef struct Vec2 {
    float x, y;
} Vec2;
typedef struct BBox {
    int16_t top, bottom, left, right;
} BBox;
/* ===============================
   WAD STRUCTURES
   =============================== */
typedef struct Sector {
    int16_t floor_height, ceil_height;
    char floor_texture[9], ceil_texture[9];
    uint16_t light_level, type, tag;
} Sector;
typedef struct Sidedef {
    int16_t x_offset, y_offset;
    char upper_texture[9], lower_texture[9], middle_texture[9];
    uint16_t sector_id;
    Sector* sector;
} Sidedef;
typedef struct Linedef {
    uint16_t start_vertex_id, end_vertex_id;
    uint16_t flags, line_type, sector_tag;
    uint16_t front_sidedef_id, back_sidedef_id;
    Sidedef* front_sidedef;
    Sidedef* back_sidedef;
} Linedef;
typedef Linedef line_t;
typedef struct Seg {
    uint16_t start_vertex_id, end_vertex_id;
    int16_t angle;
    uint16_t linedef_id;
    int16_t direction, offset;
    Vec2* start_vertex;
    Vec2* end_vertex;
    Linedef* linedef;
    Sector* front_sector;
    Sector* back_sector;
    bool is_solid;
} Seg;
typedef struct SubSector {
    int16_t seg_count, first_seg_id;
} SubSector;
typedef struct Node {
    int16_t x_partition, y_partition;
    int16_t dx_partition, dy_partition;
    BBox bbox[2]; // 0: front, 1: back
    uint16_t front_child_id, back_child_id;
} Node;
typedef struct Thing {
    Vec2 pos;
    uint16_t angle,  flags;
    float x, y, z;
    float height;
    float ceilingz;
MobjType type;
float floorz;
int health;
} Thing;
typedef struct {
    uint8_t r, g, b;
} RGB;

typedef struct {
    RGB colors[256];
} Palette;

typedef struct {
    uint8_t map[256];
} ColorMap;

typedef struct {
    char name[9];
    int width;
    int height;
    uint8_t* data;
} Texture;

typedef struct WADData {
    Vec2* vertexes;
    Linedef* linedefs;
    Sidedef* sidedefs;
    Node* nodes;
    SubSector* sub_sectors;
    Seg* segments;
    Thing* things;
    Sector* sectors;
    Texture* textures;
    Palette* palettes;
    ColorMap* colormaps;
    int vertex_count, linedef_count, sidedef_count, node_count;
    int sub_sector_count, segment_count, thing_count, sector_count, texture_count, palette_count, colormap_count;
} WADData;
/* ===============================
   GAMEPLAY STRUCTURES
   =============================== */
#define MAX_GUNS 8
#define PLAYER_START_HEALTH 100
#define TICRATE 35
// ------------------------------------
// Weapon / Ammo / Power Enumerations
// ------------------------------------
typedef enum {
    WP_FIST,
    WP_PISTOL,
    WP_SHOTGUN,
    WP_CHAINGUN,
    WP_MISSILE,
    WP_PLASMA,
    WP_BFG,
    WP_CHAINSAW,
    WP_SUPERSHOTGUN,
    NUM_WEAPONS,
    WP_NOCHANGE
} WeaponType;
typedef enum {
    AM_CLIP, // bullets
    AM_SHELL, // shells
    AM_CELL, // plasma
    AM_MISL, // rockets
    NUM_AMMO,
    AM_NOAMMO
} AmmoType;
typedef enum {
    PW_INVULNERABILITY,
    PW_STRENGTH,
    PW_INVISIBILITY,
    PW_IRONFEET,
    PW_ALLMAP,
    PW_INFRARED,
    NUM_POWERS
} PowerType;
// ------------------------------------
// Gun Definition
// ------------------------------------
typedef struct Gun {
    WeaponType type; // Link to WP_* enum
    AmmoType ammo_type; // What ammo this gun uses
    char name[32]; // Display name
    int ammo; // Current ammo
    int max_ammo; // Max ammo capacity
    float fire_rate; // Shots per second
    float reload_time; // Time to reload
    float last_shot_time; // Timestamp of last shot
    bool is_reloading; // Reloading flag
    int damage; // Damage per shot
    bool automatic; // Automatic fire
    int projectile_type; // 0 = hitscan, 1 = projectile
    float projectile_speed;
    bool owned; // Player owns this weapon
} Gun;
// ------------------------------------
// Player Definition
// ------------------------------------
typedef struct {
    Vec2 pos;
    float angle; // Yaw
    float pitch; // Vertical look angle (degrees, positive = up, negative = down)
    float max_pitch; // e.g., 90.0f
    float min_pitch; // e.g., -90.0f
    float height;
    float vertical_velocity;
    Vec2 horizontal_velocity;
    bool is_crouching;
    bool jumping;
    bool double_jump;
    bool on_wall;
    float wall_stick_timer;
    Vec2 wall_normal;
    bool narrow_gap_detected;
    float dash_timer;
    bool is_sprinting;
    float accel;
    bool is_sliding; // New: Sliding state
    float slide_timer; // New: Slide duration
    bool ground_pound; // New: Ground pound active
} PlayerState;

typedef struct {
    int health, max_health;
    int armor_points, armor_type;
    bool backpack;
    int ammo[NUM_AMMO];
    int max_ammo[NUM_AMMO];
    float powers[NUM_POWERS];
} PlayerStats;

typedef struct {
    Gun* inventory[NUM_WEAPONS];
    bool weapon_owned[NUM_WEAPONS];
    WeaponType ready_weapon;
    WeaponType pending_weapon;
} PlayerInventory;

typedef struct Player {
    PlayerState state;
    PlayerStats stats;
    PlayerInventory inventory;
    Thing thing;
    bool last_ctrl_down;
    bool last_space_down;
    bool last_shift_down;
    int mx, my;
    float diag_move_corr;
    DoomEngine* engine;
} Player;

/* ===============================
   BSP STRUCTURES
   =============================== */
typedef struct BSP {
    DoomEngine* engine;
    Vec2* player_pos;
    float* player_angle;
    float player_height;
    Node* nodes;
    SubSector* sub_sectors;
    Seg* segs;
    int node_count, sub_sector_count, segment_count;
    int root_node_id;
    bool is_traverse_bsp;
    float* player_pitch; // Add pitch for vertical rendering

} BSP;
/* ===============================
   SEGMENT HANDLER STRUCTURE
   =============================== */
typedef struct SegHandler {
    DoomEngine* engine;
    WADData* wad_data;
    Vec2* player_pos;
    float* player_angle;
    float player_height;
    Seg* seg;
    float rw_angle1;
    bool* screen_range;
    float* x_to_angle;
    int* upper_clip;
    int* lower_clip;
} SegHandler;
/* ===============================
   RENDERER STRUCTURES
   =============================== */
struct ViewRenderer {
    SDL_Window* window;
    SDL_Renderer* renderer;
};
struct MapRenderer {
    DoomEngine* engine;
    Vec2* vertexes;
    int vertex_count;
    float x_min, x_max, y_min, y_max;
};
/* ===============================
   CORE ENGINE STRUCTURE
   =============================== */
struct DoomEngine {
    SDL_Window* window;
    ViewRenderer* view_renderer;
    MapRenderer* map_renderer;
    WADData* wad_data;
    Player* player;
    BSP* bsp;
    SegHandler* seg_handler;
    float dt;
    bool running;
    bool view_2d;
};

Vec2 vec2_scale(Vec2 v, float s);
float cross2d(Vec2 a, Vec2 b);
float vec2_dist_squared(Vec2 a, Vec2 b);
float vec2_dist(Vec2 a, Vec2 b);
float norm_angle(float angle);
float point_to_angle(Vec2 v, Vec2 player_pos);
bool circle_intersects_segment(Vec2 center, float radius, Vec2 p1, Vec2 p2);
/*
 collisions
 */
typedef struct AABB {
    Vec2 min; // Bottom-left corner
    Vec2 max; // Top-right corner
} AABB;


    // Thing flags from original Doom (adjusted for uint16_t)
    #define MF_SPECIAL      0x0001  // Call P_SpecialThing when touched.
    #define MF_SOLID        0x0002  // Blocks.
    #define MF_SHOOTABLE    0x0004  // Can be attacked.
    #define MF_NOSECTOR     0x0008  // Invisible to sector movement.
    #define MF_NOBLOCKMAP   0x0010  // Inert for blockmap movement.
    #define MF_AMBUSH       0x0020  // Deaf monster.
    #define MF_JUSTHIT      0x0040  // Try to attack right back.
    #define MF_JUSTATTACKED 0x0080  // Take at least one step before attacking.
    #define MF_SPAWNCEILING 0x0100  // Hang from ceiling instead of stand on floor.
    #define MF_NOGRAVITY    0x0200  // Don't apply gravity (every tic).
    #define MF_DROPOFF      0x0400  // Allow jumps from high places.
    #define MF_PICKUP       0x0800  // For players, will pick up items.
    #define MF_NOCLIP 0x0001
    #define MF_SLIDE        0x2000  // Keep info about sliding along walls.
    #define MF_FLOAT        0x4000  // Allow moves to any height, no gravity.
    #define MF_TELEPORT     0x8000  // Don't cross lines or look at heights on teleport.


#define MAXSPECIALCROSS 8

typedef struct CollisionState {
    bool floatok;
    float tmfloorz;
    float tmceilingz;
    float tmdropoffz;
    Linedef* spechit[MAXSPECIALCROSS];
    int numspechit;
} CollisionState;

    // Function declarations for movement
    bool P_TryMove(Player* player, float x, float y);

    void P_UnsetThingPosition(Thing* thing);
    void P_SetThingPosition(Thing* thing);
    void P_CrossSpecialLine(int line_num, int side, Thing* thing);

    // BSP functions used in player.c
    float bsp_get_sub_sector_height(BSP* bsp);
    float bsp_get_sub_sector_ceil_height(BSP* bsp);

    // Player functions
    Player* create_player(DoomEngine* engine);
    void free_player(Player* player);
    bool clip_move(DoomEngine* engine, Vec2* old_pos, Vec2* new_pos, float radius, Player* player);
    void player_switch_weapon(Player* player, WeaponType new_weapon);
    void player_fire_weapon(Player* player, float current_time);
    void player_jump(Player* player);
    void player_control(Player* player, float dt);
    void player_update(Player* player);

float point_to_segment_dist(Vec2 p, Vec2 a, Vec2 b) ;
#endif // BASIC_H
