#include "manu.h"
#include "savegame.h"

#include <SDL2/SDL_opengl.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define MENU_MAX_WORLDS 128
#define MENU_VISIBLE_WORLDS 8
#define BUTTON_W 390.0f
#define BUTTON_H 58.0f

/**
 * @brief Identifies the screen currently displayed by the world-selection menu.
 */
typedef enum {
    MENU_MAIN,          /* Main menu with create, select, and quit actions. */
    MENU_SELECT_WORLD,  /* Existing-save selection screen. */
    MENU_CREATE_WORLD   /* New-save name entry screen. */
} MenuScreen;

/**
 * @brief Stores one character and its seven-row, five-bit bitmap representation.
 */
typedef struct {
    char c;                  /* Character represented by this glyph. */
    unsigned char rows[7];  /* Seven 5-bit rows; a set bit draws one pixel. */
} Glyph;

/** Bitmap glyphs used by the menu's built-in pixel font. */
static const Glyph FONT[] = {
    {'A',{14,17,17,31,17,17,17}}, {'B',{30,17,17,30,17,17,30}},
    {'C',{14,17,16,16,16,17,14}}, {'D',{30,17,17,17,17,17,30}},
    {'E',{31,16,16,30,16,16,31}}, {'F',{31,16,16,30,16,16,16}},
    {'G',{14,17,16,23,17,17,15}}, {'H',{17,17,17,31,17,17,17}},
    {'I',{14,4,4,4,4,4,14}}, {'J',{7,2,2,2,18,18,12}},
    {'K',{17,18,20,24,20,18,17}}, {'L',{16,16,16,16,16,16,31}},
    {'M',{17,27,21,21,17,17,17}}, {'N',{17,25,21,19,17,17,17}},
    {'O',{14,17,17,17,17,17,14}}, {'P',{30,17,17,30,16,16,16}},
    {'Q',{14,17,17,17,21,18,13}}, {'R',{30,17,17,30,20,18,17}},
    {'S',{15,16,16,14,1,1,30}}, {'T',{31,4,4,4,4,4,4}},
    {'U',{17,17,17,17,17,17,14}}, {'V',{17,17,17,17,17,10,4}},
    {'W',{17,17,17,21,21,21,10}}, {'X',{17,17,10,4,10,17,17}},
    {'Y',{17,17,10,4,4,4,4}}, {'Z',{31,1,2,4,8,16,31}},
    {'0',{14,17,19,21,25,17,14}}, {'1',{4,12,4,4,4,4,14}},
    {'2',{14,17,1,2,4,8,31}}, {'3',{30,1,1,14,1,1,30}},
    {'4',{2,6,10,18,31,2,2}}, {'5',{31,16,16,30,1,1,30}},
    {'6',{14,16,16,30,17,17,14}}, {'7',{31,1,2,4,8,8,8}},
    {'8',{14,17,17,14,17,17,14}}, {'9',{14,17,17,15,1,1,14}},
    {'-',{0,0,0,31,0,0,0}}, {'_',{0,0,0,0,0,0,31}},
    {'.',{0,0,0,0,0,12,12}}, {':',{0,12,12,0,12,12,0}},
    {'/',{1,2,2,4,8,8,16}}, {'!',{4,4,4,4,4,0,4}},
    {'?',{14,17,1,2,4,0,4}}, {'\'',{12,12,4,0,0,0,0}}
};

/**
 * @brief Finds the bitmap rows for a character in the built-in menu font.
 * @param c Character to look up; lowercase ASCII letters are converted to uppercase.
 * @return Pointer to the glyph's seven bitmap rows, or NULL when the character is unsupported.
 */
static const unsigned char *glyph_rows(char c)
{
    if (c >= 'a' && c <= 'z')
        c = (char)(c - 'a' + 'A');

    for (size_t i = 0; i < sizeof(FONT) / sizeof(FONT[0]); ++i) {
        if (FONT[i].c == c)
            return FONT[i].rows;
    }
    return NULL;
}

