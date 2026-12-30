#include "usableBlockObject.h"

void usable_block_object_init(UsableBlockObject *object, const BlockDef *registry[])
{
    crafting_table_init(&object->craftingTable);

    /* Upcast: CraftingTable -> UsableBlock -> BlockDef. */
    registry[BLOCK_CRAFTING_TABLE] = &object->craftingTable.base.def;
}
