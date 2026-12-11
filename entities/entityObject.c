#include "entityObject.h"

#include <stddef.h>

// Initialize all function pointers to NULL.
void entity_object_init(EntityObject* object) {
    for (int i = 0; i < ENTITY_TYPE_AMOUNT; i++) {
        object->entity_update[i] = NULL;
        object->entity_set_gravity[i] = NULL;
        object->entity_enable_gravity[i] = NULL;
        object->entity_draw[i] = NULL;
    }
}

// Register functions for a specific entity type.
void init_entity_type(
    EntityObject* entityObject,
    EntityType type,

    void (*entity_update)(void*, const World*, float),
    void (*entity_set_gravity)(void*, float),
    void (*entity_enable_gravity)(void*, bool),
    void (*entity_draw)(const void*)
) {
    if (type < 0 || type >= ENTITY_TYPE_AMOUNT)
        return;

    entityObject->entity_update[type] = entity_update;
    entityObject->entity_set_gravity[type] = entity_set_gravity;
    entityObject->entity_enable_gravity[type] = entity_enable_gravity;
    entityObject->entity_draw[type] = entity_draw;
}

// Update entity.
void entity_object_update(
    EntityObject* object,
    void* ptr,
    const World* world,
    float dt
) {
    Entity* entity = ptr;

    if (!entity || entity->type < 0 || entity->type >= ENTITY_TYPE_AMOUNT)
        return;

    if (object->entity_update[entity->type])
        object->entity_update[entity->type](ptr, world, dt);
}

// Set gravity.
void entity_object_set_gravity(
    EntityObject* object,
    void* ptr,
    float gravity
) {
    Entity* entity = ptr;

    if (!entity || entity->type < 0 || entity->type >= ENTITY_TYPE_AMOUNT)
        return;

    if (object->entity_set_gravity[entity->type])
        object->entity_set_gravity[entity->type](ptr, gravity);
}

// Enable or disable gravity.
void entity_object_enable_gravity(
    EntityObject* object,
    void* ptr,
    bool enabled
) {
    Entity* entity = ptr;

    if (!entity || entity->type < 0 || entity->type >= ENTITY_TYPE_AMOUNT)
        return;

    if (object->entity_enable_gravity[entity->type])
        object->entity_enable_gravity[entity->type](ptr, enabled);
}

// Draw entity.
void entity_object_draw(
    EntityObject* object,
    const void* ptr
) {
    const Entity* entity = ptr;

    if (!entity || entity->type < 0 || entity->type >= ENTITY_TYPE_AMOUNT)
        return;

    if (object->entity_draw[entity->type])
        object->entity_draw[entity->type](ptr);
}
