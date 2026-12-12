#ifndef BLOCK_ITEM_H
#define BLOCK_ITEM_H

#include "item.h"
#include "block.h"

/* BlockItem extends Item: Item must remain the first field. */
typedef struct {
    Item item;
    BlockType blockType;
} BlockItem;

struct Player;
struct World;

bool block_item_use(const Item *item, struct Player *player, struct World *world);
void block_item_attack(const Item *item, struct Player *player, struct World *world);

#endif
