#include "craft.h"

/**
 * @brief Registers the chest recipe: a ring of eight planks.
 * @return void.
 */
CRAFT_RECIPE(chest)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_PLANKS_BLOCK,
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_NONE, ITEM_TYPE_PLANKS_BLOCK,
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_PLANKS_BLOCK
    };

    craft_recipe_init(grid, ITEM_TYPE_CHEST_BLOCK, 1);
}
