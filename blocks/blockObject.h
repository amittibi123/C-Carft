#ifndef BLOCK_OBJECT_H
#define BLOCK_OBJECT_H

#include "blockDef.h"
#include "fullBlock.h"
#include "plantBlock.h"
#include "liquidBlock.h"
#include "usableBlockObject.h"

/**
 * @brief Returns the definition of a block type.
 *        The registry is built on the first call; safe to call from any thread.
 * @param type Block type to look up.
 * @return The definition, or the air definition for an invalid type.
 */
const BlockDef *block_object_get(BlockType type);

/**
 * @brief Runs the right-click action of a block type.
 * @param type Block type being used.
 * @return The action of a usable block, otherwise BLOCK_ACTION_NONE.
 */
BlockAction block_object_use(BlockType type);

#endif
