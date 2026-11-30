#include "block.h"
#include "chank.h"
#include "world.h"

#include <SDL2/SDL_opengl.h>
#include <stdbool.h>
#include <stdint.h>

static int drawn_faces_count = 0;


/* -------------------- Statistics -------------------- */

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
        x,
        y,
        z,
        size,
        colorRed,
        colorGreen,
        colorBlue
    };

    return b;
}


/* -------------------- Neighbor Checking -------------------- */

/*
 * Checks whether a neighboring position contains a solid block.
 *
 * Array layout:
 * blocks[x][z][y]
 *
 * The world lookup is used only when the neighbor
 * is outside the current chunk.
 *
 * The caller must hold the world's read lock.
 */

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
        return blocks[x][z][y].size > 0.0f;
    }

    return world_has_block_at_locked(world, wx, wy, wz);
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

    const Block b = blocks[x][z][y];

    if (b.size <= 0.0f)
        return FACE_NONE;

    /*
     * The block coordinates represent its center.
     */

    float h = b.size * 0.5f;

    float min_x = b.x - h;
    float max_x = b.x + h;

    float min_y = b.y - h;
    float max_y = b.y + h;

    float min_z = b.z - h;
    float max_z = b.z + h;

    /*
     * 1. Frustum Culling
     *
     * If the block is completely outside the camera
     * frustum, none of its faces can be rendered.
     */

    if (!frustum_box_visible(
        frustum,
        min_x, min_y, min_z,
        max_x, max_y, max_z
    )) {
        return FACE_NONE;
    }

    uint8_t faces = FACE_NONE;

    /*
     * 2. Face Direction
     *
     * 3. Neighbor Occlusion
     */


    // +X (Right)

    if (
        frustum->cam_x > max_x &&
        !is_block_solid(
            world, blocks,
            x + 1, y, z,
            b.x + 1, b.y, b.z
        )
    ) {
        faces |= FACE_RIGHT;
    }


    // -X (Left)

    if (
        frustum->cam_x < min_x &&
        !is_block_solid(
            world, blocks,
            x - 1, y, z,
            b.x - 1, b.y, b.z
        )
    ) {
        faces |= FACE_LEFT;
    }


    // +Y (Top)

    if (
        frustum->cam_y > max_y &&
        !is_block_solid(
            world, blocks,
            x, y + 1, z,
            b.x, b.y + 1, b.z
        )
    ) {
        faces |= FACE_TOP;
    }


    // -Y (Bottom)

    if (
        frustum->cam_y < min_y &&
        !is_block_solid(
            world, blocks,
            x, y - 1, z,
            b.x, b.y - 1, b.z
        )
    ) {
        faces |= FACE_BOTTOM;
    }


    // +Z (Front)

    if (
        frustum->cam_z > max_z &&
        !is_block_solid(
            world, blocks,
            x, y, z + 1,
            b.x, b.y, b.z + 1
        )
    ) {
        faces |= FACE_FRONT;
    }


    // -Z (Back)

    if (
        frustum->cam_z < min_z &&
        !is_block_solid(
            world, blocks,
            x, y, z - 1,
            b.x, b.y, b.z - 1
        )
    ) {
        faces |= FACE_BACK;
    }

    return faces;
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

    const Block block = blocks[x][z][y];

    if (block.size <= 0.0f)
        return;

    /*
     * Calculate visible faces.
     */

    uint8_t faces = block_get_visible_faces(
        world,
        blocks,
        x, y, z,
        frustum
    );

    if (faces == FACE_NONE)
        return;

    float h = block.size * 0.5f;

    /*
     * Cube vertices.
     */

    float v_ppp[3] = { h,  h,  h};
    float v_ppm[3] = { h,  h, -h};

    float v_pmp[3] = { h, -h,  h};
    float v_pmm[3] = { h, -h, -h};

    float v_mpp[3] = {-h,  h,  h};
    float v_mpm[3] = {-h,  h, -h};

    float v_mmp[3] = {-h, -h,  h};
    float v_mmm[3] = {-h, -h, -h};

    glPushMatrix();

    glTranslatef(
        (float)block.x,
        (float)block.y,
        (float)block.z
    );

    glColor3f(
        block.colorRed,
        block.colorGreen,
        block.colorBlue
    );

    /*
     * Draw all visible faces inside one glBegin/glEnd.
     */

    glBegin(GL_QUADS);


    // Top (+Y)

    if (faces & FACE_TOP) {

        glVertex3fv(v_mpp);
        glVertex3fv(v_ppp);
        glVertex3fv(v_ppm);
        glVertex3fv(v_mpm);

        drawn_faces_count++;
    }


    // Bottom (-Y)

    if (faces & FACE_BOTTOM) {

        glVertex3fv(v_mmm);
        glVertex3fv(v_pmm);
        glVertex3fv(v_pmp);
        glVertex3fv(v_mmp);

        drawn_faces_count++;
    }


    // Front (+Z)

    if (faces & FACE_FRONT) {

        glVertex3fv(v_mmp);
        glVertex3fv(v_pmp);
        glVertex3fv(v_ppp);
        glVertex3fv(v_mpp);

        drawn_faces_count++;
    }


    // Back (-Z)

    if (faces & FACE_BACK) {

        glVertex3fv(v_mmm);
        glVertex3fv(v_mpm);
        glVertex3fv(v_ppm);
        glVertex3fv(v_pmm);

        drawn_faces_count++;
    }


    // Right (+X)

    if (faces & FACE_RIGHT) {

        glVertex3fv(v_pmm);
        glVertex3fv(v_ppm);
        glVertex3fv(v_ppp);
        glVertex3fv(v_pmp);

        drawn_faces_count++;
    }


    // Left (-X)

    if (faces & FACE_LEFT) {

        glVertex3fv(v_mmm);
        glVertex3fv(v_mmp);
        glVertex3fv(v_mpp);
        glVertex3fv(v_mpm);

        drawn_faces_count++;
    }


    glEnd();

    glPopMatrix();
}
