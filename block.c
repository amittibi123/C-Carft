#include "block.h"
#include "chank.h"
#include "world.h"

#include <SDL2/SDL_opengl.h>

#include <stdbool.h>
#include <stdint.h>


/* -------------------- Constants -------------------- */

#define ATLAS_TILE_SIZE 16
#define ATLAS_TILE_COUNT 4

#define ATLAS_WIDTH (ATLAS_TILE_SIZE * ATLAS_TILE_COUNT)


/* -------------------- Statistics -------------------- */

static int drawn_faces_count = 0;


/* -------------------- Batch Rendering State -------------------- */

static bool batch_mode = false;
static bool batch_drawing = false;


void block_reset_drawn_faces(void)
{
    drawn_faces_count = 0;
}


int block_get_drawn_faces(void)
{
    return drawn_faces_count;
}


/* -------------------- Block Creation -------------------- */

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

        .type = BLOCK_DIRT
    };

    return b;
}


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

static bool block_is_solid(const Block *block)
{
    if (!block)
        return false;

    if (block->size <= 0.0f)
        return false;

    return (
    block->type == BLOCK_DIRT ||
    block->type == BLOCK_STONE ||
    block->type == BLOCK_GRASS ||
    block->type == BLOCK_SAND
);
}


/* -------------------- Neighbor Checking -------------------- */

static bool is_block_solid(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z,
    int wx,
    int wy,
    int wz
)
{
    if (
        x >= 0 && x < CHANK_SIZE &&
        z >= 0 && z < CHANK_SIZE &&
        y >= 0 && y < CHANK_HIGHT
    ) {
        return block_is_solid(&blocks[x][z][y]);
    }

    Block *neighbor = world_get_block_at_locked(
        (World *)world,
        wx,
        wy,
        wz
    );

    return block_is_solid(neighbor);
}


/* -------------------- Visible Faces -------------------- */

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

    if (!block_is_solid(b))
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
        !is_block_solid(
            world, blocks,
            x + 1, y, z,
            b->x + 1, b->y, b->z
        )
    ) {
        faces |= FACE_RIGHT;
    }


    /* -------------------- Left (-X) -------------------- */

    if (
        frustum->cam_x < min_x &&
        !is_block_solid(
            world, blocks,
            x - 1, y, z,
            b->x - 1, b->y, b->z
        )
    ) {
        faces |= FACE_LEFT;
    }


    /* -------------------- Top (+Y) -------------------- */

    if (
        frustum->cam_y > max_y &&
        !is_block_solid(
            world, blocks,
            x, y + 1, z,
            b->x, b->y + 1, b->z
        )
    ) {
        faces |= FACE_TOP;
    }


    /* -------------------- Bottom (-Y) -------------------- */

    if (
        frustum->cam_y < min_y &&
        !is_block_solid(
            world, blocks,
            x, y - 1, z,
            b->x, b->y - 1, b->z
        )
    ) {
        faces |= FACE_BOTTOM;
    }


    /* -------------------- Front (+Z) -------------------- */

    if (
        frustum->cam_z > max_z &&
        !is_block_solid(
            world, blocks,
            x, y, z + 1,
            b->x, b->y, b->z + 1
        )
    ) {
        faces |= FACE_FRONT;
    }


    /* -------------------- Back (-Z) -------------------- */

    if (
        frustum->cam_z < min_z &&
        !is_block_solid(
            world, blocks,
            x, y, z - 1,
            b->x, b->y, b->z - 1
        )
    ) {
        faces |= FACE_BACK;
    }


    return faces;
}


/* -------------------- Texture Selection -------------------- */

/*
 * Atlas layout:
 *
 * +-------------+-------------+--------+--------+
 * | Grass Top   | Grass Side  | Dirt   | Stone  |
 * +-------------+-------------+--------+--------+
 *
 * Tile 0 = Grass Top
 * Tile 1 = Grass Side
 * Tile 2 = Dirt
 * Tile 3 = Stone
 */

static int block_get_texture_tile(
    BlockType type,
    uint8_t face
)
{
    switch (type) {

        /* -------------------- Grass -------------------- */

        case BLOCK_GRASS:

            if (face == FACE_TOP)
                return 0;

            if (face == FACE_BOTTOM)
                return 2;

            return 1;


        /* -------------------- Dirt -------------------- */

        case BLOCK_DIRT:
        case BLOCK_SAND: /* Temporary atlas fallback until a sand tile is added. */

            return 2;


        /* -------------------- Stone -------------------- */

        case BLOCK_STONE:

            return 3;


        /* -------------------- Air -------------------- */

        case BLOCK_AIR:
        default:

            return -1;
    }
}


/* -------------------- Drawing Helpers -------------------- */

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


    /*
     * Half-pixel padding prevents sampling
     * pixels from neighboring atlas tiles.
     */

    float u0 = (
        tile * ATLAS_TILE_SIZE + 0.5f
    ) / ATLAS_WIDTH;

    float u1 = (
        (tile + 1) * ATLAS_TILE_SIZE - 0.5f
    ) / ATLAS_WIDTH;


    float v0 = 0.5f / ATLAS_TILE_SIZE;

    float v1_uv = (
        ATLAS_TILE_SIZE - 0.5f
    ) / ATLAS_TILE_SIZE;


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


void block_draw_end(void)
{
    if (batch_drawing) {
        glEnd();
    }

    batch_drawing = false;
    batch_mode = false;
}


/* -------------------- Block Rendering -------------------- */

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

    if (!block_is_solid(b))
        return;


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

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_BACK),
            v_mmm,
            v_pmm,
            v_ppm,
            v_mpm
        );

        drawn_faces_count++;
    }


    /* -------------------- Right -------------------- */

    if (faces & FACE_RIGHT) {

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_RIGHT),
            v_pmm,
            v_pmp,
            v_ppp,
            v_ppm
        );

        drawn_faces_count++;
    }


    /* -------------------- Left -------------------- */

    if (faces & FACE_LEFT) {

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
