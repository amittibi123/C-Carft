#ifndef CHANK_H
#define CHANK_H

#include "block.h"
#include "list.h"
#include "config.h"

/**
 * @brief Stores chank data.
 */
typedef struct {
    /* start x. */
    int startX;
    /* start y. */
    int startY;
    /* start z. */
    int startZ;
    Block blocks[CHANK_SIZE][CHANK_SIZE][CHANK_HIGHT];
} Chank;

/**
 * @brief Chank gen.
 * @param world Parameter used by chank gen.
 * @param startX Parameter used by chank gen.
 * @param startY Parameter used by chank gen.
 * @param startZ Parameter used by chank gen.
 * @param seed Parameter used by chank gen.
 * @param scale Parameter used by chank gen.
 * @param amplitude Parameter used by chank gen.
 * @return The Chank result of the operation.
 */
Chank chank_gen(List *world, int startX, int startY, int startZ, const int seed, const int scale, const float amplitude);

#endif
