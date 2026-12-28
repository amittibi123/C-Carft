#include "block.h"
#include "chank.h"
#include "textures.h"
#include "world.h"

#include <SDL2/SDL_opengl.h>

#include <stdbool.h>
#include <stdint.h>


/* -------------------- Constants -------------------- */

#define ATLAS_TILE_SIZE 64
#define ATLAS_TILES_PER_ROW 16
#define ATLAS_TILE_COUNT (ATLAS_TILES_PER_ROW * ATLAS_TILES_PER_ROW)

#define ATLAS_SIZE (ATLAS_TILE_SIZE * ATLAS_TILES_PER_ROW)


/* -------------------- Statistics -------------------- */

static int drawn_faces_count = 0;


/* -------------------- Batch Rendering State -------------------- */

static bool batch_mode = false;
static bool batch_drawing = false;


/**
 * @brief Block Reset Drawn Faces.
 * @return void.
 */
void block_reset_drawn_faces(void)
{
    drawn_faces_count = 0;
}


/**
 * @brief Block Get Drawn Faces.
 * @return int result.
 */
int block_get_drawn_faces(void)
{
    return drawn_faces_count;
}


/* -------------------- Block Table -------------------- */

typedef enum {
    SHAPE_NONE = 0,
    SHAPE_CUBE,     /* opaque cube, hides neighbor faces      */
    SHAPE_CUTOUT,   /* cube with transparent pixels           */
    SHAPE_CROSS     /* two diagonal quads (plants)            */
} BlockShape;


typedef enum {
    TINT_NONE = 0,
    TINT_GRASS,     /* top face only: the tile is grayscale   */
    TINT_LEAVES
} BlockTint;


typedef struct {
    const char *name;
    BlockShape shape;

    /* Tile index = row * 16 + column, counted from the top left. */
    int top;
    int side;
    int front;
    int bottom;

    BlockTint tint;
} BlockInfo;


