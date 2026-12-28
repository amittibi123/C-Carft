#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>

/**
 * @brief Identifies the runtime category of an entity.
 */
typedef enum {
    ENTITY_TYPE_NONE = 0, /**< Invalid or unassigned entity type. */
    ENTITY_TYPE_PLAYER,   /**< Player-controlled entity. */
    ENTITY_TYPE_ITEM,     /**< Dropped item entity. */
    ENTITY_TYPE_AMOUNT    /**< Number of entity type slots; not a valid entity type. */
} EntityType;

/** Forward declaration of the world used by entity update functions. */
typedef struct World World;

/**
 * @brief Stores an entity's type, position, dimensions, physics state, and activity state.
 */
typedef struct {
    EntityType type; /**< Runtime category used for callback dispatch. */

    float x; /**< Center position on the world X axis. */
    float y; /**< Center position on the world Y axis. */
    float z; /**< Center position on the world Z axis. */

    float width;  /**< Bounding-box width along X. */
    float height; /**< Bounding-box height along Y. */
    float depth;  /**< Bounding-box depth along Z. */

    float xVelocity; /**< Velocity along the world X axis, in units per second. */
    float yVelocity; /**< Velocity along the world Y axis, in units per second. */
    float zVelocity; /**< Velocity along the world Z axis, in units per second. */

    float gravity;    /**< Downward acceleration magnitude used when gravity is enabled. */
    bool useGravity;  /**< Whether entity_update applies gravity to this entity. */

    bool isGrounded; /**< Whether the entity is currently considered supported by a block. */
    bool isActive;   /**< Whether update and draw operations should process this entity. */
} Entity;

/**
 * @brief Creates an entity with the supplied center position and bounding-box dimensions.
 * @param x Initial center position on the X axis.
 * @param y Initial center position on the Y axis.
 * @param z Initial center position on the Z axis.
 * @param width Bounding-box width along X.
 * @param height Bounding-box height along Y.
 * @param depth Bounding-box depth along Z.
 * @return A new Entity value with zero velocity and default physics settings.
 */
Entity entity_create(
    float x,
    float y,
    float z,
    float width,
    float height,
    float depth
);

/**
 * @brief Updates entity physics and movement, resolving collisions when a world is provided.
 * @param ptr Pointer to the Entity instance.
 * @param world World used for collision checks, or NULL for unrestricted movement.
 * @param dt Elapsed frame time in seconds.
 * @return void.
 */
void entity_update(void *ptr, const World *world, float dt);

/**
 * @brief Applies downward acceleration to an entity when gravity is enabled.
 * @param entity Entity whose vertical velocity may be changed.
 * @param dt Elapsed time in seconds.
 * @return void.
 */
void entity_apply_gravity(Entity *entity, float dt);

/**
 * @brief Sets an entity's gravity acceleration when the supplied value is non-negative.
 * @param ptr Pointer to the Entity instance.
 * @param gravity Downward acceleration magnitude.
 * @return void.
 */
void entity_set_gravity(void *ptr, float gravity);

/**
 * @brief Enables or disables gravity for an entity.
 * @param ptr Pointer to the Entity instance.
 * @param enabled True to enable gravity; false to disable it.
 * @return void.
 */
void entity_enable_gravity(void *ptr, bool enabled);

/**
 * @brief Draws an active entity as a box using the current OpenGL state.
 * @param ptr Pointer to the Entity instance.
 * @return void.
 */
void entity_draw(const void *ptr);

#endif
