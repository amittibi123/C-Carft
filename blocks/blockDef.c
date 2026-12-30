#include "blockDef.h"

BlockDef block_def_create(
    BlockType type,
    BlockKind kind,
    const char *name,
    BlockShape shape,
    int top,
    int side,
    int front,
    int bottom,
    BlockTint tint,
    float health,
    bool collidable
)
{
    return (BlockDef){
        .base = block_create_typed(0, 0, 0, 1.0f, type),
        .kind = kind,
        .name = name,
        .shape = shape,
        .top = top,
        .side = side,
        .front = front,
        .bottom = bottom,
        .tint = tint,
        .health = health,
        .collidable = collidable
    };
}
