#include "craft.h"

/**
 * @brief Registers the crafting table recipe: a 2x2 square of planks.
 * @return void.
 */
CRAFT_RECIPE(crafting_table)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE,         ITEM_TYPE_NONE,         ITEM_TYPE_NONE
    };

    craft_recipe_init(grid, ITEM_TYPE_CRAFTING_TABLE_BLOCK, 1);
}
