#include "craft.h"

/**
 * @brief Registers the lattice recipe: sticks in a plus shape.
 * @return void.
 */
CRAFT_RECIPE(lattice)
{
    const ItemType grid[CRAFT_GRID_SIZE] = {
        ITEM_TYPE_NONE, ITEM_TYPE_STICK, ITEM_TYPE_NONE,
        ITEM_TYPE_STICK, ITEM_TYPE_STICK, ITEM_TYPE_STICK,
        ITEM_TYPE_NONE, ITEM_TYPE_STICK, ITEM_TYPE_NONE
    };

    craft_recipe_init(grid, ITEM_TYPE_LATTICE_BLOCK, 2);
}
