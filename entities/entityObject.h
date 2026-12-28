#ifndef ENTITY_OBJECT_H
#define ENTITY_OBJECT_H

#include "entity.h"
#include "../model/model.h"

/**
 * @brief Holds per-type entity callbacks and optional model references.
 */
typedef struct {
    void (*entity_update[ENTITY_TYPE_AMOUNT])(void *, const World *, float); /**< Update callback for each entity type. */
    void (*entity_set_gravity[ENTITY_TYPE_AMOUNT])(void *, float); /**< Gravity-value callback for each entity type. */
    void (*entity_enable_gravity[ENTITY_TYPE_AMOUNT])(void *, bool); /**< Gravity enablement callback for each entity type. */
    void (*entity_draw[ENTITY_TYPE_AMOUNT])(const void *); /**< Draw callback for each entity type. */

    const Model *models[ENTITY_TYPE_AMOUNT]; /**< Optional non-owned model pointer for each concrete entity type. */
} EntityObject;

/**
 * @brief Initializes all callback and model slots to NULL.
 * @param object EntityObject whose slots are initialized.
 * @return void.
 */
void entity_object_init(EntityObject *object);

/**
 * @brief Registers the callbacks used to operate on one concrete entity type.
 * @param entityObject Dispatch table to update.
 * @param type Concrete entity type to register; NONE and AMOUNT are invalid.
 * @param entity_update Callback for updating an entity of this type.
 * @param entity_set_gravity Callback for setting gravity on an entity of this type.
 * @param entity_enable_gravity Callback for enabling or disabling gravity.
 * @param entity_draw Callback for drawing an entity of this type.
 * @return void.
 */
void init_entity_type(
    EntityObject *entityObject,
    EntityType type,
    void (*entity_update)(void *, const World *, float),
    void (*entity_set_gravity)(void *, float),
    void (*entity_enable_gravity)(void *, bool),
    void (*entity_draw)(const void *)
);

/**
 * @brief Calls the update callback registered for the supplied entity's type.
 * @param object Dispatch table containing the callback.
 * @param ptr Entity instance to update.
 * @param world World passed to the update callback.
 * @param dt Elapsed frame time in seconds.
 * @return void.
 */
void entity_object_update(EntityObject *object, void *ptr, const World *world, float dt);

/**
 * @brief Calls the gravity setter registered for the supplied entity's type.
 * @param object Dispatch table containing the callback.
 * @param ptr Entity instance to modify.
 * @param gravity New gravity acceleration magnitude.
 * @return void.
 */
void entity_object_set_gravity(EntityObject *object, void *ptr, float gravity);

/**
 * @brief Calls the gravity enablement callback registered for the entity's type.
 * @param object Dispatch table containing the callback.
 * @param ptr Entity instance to modify.
 * @param enabled True to enable gravity; false to disable it.
 * @return void.
 */
void entity_object_enable_gravity(EntityObject *object, void *ptr, bool enabled);

/**
 * @brief Associates a non-owned model pointer with a concrete entity type.
 * @param object Dispatch table and model registry to update.
 * @param type Concrete entity type whose model slot is updated.
 * @param model Model to associate, or NULL to clear the slot.
 * @return void.
 */
void entity_object_set_model(EntityObject *object, EntityType type, const Model *model);

/**
 * @brief Draws an entity using its model when present, otherwise its registered draw callback.
 * @param object Dispatch table and model registry.
 * @param ptr Entity instance to draw.
 * @return void.
 */
void entity_object_draw(EntityObject *object, const void *ptr);

#endif
