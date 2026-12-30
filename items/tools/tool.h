#ifndef TOOL_H
#define TOOL_H

#include <stdbool.h>
#include "../item.h"

/*
 * Inheritance: Item -> Tool -> Pickaxe / Axe / Shovel
 * The parent is always the FIRST field, so a pointer to the child
 * is also a valid pointer to the parent.
 */

typedef struct Tool Tool;

/** Shared tool data and behavior inherited by concrete tool types. */
struct Tool {
    Item base; /**< Base item; must remain the first field for safe upcasts. */

    float damage; /**< Damage per second against effective block types. */
    int maxDurability; /**< Maximum durability; currently not consumed by gameplay. */

    /* "virtual" method: each tool type sets its own */
    bool (*isEffective)(BlockType block); /**< Predicate identifying blocks this tool handles effectively. */
};

/** Pickaxe wrapper whose Tool base must remain first. */
typedef struct { Tool base; /**< Base tool data; must remain the first field. */ } Pickaxe;
/** Axe wrapper whose Tool base must remain first. */
typedef struct { Tool base; /**< Base tool data; must remain the first field. */ } Axe;
/** Shovel wrapper whose Tool base must remain first. */
typedef struct { Tool base; /**< Base tool data; must remain the first field. */ } Shovel;

/**
 * Initializes a pickaxe with its item type, damage, durability, and effectiveness predicate.
 * @param pickaxe Pickaxe instance to initialize.
 * @return void.
 */
void pickaxe_init(Pickaxe *pickaxe);
/**
 * Initializes an axe with its item type, damage, durability, and effectiveness predicate.
 * @param axe Axe instance to initialize.
 * @return void.
 */
void axe_init(Axe *axe);
/**
 * Initializes a shovel with its item type, damage, durability, and effectiveness predicate.
 * @param shovel Shovel instance to initialize.
 * @return void.
 */
void shovel_init(Shovel *shovel);

/* On the wrong block a tool is only as good as the hand */
/**
 * Returns tool damage when the tool is effective against the block, otherwise hand damage.
 * @param tool Tool whose damage and effectiveness are queried.
 * @param block Block type being tested or damaged.
 * @param handDamage Fallback damage used when the tool is not effective.
 * @return The value produced by the operation.
 */
float tool_get_damage(const Tool *tool, BlockType block, float handDamage);

/**
 * @brief Initializes a stone pickaxe, a faster pickaxe.
 * @param pickaxe Pickaxe instance to initialize.
 * @return void.
 */
void stone_pickaxe_init(Pickaxe *pickaxe);
/**
 * @brief Initializes a stone axe, a faster axe.
 * @param axe Axe instance to initialize.
 * @return void.
 */
void stone_axe_init(Axe *axe);
/**
 * @brief Initializes a stone shovel, a faster shovel.
 * @param shovel Shovel instance to initialize.
 * @return void.
 */
void stone_shovel_init(Shovel *shovel);

/**
 * Checks whether an item type identifies one of the supported tools.
 * @param type Item type to check.
 * @return true when the type is a tool; otherwise false.
 */
static inline bool item_type_is_tool(ItemType type)
{
    return type >= ITEM_TYPE_PICKAXE && type <= ITEM_TYPE_STONE_SHOVEL;
}

#endif
