#ifndef ITEM_ENTITY_H
#define ITEM_ENTITY_H

#include "item.h"
#include "../entities/entity.h"
#include "../entities/entityObject.h"
#include "../model/model.h"
#include "block.h"

#include <stdbool.h>

struct ItemObject;

/** A world entity representing an item stack dropped into the world. */
typedef struct {
    Entity entity; /**< Base entity state; must remain the first field. */
    ItemType itemType; /**< Type of item represented by this entity. */
    unsigned int amount; /**< Number of items in the stack. */
    float rotationY; /**< Current visual rotation around the vertical axis, in degrees. */
    const Model *model; /**< Model associated with the item type. */
} ItemEntity;

/**
 * Creates a dropped-item entity with its model, initial velocity, and physics settings.
 * @param x World-space X coordinate.
 * @param y World-space Y coordinate.
 * @param z World-space Z coordinate.
 * @param itemType Type of item represented by the entity.
 * @param amount Number of items in the stack.
 * @param itemObject Registry used to look up item models.
 * @return The value produced by the operation.
 */
ItemEntity item_entity_create(
    float x,
    float y,
    float z,
    ItemType itemType,
    unsigned int amount,
    const struct ItemObject *itemObject
);

/**
 * Registers the update, gravity, and draw callbacks for item entities.
 * @param entityObject Entity callback registry to initialize.
 * @return void.
 */
void init_item_entity(EntityObject *entityObject);
/**
 * Updates a dropped item's physics, bounce behavior, and visual rotation.
 * @param ptr Pointer to the item/entity data supplied by the callback system.
 * @param world World in which the interaction takes place.
 * @param dt Elapsed frame time in seconds.
 * @return void.
 */
void item_entity_update(void *ptr, const World *world, float dt);
/**
 * Renders an active dropped item at its world position.
 * @param ptr Pointer to the item/entity data supplied by the callback system.
 * @return void.
 */
void item_entity_draw(const void *ptr);

#endif