static const BlockInfo block_info[BLOCK_TYPE_COUNT] = {
    [BLOCK_AIR] = { "AIR", SHAPE_NONE, -1, -1, -1, -1, TINT_NONE },
    [BLOCK_GRASS] = { "GRASS", SHAPE_CUBE, 0, 3, 3, 2, TINT_GRASS },
    [BLOCK_DIRT] = { "DIRT", SHAPE_CUBE, 2, 2, 2, 2, TINT_NONE },
    [BLOCK_STONE] = { "STONE", SHAPE_CUBE, 1, 1, 1, 1, TINT_NONE },
    [BLOCK_SAND] = { "SAND", SHAPE_CUBE, 18, 18, 18, 18, TINT_NONE },
    [BLOCK_COBBLESTONE] = { "COBBLESTONE", SHAPE_CUBE, 16, 16, 16, 16, TINT_NONE },
    [BLOCK_GRAVEL] = { "GRAVEL", SHAPE_CUBE, 19, 19, 19, 19, TINT_NONE },
    [BLOCK_LIGHT_STONE] = { "LIGHT_STONE", SHAPE_CUBE, 24, 24, 24, 24, TINT_NONE },
    [BLOCK_STONE_BRICKS] = { "STONE_BRICKS", SHAPE_CUBE, 54, 54, 54, 54, TINT_NONE },
    [BLOCK_BRICKS] = { "BRICKS", SHAPE_CUBE, 44, 44, 44, 44, TINT_NONE },
    [BLOCK_BRICKS_SOOTY] = { "BRICKS_SOOTY", SHAPE_CUBE, 45, 45, 45, 45, TINT_NONE },
    [BLOCK_BRICKS_DARK] = { "BRICKS_DARK", SHAPE_CUBE, 70, 70, 70, 70, TINT_NONE },
    [BLOCK_RED_ROCK] = { "RED_ROCK", SHAPE_CUBE, 8, 8, 8, 8, TINT_NONE },
    [BLOCK_LIMESTONE] = { "LIMESTONE", SHAPE_CUBE, 5, 5, 5, 5, TINT_NONE },
    [BLOCK_MARBLE] = { "MARBLE", SHAPE_CUBE, 7, 7, 7, 7, TINT_NONE },
    [BLOCK_SANDSTONE] = { "SANDSTONE", SHAPE_CUBE, 35, 35, 35, 35, TINT_NONE },
    [BLOCK_SANDSTONE_PALE] = { "SANDSTONE_PALE", SHAPE_CUBE, 176, 176, 176, 176, TINT_NONE },
    [BLOCK_CRACKED_SAND] = { "CRACKED_SAND", SHAPE_CUBE, 192, 192, 192, 192, TINT_NONE },
    [BLOCK_SNOW] = { "SNOW", SHAPE_CUBE, 66, 66, 66, 66, TINT_NONE },
    [BLOCK_ICE] = { "ICE", SHAPE_CUBE, 65, 65, 65, 65, TINT_NONE },
    [BLOCK_FROST] = { "FROST", SHAPE_CUBE, 182, 182, 182, 182, TINT_NONE },
    [BLOCK_OBSIDIAN] = { "OBSIDIAN", SHAPE_CUBE, 62, 62, 62, 62, TINT_NONE },
    [BLOCK_BLACKSTONE] = { "BLACKSTONE", SHAPE_CUBE, 6, 6, 6, 6, TINT_NONE },
    [BLOCK_MAGMA] = { "MAGMA", SHAPE_CUBE, 17, 17, 17, 17, TINT_NONE },
    [BLOCK_GREEN_MARBLE] = { "GREEN_MARBLE", SHAPE_CUBE, 179, 179, 179, 179, TINT_NONE },
    [BLOCK_SPONGE] = { "SPONGE", SHAPE_CUBE, 148, 148, 148, 148, TINT_NONE },
    [BLOCK_SNOWY_GRASS] = { "SNOWY_GRASS", SHAPE_CUBE, 66, 68, 68, 2, TINT_NONE },
    [BLOCK_GRAVESTONE] = { "GRAVESTONE", SHAPE_CUBE, 1, 1, 41, 1, TINT_NONE },
    [BLOCK_GREEN_ORE] = { "GREEN_ORE", SHAPE_CUBE, 32, 32, 32, 32, TINT_NONE },
    [BLOCK_IRON_ORE] = { "IRON_ORE", SHAPE_CUBE, 33, 33, 33, 33, TINT_NONE },
    [BLOCK_COAL_ORE] = { "COAL_ORE", SHAPE_CUBE, 34, 34, 34, 34, TINT_NONE },
    [BLOCK_COPPER_ORE] = { "COPPER_ORE", SHAPE_CUBE, 36, 36, 36, 36, TINT_NONE },
    [BLOCK_SILVER_ORE] = { "SILVER_ORE", SHAPE_CUBE, 48, 48, 48, 48, TINT_NONE },
    [BLOCK_BLUE_ORE] = { "BLUE_ORE", SHAPE_CUBE, 49, 49, 49, 49, TINT_NONE },
    [BLOCK_WATER] = { "WATER", SHAPE_CUBE, 172, 172, 172, 172, TINT_NONE },
    [BLOCK_LAVA] = { "LAVA", SHAPE_CUBE, 124, 124, 124, 124, TINT_NONE },
    [BLOCK_LOG] = { "LOG", SHAPE_CUBE, 21, 20, 20, 21, TINT_NONE },
    [BLOCK_DARK_LOG] = { "DARK_LOG", SHAPE_CUBE, 21, 37, 37, 21, TINT_NONE },
    [BLOCK_SPECKLED_LOG] = { "SPECKLED_LOG", SHAPE_CUBE, 21, 53, 53, 21, TINT_NONE },
    [BLOCK_BIRCH_LOG] = { "BIRCH_LOG", SHAPE_CUBE, 21, 117, 117, 21, TINT_NONE },
    [BLOCK_PLANKS] = { "PLANKS", SHAPE_CUBE, 4, 4, 4, 4, TINT_NONE },
    [BLOCK_PALE_PLANKS] = { "PALE_PLANKS", SHAPE_CUBE, 23, 23, 23, 23, TINT_NONE },
    [BLOCK_WOOD_PANEL] = { "WOOD_PANEL", SHAPE_CUBE, 47, 47, 47, 47, TINT_NONE },
    [BLOCK_DARK_WOOD] = { "DARK_WOOD", SHAPE_CUBE, 116, 116, 116, 116, TINT_NONE },
    [BLOCK_LATTICE] = { "LATTICE", SHAPE_CUBE, 212, 212, 212, 212, TINT_NONE },
    [BLOCK_CRATE] = { "CRATE", SHAPE_CUBE, 43, 43, 43, 43, TINT_NONE },
    [BLOCK_CHEST] = { "CHEST", SHAPE_CUBE, 42, 26, 27, 42, TINT_NONE },
    [BLOCK_CABINET] = { "CABINET", SHAPE_CUBE, 42, 42, 115, 42, TINT_NONE },
    [BLOCK_BARREL] = { "BARREL", SHAPE_CUBE, 21, 61, 61, 21, TINT_NONE },
    [BLOCK_WHITE_BLOCK] = { "WHITE_BLOCK", SHAPE_CUBE, 40, 40, 40, 40, TINT_NONE },
    [BLOCK_WHITE_TILES] = { "WHITE_TILES", SHAPE_CUBE, 39, 39, 39, 39, TINT_NONE },
    [BLOCK_GLOW] = { "GLOW", SHAPE_CUBE, 31, 31, 31, 31, TINT_NONE },
    [BLOCK_STEEL] = { "STEEL", SHAPE_CUBE, 63, 63, 63, 63, TINT_NONE },
    [BLOCK_COPPER] = { "COPPER", SHAPE_CUBE, 129, 129, 129, 129, TINT_NONE },
    [BLOCK_METAL_TILES] = { "METAL_TILES", SHAPE_CUBE, 180, 180, 180, 180, TINT_NONE },
    [BLOCK_BRONZE_TILES] = { "BRONZE_TILES", SHAPE_CUBE, 181, 181, 181, 181, TINT_NONE },
    [BLOCK_METAL_PLATE] = { "METAL_PLATE", SHAPE_CUBE, 163, 163, 163, 163, TINT_NONE },
    [BLOCK_GRILLE] = { "GRILLE", SHAPE_CUBE, 118, 118, 118, 118, TINT_NONE },
    [BLOCK_HAZARD] = { "HAZARD", SHAPE_CUBE, 183, 183, 183, 183, TINT_NONE },
    [BLOCK_CACTUS] = { "CACTUS", SHAPE_CUTOUT, 101, 100, 100, 101, TINT_NONE },
    [BLOCK_PUMPKIN] = { "PUMPKIN", SHAPE_CUTOUT, 102, 102, 102, 102, TINT_NONE },
    [BLOCK_LANTERN_PUMPKIN] = { "LANTERN_PUMPKIN", SHAPE_CUTOUT, 102, 102, 103, 102, TINT_NONE },
    [BLOCK_CAMERA] = { "CAMERA", SHAPE_CUBE, 129, 129, 119, 129, TINT_NONE },
    [BLOCK_STEREO] = { "STEREO", SHAPE_CUBE, 23, 23, 185, 23, TINT_NONE },
    [BLOCK_DISPLAY] = { "DISPLAY", SHAPE_CUBE, 129, 129, 201, 129, TINT_NONE },
    [BLOCK_CLOCK] = { "CLOCK", SHAPE_CUBE, 129, 129, 233, 129, TINT_NONE },
    [BLOCK_PHONE] = { "PHONE", SHAPE_CUBE, 129, 129, 122, 129, TINT_NONE },
    [BLOCK_SPEAKER] = { "SPEAKER", SHAPE_CUBE, 129, 129, 232, 129, TINT_NONE },
    [BLOCK_LAMP_OFF] = { "LAMP_OFF", SHAPE_CUBE, 134, 129, 129, 129, TINT_NONE },
    [BLOCK_LAMP_ON] = { "LAMP_ON", SHAPE_CUBE, 135, 129, 129, 129, TINT_NONE },
    [BLOCK_LAMP_PANEL] = { "LAMP_PANEL", SHAPE_CUBE, 169, 129, 129, 129, TINT_NONE },
    [BLOCK_WIRE_ONE] = { "WIRE_ONE", SHAPE_CUBE, 120, 129, 129, 129, TINT_NONE },
    [BLOCK_WIRE_TWO] = { "WIRE_TWO", SHAPE_CUBE, 121, 129, 129, 129, TINT_NONE },
    [BLOCK_GATE_AND] = { "GATE_AND", SHAPE_CUBE, 133, 129, 129, 129, TINT_NONE },
    [BLOCK_GATE_OR] = { "GATE_OR", SHAPE_CUBE, 149, 129, 129, 129, TINT_NONE },
    [BLOCK_GATE_NOT] = { "GATE_NOT", SHAPE_CUBE, 150, 129, 129, 129, TINT_NONE },
    [BLOCK_GATE_XOR] = { "GATE_XOR", SHAPE_CUBE, 200, 129, 129, 129, TINT_NONE },
    [BLOCK_FLIPFLOP_D] = { "FLIPFLOP_D", SHAPE_CUBE, 166, 129, 129, 129, TINT_NONE },
    [BLOCK_FLIPFLOP_SR] = { "FLIPFLOP_SR", SHAPE_CUBE, 167, 129, 129, 129, TINT_NONE },
    [BLOCK_DAC] = { "DAC", SHAPE_CUBE, 137, 129, 129, 129, TINT_NONE },
    [BLOCK_ADC] = { "ADC", SHAPE_CUBE, 153, 129, 129, 129, TINT_NONE },
    [BLOCK_RANDOM] = { "RANDOM", SHAPE_CUBE, 199, 129, 129, 129, TINT_NONE },
    [BLOCK_COUNTER] = { "COUNTER", SHAPE_CUBE, 217, 129, 129, 129, TINT_NONE },
    [BLOCK_SENSOR] = { "SENSOR", SHAPE_CUBE, 136, 129, 129, 129, TINT_NONE },
    [BLOCK_BUTTON_METAL] = { "BUTTON_METAL", SHAPE_CUBE, 152, 129, 129, 129, TINT_NONE },
    [BLOCK_BUTTON_WOOD] = { "BUTTON_WOOD", SHAPE_CUBE, 168, 129, 129, 129, TINT_NONE },
    [BLOCK_BUTTON_STONE] = { "BUTTON_STONE", SHAPE_CUBE, 184, 129, 129, 129, TINT_NONE },
    [BLOCK_SLOT] = { "SLOT", SHAPE_CUBE, 151, 129, 129, 129, TINT_NONE },
    [BLOCK_SOCKET] = { "SOCKET", SHAPE_CUBE, 165, 129, 129, 129, TINT_NONE },
    [BLOCK_PIN] = { "PIN", SHAPE_CUBE, 216, 129, 129, 129, TINT_NONE },
    [BLOCK_INDICATOR] = { "INDICATOR", SHAPE_CUBE, 177, 129, 129, 129, TINT_NONE },
    [BLOCK_SWITCH] = { "SWITCH", SHAPE_CUBE, 178, 129, 129, 129, TINT_NONE },
    [BLOCK_LEAVES] = { "LEAVES", SHAPE_CUTOUT, 52, 52, 52, 52, TINT_LEAVES },
    [BLOCK_PINE_LEAVES] = { "PINE_LEAVES", SHAPE_CUTOUT, 22, 22, 22, 22, TINT_LEAVES },
    [BLOCK_BUSHY_LEAVES] = { "BUSHY_LEAVES", SHAPE_CUTOUT, 10, 10, 10, 10, TINT_LEAVES },
    [BLOCK_GLASS] = { "GLASS", SHAPE_CUTOUT, 67, 67, 67, 67, TINT_NONE },
    [BLOCK_IRON_BARS] = { "IRON_BARS", SHAPE_CUTOUT, 58, 58, 58, 58, TINT_NONE },
    [BLOCK_VERTICAL_BARS] = { "VERTICAL_BARS", SHAPE_CUTOUT, 114, 114, 114, 114, TINT_NONE },
    [BLOCK_SPROUT] = { "SPROUT", SHAPE_CROSS, 11, 11, 11, 11, TINT_NONE },
    [BLOCK_RED_FLOWER] = { "RED_FLOWER", SHAPE_CROSS, 12, 12, 12, 12, TINT_NONE },
    [BLOCK_PURPLE_FLOWER] = { "PURPLE_FLOWER", SHAPE_CROSS, 13, 13, 13, 13, TINT_NONE },
    [BLOCK_BELL_FLOWER] = { "BELL_FLOWER", SHAPE_CROSS, 14, 14, 14, 14, TINT_NONE },
    [BLOCK_VINE] = { "VINE", SHAPE_CROSS, 28, 28, 28, 28, TINT_NONE },
    [BLOCK_BUD] = { "BUD", SHAPE_CROSS, 29, 29, 29, 29, TINT_NONE },
    [BLOCK_WHITE_FLOWER] = { "WHITE_FLOWER", SHAPE_CROSS, 30, 30, 30, 30, TINT_NONE },
    [BLOCK_DRY_BUSH] = { "DRY_BUSH", SHAPE_CROSS, 55, 55, 55, 55, TINT_NONE },
    [BLOCK_SAPLING] = { "SAPLING", SHAPE_CROSS, 56, 56, 56, 56, TINT_NONE },
    [BLOCK_DEAD_BUSH] = { "DEAD_BUSH", SHAPE_CROSS, 71, 71, 71, 71, TINT_NONE },
    [BLOCK_BIRCH_SAPLING] = { "BIRCH_SAPLING", SHAPE_CROSS, 72, 72, 72, 72, TINT_NONE },
    [BLOCK_PINE_SAPLING] = { "PINE_SAPLING", SHAPE_CROSS, 73, 73, 73, 73, TINT_NONE },
    [BLOCK_WHEAT_0] = { "WHEAT_0", SHAPE_CROSS, 88, 88, 88, 88, TINT_NONE },
    [BLOCK_WHEAT_1] = { "WHEAT_1", SHAPE_CROSS, 89, 89, 89, 89, TINT_NONE },
    [BLOCK_WHEAT_2] = { "WHEAT_2", SHAPE_CROSS, 90, 90, 90, 90, TINT_NONE },
    [BLOCK_WHEAT_3] = { "WHEAT_3", SHAPE_CROSS, 91, 91, 91, 91, TINT_NONE },
    [BLOCK_WHEAT_4] = { "WHEAT_4", SHAPE_CROSS, 92, 92, 92, 92, TINT_NONE },
    [BLOCK_WHEAT_5] = { "WHEAT_5", SHAPE_CROSS, 93, 93, 93, 93, TINT_NONE },
    [BLOCK_WHEAT_6] = { "WHEAT_6", SHAPE_CROSS, 94, 94, 94, 94, TINT_NONE },
    [BLOCK_WHEAT_7] = { "WHEAT_7", SHAPE_CROSS, 95, 95, 95, 95, TINT_NONE },
    [BLOCK_CURL_CROP_0] = { "CURL_CROP_0", SHAPE_CROSS, 84, 84, 84, 84, TINT_NONE },
    [BLOCK_CURL_CROP_1] = { "CURL_CROP_1", SHAPE_CROSS, 85, 85, 85, 85, TINT_NONE },
    [BLOCK_CURL_CROP_2] = { "CURL_CROP_2", SHAPE_CROSS, 86, 86, 86, 86, TINT_NONE },
    [BLOCK_CURL_CROP_3] = { "CURL_CROP_3", SHAPE_CROSS, 87, 87, 87, 87, TINT_NONE },
};


