#include "block.h"
#include "blockObject.h"
#include "chank.h"
#include "textures.h"
#include "world.h"

#include <SDL2/SDL_opengl.h>

#include <stdbool.h>
#include <stdint.h>


/* -------------------- Constants -------------------- */

#define ATLAS_TILE_SIZE 64
#define ATLAS_TILES_PER_ROW 16
#define ATLAS_TILE_COUNT (ATLAS_TILES_PER_ROW * ATLAS_TILES_PER_ROW)

#define ATLAS_SIZE (ATLAS_TILE_SIZE * ATLAS_TILES_PER_ROW)


/* -------------------- Statistics -------------------- */

static int drawn_faces_count = 0;


/* -------------------- Batch Rendering State -------------------- */

static bool batch_mode = false;
static bool batch_drawing = false;


/**
 * @brief Block Reset Drawn Faces.
 * @return void.
 */
void block_reset_drawn_faces(void)
{
    drawn_faces_count = 0;
}


/**
 * @brief Block Get Drawn Faces.
 * @return int result.
 */
int block_get_drawn_faces(void)
{
    return drawn_faces_count;
}


/* -------------------- Type Queries -------------------- */

bool block_type_is_collidable(BlockType type)
{
    return block_object_get(type)->collidable;
}


/**
 * @brief Returns the readable name of a block type.
 * @param type Block type to query.
 * @return Pointer to the static block-name string.
 */
const char *block_type_name(BlockType type)
{
    return block_object_get(type)->name;
}


/**
 * @brief Block Type Health.
 * @param type Type input used by this function.
 * @return float result.
 */
float block_type_health(BlockType type)
{
    return block_object_get(type)->health;
}


/* -------------------- Block Creation -------------------- */

/**
 * @brief Block Create.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param size Size input used by this function.
 * @param colorRed ColorRed input used by this function.
 * @param colorGreen ColorGreen input used by this function.
 * @param colorBlue ColorBlue input used by this function.
 * @return Block result.
 */
Block block_create(
    int x,
    int y,
    int z,
    float size,
    float colorRed,
    float colorGreen,
    float colorBlue
)
{
    Block b = {
        .x = x,
        .y = y,
        .z = z,

        .size = size,

        .colorRed = colorRed,
        .colorGreen = colorGreen,
        .colorBlue = colorBlue,

        .type = BLOCK_DIRT,

        .durability = 5
    };

    return b;
}


/**
 * @brief Block Create Typed.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param size Size input used by this function.
 * @param type Type input used by this function.
 * @return Block result.
 */
Block block_create_typed(
    int x,
    int y,
    int z,
    float size,
    BlockType type
)
{
    Block b = {
        .x = x,
        .y = y,
        .z = z,

        .size = size,

        .colorRed = 1.0f,
        .colorGreen = 1.0f,
        .colorBlue = 1.0f,

        .type = type
    };

    return b;
}


/* -------------------- Block Properties -------------------- */

/**
 * @brief Block Is Renderable.
 * @param block Block input used by this function.
 * @return static bool result.
 */
static bool block_is_renderable(const Block *block)
{
    return
        block &&
        block->size > 0.0f &&
        block_object_get(block->type)->shape != SHAPE_NONE;
}


/* -------------------- Neighbor Checking -------------------- */

/**
 * @brief Is Face Hidden.
 * @param world World input used by this function.
 * @param type Type input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param wx Wx input used by this function.
 * @param wy Wy input used by this function.
 * @param wz Wz input used by this function.
 * @return static bool result.
 */
