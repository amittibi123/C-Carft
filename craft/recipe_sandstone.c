#include "craft.h"

/**
 * @brief Registers the sandstone recipe: a 2x2 square of sand.
 * @return void.
 */
CRAFT_RECIPE(sandstone)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_SAND_BLOCK, ITEM_TYPE_SAND_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_SAND_BLOCK, ITEM_TYPE_SAND_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid, ITEM_TYPE_SANDSTONE_BLOCK, 1);
}