/**
 * @brief Draws a filled axis-aligned rectangle using the supplied RGB color.
 * @param x Left edge in menu coordinates.
 * @param y Top edge in menu coordinates.
 * @param w Rectangle width in menu coordinates.
 * @param h Rectangle height in menu coordinates.
 * @param r Red color component in the OpenGL color range.
 * @param g Green color component in the OpenGL color range.
 * @param b Blue color component in the OpenGL color range.
 * @return void. Emits OpenGL immediate-mode geometry.
 */
static void draw_rect(float x, float y, float w, float h,
                      float r, float g, float b)
{
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

/**
 * @brief Draws a string using the menu's built-in bitmap font.
 * @param x Left position of the text in menu coordinates.
 * @param y Top position of the text in menu coordinates.
 * @param scale Width and height of each bitmap pixel in menu coordinates.
 * @param text Null-terminated text to draw; unsupported characters are skipped.
 * @return void. Emits OpenGL geometry when text is not NULL.
 */
static void draw_text(float x, float y, float scale, const char *text)
{
    if (!text)
        return;

    glColor3f(0.91f, 0.94f, 1.0f);
    glBegin(GL_QUADS);

    for (size_t i = 0; text[i] != '\0'; ++i) {
        if (text[i] == ' ')
            continue;

        const unsigned char *rows = glyph_rows(text[i]);
        if (!rows)
            continue;

        float gx = x + (float)i * 6.0f * scale;
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (rows[row] & (1u << (4 - col))) {
                    float px = gx + (float)col * scale;
                    float py = y + (float)row * scale;
                    glVertex2f(px, py);
                    glVertex2f(px + scale, py);
                    glVertex2f(px + scale, py + scale);
                    glVertex2f(px, py + scale);
                }
            }
        }
    }

    glEnd();
}

/**
 * @brief Calculates the horizontal width occupied by a string in the bitmap font.
 * @param text Null-terminated string to measure; NULL is treated as an empty string.
 * @param scale Width multiplier for each bitmap-font unit.
 * @return Calculated text width in menu coordinates.
 */
static float text_width(const char *text, float scale)
{
    size_t len = text ? strlen(text) : 0;
    return len ? ((float)len * 6.0f - 1.0f) * scale : 0.0f;
}

/**
 * @brief Draws bitmap text centered horizontally around a given X coordinate.
 * @param center_x Horizontal center position in menu coordinates.
 * @param y Top position of the text in menu coordinates.
 * @param scale Bitmap pixel size in menu coordinates.
 * @param text Null-terminated string to draw.
 * @return void. Delegates rendering to draw_text.
 */
static void draw_centered_text(float center_x, float y, float scale,
                               const char *text)
{
    draw_text(center_x - text_width(text, scale) * 0.5f,
              y, scale, text);
}

/**
 * @brief Tests whether a mouse coordinate lies inside or on the edge of a rectangle.
 * @param x Rectangle left edge.
 * @param y Rectangle top edge.
 * @param w Rectangle width.
 * @param h Rectangle height.
 * @param mx Mouse X coordinate.
 * @param my Mouse Y coordinate.
 * @return true when the mouse coordinate is within the rectangle; otherwise false.
 */
static bool inside(float x, float y, float w, float h, int mx, int my)
{
    return (float)mx >= x && (float)mx <= x + w &&
           (float)my >= y && (float)my <= y + h;
}

/**
 * @brief Draws a centered menu button and determines whether the mouse is hovering over it.
 * @param center_x Horizontal center of the button.
 * @param y Top edge of the button.
 * @param label Text displayed inside the button.
 * @param mx Current mouse X coordinate.
 * @param my Current mouse Y coordinate.
 * @return true when the mouse is over the button; otherwise false.
 */
static bool draw_button(float center_x, float y, const char *label,
                        int mx, int my)
{
    float x = center_x - BUTTON_W * 0.5f;
    bool hover = inside(x, y, BUTTON_W, BUTTON_H, mx, my);

    draw_rect(x, y, BUTTON_W, BUTTON_H,
              hover ? 0.20f : 0.12f,
              hover ? 0.34f : 0.22f,
              hover ? 0.48f : 0.34f);
    draw_rect(x, y, BUTTON_W, 3.0f, 0.35f, 0.68f, 0.92f);
    draw_centered_text(center_x, y + 23.0f, 3.0f, label);
    return hover;
}

