#ifndef WORLD_H
#define WORLD_H

#include "list.h"
#include "chank.h"

#include <stdbool.h>

#define WORLD_DIR_MAX 512

typedef struct StorageState StorageState;

/**
 * @brief Owns loaded chunks and the background storage worker for a world.
 */
typedef struct World {
    List chunks; /**< Thread-safe list containing loaded Chank values. */
    StorageState *storage; /**< Background storage state, or NULL when stopped. */

    char dir[WORLD_DIR_MAX]; /**< Directory used to persist chunk cache files. */
} World;


/* World */
/**
 * @brief World Create.
 * @return World result.
 */
World world_create(void);
/**
 * @brief World Set Directory.
 * @param world World input used by this function.
 * @param directory Directory input used by this function.
 * @return bool result.
 */
bool world_set_directory(World *world, const char *directory);


/* Chunk storage */
/**
 * @brief World Storage Start.
 * @param world World input used by this function.
 * @param seed Seed input used by this function.
 * @param scale Scale input used by this function.
 * @param amplitude Amplitude input used by this function.
 * @return bool result.
 */
bool world_storage_start(World *world, int seed, int scale, float amplitude);
/**
 * @brief World Storage Request Update.
 * @param world World input used by this function.
 * @param cam_x Cam X input used by this function.
 * @param cam_z Cam Z input used by this function.
 * @param render_radius Render Radius input used by this function.
 * @return void.
 */
void world_storage_request_update(World *world, float cam_x, float cam_z, int render_radius);
/**
 * @brief World Storage Wait.
 * @param world World input used by this function.
 * @return void.
 */
void world_storage_wait(World *world);


/* Chunks */
/**
 * @brief Appends a copy of a chunk to the world.
 * @param world World receiving the chunk; nothing happens if NULL.
 * @param chunk Chunk to copy; nothing happens if NULL.
 * @return void.
 */
void world_add_chunk(World *world, const Chank *chunk);
/**
 * @brief World Has Chunk At.
 * @param world World input used by this function.
 * @param startX StartX input used by this function.
 * @param startY StartY input used by this function.
 * @param startZ StartZ input used by this function.
 * @return bool result.
 */
bool world_has_chunk_at(const World *world, int startX, int startY, int startZ);

/** @brief Finds a block by world coordinates while the caller holds the chunk-list lock.
 * @param world World containing the chunks.
 * @param x World-space X coordinate.
 * @param y World-space Y coordinate.
 * @param z World-space Z coordinate.
 * @return Pointer to the block, or NULL when no loaded chunk contains it.
 */
Block *world_get_block_at_locked(
    World *world,
    int x,
    int y,
    int z
);


/* Blocks */
/**
 * @brief World Set Block At.
 * @param world World input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param type Type input used by this function.
 * @return bool result.
 */
bool world_set_block_at(World *world, int x, int y, int z, BlockType type);

/* חייבים להחזיק Read Lock של world->chunks בזמן הקריאה */
/**
 * @brief World Has Block At Locked.
 * @param world World input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @return bool result.
 */
bool world_has_block_at_locked(const World *world, int x, int y, int z);


/* Rendering */
/**
 * @brief World Draw.
 * @param world World input used by this function.
 * @return void.
 */
void world_draw(const World *world);


/* Cleanup */
/**
 * @brief World Free.
 * @param world World input used by this function.
 * @return void.
 */
void world_free(World *world);

#endif