#include "craft.h"
#include "hashmap.h"

#include <stdio.h>
#include <stdlib.h>

/* Maps a normalized ItemType[CRAFT_GRID_SIZE] pattern to its CraftResult. */
static HashMap recipes;

/**
 * @brief Releases the recipe map when the program exits.
 * @return void.
 */
static void free_recipes(void)
{
    hashmap_free(&recipes);
}

/**
 * @brief Copies a grid with its pattern moved to the top-left corner, so the
 *        position of the pattern inside the grid does not matter.
 * @param grid Grid to normalize.
 * @param normalized Receives the shifted grid.
 * @return true if the grid holds at least one item, otherwise false.
 */
static bool normalize_grid(
    const ItemType grid[CRAFT_GRID_SIZE],
    ItemType normalized[CRAFT_GRID_SIZE]
)
{
    int firstRow = CRAFT_GRID_WIDTH;
    int firstColumn = CRAFT_GRID_WIDTH;

    for (int i = 0; i < CRAFT_GRID_SIZE; i++)
    {
        normalized[i] = ITEM_TYPE_NONE;

        if (grid[i] == ITEM_TYPE_NONE)
        {
            continue;
        }

        if (i / CRAFT_GRID_WIDTH < firstRow)
        {
            firstRow = i / CRAFT_GRID_WIDTH;
        }

        if (i % CRAFT_GRID_WIDTH < firstColumn)
        {
            firstColumn = i % CRAFT_GRID_WIDTH;
        }
    }

    if (firstRow == CRAFT_GRID_WIDTH)
    {
        return false;
    }

    for (int row = firstRow; row < CRAFT_GRID_WIDTH; row++)
    {
        for (int column = firstColumn; column < CRAFT_GRID_WIDTH; column++)
        {
            int target = (row - firstRow) * CRAFT_GRID_WIDTH + (column - firstColumn);
            normalized[target] = grid[row * CRAFT_GRID_WIDTH + column];
        }
    }

    return true;
}

bool craft_recipe_init(
    const ItemType grid[CRAFT_GRID_SIZE],
    ItemType output,
    unsigned int amount
)
{
    ItemType key[CRAFT_GRID_SIZE];

    if (!grid || output <= ITEM_TYPE_NONE || output >= ITEM_TYPE_AMOUNT ||
        amount == 0 || !normalize_grid(grid, key))
    {
        return false;
    }

    /* Created on first use: recipes register before main runs. */
    if (!recipes.buckets)
    {
        recipes = hashmap_create(sizeof(key), sizeof(CraftResult));

        if (!recipes.buckets)
        {
            return false;
        }

        atexit(free_recipes);
    }

    if (hashmap_get(&recipes, key))
    {
        fprintf(stderr, "Duplicate crafting recipe for item %d ignored.\n", (int)output);
        return false;
    }

    CraftResult result = { .type = output, .amount = amount };

    return hashmap_put(&recipes, key, &result);
}

bool craft_find(const ItemType grid[CRAFT_GRID_SIZE], CraftResult *result)
{
    ItemType key[CRAFT_GRID_SIZE];

    if (!grid || !result || !normalize_grid(grid, key))
    {
        return false;
    }

    const CraftResult *found = hashmap_get(&recipes, key);

    if (!found)
    {
        return false;
    }

    *result = *found;
    return true;
}