/**
 * @brief Clears the menu frame and draws its subtle pixel-grid background.
 * @param width Menu viewport width in pixels.
 * @param height Menu viewport height in pixels.
 * @return void. Emits OpenGL clear and line-drawing commands.
 */
static void draw_background(int width, int height)
{
    glClearColor(0.035f, 0.055f, 0.09f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    /* Subtle pixel-grid background. */
    glColor3f(0.055f, 0.078f, 0.12f);
    glBegin(GL_LINES);
    for (int x = 0; x < width; x += 48) {
        glVertex2f((float)x, 0.0f);
        glVertex2f((float)x, (float)height);
    }
    for (int y = 0; y < height; y += 48) {
        glVertex2f(0.0f, (float)y);
        glVertex2f((float)width, (float)y);
    }
    glEnd();
}

/**
 * @brief Reloads the available save list and resets selection and scrolling to the first entry.
 * @param worlds Destination array for save entries; must hold MENU_MAX_WORLDS entries.
 * @param count Receives the number of valid saves returned by save_list.
 * @param selected Receives the selected index, or -1 when no saves exist.
 * @param scroll Receives the initial scroll offset of zero.
 * @return void. Replaces the current world-list state through the output parameters.
 */
static void refresh_worlds(SaveEntry *worlds, int *count,
                           int *selected, int *scroll)
{
    *count = save_list(worlds, MENU_MAX_WORLDS);
    if (*count < 0)
        *count = 0;

    *selected = (*count > 0) ? 0 : -1;
    *scroll = 0;
}

/**
 * @brief Appends allowed ASCII save-name characters while preserving destination termination and capacity.
 * @param destination Null-terminated destination buffer to append to.
 * @param capacity Total destination buffer capacity in bytes.
 * @param text Null-terminated input text whose allowed characters are appended.
 * @return void. Ignores characters outside the save-name character set and stops when the buffer is full.
 */
static void append_text(char *destination, size_t capacity,
                        const char *text)
{
    size_t len = strlen(destination);
    for (size_t i = 0; text[i] != '\0' && len + 1 < capacity; ++i) {
        unsigned char c = (unsigned char)text[i];
        if (c < 128 && save_name_char_is_valid((char)c)) {
            destination[len++] = (char)c;
            destination[len] = '\0';
        }
    }
}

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
              char *selected_save, size_t selected_save_size)
{
    if (!window || !selected_save || selected_save_size == 0)
        return false;

    selected_save[0] = '\0';
    SDL_ShowCursor(SDL_ENABLE);

    MenuScreen screen = MENU_MAIN;
    SaveEntry worlds[MENU_MAX_WORLDS];
    int world_count = 0;
    int world_selected = -1;
    int world_scroll = 0;
    char new_world_name[SAVE_NAME_MAX] = "";
    char status[64] = "";
    bool running = true;
    bool chosen = false;
    bool text_input_active = false;

    const int main_action_count = 3;
    int main_selected = 0;

    while (running) {
        SDL_GetWindowSize(window, &width, &height);
        if (width < 320) width = 320;
        if (height < 240) height = 240;

        int mx = 0, my = 0;
        SDL_GetMouseState(&mx, &my);

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
                break;
            }

            if (event.type == SDL_WINDOWEVENT &&
                event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                width = event.window.data1;
                height = event.window.data2;
            }

            if (screen == MENU_CREATE_WORLD && event.type == SDL_TEXTINPUT) {
                append_text(new_world_name, sizeof(new_world_name), event.text.text);
            }

            if (event.type == SDL_MOUSEWHEEL && screen == MENU_SELECT_WORLD) {
                world_scroll -= event.wheel.y;
                if (world_scroll < 0) world_scroll = 0;
                int max_scroll = world_count - MENU_VISIBLE_WORLDS;
                if (max_scroll < 0) max_scroll = 0;
                if (world_scroll > max_scroll) world_scroll = max_scroll;
            }

            if (event.type == SDL_KEYDOWN) {
                SDL_Keycode key = event.key.keysym.sym;

                if (key == SDLK_ESCAPE) {
                    if (screen == MENU_MAIN) {
                        running = false;
                    } else {
                        if (text_input_active) {
                            SDL_StopTextInput();
                            text_input_active = false;
                        }
                        screen = MENU_MAIN;
                        status[0] = '\0';
                    }
                    continue;
                }

                if (screen == MENU_MAIN) {
                    if (key == SDLK_UP && main_selected > 0)
                        --main_selected;
                    if (key == SDLK_DOWN && main_selected < main_action_count - 1)
                        ++main_selected;

                    if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                        if (main_selected == 0) {
                            screen = MENU_CREATE_WORLD;
                            new_world_name[0] = '\0';
                            status[0] = '\0';
                            SDL_StartTextInput();
                            text_input_active = true;
                        } else if (main_selected == 1) {
                            refresh_worlds(worlds, &world_count,
                                           &world_selected, &world_scroll);
                            screen = MENU_SELECT_WORLD;
                        } else {
                            running = false;
                        }
                    }
                } else if (screen == MENU_SELECT_WORLD) {
                    if (key == SDLK_UP && world_selected > 0) {
                        --world_selected;
                        if (world_selected < world_scroll)
                            world_scroll = world_selected;
                    }
                    if (key == SDLK_DOWN && world_selected + 1 < world_count) {
                        ++world_selected;
                        if (world_selected >= world_scroll + MENU_VISIBLE_WORLDS)
                            world_scroll = world_selected - MENU_VISIBLE_WORLDS + 1;
                    }
                    if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) &&
                        world_selected >= 0 && world_selected < world_count) {
                        snprintf(selected_save, selected_save_size, "%s",
                                 worlds[world_selected].name);
                        chosen = true;
                        running = false;
                    }
                    if (key == SDLK_r) {
                        refresh_worlds(worlds, &world_count,
                                       &world_selected, &world_scroll);
                    }
                } else if (screen == MENU_CREATE_WORLD) {
                    if (key == SDLK_BACKSPACE) {
                        size_t len = strlen(new_world_name);
                        if (len > 0)
                            new_world_name[len - 1] = '\0';
                    }
                    if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                        SaveCreateResult result = save_create(new_world_name);
                        if (result == SAVE_CREATE_OK) {
                            snprintf(selected_save, selected_save_size, "%s",
                                     new_world_name);
                            chosen = true;
                            running = false;
                        } else if (result == SAVE_CREATE_EXISTS) {
                            snprintf(status, sizeof(status), "WORLD ALREADY EXISTS");
                        } else if (result == SAVE_CREATE_INVALID_NAME) {
                            snprintf(status, sizeof(status), "INVALID WORLD NAME");
                        } else {
                            snprintf(status, sizeof(status), "COULD NOT CREATE WORLD");
                        }
                    }
                }
            }

            if (event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {
                mx = event.button.x;
                my = event.button.y;
                float center = (float)width * 0.5f;

                if (screen == MENU_MAIN) {
                    float first_y = (float)height * 0.5f - 10.0f;
                    for (int i = 0; i < 3; ++i) {
                        if (inside(center - BUTTON_W * 0.5f,
                                   first_y + (float)i * 76.0f,
                                   BUTTON_W, BUTTON_H, mx, my)) {
                            main_selected = i;
                            if (i == 0) {
                                screen = MENU_CREATE_WORLD;
                                new_world_name[0] = '\0';
                                status[0] = '\0';
                                SDL_StartTextInput();
                                text_input_active = true;
                            } else if (i == 1) {
                                refresh_worlds(worlds, &world_count,
                                               &world_selected, &world_scroll);
                                screen = MENU_SELECT_WORLD;
                            } else {
                                running = false;
                            }
                            break;
                        }
                    }
                } else if (screen == MENU_SELECT_WORLD) {
                    float list_y = 175.0f;
                    for (int row = 0; row < MENU_VISIBLE_WORLDS; ++row) {
                        int index = world_scroll + row;
                        float row_y = list_y + (float)row * 48.0f;
                        if (index < world_count &&
                            inside(center - BUTTON_W * 0.5f, row_y,
                                   BUTTON_W, 42.0f, mx, my)) {
                            world_selected = index;
                            snprintf(selected_save, selected_save_size, "%s",
                                     worlds[index].name);
                            chosen = true;
                            running = false;
                            break;
                        }
                    }
                    if (inside(center - 100.0f, (float)height - 76.0f,
                               200.0f, 48.0f, mx, my)) {
                        screen = MENU_MAIN;
                    }
                } else if (screen == MENU_CREATE_WORLD) {
                    if (inside(center - 100.0f, (float)height - 76.0f,
                               200.0f, 48.0f, mx, my)) {
                        SaveCreateResult result = save_create(new_world_name);
                        if (result == SAVE_CREATE_OK) {
                            snprintf(selected_save, selected_save_size, "%s",
                                     new_world_name);
                            chosen = true;
                            running = false;
                        } else if (result == SAVE_CREATE_EXISTS) {
                            snprintf(status, sizeof(status), "WORLD ALREADY EXISTS");
                        } else if (result == SAVE_CREATE_INVALID_NAME) {
                            snprintf(status, sizeof(status), "INVALID WORLD NAME");
                        } else {
                            snprintf(status, sizeof(status), "COULD NOT CREATE WORLD");
                        }
                    }
                }
            }
        }

        if (!running)
            break;

        glViewport(0, 0, width, height);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0, (double)width, (double)height, 0.0, -1.0, 1.0);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);

        draw_background(width, height);
        float center = (float)width * 0.5f;
        draw_centered_text(center, 70.0f, 7.0f, "BLOCK GAME");
        draw_centered_text(center, 132.0f, 2.0f, "A WORLD OF YOUR OWN");

        if (screen == MENU_MAIN) {
            const char *labels[] = {"CREATE NEW WORLD", "SELECT WORLD", "QUIT"};
            float first_y = (float)height * 0.5f - 10.0f;
            for (int i = 0; i < 3; ++i) {
                bool hover = draw_button(center, first_y + (float)i * 76.0f,
                                         labels[i], mx, my);
                if (hover)
                    main_selected = i;
                if (main_selected == i) {
                    draw_rect(center - BUTTON_W * 0.5f - 7.0f,
                              first_y + (float)i * 76.0f + 25.0f,
                              3.0f, 10.0f, 0.35f, 0.78f, 1.0f);
                }
            }
            draw_centered_text(center, (float)height - 42.0f, 1.5f,
                               "ENTER TO SELECT   ESC TO QUIT");
        } else if (screen == MENU_SELECT_WORLD) {
            draw_centered_text(center, 157.0f, 3.0f, "SELECT WORLD");
            if (world_count == 0) {
                draw_centered_text(center, 235.0f, 2.5f, "NO WORLDS YET");
                draw_centered_text(center, 275.0f, 2.0f, "CREATE A NEW WORLD FIRST");
            } else {
                for (int row = 0; row < MENU_VISIBLE_WORLDS; ++row) {
                    int index = world_scroll + row;
                    if (index >= world_count)
                        break;
                    float y = 175.0f + (float)row * 48.0f;
                    bool hover = inside(center - BUTTON_W * 0.5f, y,
                                        BUTTON_W, 42.0f, mx, my);
                    bool selected = (index == world_selected) || hover;
                    draw_rect(center - BUTTON_W * 0.5f, y, BUTTON_W, 42.0f,
                              selected ? 0.20f : 0.105f,
                              selected ? 0.36f : 0.19f,
                              selected ? 0.49f : 0.29f);
                    draw_text(center - BUTTON_W * 0.5f + 18.0f,
                              y + 15.0f, 2.0f, worlds[index].name);
                }
                char count_text[48];
                snprintf(count_text, sizeof(count_text), "%d WORLDS", world_count);
                draw_centered_text(center, (float)height - 112.0f, 1.5f,
                                   count_text);
            }
            draw_button(center, (float)height - 76.0f, "BACK", mx, my);
            draw_centered_text(center, (float)height - 20.0f, 1.3f,
                               "UP / DOWN + ENTER TO OPEN   R TO REFRESH");
        } else {
            draw_centered_text(center, 190.0f, 3.0f, "CREATE NEW WORLD");
            draw_rect(center - 220.0f, 260.0f, 440.0f, 62.0f,
                      0.12f, 0.20f, 0.29f);
            draw_rect(center - 220.0f, 260.0f, 440.0f, 3.0f,
                      0.35f, 0.68f, 0.92f);
            draw_text(center - 200.0f, 285.0f, 3.0f,
                      new_world_name[0] ? new_world_name : "WORLD NAME");
            if (status[0])
                draw_centered_text(center, 350.0f, 1.8f, status);
            draw_centered_text(center, 405.0f, 1.6f,
                               "LETTERS NUMBERS SPACE - AND _");
            draw_button(center, (float)height - 76.0f, "CREATE", mx, my);
            draw_centered_text(center, (float)height - 20.0f, 1.3f,
                               "TYPE A NAME AND PRESS ENTER   ESC TO BACK");
        }

        SDL_GL_SwapWindow(window);
        SDL_Delay(16);
    }

    if (text_input_active)
        SDL_StopTextInput();
    SDL_ShowCursor(SDL_ENABLE);
    return chosen;
}

