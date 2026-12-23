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

struct Tool {
    Item base;                  /* inherits Item, must be first */

    float damage;               /* per second, on the right blocks */
    int maxDurability;          /* not used yet */

    /* "virtual" method: each tool type sets its own */
    bool (*isEffective)(BlockType block);
};

typedef struct { Tool base; } Pickaxe;
typedef struct { Tool base; } Axe;
typedef struct { Tool base; } Shovel;

void pickaxe_init(Pickaxe *pickaxe);
void axe_init(Axe *axe);
void shovel_init(Shovel *shovel);

/* On the wrong block a tool is only as good as the hand */
float tool_get_damage(const Tool *tool, BlockType block, float handDamage);

static inline bool item_type_is_tool(ItemType type)
{
    return type >= ITEM_TYPE_PICKAXE && type < ITEM_TYPE_AMOUNT;
}

#endif
