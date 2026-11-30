#include "block.h"
#include "chank.h"
#include "world.h"
#include <SDL2/SDL_opengl.h>

static int drawn_faces_count = 0;

void block_reset_drawn_faces(void)
{
    drawn_faces_count = 0;
}

int block_get_drawn_faces(void)
{
    return drawn_faces_count;
}

static void emit_quad(float v0[3], float v1[3], float v2[3], float v3[3])
{
    glBegin(GL_QUADS);
        glVertex3fv(v0);
        glVertex3fv(v1);
        glVertex3fv(v2);
        glVertex3fv(v3);
    glEnd();

    drawn_faces_count++;
}

static int has_block_at(
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z)
{
    return blocks[x][z][y].size > 0.0f;
}

Block block_create(
    int x, int y, int z,
    float size,
    float colorRed,
    float colorGreen,
    float colorBlue)
{
    Block b = {x, y, z, size, colorRed, colorGreen, colorBlue};
    return b;
}

void block_drew(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z)
{
    if (!world || !blocks)
        return;

    const Block block = blocks[x][z][y];

    if (block.size <= 0.0f)
        return;

    float h = block.size * 0.5f;

    float v_ppp[3] = { h,  h,  h};
    float v_ppm[3] = { h,  h, -h};
    float v_pmp[3] = { h, -h,  h};
    float v_pmm[3] = { h, -h, -h};
    float v_mpp[3] = {-h,  h,  h};
    float v_mpm[3] = {-h,  h, -h};
    float v_mmp[3] = {-h, -h,  h};
    float v_mmm[3] = {-h, -h, -h};

    int wx = block.x;
    int wy = block.y;
    int wz = block.z;

    glPushMatrix();
    glTranslatef((float)wx, (float)wy, (float)wz);
    glColor3f(block.colorRed, block.colorGreen, block.colorBlue);

    // למעלה (+Y)
    if (y + 1 < CHANK_HIGHT) {
        if (!has_block_at(blocks, x, y + 1, z))
            emit_quad(v_mpp, v_ppp, v_ppm, v_mpm);
    }
    else if (!world_has_block_at_locked(world, wx, wy + 1, wz)) {
        emit_quad(v_mpp, v_ppp, v_ppm, v_mpm);
    }

    // למטה (-Y)
    if (y - 1 >= 0) {
        if (!has_block_at(blocks, x, y - 1, z))
            emit_quad(v_mmm, v_pmm, v_pmp, v_mmp);
    }
    else if (!world_has_block_at_locked(world, wx, wy - 1, wz)) {
        emit_quad(v_mmm, v_pmm, v_pmp, v_mmp);
    }

    // חזית (+Z)
    if (z + 1 < CHANK_SIZE) {
        if (!has_block_at(blocks, x, y, z + 1))
            emit_quad(v_mmp, v_pmp, v_ppp, v_mpp);
    }
    else if (!world_has_block_at_locked(world, wx, wy, wz + 1)) {
        emit_quad(v_mmp, v_pmp, v_ppp, v_mpp);
    }

    // אחורה (-Z)
    if (z - 1 >= 0) {
        if (!has_block_at(blocks, x, y, z - 1))
            emit_quad(v_mmm, v_mpm, v_ppm, v_pmm);
    }
    else if (!world_has_block_at_locked(world, wx, wy, wz - 1)) {
        emit_quad(v_mmm, v_mpm, v_ppm, v_pmm);
    }

    // ימין (+X)
    if (x + 1 < CHANK_SIZE) {
        if (!has_block_at(blocks, x + 1, y, z))
            emit_quad(v_pmm, v_ppm, v_ppp, v_pmp);
    }
    else if (!world_has_block_at_locked(world, wx + 1, wy, wz)) {
        emit_quad(v_pmm, v_ppm, v_ppp, v_pmp);
    }

    // שמאל (-X)
    if (x - 1 >= 0) {
        if (!has_block_at(blocks, x - 1, y, z))
            emit_quad(v_mmm, v_mmp, v_mpp, v_mpm);
    }
    else if (!world_has_block_at_locked(world, wx - 1, wy, wz)) {
        emit_quad(v_mmm, v_mmp, v_mpp, v_mpm);
    }

    glPopMatrix();
}
