#include "entity.h"
#include "world.h"

#include <SDL2/SDL_opengl.h>

#include <math.h>
#include <stdbool.h>

#define DEFAULT_GRAVITY 28.17f

#define COLLISION_EPSILON 0.0001f
#define MAX_MOVE_STEP 0.2f
#define GROUND_CHECK_DISTANCE 0.02f
/* -------------------- Create -------------------- */


/**
 * @brief Creates an entity with the supplied position and dimensions, zero velocity, default gravity, gravity disabled, and active state.
 * @param x: Initial center position on the X axis.
 * @param y: Initial center position on the Y axis.
 * @param z: Initial center position on the Z axis.
 * @param width: Entity width along X.
 * @param height: Entity height along Y.
 * @param depth: Entity depth along Z.
 * @return The initialized Entity value.
 */
Entity entity_create(
    float x,
    float y,
    float z,
    float width,
    float height,
    float depth
) {
    Entity entity = {
        .type = ENTITY_TYPE_NONE,
        .x = x,
        .y = y,
        .z = z,

        .width = width,
        .height = height,
        .depth = depth,

        .xVelocity = 0.0f,
        .yVelocity = 0.0f,
        .zVelocity = 0.0f,

        .gravity = DEFAULT_GRAVITY,
        .useGravity = false,

        .isGrounded = false,
        .isActive = true
    };

    return entity;
}


/* -------------------- Gravity -------------------- */


/**
 * @brief Applies gravity to an active entity when gravity is enabled. A grounded entity moving downward has its vertical velocity cleared instead.
 * @param entity: Entity whose vertical velocity may be updated.
 * @param dt: Elapsed time in seconds.
 * @return void.
 */
void entity_apply_gravity(Entity *entity, float dt)
{
    if (!entity || !entity->isActive || !entity->useGravity)
        return;

    /*
     * Do not apply downward acceleration while grounded.
     */

    if (entity->isGrounded && entity->yVelocity <= 0.0f) {
        entity->yVelocity = 0.0f;
        return;
    }

    entity->isGrounded = false;

    entity->yVelocity -= entity->gravity * dt;
}



/**
 * @brief Sets the entity's gravity acceleration when the pointer is valid and the value is non-negative.
 * @param ptr: Pointer to the Entity to modify.
 * @param gravity: Non-negative downward acceleration magnitude.
 * @return void.
 */
void entity_set_gravity(void *ptr, float gravity)
{
    Entity *entity = ptr;
    if (!entity || gravity < 0.0f)
        return;

    entity->gravity = gravity;
}



/**
 * @brief Enables or disables gravity for the specified entity.
 * @param ptr: Pointer to the Entity to modify.
 * @param enabled: True to enable gravity; false to disable it.
 * @return void.
 */
void entity_enable_gravity(void *ptr, bool enabled)
{
    Entity *entity = ptr;
    if (!entity)
        return;

    entity->useGravity = enabled;
}


/* -------------------- Collision Detection -------------------- */

/*
 * Checks whether an entity at a given position
 * intersects any solid block.
 *
 * Entity position represents its center.
 *
 * Block positions represent their centers.
 *
 * Each block occupies a 1x1x1 area.
 *
 * The caller MUST hold the world's read lock.
 */


/**
 * @brief Tests whether the entity's axis-aligned bounding box intersects any non-air block at the supplied center position. The caller must hold the world's chunk-list read lock.
 * @param entity: Entity providing the bounding-box dimensions.
 * @param world: World to query.
 * @param x: Candidate center X coordinate.
 * @param y: Candidate center Y coordinate.
 * @param z: Candidate center Z coordinate.
 * @return True if a solid block overlaps the entity; otherwise false.
 */
static bool entity_collides_at_locked(
    const Entity *entity,
    const World *world,
    float x,
    float y,
    float z
) {
    if (!entity || !world)
        return false;

    float halfWidth = entity->width * 0.5f;
    float halfHeight = entity->height * 0.5f;
    float halfDepth = entity->depth * 0.5f;

    /*
     * Entity bounding box.
     */

    float minX = x - halfWidth;
    float maxX = x + halfWidth;

    float minY = y - halfHeight;
    float maxY = y + halfHeight;

    float minZ = z - halfDepth;
    float maxZ = z + halfDepth;

    /*
     * Convert world-space boundaries into block coordinates.
     *
     * Blocks are centered at integer coordinates.
     */

    int startX = (int)floorf(
        minX + 0.5f + COLLISION_EPSILON
    );

    int endX = (int)floorf(
        maxX + 0.5f - COLLISION_EPSILON
    );

    int startY = (int)floorf(
        minY + 0.5f + COLLISION_EPSILON
    );

    int endY = (int)floorf(
        maxY + 0.5f - COLLISION_EPSILON
    );

    int startZ = (int)floorf(
        minZ + 0.5f + COLLISION_EPSILON
    );

    int endZ = (int)floorf(
        maxZ + 0.5f - COLLISION_EPSILON
    );

    /*
     * Check every block overlapping the entity.
     */

    for (int bx = startX; bx <= endX; bx++) {
        for (int by = startY; by <= endY; by++) {
            for (int bz = startZ; bz <= endZ; bz++) {

                Block *block = world_get_block_at_locked(
                    (World *)world,
                    bx,
                    by,
                    bz
                );

                if (block && block->type != BLOCK_AIR)
                    return true;

            }
        }
    }

    return false;
}


