#ifndef TOOL_OBJECT_H
#define TOOL_OBJECT_H

#include "tool.h"

struct ItemObject;

/* One instance of every tool type, like blockItems in ItemObject */
typedef struct {
    Pickaxe pickaxe;
    Axe axe;
    Shovel shovel;
} ToolObject;

/* Creates the tools, their icons, and registers them in the ItemObject */
bool tool_object_init(ToolObject *tools, struct ItemObject *object);

#endif