/**
 * @brief Returns metadata for a block type, falling back to air for invalid values.
 * @param type Block type to look up.
 * @return Pointer to the matching static BlockInfo entry.
 */
static const BlockInfo *block_get_info(BlockType type)
{
    if ((int)type < 0 || type >= BLOCK_TYPE_COUNT)
        return &block_info[BLOCK_AIR];

    return &block_info[type];
}


/**
 * @brief Block Type Is Collidable.
 * @param type Type input used by this function.
 * @return bool result.
 */
bool block_type_is_collidable(BlockType type)
{
    BlockShape shape = block_get_info(type)->shape;

    return
        (shape == SHAPE_CUBE || shape == SHAPE_CUTOUT) &&
        type != BLOCK_WATER &&
        type != BLOCK_LAVA;
}


/**
 * @brief Returns the readable name of a block type.
 * @param type Block type to query.
 * @return Pointer to the static block-name string.
 */
const char *block_type_name(BlockType type)
{
    return block_get_info(type)->name;
}


/* -------------------- Block Health -------------------- */

/**
 * @brief Block Type Health.
 * @param type Type input used by this function.
 * @return float result.
 */
float block_type_health(BlockType type)
{
    /* Plants and liquids break at once */
    if (block_get_info(type)->shape == SHAPE_CROSS ||
        type == BLOCK_WATER || type == BLOCK_LAVA)
        return 0.0f;

    switch (type) {
    case BLOCK_LEAVES:
    case BLOCK_PINE_LEAVES:
    case BLOCK_BUSHY_LEAVES:
        return 1.5f;

    case BLOCK_GLASS:
    case BLOCK_SNOW:
        return 2.0f;

    case BLOCK_GRASS:
    case BLOCK_DIRT:
    case BLOCK_SAND:
    case BLOCK_GRAVEL:
    case BLOCK_SNOWY_GRASS:
        return 4.0f;

    case BLOCK_LOG:
    case BLOCK_DARK_LOG:
    case BLOCK_SPECKLED_LOG:
    case BLOCK_BIRCH_LOG:
    case BLOCK_PLANKS:
    case BLOCK_PALE_PLANKS:
    case BLOCK_WOOD_PANEL:
    case BLOCK_DARK_WOOD:
    case BLOCK_CRATE:
    case BLOCK_CHEST:
    case BLOCK_CABINET:
    case BLOCK_BARREL:
        return 10.0f;

    case BLOCK_STONE:
    case BLOCK_COBBLESTONE:
    case BLOCK_STONE_BRICKS:
    case BLOCK_BRICKS:
    case BLOCK_BRICKS_SOOTY:
    case BLOCK_BRICKS_DARK:
        return 15.0f;

    case BLOCK_GREEN_ORE:
    case BLOCK_IRON_ORE:
    case BLOCK_COAL_ORE:
    case BLOCK_COPPER_ORE:
    case BLOCK_SILVER_ORE:
    case BLOCK_BLUE_ORE:
    case BLOCK_STEEL:
        return 20.0f;

    case BLOCK_OBSIDIAN:
        return 60.0f;

    default:
        return 8.0f;
    }
}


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
)
{
    Block b = {
        .x = x,
        .y = y,
        .z = z,

        .size = size,

        .colorRed = colorRed,
        .colorGreen = colorGreen,
        .colorBlue = colorBlue,

        .type = BLOCK_DIRT,

        .durability = 5
    };

    return b;
}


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
)
{
    Block b = {
        .x = x,
        .y = y,
        .z = z,

        .size = size,

        .colorRed = 1.0f,
        .colorGreen = 1.0f,
        .colorBlue = 1.0f,

        .type = type
    };

    return b;
}


