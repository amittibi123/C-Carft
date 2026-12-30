#include "craft.h"

/**
 * @brief Registers the iron bars recipe: two rows of iron ore.
 * @return void.
 */
CRAFT_RECIPE(iron_bars)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_IRON_ORE_BLOCK, ITEM_TYPE_IRON_ORE_BLOCK, ITEM_TYPE_IRON_ORE_BLOCK,
        ITEM_TYPE_IRON_ORE_BLOCK, ITEM_TYPE_IRON_ORE_BLOCK, ITEM_TYPE_IRON_ORE_BLOCK,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid, ITEM_TYPE_IRON_BARS_BLOCK, 16);
}
