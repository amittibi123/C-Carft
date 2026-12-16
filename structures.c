#include "structures.h"
#include "block.h"

#include <stdbool.h>

/* -------------------- Block Placement -------------------- */

static void structure_set_block(
    Chank *chunk,
    int x,
    int y,
    int z,
    BlockType type
) {
    if (x < 0 || x >= CHANK_SIZE ||
        z < 0 || z >= CHANK_SIZE ||
        y < 0 || y >= CHANK_HIGHT)
        return;

    chunk->blocks[x][z][y] = block_create_typed(
        chunk->startX + x,
        y,
        chunk->startZ + z,
        1.0f,
        type
    );
}


/* -------------------- Tree -------------------- */

static void generate_tree(
    Chank *chunk,
    int x,
    int y,
    int z,
    unsigned int hash
) {
    int height = 4 + (hash % 3);

    // Trunk
    for (int i = 0; i < height; i++) {
        structure_set_block(
            chunk, x, y + i, z, BLOCK_LOG
        );
    }

    // Leaves
    int top = y + height;

    for (int dy = -2; dy <= 1; dy++) {
        int radius = (dy == 1) ? 1 : 2;

        for (int dx = -radius; dx <= radius; dx++) {
            for (int dz = -radius; dz <= radius; dz++) {

                if (dx == 0 && dz == 0 && dy < 0)
                    continue;

                structure_set_block(
                    chunk,
                    x + dx,
                    top + dy,
                    z + dz,
                    BLOCK_LEAVES
                );
            }
        }
    }

    structure_set_block(
        chunk, x, top + 2, z, BLOCK_LEAVES
    );
}


/* -------------------- Structure Dispatcher -------------------- */

void structure_generate(
    Chank *chunk,
    StructureType type,
    int x,
    int y,
    int z,
    unsigned int hash
) {
    if (!chunk)
        return;

    switch (type) {
        case STRUCTURE_TREE:
            generate_tree(chunk, x, y, z, hash);
            break;

        default:
            break;
    }
}