#ifndef BLOCK_H
#define BLOCK_H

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

#include "chank.h"
#include "config.h"

Block block_create(int x, int y, int z, float size, float colorRed, float colorGreen, float colorBlue);
void block_drew(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z
);
int block_get_drawn_faces(void);
void block_reset_drawn_faces(void);

#endif
