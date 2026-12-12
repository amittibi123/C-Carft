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
