#include "breaking.h"

#include <stdint.h>
#include <string.h>

#define CRACK_SIZE 16
#define CRACK_STEPS 9
#define CRACK_DARKNESS 0.35f   /* 0 = black, 1 = no change */

/* Alpha of each pixel says when it cracks: high = early, 0 = never.
   The pattern is built from a fixed seed, so it is the same every time. */
/**
 * @brief Builds the deterministic RGBA pixel pattern used by the crack overlay.
 * @param pixels Output buffer receiving the crack texture pixels.
 * @return void.
 */
static void build_crack_pixels(uint8_t pixels[CRACK_SIZE][CRACK_SIZE][4])
{
    static const int dirs[8][2] = {
        { 1, 0}, { 1, 1}, { 0, 1}, {-1, 1},
        {-1, 0}, {-1,-1}, { 0,-1}, { 1,-1}
    };
    unsigned int seed = 7u;

    memset(pixels, 0, CRACK_SIZE * CRACK_SIZE * 4);

    for (int y = 0; y < CRACK_SIZE; y++)
        for (int x = 0; x < CRACK_SIZE; x++)
            pixels[y][x][0] = pixels[y][x][1] = pixels[y][x][2] = 255;

    for (int branch = 0; branch < 8; branch++) {
        int x = CRACK_SIZE / 2;
        int y = CRACK_SIZE / 2;

        for (int step = 0; step < CRACK_STEPS; step++) {
            if (x < 0 || x >= CRACK_SIZE || y < 0 || y >= CRACK_SIZE)
                break;

            uint8_t alpha = (uint8_t)(255 - step * 254 / (CRACK_STEPS - 1));
            if (alpha > pixels[y][x][3])
                pixels[y][x][3] = alpha;

            seed = seed * 1103515245u + 12345u;
            unsigned int r = (seed >> 16) % 4u;

            /* 0: turn left, 1: turn right, otherwise keep straight */
            int d = branch;
            if (r == 0) d = (branch + 7) % 8;
            if (r == 1) d = (branch + 1) % 8;

            x += dirs[d][0];
            y += dirs[d][1];
        }
    }
}

/** @brief Creates the crack texture and initializes the breaking state.
 * @param state State object to initialize.
 * @return true on success; false if texture creation fails.
 */
bool breaking_init(BreakState *state)
{
    uint8_t pixels[CRACK_SIZE][CRACK_SIZE][4];

    memset(state, 0, sizeof(*state));
    build_crack_pixels(pixels);

    glGenTextures(1, &state->crackTexture);
    if (!state->crackTexture)
        return false;

    glBindTexture(GL_TEXTURE_2D, state->crackTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, CRACK_SIZE, CRACK_SIZE, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    return true;
}

/** @brief Releases the crack texture and clears the breaking state.
 * @param state State object to release.
 * @return void.
 */
void breaking_free(BreakState *state)
{
    if (state->crackTexture)
        glDeleteTextures(1, &state->crackTexture);

    memset(state, 0, sizeof(*state));
}

/** @brief Cancels current break progress and resets the cooldown.
 * @param state Breaking state to reset.
 * @return void.
 */
void breaking_reset(BreakState *state)
{
    state->active = false;
    state->damage = 0.0f;
    state->cooldown = 0.0f;
}

/** @brief Advances breaking progress and reports when the targeted block is broken.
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
                     float dt, RaycastHit *broken)
{
    if (state->cooldown > 0.0f) {
        state->cooldown -= dt;
        return false;
    }

    if (!player_raycast(player, world, BREAK_REACH)) {
        breaking_reset(state);
        return false;
    }

    const RaycastHit hit = player->raycast;

    /* Looking at a different block starts over */
    if (!state->active ||
        hit.x != state->x || hit.y != state->y || hit.z != state->z ||
        hit.blockType != state->type) {
        state->active = true;
        state->x = hit.x;
        state->y = hit.y;
        state->z = hit.z;
        state->type = hit.blockType;
        state->damage = 0.0f;
    }

    /* The damage depends on both the held item and the block */
    state->damage += item_object_get_damage(items, heldItem, state->type) * dt;

    if (state->damage < block_type_health(state->type))
        return false;

    *broken = hit;
    breaking_reset(state);
    state->cooldown = BREAK_COOLDOWN;
    return true;
}

/** @brief Draws the crack overlay on the block currently being broken.
 * @param state Breaking state containing target and texture information.
 * @return void.
 */
void breaking_draw(const BreakState *state)
{
    if (!state->active)
        return;

    float health = block_type_health(state->type);
    if (health <= 0.0f)
        return;

    float progress = state->damage / health;
    if (progress > 1.0f)
        progress = 1.0f;

    /* All six faces, counter-clockwise when seen from outside */
    static const float faces[6][4][3] = {
        {{-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}},   /* front  */
        {{ 1,-1,-1}, {-1,-1,-1}, {-1, 1,-1}, { 1, 1,-1}},   /* back   */
        {{ 1,-1, 1}, { 1,-1,-1}, { 1, 1,-1}, { 1, 1, 1}},   /* right  */
        {{-1,-1,-1}, {-1,-1, 1}, {-1, 1, 1}, {-1, 1,-1}},   /* left   */
        {{-1, 1, 1}, { 1, 1, 1}, { 1, 1,-1}, {-1, 1,-1}},   /* top    */
        {{-1,-1,-1}, { 1,-1,-1}, { 1,-1, 1}, {-1,-1, 1}}    /* bottom */
    };
    static const float uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT |
                 GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_POLYGON_BIT);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, state->crackTexture);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    /* Only the pixels whose turn has come pass the alpha test */
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 1.0f - progress);

    /* Multiply what is already on screen, which darkens it */
    glEnable(GL_BLEND);
    glBlendFunc(GL_ZERO, GL_SRC_COLOR);

    /* Draw on top of the block without z-fighting */
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    glEnable(GL_CULL_FACE);

    glColor4f(CRACK_DARKNESS, CRACK_DARKNESS, CRACK_DARKNESS, 1.0f);

    glBegin(GL_QUADS);
    for (int f = 0; f < 6; f++) {
        for (int v = 0; v < 4; v++) {
            glTexCoord2f(uv[v][0], uv[v][1]);
            glVertex3f((float)state->x + 0.5f * faces[f][v][0],
                       (float)state->y + 0.5f * faces[f][v][1],
                       (float)state->z + 0.5f * faces[f][v][2]);
        }
    }
    glEnd();

    glPopAttrib();
}
