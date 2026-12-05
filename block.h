#ifndef BLOCK_H
#define BLOCK_H

#include <stdint.h>

#include "config.h"
#include "frustum.h"

typedef struct World World;


/* -------------------- Block Types -------------------- */

typedef enum {
    BLOCK_AIR = 0,
    BLOCK_GRASS,
    BLOCK_DIRT,
    BLOCK_STONE,
    BLOCK_SAND
} BlockType;


/* -------------------- Block -------------------- */

typedef struct {
    int x;
    int y;
    int z;

    float size;

    float colorRed;
    float colorGreen;
    float colorBlue;

    BlockType type;

} Block;


/* -------------------- Block Faces -------------------- */

enum {
    FACE_NONE   = 0,

    FACE_RIGHT  = 1 << 0,
    FACE_LEFT   = 1 << 1,

    FACE_TOP    = 1 << 2,
    FACE_BOTTOM = 1 << 3,

    FACE_FRONT  = 1 << 4,
    FACE_BACK   = 1 << 5
};


/* -------------------- Block Creation -------------------- */

Block block_create(
    int x,
    int y,
    int z,
    float size,
    float colorRed,
    float colorGreen,
    float colorBlue
);


Block block_create_typed(
    int x,
    int y,
    int z,
    float size,
    BlockType type
);


/* -------------------- Rendering -------------------- */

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


/* -------------------- Batch Rendering -------------------- */

void block_draw_begin(void);

void block_draw_end(void);


/* -------------------- Statistics -------------------- */

int block_get_drawn_faces(void);

void block_reset_drawn_faces(void);

#endif
