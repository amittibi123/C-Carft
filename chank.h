#ifndef CHANK_H
#define CHANK_H

#include "block.h"
#include "list.h"
#include "config.h"

/**
 * @brief Stores a fixed-size section of the generated world.
 * Blocks are indexed by local X, Z, then Y coordinates.
 */
typedef struct {
    int startX; /**< World-space X coordinate of the chunk origin. */
    int startY; /**< World-space Y coordinate of the chunk origin. */
    int startZ; /**< World-space Z coordinate of the chunk origin. */
    Block blocks[CHANK_SIZE][CHANK_SIZE][CHANK_HIGHT]; /**< Blocks indexed by local X, Z, then Y. */
} Chank;

/**
 * @brief Generates a chunk of terrain using seeded two-dimensional value noise.
 * @param world World list parameter; currently unused by the generator.
 * @param chunk Destination chunk; nothing happens if NULL.
 * @param startX World-space X coordinate of the chunk origin.
 * @param startY World-space Y coordinate of the chunk origin.
 * @param startZ World-space Z coordinate of the chunk origin.
 * @param seed Seed controlling deterministic terrain generation.
 * @param scale Scale used to sample the noise field.
 * @param amplitude Maximum height contribution from the noise value.
 * @return void.
 */
void chank_gen(List *world, Chank *chunk, int startX, int startY, int startZ, const int seed, const int scale, const float amplitude);

#endif
