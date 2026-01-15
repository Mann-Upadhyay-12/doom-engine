//engine/utils.h
#ifndef UTILS_H
#define UTILS_H

#include <stdlib.h>
#include "basic.h"

typedef struct {
    int *data;
    int count;
    int capacity;
} IntBuffer;

static inline void init_int_buffer(IntBuffer *buf) {
    buf->data = NULL;
    buf->count = 0;
    buf->capacity = 0;
}

static inline void push_int_buffer(IntBuffer *buf, int value) {
    if (buf->count >= buf->capacity) {
        buf->capacity = buf->capacity == 0 ? 8 : buf->capacity * 2;
        buf->data = realloc(buf->data, buf->capacity * sizeof(int));
    }
    buf->data[buf->count++] = value;
}

static inline void free_int_buffer(IntBuffer *buf) {
    free(buf->data);
    buf->data = NULL;
    buf->count = 0;
    buf->capacity = 0;
}

static inline Vec2 vec2_add(Vec2 a, Vec2 b) {
    return (Vec2){a.x + b.x, a.y + b.y};
}

static inline Vec2 vec2_sub(Vec2 a, Vec2 b) {
    return (Vec2){a.x - b.x, a.y - b.y};
}

static inline float vec2_dot(Vec2 a, Vec2 b) {
    return a.x * b.x + a.y * b.y;
}

float point_to_angle(Vec2 v, Vec2 player_pos);
float norm_angle(float angle);

#endif
