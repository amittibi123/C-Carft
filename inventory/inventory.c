#include "inventory.h"

#include <SDL2/SDL_opengl.h>

#include <stddef.h>

#define SLOT_SIZE 52
#define SLOT_GAP 6
#define GRID_COLUMNS 10
#define GRID_ROWS 3

static ItemStack empty_stack(void)
{
    return (ItemStack){ .type = ITEM_TYPE_NONE, .amount = 0 };
}

static void swap_stack(ItemStack *a, ItemStack *b)
{
    ItemStack temporary = *a;
    *a = *b;
    *b = temporary;
}

static bool stack_is_empty(const ItemStack *stack)
{
    return !stack || stack->amount == 0 || stack->type == ITEM_TYPE_NONE;
}

void inventory_init(Inventory *inventory)
{
    if (!inventory)
        return;

    for (int i = 0; i < INVENTORY_BAR_SIZE; i++)
        inventory->bar[i] = empty_stack();

    for (int i = 0; i < INVENTORY_STORAGE_SIZE; i++)
        inventory->slots[i] = empty_stack();

    inventory->cursorStack = empty_stack();
    inventory->selectedSlot = 0;
}

ItemType inventory_get_selected_item(const Inventory *inventory)
{
    if (!inventory || inventory->selectedSlot < 0 || inventory->selectedSlot >= INVENTORY_BAR_SIZE)
        return ITEM_TYPE_NONE;

    return inventory->bar[inventory->selectedSlot].type;
}

void inventory_select_hotbar(Inventory *inventory, int slot)
{
    if (!inventory || slot < 0 || slot >= INVENTORY_BAR_SIZE)
        return;

    inventory->selectedSlot = slot;
}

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

static bool add_to_stack(ItemStack *stack, ItemType type, unsigned int *remaining)
{
    if (!stack || !remaining || *remaining == 0 || stack->type != type || stack->amount >= ITEM_STACK_MAX)
        return false;

    unsigned int freeSpace = ITEM_STACK_MAX - stack->amount;
    unsigned int added = (*remaining < freeSpace) ? *remaining : freeSpace;
    stack->amount += added;
    *remaining -= added;
    return added > 0;
}

static bool put_in_empty_stack(ItemStack *stack, ItemType type, unsigned int *remaining)
{
    if (!stack || !remaining || *remaining == 0 || !stack_is_empty(stack))
        return false;

    unsigned int added = (*remaining < ITEM_STACK_MAX) ? *remaining : ITEM_STACK_MAX;
    stack->type = type;
    stack->amount = added;
    *remaining -= added;
    return added > 0;
}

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

void inventory_return_cursor(Inventory *inventory)
{
    if (!inventory || stack_is_empty(&inventory->cursorStack))
        return;

    if (inventory_add_item(inventory, inventory->cursorStack.type, inventory->cursorStack.amount))
        inventory->cursorStack = empty_stack();
}

static void hotbar_geometry(int screenWidth, int screenHeight, int *startX, int *y)
{
    int width = INVENTORY_BAR_SIZE * SLOT_SIZE + (INVENTORY_BAR_SIZE - 1) * SLOT_GAP;
    *startX = (screenWidth - width) / 2;
    *y = screenHeight - SLOT_SIZE - 24;
}

static void storage_geometry(int screenWidth, int screenHeight, int *startX, int *startY)
{
    int width = GRID_COLUMNS * SLOT_SIZE + (GRID_COLUMNS - 1) * SLOT_GAP;
    int height = GRID_ROWS * SLOT_SIZE + (GRID_ROWS - 1) * SLOT_GAP;
    *startX = (screenWidth - width) / 2;
    *startY = (screenHeight - height) / 2 - 22;
}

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
}

static bool point_in_slot(int mouseX, int mouseY, int x, int y)
{
    return mouseX >= x && mouseX < x + SLOT_SIZE && mouseY >= y && mouseY < y + SLOT_SIZE;
}

void inventory_handle_click(Inventory *inventory, int mouseX, int mouseY, int screenWidth, int screenHeight)
{
    if (!inventory)
        return;

    int startX, y;
    hotbar_geometry(screenWidth, screenHeight, &startX, &y);

    for (int i = 0; i < INVENTORY_BAR_SIZE; i++) {
        int slotX = startX + i * (SLOT_SIZE + SLOT_GAP);
        if (point_in_slot(mouseX, mouseY, slotX, y)) {
            swap_stack(&inventory->cursorStack, &inventory->bar[i]);
            return;
        }
    }

    int gridX, gridY;
    storage_geometry(screenWidth, screenHeight, &gridX, &gridY);

    for (int i = 0; i < INVENTORY_STORAGE_SIZE; i++) {
        int column = i % GRID_COLUMNS;
        int row = i / GRID_COLUMNS;
        int slotX = gridX + column * (SLOT_SIZE + SLOT_GAP);
        int slotY = gridY + row * (SLOT_SIZE + SLOT_GAP);

        if (point_in_slot(mouseX, mouseY, slotX, slotY)) {
            swap_stack(&inventory->cursorStack, &inventory->slots[i]);
            return;
        }
    }
}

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
            (float)(gridX - 18), (float)(gridY - 36),
            (float)panelWidth, (float)panelHeight,
            0.055f + brightes, 0.065f + brightes, 0.08f + brightes, 0.94f
        );

        for (int i = 0; i < INVENTORY_STORAGE_SIZE; i++) {
            int column = i % GRID_COLUMNS;
            int row = i / GRID_COLUMNS;
            int x = gridX + column * (SLOT_SIZE + SLOT_GAP);
            int y = gridY + row * (SLOT_SIZE + SLOT_GAP);
            draw_rect((float)x, (float)y, SLOT_SIZE, SLOT_SIZE, 0.20f + brightes, 0.22f + brightes, 0.25f + brightes, 1.0f);
            draw_rect((float)x + 2, (float)y + 2, SLOT_SIZE - 4, SLOT_SIZE - 4, 0.10f + brightes, 0.11f + brightes, 0.13f + brightes, 1.0f);
            draw_stack(itemObject, &inventory->slots[i], x, y);
        }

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
