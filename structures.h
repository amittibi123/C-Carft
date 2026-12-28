#ifndef STRUCTURES_H
#define STRUCTURES_H

#include "chank.h"

/**
 * @brief Identifies the procedural structure type requested from structure_generate.
 */
typedef enum {
    STRUCTURE_TREE,   /* A tree consisting of a log trunk and leaf canopy. */
    STRUCTURE_AMOUNT  /* Number of defined structure types; not a structure itself. */
} StructureType;

/**
 * @brief Generates the requested structure in a chunk.
 * @param chunk Destination chunk; if NULL, no structure is generated.
 * @param type Structure type to generate.
 * @param x Local X coordinate of the structure origin.
 * @param y Vertical coordinate of the structure origin.
 * @param z Local Z coordinate of the structure origin.
 * @param hash Deterministic value used by structure generation variants.
 * @return void. Currently dispatches tree generation for STRUCTURE_TREE and ignores unsupported types.
 */
void structure_generate(
    Chank *chunk,
    StructureType type,
    int x,
    int y,
    int z,
    unsigned int hash
);

#endif