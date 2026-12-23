#include "item.h"
#include "itemObject.h"
#include "itemEntity.h"

Item item_create(ItemType type)
{
    if (type < ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT)
        type = ITEM_TYPE_NONE;

    return (Item){ .type = type };
}

bool item_is_valid(const Item *item)
{
    return item && item->type > ITEM_TYPE_NONE && item->type < ITEM_TYPE_AMOUNT;
}

void item_use(void *ptr)
{
    (void)ptr;
}

/* Default attack: runs when the block's health is gone.
   Removes the block the player is looking at and drops it. */
void item_attack(const Item *item,
                 struct Player *player,
                 struct World *world,
                 const struct ItemObject *object,
                 List *drops)
{
    (void)item;   /* NULL for the empty hand */

    const RaycastHit hit = player->raycast;
    ItemType dropType = item_object_item_from_block(hit.blockType);

    if (!world_set_block_at(world, hit.x, hit.y, hit.z, BLOCK_AIR))
        return;

    if (dropType == ITEM_TYPE_NONE)
        return;

    ItemEntity droppedItem = item_entity_create(
        (float)hit.x,
        (float)hit.y + 0.25f,
        (float)hit.z,
        dropType,
        1,
        object
    );

    list_add(drops, &droppedItem);
}