static bool is_face_hidden(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    BlockType type,
    int x,
    int y,
    int z,
    int wx,
    int wy,
    int wz
)
{
    const Block *neighbor;

    if (
        x >= 0 && x < CHANK_SIZE &&
        z >= 0 && z < CHANK_SIZE &&
        y >= 0 && y < CHANK_HIGHT
    ) {
        neighbor = &blocks[x][z][y];
    } else {
        neighbor = world_get_block_at_locked(
            (World *)world,
            wx,
            wy,
            wz
        );
    }

    if (!block_is_renderable(neighbor))
        return false;

    BlockShape shape = block_object_get(neighbor->type)->shape;

    if (shape == SHAPE_CUBE) {

        /* Water and lava must not hide each other's solid neighbors. */
        if (neighbor->type == BLOCK_WATER || neighbor->type == BLOCK_LAVA)
            return neighbor->type == type;

        return true;
    }

    /* Glass next to glass, leaves next to leaves, etc. */
    return shape == SHAPE_CUTOUT && neighbor->type == type;
}


/* -------------------- Visible Faces -------------------- */

/**
 * @brief Block Get Visible Faces.
 * @param world World input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param frustum Frustum input used by this function.
 * @return uint8_t result.
 */
uint8_t block_get_visible_faces(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z,
    const Frustum *frustum
)
{
    if (!world || !blocks || !frustum)
        return FACE_NONE;

    if (
        x < 0 || x >= CHANK_SIZE ||
        z < 0 || z >= CHANK_SIZE ||
        y < 0 || y >= CHANK_HIGHT
    ) {
        return FACE_NONE;
    }


    const Block *b = &blocks[x][z][y];

    if (!block_is_renderable(b))
        return FACE_NONE;


    /* -------------------- Block Boundaries -------------------- */

    float h = b->size * 0.5f;

    float min_x = b->x - h;
    float max_x = b->x + h;

    float min_y = b->y - h;
    float max_y = b->y + h;

    float min_z = b->z - h;
    float max_z = b->z + h;


    /* -------------------- Frustum Culling -------------------- */

    if (!frustum_box_visible(
        frustum,
        min_x, min_y, min_z,
        max_x, max_y, max_z
    )) {
        return FACE_NONE;
    }


    uint8_t faces = FACE_NONE;


    /* -------------------- Right (+X) -------------------- */

    if (
        frustum->cam_x > max_x &&
        !is_face_hidden(
            world, blocks, b->type,
            x + 1, y, z,
            b->x + 1, b->y, b->z
        )
    ) {
        faces |= FACE_RIGHT;
    }


    /* -------------------- Left (-X) -------------------- */

    if (
        frustum->cam_x < min_x &&
        !is_face_hidden(
            world, blocks, b->type,
            x - 1, y, z,
            b->x - 1, b->y, b->z
        )
    ) {
        faces |= FACE_LEFT;
    }


    /* -------------------- Top (+Y) -------------------- */

    if (
        frustum->cam_y > max_y &&
        !is_face_hidden(
            world, blocks, b->type,
            x, y + 1, z,
            b->x, b->y + 1, b->z
        )
    ) {
        faces |= FACE_TOP;
    }


    /* -------------------- Bottom (-Y) -------------------- */

    if (
        frustum->cam_y < min_y &&
        !is_face_hidden(
            world, blocks, b->type,
            x, y - 1, z,
            b->x, b->y - 1, b->z
        )
    ) {
        faces |= FACE_BOTTOM;
    }


    /* -------------------- Front (+Z) -------------------- */

    if (
        frustum->cam_z > max_z &&
        !is_face_hidden(
            world, blocks, b->type,
            x, y, z + 1,
            b->x, b->y, b->z + 1
        )
    ) {
        faces |= FACE_FRONT;
    }


    /* -------------------- Back (-Z) -------------------- */

    if (
        frustum->cam_z < min_z &&
        !is_face_hidden(
            world, blocks, b->type,
            x, y, z - 1,
            b->x, b->y, b->z - 1
        )
    ) {
        faces |= FACE_BACK;
    }


    return faces;
}


/* -------------------- Texture Selection -------------------- */

/**
 * @brief Block Get Texture Tile.
 * @param type Type input used by this function.
 * @param face Face input used by this function.
 * @return static int result.
 */
