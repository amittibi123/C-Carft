#ifndef USABLE_BLOCK_H
#define USABLE_BLOCK_H

#include "blockDef.h"

/** What the game should do after a block is used. */
typedef enum {
    BLOCK_ACTION_NONE = 0,     /**< The block has no use action. */
    BLOCK_ACTION_OPEN_CRAFTING /**< Open the 3x3 crafting window. */
} BlockAction;

typedef struct UsableBlock UsableBlock;

/** A solid cube that reacts to a right click. */
struct UsableBlock {
    BlockDef def; /**< Base definition; must remain the first field. */

    /* "virtual" method: each usable block sets its own */
    BlockAction (*use)(const UsableBlock *block); /**< Returns the action of a right click. */
};

/**
 * @brief Constructor of the parent class of all usable blocks.
 * @param type Block type being defined.
 * @param name Readable name.
 * @param top Atlas tile of the top face.
 * @param side Atlas tile of the side faces.
 * @param front Atlas tile of the front face.
 * @param bottom Atlas tile of the bottom face.
 * @param health Damage needed to break the block.
 * @param use Callback run on right click.
 * @return The initialized usable block.
 */
UsableBlock usable_block_create(BlockType type, const char *name, int top, int side,
                                int front, int bottom, float health,
                                BlockAction (*use)(const UsableBlock *block));

#endif
