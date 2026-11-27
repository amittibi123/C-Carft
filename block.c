#include "block.h"
#include <SDL2/SDL_opengl.h>

static int drawn_faces_count = 0;

void block_reset_drawn_faces(void) {
    drawn_faces_count = 0;
}

int block_get_drawn_faces(void) {
    return drawn_faces_count;
}

static void emit_quad(float v0[3], float v1[3], float v2[3], float v3[3]) {
    glBegin(GL_QUADS);
        glVertex3fv(v0);
        glVertex3fv(v1);
        glVertex3fv(v2);
        glVertex3fv(v3);
    glEnd();
    drawn_faces_count++;
}

Block block_create(int x, int y, int z, float size, float colorRed, float colorGreen, float colorBlue) {
    Block b = {x, y, z, size, colorRed, colorGreen, colorBlue};
    return b;
}

void block_drew(const Block blocks[][CHANK_SIZE], int x, int z) {
    if (!blocks) return;

    const Block block = blocks[x][z];
    float h = block.size * 0.5f;

    float v_ppp[3] = { h,  h,  h};
    float v_ppm[3] = { h,  h, -h};
    float v_pmp[3] = { h, -h,  h};
    float v_pmm[3] = { h, -h, -h};
    float v_mpp[3] = {-h,  h,  h};
    float v_mpm[3] = {-h,  h, -h};
    float v_mmp[3] = {-h, -h,  h};
    float v_mmm[3] = {-h, -h, -h};

    glPushMatrix();
    glTranslatef((float)block.x, (float)block.y, (float)block.z);
    glColor3f(block.colorRed, block.colorGreen, block.colorBlue);

    // למעלה (+Y)
    emit_quad(v_mpp, v_ppp, v_ppm, v_mpm);

    // חזית (+Z) - מציירים אם בשפה או אם השכן נמוך יותר
    if (z + 1 >= CHANK_SIZE || blocks[x][z + 1].y < block.y) {
        emit_quad(v_mmp, v_pmp, v_ppp, v_mpp);
    }

    // אחורה (-Z)
    if (z - 1 < 0 || blocks[x][z - 1].y < block.y) {
        emit_quad(v_mmm, v_mpm, v_ppm, v_pmm);
    }

    // ימין (+X)
    if (x + 1 >= CHANK_SIZE || blocks[x + 1][z].y < block.y) {
        emit_quad(v_pmm, v_ppm, v_ppp, v_pmp);
    }

    // שמאל (-X)
    if (x - 1 < 0 || blocks[x - 1][z].y < block.y) {
        emit_quad(v_mmm, v_mmp, v_mpp, v_mpm);
    }

    glPopMatrix();
}
