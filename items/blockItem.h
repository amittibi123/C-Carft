#ifndef BLOCK_ITEM_H
#define BLOCK_ITEM_H

#include "item.h"
#include "block.h"

/* BlockItem extends Item: Item must remain the first field. */
/** A placeable block item. Item is the base subobject and must remain first. */
typedef struct {
    Item item; /**< Base item identity and type. */
    BlockType blockType; /**< Block type placed when this item is used. */
} BlockItem;

struct Player;
struct World;

/**
 * Places the block represented by an item at the adjacent raycast position when placement is valid.
 * @param item Item being inspected or used.
 * @param player Player performing the interaction.
 * @param world World in which the interaction takes place.
 * @return The result or value produced by the operation.
 */
bool block_item_use(const Item *item, struct Player *player, struct World *world);
/**
 * Handles the attack callback for block items; block breaking is currently handled by the world interaction in main.
 * @param item Item being inspected or used.
 * @param player Player performing the interaction.
 * @param world World in which the interaction takes place.
 * @return void.
 */
void block_item_attack(const Item *item, struct Player *player, struct World *world);

#endif
