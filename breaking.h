#ifndef BREAKING_H
#define BREAKING_H

#include <SDL2/SDL_opengl.h>
#include <stdbool.h>

#include "block.h"
#include "world.h"
#include "player.h"
#include "items/itemObject.h"

#define BREAK_REACH 6.0f
#define BREAK_COOLDOWN 0.15f   /* pause between two broken blocks, seconds */

/** @brief Tracks the current block-breaking operation and its crack overlay. */
typedef struct {
    bool active; /**< Whether a block is currently being broken. */
    int x; /**< Target block X coordinate in world space. */
    int y; /**< Target block Y coordinate in world space. */
    int z; /**< Target block Z coordinate in world space. */
    BlockType type; /**< Type of the targeted block. */
    float damage; /**< Accumulated damage applied to the target. */
    float cooldown; /**< Remaining break cooldown in seconds. */
    GLuint crackTexture; /**< OpenGL crack-overlay texture handle. */
} BreakState;

/** @brief Creates the crack texture and initializes the breaking state.
 * @param state State object to initialize.
 * @return true on success; false if texture creation fails.
 */
bool breaking_init(BreakState *state);
/** @brief Releases the crack texture and clears the breaking state.
 * @param state State object to release.
 * @return void.
 */
void breaking_free(BreakState *state);

/** @brief Cancels current break progress and resets the cooldown.
 * @param state Breaking state to reset.
 * @return void.
 */
void breaking_reset(BreakState *state);

/** @brief Advances breaking progress for the currently targeted block.
 * @param state Current breaking state.
 * @param player Player used to perform the reach raycast.
 * @param world World queried by the raycast.
 * @param items Item definitions used to calculate damage.
 * @param heldItem Item currently held by the player.
 * @param dt Frame duration in seconds.
 * @param broken Receives hit information when the block is broken.
 * @return true when a block has been broken; otherwise false.
 */
bool breaking_update(BreakState *state, Player *player, World *world,
                     const ItemObject *items, ItemType heldItem,
                     float dt, RaycastHit *broken);

/** @brief Draws the crack overlay on the block currently being broken.
 * @param state Breaking state containing target and texture information.
 * @return void.
 */
void breaking_draw(const BreakState *state);

#endif