/* -------------------- Block Properties -------------------- */

/**
 * @brief Block Is Renderable.
 * @param block Block input used by this function.
 * @return static bool result.
 */
static bool block_is_renderable(const Block *block)
{
    return
        block &&
        block->size > 0.0f &&
        block_get_info(block->type)->shape != SHAPE_NONE;
}


/* -------------------- Neighbor Checking -------------------- */

/**
 * @brief Is Face Hidden.
 * @param world World input used by this function.
 * @param type Type input used by this function.
 * @param x X input used by this function.
 * @param y Y input used by this function.
 * @param z Z input used by this function.
 * @param wx Wx input used by this function.
 * @param wy Wy input used by this function.
 * @param wz Wz input used by this function.
 * @return static bool result.
 */
static bool is_face_hidden(
    const World *world,
    const Block blocks[][CHANK_SIZE][CHANK_HIGHT],
    BlockType type,
    int x,
    int y,
    int z,
    int wx,
    int wy,
    int wz
)
{
    const Block *neighbor;

    if (
        x >= 0 && x < CHANK_SIZE &&
        z >= 0 && z < CHANK_SIZE &&
        y >= 0 && y < CHANK_HIGHT
    ) {
        neighbor = &blocks[x][z][y];
    } else {
        neighbor = world_get_block_at_locked(
            (World *)world,
            wx,
            wy,
            wz
        );
    }

    if (!block_is_renderable(neighbor))
        return false;

    BlockShape shape = block_get_info(neighbor->type)->shape;

    if (shape == SHAPE_CUBE) {

        /* Water and lava must not hide each other's solid neighbors. */
        if (neighbor->type == BLOCK_WATER || neighbor->type == BLOCK_LAVA)
            return neighbor->type == type;

        return true;
    }

    /* Glass next to glass, leaves next to leaves, etc. */
    return shape == SHAPE_CUTOUT && neighbor->type == type;
}


