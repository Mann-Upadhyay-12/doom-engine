//engine/basic.c
// File: basic.c
#include "basic.h"
Vec2 vec2_sub(Vec2 a, Vec2 b) {
    return (Vec2){a.x - b.x, a.y - b.y};
}

Vec2 vec2_add(Vec2 a, Vec2 b) {
    return (Vec2){a.x + b.x, a.y + b.y};
}

Vec2 vec2_scale(Vec2 v, float s) {
    return (Vec2){v.x * s, v.y * s};
}

float cross2d(Vec2 a, Vec2 b) {
    return a.x * b.y - a.y * b.x;
}

float vec2_dist_squared(Vec2 a, Vec2 b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

float vec2_dist(Vec2 a, Vec2 b) {
    return sqrtf(vec2_dist_squared(a, b));
}


float norm_angle(float angle) {
    while (angle < 0) angle += 360.0;
    while (angle >= 360.0) angle -= 360.0;
    return angle;
}

float point_to_angle(Vec2 v, Vec2 player_pos) {
    float dx = v.x - player_pos.x;
    float dy = v.y - player_pos.y;
    float angle = atan2(dy, dx) * 180.0f / M_PI;  // atan2 returns [-pi, pi]
    return norm_angle(angle);
}

bool circle_intersects_segment(Vec2 center, float radius, Vec2 p1, Vec2 p2) {
    Vec2 d = vec2_sub(p2, p1);
    Vec2 f = vec2_sub(p1, center);

    float a = d.x*d.x + d.y*d.y;
    float b = 2*(f.x*d.x + f.y*d.y);
    float c = f.x*f.x + f.y*f.y - radius*radius;

    if (a < 1e-6f) return vec2_dist_squared(center, p1) <= radius*radius;

    float discriminant = b*b - 4*a*c;
    if (discriminant < 0) return false;

    discriminant = sqrtf(discriminant);
    float t1 = (-b - discriminant) / (2*a);
    float t2 = (-b + discriminant) / (2*a);

    return (t1 >= 0 && t1 <= 1) || (t2 >= 0 && t2 <= 1);
}
float point_to_segment_dist(Vec2 p, Vec2 a, Vec2 b) {
    Vec2 ab = vec2_sub(b, a);
    Vec2 ap = vec2_sub(p, a);
    float proj = ap.x * ab.x + ap.y * ab.y;
    float len_sq = ab.x*ab.x + ab.y*ab.y;
    if (len_sq == 0) return vec2_dist(p, a);
    float t = fmaxf(0, fminf(1, proj / len_sq));
    Vec2 closest = vec2_add(a, vec2_scale(ab, t));
    return vec2_dist(p, closest);
}
