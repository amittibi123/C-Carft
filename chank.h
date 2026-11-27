#ifndef CHANK_H
#define CHANK_H

#include "block.h"
#include "list.h"

#define CHANK_SIZE 9

typedef struct {
    int startX;
    int startY;
    int startZ;
    Block blocks[CHANK_SIZE][CHANK_SIZE];
} Chank;

Chank chank_gen(List *world, int startX, int startY, int startZ, const int seed, const int scale, const float amplitude);

#endif
