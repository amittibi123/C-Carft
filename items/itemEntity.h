#ifndef ITEM_ENTITY_H
#define ITEM_ENTITY_H

#include "item.h"
#include "../entities/entity.h"
#include "../entities/entityObject.h"
#include "../model/model.h"
#include "block.h"

#include <stdbool.h>

struct ItemObject;

typedef struct {
    Entity entity; /* Base Entity must be first. */
    ItemType itemType;
    unsigned int amount;
    float rotationY;
    const Model *model;
} ItemEntity;

ItemEntity item_entity_create(
    float x,
    float y,
    float z,
    ItemType itemType,
    unsigned int amount,
    const struct ItemObject *itemObject
);

void init_item_entity(EntityObject *entityObject);
void item_entity_update(void *ptr, const World *world, float dt);
void item_entity_draw(const void *ptr);

#endif
