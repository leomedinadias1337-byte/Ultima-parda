#include "model.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <math.h>

#define MODEL_MAX_VERTICES 8192
#define MODEL_MAX_TRIANGLES 12000

static uint32_t material_color(const char *name, uint32_t fallback) {
    if (!name) return fallback;
    if (strcmp(name,"bark")==0) return 0x00382A20u;
    if (strcmp(name,"bark_light")==0) return 0x00574432u;
    if (strcmp(name,"leaf_dark")==0) return 0x00182D20u;
    if (strcmp(name,"leaf")==0) return 0x0027442Au;
    if (strcmp(name,"leaf_light")==0) return 0x003B5937u;
    if (strcmp(name,"stone")==0) return 0x00464A47u;
    if (strcmp(name,"stone_light")==0) return 0x00626861u;
    if (strcmp(name,"stone_dark")==0) return 0x002D322Fu;
    if (strcmp(name,"road")==0) return 0x003B3934u;
    if (strcmp(name,"road_edge")==0) return 0x005C5548u;
    if (strcmp(name,"paint")==0) return 0x00545D5Au;
    if (strcmp(name,"paint_light")==0) return 0x00707970u;
    if (strcmp(name,"rubber")==0) return 0x00131516u;
    if (strcmp(name,"metal")==0) return 0x00535C5Du;
    if (strcmp(name,"glass")==0) return 0x00283D43u;
    if (strcmp(name,"lamp")==0) return 0x00B59B66u;
    if (strcmp(name,"wood")==0) return 0x00523A2Au;
    if (strcmp(name,"wood_light")==0) return 0x00785A3Du;
    if (strcmp(name,"roof")==0) return 0x00342F2Cu;
    if (strcmp(name,"roof_light")==0) return 0x00483F38u;
    if (strcmp(name,"window")==0) return 0x001A3035u;
    if (strcmp(name,"trim")==0) return 0x00805D3Du;
    if (strcmp(name,"interior")==0) return 0x0048392Eu;
    return fallback;
}

static int obj_vertex_index(const char *token, int vertex_count) {
    char *end = NULL;
    long raw;
    errno = 0;
    raw = strtol(token, &end, 10);
    if (errno || end == token || raw == 0) return -1;
    if (raw > 0) raw -= 1;
    else raw = (long)vertex_count + raw;
    if (raw < 0 || raw >= vertex_count) return -1;
    return (int)raw;
}

static bool append_triangle(Model *m, Vec3 a, Vec3 b, Vec3 c, uint32_t color) {
    if (m->triangle_count >= MODEL_MAX_TRIANGLES) return false;
    if (m->triangle_count >= m->triangle_capacity) {
        int next = m->triangle_capacity ? m->triangle_capacity * 2 : 256;
        if (next > MODEL_MAX_TRIANGLES) next = MODEL_MAX_TRIANGLES;
        ModelTriangle *p = (ModelTriangle *)realloc(m->triangles,
                                    (size_t)next * sizeof(ModelTriangle));
        if (!p) return false;
        m->triangles = p;
        m->triangle_capacity = next;
    }
    ModelTriangle *t = &m->triangles[m->triangle_count++];
    t->a = a; t->b = b; t->c = c; t->color = color;
    return true;
}

static void bounds_add(Model *m, Vec3 p, bool *first) {
    if (*first) {
        m->bounds_min = p;
        m->bounds_max = p;
        *first = false;
        return;
    }
    if (p.x < m->bounds_min.x) m->bounds_min.x = p.x;
    if (p.y < m->bounds_min.y) m->bounds_min.y = p.y;
    if (p.z < m->bounds_min.z) m->bounds_min.z = p.z;
    if (p.x > m->bounds_max.x) m->bounds_max.x = p.x;
    if (p.y > m->bounds_max.y) m->bounds_max.y = p.y;
    if (p.z > m->bounds_max.z) m->bounds_max.z = p.z;
}

bool model_load_obj(Model *model, const char *path, uint32_t fallback_color) {
    FILE *f;
    Vec3 *vertices;
    int vertex_count = 0;
    char line[2048];
    char current_material[64] = "";
    uint32_t color = fallback_color;
    bool first = true;
    bool ok = false;
    if (!model || !path) return false;
    model_release(model);
    f = fopen(path, "rb");
    if (!f) return false;
    vertices = (Vec3 *)malloc((size_t)MODEL_MAX_VERTICES * sizeof(Vec3));
    if (!vertices) { fclose(f); return false; }

    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        while (isspace((unsigned char)*p)) ++p;
        if (p[0] == 'v' && isspace((unsigned char)p[1])) {
            float x, y, z;
            if (vertex_count >= MODEL_MAX_VERTICES) continue;
            if (sscanf(p + 1, "%f %f %f", &x, &y, &z) == 3) {
                vertices[vertex_count] = sg_v3(x,y,z);
                bounds_add(model, vertices[vertex_count], &first);
                vertex_count++;
            }
        } else if (strncmp(p, "usemtl", 6) == 0 && isspace((unsigned char)p[6])) {
            char *name = p + 6;
            while (isspace((unsigned char)*name)) ++name;
            size_t n = strcspn(name, " \t\r\n");
            if (n >= sizeof(current_material)) n = sizeof(current_material) - 1;
            memcpy(current_material, name, n);
            current_material[n] = '\0';
            color = material_color(current_material, fallback_color);
        } else if (p[0] == 'f' && isspace((unsigned char)p[1])) {
            int indices[64];
            int n = 0;
            char *tok = strtok(p + 1, " \t\r\n");
            while (tok && n < 64) {
                int index = obj_vertex_index(tok, vertex_count);
                if (index >= 0) indices[n++] = index;
                else { n = 0; break; }
                tok = strtok(NULL, " \t\r\n");
            }
            if (n >= 3) {
                for (int i = 1; i < n - 1; ++i) {
                    if (!append_triangle(model, vertices[indices[0]],
                                         vertices[indices[i]], vertices[indices[i+1]], color)) {
                        goto done;
                    }
                }
            }
        }
    }
    ok = vertex_count >= 3 && model->triangle_count > 0 && !first;

done:
    fclose(f);
    free(vertices);
    if (ok) model->loaded = true;
    else model_release(model);
    return ok;
}

void model_release(Model *model) {
    if (!model) return;
    free(model->triangles);
    memset(model, 0, sizeof(*model));
}

float model_ground_y(const Model *model, float terrain_y, float scale_y) {
    if (!model || !model->loaded) return terrain_y;
    return terrain_y - model->bounds_min.y * scale_y;
}

void model_draw(Renderer *r, const Model *model, Vec3 origin, Vec3 scale, float yaw) {
    if (!r || !model || !model->loaded) return;
    float cy = cosf(yaw), sy = sinf(yaw);
    for (int i = 0; i < model->triangle_count; ++i) {
        const ModelTriangle *t = &model->triangles[i];
        Vec3 src[3] = {t->a,t->b,t->c};
        Vec3 dst[3];
        for (int k = 0; k < 3; ++k) {
            float lx = src[k].x * scale.x;
            float ly = src[k].y * scale.y;
            float lz = src[k].z * scale.z;
            dst[k] = sg_v3(origin.x + lx*cy + lz*sy,
                           origin.y + ly,
                           origin.z - lx*sy + lz*cy);
        }
        renderer_triangle(r,dst[0],dst[1],dst[2],t->color);
    }
}
