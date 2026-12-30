#ifndef LIQUID_BLOCK_H
#define LIQUID_BLOCK_H

#include "blockDef.h"

/** A liquid cube; no collision, breaks at once. */
typedef struct {
    BlockDef def; /**< Base definition; must remain the first field. */
} LiquidBlock;

/**
 * @brief Creates a liquid block using one atlas tile for every face.
 * @param type Block type being defined.
 * @param name Readable name.
 * @param tile Atlas tile of all faces.
 * @return The initialized block definition.
 */
LiquidBlock liquid_block_create(BlockType type, const char *name, int tile);

#endif