/* -------------------- Visible Faces -------------------- */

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
)
{
    if (!world || !blocks || !frustum)
        return FACE_NONE;

    if (
        x < 0 || x >= CHANK_SIZE ||
        z < 0 || z >= CHANK_SIZE ||
        y < 0 || y >= CHANK_HIGHT
    ) {
        return FACE_NONE;
    }


    const Block *b = &blocks[x][z][y];

    if (!block_is_renderable(b))
        return FACE_NONE;


    /* -------------------- Block Boundaries -------------------- */

    float h = b->size * 0.5f;

    float min_x = b->x - h;
    float max_x = b->x + h;

    float min_y = b->y - h;
    float max_y = b->y + h;

    float min_z = b->z - h;
    float max_z = b->z + h;


    /* -------------------- Frustum Culling -------------------- */

    if (!frustum_box_visible(
        frustum,
        min_x, min_y, min_z,
        max_x, max_y, max_z
    )) {
        return FACE_NONE;
    }


    uint8_t faces = FACE_NONE;


    /* -------------------- Right (+X) -------------------- */

    if (
        frustum->cam_x > max_x &&
        !is_face_hidden(
            world, blocks, b->type,
            x + 1, y, z,
            b->x + 1, b->y, b->z
        )
    ) {
        faces |= FACE_RIGHT;
    }


    /* -------------------- Left (-X) -------------------- */

    if (
        frustum->cam_x < min_x &&
        !is_face_hidden(
            world, blocks, b->type,
            x - 1, y, z,
            b->x - 1, b->y, b->z
        )
    ) {
        faces |= FACE_LEFT;
    }


    /* -------------------- Top (+Y) -------------------- */

    if (
        frustum->cam_y > max_y &&
        !is_face_hidden(
            world, blocks, b->type,
            x, y + 1, z,
            b->x, b->y + 1, b->z
        )
    ) {
        faces |= FACE_TOP;
    }


    /* -------------------- Bottom (-Y) -------------------- */

    if (
        frustum->cam_y < min_y &&
        !is_face_hidden(
            world, blocks, b->type,
            x, y - 1, z,
            b->x, b->y - 1, b->z
        )
    ) {
        faces |= FACE_BOTTOM;
    }


    /* -------------------- Front (+Z) -------------------- */

    if (
        frustum->cam_z > max_z &&
        !is_face_hidden(
            world, blocks, b->type,
            x, y, z + 1,
            b->x, b->y, b->z + 1
        )
    ) {
        faces |= FACE_FRONT;
    }


    /* -------------------- Back (-Z) -------------------- */

    if (
        frustum->cam_z < min_z &&
        !is_face_hidden(
            world, blocks, b->type,
            x, y, z - 1,
            b->x, b->y, b->z - 1
        )
    ) {
        faces |= FACE_BACK;
    }


    return faces;
}


