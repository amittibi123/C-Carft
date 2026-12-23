#include "tool.h"

/* The "constructor" of the parent class */
static void tool_init(Tool *tool, ItemType type, float damage,
                      int maxDurability, bool (*isEffective)(BlockType))
{
    tool->base = item_create(type);
    tool->damage = damage;
    tool->maxDurability = maxDurability;
    tool->isEffective = isEffective;
}

float tool_get_damage(const Tool *tool, BlockType block, float handDamage)
{
    if (tool && tool->isEffective && tool->isEffective(block))
        return tool->damage;

    return handDamage;
}

/* -------------------- Pickaxe -------------------- */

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

void pickaxe_init(Pickaxe *pickaxe)
{
    tool_init(&pickaxe->base, ITEM_TYPE_PICKAXE, 25.0f, 250,
              pickaxe_is_effective);
}

/* -------------------- Axe -------------------- */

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
        return true;
    default:
        return false;
    }
}

void axe_init(Axe *axe)
{
    tool_init(&axe->base, ITEM_TYPE_AXE, 25.0f, 250, axe_is_effective);
}

/* -------------------- Shovel -------------------- */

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

void shovel_init(Shovel *shovel)
{
    tool_init(&shovel->base, ITEM_TYPE_SHOVEL, 20.0f, 250,
              shovel_is_effective);
}
