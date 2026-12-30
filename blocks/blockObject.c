#include "blockObject.h"

#include <pthread.h>

/* Storage of the concrete instances, indexed by BlockType. */
static BlockDef airBlock;
static FullBlock fullBlocks[BLOCK_TYPE_COUNT];
static PlantBlock plantBlocks[BLOCK_TYPE_COUNT];
static LiquidBlock liquidBlocks[BLOCK_TYPE_COUNT];
static UsableBlockObject usableBlocks;

/* The registry: every BlockType's definition, upcast to BlockDef. */
static const BlockDef *definitions[BLOCK_TYPE_COUNT];
static pthread_once_t registryOnce = PTHREAD_ONCE_INIT;

/**
 * @brief Creates and registers an opaque full block.
 *        Parameters are those of full_block_create.
 * @return void.
 */
static void set_full(BlockType type, const char *name, int top, int side,
                     int front, int bottom, BlockTint tint, float health)
{
    fullBlocks[type] = full_block_create(type, name, top, side, front, bottom, tint, health);
    definitions[type] = &fullBlocks[type].def;
}

/**
 * @brief Creates and registers a full block with transparent pixels.
 *        Parameters are those of full_block_create_cutout.
 * @return void.
 */
static void set_cutout(BlockType type, const char *name, int top, int side,
                     int front, int bottom, BlockTint tint, float health)
{
    fullBlocks[type] = full_block_create_cutout(type, name, top, side, front, bottom, tint, health);
    definitions[type] = &fullBlocks[type].def;
}

/**
 * @brief Creates and registers a plant block.
 * @param type Block type.
 * @param name Readable name.
 * @param tile Atlas tile.
 * @return void.
 */
static void set_plant(BlockType type, const char *name, int tile)
{
    plantBlocks[type] = plant_block_create(type, name, tile);
    definitions[type] = &plantBlocks[type].def;
}

/**
 * @brief Creates and registers a liquid block.
 * @param type Block type.
 * @param name Readable name.
 * @param tile Atlas tile.
 * @return void.
 */
static void set_liquid(BlockType type, const char *name, int tile)
{
    liquidBlocks[type] = liquid_block_create(type, name, tile);
    definitions[type] = &liquidBlocks[type].def;
}

/**
 * @brief Creates every block definition. Add new block types here
 *        (usable ones in usableBlockObject.c).
 * @return void.
 */
