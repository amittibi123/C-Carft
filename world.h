#ifndef WORLD_H
#define WORLD_H

#include "list.h"
#include "chank.h"

#include <stdbool.h>

#define WORLD_DIR_MAX 512

typedef struct StorageState StorageState;

typedef struct World {
    List chunks;
    StorageState *storage;

    char dir[WORLD_DIR_MAX];
} World;


/* World */
World world_create(void);
bool world_set_directory(World *world, const char *directory);


/* Chunk storage */
bool world_storage_start(World *world, int seed, int scale, float amplitude);
void world_storage_request_update(World *world, float cam_x, float cam_z, int render_radius);
void world_storage_wait(World *world);


/* Chunks */
void world_add_chunk(World *world, Chank chunk);
bool world_has_chunk_at(const World *world, int startX, int startY, int startZ);

Block *world_get_block_at_locked(
    World *world,
    int x,
    int y,
    int z
);


/* Blocks */
bool world_set_block_at(World *world, int x, int y, int z, BlockType type);

/* חייבים להחזיק Read Lock של world->chunks בזמן הקריאה */
bool world_has_block_at_locked(const World *world, int x, int y, int z);


/* Rendering */
void world_draw(const World *world);


/* Cleanup */
void world_free(World *world);

#endif