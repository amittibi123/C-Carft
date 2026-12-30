#include "craft.h"

/**
 * @brief Registers the wooden shovel recipe, made of planks and sticks.
 * @return void.
 */
CRAFT_RECIPE(shovel)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_STICK, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_STICK, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid, ITEM_TYPE_SHOVEL, 1);
}