static void build_registry(void)
{
    airBlock = block_def_create(BLOCK_AIR, BLOCK_KIND_AIR, "AIR", SHAPE_NONE,
                                -1, -1, -1, -1, TINT_NONE, 8.0f, false);
    definitions[BLOCK_AIR] = &airBlock;

    /* -------------------- Full blocks -------------------- */
    set_full(BLOCK_GRASS, "GRASS", 0, 3, 3, 2, TINT_GRASS, 4.0f);
    set_full(BLOCK_DIRT, "DIRT", 2, 2, 2, 2, TINT_NONE, 4.0f);
    set_full(BLOCK_STONE, "STONE", 1, 1, 1, 1, TINT_NONE, 15.0f);
    set_full(BLOCK_SAND, "SAND", 18, 18, 18, 18, TINT_NONE, 4.0f);
    set_full(BLOCK_COBBLESTONE, "COBBLESTONE", 16, 16, 16, 16, TINT_NONE, 15.0f);
    set_full(BLOCK_GRAVEL, "GRAVEL", 19, 19, 19, 19, TINT_NONE, 4.0f);
    set_full(BLOCK_LIGHT_STONE, "LIGHT_STONE", 24, 24, 24, 24, TINT_NONE, 8.0f);
    set_full(BLOCK_STONE_BRICKS, "STONE_BRICKS", 54, 54, 54, 54, TINT_NONE, 15.0f);
    set_full(BLOCK_BRICKS, "BRICKS", 44, 44, 44, 44, TINT_NONE, 15.0f);
    set_full(BLOCK_BRICKS_SOOTY, "BRICKS_SOOTY", 45, 45, 45, 45, TINT_NONE, 15.0f);
    set_full(BLOCK_BRICKS_DARK, "BRICKS_DARK", 70, 70, 70, 70, TINT_NONE, 15.0f);
    set_full(BLOCK_RED_ROCK, "RED_ROCK", 8, 8, 8, 8, TINT_NONE, 8.0f);
    set_full(BLOCK_LIMESTONE, "LIMESTONE", 5, 5, 5, 5, TINT_NONE, 8.0f);
    set_full(BLOCK_MARBLE, "MARBLE", 7, 7, 7, 7, TINT_NONE, 8.0f);
    set_full(BLOCK_SANDSTONE, "SANDSTONE", 35, 35, 35, 35, TINT_NONE, 8.0f);
    set_full(BLOCK_SANDSTONE_PALE, "SANDSTONE_PALE", 176, 176, 176, 176, TINT_NONE, 8.0f);
    set_full(BLOCK_CRACKED_SAND, "CRACKED_SAND", 192, 192, 192, 192, TINT_NONE, 8.0f);
    set_full(BLOCK_SNOW, "SNOW", 66, 66, 66, 66, TINT_NONE, 2.0f);
    set_full(BLOCK_ICE, "ICE", 65, 65, 65, 65, TINT_NONE, 8.0f);
    set_full(BLOCK_FROST, "FROST", 182, 182, 182, 182, TINT_NONE, 8.0f);
    set_full(BLOCK_OBSIDIAN, "OBSIDIAN", 62, 62, 62, 62, TINT_NONE, 60.0f);
    set_full(BLOCK_BLACKSTONE, "BLACKSTONE", 6, 6, 6, 6, TINT_NONE, 8.0f);
    set_full(BLOCK_MAGMA, "MAGMA", 17, 17, 17, 17, TINT_NONE, 8.0f);
    set_full(BLOCK_GREEN_MARBLE, "GREEN_MARBLE", 179, 179, 179, 179, TINT_NONE, 8.0f);
    set_full(BLOCK_SPONGE, "SPONGE", 148, 148, 148, 148, TINT_NONE, 8.0f);
    set_full(BLOCK_SNOWY_GRASS, "SNOWY_GRASS", 66, 68, 68, 2, TINT_NONE, 4.0f);
    set_full(BLOCK_GRAVESTONE, "GRAVESTONE", 1, 1, 41, 1, TINT_NONE, 8.0f);
    set_full(BLOCK_GREEN_ORE, "GREEN_ORE", 32, 32, 32, 32, TINT_NONE, 20.0f);
    set_full(BLOCK_IRON_ORE, "IRON_ORE", 33, 33, 33, 33, TINT_NONE, 20.0f);
    set_full(BLOCK_COAL_ORE, "COAL_ORE", 34, 34, 34, 34, TINT_NONE, 20.0f);
    set_full(BLOCK_COPPER_ORE, "COPPER_ORE", 36, 36, 36, 36, TINT_NONE, 20.0f);
    set_full(BLOCK_SILVER_ORE, "SILVER_ORE", 48, 48, 48, 48, TINT_NONE, 20.0f);
    set_full(BLOCK_BLUE_ORE, "BLUE_ORE", 49, 49, 49, 49, TINT_NONE, 20.0f);
    set_full(BLOCK_LOG, "LOG", 21, 20, 20, 21, TINT_NONE, 10.0f);
    set_full(BLOCK_DARK_LOG, "DARK_LOG", 21, 37, 37, 21, TINT_NONE, 10.0f);
    set_full(BLOCK_SPECKLED_LOG, "SPECKLED_LOG", 21, 53, 53, 21, TINT_NONE, 10.0f);
    set_full(BLOCK_BIRCH_LOG, "BIRCH_LOG", 21, 117, 117, 21, TINT_NONE, 10.0f);
    set_full(BLOCK_PLANKS, "PLANKS", 4, 4, 4, 4, TINT_NONE, 10.0f);
    set_full(BLOCK_PALE_PLANKS, "PALE_PLANKS", 23, 23, 23, 23, TINT_NONE, 10.0f);
    set_full(BLOCK_WOOD_PANEL, "WOOD_PANEL", 47, 47, 47, 47, TINT_NONE, 10.0f);
    set_full(BLOCK_DARK_WOOD, "DARK_WOOD", 116, 116, 116, 116, TINT_NONE, 10.0f);
    set_full(BLOCK_LATTICE, "LATTICE", 212, 212, 212, 212, TINT_NONE, 8.0f);
    set_full(BLOCK_CRATE, "CRATE", 43, 43, 43, 43, TINT_NONE, 10.0f);
    set_full(BLOCK_CHEST, "CHEST", 42, 26, 27, 42, TINT_NONE, 10.0f);
    set_full(BLOCK_CABINET, "CABINET", 42, 42, 115, 42, TINT_NONE, 10.0f);
    set_full(BLOCK_BARREL, "BARREL", 21, 61, 61, 21, TINT_NONE, 10.0f);
    set_full(BLOCK_WHITE_BLOCK, "WHITE_BLOCK", 40, 40, 40, 40, TINT_NONE, 8.0f);
    set_full(BLOCK_WHITE_TILES, "WHITE_TILES", 39, 39, 39, 39, TINT_NONE, 8.0f);
    set_full(BLOCK_GLOW, "GLOW", 31, 31, 31, 31, TINT_NONE, 8.0f);
    set_full(BLOCK_STEEL, "STEEL", 63, 63, 63, 63, TINT_NONE, 20.0f);
    set_full(BLOCK_COPPER, "COPPER", 129, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_METAL_TILES, "METAL_TILES", 180, 180, 180, 180, TINT_NONE, 8.0f);
    set_full(BLOCK_BRONZE_TILES, "BRONZE_TILES", 181, 181, 181, 181, TINT_NONE, 8.0f);
    set_full(BLOCK_METAL_PLATE, "METAL_PLATE", 163, 163, 163, 163, TINT_NONE, 8.0f);
    set_full(BLOCK_GRILLE, "GRILLE", 118, 118, 118, 118, TINT_NONE, 8.0f);
    set_full(BLOCK_HAZARD, "HAZARD", 183, 183, 183, 183, TINT_NONE, 8.0f);
    set_cutout(BLOCK_CACTUS, "CACTUS", 101, 100, 100, 101, TINT_NONE, 8.0f);
    set_cutout(BLOCK_PUMPKIN, "PUMPKIN", 102, 102, 102, 102, TINT_NONE, 8.0f);
    set_cutout(BLOCK_LANTERN_PUMPKIN, "LANTERN_PUMPKIN", 102, 102, 103, 102, TINT_NONE, 8.0f);
    set_full(BLOCK_CAMERA, "CAMERA", 129, 129, 119, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_STEREO, "STEREO", 23, 23, 185, 23, TINT_NONE, 8.0f);
    set_full(BLOCK_DISPLAY, "DISPLAY", 129, 129, 201, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_CLOCK, "CLOCK", 129, 129, 233, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_PHONE, "PHONE", 129, 129, 122, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_SPEAKER, "SPEAKER", 129, 129, 232, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_LAMP_OFF, "LAMP_OFF", 134, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_LAMP_ON, "LAMP_ON", 135, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_LAMP_PANEL, "LAMP_PANEL", 169, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_WIRE_ONE, "WIRE_ONE", 120, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_WIRE_TWO, "WIRE_TWO", 121, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_GATE_AND, "GATE_AND", 133, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_GATE_OR, "GATE_OR", 149, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_GATE_NOT, "GATE_NOT", 150, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_GATE_XOR, "GATE_XOR", 200, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_FLIPFLOP_D, "FLIPFLOP_D", 166, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_FLIPFLOP_SR, "FLIPFLOP_SR", 167, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_DAC, "DAC", 137, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_ADC, "ADC", 153, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_RANDOM, "RANDOM", 199, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_COUNTER, "COUNTER", 217, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_SENSOR, "SENSOR", 136, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_BUTTON_METAL, "BUTTON_METAL", 152, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_BUTTON_WOOD, "BUTTON_WOOD", 168, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_BUTTON_STONE, "BUTTON_STONE", 184, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_SLOT, "SLOT", 151, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_SOCKET, "SOCKET", 165, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_PIN, "PIN", 216, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_INDICATOR, "INDICATOR", 177, 129, 129, 129, TINT_NONE, 8.0f);
    set_full(BLOCK_SWITCH, "SWITCH", 178, 129, 129, 129, TINT_NONE, 8.0f);
    set_cutout(BLOCK_LEAVES, "LEAVES", 52, 52, 52, 52, TINT_LEAVES, 1.5f);
    set_cutout(BLOCK_PINE_LEAVES, "PINE_LEAVES", 22, 22, 22, 22, TINT_LEAVES, 1.5f);
    set_cutout(BLOCK_BUSHY_LEAVES, "BUSHY_LEAVES", 10, 10, 10, 10, TINT_LEAVES, 1.5f);
    set_cutout(BLOCK_GLASS, "GLASS", 67, 67, 67, 67, TINT_NONE, 2.0f);
    set_cutout(BLOCK_IRON_BARS, "IRON_BARS", 58, 58, 58, 58, TINT_NONE, 8.0f);
    set_cutout(BLOCK_VERTICAL_BARS, "VERTICAL_BARS", 114, 114, 114, 114, TINT_NONE, 8.0f);

    /* -------------------- Plants -------------------- */
    set_plant(BLOCK_SPROUT, "SPROUT", 11);
    set_plant(BLOCK_RED_FLOWER, "RED_FLOWER", 12);
    set_plant(BLOCK_PURPLE_FLOWER, "PURPLE_FLOWER", 13);
    set_plant(BLOCK_BELL_FLOWER, "BELL_FLOWER", 14);
    set_plant(BLOCK_VINE, "VINE", 28);
    set_plant(BLOCK_BUD, "BUD", 29);
    set_plant(BLOCK_WHITE_FLOWER, "WHITE_FLOWER", 30);
    set_plant(BLOCK_DRY_BUSH, "DRY_BUSH", 55);
    set_plant(BLOCK_SAPLING, "SAPLING", 56);
    set_plant(BLOCK_DEAD_BUSH, "DEAD_BUSH", 71);
    set_plant(BLOCK_BIRCH_SAPLING, "BIRCH_SAPLING", 72);
    set_plant(BLOCK_PINE_SAPLING, "PINE_SAPLING", 73);
    set_plant(BLOCK_WHEAT_0, "WHEAT_0", 88);
    set_plant(BLOCK_WHEAT_1, "WHEAT_1", 89);
    set_plant(BLOCK_WHEAT_2, "WHEAT_2", 90);
    set_plant(BLOCK_WHEAT_3, "WHEAT_3", 91);
    set_plant(BLOCK_WHEAT_4, "WHEAT_4", 92);
    set_plant(BLOCK_WHEAT_5, "WHEAT_5", 93);
    set_plant(BLOCK_WHEAT_6, "WHEAT_6", 94);
    set_plant(BLOCK_WHEAT_7, "WHEAT_7", 95);
    set_plant(BLOCK_CURL_CROP_0, "CURL_CROP_0", 84);
    set_plant(BLOCK_CURL_CROP_1, "CURL_CROP_1", 85);
    set_plant(BLOCK_CURL_CROP_2, "CURL_CROP_2", 86);
    set_plant(BLOCK_CURL_CROP_3, "CURL_CROP_3", 87);

    /* -------------------- Liquids -------------------- */
    set_liquid(BLOCK_WATER, "WATER", 172);
    set_liquid(BLOCK_LAVA, "LAVA", 124);

    /* -------------------- Usable blocks -------------------- */
    usable_block_object_init(&usableBlocks, definitions);
}

const BlockDef *block_object_get(BlockType type)
{
    pthread_once(&registryOnce, build_registry);

    if ((int)type < 0 || type >= BLOCK_TYPE_COUNT || !definitions[type])
        return &airBlock;

    return definitions[type];
}

BlockAction block_object_use(BlockType type)
{
    const BlockDef *def = block_object_get(type);

    if (def->kind != BLOCK_KIND_USABLE)
        return BLOCK_ACTION_NONE;

    /* Downcast: BlockDef -> UsableBlock, safe because def is its first field. */
    const UsableBlock *usable = (const UsableBlock *)def;

    return usable->use ? usable->use(usable) : BLOCK_ACTION_NONE;
}
