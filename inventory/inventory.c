#include "inventory.h"
#include "craft.h"

#include <SDL2/SDL_opengl.h>

#include <stddef.h>

#define SLOT_SIZE 52
#define SLOT_GAP 6
#define GRID_COLUMNS 10
#define GRID_ROWS 3
#define DIGIT_PIXEL 2.0f
#define STORAGE_PANEL_TOP 36
#define CRAFT_ARROW_SPACE 64
#define CRAFT_PANEL_PADDING 12
#define CRAFT_PANEL_GAP 8

/* Tools don't stack: each one has its own durability */
static unsigned int stack_max(ItemType type)
{
    return item_type_is_tool(type) ? 1 : ITEM_STACK_MAX;
}

/**
 * @brief Creates an empty item stack.
 * @return An ItemStack initialized to the empty state.
 */
static ItemStack empty_stack(void)
{
    return (ItemStack){ .type = ITEM_TYPE_NONE, .amount = 0 };
}

/**
 * @brief Exchanges the contents of two item stacks.
 * @param a First stack to exchange.
 * @param b Second stack to exchange.
 * @return void.
 */
static void swap_stack(ItemStack *a, ItemStack *b)
{
    ItemStack temporary = *a;
    *a = *b;
    *b = temporary;
}

/**
 * @brief Checks whether a stack is empty or invalid.
 * @param stack Stack to inspect; may be NULL.
 * @return true if the stack is empty or NULL, otherwise false.
 */
static bool stack_is_empty(const ItemStack *stack)
{
    return !stack || stack->amount == 0 || stack->type == ITEM_TYPE_NONE;
}

/**
 * @brief Initializes an inventory on its first creation.
 * @param inventory Inventory to initialize.
 * @param isFirstTime Whether this is the first initialization.
 * @return void.
 */
void inventory_init(Inventory *inventory, bool isFirstTime)
{
    if (!inventory || !isFirstTime)
        return;

    for (int i = 0; i < INVENTORY_BAR_SIZE; i++)
        inventory->bar[i] = empty_stack();

    for (int i = 0; i < INVENTORY_STORAGE_SIZE; i++)
        inventory->slots[i] = empty_stack();

    for (int i = 0; i < CRAFT_GRID_SIZE; i++)
        inventory->craftSlots[i] = empty_stack();

    inventory->largeCraft = false;

    inventory->craftResult = empty_stack();
    inventory->cursorStack = empty_stack();
    inventory->selectedSlot = 0;
    inventory->dragging = false;
    inventory->dragCount = 0;
    inventory->lastClickSlot = -1;
}

/**
 * @brief Gets the item type in the selected hotbar slot.
 * @param inventory Inventory to inspect.
 * @return Selected item type, or ITEM_TYPE_NONE for invalid input.
 */
ItemType inventory_get_selected_item(const Inventory *inventory)
{
    if (!inventory || inventory->selectedSlot < 0 || inventory->selectedSlot >= INVENTORY_BAR_SIZE)
        return ITEM_TYPE_NONE;

    return inventory->bar[inventory->selectedSlot].type;
}

/**
 * @brief Selects a hotbar slot.
 * @param inventory Inventory to update.
 * @param slot Zero-based hotbar slot index.
 * @return void.
 */
void inventory_select_hotbar(Inventory *inventory, int slot)
{
    if (!inventory || slot < 0 || slot >= INVENTORY_BAR_SIZE)
        return;

    inventory->selectedSlot = slot;
}

/**
 * @brief Moves the selected hotbar slot one position.
 * @param inventory Inventory to update.
 * @param direction Scroll direction; zero leaves the selection unchanged.
 * @return void.
 */
void inventory_scroll_hotbar(Inventory *inventory, int direction)
{
    if (!inventory || direction == 0)
        return;

    int next = inventory->selectedSlot + (direction > 0 ? -1 : 1);
    if (next < 0)
        next = INVENTORY_BAR_SIZE - 1;
    if (next >= INVENTORY_BAR_SIZE)
        next = 0;
    inventory->selectedSlot = next;
}

/**
 * @brief Adds as many matching items as possible to an existing stack.
 * @param stack Destination stack.
 * @param type Item type to add.
 * @param remaining Pointer to the amount still needing placement; updated on success.
 * @return true if at least one item was added, otherwise false.
 */
static bool add_to_stack(ItemStack *stack, ItemType type, unsigned int *remaining)
{
    if (!stack || !remaining || *remaining == 0 || stack->type != type || stack->amount >= stack_max(type))
        return false;

    unsigned int freeSpace = stack_max(type) - stack->amount;
    unsigned int added = (*remaining < freeSpace) ? *remaining : freeSpace;
    stack->amount += added;
    *remaining -= added;
    return added > 0;
}

