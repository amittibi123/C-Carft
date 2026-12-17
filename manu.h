#ifndef MANU_H
#define MANU_H

#include <stdbool.h>
#include <stddef.h>
#include <SDL2/SDL.h>

/* Returns true when a world was selected/created, false on quit. */
bool menu_run(SDL_Window *window, int width, int height,
              char *selected_save, size_t selected_save_size);
bool pase_manu_run(SDL_Window *window, int width, int height);

#endif