/* -------------------- Axis Movement -------------------- */

enum {
    AXIS_X,
    AXIS_Y,
    AXIS_Z
};


/*
 * Moves the entity along a single axis.
 *
 * Movement is divided into small steps to prevent
 * entities from passing through blocks at high speeds.
 *
 * Binary search is used to get close to the collision surface.
 */


/**
 * @brief Moves an entity along one axis in bounded increments, stopping at the closest safe position when a collision is found. The caller must hold the world's chunk-list read lock.
 * @param entity: Entity to move.
 * @param world: World used for collision checks.
 * @param delta: Signed movement distance along the selected axis.
 * @param axis: One of AXIS_X, AXIS_Y, or AXIS_Z.
 * @return void.
 */
static void entity_move_axis_locked(
    Entity *entity,
    const World *world,
    float delta,
    int axis
) {
    if (fabsf(delta) < COLLISION_EPSILON)
        return;

    float distance = fabsf(delta);

    int steps = (int)ceilf(distance / MAX_MOVE_STEP);

    if (steps < 1)
        steps = 1;

    float step = delta / (float)steps;

    for (int i = 0; i < steps; i++) {

        float current;

        switch (axis) {
            case AXIS_X:
                current = entity->x;
                break;

            case AXIS_Y:
                current = entity->y;
                break;

            case AXIS_Z:
                current = entity->z;
                break;

            default:
                return;
        }

        float next = current + step;

        float testX = entity->x;
        float testY = entity->y;
        float testZ = entity->z;

        switch (axis) {
            case AXIS_X:
                testX = next;
                break;

            case AXIS_Y:
                testY = next;
                break;

            case AXIS_Z:
                testZ = next;
                break;
        }

        /*
         * No collision: accept the movement.
         */

        if (!entity_collides_at_locked(
            entity,
            world,
            testX,
            testY,
            testZ
        )) {

            switch (axis) {
                case AXIS_X:
                    entity->x = next;
                    break;

                case AXIS_Y:
                    entity->y = next;
                    break;

                case AXIS_Z:
                    entity->z = next;
                    break;
            }

            continue;
        }

        /*
         * Collision detected.
         *
         * Find the closest position that does not collide.
         */

        float low = 0.0f;
        float high = 1.0f;

        for (int j = 0; j < 12; j++) {

            float middle = (low + high) * 0.5f;

            float candidate = current + step * middle;

            testX = entity->x;
            testY = entity->y;
            testZ = entity->z;

            switch (axis) {
                case AXIS_X:
                    testX = candidate;
                    break;

                case AXIS_Y:
                    testY = candidate;
                    break;

                case AXIS_Z:
                    testZ = candidate;
                    break;
            }

            if (entity_collides_at_locked(
                entity,
                world,
                testX,
                testY,
                testZ
            )) {
                high = middle;
            } else {
                low = middle;
            }
        }

        /*
         * Place the entity at the last safe position.
         */

        float safePosition = current + step * low;

        switch (axis) {
            case AXIS_X:
                entity->x = safePosition;
                entity->xVelocity = 0.0f;
                break;

            case AXIS_Y:
                entity->y = safePosition;
                entity->yVelocity = 0.0f;

                if (delta < 0.0f) {
                    entity->isGrounded = true;
                }

                break;

            case AXIS_Z:
                entity->z = safePosition;
                entity->zVelocity = 0.0f;
                break;
        }

        return;
    }
}


/* -------------------- Update -------------------- */



/**
 * @brief Checks for a solid block immediately below the entity. The caller must hold the world's chunk-list read lock.
 * @param entity: Entity whose support is checked.
 * @param world: World to query.
 * @return True if a block is found within the ground-check distance; otherwise false.
 */