static int block_get_texture_tile(
    BlockType type,
    uint8_t face
)
{
    const BlockDef *info = block_object_get(type);

    if (face == FACE_TOP)
        return info->top;

    if (face == FACE_BOTTOM)
        return info->bottom;

    if (face == FACE_FRONT)
        return info->front;

    return info->side;
}


/**
 * @brief Set Face Color.
 * @param type Type input used by this function.
 * @param face Face input used by this function.
 * @return static void result.
 */
static void set_face_color(
    BlockType type,
    uint8_t face
)
{
    BlockTint tint = block_object_get(type)->tint;

    if (tint == TINT_GRASS && face == FACE_TOP)
        glColor3f(0.48f, 0.78f, 0.30f);
    else if (tint == TINT_LEAVES)
        glColor3f(0.38f, 0.68f, 0.24f);
    else
        glColor3f(1.0f, 1.0f, 1.0f);
}


/* -------------------- Drawing Helpers -------------------- */

/**
 * @brief Draw Vertex.
 * @param block Block input used by this function.
 * @param vertex Vertex input used by this function.
 * @return static void result.
 */
static void draw_vertex(
    const Block *block,
    const float vertex[3]
)
{
    glVertex3f(
        (float)block->x + vertex[0],
        (float)block->y + vertex[1],
        (float)block->z + vertex[2]
    );
}


/* -------------------- Draw Face -------------------- */

/**
 * @brief Draw Face.
 * @param block Block input used by this function.
 * @param tile Tile input used by this function.
 * @param v1 V1 input used by this function.
 * @param v2 V2 input used by this function.
 * @param v3 V3 input used by this function.
 * @param v4 V4 input used by this function.
 * @return static void result.
 */
static void draw_face(
    const Block *block,
    int tile,
    const float *v1,
    const float *v2,
    const float *v3,
    const float *v4
)
{
    if (tile < 0 || tile >= ATLAS_TILE_COUNT)
        return;


    int column = tile % ATLAS_TILES_PER_ROW;
    int row = tile / ATLAS_TILES_PER_ROW;

    /* The loader flips the image, so row 0 is at the top of V. */
    int bottom_row = ATLAS_TILES_PER_ROW - 1 - row;


    /*
     * Half-pixel padding prevents sampling
     * pixels from neighboring atlas tiles.
     */

    float u0 = (
        column * ATLAS_TILE_SIZE + 0.5f
    ) / ATLAS_SIZE;

    float u1 = (
        (column + 1) * ATLAS_TILE_SIZE - 0.5f
    ) / ATLAS_SIZE;

    float v0 = (
        bottom_row * ATLAS_TILE_SIZE + 0.5f
    ) / ATLAS_SIZE;

    float v1_uv = (
        (bottom_row + 1) * ATLAS_TILE_SIZE - 0.5f
    ) / ATLAS_SIZE;


    glTexCoord2f(u0, v0);
    draw_vertex(block, v1);

    glTexCoord2f(u1, v0);
    draw_vertex(block, v2);

    glTexCoord2f(u1, v1_uv);
    draw_vertex(block, v3);

    glTexCoord2f(u0, v1_uv);
    draw_vertex(block, v4);
}


/* -------------------- Batch Rendering -------------------- */

/**
 * @brief Block Draw Begin.
 * @return void.
 */
void block_draw_begin(void)
{
    batch_mode = true;
    batch_drawing = false;

    glColor3f(
        1.0f,
        1.0f,
        1.0f
    );
}


/**
 * @brief Block Draw End.
 * @return void.
 */
void block_draw_end(void)
{
    if (batch_drawing) {
        glEnd();
    }

    batch_drawing = false;
    batch_mode = false;
}


/* -------------------- Plant Rendering -------------------- */

/**
 * @brief Draw Cross.
 * @param b B input used by this function.
 * @param frustum Frustum input used by this function.
 * @return static void result.
 */
