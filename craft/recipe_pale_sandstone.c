#include "craft.h"

/**
 * @brief Registers the pale sandstone recipe: a 2x2 square of sandstone.
 * @return void.
 */
CRAFT_RECIPE(pale_sandstone)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_SANDSTONE_BLOCK, ITEM_TYPE_SANDSTONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_SANDSTONE_BLOCK, ITEM_TYPE_SANDSTONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid, ITEM_TYPE_SANDSTONE_PALE_BLOCK, 4);
}
