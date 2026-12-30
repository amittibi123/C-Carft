#include "liquidBlock.h"

LiquidBlock liquid_block_create(BlockType type, const char *name, int tile)
{
    return (LiquidBlock){
        .def = block_def_create(type, BLOCK_KIND_LIQUID, name, SHAPE_CUBE,
                                tile, tile, tile, tile, TINT_NONE, 0.0f, false)
    };
}