/**
 * @brief Places items into an empty stack up to its stack limit.
 * @param stack Destination stack.
 * @param type Item type to place.
 * @param remaining Pointer to the amount still needing placement; updated on success.
 * @return true if at least one item was placed, otherwise false.
 */
static bool put_in_empty_stack(ItemStack *stack, ItemType type, unsigned int *remaining)
{
    if (!stack || !remaining || *remaining == 0 || !stack_is_empty(stack))
        return false;

    unsigned int added = (*remaining < stack_max(type)) ? *remaining : stack_max(type);
    stack->type = type;
    stack->amount = added;
    stack->durability = item_type_is_tool(type) ? TOOL_DURABILITY : 0;
    *remaining -= added;
    return added > 0;
}

/**
 * @brief Adds an amount of an item to the inventory, rolling back if it cannot all fit.
 * @param inventory Inventory to modify.
 * @param type Item type to add.
 * @param amount Number of items to add.
 * @return true if the full amount was added, otherwise false.
 */
bool inventory_add_item(Inventory *inventory, ItemType type, unsigned int amount)
{
    if (!inventory || type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT || amount == 0)
        return false;

    Inventory backup = *inventory;
    unsigned int remaining = amount;

    /* Fill existing stacks first. */
    for (int i = 0; i < INVENTORY_BAR_SIZE && remaining > 0; i++)
        add_to_stack(&inventory->bar[i], type, &remaining);
    for (int i = 0; i < INVENTORY_STORAGE_SIZE && remaining > 0; i++)
        add_to_stack(&inventory->slots[i], type, &remaining);

    /* Then use empty storage slots, followed by the hotbar. */
    for (int i = 0; i < INVENTORY_STORAGE_SIZE && remaining > 0; i++)
        put_in_empty_stack(&inventory->slots[i], type, &remaining);
    for (int i = 0; i < INVENTORY_BAR_SIZE && remaining > 0; i++)
        put_in_empty_stack(&inventory->bar[i], type, &remaining);

    if (remaining != 0) {
        *inventory = backup;
        return false;
    }

    return true;
}

/**
 * @brief Consumes an amount from the selected hotbar stack.
 * @param inventory Inventory to modify.
 * @param amount Number of items to consume.
 * @return true if the amount was consumed, otherwise false.
 */
bool inventory_consume_selected(Inventory *inventory, unsigned int amount)
{
    if (!inventory || amount == 0 || inventory->selectedSlot < 0 || inventory->selectedSlot >= INVENTORY_BAR_SIZE)
        return false;

    ItemStack *stack = &inventory->bar[inventory->selectedSlot];
    if (stack_is_empty(stack) || stack->amount < amount)
        return false;

    stack->amount -= amount;
    if (stack->amount == 0)
        *stack = empty_stack();

    return true;
}

/**
 * @brief Reduces the durability of the selected tool and removes it when it breaks.
 * @param inventory Inventory containing the selected tool.
 * @return void.
 */
void inventory_wear_selected_tool(Inventory *inventory)
{
    if (!inventory || inventory->selectedSlot < 0 || inventory->selectedSlot >= INVENTORY_BAR_SIZE)
        return;

    ItemStack *stack = &inventory->bar[inventory->selectedSlot];
    if (stack_is_empty(stack) || !item_type_is_tool(stack->type))
        return;

    if (--stack->durability <= 0)
        *stack = empty_stack();   /* the tool broke */
}

/* Moves a whole stack, keeping its durability */
static bool move_to_empty(ItemStack *target, ItemStack *source)
{
    if (!stack_is_empty(target))
        return false;

    *target = *source;
    *source = empty_stack();
    return true;
}

/**
 * @brief Moves a stack into storage or the hotbar when space is available.
 * @param inventory Inventory receiving the stack.
 * @param stack Stack to move; emptied on success, unchanged otherwise.
 * @return void.
 */
static void return_stack(Inventory *inventory, ItemStack *stack)
{
    if (stack_is_empty(stack))
        return;

    /* inventory_add_item would give a tool full durability again */
    if (item_type_is_tool(stack->type)) {
        for (int i = 0; i < INVENTORY_STORAGE_SIZE; i++)
            if (move_to_empty(&inventory->slots[i], stack))
                return;
        for (int i = 0; i < INVENTORY_BAR_SIZE; i++)
            if (move_to_empty(&inventory->bar[i], stack))
                return;
        return;
    }

    if (inventory_add_item(inventory, stack->type, stack->amount))
        *stack = empty_stack();
}