/**
 * @brief Runs the pause menu and waits for the user to resume gameplay or quit the session.
 * @param window SDL window used for input and rendering; must not be NULL.
 * @param width Initial window width in pixels; refreshed from the window while the menu runs.
 * @param height Initial window height in pixels; refreshed from the window while the menu runs.
 * @return true when gameplay should resume; false when the user chooses to quit or window is NULL.
 */
bool pase_manu_run(SDL_Window *window, int width, int height)
{
    if (!window)
        return false;

    SDL_ShowCursor(SDL_ENABLE);

    bool running = true;
    bool resume = false;
    int selected = 0;

    const char *labels[] = {
        "RESUME",
        "QUIT"
    };
    /* שמירת מצב OpenGL של המשחק */
    glPushAttrib(GL_ALL_ATTRIB_BITS);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    while (running) {
        SDL_GetWindowSize(window, &width, &height);

        if (width < 320) width = 320;
        if (height < 240) height = 240;

        int mx, my;
        SDL_GetMouseState(&mx, &my);

        SDL_Event event;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
                resume = false;
                break;
            }

            if (event.type == SDL_KEYDOWN) {
                SDL_Keycode key = event.key.keysym.sym;

                if (key == SDLK_ESCAPE) {
                    running = false;
                    resume = true;
                }

                if (key == SDLK_UP || key == SDLK_DOWN)
                    selected = 1 - selected;

                if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                    if (selected == 0) {
                        resume = true;
                    } else {
                        resume = false;
                    }

                    running = false;
                }
            }

            if (event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {

                mx = event.button.x;
                my = event.button.y;

                float center = (float)width * 0.5f;
                float first_y = (float)height * 0.5f - 10.0f;

                for (int i = 0; i < 2; ++i) {
                    if (inside(center - BUTTON_W * 0.5f,
                               first_y + (float)i * 76.0f,
                               BUTTON_W, BUTTON_H, mx, my)) {

                        selected = i;
                        resume = (i == 0);
                        running = false;
                        break;
                    }
                }
            }
        }

        if (!running)
            break;

        int dw, dh;
        SDL_GL_GetDrawableSize(window, &dw, &dh);
        glViewport(0, 0, dw, dh);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0, (double)width,
                (double)height, 0.0, -1.0, 1.0);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);

        draw_background(width, height);

        float center = (float)width * 0.5f;
        float first_y = (float)height * 0.5f - 10.0f;

        draw_centered_text(center, 70.0f, 7.0f, "PAUSED");

        for (int i = 0; i < 2; ++i) {
            float y = first_y + (float)i * 76.0f;

            bool hover = draw_button(
                center, y, labels[i], mx, my
            );

            if (hover)
                selected = i;

            if (selected == i) {
                draw_rect(
                    center - BUTTON_W * 0.5f - 7.0f,
                    y + 25.0f,
                    3.0f, 10.0f,
                    0.35f, 0.78f, 1.0f
                );
            }
        }

        draw_centered_text(
            center, (float)height - 42.0f,
            1.5f, "UP / DOWN TO SELECT   ENTER TO CONFIRM"
        );

        SDL_GL_SwapWindow(window);
        SDL_Delay(16);
    }

    SDL_ShowCursor(SDL_DISABLE);
    /* שחזור מצב OpenGL של המשחק */
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glPopAttrib();

    SDL_ShowCursor(SDL_DISABLE);

    return resume;
    return resume;
}
