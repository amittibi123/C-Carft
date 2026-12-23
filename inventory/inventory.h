#ifndef INVENTORY_H
#define INVENTORY_H

#include "../items/item.h"
#include "../items/itemObject.h"

#include <stdbool.h>

#define INVENTORY_BAR_SIZE 9
#define INVENTORY_STORAGE_SIZE 30
#define ITEM_STACK_MAX 64
#define TOOL_DURABILITY 250   /* blocks a new tool can break */

typedef struct {
    ItemType type;
    unsigned int amount;
    int durability;           /* tools only */
} ItemStack;

typedef struct {
    ItemStack bar[INVENTORY_BAR_SIZE];
    ItemStack slots[INVENTORY_STORAGE_SIZE];
    ItemStack cursorStack;
    int selectedSlot;
} Inventory;

void inventory_init(Inventory *inventory, bool isFirstTime);
ItemType inventory_get_selected_item(const Inventory *inventory);
void inventory_select_hotbar(Inventory *inventory, int slot);
void inventory_scroll_hotbar(Inventory *inventory, int direction);
bool inventory_add_item(Inventory *inventory, ItemType type, unsigned int amount);
bool inventory_consume_selected(Inventory *inventory, unsigned int amount);
/* Call after breaking a block. Does nothing if no tool is selected. */
void inventory_wear_selected_tool(Inventory *inventory);
void inventory_return_cursor(Inventory *inventory);
void inventory_handle_click(Inventory *inventory, int mouseX, int mouseY, int screenWidth, int screenHeight);
void inventory_draw(
    const Inventory *inventory,
    const ItemObject *itemObject,
    bool isOpen,
    int screenWidth,
    int screenHeight,
    int mouseX,
    int mouseY
);

#endif
