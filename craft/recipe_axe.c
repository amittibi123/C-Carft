#include "craft.h"

/**
 * @brief Registers the wooden axe recipe in both directions, made of planks and sticks.
 * @return void.
 */
CRAFT_RECIPE(axe)
{
    const ItemType grid1[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_STICK, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_STICK, ITEM_TYPE_NONE
    };
    const ItemType grid2[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_STICK, ITEM_TYPE_PLANKS_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_STICK, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid1, ITEM_TYPE_AXE, 1);
    craft_recipe_init(grid2, ITEM_TYPE_AXE, 1);
}
