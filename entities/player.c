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
#define PLAYER_JUMP   5.0f

#define CAMERA_EYE_HEIGHT 0.6f

// -------------------- init -------------------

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
        .jumpWasPressed = false
    };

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


Block *player_raycast(
    Player *player,
    const World *world,
    float max_distance
)
{
    if (!player || !player->camera || !world)
        return NULL;

    RaycastHit *hit = &player->raycast;
    hit->hit = false;

    float yaw = -1*player->camera->yaw * DEG2RAD;
    float pitch = player->camera->pitch * DEG2RAD;

    float dx = cosf(pitch) * sinf(yaw);
    float dy = sinf(pitch);
    float dz = -cosf(pitch) * cosf(yaw);

    float ox = player->entity.x;
    float oy = player->entity.y + PLAYER_HEIGHT - 0.35f;
    float oz = player->entity.z;

    int x = (int)floorf(ox);
    int y = (int)floorf(oy);
    int z = (int)floorf(oz);

    int stepX = (dx > 0) - (dx < 0);
    int stepY = (dy > 0) - (dy < 0);
    int stepZ = (dz > 0) - (dz < 0);

    float deltaX = (dx != 0) ? fabsf(1.0f / dx) : INFINITY;
    float deltaY = (dy != 0) ? fabsf(1.0f / dy) : INFINITY;
    float deltaZ = (dz != 0) ? fabsf(1.0f / dz) : INFINITY;

    float maxX = (dx > 0)
        ? (floorf(ox) + 1.0f - ox) * deltaX
        : (ox - floorf(ox)) * deltaX;

    float maxY = (dy > 0)
        ? (floorf(oy) + 1.0f - oy) * deltaY
        : (oy - floorf(oy)) * deltaY;

    float maxZ = (dz > 0)
        ? (floorf(oz) + 1.0f - oz) * deltaZ
        : (oz - floorf(oz)) * deltaZ;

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

            list_read_unlock(&world->chunks);

            return block;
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

    return NULL;
}

/* -------------------- Update -------------------- */

//overwrite
void player_update(
    void *ptr,
    const World *world,
    float dt
) {
    Player *player = ptr;
    if (!ptr || !player->camera || dt <= 0.0f)
        return;

    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    /*
     * Read movement input.
     */

    float forward = 0.0f;
    float right = 0.0f;

    if (keys[SDL_SCANCODE_W])
        forward += 1.0f;

    if (keys[SDL_SCANCODE_S])
        forward -= 1.0f;

    if (keys[SDL_SCANCODE_D])
        right += 1.0f;

    if (keys[SDL_SCANCODE_A])
        right -= 1.0f;

    /*
     * Update horizontal movement.
     */

    player_move(player, forward, right);

    /*
     * Jump only once per key press.
     * Holding Space will not cause automatic repeated jumping.
     */

    bool jumpPressed = keys[SDL_SCANCODE_SPACE];

    if (jumpPressed && !player->jumpWasPressed) {
        player_jump(player);
    }

    player->jumpWasPressed = jumpPressed;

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


/* -------------------- Render -------------------- */
//Inherited
void player_draw(const void *ptr)
{
    if (!ptr)
        return;

    const Player *player = ptr;

    entity_draw(&player->entity);
}
