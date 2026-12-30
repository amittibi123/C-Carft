#include "fullBlock.h"

FullBlock full_block_create(BlockType type, const char *name, int top, int side,
                            int front, int bottom, BlockTint tint, float health)
{
    return (FullBlock){
        .def = block_def_create(type, BLOCK_KIND_FULL, name, SHAPE_CUBE,
                                top, side, front, bottom, tint, health, true)
    };
}

FullBlock full_block_create_cutout(BlockType type, const char *name, int top, int side,
                                   int front, int bottom, BlockTint tint, float health)
{
    FullBlock block = full_block_create(type, name, top, side, front, bottom, tint, health);
    block.def.shape = SHAPE_CUTOUT;
    return block;
}
