#ifndef WORLD_H
#define WORLD_H

#include "list.h"
#include "chank.h"
#include <stdbool.h>

typedef struct StorageState StorageState;

typedef struct World {
    List chunks;
    StorageState *storage;
} World;

World world_create(void);

bool world_storage_start(World *world, int seed, int scale, float amplitude);
void world_storage_request_update(World *world, float cam_x, float cam_z, int render_radius);
void world_storage_wait(World *world);

void world_add_chunk(World *world, Chank chunk);
bool world_has_chunk_at(const World *world, int startX, int startY, int startZ);
Block *world_get_block_at_locked(
    World *world,
    int x,
    int y,
    int z
);

/* Thread-safe block update. Returns false when the target chunk is not loaded. */
bool world_set_block_at(World *world, int x, int y, int z, BlockType type);

/* חייבים להחזיק Read Lock של world->chunks בזמן הקריאה */
bool world_has_block_at_locked(const World *world, int x, int y, int z);

void world_draw(const World *world);
void world_free(World *world);

#endif
