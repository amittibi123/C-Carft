#ifndef INVENTORY_H
#define INVENTORY_H

#include "../items/item.h"
#include "../items/itemObject.h"
#include "craft.h"

#include <stdbool.h>

#define INVENTORY_BAR_SIZE 9
#define INVENTORY_STORAGE_SIZE 30
#define INVENTORY_CRAFT_WIDTH 2
#define ITEM_STACK_MAX 64
#define TOOL_DURABILITY 250   /* blocks a new tool can break */
/* One id per clickable slot: hotbar, then storage, then 3x3 crafting cells */
#define INVENTORY_SLOT_COUNT (INVENTORY_BAR_SIZE + INVENTORY_STORAGE_SIZE + CRAFT_GRID_SIZE)

/** Represents a quantity of one item type in an inventory slot. */
typedef struct {
    ItemType type;            /**< Type of item stored in the stack. */
    unsigned int amount;      /**< Number of items in the stack. */
    int durability;           /**< Remaining durability; used for tools only. */
} ItemStack;

/** Stores the player's hotbar, storage slots, crafting slots, and currently held stack. */
typedef struct {
    ItemStack bar[INVENTORY_BAR_SIZE];       /**< Items in the quick-access hotbar. */
    ItemStack slots[INVENTORY_STORAGE_SIZE]; /**< Items in the main storage grid. */
    ItemStack craftSlots[CRAFT_GRID_SIZE];   /**< Ingredients by 3x3 cell, row by row; 2x2 crafting uses the top-left cells. */
    bool largeCraft;                         /**< Whether the 3x3 crafting table grid is shown. */
    ItemStack craftResult;                   /**< Preview of the craftable stack; empty when no recipe matches. */
    ItemStack cursorStack;                   /**< Stack currently held by the inventory cursor. */
    int selectedSlot;                        /**< Index of the selected hotbar slot. */
    bool dragging;                           /**< Whether the left button is held after pressing on a slot with a held stack. */
    int dragSlots[INVENTORY_SLOT_COUNT];     /**< Ids of the slots the drag passed over, in order. */
    int dragCount;                           /**< Number of ids in dragSlots. */
    int lastClickSlot;                       /**< Slot id of the previous left click, used for double clicks. */
} Inventory;

/**
 * @brief Initializes an inventory on its first creation.
 * @param inventory Inventory to initialize.
 * @param isFirstTime Whether this is the first initialization.
 * @return void.
 */
void inventory_init(Inventory *inventory, bool isFirstTime);
/**
 * @brief Gets the item type in the selected hotbar slot.
 * @param inventory Inventory to inspect.
 * @return Selected item type, or ITEM_TYPE_NONE for invalid input.
 */
ItemType inventory_get_selected_item(const Inventory *inventory);
/**
 * @brief Selects a hotbar slot.
 * @param inventory Inventory to update.
 * @param slot Zero-based hotbar slot index.
 * @return void.
 */
void inventory_select_hotbar(Inventory *inventory, int slot);
/**
 * @brief Moves the selected hotbar slot one position.
 * @param inventory Inventory to update.
 * @param direction Scroll direction; zero leaves the selection unchanged.
 * @return void.
 */
void inventory_scroll_hotbar(Inventory *inventory, int direction);
/**
 * @brief Adds an amount of an item, rolling back if it cannot all fit.
 * @param inventory Inventory to modify.
 * @param type Item type to add.
 * @param amount Number of items to add.
 * @return true if the full amount was added, otherwise false.
 */
bool inventory_add_item(Inventory *inventory, ItemType type, unsigned int amount);
/**
 * @brief Consumes an amount from the selected hotbar stack.
 * @param inventory Inventory to modify.
 * @param amount Number of items to consume.
 * @return true if consumed, otherwise false.
 */
bool inventory_consume_selected(Inventory *inventory, unsigned int amount);
/* Call after breaking a block. Does nothing if no tool is selected. */
/**
 * @brief Reduces the selected tool's durability and removes it when it breaks.
 * @param inventory Inventory containing the selected tool.
 * @return void.
 */
void inventory_wear_selected_tool(Inventory *inventory);
/**
 * @brief Returns the cursor-held stack to storage or the hotbar when space is available.
 * @param inventory Inventory whose cursor stack should be returned.
 * @return void.
 */
void inventory_return_cursor(Inventory *inventory);
/**
 * @brief Switches to the 3x3 grid of a crafting table.
 *        inventory_return_craft_slots switches back to 2x2.
 * @param inventory Inventory to update.
 * @return void.
 */
void inventory_open_crafting_table(Inventory *inventory);
/**
 * @brief Moves the crafting ingredients back to storage or the hotbar.
 *        A stack that does not fit stays in its crafting slot.
 * @param inventory Inventory whose crafting slots should be emptied.
 * @return void.
 */
void inventory_return_craft_slots(Inventory *inventory);
/**
 * @brief Handles a left button press on a slot. A held stack is placed on release,
 *        so that it can be dragged. A double click gathers all stacks of one type.
 * @param inventory Inventory to update.
 * @param mouseX Mouse x coordinate.
 * @param mouseY Mouse y coordinate.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @param clicks SDL click count of the press; 2 or more is a double click.
 * @return void.
 */
void inventory_handle_click(Inventory *inventory, int mouseX, int mouseY,
                            int screenWidth, int screenHeight, int clicks);
/**
 * @brief Adds the slot under the mouse to the current drag.
 * @param inventory Inventory to update.
 * @param mouseX Mouse x coordinate.
 * @param mouseY Mouse y coordinate.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @return void.
 */
void inventory_handle_drag(Inventory *inventory, int mouseX, int mouseY,
                           int screenWidth, int screenHeight);
/**
 * @brief Handles the left button release: places the held stack on one slot,
 *        or splits it evenly between the dragged slots.
 * @param inventory Inventory to update.
 * @return void.
 */
void inventory_handle_release(Inventory *inventory);
/**
 * @brief Places one item from the cursor into the slot under the mouse.
 *        The slot must be empty or hold the same item with room left.
 * @param inventory Inventory to update.
 * @param mouseX Mouse x coordinate.
 * @param mouseY Mouse y coordinate.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @return void.
 */
void inventory_handle_right_click(Inventory *inventory, int mouseX, int mouseY,
                                  int screenWidth, int screenHeight);
/**
 * @brief Renders the hotbar and optionally the full inventory panel.
 * @param inventory Inventory state to render.
 * @param itemObject Item icon resources.
 * @param isOpen Whether the full inventory is visible.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @param mouseX Mouse x coordinate.
 * @param mouseY Mouse y coordinate.
 * @return void.
 */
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