static void draw_cross(
    const Block *b,
    const Frustum *frustum
)
{
    float h = b->size * 0.5f;

    if (!frustum_box_visible(
        frustum,
        b->x - h, b->y - h, b->z - h,
        b->x + h, b->y + h, b->z + h
    )) {
        return;
    }

    float a0[3] = {-h, -h, -h};
    float a1[3] = { h, -h,  h};
    float a2[3] = { h,  h,  h};
    float a3[3] = {-h,  h, -h};

    float c0[3] = {-h, -h,  h};
    float c1[3] = { h, -h, -h};
    float c2[3] = { h,  h, -h};
    float c3[3] = {-h,  h,  h};

    if (!batch_drawing) {
        glBegin(GL_QUADS);
        batch_drawing = true;
    }

    int tile = block_object_get(b->type)->side;

    set_face_color(b->type, FACE_FRONT);

    /* Both windings, so plants show even with back-face culling on. */
    draw_face(b, tile, a0, a1, a2, a3);
    draw_face(b, tile, a1, a0, a3, a2);
    draw_face(b, tile, c0, c1, c2, c3);
    draw_face(b, tile, c1, c0, c3, c2);

    drawn_faces_count += 2;

    if (!batch_mode) {
        glEnd();
        batch_drawing = false;
    }
}


/* -------------------- Block Rendering -------------------- */

/**
 * @brief Block Drew.
 * @param world World input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param frustum Frustum input used by this function.
 * @return void.
 */
void block_drew(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z,
    const Frustum *frustum
)
{
    if (!world || !blocks || !frustum)
        return;

    if (
        x < 0 || x >= CHANK_SIZE ||
        z < 0 || z >= CHANK_SIZE ||
        y < 0 || y >= CHANK_HIGHT
    ) {
        return;
    }


    const Block *b = &blocks[x][z][y];

    if (!block_is_renderable(b))
        return;


    /* -------------------- Plants -------------------- */

    if (block_object_get(b->type)->shape == SHAPE_CROSS) {
        draw_cross(b, frustum);
        return;
    }


    /* -------------------- Visible Faces -------------------- */

    uint8_t faces = block_get_visible_faces(
        world,
        blocks,
        x, y, z,
        frustum
    );

    if (faces == FACE_NONE)
        return;


    /* -------------------- Cube Vertices -------------------- */

    float h = b->size * 0.5f;

    float v_ppp[3] = { h,  h,  h};
    float v_ppm[3] = { h,  h, -h};

    float v_pmp[3] = { h, -h,  h};
    float v_pmm[3] = { h, -h, -h};

    float v_mpp[3] = {-h,  h,  h};
    float v_mpm[3] = {-h,  h, -h};

    float v_mmp[3] = {-h, -h,  h};
    float v_mmm[3] = {-h, -h, -h};


    /* -------------------- Start Batch -------------------- */

    if (!batch_drawing) {

        glBegin(GL_QUADS);

        batch_drawing = true;
    }


    /* -------------------- Top -------------------- */

    if (faces & FACE_TOP) {

        set_face_color(b->type, FACE_TOP);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_TOP),
            v_mpp,
            v_ppp,
            v_ppm,
            v_mpm
        );

        drawn_faces_count++;
    }


    /* -------------------- Bottom -------------------- */

    if (faces & FACE_BOTTOM) {

        set_face_color(b->type, FACE_BOTTOM);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_BOTTOM),
            v_mmm,
            v_pmm,
            v_pmp,
            v_mmp
        );

        drawn_faces_count++;
    }


    /* -------------------- Front -------------------- */

    if (faces & FACE_FRONT) {

        set_face_color(b->type, FACE_FRONT);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_FRONT),
            v_mmp,
            v_pmp,
            v_ppp,
            v_mpp
        );

        drawn_faces_count++;
    }


    /* -------------------- Back -------------------- */
    if (faces & FACE_BACK) {

        set_face_color(b->type, FACE_BACK);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_BACK),
            v_pmm,
            v_mmm,
            v_mpm,
            v_ppm
        );

        drawn_faces_count++;
    }


    /* -------------------- Right -------------------- */

    if (faces & FACE_RIGHT) {

        set_face_color(b->type, FACE_RIGHT);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_RIGHT),
            v_pmp,
            v_pmm,
            v_ppm,
            v_ppp
        );

        drawn_faces_count++;
    }


    /* -------------------- Left -------------------- */

    if (faces & FACE_LEFT) {

        set_face_color(b->type, FACE_LEFT);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_LEFT),
            v_mmm,
            v_mmp,
            v_mpp,
            v_mpm
        );

        drawn_faces_count++;
    }


    /* -------------------- Finish Batch -------------------- */

    if (!batch_mode) {

        glEnd();

        batch_drawing = false;
    }
}


