#include "player.h"
#include "world.h"

#include <SDL2/SDL.h>

#include <math.h>
#include <limits.h>
#include <stdbool.h>


/* -------------------- Configuration -------------------- */

#define PLAYER_WIDTH  0.8f
#define PLAYER_HEIGHT 1.8f
#define PLAYER_DEPTH  0.8f

#define PLAYER_SPEED  6.0f
#define PLAYER_JUMP   8.4f

#define CAMERA_EYE_HEIGHT 0.6f

// -------------------- init -------------------


/**
 * @brief Registers the player update, gravity, and draw callbacks in the supplied entity dispatch table.
 * @param entityObject: Dispatch table in which the player type is registered.
 * @return void.
 */
void init_player(EntityObject *entityObject)
{
    init_entity_type(
        entityObject,
        ENTITY_TYPE_PLAYER,
        player_update,
        entity_set_gravity,
        entity_enable_gravity,
        player_draw
    );
}


/* -------------------- Create -------------------- */


/**
 * @brief Creates a player at the supplied position, attaches the camera, initializes movement settings, and enables gravity.
 * @param x: Initial player center X coordinate.
 * @param y: Initial player center Y coordinate.
 * @param z: Initial player center Z coordinate.
 * @param cam: Camera followed by this player; may be NULL until later use.
 * @return The initialized Player value.
 */
Player player_create(
    float x,
    float y,
    float z,
    Camera *cam
) {
    Player player = {
        .entity = entity_create(
            x,
            y,
            z,
            PLAYER_WIDTH,
            PLAYER_HEIGHT,
            PLAYER_DEPTH
        ),

        .camera = cam,

        .movementSpeed = PLAYER_SPEED,
        .jumpForce = PLAYER_JUMP,

        .isMoving = false,
        .controlsEnabled = true
    };

    player.entity.type = ENTITY_TYPE_PLAYER;

    entity_enable_gravity(&player.entity, true);

    return player;
}


/* -------------------- Movement -------------------- */

/*
 * forward:
 *  1 = Forward
 * -1 = Backward
 *
 * right:
 *  1 = Right
 * -1 = Left
 */


/**
 * @brief Sets horizontal player velocity from forward and right movement input, relative to camera yaw. Diagonal input is normalized.
 * @param player: Player whose horizontal velocity is updated.
 * @param forward: Forward/backward input, normally between -1 and 1.
 * @param right: Right/left input, normally between -1 and 1.
 * @return void.
 */
void player_move(
    Player *player,
    float forward,
    float right
) {
    if (!player || !player->camera)
        return;

    Entity *entity = &player->entity;

    float yaw = player->camera->yaw * DEG2RAD;

    /*
     * Calculate movement directions from camera yaw.
     */

    float forwardX = -sinf(yaw);
    float forwardZ = -cosf(yaw);

    float rightX = cosf(yaw);
    float rightZ = -sinf(yaw);

    /*
     * Combine movement directions.
     */

    float moveX =
        forwardX * forward +
        rightX * right;

    float moveZ =
        forwardZ * forward +
        rightZ * right;

    /*
     * Normalize to prevent faster diagonal movement.
     */

    float length = sqrtf(
        moveX * moveX +
        moveZ * moveZ
    );

    if (length > 0.0f) {
        moveX /= length;
        moveZ /= length;
    }

    /*
     * Set horizontal velocity.
     */

    entity->xVelocity = moveX * player->movementSpeed;
    entity->zVelocity = moveZ * player->movementSpeed;

    player->isMoving = length > 0.0f;
}


/* -------------------- Jump -------------------- */


/**
 * @brief Starts a jump when the player is grounded by setting the vertical velocity to the configured jump force.
 * @param player: Player that may jump.
 * @return void.
 */
void player_jump(Player *player)
{
    if (!player)
        return;

    Entity *entity = &player->entity;

    if (!entity->isGrounded)
        return;

    entity->yVelocity = player->jumpForce;
    entity->isGrounded = false;
}


/* -------------------- Camera -------------------- */


/**
 * @brief Copies the player's position to its camera, applying the configured eye-height offset on Y.
 * @param player: Player whose camera is synchronized.
 * @return void.
 */
void player_update_camera(Player *player)
{
    if (!player || !player->camera)
        return;

    Entity *entity = &player->entity;
    Camera *camera = player->camera;

    /*
     * Camera follows the player's position.
     *
     * Entity position represents its center.
     */

    camera->x = entity->x;
    camera->y = entity->y + CAMERA_EYE_HEIGHT;
    camera->z = entity->z;
}



/**
 * @brief Casts a ray from the camera along its viewing direction and records the first non-air block within the maximum distance.
 * @param player: Player whose camera supplies the ray origin and direction and whose hit record is updated.
 * @param world: World to query.
 * @param max_distance: Maximum ray travel distance in world units.
 * @return True if a solid block was hit; otherwise false.
 */