/**
 * @brief Returns the cursor-held stack to storage or the hotbar when space is available.
 * @param inventory Inventory whose cursor stack should be returned.
 * @return void.
 */
void inventory_return_cursor(Inventory *inventory)
{
    if (!inventory)
        return;

    /* The inventory is closing, so a drag in progress is cancelled. */
    inventory->dragging = false;
    inventory->lastClickSlot = -1;
    return_stack(inventory, &inventory->cursorStack);
}

/**
 * @brief Gets the width of the crafting grid currently shown.
 * @param inventory Inventory to inspect.
 * @return 3 at a crafting table, otherwise 2.
 */
static int craft_width(const Inventory *inventory)
{
    return inventory->largeCraft ? CRAFT_GRID_WIDTH : INVENTORY_CRAFT_WIDTH;
}

/**
 * @brief Refreshes the crafting result preview from the crafting slots.
 * @param inventory Inventory to update.
 * @return void.
 */
static void update_craft_result(Inventory *inventory)
{
    ItemType grid[CRAFT_GRID_SIZE] = { ITEM_TYPE_NONE };
    int width = craft_width(inventory);

    /* Only the cells that are shown take part in the recipe. */
    for (int row = 0; row < width; row++) {
        for (int column = 0; column < width; column++) {
            int cell = row * CRAFT_GRID_WIDTH + column;

            if (!stack_is_empty(&inventory->craftSlots[cell]))
                grid[cell] = inventory->craftSlots[cell].type;
        }
    }

    inventory->craftResult = empty_stack();

    CraftResult result;
    if (!craft_find(grid, &result))
        return;

    inventory->craftResult.type = result.type;
    inventory->craftResult.amount = result.amount;
    inventory->craftResult.durability = item_type_is_tool(result.type) ? TOOL_DURABILITY : 0;
}

/**
 * @brief Moves the crafted stack to the cursor and uses one item from each
 *        filled crafting slot. Does nothing if the cursor cannot hold the result.
 * @param inventory Inventory to update.
 * @return void.
 */
static void take_craft_result(Inventory *inventory)
{
    ItemStack *result = &inventory->craftResult;
    ItemStack *cursor = &inventory->cursorStack;

    if (stack_is_empty(result))
        return;

    if (stack_is_empty(cursor))
        *cursor = *result;
    else if (cursor->type == result->type && cursor->amount + result->amount <= stack_max(result->type))
        cursor->amount += result->amount;
    else
        return;

    int width = craft_width(inventory);

    for (int row = 0; row < width; row++) {
        for (int column = 0; column < width; column++) {
            ItemStack *slot = &inventory->craftSlots[row * CRAFT_GRID_WIDTH + column];

            if (!stack_is_empty(slot) && --slot->amount == 0)
                *slot = empty_stack();
        }
    }

    update_craft_result(inventory);
}

/**
 * @brief Moves the crafting ingredients back to storage or the hotbar.
 *        A stack that does not fit stays in its crafting slot.
 * @param inventory Inventory whose crafting slots should be emptied.
 * @return void.
 */
void inventory_return_craft_slots(Inventory *inventory)
{
    if (!inventory)
        return;

    for (int i = 0; i < CRAFT_GRID_SIZE; i++)
        return_stack(inventory, &inventory->craftSlots[i]);

    inventory->largeCraft = false;
    update_craft_result(inventory);
}

/**
 * @brief Switches to the 3x3 grid of a crafting table.
 * @param inventory Inventory to update.
 * @return void.
 */
void inventory_open_crafting_table(Inventory *inventory)
{
    if (!inventory)
        return;

    inventory->largeCraft = true;
    update_craft_result(inventory);
}

/**
 * @brief Calculates the top-left position of the centered hotbar.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @param startX Receives the hotbar's left coordinate.
 * @param y Receives the hotbar's top coordinate.
 * @return void.
 */
static void hotbar_geometry(int screenWidth, int screenHeight, int *startX, int *y)
{
    int width = INVENTORY_BAR_SIZE * SLOT_SIZE + (INVENTORY_BAR_SIZE - 1) * SLOT_GAP;
    *startX = (screenWidth - width) / 2;
    *y = screenHeight - SLOT_SIZE - 24;
}

/**
 * @brief Calculates the top-left position of the centered storage grid.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @param startX Receives the grid's left coordinate.
 * @param startY Receives the grid's top coordinate.
 * @return void.
 */
