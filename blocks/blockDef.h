#ifndef BLOCK_DEF_H
#define BLOCK_DEF_H

#include "block.h"

#include <stdbool.h>

/*
 * Inheritance:
 *
 *   Block -> BlockDef -> FullBlock
 *                     -> PlantBlock
 *                     -> LiquidBlock
 *                     -> UsableBlock -> CraftingTable
 *
 * The parent is always the FIRST field, so a pointer to the child
 * is also a valid pointer to the parent.
 *
 * World cells stay plain Block values. There is one BlockDef per BlockType.
 */

/** How a block is drawn and how it hides neighbor faces. */
typedef enum {
    SHAPE_NONE = 0, /**< Not drawn. */
    SHAPE_CUBE,     /**< Opaque cube that hides neighbor faces. */
    SHAPE_CUTOUT,   /**< Cube with transparent pixels. */
    SHAPE_CROSS     /**< Two diagonal quads, used by plants. */
} BlockShape;

/** Color tint applied to a block's atlas tiles. */
typedef enum {
    TINT_NONE = 0, /**< No tint. */
    TINT_GRASS,    /**< Top face only; the tile is grayscale. */
    TINT_LEAVES    /**< All faces tinted as leaves. */
} BlockTint;

/** Identifies the subclass of a BlockDef, so it can be downcast safely. */
typedef enum {
    BLOCK_KIND_AIR = 0, /**< Plain BlockDef for air. */
    BLOCK_KIND_FULL,    /**< FullBlock. */
    BLOCK_KIND_PLANT,   /**< PlantBlock. */
    BLOCK_KIND_LIQUID,  /**< LiquidBlock. */
    BLOCK_KIND_USABLE   /**< UsableBlock or one of its subclasses. */
} BlockKind;

/** Properties shared by every block of one type. */
typedef struct {
    Block base;       /**< Base block holding the type; must remain the first field. */
    BlockKind kind;   /**< Subclass of this definition. */
    const char *name; /**< Readable name of the block type. */
    BlockShape shape; /**< Drawing shape. */

    int top;          /**< Atlas tile of the top face (row * 16 + column). */
    int side;         /**< Atlas tile of the side and back faces. */
    int front;        /**< Atlas tile of the front face. */
    int bottom;       /**< Atlas tile of the bottom face. */

    BlockTint tint;   /**< Color tint of the tiles. */
    float health;     /**< Damage needed to break the block; zero breaks at once. */
    bool collidable;  /**< Whether the player collides with the block. */
} BlockDef;

/**
 * @brief Constructor of the parent class of all block definitions.
 * @param type Block type being defined.
 * @param kind Subclass being constructed.
 * @param name Readable name; the string must outlive the definition.
 * @param shape Drawing shape.
 * @param top Atlas tile of the top face.
 * @param side Atlas tile of the side faces.
 * @param front Atlas tile of the front face.
 * @param bottom Atlas tile of the bottom face.
 * @param tint Color tint.
 * @param health Damage needed to break the block.
 * @param collidable Whether the player collides with the block.
 * @return The initialized definition.
 */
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
);

#endif
