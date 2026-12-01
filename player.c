#include "player.h"

#include "world.h"

#include <SDL2/SDL.h>

#include <math.h>
#include <stdbool.h>


/* -------------------- Configuration -------------------- */

#define PLAYER_WIDTH  0.8f
#define PLAYER_HEIGHT 1.8f
#define PLAYER_DEPTH  0.8f

#define PLAYER_SPEED  6.0f
#define PLAYER_JUMP   5.0f

#define CAMERA_EYE_HEIGHT 0.6f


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


/* -------------------- Update -------------------- */

void player_update(
    Player *player,
    const World *world,
    float dt
) {
    if (!player || !player->camera || dt <= 0.0f)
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

void player_draw(Player *player)
{
    if (!player)
        return;

    entity_draw(&player->entity);
}