static void storage_geometry(int screenWidth, int screenHeight, int *startX, int *startY)
{
    int width = GRID_COLUMNS * SLOT_SIZE + (GRID_COLUMNS - 1) * SLOT_GAP;
    int height = GRID_ROWS * SLOT_SIZE + (GRID_ROWS - 1) * SLOT_GAP;
    *startX = (screenWidth - width) / 2;
    *startY = (screenHeight - height) / 2 - 22;
}

/**
 * @brief Calculates the positions of the crafting grid and result slot above the storage panel.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @param columns Width and height of the crafting grid in slots.
 * @param startX Receives the crafting grid's left coordinate.
 * @param startY Receives the crafting grid's top coordinate.
 * @param resultX Receives the result slot's left coordinate.
 * @param resultY Receives the result slot's top coordinate.
 * @return void.
 */
static void craft_geometry(int screenWidth, int screenHeight, int columns,
                           int *startX, int *startY, int *resultX, int *resultY)
{
    int gridSize = columns * SLOT_SIZE + (columns - 1) * SLOT_GAP;
    int width = gridSize + CRAFT_ARROW_SPACE + SLOT_SIZE;
    int storageX, storageY;

    storage_geometry(screenWidth, screenHeight, &storageX, &storageY);

    *startX = (screenWidth - width) / 2;
    *startY = storageY - STORAGE_PANEL_TOP - CRAFT_PANEL_GAP - CRAFT_PANEL_PADDING - gridSize;
    *resultX = *startX + gridSize + CRAFT_ARROW_SPACE;
    *resultY = *startY + (gridSize - SLOT_SIZE) / 2;
}

/**
 * @brief Draws a filled rectangle using the supplied RGBA color.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @param width Rectangle width.
 * @param height Rectangle height.
 * @param r Red color component.
 * @param g Green color component.
 * @param b Blue color component.
 * @param a Alpha component.
 * @return void.
 */
static void draw_rect(float x, float y, float width, float height, float r, float g, float b, float a)
{
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
}

/**
 * @brief Draws an item icon using its texture or fallback color.
 * @param itemObject Item object containing icon resources.
 * @param type Item type whose icon should be drawn.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @param size Icon width and height.
 * @return void.
 */
static void draw_item_icon(const ItemObject *itemObject, ItemType type, float x, float y, float size)
{
    if (type <= ITEM_TYPE_NONE || type >= ITEM_TYPE_AMOUNT)
        return;

    GLuint texture = item_object_get_icon(itemObject, type);
    if (texture != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texture);
        glColor4f(1, 1, 1, 1);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 1); glVertex2f(x, y);
        glTexCoord2f(1, 1); glVertex2f(x + size, y);
        glTexCoord2f(1, 0); glVertex2f(x + size, y + size);
        glTexCoord2f(0, 0); glVertex2f(x, y + size);
        glEnd();
        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
    } else {
        float r, g, b;
        item_object_get_icon_color(type, &r, &g, &b);
        draw_rect(x, y, size, size, r, g, b, 1.0f);
        draw_rect(x + 3, y + 3, size - 6, size - 6, r * 1.12f, g * 1.12f, b * 1.12f, 1.0f);
    }
}

/* Each digit is 3x5 pixels; every row is 3 bits */
static const unsigned char digit_rows[10][5] = {
    {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7}, {5,5,7,1,1},
    {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,1,1}, {7,5,7,5,7}, {7,5,7,1,7}
};

/**
 * @brief Draws one 3-by-5 bitmap digit.
 * @param digit Digit value from 0 through 9.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @param r Red color component.
 * @param g Green color component.
 * @param b Blue color component.
 * @return void.
 */
static void draw_digit(int digit, float x, float y, float r, float g, float b)
{
    for (int row = 0; row < 5; row++)
        for (int column = 0; column < 3; column++)
            if (digit_rows[digit][row] & (4 >> column))
                draw_rect(x + column * DIGIT_PIXEL, y + row * DIGIT_PIXEL,
                          DIGIT_PIXEL, DIGIT_PIXEL, r, g, b, 1.0f);
}

/* Draws a number so that it ends at (right, bottom), with a shadow */
static void draw_number(unsigned int value, float right, float bottom,
                        float r, float g, float b)
{
    float x = right - 3 * DIGIT_PIXEL;
    float y = bottom - 5 * DIGIT_PIXEL;

    do {
        int digit = (int)(value % 10);
        draw_digit(digit, x + DIGIT_PIXEL, y + DIGIT_PIXEL, 0.0f, 0.0f, 0.0f);
        draw_digit(digit, x, y, r, g, b);
        value /= 10;
        x -= 4 * DIGIT_PIXEL;
    } while (value > 0);
}

