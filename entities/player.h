#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

#include "entity.h"
#include "../block.h"
#include "camera.h"
#include "world.h"
#include "entityObject.h"

/**
 * @brief Stores the result of a player block raycast.
 */
typedef struct {
    bool hit; /**< True when the raycast found a non-air block. */
    int x; /**< X coordinate of the hit block. */
    int y; /**< Y coordinate of the hit block. */
    int z; /**< Z coordinate of the hit block. */
    int previous_x; /**< X coordinate of the last empty block before the hit. */
    int previous_y; /**< Y coordinate of the last empty block before the hit. */
    int previous_z; /**< Z coordinate of the last empty block before the hit. */
    BlockType blockType; /**< Type of the block hit by the ray. */
} RaycastHit;

/**
 * @brief Combines the base entity physics state with player controls and camera state.
 *
 * Entity is deliberately the first field so a Player pointer can be passed to
 * APIs that interpret the address as an Entity pointer.
 */
typedef struct Player {
    Entity entity; /**< Base entity state; must remain the first field. */
    Camera *camera; /**< Non-owned camera followed by this player. */

    float movementSpeed; /**< Horizontal movement speed in world units per second. */
    float jumpForce; /**< Vertical velocity assigned when a jump starts. */

    bool isMoving; /**< Whether the latest movement input produced horizontal movement. */
    bool controlsEnabled; /**< Whether keyboard movement and jump input are accepted. */

    RaycastHit raycast; /**< Most recent player raycast result. */
} Player;

/**
 * @brief Registers the player callbacks in an entity dispatch table.
 * @param entityObject Dispatch table to receive the player callbacks.
 * @return void.
 */
void init_player(EntityObject *entityObject);

/**
 * @brief Creates a player at the supplied position and associates its camera.
 * @param x Initial player center X coordinate.
 * @param y Initial player center Y coordinate.
 * @param z Initial player center Z coordinate.
 * @param cam Camera followed by the player.
 * @return An initialized Player value.
 */
Player player_create(float x, float y, float z, Camera *cam);

/**
 * @brief Processes player input, physics, collisions, and camera synchronization.
 * @param ptr Pointer to the Player instance.
 * @param world World used for collision checks.
 * @param dt Elapsed frame time in seconds.
 * @return void.
 */
void player_update(void *ptr, const World *world, float dt);

/**
 * @brief Starts a jump when the player is grounded.
 * @param player Player that may jump.
 * @return void.
 */
void player_jump(Player *player);

/**
 * @brief Sets horizontal velocity from forward and right input relative to camera yaw.
 * @param player Player whose movement is updated.
 * @param forward Forward/backward input value.
 * @param right Right/left input value.
 * @return void.
 */
void player_move(Player *player, float forward, float right);

/**
 * @brief Synchronizes the camera position with the player's position and eye-height offset.
 * @param player Player whose camera is updated.
 * @return void.
 */
void player_update_camera(Player *player);

/**
 * @brief Casts a ray from the player's camera and stores the first solid-block hit.
 * @param player Player supplying the camera and receiving the hit record.
 * @param world World to query.
 * @param max_distance Maximum ray travel distance in world units.
 * @return True if a solid block is hit; otherwise false.
 */
bool player_raycast(Player *player, const World *world, float max_distance);

/**
 * @brief Enables or disables player input and clears horizontal movement when disabling it.
 * @param player Player whose controls are changed.
 * @param enabled True to enable controls; false to disable them.
 * @return void.
 */
void player_set_controls_enabled(Player *player, bool enabled);

/**
 * @brief Draws the player's base entity representation.
 * @param ptr Pointer to the Player instance.
 * @return void.
 */
void player_draw(const void *ptr);

#endif
