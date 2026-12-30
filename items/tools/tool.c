#include "tool.h"

/* The "constructor" of the parent class */
/**
 * Initializes the shared Tool fields and its embedded Item base.
 * @param tool Tool whose damage and effectiveness are queried.
 * @param type Item type to create, validate, or look up.
 * @param damage Value used by tool init.
 * @param maxDurability Value used by tool init.
 * @return void.
 */
static void tool_init(Tool *tool, ItemType type, float damage,
                      int maxDurability, bool (*isEffective)(BlockType))
{
    tool->base = item_create(type);
    tool->damage = damage;
    tool->maxDurability = maxDurability;
    tool->isEffective = isEffective;
}

/**
 * Returns tool damage when the tool is effective against the block, otherwise hand damage.
 * @param tool Tool whose damage and effectiveness are queried.
 * @param block Block type being tested or damaged.
 * @param handDamage Fallback damage used when the tool is not effective.
 * @return The value produced by the operation.
 */
float tool_get_damage(const Tool *tool, BlockType block, float handDamage)
{
    if (tool && tool->isEffective && tool->isEffective(block))
        return tool->damage;

    return handDamage;
}

/* -------------------- Pickaxe -------------------- */

/**
 * Checks whether the block belongs to the pickaxe's effective material set.
 * @param block Block type being tested or damaged.
 * @return The result or value produced by the operation.
 */
static bool pickaxe_is_effective(BlockType block)
{
    switch (block) {
    case BLOCK_STONE:
    case BLOCK_COBBLESTONE:
    case BLOCK_LIGHT_STONE:
    case BLOCK_STONE_BRICKS:
    case BLOCK_BRICKS:
    case BLOCK_BRICKS_SOOTY:
    case BLOCK_BRICKS_DARK:
    case BLOCK_RED_ROCK:
    case BLOCK_LIMESTONE:
    case BLOCK_MARBLE:
    case BLOCK_GREEN_MARBLE:
    case BLOCK_SANDSTONE:
    case BLOCK_SANDSTONE_PALE:
    case BLOCK_BLACKSTONE:
    case BLOCK_OBSIDIAN:
    case BLOCK_GRAVESTONE:
    case BLOCK_GREEN_ORE:
    case BLOCK_IRON_ORE:
    case BLOCK_COAL_ORE:
    case BLOCK_COPPER_ORE:
    case BLOCK_SILVER_ORE:
    case BLOCK_BLUE_ORE:
    case BLOCK_STEEL:
    case BLOCK_COPPER:
    case BLOCK_METAL_TILES:
    case BLOCK_BRONZE_TILES:
    case BLOCK_METAL_PLATE:
        return true;
    default:
        return false;
    }
}

/**
 * Initializes a pickaxe with its item type, damage, durability, and effectiveness predicate.
 * @param pickaxe Pickaxe instance to initialize.
 * @return void.
 */
void pickaxe_init(Pickaxe *pickaxe)
{
    tool_init(&pickaxe->base, ITEM_TYPE_PICKAXE, 25.0f, 250,
              pickaxe_is_effective);
}

void stone_pickaxe_init(Pickaxe *pickaxe)
{
    tool_init(&pickaxe->base, ITEM_TYPE_STONE_PICKAXE, 40.0f, 250,
              pickaxe_is_effective);
}

/* -------------------- Axe -------------------- */

/**
 * Checks whether the block belongs to the axe's effective material set.
 * @param block Block type being tested or damaged.
 * @return The result or value produced by the operation.
 */
static bool axe_is_effective(BlockType block)
{
    switch (block) {
    case BLOCK_LOG:
    case BLOCK_DARK_LOG:
    case BLOCK_SPECKLED_LOG:
    case BLOCK_BIRCH_LOG:
    case BLOCK_PLANKS:
    case BLOCK_PALE_PLANKS:
    case BLOCK_WOOD_PANEL:
    case BLOCK_DARK_WOOD:
    case BLOCK_LATTICE:
    case BLOCK_CRATE:
    case BLOCK_CHEST:
    case BLOCK_CABINET:
    case BLOCK_BARREL:
    case BLOCK_CRAFTING_TABLE:
        return true;
    default:
        return false;
    }
}

/**
 * Initializes an axe with its item type, damage, durability, and effectiveness predicate.
 * @param axe Axe instance to initialize.
 * @return void.
 */
void axe_init(Axe *axe)
{
    tool_init(&axe->base, ITEM_TYPE_AXE, 25.0f, 250, axe_is_effective);
}

void stone_axe_init(Axe *axe)
{
    tool_init(&axe->base, ITEM_TYPE_STONE_AXE, 40.0f, 250,
              axe_is_effective);
}

/* -------------------- Shovel -------------------- */

/**
 * Checks whether the block belongs to the shovel's effective material set.
 * @param block Block type being tested or damaged.
 * @return The result or value produced by the operation.
 */
static bool shovel_is_effective(BlockType block)
{
    switch (block) {
    case BLOCK_GRASS:
    case BLOCK_DIRT:
    case BLOCK_SAND:
    case BLOCK_GRAVEL:
    case BLOCK_CRACKED_SAND:
    case BLOCK_SNOW:
    case BLOCK_SNOWY_GRASS:
        return true;
    default:
        return false;
    }
}

/**
 * Initializes a shovel with its item type, damage, durability, and effectiveness predicate.
 * @param shovel Shovel instance to initialize.
 * @return void.
 */
void shovel_init(Shovel *shovel)
{
    tool_init(&shovel->base, ITEM_TYPE_SHOVEL, 20.0f, 250,
              shovel_is_effective);
}

void stone_shovel_init(Shovel *shovel)
{
    tool_init(&shovel->base, ITEM_TYPE_STONE_SHOVEL, 32.0f, 250,
              shovel_is_effective);
}