/**
 * @brief Draws an item stack icon and its amount or tool durability.
 * @param itemObject Item object containing icon resources.
 * @param stack Stack to draw.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @return void.
 */
static void draw_stack(
    const ItemObject *itemObject,
    const ItemStack *stack,
    int x,
    int y
)
{
    if (stack_is_empty(stack))
        return;

    draw_item_icon(itemObject, stack->type, (float)x + 8.0f, (float)y + 8.0f, SLOT_SIZE - 16.0f);

    float right = (float)(x + SLOT_SIZE - 5);
    float bottom = (float)(y + SLOT_SIZE - 5);

    if (item_type_is_tool(stack->type)) {
        /* Green when new, red when almost broken */
        float left = (float)stack->durability / TOOL_DURABILITY;
        draw_number((unsigned int)stack->durability, right, bottom,
                    1.0f - left * 0.7f, 0.3f + left * 0.7f, 0.3f);
    } else {
        draw_number(stack->amount, right, bottom, 1.0f, 1.0f, 1.0f);
    }
}

/**
 * @brief Checks whether a mouse position lies inside an inventory slot.
 * @param mouseX Mouse x coordinate.
 * @param mouseY Mouse y coordinate.
 * @param x Slot left coordinate.
 * @param y Slot top coordinate.
 * @return true if the point is inside the slot, otherwise false.
 */
static bool point_in_slot(int mouseX, int mouseY, int x, int y)
{
    return mouseX >= x && mouseX < x + SLOT_SIZE && mouseY >= y && mouseY < y + SLOT_SIZE;
}

/**
 * @brief Gets the stack of a slot id.
 * @param inventory Inventory owning the slots.
 * @param id Slot id from 0 to INVENTORY_SLOT_COUNT - 1.
 * @return The stack of the slot.
 */
static ItemStack *slot_stack(Inventory *inventory, int id)
{
    if (id < INVENTORY_BAR_SIZE)
        return &inventory->bar[id];

    id -= INVENTORY_BAR_SIZE;
    if (id < INVENTORY_STORAGE_SIZE)
        return &inventory->slots[id];

    return &inventory->craftSlots[id - INVENTORY_STORAGE_SIZE];
}

/**
 * @brief Finds the hotbar, storage, or crafting slot under the mouse.
 * @param inventory Inventory owning the slots.
 * @param mouseX Mouse x coordinate.
 * @param mouseY Mouse y coordinate.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @return The slot id, or -1 if there is no slot under the mouse.
 */
static int slot_at(const Inventory *inventory, int mouseX, int mouseY,
                   int screenWidth, int screenHeight)
{
    int startX, y;
    hotbar_geometry(screenWidth, screenHeight, &startX, &y);

    for (int i = 0; i < INVENTORY_BAR_SIZE; i++) {
        int slotX = startX + i * (SLOT_SIZE + SLOT_GAP);
        if (point_in_slot(mouseX, mouseY, slotX, y))
            return i;
    }

    int gridX, gridY;
    storage_geometry(screenWidth, screenHeight, &gridX, &gridY);

    for (int i = 0; i < INVENTORY_STORAGE_SIZE; i++) {
        int column = i % GRID_COLUMNS;
        int row = i / GRID_COLUMNS;
        int slotX = gridX + column * (SLOT_SIZE + SLOT_GAP);
        int slotY = gridY + row * (SLOT_SIZE + SLOT_GAP);

        if (point_in_slot(mouseX, mouseY, slotX, slotY))
            return INVENTORY_BAR_SIZE + i;
    }

    int craftX, craftY, resultX, resultY;
    int width = craft_width(inventory);
    craft_geometry(screenWidth, screenHeight, width, &craftX, &craftY, &resultX, &resultY);

    for (int i = 0; i < width * width; i++) {
        int slotX = craftX + (i % width) * (SLOT_SIZE + SLOT_GAP);
        int slotY = craftY + (i / width) * (SLOT_SIZE + SLOT_GAP);

        if (point_in_slot(mouseX, mouseY, slotX, slotY))
            return INVENTORY_BAR_SIZE + INVENTORY_STORAGE_SIZE +
                   (i / width) * CRAFT_GRID_WIDTH + i % width;
    }

    return -1;
}

