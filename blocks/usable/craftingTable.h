#ifndef CRAFTING_TABLE_H
#define CRAFTING_TABLE_H

#include "usableBlock.h"

/** The crafting table: opens the 3x3 crafting window. */
typedef struct {
    UsableBlock base; /**< Base usable block; must remain the first field. */
} CraftingTable;

/**
 * @brief Initializes the crafting table definition.
 * @param table Instance to initialize.
 * @return void.
 */
void crafting_table_init(CraftingTable *table);

#endif
