#include "item.h"
#include "itemObject.h"
#include "itemEntity.h"

/**
 * Creates an item with the requested type, replacing out-of-range values with the empty-hand type.
 * @param type Item type to create, validate, or look up.
 * @return The initialized item value.
 */
Item item_create(ItemType type)
{
    if (type < ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT)
        type = ITEM_TYPE_NONE;

    return (Item){ .type = type };
}

/**
 * Checks whether an item pointer is non-null and contains a registered item type.
 * @param item Item being inspected or used.
 * @return The result or value produced by the operation.
 */
bool item_is_valid(const Item *item)
{
    return item && item->type > ITEM_TYPE_NONE && item->type < ITEM_TYPE_AMOUNT;
}

/**
 * Default no-op use callback for items that do not implement a use action.
 * @param ptr Pointer to the item/entity data supplied by the callback system.
 * @return void.
 */
void item_use(void *ptr)
{
    (void)ptr;
}

/* Default attack: runs when the block's health is gone.
   Removes the block the player is looking at and drops it. */
/**
 * Breaks the targeted block and adds its corresponding item drop to the supplied drop list.
 * @param item Item being inspected or used.
 * @param player Player performing the interaction.
 * @param world World in which the interaction takes place.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param drops List that receives dropped item entities.
 * @return void.
 */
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