/* -------------------- Texture Selection -------------------- */

/**
 * @brief Block Get Texture Tile.
 * @param type Type input used by this function.
 * @param face Face input used by this function.
 * @return static int result.
 */
static int block_get_texture_tile(
    BlockType type,
    uint8_t face
)
{
    const BlockInfo *info = block_get_info(type);

    if (face == FACE_TOP)
        return info->top;

    if (face == FACE_BOTTOM)
        return info->bottom;

    if (face == FACE_FRONT)
        return info->front;

    return info->side;
}


/**
 * @brief Set Face Color.
 * @param type Type input used by this function.
 * @param face Face input used by this function.
 * @return static void result.
 */
static void set_face_color(
    BlockType type,
    uint8_t face
)
{
    BlockTint tint = block_get_info(type)->tint;

    if (tint == TINT_GRASS && face == FACE_TOP)
        glColor3f(0.48f, 0.78f, 0.30f);
    else if (tint == TINT_LEAVES)
        glColor3f(0.38f, 0.68f, 0.24f);
    else
        glColor3f(1.0f, 1.0f, 1.0f);
}


/* -------------------- Drawing Helpers -------------------- */

/**
 * @brief Draw Vertex.
 * @param block Block input used by this function.
 * @param vertex Vertex input used by this function.
 * @return static void result.
 */
static void draw_vertex(
    const Block *block,
    const float vertex[3]
)
{
    glVertex3f(
        (float)block->x + vertex[0],
        (float)block->y + vertex[1],
        (float)block->z + vertex[2]
    );
}


/* -------------------- Draw Face -------------------- */

/**
 * @brief Draw Face.
 * @param block Block input used by this function.
 * @param tile Tile input used by this function.
 * @param v1 V1 input used by this function.
 * @param v2 V2 input used by this function.
 * @param v3 V3 input used by this function.
 * @param v4 V4 input used by this function.
 * @return static void result.
 */
