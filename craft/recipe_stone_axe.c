#include "craft.h"

/**
 * @brief Registers the stone axe recipe in both directions, made of stone or cobblestone and sticks.
 * @return void.
 */
CRAFT_RECIPE(stone_axe)
{
    const ItemType grid1[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_STICK, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_STICK, ITEM_TYPE_NONE
    };
    const ItemType grid2[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_STICK, ITEM_TYPE_STONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_STICK, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };
    const ItemType grid3[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_COBBLESTONE_BLOCK, ITEM_TYPE_COBBLESTONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_COBBLESTONE_BLOCK, ITEM_TYPE_STICK, ITEM_TYPE_NONE,
        ITEM_TYPE_NONE, ITEM_TYPE_STICK, ITEM_TYPE_NONE
    };
    const ItemType grid4[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_COBBLESTONE_BLOCK, ITEM_TYPE_COBBLESTONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_STICK, ITEM_TYPE_COBBLESTONE_BLOCK, ITEM_TYPE_NONE,
        ITEM_TYPE_STICK, ITEM_TYPE_NONE, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid1, ITEM_TYPE_STONE_AXE, 1);
    craft_recipe_init(grid2, ITEM_TYPE_STONE_AXE, 1);
    craft_recipe_init(grid3, ITEM_TYPE_STONE_AXE, 1);
    craft_recipe_init(grid4, ITEM_TYPE_STONE_AXE, 1);
}
