#ifndef STRUCTURES_H
#define STRUCTURES_H

#include "chank.h"

typedef enum {
    STRUCTURE_TREE,
    STRUCTURE_AMOUNT
} StructureType;

void structure_generate(
    Chank *chunk,
    StructureType type,
    int x,
    int y,
    int z,
    unsigned int hash
);

#endif