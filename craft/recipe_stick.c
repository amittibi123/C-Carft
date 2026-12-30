#include "craft.h"

/**
 * @brief Registers the stick recipe: two planks in a column.
 * @return void.
 */
CRAFT_RECIPE(stick)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid, ITEM_TYPE_STICK, 4);
}
