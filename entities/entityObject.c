#include "entityObject.h"

#include <SDL2/SDL_opengl.h>


/**
 * @brief Initializes every dispatch callback and model slot in an EntityObject to NULL.
 * @param object: EntityObject whose arrays are initialized.
 * @return void.
 */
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


/**
 * @brief Registers update, gravity, and draw callbacks for one concrete entity type.
 * @param entityObject: Dispatch table to update.
 * @param type: Concrete entity type to register; NONE and AMOUNT are rejected.
 * @param entity_update: Callback used to update an instance of this type.
 * @param entity_set_gravity: Callback used to set gravity on an instance.
 * @param entity_enable_gravity: Callback used to toggle gravity on an instance.
 * @param entity_draw: Callback used to draw an instance.
 * @return void.
 */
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


/**
 * @brief Validates an untyped pointer as an Entity with a registered concrete type.
 * @param ptr: Candidate Entity pointer.
 * @return A mutable Entity pointer, or NULL if the pointer or type is invalid.
 */
static Entity *get_entity(void *ptr)
{
    Entity *entity = ptr;
    if (!entity || entity->type <= ENTITY_TYPE_NONE || entity->type >= ENTITY_TYPE_AMOUNT)
        return NULL;
    return entity;
}


/**
 * @brief Validates an untyped pointer as a const Entity with a registered concrete type.
 * @param ptr: Candidate Entity pointer.
 * @return A const Entity pointer, or NULL if the pointer or type is invalid.
 */
static const Entity *get_const_entity(const void *ptr)
{
    const Entity *entity = ptr;
    if (!entity || entity->type <= ENTITY_TYPE_NONE || entity->type >= ENTITY_TYPE_AMOUNT)
        return NULL;
    return entity;
}


/**
 * @brief Dispatches an entity update to the callback registered for the entity's type.
 * @param object: Entity callback table.
 * @param ptr: Entity instance to update.
 * @param world: World used by the update callback.
 * @param dt: Elapsed frame time in seconds.
 * @return void.
 */
void entity_object_update(EntityObject *object, void *ptr, const World *world, float dt)
{
    Entity *entity = get_entity(ptr);
    if (!object || !entity || !object->entity_update[entity->type])
        return;
    object->entity_update[entity->type](ptr, world, dt);
}


/**
 * @brief Dispatches a gravity-value update to the callback registered for the entity's type.
 * @param object: Entity callback table.
 * @param ptr: Entity instance to modify.
 * @param gravity: New gravity acceleration magnitude.
 * @return void.
 */
void entity_object_set_gravity(EntityObject *object, void *ptr, float gravity)
{
    Entity *entity = get_entity(ptr);
    if (!object || !entity || !object->entity_set_gravity[entity->type])
        return;
    object->entity_set_gravity[entity->type](ptr, gravity);
}


/**
 * @brief Dispatches gravity enablement to the callback registered for the entity's type.
 * @param object: Entity callback table.
 * @param ptr: Entity instance to modify.
 * @param enabled: True to enable gravity; false to disable it.
 * @return void.
 */
void entity_object_enable_gravity(EntityObject *object, void *ptr, bool enabled)
{
    Entity *entity = get_entity(ptr);
    if (!object || !entity || !object->entity_enable_gravity[entity->type])
        return;
    object->entity_enable_gravity[entity->type](ptr, enabled);
}


/**
 * @brief Associates a model pointer with a concrete entity type. The model is not copied or owned by this object.
 * @param object: Entity callback table and model registry.
 * @param type: Concrete entity type whose model is set.
 * @param model: Model to associate, or NULL to clear the slot.
 * @return void.
 */
void entity_object_set_model(EntityObject *object, EntityType type, const Model *model)
{
    if (!object || type <= ENTITY_TYPE_NONE || type >= ENTITY_TYPE_AMOUNT)
        return;

    object->models[type] = model;
}


/**
 * @brief Draws an entity using its registered model when available, otherwise using its registered draw callback.
 * @param object: Entity callback table and model registry.
 * @param ptr: Entity instance to draw.
 * @return void.
 */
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
