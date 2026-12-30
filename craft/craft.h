#ifndef CRAFT_H
#define CRAFT_H

#include "item.h"

#include <stdbool.h>

#define CRAFT_GRID_WIDTH 3
#define CRAFT_GRID_SIZE (CRAFT_GRID_WIDTH * CRAFT_GRID_WIDTH)

/**
 * @brief Defines a function that registers a recipe automatically before main runs.
 *
 * Every recipe lives in its own craft/recipe_<name>.c file. The Makefile compiles
 * all of them, so adding a recipe needs no change anywhere else.
 * Relies on the GCC/Clang constructor attribute.
 */
#define CRAFT_RECIPE(name) \
    static void __attribute__((constructor)) register_recipe_##name(void)

/** What a recipe produces. */
typedef struct {
    ItemType type;       /**< Item produced by the recipe. */
    unsigned int amount; /**< Number of items produced by one craft. */
} CraftResult;

/**
 * @brief Adds a recipe. The pattern may be placed anywhere in the grid when crafting.
 * @param grid Row-major 3x3 pattern; ITEM_TYPE_NONE marks an empty cell.
 * @param output Item the recipe produces.
 * @param amount Number of items produced; must be greater than zero.
 * @return true if added; false for invalid input, a pattern that is already
 *         registered, or an allocation failure.
 */
bool craft_recipe_init(
    const ItemType grid[CRAFT_GRID_SIZE],
    ItemType output,
    unsigned int amount
);

/**
 * @brief Looks up the recipe matching the items in a crafting grid.
 * @param grid Row-major 3x3 grid; ITEM_TYPE_NONE marks an empty cell.
 * @param result Receives the recipe output; unchanged when there is no match.
 * @return true if a recipe matches, otherwise false.
 */
bool craft_find(const ItemType grid[CRAFT_GRID_SIZE], CraftResult *result);

#endif
