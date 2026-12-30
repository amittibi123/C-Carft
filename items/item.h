#ifndef ITEM_H
#define ITEM_H

#include <stdbool.h>
#include "world.h"
#include "player.h"
#include "list.h"

struct ItemObject;

/* Block items use the same numbers as BlockType, in the same order.
   Tools come after all the blocks. */
/** Identifies every inventory item; block values intentionally match BlockType. */
typedef enum {
    ITEM_TYPE_NONE = 0,
    ITEM_TYPE_GRASS_BLOCK,
    ITEM_TYPE_DIRT_BLOCK,
    ITEM_TYPE_STONE_BLOCK,
    ITEM_TYPE_SAND_BLOCK,
    ITEM_TYPE_COBBLESTONE_BLOCK,
    ITEM_TYPE_GRAVEL_BLOCK,
    ITEM_TYPE_LIGHT_STONE_BLOCK,
    ITEM_TYPE_STONE_BRICKS_BLOCK,
    ITEM_TYPE_BRICKS_BLOCK,
    ITEM_TYPE_BRICKS_SOOTY_BLOCK,
    ITEM_TYPE_BRICKS_DARK_BLOCK,
    ITEM_TYPE_RED_ROCK_BLOCK,
    ITEM_TYPE_LIMESTONE_BLOCK,
    ITEM_TYPE_MARBLE_BLOCK,
    ITEM_TYPE_SANDSTONE_BLOCK,
    ITEM_TYPE_SANDSTONE_PALE_BLOCK,
    ITEM_TYPE_CRACKED_SAND_BLOCK,
    ITEM_TYPE_SNOW_BLOCK,
    ITEM_TYPE_ICE_BLOCK,
    ITEM_TYPE_FROST_BLOCK,
    ITEM_TYPE_OBSIDIAN_BLOCK,
    ITEM_TYPE_BLACKSTONE_BLOCK,
    ITEM_TYPE_MAGMA_BLOCK,
    ITEM_TYPE_GREEN_MARBLE_BLOCK,
    ITEM_TYPE_SPONGE_BLOCK,
    ITEM_TYPE_SNOWY_GRASS_BLOCK,
    ITEM_TYPE_GRAVESTONE_BLOCK,
    ITEM_TYPE_GREEN_ORE_BLOCK,
    ITEM_TYPE_IRON_ORE_BLOCK,
    ITEM_TYPE_COAL_ORE_BLOCK,
    ITEM_TYPE_COPPER_ORE_BLOCK,
    ITEM_TYPE_SILVER_ORE_BLOCK,
    ITEM_TYPE_BLUE_ORE_BLOCK,
    ITEM_TYPE_WATER_BLOCK,
    ITEM_TYPE_LAVA_BLOCK,
    ITEM_TYPE_LOG_BLOCK,
    ITEM_TYPE_DARK_LOG_BLOCK,
    ITEM_TYPE_SPECKLED_LOG_BLOCK,
    ITEM_TYPE_BIRCH_LOG_BLOCK,
    ITEM_TYPE_PLANKS_BLOCK,
    ITEM_TYPE_PALE_PLANKS_BLOCK,
    ITEM_TYPE_WOOD_PANEL_BLOCK,
    ITEM_TYPE_DARK_WOOD_BLOCK,
    ITEM_TYPE_LATTICE_BLOCK,
    ITEM_TYPE_CRATE_BLOCK,
    ITEM_TYPE_CHEST_BLOCK,
    ITEM_TYPE_CABINET_BLOCK,
    ITEM_TYPE_BARREL_BLOCK,
    ITEM_TYPE_WHITE_BLOCK_BLOCK,
    ITEM_TYPE_WHITE_TILES_BLOCK,
    ITEM_TYPE_GLOW_BLOCK,
    ITEM_TYPE_STEEL_BLOCK,
    ITEM_TYPE_COPPER_BLOCK,
    ITEM_TYPE_METAL_TILES_BLOCK,
    ITEM_TYPE_BRONZE_TILES_BLOCK,
    ITEM_TYPE_METAL_PLATE_BLOCK,
    ITEM_TYPE_GRILLE_BLOCK,
    ITEM_TYPE_HAZARD_BLOCK,
    ITEM_TYPE_CACTUS_BLOCK,
    ITEM_TYPE_PUMPKIN_BLOCK,
    ITEM_TYPE_LANTERN_PUMPKIN_BLOCK,
    ITEM_TYPE_CAMERA_BLOCK,
    ITEM_TYPE_STEREO_BLOCK,
    ITEM_TYPE_DISPLAY_BLOCK,
    ITEM_TYPE_CLOCK_BLOCK,
    ITEM_TYPE_PHONE_BLOCK,
    ITEM_TYPE_SPEAKER_BLOCK,
    ITEM_TYPE_LAMP_OFF_BLOCK,
    ITEM_TYPE_LAMP_ON_BLOCK,
    ITEM_TYPE_LAMP_PANEL_BLOCK,
    ITEM_TYPE_WIRE_ONE_BLOCK,
    ITEM_TYPE_WIRE_TWO_BLOCK,
    ITEM_TYPE_GATE_AND_BLOCK,
    ITEM_TYPE_GATE_OR_BLOCK,
    ITEM_TYPE_GATE_NOT_BLOCK,
    ITEM_TYPE_GATE_XOR_BLOCK,
    ITEM_TYPE_FLIPFLOP_D_BLOCK,
    ITEM_TYPE_FLIPFLOP_SR_BLOCK,
    ITEM_TYPE_DAC_BLOCK,
    ITEM_TYPE_ADC_BLOCK,
    ITEM_TYPE_RANDOM_BLOCK,
    ITEM_TYPE_COUNTER_BLOCK,
    ITEM_TYPE_SENSOR_BLOCK,
    ITEM_TYPE_BUTTON_METAL_BLOCK,
    ITEM_TYPE_BUTTON_WOOD_BLOCK,
    ITEM_TYPE_BUTTON_STONE_BLOCK,
    ITEM_TYPE_SLOT_BLOCK,
    ITEM_TYPE_SOCKET_BLOCK,
    ITEM_TYPE_PIN_BLOCK,
    ITEM_TYPE_INDICATOR_BLOCK,
    ITEM_TYPE_SWITCH_BLOCK,
    ITEM_TYPE_LEAVES_BLOCK,
    ITEM_TYPE_PINE_LEAVES_BLOCK,
    ITEM_TYPE_BUSHY_LEAVES_BLOCK,
    ITEM_TYPE_GLASS_BLOCK,
    ITEM_TYPE_IRON_BARS_BLOCK,
    ITEM_TYPE_VERTICAL_BARS_BLOCK,
    ITEM_TYPE_SPROUT_BLOCK,
    ITEM_TYPE_RED_FLOWER_BLOCK,
    ITEM_TYPE_PURPLE_FLOWER_BLOCK,
    ITEM_TYPE_BELL_FLOWER_BLOCK,
    ITEM_TYPE_VINE_BLOCK,
    ITEM_TYPE_BUD_BLOCK,
    ITEM_TYPE_WHITE_FLOWER_BLOCK,
    ITEM_TYPE_DRY_BUSH_BLOCK,
    ITEM_TYPE_SAPLING_BLOCK,
    ITEM_TYPE_DEAD_BUSH_BLOCK,
    ITEM_TYPE_BIRCH_SAPLING_BLOCK,
    ITEM_TYPE_PINE_SAPLING_BLOCK,
    ITEM_TYPE_WHEAT_0_BLOCK,
    ITEM_TYPE_WHEAT_1_BLOCK,
    ITEM_TYPE_WHEAT_2_BLOCK,
    ITEM_TYPE_WHEAT_3_BLOCK,
    ITEM_TYPE_WHEAT_4_BLOCK,
    ITEM_TYPE_WHEAT_5_BLOCK,
    ITEM_TYPE_WHEAT_6_BLOCK,
    ITEM_TYPE_WHEAT_7_BLOCK,
    ITEM_TYPE_CURL_CROP_0_BLOCK,
    ITEM_TYPE_CURL_CROP_1_BLOCK,
    ITEM_TYPE_CURL_CROP_2_BLOCK,
    ITEM_TYPE_CURL_CROP_3_BLOCK,
    ITEM_TYPE_CRAFTING_TABLE_BLOCK,

    /* Tools */
    ITEM_TYPE_PICKAXE,
    ITEM_TYPE_AXE,
    ITEM_TYPE_SHOVEL,
    ITEM_TYPE_STONE_PICKAXE,
    ITEM_TYPE_STONE_AXE,
    ITEM_TYPE_STONE_SHOVEL,

    /* Crafting materials */
    ITEM_TYPE_STICK,

    ITEM_TYPE_AMOUNT
} ItemType;

/** Base data shared by all inventory items. */
typedef struct {
    ItemType type; /**< Registered type identifying this item. */
} Item;

/**
 * Creates an item with the requested type, replacing out-of-range values with the empty-hand type.
 * @param type Item type to create, validate, or look up.
 * @return The initialized item value.
 */
Item item_create(ItemType type);
/**
 * Checks whether an item pointer is non-null and contains a registered item type.
 * @param item Item being inspected or used.
 * @return The result or value produced by the operation.
 */
bool item_is_valid(const Item *item);

/**
 * Default no-op use callback for items that do not implement a use action.
 * @param ptr Pointer to the item/entity data supplied by the callback system.
 * @return void.
 */
void item_use(void *ptr);
/**
 * Breaks the targeted block and adds its corresponding item drop to the supplied drop list.
 * @param item Item being inspected or used.
 * @param player Player performing the interaction.
 * @param world World in which the interaction takes place.
 * @param object Item registry that owns item data, models, and callbacks.
 * @param drops List that receives dropped item entities.
 * @return void.
 */
void item_attack(const Item *item, struct Player *player, struct World *world,
                 const struct ItemObject *object, List *drops);

#endif
