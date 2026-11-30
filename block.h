#ifndef BLOCK_H
#define BLOCK_H

#include <stdint.h>

#include "config.h"
#include "frustum.h"

typedef struct World World;

typedef struct {
    int x;
    int y;
    int z;

    float size;

    float colorRed;
    float colorGreen;
    float colorBlue;
} Block;

/*
 * Each bit represents one block face.
 */

enum {
    FACE_NONE   = 0,

    FACE_RIGHT  = 1 << 0,
    FACE_LEFT   = 1 << 1,

    FACE_TOP    = 1 << 2,
    FACE_BOTTOM = 1 << 3,

    FACE_FRONT  = 1 << 4,
    FACE_BACK   = 1 << 5
};

Block block_create(
    int x,
    int y,
    int z,
    float size,
    float colorRed,
    float colorGreen,
    float colorBlue
);

uint8_t block_get_visible_faces(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z,
    const Frustum *frustum
);

void block_drew(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z,
    const Frustum *frustum
);

int block_get_drawn_faces(void);

void block_reset_drawn_faces(void);

#endif
