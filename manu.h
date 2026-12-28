#ifndef MANU_H
#define MANU_H

#include <stdbool.h>
#include <stddef.h>
#include <SDL2/SDL.h>

/**
 * @brief Runs the main menu, allowing the user to create a world, select an existing world, or quit.
 * @param window SDL window used for input and rendering; must not be NULL.
 * @param width Initial window width in pixels; refreshed from the window while the menu runs.
 * @param height Initial window height in pixels; refreshed from the window while the menu runs.
 * @param selected_save Output buffer receiving the selected or newly created save name.
 * @param selected_save_size Capacity of selected_save in bytes; must be greater than zero.
 * @return true when a world is selected or created; false when the menu is exited or required arguments are invalid.
 */
bool menu_run(SDL_Window *window, int width, int height,
              char *selected_save, size_t selected_save_size);
/**
 * @brief Runs the pause menu and waits for the user to resume gameplay or quit the session.
 * @param window SDL window used for input and rendering; must not be NULL.
 * @param width Initial window width in pixels; refreshed from the window while the menu runs.
 * @param height Initial window height in pixels; refreshed from the window while the menu runs.
 * @return true when gameplay should resume; false when the user chooses to quit or window is NULL.
 */
bool pase_manu_run(SDL_Window *window, int width, int height);

#endif