static void draw_face(
    const Block *block,
    int tile,
    const float *v1,
    const float *v2,
    const float *v3,
    const float *v4
)
{
    if (tile < 0 || tile >= ATLAS_TILE_COUNT)
        return;


    int column = tile % ATLAS_TILES_PER_ROW;
    int row = tile / ATLAS_TILES_PER_ROW;

    /* The loader flips the image, so row 0 is at the top of V. */
    int bottom_row = ATLAS_TILES_PER_ROW - 1 - row;


    /*
     * Half-pixel padding prevents sampling
     * pixels from neighboring atlas tiles.
     */

    float u0 = (
        column * ATLAS_TILE_SIZE + 0.5f
    ) / ATLAS_SIZE;

    float u1 = (
        (column + 1) * ATLAS_TILE_SIZE - 0.5f
    ) / ATLAS_SIZE;

    float v0 = (
        bottom_row * ATLAS_TILE_SIZE + 0.5f
    ) / ATLAS_SIZE;

    float v1_uv = (
        (bottom_row + 1) * ATLAS_TILE_SIZE - 0.5f
    ) / ATLAS_SIZE;


    glTexCoord2f(u0, v0);
    draw_vertex(block, v1);

    glTexCoord2f(u1, v0);
    draw_vertex(block, v2);

    glTexCoord2f(u1, v1_uv);
    draw_vertex(block, v3);

    glTexCoord2f(u0, v1_uv);
    draw_vertex(block, v4);
}


/* -------------------- Batch Rendering -------------------- */

/**
 * @brief Block Draw Begin.
 * @return void.
 */
void block_draw_begin(void)
{
    batch_mode = true;
    batch_drawing = false;

    glColor3f(
        1.0f,
        1.0f,
        1.0f
    );
}


/**
 * @brief Block Draw End.
 * @return void.
 */
void block_draw_end(void)
{
    if (batch_drawing) {
        glEnd();
    }

    batch_drawing = false;
    batch_mode = false;
}


/* -------------------- Plant Rendering -------------------- */

/**
 * @brief Draw Cross.
 * @param b B input used by this function.
 * @param frustum Frustum input used by this function.
 * @return static void result.
 */
static void draw_cross(
    const Block *b,
    const Frustum *frustum
)
{
    float h = b->size * 0.5f;

    if (!frustum_box_visible(
        frustum,
        b->x - h, b->y - h, b->z - h,
        b->x + h, b->y + h, b->z + h
    )) {
        return;
    }

    float a0[3] = {-h, -h, -h};
    float a1[3] = { h, -h,  h};
    float a2[3] = { h,  h,  h};
    float a3[3] = {-h,  h, -h};

    float c0[3] = {-h, -h,  h};
    float c1[3] = { h, -h, -h};
    float c2[3] = { h,  h, -h};
    float c3[3] = {-h,  h,  h};

    if (!batch_drawing) {
        glBegin(GL_QUADS);
        batch_drawing = true;
    }

    int tile = block_get_info(b->type)->side;

    set_face_color(b->type, FACE_FRONT);

    /* Both windings, so plants show even with back-face culling on. */
    draw_face(b, tile, a0, a1, a2, a3);
    draw_face(b, tile, a1, a0, a3, a2);
    draw_face(b, tile, c0, c1, c2, c3);
    draw_face(b, tile, c1, c0, c3, c2);

    drawn_faces_count += 2;

    if (!batch_mode) {
        glEnd();
        batch_drawing = false;
    }
}


