#include "structures.h"
#include "block.h"

#include <stdbool.h>

/* -------------------- Block Placement -------------------- */

/**
 * @brief Places a typed block in a chunk when the local coordinates are within chunk bounds.
 * @param chunk Chunk whose block array is modified; must point to a valid chunk.
 * @param x Local X coordinate within the chunk.
 * @param y Vertical block coordinate within the chunk's supported height.
 * @param z Local Z coordinate within the chunk.
 * @param type Block type to create at the requested position.
 * @return void. Does nothing when any coordinate is outside the chunk bounds.
 */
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

/**
 * @brief Generates a tree trunk and leaf canopy at the supplied local chunk position.
 * @param chunk Chunk receiving the tree blocks.
 * @param x Local X coordinate of the trunk.
 * @param y Base Y coordinate of the trunk.
 * @param z Local Z coordinate of the trunk.
 * @param hash Value used to choose a deterministic trunk height.
 * @return void. Places log and leaf blocks through structure_set_block; out-of-bounds blocks are skipped.
 */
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