/* -------------------- Item Rendering -------------------- */

/**
 * @brief Block Get Icon Info.
 * @param type Type input used by this function.
 * @param tile Tile input used by this function.
 * @param tint Tint input used by this function.
 * @return void.
 */
void block_get_icon_info(BlockType type, int *tile, float tint[3])
{
    const BlockDef *info = block_object_get(type);

    int icon = info->side;

    if (info->front != info->side)
        icon = info->front;
    else if (info->side == 129 && info->top != 129) /* circuits */
        icon = info->top;

    if (tile)
        *tile = icon;

    if (!tint)
        return;

    tint[0] = tint[1] = tint[2] = 1.0f;

    if (info->tint == TINT_LEAVES) {
        tint[0] = 0.38f;
        tint[1] = 0.68f;
        tint[2] = 0.24f;
    }
}


/**
 * @brief Block Draw Item.
 * @param type Type input used by this function.
 * @param size Size input used by this function.
 * @return void.
 */
void block_draw_item(BlockType type, float size)
{
    const BlockDef *info = block_object_get(type);

    if (info->shape == SHAPE_NONE)
        return;

    Block b = block_create_typed(0, 0, 0, size, type);
    float h = size * 0.5f;

    /* Restores texture, alpha test and color afterwards. */
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT |
                 GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);

    block_textures_bind();

    float v_ppp[3] = { h,  h,  h};
    float v_ppm[3] = { h,  h, -h};
    float v_pmp[3] = { h, -h,  h};
    float v_pmm[3] = { h, -h, -h};
    float v_mpp[3] = {-h,  h,  h};
    float v_mpm[3] = {-h,  h, -h};
    float v_mmp[3] = {-h, -h,  h};
    float v_mmm[3] = {-h, -h, -h};

    glBegin(GL_QUADS);

    if (info->shape == SHAPE_CROSS) {

        set_face_color(type, FACE_FRONT);

        draw_face(&b, info->side, v_mmm, v_pmp, v_ppp, v_mpm);
        draw_face(&b, info->side, v_pmp, v_mmm, v_mpm, v_ppp);
        draw_face(&b, info->side, v_mmp, v_pmm, v_ppm, v_mpp);
        draw_face(&b, info->side, v_pmm, v_mmp, v_mpp, v_ppm);

    } else {

        set_face_color(type, FACE_TOP);
        draw_face(&b, info->top, v_mpp, v_ppp, v_ppm, v_mpm);

        set_face_color(type, FACE_BOTTOM);
        draw_face(&b, info->bottom, v_mmm, v_pmm, v_pmp, v_mmp);

        set_face_color(type, FACE_FRONT);
        draw_face(&b, info->front, v_mmp, v_pmp, v_ppp, v_mpp);
        draw_face(&b, info->side, v_pmm, v_mmm, v_mpm, v_ppm);
        draw_face(&b, info->side, v_pmp, v_pmm, v_ppm, v_ppp);
        draw_face(&b, info->side, v_mmm, v_mmp, v_mpp, v_mpm);
    }

    glEnd();

    glPopAttrib();
}
