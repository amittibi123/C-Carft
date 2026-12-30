#include "usableBlock.h"

UsableBlock usable_block_create(BlockType type, const char *name, int top, int side,
                                int front, int bottom, float health,
                                BlockAction (*use)(const UsableBlock *block))
{
    return (UsableBlock){
        .def = block_def_create(type, BLOCK_KIND_USABLE, name, SHAPE_CUBE,
                                top, side, front, bottom, TINT_NONE, health, true),
        .use = use
    };
}
