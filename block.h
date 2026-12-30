#ifndef BLOCK_H
#define BLOCK_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"
#include "frustum.h"

typedef struct World World;


/* -------------------- Block Types -------------------- */
/** Identifies a block material and its behavior. */

/* Append new types just before BLOCK_TYPE_COUNT so old values stay stable. */
typedef enum {
    BLOCK_AIR = 0,
    BLOCK_GRASS,
    BLOCK_DIRT,
    BLOCK_STONE,
    BLOCK_SAND,
    BLOCK_COBBLESTONE,
    BLOCK_GRAVEL,
    BLOCK_LIGHT_STONE,
    BLOCK_STONE_BRICKS,
    BLOCK_BRICKS,
    BLOCK_BRICKS_SOOTY,
    BLOCK_BRICKS_DARK,
    BLOCK_RED_ROCK,
    BLOCK_LIMESTONE,
    BLOCK_MARBLE,
    BLOCK_SANDSTONE,
    BLOCK_SANDSTONE_PALE,
    BLOCK_CRACKED_SAND,
    BLOCK_SNOW,
    BLOCK_ICE,
    BLOCK_FROST,
    BLOCK_OBSIDIAN,
    BLOCK_BLACKSTONE,
    BLOCK_MAGMA,
    BLOCK_GREEN_MARBLE,
    BLOCK_SPONGE,
    BLOCK_SNOWY_GRASS,
    BLOCK_GRAVESTONE,
    BLOCK_GREEN_ORE,
    BLOCK_IRON_ORE,
    BLOCK_COAL_ORE,
    BLOCK_COPPER_ORE,
    BLOCK_SILVER_ORE,
    BLOCK_BLUE_ORE,
    BLOCK_WATER,
    BLOCK_LAVA,
    BLOCK_LOG,
    BLOCK_DARK_LOG,
    BLOCK_SPECKLED_LOG,
    BLOCK_BIRCH_LOG,
    BLOCK_PLANKS,
    BLOCK_PALE_PLANKS,
    BLOCK_WOOD_PANEL,
    BLOCK_DARK_WOOD,
    BLOCK_LATTICE,
    BLOCK_CRATE,
    BLOCK_CHEST,
    BLOCK_CABINET,
    BLOCK_BARREL,
    BLOCK_WHITE_BLOCK,
    BLOCK_WHITE_TILES,
    BLOCK_GLOW,
    BLOCK_STEEL,
    BLOCK_COPPER,
    BLOCK_METAL_TILES,
    BLOCK_BRONZE_TILES,
    BLOCK_METAL_PLATE,
    BLOCK_GRILLE,
    BLOCK_HAZARD,
    BLOCK_CACTUS,
    BLOCK_PUMPKIN,
    BLOCK_LANTERN_PUMPKIN,
    BLOCK_CAMERA,
    BLOCK_STEREO,
    BLOCK_DISPLAY,
    BLOCK_CLOCK,
    BLOCK_PHONE,
    BLOCK_SPEAKER,
    BLOCK_LAMP_OFF,
    BLOCK_LAMP_ON,
    BLOCK_LAMP_PANEL,
    BLOCK_WIRE_ONE,
    BLOCK_WIRE_TWO,
    BLOCK_GATE_AND,
    BLOCK_GATE_OR,
    BLOCK_GATE_NOT,
    BLOCK_GATE_XOR,
    BLOCK_FLIPFLOP_D,
    BLOCK_FLIPFLOP_SR,
    BLOCK_DAC,
    BLOCK_ADC,
    BLOCK_RANDOM,
    BLOCK_COUNTER,
    BLOCK_SENSOR,
    BLOCK_BUTTON_METAL,
    BLOCK_BUTTON_WOOD,
    BLOCK_BUTTON_STONE,
    BLOCK_SLOT,
    BLOCK_SOCKET,
    BLOCK_PIN,
    BLOCK_INDICATOR,
    BLOCK_SWITCH,
    BLOCK_LEAVES,
    BLOCK_PINE_LEAVES,
    BLOCK_BUSHY_LEAVES,
    BLOCK_GLASS,
    BLOCK_IRON_BARS,
    BLOCK_VERTICAL_BARS,
    BLOCK_SPROUT,
    BLOCK_RED_FLOWER,
    BLOCK_PURPLE_FLOWER,
    BLOCK_BELL_FLOWER,
    BLOCK_VINE,
    BLOCK_BUD,
    BLOCK_WHITE_FLOWER,
    BLOCK_DRY_BUSH,
    BLOCK_SAPLING,
    BLOCK_DEAD_BUSH,
    BLOCK_BIRCH_SAPLING,
    BLOCK_PINE_SAPLING,
    BLOCK_WHEAT_0,
    BLOCK_WHEAT_1,
    BLOCK_WHEAT_2,
    BLOCK_WHEAT_3,
    BLOCK_WHEAT_4,
    BLOCK_WHEAT_5,
    BLOCK_WHEAT_6,
    BLOCK_WHEAT_7,
    BLOCK_CURL_CROP_0,
    BLOCK_CURL_CROP_1,
    BLOCK_CURL_CROP_2,
    BLOCK_CURL_CROP_3,
    BLOCK_CRAFTING_TABLE,

    BLOCK_TYPE_COUNT
} BlockType;