/* -------------------- Block Rendering -------------------- */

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
)
{
    if (!world || !blocks || !frustum)
        return;

    if (
        x < 0 || x >= CHANK_SIZE ||
        z < 0 || z >= CHANK_SIZE ||
        y < 0 || y >= CHANK_HIGHT
    ) {
        return;
    }


    const Block *b = &blocks[x][z][y];

    if (!block_is_renderable(b))
        return;


    /* -------------------- Plants -------------------- */

    if (block_get_info(b->type)->shape == SHAPE_CROSS) {
        draw_cross(b, frustum);
        return;
    }


    /* -------------------- Visible Faces -------------------- */

    uint8_t faces = block_get_visible_faces(
        world,
        blocks,
        x, y, z,
        frustum
    );

    if (faces == FACE_NONE)
        return;


    /* -------------------- Cube Vertices -------------------- */

    float h = b->size * 0.5f;

    float v_ppp[3] = { h,  h,  h};
    float v_ppm[3] = { h,  h, -h};

    float v_pmp[3] = { h, -h,  h};
    float v_pmm[3] = { h, -h, -h};

    float v_mpp[3] = {-h,  h,  h};
    float v_mpm[3] = {-h,  h, -h};

    float v_mmp[3] = {-h, -h,  h};
    float v_mmm[3] = {-h, -h, -h};


    /* -------------------- Start Batch -------------------- */

    if (!batch_drawing) {

        glBegin(GL_QUADS);

        batch_drawing = true;
    }


    /* -------------------- Top -------------------- */

    if (faces & FACE_TOP) {

        set_face_color(b->type, FACE_TOP);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_TOP),
            v_mpp,
            v_ppp,
            v_ppm,
            v_mpm
        );

        drawn_faces_count++;
    }


    /* -------------------- Bottom -------------------- */

    if (faces & FACE_BOTTOM) {

        set_face_color(b->type, FACE_BOTTOM);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_BOTTOM),
            v_mmm,
            v_pmm,
            v_pmp,
            v_mmp
        );

        drawn_faces_count++;
    }


    /* -------------------- Front -------------------- */

    if (faces & FACE_FRONT) {

        set_face_color(b->type, FACE_FRONT);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_FRONT),
            v_mmp,
            v_pmp,
            v_ppp,
            v_mpp
        );

        drawn_faces_count++;
    }


    /* -------------------- Back -------------------- */
    if (faces & FACE_BACK) {

        set_face_color(b->type, FACE_BACK);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_BACK),
            v_pmm,
            v_mmm,
            v_mpm,
            v_ppm
        );

        drawn_faces_count++;
    }


    /* -------------------- Right -------------------- */

    if (faces & FACE_RIGHT) {

        set_face_color(b->type, FACE_RIGHT);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_RIGHT),
            v_pmp,
            v_pmm,
            v_ppm,
            v_ppp
        );

        drawn_faces_count++;
    }


    /* -------------------- Left -------------------- */

    if (faces & FACE_LEFT) {

        set_face_color(b->type, FACE_LEFT);

        draw_face(
            b,
            block_get_texture_tile(b->type, FACE_LEFT),
            v_mmm,
            v_mmp,
            v_mpp,
            v_mpm
        );

        drawn_faces_count++;
    }


    /* -------------------- Finish Batch -------------------- */

    if (!batch_mode) {

        glEnd();

        batch_drawing = false;
    }
}


/* -------------------- Item Rendering -------------------- */

/**
 * @brief Block Get Icon Info.
 * @param type Type input used by this function.
 * @param tile Tile input used by this function.
 * @param tint Tint input used by this function.
 * @return void.
 */
void block_get_icon_info(BlockType type, int *tile, float tint[3])
{
    const BlockInfo *info = block_get_info(type);

    int icon = info->side;

    if (info->front != info->side)
        icon = info->front;
    else if (info->side == 129 && info->top != 129) /* circuits */
        icon = info->top;

    if (tile)
        *tile = icon;

    if (!tint)
        return;

    tint[0] = tint[1] = tint[2] = 1.0f;

    if (info->tint == TINT_LEAVES) {
        tint[0] = 0.38f;
        tint[1] = 0.68f;
        tint[2] = 0.24f;
    }
}


/**
 * @brief Block Draw Item.
 * @param type Type input used by this function.
 * @param size Size input used by this function.
 * @return void.
 */
void block_draw_item(BlockType type, float size)
{
    const BlockInfo *info = block_get_info(type);

    if (info->shape == SHAPE_NONE)
        return;

    Block b = block_create_typed(0, 0, 0, size, type);
    float h = size * 0.5f;

    /* Restores texture, alpha test and color afterwards. */
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT |
                 GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);

    block_textures_bind();

    float v_ppp[3] = { h,  h,  h};
    float v_ppm[3] = { h,  h, -h};
    float v_pmp[3] = { h, -h,  h};
    float v_pmm[3] = { h, -h, -h};
    float v_mpp[3] = {-h,  h,  h};
    float v_mpm[3] = {-h,  h, -h};
    float v_mmp[3] = {-h, -h,  h};
    float v_mmm[3] = {-h, -h, -h};

    glBegin(GL_QUADS);

    if (info->shape == SHAPE_CROSS) {

        set_face_color(type, FACE_FRONT);

        draw_face(&b, info->side, v_mmm, v_pmp, v_ppp, v_mpm);
        draw_face(&b, info->side, v_pmp, v_mmm, v_mpm, v_ppp);
        draw_face(&b, info->side, v_mmp, v_pmm, v_ppm, v_mpp);
        draw_face(&b, info->side, v_pmm, v_mmp, v_mpp, v_ppm);

    } else {

        set_face_color(type, FACE_TOP);
        draw_face(&b, info->top, v_mpp, v_ppp, v_ppm, v_mpm);

        set_face_color(type, FACE_BOTTOM);
        draw_face(&b, info->bottom, v_mmm, v_pmm, v_pmp, v_mmp);

        set_face_color(type, FACE_FRONT);
        draw_face(&b, info->front, v_mmp, v_pmp, v_ppp, v_mpp);
        draw_face(&b, info->side, v_pmm, v_mmm, v_mpm, v_ppm);
        draw_face(&b, info->side, v_pmp, v_pmm, v_ppm, v_ppp);
        draw_face(&b, info->side, v_mmm, v_mmp, v_mpp, v_mpm);
    }

    glEnd();

    glPopAttrib();
}