/**
 * @brief Checks whether items of the held stack can be added to a slot.
 * @param slot Destination stack.
 * @param held Stack being placed; must not be empty.
 * @return true if the slot is empty or holds the same type with room left.
 */
static bool slot_accepts(const ItemStack *slot, const ItemStack *held)
{
    return stack_is_empty(slot) ||
           (slot->type == held->type && slot->amount < stack_max(slot->type));
}

/**
 * @brief Moves up to an amount of items between stacks that are compatible.
 * @param slot Destination, accepted by slot_accepts.
 * @param source Stack giving the items; emptied when nothing is left.
 * @param amount Largest number of items to move.
 * @return void.
 */
static void move_items(ItemStack *slot, ItemStack *source, unsigned int amount)
{
    if (stack_is_empty(slot)) {
        *slot = *source;   /* copies the durability of a tool */
        slot->amount = 0;
    }

    unsigned int room = stack_max(slot->type) - slot->amount;
    if (amount > room)
        amount = room;
    if (amount > source->amount)
        amount = source->amount;

    slot->amount += amount;
    source->amount -= amount;
    if (source->amount == 0)
        *source = empty_stack();
}

/**
 * @brief Places the whole held stack on a slot: merges equal types, otherwise swaps.
 * @param inventory Inventory holding the cursor stack.
 * @param slot Stack that was clicked.
 * @return void.
 */
static void place_stack(Inventory *inventory, ItemStack *slot)
{
    ItemStack *cursor = &inventory->cursorStack;

    /* Tools never merge, so two tools of one type are swapped. */
    if (!stack_is_empty(slot) && slot->type == cursor->type && !item_type_is_tool(slot->type)) {
        if (slot->amount < stack_max(slot->type))
            move_items(slot, cursor, cursor->amount);
        return;
    }

    swap_stack(cursor, slot);
}

/**
 * @brief Collects stacks of the same type into one slot until it is full.
 *        Partial stacks are used before full ones.
 * @param inventory Inventory to update.
 * @param targetId Slot id that receives the items.
 * @return void.
 */
static void gather_stacks(Inventory *inventory, int targetId)
{
    ItemStack *target = slot_stack(inventory, targetId);

    /* The first click of the double click picked the stack up: put it back. */
    if (stack_is_empty(target))
        swap_stack(target, &inventory->cursorStack);

    if (stack_is_empty(target) || item_type_is_tool(target->type))
        return;

    int width = craft_width(inventory);

    for (int pass = 0; pass < 2; pass++) {
        for (int id = 0; id < INVENTORY_SLOT_COUNT; id++) {
            int cell = id - INVENTORY_BAR_SIZE - INVENTORY_STORAGE_SIZE;

            /* Cells outside the shown grid are left alone. */
            if (cell >= 0 && (cell / CRAFT_GRID_WIDTH >= width || cell % CRAFT_GRID_WIDTH >= width))
                continue;

            ItemStack *source = slot_stack(inventory, id);
            if (id == targetId || stack_is_empty(source) || source->type != target->type)
                continue;

            if (pass == 0 && source->amount >= stack_max(source->type))
                continue;

            if (target->amount < stack_max(target->type))
                move_items(target, source, source->amount);
        }
    }
}

/**
 * @brief Handles a left button press on a slot or on the crafting result.
 * @param inventory Inventory to update.
 * @param mouseX Mouse x coordinate.
 * @param mouseY Mouse y coordinate.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @param clicks SDL click count of the press.
 * @return void.
 */
void inventory_handle_click(Inventory *inventory, int mouseX, int mouseY,
                            int screenWidth, int screenHeight, int clicks)
{
    if (!inventory)
        return;

    int id = slot_at(inventory, mouseX, mouseY, screenWidth, screenHeight);

    if (id < 0) {
        inventory->lastClickSlot = -1;

        int craftX, craftY, resultX, resultY;
        craft_geometry(screenWidth, screenHeight, craft_width(inventory),
                       &craftX, &craftY, &resultX, &resultY);

        if (point_in_slot(mouseX, mouseY, resultX, resultY))
            take_craft_result(inventory);
        return;
    }

    if (clicks >= 2 && id == inventory->lastClickSlot) {
        inventory->lastClickSlot = -1;
        gather_stacks(inventory, id);
        update_craft_result(inventory);
        return;
    }

    inventory->lastClickSlot = id;

    if (stack_is_empty(&inventory->cursorStack)) {
        swap_stack(&inventory->cursorStack, slot_stack(inventory, id));
        update_craft_result(inventory);
        return;
    }

    /* Wait for the release to know whether this is a click or a drag. */
    inventory->dragging = true;
    inventory->dragSlots[0] = id;
    inventory->dragCount = 1;
}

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
                           int screenWidth, int screenHeight)
{
    if (!inventory || !inventory->dragging)
        return;

    int id = slot_at(inventory, mouseX, mouseY, screenWidth, screenHeight);
    if (id < 0 || inventory->dragCount >= INVENTORY_SLOT_COUNT)
        return;

    for (int i = 0; i < inventory->dragCount; i++)
        if (inventory->dragSlots[i] == id)
            return;

    inventory->dragSlots[inventory->dragCount++] = id;
}