static bool entity_has_ground_locked(
    const Entity *entity,
    const World *world
) {
    return entity_collides_at_locked(
        entity,
        world,
        entity->x,
        entity->y - GROUND_CHECK_DISTANCE,
        entity->z
    );
}


/**
 * @brief Advances an active entity by applying gravity and movement. When a world is supplied, movement is resolved against blocks while holding the chunk-list read lock.
 * @param ptr: Pointer to the Entity to update.
 * @param world: World used for collision handling, or NULL for unrestricted movement.
 * @param dt: Elapsed frame time in seconds; non-positive values are ignored.
 * @return void.
 */
void entity_update(void *ptr, const World *world, float dt)
{
    Entity *entity = ptr;
    if (!entity || !entity->isActive || dt <= 0.0f)
        return;

    if (!world) {
        entity_apply_gravity(entity, dt);

        entity->x += entity->xVelocity * dt;
        entity->y += entity->yVelocity * dt;
        entity->z += entity->zVelocity * dt;

        return;
    }

    list_read_lock(&world->chunks);

    // Move horizontally first.
    float moveX = entity->xVelocity * dt;
    float moveZ = entity->zVelocity * dt;

    entity_move_axis_locked(
        entity,
        world,
        moveX,
        AXIS_X
    );

    entity_move_axis_locked(
        entity,
        world,
        moveZ,
        AXIS_Z
    );

    // Check if the entity is still standing on a block.
    if (entity->isGrounded && entity->yVelocity <= 0.0f) {
        if (!entity_has_ground_locked(entity, world)) {
            entity->isGrounded = false;
        }
    }

    // Jumping means the entity is no longer grounded.
    if (entity->yVelocity > 0.0f) {
        entity->isGrounded = false;
    }

    // Apply gravity after checking the ground.
    entity_apply_gravity(entity, dt);

    // Move vertically.
    float moveY = entity->yVelocity * dt;

    entity_move_axis_locked(
        entity,
        world,
        moveY,
        AXIS_Y
    );

    list_read_unlock(&world->chunks);
}


/* -------------------- Render -------------------- */


/**
 * @brief Draws the active entity as an axis-aligned box using the current OpenGL model-view state.
 * @param ptr: Pointer to the Entity to draw.
 * @return void.
 */
void entity_draw(const void *ptr)
{
    const Entity *entity = ptr;
    if (!entity || !entity->isActive)
        return;

    glPushMatrix();

    glTranslatef(entity->x, entity->y, entity->z);

    float halfWidth = entity->width / 2.0f;
    float halfHeight = entity->height / 2.0f;
    float halfDepth = entity->depth / 2.0f;

    glBegin(GL_QUADS);

    /* Front */
    glVertex3f(-halfWidth, -halfHeight, halfDepth);
    glVertex3f(halfWidth, -halfHeight, halfDepth);
    glVertex3f(halfWidth, halfHeight, halfDepth);
    glVertex3f(-halfWidth, halfHeight, halfDepth);

    /* Back */
    glVertex3f(halfWidth, -halfHeight, -halfDepth);
    glVertex3f(-halfWidth, -halfHeight, -halfDepth);
    glVertex3f(-halfWidth, halfHeight, -halfDepth);
    glVertex3f(halfWidth, halfHeight, -halfDepth);

    /* Top */
    glVertex3f(-halfWidth, halfHeight, halfDepth);
    glVertex3f(halfWidth, halfHeight, halfDepth);
    glVertex3f(halfWidth, halfHeight, -halfDepth);
    glVertex3f(-halfWidth, halfHeight, -halfDepth);

    /* Bottom */
    glVertex3f(-halfWidth, -halfHeight, -halfDepth);
    glVertex3f(halfWidth, -halfHeight, -halfDepth);
    glVertex3f(halfWidth, -halfHeight, halfDepth);
    glVertex3f(-halfWidth, -halfHeight, halfDepth);

    /* Right */
    glVertex3f(halfWidth, -halfHeight, halfDepth);
    glVertex3f(halfWidth, -halfHeight, -halfDepth);
    glVertex3f(halfWidth, halfHeight, -halfDepth);
    glVertex3f(halfWidth, halfHeight, halfDepth);

    /* Left */
    glVertex3f(-halfWidth, -halfHeight, -halfDepth);
    glVertex3f(-halfWidth, -halfHeight, halfDepth);
    glVertex3f(-halfWidth, halfHeight, halfDepth);
    glVertex3f(-halfWidth, halfHeight, -halfDepth);

    glEnd();

    glPopMatrix();
}
