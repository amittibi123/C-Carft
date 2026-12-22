#include "item.h"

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

void item_use(void *ptr) {}

void item_attack(void *ptr, struct Player *player, struct World *world)
{

}
