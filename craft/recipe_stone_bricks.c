#include "craft.h"

/**
 * @brief Registers the stone bricks recipe: a 2x2 square of stone.
 * @return void.
 */
CRAFT_RECIPE(stone_bricks)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid, ITEM_TYPE_STONE_BRICKS_BLOCK, 4);
}
