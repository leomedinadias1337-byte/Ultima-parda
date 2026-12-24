#ifndef SETE_MODEL_H
#define SETE_MODEL_H

#include "engine.h"

typedef struct {
    Vec3 a, b, c;
    uint32_t color;
} ModelTriangle;

typedef enum {
    MODEL_BUILTIN_CABIN = 0,
    MODEL_BUILTIN_CAR,
    MODEL_BUILTIN_TREE,
    MODEL_BUILTIN_ROCK,
    MODEL_BUILTIN_ROAD
} BuiltinModel;

typedef struct {
    ModelTriangle *triangles;
    int triangle_count;
    int triangle_capacity;
    Vec3 bounds_min;
    Vec3 bounds_max;
    bool loaded;
} Model;

/* OBJ loader: vertices, polygon faces and simple usemtl names; no runtime deps. */
bool model_load_obj(Model *model, const char *path, uint32_t fallback_color);
bool model_load_builtin(Model *model, BuiltinModel kind);
void model_release(Model *model);
float model_ground_y(const Model *model, float terrain_y, float scale_y);
void model_draw(Renderer *renderer, const Model *model, Vec3 origin,
                Vec3 scale, float yaw);

#endif
