#include "plantBlock.h"

PlantBlock plant_block_create(BlockType type, const char *name, int tile)
{
    return (PlantBlock){
        .def = block_def_create(type, BLOCK_KIND_PLANT, name, SHAPE_CROSS,
                                tile, tile, tile, tile, TINT_NONE, 0.0f, false)
    };
}