bool player_raycast(
    Player *player,
    const World *world,
    float max_distance
)
{
    if (!player || !player->camera || !world)
        return false;

    RaycastHit *hit = &player->raycast;
    hit->hit = false;

    float yaw = -1*player->camera->yaw * DEG2RAD;
    float pitch = player->camera->pitch * DEG2RAD;

    float dx = cosf(pitch) * sinf(yaw);
    float dy = sinf(pitch);
    float dz = -cosf(pitch) * cosf(yaw);

    /* Use the actual camera position so the ray follows the screen crosshair. */
    float ox = player->camera->x;
    float oy = player->camera->y;
    float oz = player->camera->z;

    /* Blocks are centered on integer world coordinates and occupy +/- 0.5. */
    int x = (int)floorf(ox + 0.5f);
    int y = (int)floorf(oy + 0.5f);
    int z = (int)floorf(oz + 0.5f);

    int stepX = (dx > 0) - (dx < 0);
    int stepY = (dy > 0) - (dy < 0);
    int stepZ = (dz > 0) - (dz < 0);

    float deltaX = (dx != 0) ? fabsf(1.0f / dx) : INFINITY;
    float deltaY = (dy != 0) ? fabsf(1.0f / dy) : INFINITY;
    float deltaZ = (dz != 0) ? fabsf(1.0f / dz) : INFINITY;

    float boundaryX = stepX > 0 ? (float)x + 0.5f : (float)x - 0.5f;
    float boundaryY = stepY > 0 ? (float)y + 0.5f : (float)y - 0.5f;
    float boundaryZ = stepZ > 0 ? (float)z + 0.5f : (float)z - 0.5f;

    float maxX = stepX == 0 ? INFINITY : (boundaryX - ox) / dx;
    float maxY = stepY == 0 ? INFINITY : (boundaryY - oy) / dy;
    float maxZ = stepZ == 0 ? INFINITY : (boundaryZ - oz) / dz;

    int previousX = x;
    int previousY = y;
    int previousZ = z;

    float distance = 0.0f;

    list_read_lock(&world->chunks);

    while (distance <= max_distance) {

        Block *block = world_get_block_at_locked(
            (World *)world,
            x, y, z
        );

        if (block && block->type != BLOCK_AIR) {

            hit->hit = true;

            hit->x = x;
            hit->y = y;
            hit->z = z;

            hit->previous_x = previousX;
            hit->previous_y = previousY;
            hit->previous_z = previousZ;
            hit->blockType = block->type;

            list_read_unlock(&world->chunks);

            return true;
        }

        previousX = x;
        previousY = y;
        previousZ = z;

        if (maxX < maxY && maxX < maxZ) {
            distance = maxX;
            maxX += deltaX;
            x += stepX;
        }
        else if (maxY < maxZ) {
            distance = maxY;
            maxY += deltaY;
            y += stepY;
        }
        else {
            distance = maxZ;
            maxZ += deltaZ;
            z += stepZ;
        }
    }

    list_read_unlock(&world->chunks);

    return false;
}

/* -------------------- Update -------------------- */

//overwrite

/**
 * @brief Processes player input, updates horizontal movement and jumping, advances entity physics, and synchronizes the camera.
 * @param ptr: Pointer to the Player instance.
 * @param world: World used for entity collision handling.
 * @param dt: Elapsed frame time in seconds; non-positive values are ignored.
 * @return void.
 */
void player_update(
    void *ptr,
    const World *world,
    float dt
) {
    Player *player = ptr;
    if (!ptr || !player->camera || dt <= 0.0f)
        return;

    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    /* Inventory mode disables player input, but gravity and collision still run. */
    float forward = 0.0f;
    float right = 0.0f;

    if (player->controlsEnabled && keys[SDL_SCANCODE_W])
        forward += 1.0f;

    if (player->controlsEnabled && keys[SDL_SCANCODE_S])
        forward -= 1.0f;

    if (player->controlsEnabled && keys[SDL_SCANCODE_D])
        right += 1.0f;

    if (player->controlsEnabled && keys[SDL_SCANCODE_A])
        right -= 1.0f;

    /*
     * Update horizontal movement.
     */

    player_move(player, forward, right);

    /*
     * Jump only once per key press.
     * Holding Space will not cause automatic repeated jumping.
     */

    bool jumpPressed = player->controlsEnabled && keys[SDL_SCANCODE_SPACE];

    if (jumpPressed) {
        player_jump(player);
    }

    /*
     * Update physics and collisions.
     */

    entity_update(
        &player->entity,
        world,
        dt
    );

    /*
     * Update camera after movement.
     */

    player_update_camera(player);
}



/**
 * @brief Enables or disables player input. Disabling controls also clears horizontal velocity and the moving flag.
 * @param player: Player whose controls are changed.
 * @param enabled: True to accept player input; false to disable it.
 * @return void.
 */
void player_set_controls_enabled(Player *player, bool enabled)
{
    if (!player)
        return;

    player->controlsEnabled = enabled;
    if (!enabled) {
        player->entity.xVelocity = 0.0f;
        player->entity.zVelocity = 0.0f;
        player->isMoving = false;
    }
}


/* -------------------- Render -------------------- */
//Inherited

/**
 * @brief Draws the player's underlying entity representation.
 * @param ptr: Pointer to the Player to draw.
 * @return void.
 */
void player_draw(const void *ptr)
{
    if (!ptr)
        return;

    const Player *player = ptr;

    entity_draw(&player->entity);
}
