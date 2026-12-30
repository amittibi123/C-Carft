#ifndef FULL_BLOCK_H
#define FULL_BLOCK_H

#include "blockDef.h"

/** A block filling its whole cell, solid to the player. */
typedef struct {
    BlockDef def; /**< Base definition; must remain the first field. */
} FullBlock;

/**
 * @brief Creates an opaque full block.
 * @param type Block type being defined.
 * @param name Readable name.
 * @param top Atlas tile of the top face.
 * @param side Atlas tile of the side faces.
 * @param front Atlas tile of the front face.
 * @param bottom Atlas tile of the bottom face.
 * @param tint Color tint.
 * @param health Damage needed to break the block.
 * @return The initialized block definition.
 */
FullBlock full_block_create(BlockType type, const char *name, int top, int side,
                            int front, int bottom, BlockTint tint, float health);

/**
 * @brief Creates a full block whose tiles have transparent pixels.
 * @param type Block type being defined.
 * @param name Readable name.
 * @param top Atlas tile of the top face.
 * @param side Atlas tile of the side faces.
 * @param front Atlas tile of the front face.
 * @param bottom Atlas tile of the bottom face.
 * @param tint Color tint.
 * @param health Damage needed to break the block.
 * @return The initialized block definition.
 */
FullBlock full_block_create_cutout(BlockType type, const char *name, int top, int side,
                                   int front, int bottom, BlockTint tint, float health);

#endif
