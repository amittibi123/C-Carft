#ifndef ENTITY_OBJECT_H
#define ENTITY_OBJECT_H

#include "entity.h"
#include "../model/model.h"

typedef struct {
    void (*entity_update[ENTITY_TYPE_AMOUNT])(void *, const World *, float);
    void (*entity_set_gravity[ENTITY_TYPE_AMOUNT])(void *, float);
    void (*entity_enable_gravity[ENTITY_TYPE_AMOUNT])(void *, bool);
    void (*entity_draw[ENTITY_TYPE_AMOUNT])(const void *);

    /* Optional default model for each concrete EntityType. */
    const Model *models[ENTITY_TYPE_AMOUNT];
} EntityObject;

void entity_object_init(EntityObject *object);

void init_entity_type(
    EntityObject *entityObject,
    EntityType type,
    void (*entity_update)(void *, const World *, float),
    void (*entity_set_gravity)(void *, float),
    void (*entity_enable_gravity)(void *, bool),
    void (*entity_draw)(const void *)
);

void entity_object_update(EntityObject *object, void *ptr, const World *world, float dt);
void entity_object_set_gravity(EntityObject *object, void *ptr, float gravity);
void entity_object_enable_gravity(EntityObject *object, void *ptr, bool enabled);
void entity_object_set_model(EntityObject *object, EntityType type, const Model *model);
void entity_object_draw(EntityObject *object, const void *ptr);

#endif
