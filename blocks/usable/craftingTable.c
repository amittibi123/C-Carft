#include "craftingTable.h"

/**
 * @brief Right-click action of the crafting table.
 * @param block Crafting table being used; unused.
 * @return BLOCK_ACTION_OPEN_CRAFTING.
 */
static BlockAction crafting_table_use(const UsableBlock *block)
{
    (void)block;
    return BLOCK_ACTION_OPEN_CRAFTING;
}

void crafting_table_init(CraftingTable *table)
{
    /* The atlas has no crafting table art, so existing wood tiles are used. */
    table->base = usable_block_create(BLOCK_CRAFTING_TABLE, "CRAFTING_TABLE",
                                      43, 59, 97, 4, 10.0f, crafting_table_use);
}
