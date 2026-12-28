#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>

typedef enum {
    ENTITY_TYPE_NONE = 0,
    ENTITY_TYPE_PLAYER,
    ENTITY_TYPE_ITEM,
    ENTITY_TYPE_AMOUNT
} EntityType;

typedef struct World World;

/**
 * @brief Stores entity data.
 */
typedef struct {
    /* type. */
    EntityType type;

    /* x. */
    float x;
    /* y. */
    float y;
    /* z. */
    float z;

    /* width. */
    float width;
    /* height. */
    float height;
    /* depth. */
    float depth;

    /* x velocity. */
    float xVelocity;
    /* y velocity. */
    float yVelocity;
    /* z velocity. */
    float zVelocity;

    /* gravity. */
    float gravity;
    /* use gravity. */
    bool useGravity;

    /* is grounded. */
    bool isGrounded;
    /* is active. */
    bool isActive;
} Entity;


/* Create */

/**
 * @brief Entity create.
 * @param x Parameter used by entity create.
 * @param y Parameter used by entity create.
 * @param z Parameter used by entity create.
 * @param width Parameter used by entity create.
 * @param height Parameter used by entity create.
 * @param depth Parameter used by entity create.
 * @return The Entity result of the operation.
 */
Entity entity_create(
    float x,
    float y,
    float z,
    float width,
    float height,
    float depth
);


/* Update */

/**
 * @brief Entity update.
 * @param ptr Parameter used by entity update.
 * @param world Parameter used by entity update.
 * @param dt Parameter used by entity update.
 * @return No value.
 */
void entity_update(void *ptr, const World *world, float dt);


/* Physics */

/**
 * @brief Entity apply gravity.
 * @param entity Parameter used by entity apply gravity.
 * @param dt Parameter used by entity apply gravity.
 * @return No value.
 */
void entity_apply_gravity(Entity *entity, float dt);
/**
 * @brief Entity set gravity.
 * @param ptr Parameter used by entity set gravity.
 * @param gravity Parameter used by entity set gravity.
 * @return No value.
 */
void entity_set_gravity(void *ptr, float gravity);
/**
 * @brief Entity enable gravity.
 * @param ptr Parameter used by entity enable gravity.
 * @param enabled Parameter used by entity enable gravity.
 * @return No value.
 */
void entity_enable_gravity(void *ptr, bool enabled);


/* Render */

/**
 * @brief Entity draw.
 * @param ptr Parameter used by entity draw.
 * @return No value.
 */
void entity_draw(const void *ptr);

#endif
