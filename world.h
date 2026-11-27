#ifndef WORLD_H
#define WORLD_H

#include "list.h"
#include "chank.h"
#include <stdbool.h>

typedef struct {
    List chunks;
} World;

World world_create(void);
void world_add_chunk(World *world, Chank chunk);
bool world_has_chunk_at(const World *world, int startX, int startY, int startZ);
void world_update_chunks(World *world, float cam_x, float cam_z, int render_radius);
void world_draw(const World *world);
void world_free(World *world);

#endif