/**
 * @brief Finishes a click or a drag when the left button is released.
 * @param inventory Inventory to update.
 * @return void.
 */
void inventory_handle_release(Inventory *inventory)
{
    if (!inventory || !inventory->dragging)
        return;

    inventory->dragging = false;

    ItemStack *cursor = &inventory->cursorStack;
    if (stack_is_empty(cursor))
        return;

    if (inventory->dragCount == 1) {
        place_stack(inventory, slot_stack(inventory, inventory->dragSlots[0]));
        update_craft_result(inventory);
        return;
    }

    unsigned int targets = 0;
    for (int i = 0; i < inventory->dragCount; i++)
        if (slot_accepts(slot_stack(inventory, inventory->dragSlots[i]), cursor))
            targets++;

    if (targets == 0)
        return;

    /* With fewer items than slots, the first slots get one item each. */
    unsigned int share = cursor->amount / targets;
    if (share == 0)
        share = 1;

    for (int i = 0; i < inventory->dragCount && !stack_is_empty(cursor); i++) {
        ItemStack *slot = slot_stack(inventory, inventory->dragSlots[i]);
        if (slot_accepts(slot, cursor))
            move_items(slot, cursor, share);
    }

    update_craft_result(inventory);
}

/**
 * @brief Places one item from the cursor into the slot under the mouse.
 * @param inventory Inventory to update.
 * @param mouseX Mouse x coordinate.
 * @param mouseY Mouse y coordinate.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @return void.
 */
void inventory_handle_right_click(Inventory *inventory, int mouseX, int mouseY,
                                  int screenWidth, int screenHeight)
{
    if (!inventory || inventory->dragging || stack_is_empty(&inventory->cursorStack))
        return;

    int id = slot_at(inventory, mouseX, mouseY, screenWidth, screenHeight);
    if (id < 0 || !slot_accepts(slot_stack(inventory, id), &inventory->cursorStack))
        return;

    move_items(slot_stack(inventory, id), &inventory->cursorStack, 1);
    update_craft_result(inventory);
}

/**
 * @brief Draws one slot of the inventory panel with its stack.
 * @param itemObject Item object containing icon resources.
 * @param stack Stack shown in the slot.
 * @param x Left coordinate.
 * @param y Top coordinate.
 * @param brightness Value added to the slot's base colors.
 * @return void.
 */
static void draw_slot(const ItemObject *itemObject, const ItemStack *stack, int x, int y, float brightness)
{
    draw_rect((float)x, (float)y, SLOT_SIZE, SLOT_SIZE, 0.20f + brightness, 0.22f + brightness, 0.25f + brightness, 1.0f);
    draw_rect((float)x + 2, (float)y + 2, SLOT_SIZE - 4, SLOT_SIZE - 4, 0.10f + brightness, 0.11f + brightness, 0.13f + brightness, 1.0f);
    draw_stack(itemObject, stack, x, y);
}

/**
 * @brief Draws the crafting panel: the ingredient grid, an arrow, and the result slot.
 * @param inventory Inventory holding the crafting slots.
 * @param itemObject Item object containing icon resources.
 * @param screenWidth Screen width in pixels.
 * @param screenHeight Screen height in pixels.
 * @param brightness Value added to the panel's base colors.
 * @return void.
 */
