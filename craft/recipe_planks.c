#include "craft.h"

/**
 * @brief Registers the planks recipes: one log of any kind gives four planks.
 * @return void.
 */
CRAFT_RECIPE(planks)
{
    const ItemType grid1[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_LOG_BLOCK, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };
    const ItemType grid2[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_DARK_LOG_BLOCK, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };
    const ItemType grid3[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_SPECKLED_LOG_BLOCK, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };
    const ItemType grid4[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_BIRCH_LOG_BLOCK, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid1, ITEM_TYPE_PLANKS_BLOCK, 4);
    craft_recipe_init(grid2, ITEM_TYPE_PLANKS_BLOCK, 4);
    craft_recipe_init(grid3, ITEM_TYPE_PLANKS_BLOCK, 4);
    craft_recipe_init(grid4, ITEM_TYPE_PALE_PLANKS_BLOCK, 4);
}
