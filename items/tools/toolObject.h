#ifndef TOOL_OBJECT_H
#define TOOL_OBJECT_H

#include "tool.h"

struct ItemObject;

/* One instance of every tool type, like blockItems in ItemObject */
/** Owns one instance of each concrete tool type. */
typedef struct {
    Pickaxe pickaxe; /**< Registered pickaxe instance. */
    Axe axe; /**< Registered axe instance. */
    Shovel shovel; /**< Registered shovel instance. */
    Pickaxe stonePickaxe; /**< Registered stone pickaxe instance. */
    Axe stoneAxe; /**< Registered stone axe instance. */
    Shovel stoneShovel; /**< Registered stone shovel instance. */
} ToolObject;

/* Creates the tools, their icons, and registers them in the ItemObject */
/**
 * Initializes and registers the pickaxe, axe, and shovel instances.
 * @param tools Storage for the concrete tool instances.
 * @param object Item registry that receives the tool.
 * @return The value produced by the operation.
 */
bool tool_object_init(ToolObject *tools, struct ItemObject *object);

#endif
