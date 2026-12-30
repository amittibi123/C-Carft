#ifndef PLANT_BLOCK_H
#define PLANT_BLOCK_H

#include "blockDef.h"

/** A plant drawn as two crossed quads; no collision, breaks at once. */
typedef struct {
    BlockDef def; /**< Base definition; must remain the first field. */
} PlantBlock;

/**
 * @brief Creates a plant block using one atlas tile for every face.
 * @param type Block type being defined.
 * @param name Readable name.
 * @param tile Atlas tile of all faces.
 * @return The initialized block definition.
 */
PlantBlock plant_block_create(BlockType type, const char *name, int tile);

#endif