/* -------------------- Block -------------------- */

/**
 * @brief Stores a block's world position, dimensions, appearance, material, and durability.
 */
typedef struct {
    int x; /**< Block center X coordinate in world space. */
    int y; /**< Block center Y coordinate in world space. */
    int z; /**< Block center Z coordinate in world space. */

    float size; /**< Length of each block edge. */

    float colorRed; /**< Red color component. */
    float colorGreen; /**< Green color component. */
    float colorBlue; /**< Blue color component. */

    BlockType type; /**< Material and behavior identifier. */

    float durability; /**< Remaining durability value. */

} Block;


/* -------------------- Block Faces -------------------- */

enum {
    FACE_NONE   = 0,

    FACE_RIGHT  = 1 << 0,
    FACE_LEFT   = 1 << 1,

    FACE_TOP    = 1 << 2,
    FACE_BOTTOM = 1 << 3,

    FACE_FRONT  = 1 << 4,
    FACE_BACK   = 1 << 5
};


/* -------------------- Block Creation -------------------- */

/**
 * @brief Block Create.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param size Size input used by this function.
 * @param colorRed ColorRed input used by this function.
 * @param colorGreen ColorGreen input used by this function.
 * @param colorBlue ColorBlue input used by this function.
 * @return Block result.
 */
Block block_create(
    int x,
    int y,
    int z,
    float size,
    float colorRed,
    float colorGreen,
    float colorBlue
);


/**
 * @brief Block Create Typed.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param size Size input used by this function.
 * @param type Type input used by this function.
 * @return Block result.
 */
Block block_create_typed(
    int x,
    int y,
    int z,
    float size,
    BlockType type
);


/* -------------------- Type Queries -------------------- */

/* False for air, water, lava and plants. Use this for player collision. */
/**
 * @brief Block Type Is Collidable.
 * @param type Type input used by this function.
 * @return bool result.
 */
bool block_type_is_collidable(BlockType type);

/* How much damage it takes to break this block. */
/**
 * @brief Block Type Health.
 * @param type Type input used by this function.
 * @return float result.
 */
float block_type_health(BlockType type);

/** @brief Returns the readable name of a block type.
 * @param type Block type to query.
 * @return Pointer to the static name string.
 */
const char *block_type_name(BlockType type);


/* -------------------- Item Rendering -------------------- */

/* Atlas tile and color tint used for the inventory icon. */
/**
 * @brief Block Get Icon Info.
 * @param type Type input used by this function.
 * @param tile Tile input used by this function.
 * @param tint Tint input used by this function.
 * @return void.
 */
void block_get_icon_info(BlockType type, int *tile, float tint[3]);

/* Textured block centered on the origin, for dropped items. */
/**
 * @brief Block Draw Item.
 * @param type Type input used by this function.
 * @param size Size input used by this function.
 * @return void.
 */
void block_draw_item(BlockType type, float size);


/* -------------------- Rendering -------------------- */

/**
 * @brief Block Get Visible Faces.
 * @param world World input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param frustum Frustum input used by this function.
 * @return uint8_t result.
 */
uint8_t block_get_visible_faces(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z,
    const Frustum *frustum
);


/**
 * @brief Block Drew.
 * @param world World input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param frustum Frustum input used by this function.
 * @return void.
 */
void block_drew(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    int x,
    int y,
    int z,
    const Frustum *frustum
);


/* -------------------- Batch Rendering -------------------- */

/**
 * @brief Block Draw Begin.
 * @return void.
 */
void block_draw_begin(void);

/**
 * @brief Block Draw End.
 * @return void.
 */
void block_draw_end(void);


/* -------------------- Statistics -------------------- */

/**
 * @brief Block Get Drawn Faces.
 * @return int result.
 */
int block_get_drawn_faces(void);

/**
 * @brief Block Reset Drawn Faces.
 * @return void.
 */
void block_reset_drawn_faces(void);

#endif
