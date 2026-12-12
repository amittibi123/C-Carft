#include "entityObject.h"

#include <SDL2/SDL_opengl.h>

void entity_object_init(EntityObject *object)
{
    if (!object)
        return;

    for (int i = 0; i < ENTITY_TYPE_AMOUNT; i++) {
        object->entity_update[i] = NULL;
        object->entity_set_gravity[i] = NULL;
        object->entity_enable_gravity[i] = NULL;
        object->entity_draw[i] = NULL;
        object->models[i] = NULL;
    }
}

void init_entity_type(
    EntityObject *entityObject,
    EntityType type,
    void (*entity_update)(void *, const World *, float),
    void (*entity_set_gravity)(void *, float),
    void (*entity_enable_gravity)(void *, bool),
    void (*entity_draw)(const void *)
)
{
    if (!entityObject || type <= ENTITY_TYPE_NONE || type >= ENTITY_TYPE_AMOUNT)
        return;

    entityObject->entity_update[type] = entity_update;
    entityObject->entity_set_gravity[type] = entity_set_gravity;
    entityObject->entity_enable_gravity[type] = entity_enable_gravity;
    entityObject->entity_draw[type] = entity_draw;
}

static Entity *get_entity(void *ptr)
{
    Entity *entity = ptr;
    if (!entity || entity->type <= ENTITY_TYPE_NONE || entity->type >= ENTITY_TYPE_AMOUNT)
        return NULL;
    return entity;
}

static const Entity *get_const_entity(const void *ptr)
{
    const Entity *entity = ptr;
    if (!entity || entity->type <= ENTITY_TYPE_NONE || entity->type >= ENTITY_TYPE_AMOUNT)
        return NULL;
    return entity;
}

void entity_object_update(EntityObject *object, void *ptr, const World *world, float dt)
{
    Entity *entity = get_entity(ptr);
    if (!object || !entity || !object->entity_update[entity->type])
        return;
    object->entity_update[entity->type](ptr, world, dt);
}

void entity_object_set_gravity(EntityObject *object, void *ptr, float gravity)
{
    Entity *entity = get_entity(ptr);
    if (!object || !entity || !object->entity_set_gravity[entity->type])
        return;
    object->entity_set_gravity[entity->type](ptr, gravity);
}

void entity_object_enable_gravity(EntityObject *object, void *ptr, bool enabled)
{
    Entity *entity = get_entity(ptr);
    if (!object || !entity || !object->entity_enable_gravity[entity->type])
        return;
    object->entity_enable_gravity[entity->type](ptr, enabled);
}

void entity_object_set_model(EntityObject *object, EntityType type, const Model *model)
{
    if (!object || type <= ENTITY_TYPE_NONE || type >= ENTITY_TYPE_AMOUNT)
        return;

    object->models[type] = model;
}

void entity_object_draw(EntityObject *object, const void *ptr)
{
    const Entity *entity = get_const_entity(ptr);
    if (!object || !entity)
        return;

    if (object->models[entity->type]) {
        glPushMatrix();
        glTranslatef(entity->x, entity->y, entity->z);
        model_draw(object->models[entity->type]);
        glPopMatrix();
        return;
    }

    if (object->entity_draw[entity->type])
        object->entity_draw[entity->type](ptr);
}