static void draw_craft_panel(const Inventory *inventory, const ItemObject *itemObject,
                             int screenWidth, int screenHeight, float brightness)
{
    int craftX, craftY, resultX, resultY;
    int width = craft_width(inventory);
    craft_geometry(screenWidth, screenHeight, width, &craftX, &craftY, &resultX, &resultY);

    int gridSize = width * SLOT_SIZE + (width - 1) * SLOT_GAP;

    draw_rect(
        (float)(craftX - CRAFT_PANEL_PADDING), (float)(craftY - CRAFT_PANEL_PADDING),
        (float)(resultX + SLOT_SIZE - craftX + 2 * CRAFT_PANEL_PADDING),
        (float)(gridSize + 2 * CRAFT_PANEL_PADDING),
        0.055f + brightness, 0.065f + brightness, 0.08f + brightness, 0.94f
    );

    for (int i = 0; i < width * width; i++) {
        int x = craftX + (i % width) * (SLOT_SIZE + SLOT_GAP);
        int y = craftY + (i / width) * (SLOT_SIZE + SLOT_GAP);
        int cell = (i / width) * CRAFT_GRID_WIDTH + i % width;
        draw_slot(itemObject, &inventory->craftSlots[cell], x, y, brightness);
    }

    /* Arrow pointing from the grid to the result */
    float arrowX = (float)(craftX + gridSize + 16);
    float arrowY = (float)(craftY + gridSize / 2);

    draw_rect(arrowX, arrowY - 4, 20, 8, 0.9f, 0.9f, 0.9f, 1.0f);
    glBegin(GL_TRIANGLES);
    glVertex2f(arrowX + 20, arrowY - 12);
    glVertex2f(arrowX + 34, arrowY);
    glVertex2f(arrowX + 20, arrowY + 12);
    glEnd();

    draw_slot(itemObject, &inventory->craftResult, resultX, resultY, brightness);
}

/**
 * @brief Renders the hotbar and, when open, the storage inventory and cursor stack.
 * @param inventory Inventory state to render.
 * @param itemObject Item object containing icon resources.
 * @param isOpen Whether the full inventory panel is visible.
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
)
{
    if (!inventory || !itemObject)
        return;

    const float brightes = 0.3f;

    /*
     * The 3D world/model renderers change OpenGL state. Save the complete
     * fixed-function state so the UI is independent of whichever state the
     * previous renderer left behind.
     */
    glPushAttrib(GL_ALL_ATTRIB_BITS);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, screenWidth, screenHeight, 0, -1, 1);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    int barX, barY;
    hotbar_geometry(screenWidth, screenHeight, &barX, &barY);
    int barWidth = INVENTORY_BAR_SIZE * SLOT_SIZE + (INVENTORY_BAR_SIZE - 1) * SLOT_GAP;

    if (isOpen) {
        int gridX, gridY;
        storage_geometry(screenWidth, screenHeight, &gridX, &gridY);
        int panelWidth = GRID_COLUMNS * SLOT_SIZE + (GRID_COLUMNS - 1) * SLOT_GAP + 36;
        int panelHeight = GRID_ROWS * SLOT_SIZE + (GRID_ROWS - 1) * SLOT_GAP + 72;
        draw_rect(
            (float)(gridX - 18), (float)(gridY - STORAGE_PANEL_TOP),
            (float)panelWidth, (float)panelHeight,
            0.055f + brightes, 0.065f + brightes, 0.08f + brightes, 0.94f
        );

        for (int i = 0; i < INVENTORY_STORAGE_SIZE; i++) {
            int column = i % GRID_COLUMNS;
            int row = i / GRID_COLUMNS;
            int x = gridX + column * (SLOT_SIZE + SLOT_GAP);
            int y = gridY + row * (SLOT_SIZE + SLOT_GAP);
            draw_slot(itemObject, &inventory->slots[i], x, y, brightes);
        }

        draw_craft_panel(inventory, itemObject, screenWidth, screenHeight, brightes);
    }

    draw_rect((float)(barX - 10), (float)(barY - 10), (float)(barWidth + 20), (float)(SLOT_SIZE + 20), 0.04f + brightes, 0.045f + brightes, 0.055f + brightes, 0.78f);

    for (int i = 0; i < INVENTORY_BAR_SIZE; i++) {
        int x = barX + i * (SLOT_SIZE + SLOT_GAP);
        bool selected = i == inventory->selectedSlot;
        draw_rect((float)x, (float)barY, SLOT_SIZE, SLOT_SIZE,
            selected ? 0.95f : 0.25f,
            selected ? 0.78f : 0.27f,
            selected ? 0.25f : 0.30f,
            1.0f);
        draw_rect((float)x + 3, (float)barY + 3, SLOT_SIZE - 6, SLOT_SIZE - 6, 0.10f + brightes, 0.11f + brightes, 0.13f + brightes, 1.0f);
        draw_stack(itemObject, &inventory->bar[i], x, barY);
    }

    if (isOpen && !stack_is_empty(&inventory->cursorStack))
        draw_stack(itemObject, &inventory->cursorStack, mouseX - SLOT_SIZE / 2, mouseY - SLOT_SIZE / 2);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}
