#include "craft.h"

/**
 * @brief Registers the planks recipe: one log gives four planks.
 * @return void.
 */
CRAFT_RECIPE(planks)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_LOG_BLOCK, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE,      ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE,      ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid, ITEM_TYPE_PLANKS_BLOCK, 4);
}
