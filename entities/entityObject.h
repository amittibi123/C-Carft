#ifndef ENTITY_OBJECT_H
#define ENTITY_OBJECT_H

#include "entity.h"
#include "../model/model.h"

/**
 * @brief Stores entity object data.
 */
typedef struct {
    void (*entity_update[ENTITY_TYPE_AMOUNT])(void *, const World *, float);
    void (*entity_set_gravity[ENTITY_TYPE_AMOUNT])(void *, float);
    void (*entity_enable_gravity[ENTITY_TYPE_AMOUNT])(void *, bool);
    void (*entity_draw[ENTITY_TYPE_AMOUNT])(const void *);

    /* Optional default model for each concrete EntityType. */
    const Model *models[ENTITY_TYPE_AMOUNT];
} EntityObject;

/**
 * @brief Entity object init.
 * @param object Parameter used by entity object init.
 * @return No value.
 */
void entity_object_init(EntityObject *object);

/**
 * @brief Init entity type.
 * @param entityObject Parameter used by init entity type.
 * @param type Parameter used by init entity type.
 * @param entity_update Parameter used by init entity type.
 * @param float Parameter used by init entity type.
 * @param entity_set_gravity Parameter used by init entity type.
 * @param float Parameter used by init entity type.
 * @param entity_enable_gravity Parameter used by init entity type.
 * @param bool Parameter used by init entity type.
 * @param entity_draw Parameter used by init entity type.
 * @return No value.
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
 * @brief Entity object update.
 * @param object Parameter used by entity object update.
 * @param ptr Parameter used by entity object update.
 * @param world Parameter used by entity object update.
 * @param dt Parameter used by entity object update.
 * @return No value.
 */
void entity_object_update(EntityObject *object, void *ptr, const World *world, float dt);
/**
 * @brief Entity object set gravity.
 * @param object Parameter used by entity object set gravity.
 * @param ptr Parameter used by entity object set gravity.
 * @param gravity Parameter used by entity object set gravity.
 * @return No value.
 */
void entity_object_set_gravity(EntityObject *object, void *ptr, float gravity);
/**
 * @brief Entity object enable gravity.
 * @param object Parameter used by entity object enable gravity.
 * @param ptr Parameter used by entity object enable gravity.
 * @param enabled Parameter used by entity object enable gravity.
 * @return No value.
 */
void entity_object_enable_gravity(EntityObject *object, void *ptr, bool enabled);
/**
 * @brief Entity object set model.
 * @param object Parameter used by entity object set model.
 * @param type Parameter used by entity object set model.
 * @param model Parameter used by entity object set model.
 * @return No value.
 */
void entity_object_set_model(EntityObject *object, EntityType type, const Model *model);
/**
 * @brief Entity object draw.
 * @param object Parameter used by entity object draw.
 * @param ptr Parameter used by entity object draw.
 * @return No value.
 */
void entity_object_draw(EntityObject *object, const void *ptr);

#endif
