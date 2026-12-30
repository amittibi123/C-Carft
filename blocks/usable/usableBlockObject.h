#ifndef USABLE_BLOCK_OBJECT_H
#define USABLE_BLOCK_OBJECT_H

#include "craftingTable.h"

/** Owns one instance of each concrete usable block. */
typedef struct {
    CraftingTable craftingTable; /**< The crafting table instance. */
} UsableBlockObject;

/**
 * @brief Initializes the usable blocks and registers them by block type.
 * @param object Storage for the concrete instances.
 * @param registry Array of BLOCK_TYPE_COUNT definition pointers to fill.
 * @return void.
 */
void usable_block_object_init(UsableBlockObject *object, const BlockDef *registry[]);

#endif
