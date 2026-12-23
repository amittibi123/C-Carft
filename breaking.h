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

typedef struct {
    bool active;           /* a block is being broken right now */
    int x, y, z;
    BlockType type;
    float damage;          /* damage done so far */
    float cooldown;
    GLuint crackTexture;
} BreakState;

bool breaking_init(BreakState *state);
void breaking_free(BreakState *state);

/* Call when the button is not held: progress is lost. */
void breaking_reset(BreakState *state);

/* Call every frame while the button is held. Returns true when the block's
   health ran out; *broken then holds the block to remove. */
bool breaking_update(BreakState *state, Player *player, World *world,
                     const ItemObject *items, ItemType heldItem,
                     float dt, RaycastHit *broken);

/* Call after world_draw, while the camera matrix is still active. */
void breaking_draw(const BreakState *state);

#endif
