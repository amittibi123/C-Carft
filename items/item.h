#ifndef ITEM_H
#define ITEM_H

#include <stdbool.h>

typedef enum {
    ITEM_TYPE_NONE = 0,
    ITEM_TYPE_GRASS_BLOCK,
    ITEM_TYPE_DIRT_BLOCK,
    ITEM_TYPE_STONE_BLOCK,
    ITEM_TYPE_SAND_BLOCK,
    ITEM_TYPE_AMOUNT
} ItemType;

typedef struct {
    ItemType type;
} Item;

Item item_create(ItemType type);
bool item_is_valid(const Item *item);

#endif
