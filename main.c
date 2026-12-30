#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <math.h>

#include "block.h"
#include "chank.h"
#include "world.h"
#include "camera.h"
#include "player.h"
#include "entityObject.h"
#include "textures.h"
#include "list.h"
#include "items/itemObject.h"
#include "items/itemEntity.h"
#include "inventory/inventory.h"
#include "manu.h"
#include "savegame.h"
#include "breaking.h"
#include "blockObject.h"

#define SCREEN_W 1600
#define SCREEN_H 900
#define ITEM_PICKUP_DISTANCE 1.35f
#define CHUNK_RADIUS 7
#define MOUSE_SENSITIVITY 0.15f

/**
 * @brief Holds application-wide resources and the state of the currently loaded gameplay session.
 *
 * Application resources live until shutdown, while session resources are created and released for each selected save.
 * The world storage thread retains a pointer to the World member, and Player retains a pointer to the Camera member.
 */
typedef struct {
    /* ---- App: lives for the whole program ---- */
    SDL_Window *win;              /* SDL application window. */
    SDL_GLContext glContext;      /* OpenGL context associated with win. */
    bool running;                 /* Whether the application main loop should continue. */
    int windowWidth;              /* Window width in SDL logical coordinates. */
    int windowHeight;             /* Window height in SDL logical coordinates. */
    int drawableWidth;            /* OpenGL drawable width in framebuffer pixels. */
    int drawableHeight;           /* OpenGL drawable height in framebuffer pixels. */
    char saveName[SAVE_NAME_MAX]; /* Name of the selected save directory. */
    SaveMeta saveMeta;            /* Persistent metadata loaded from and written to the save. */
    Camera cam;                   /* Camera position and orientation used for rendering. */
    Player player;                /* Player state; its camera pointer refers to cam. */
    World world;                  /* Loaded world; the storage thread retains a pointer to it. */
    EntityObject entityObject;    /* Entity type registry and rendering/update operations. */
    ItemObject itemObject;        /* Item type registry and item operations. */
    Inventory inventory;          /* Player inventory and hotbar state. */
    List itemEntities;            /* Thread-safe list storing ItemEntity values. */
    BreakState breaking;          /* Current block-breaking progress and crack-render state. */
    bool inGame;                  /* Whether the current gameplay session is active. */
    bool paused;                  /* Whether the pause menu should be displayed. */
    bool inventoryOpen;           /* Whether the inventory interface is open. */
    bool mouseCaptured;           /* Whether relative mouse input controls the camera. */
    int mouseX;                   /* Latest mouse cursor X coordinate in window units. */
    int mouseY;                   /* Latest mouse cursor Y coordinate in window units. */
    Uint64 lastCounter;           /* SDL performance-counter value from the previous frame. */
    Uint32 fpsLastTime;           /* SDL tick time when the FPS counter was last reported. */
    int fpsFrames;                /* Number of frames counted in the current FPS interval. */
    bool texturesReady;           /* Whether block textures were successfully initialized. */
    bool itemsReady;              /* Whether item-object resources were initialized. */
    bool worldReady;              /* Whether the world was created and must be freed. */
    bool listReady;               /* Whether itemEntities was successfully created. */
} GameState;

/* App */
/**
 * @brief Initializes SDL video, the application window, and the OpenGL context.
 * @param gs Application state to initialize; must point to a valid GameState.
 * @return true when SDL, the window, and the OpenGL context are ready; otherwise false.
 */
static bool app_init(GameState *gs);
/**
 * @brief Releases the application's OpenGL context, window, and SDL resources.
 * @param gs Application state whose window and context are released.
 * @return void. Clears the stored window and context handles and calls SDL_Quit.
 */
static void app_free(GameState *gs);

/* Session */
/**
 * @brief Loads or initializes the selected save and creates all gameplay resources.
 * @param gs Application state containing the selected save name and receiving session resources.
 * @return true when the complete gameplay session is ready; otherwise false. A failed initialization may leave partial resources for session_free to release.
 */
static bool session_init(GameState *gs);
/**
 * @brief Releases resources created for the current gameplay session.
 * @param gs Application state containing the session resources and initialization flags.
 * @return void. Stops and frees the world before releasing dependent session resources, then clears the readiness flags.
 */
static void session_free(GameState *gs);
/**
 * @brief Copies the current player position and inventory into save metadata and writes it to disk.
 * @param gs Active application state containing the player, inventory, save name, and metadata.
 * @return void. Reports a metadata write failure to standard error.
 */
static void session_save(GameState *gs);

/* Loop */
/**
 * @brief Runs the gameplay frame loop while the application and current session remain active.
 * @param gs Active application and session state used by event, update, render, and pause handling.
 * @return void. Processes frames until the game or application is stopped.
 */
static void main_loop(GameState *gs);
/**
 * @brief Polls and dispatches pending SDL events for the active gameplay session.
 * @param gs Active application state updated in response to window, keyboard, wheel, and mouse events.
 * @return void. May update gameplay flags, camera orientation, inventory selection, or mouse capture.
 */
static void handle_events(GameState *gs);
/**
 * @brief Advances gameplay systems and requests world data around the camera.
 * @param gs Active application and session state to update.
 * @param dt Elapsed frame time in seconds.
 * @return void. Updates entities, block breaking, dropped items, world streaming, and FPS statistics.
 */
static void update(GameState *gs, float dt);
/**
 * @brief Renders the 3D world, breaking overlay, dropped items, and inventory interface.
 * @param gs Active application and session state containing the renderable resources and UI state.
 * @return void. Issues OpenGL draw commands for the current frame.
 */
static void render(GameState *gs);
/**
 * @brief Displays the pause menu and applies the user's resume or quit choice.
 * @param gs Active application state whose pause, game, mouse, and timing fields are updated.
 * @return void. Resumes gameplay or marks the current session as stopped.
 */
static void handle_pause(GameState *gs);

/* Helpers */
/**
 * @brief Displays the main menu and lets the user select or create a save.
 * @param gs Application state whose window dimensions and saveName buffer are used by the menu.
 * @return true when a save was selected or created; false when the menu was exited.
 */
static bool run_main_menu(GameState *gs);
/**
 * @brief Refreshes logical and drawable window dimensions and rebuilds the OpenGL projection.
 * @param gs Application state containing the SDL window and receiving the updated dimensions.
 * @return void. Updates the OpenGL viewport and camera perspective.
 */
static void refresh_viewport(GameState *gs);
/**
 * @brief Enables or disables relative mouse mode and records the capture state.
 * @param gs Application state whose mouseCaptured field is updated.
 * @param captured true to capture the mouse; false to release it.
 * @return void. Also updates SDL relative mouse mode.
 */
static void set_mouse_captured(GameState *gs, bool captured);
/**
 * @brief Handles a gameplay key press, including pause, inventory, mouse capture, and hotbar controls.
 * @param gs Active application and session state affected by the key.
 * @param key SDL key code to process.
 * @return void. Applies the matching gameplay action, if any.
 */
static void handle_key(GameState *gs, SDL_Keycode key);
/**
 * @brief Handles a mouse-button press for inventory interaction or item use.
 * @param gs Active application and session state used by the interaction.
 * @param button SDL mouse-button event containing the button and cursor coordinates.
 * @return void. Updates the inventory or uses the currently selected item when permitted.
 */
static void handle_mouse_button(GameState *gs, const SDL_MouseButtonEvent *button);
/**
 * @brief Uses the block the player is looking at, such as opening a crafting table.
 * @param gs Active application and session state.
 * @return true if a usable block handled the click; otherwise false.
 */
static bool use_targeted_block(GameState *gs);
/**
 * @brief Updates block-breaking progress while the player is holding the left mouse button.
 * @param gs Active application and session state containing the player, world, inventory, and breaking state.
 * @param dt Elapsed frame time in seconds.
 * @return void. Resets breaking when interaction is unavailable; otherwise applies completed attacks and tool wear.
 */
static void update_breaking(GameState *gs, float dt);
/**
 * @brief Updates dropped-item entities and collects items that are close enough to the player.
 * @param gs Active application and session state containing the item list, world, player, and inventory.
 * @param dt Elapsed frame time in seconds.
 * @return void. Holds the item-list write lock while updating and removing collected entries.
 */
static void update_dropped_items(GameState *gs, float dt);
/**
 * @brief Draws all currently stored dropped-item entities.
 * @param gs Active application and session state containing the item list and entity renderer.
 * @return void. Holds the item-list read lock while traversing and drawing the entries.
 */
static void draw_dropped_items(GameState *gs);
/**
 * @brief Counts rendered frames and updates the window title and console statistics once per second.
 * @param gs Active application state containing the window and FPS counters.
 * @return void. Resets the frame counter after reporting the measured FPS and player position.
 */
static void update_fps(GameState *gs);

/* ==================================================================== */
/*                                 main                                 */
/* ==================================================================== */

/**
 * @brief Starts the application, runs the main menu and selected gameplay sessions, and shuts down SDL.
 * @return 0 when the application exits normally; 1 when application or session initialization fails.
 */
int main(void)
{
    srand((unsigned int)time(NULL));

    /* static: GameState holds World, which may be too big for the stack */
    static GameState gameState;

    if (!app_init(&gameState))
        return 1;

    int exitCode = 0;

    while (gameState.running) {
        if (!run_main_menu(&gameState))
            break;

        if (!session_init(&gameState)) {
            session_free(&gameState);
            exitCode = 1;
            break;
        }

        main_loop(&gameState);

        session_save(&gameState);
        session_free(&gameState);
    }

    app_free(&gameState);
    return exitCode;
}

/* ==================================================================== */
/*                                 Init                                 */
/* ==================================================================== */

/**
 * @brief Initializes SDL video, the application window, and the OpenGL context.
 * @param gs Application state to initialize; must point to a valid GameState.
 * @return true when SDL, the window, and the OpenGL context are ready; otherwise false.
 */
static bool app_init(GameState *gs)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    gs->win = SDL_CreateWindow(
        "3D Camera + Chanks",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_W,
        SCREEN_H,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    if (!gs->win) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        app_free(gs);
        return false;
    }

    if (SDL_SetWindowFullscreen(gs->win, SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) {
        fprintf(stderr, "Failed to enter fullscreen: %s\n", SDL_GetError());
        app_free(gs);
        return false;
    }

    gs->glContext = SDL_GL_CreateContext(gs->win);
    if (!gs->glContext) {
        fprintf(stderr, "OpenGL context failed: %s\n", SDL_GetError());
        app_free(gs);
        return false;
    }

    refresh_viewport(gs);
    glEnable(GL_DEPTH_TEST);

    gs->running = true;
    return true;
}

/**
 * @brief Loads or initializes the selected save and creates all gameplay resources.
 * @param gs Application state containing the selected save name and receiving session resources.
 * @return true when the complete gameplay session is ready; otherwise false. A failed initialization may leave partial resources for session_free to release.
 */
static bool session_init(GameState *gs)
{
    /* -------- Save metadata -------- */

    if (!save_load_meta(gs->saveName, &gs->saveMeta)) {
        save_meta_defaults(&gs->saveMeta);
        gs->saveMeta.seed = rand();

        if (!save_write_meta(gs->saveName, &gs->saveMeta)) {
            fprintf(stderr, "Failed to create save metadata.\n");
            return false;
        }
    }

    /* -------- Textures and items -------- */

    if (!block_textures_init()) {
        fprintf(stderr, "Failed to initialize block textures.\n");
        return false;
    }
    gs->texturesReady = true;

    gs->itemObject = (ItemObject){0};
    if (!item_object_init(&gs->itemObject)) {
        fprintf(stderr, "Failed to initialize items.\n");
        return false;
    }
    gs->itemsReady = true;

    if (!breaking_init(&gs->breaking)) {
        fprintf(stderr, "Failed to create crack texture.\n");
        return false;
    }

    /* -------- World -------- */

    gs->world = world_create();
    gs->worldReady = true;

    char chunkDir[WORLD_DIR_MAX];
    save_chunk_dir(gs->saveName, chunkDir, sizeof(chunkDir));

    if (!world_set_directory(&gs->world, chunkDir)) {
        fprintf(stderr, "Failed to set world directory: %s\n", chunkDir);
        return false;
    }

    /* -------- Camera, entities, player -------- */

    gs->cam = (Camera){
        .x = gs->saveMeta.playerX,
        .y = gs->saveMeta.playerY,
        .z = gs->saveMeta.playerZ,
        .yaw = 0.0f,
        .pitch = -25.0f
    };

    entity_object_init(&gs->entityObject);

    gs->player = player_create(
        gs->saveMeta.playerX,
        gs->saveMeta.playerY,
        gs->saveMeta.playerZ,
        &gs->cam
    );

    init_player(&gs->entityObject);
    init_item_entity(&gs->entityObject);

    /* List stores ItemEntity values. Entity is the first member of ItemEntity. */
    gs->itemEntities = list_create(sizeof(ItemEntity));
    if (!gs->itemEntities.lock) {
        fprintf(stderr, "Failed to create item entity list.\n");
        return false;
    }
    gs->listReady = true;

    inventory_init(&gs->inventory, gs->saveMeta.hasInventory);

    if (gs->saveMeta.hasInventory) {
        gs->inventory = gs->saveMeta.inventory;   // מעתיק גם את המערכים
    } else {
        inventory_add_item(&gs->inventory, ITEM_TYPE_PICKAXE, 1);
        inventory_add_item(&gs->inventory, ITEM_TYPE_AXE, 1);
        inventory_add_item(&gs->inventory, ITEM_TYPE_SHOVEL, 1);
    }

    /* -------- Storage thread -------- */

    if (!world_storage_start(&gs->world,
                             gs->saveMeta.seed,
                             gs->saveMeta.scale,
                             gs->saveMeta.amplitude)) {
        fprintf(stderr, "Failed to start storage thread.\n");
        return false;
    }

    world_storage_request_update(&gs->world, gs->cam.x, gs->cam.z, CHUNK_RADIUS);

    /* -------- Session state -------- */

    refresh_viewport(gs);
    glEnable(GL_DEPTH_TEST);

    gs->inGame = true;
    gs->paused = false;
    gs->inventoryOpen = false;
    set_mouse_captured(gs, true);

    gs->mouseX = gs->windowWidth / 2;
    gs->mouseY = gs->windowHeight / 2;

    gs->fpsFrames = 0;
    gs->fpsLastTime = SDL_GetTicks();
    gs->lastCounter = SDL_GetPerformanceCounter();

    return true;
}

/* ==================================================================== */
/*                                 Free                                 */
/* ==================================================================== */

/**
 * @brief Copies the current player position and inventory into save metadata and writes it to disk.
 * @param gs Active application state containing the player, inventory, save name, and metadata.
 * @return void. Reports a metadata write failure to standard error.
 */
static void session_save(GameState *gs)
{
    gs->saveMeta.hasPlayer = true;
    gs->saveMeta.playerX = gs->player.entity.x;
    gs->saveMeta.playerY = gs->player.entity.y;
    gs->saveMeta.playerZ = gs->player.entity.z;

    inventory_return_cursor(&gs->inventory);
    inventory_return_craft_slots(&gs->inventory);
    gs->saveMeta.inventory = gs->inventory;
    gs->saveMeta.hasInventory = true;

    if (!save_write_meta(gs->saveName, &gs->saveMeta))
        fprintf(stderr, "Failed to save world metadata.\n");
}

/**
 * @brief Releases resources created for the current gameplay session.
 * @param gs Application state containing the session resources and initialization flags.
 * @return void. Stops and frees the world before releasing dependent session resources, then clears the readiness flags.
 */
static void session_free(GameState *gs)
{
    /* World first: this is where the storage thread should stop */
    if (gs->worldReady)
        world_free(&gs->world);

    if (gs->listReady)
        list_free(&gs->itemEntities);

    if (gs->itemsReady)
        item_object_free(&gs->itemObject);

    breaking_free(&gs->breaking);   /* safe if never initialized */

    if (gs->texturesReady)
        block_textures_free();

    gs->worldReady = false;
    gs->listReady = false;
    gs->itemsReady = false;
    gs->texturesReady = false;
}

/**
 * @brief Releases the application's OpenGL context, window, and SDL resources.
 * @param gs Application state whose window and context are released.
 * @return void. Clears the stored window and context handles and calls SDL_Quit.
 */
static void app_free(GameState *gs)
{
    if (gs->glContext)
        SDL_GL_DeleteContext(gs->glContext);

    if (gs->win)
        SDL_DestroyWindow(gs->win);

    gs->glContext = NULL;
    gs->win = NULL;

    SDL_Quit();
}

/* ==================================================================== */
/*                              Main loop                               */
/* ==================================================================== */

/**
 * @brief Displays the main menu and lets the user select or create a save.
 * @param gs Application state whose window dimensions and saveName buffer are used by the menu.
 * @return true when a save was selected or created; false when the menu was exited.
 */
static bool run_main_menu(GameState *gs)
{
    SDL_SetRelativeMouseMode(SDL_FALSE);
    SDL_ShowCursor(SDL_ENABLE);      /* תפריט ההשהיה מסתיר את הסמן */
    glDisable(GL_DEPTH_TEST);        /* המשחק משאיר אותו דלוק */

    SDL_GetWindowSize(gs->win, &gs->windowWidth, &gs->windowHeight);

    gs->saveName[0] = '\0';

    return menu_run(gs->win, gs->windowWidth, gs->windowHeight,
                    gs->saveName, sizeof(gs->saveName));
}

/**
 * @brief Runs the gameplay frame loop while the application and current session remain active.
 * @param gs Active application and session state used by event, update, render, and pause handling.
 * @return void. Processes frames until the game or application is stopped.
 */
static void main_loop(GameState *gs)
{
    const double freq = (double)SDL_GetPerformanceFrequency();

    while (gs->running && gs->inGame) {
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)((double)(now - gs->lastCounter) / freq);
        gs->lastCounter = now;
        if (dt > 0.05f)
            dt = 0.05f;

        handle_events(gs);
        update(gs, dt);
        render(gs);

        /* The pause menu is shown over the frame we just rendered */
        if (gs->paused)
            handle_pause(gs);
        else
            SDL_GL_SwapWindow(gs->win);
    }
}

/**
 * @brief Displays the pause menu and applies the user's resume or quit choice.
 * @param gs Active application state whose pause, game, mouse, and timing fields are updated.
 * @return void. Resumes gameplay or marks the current session as stopped.
 */
static void handle_pause(GameState *gs)
{
    set_mouse_captured(gs, false);

    if (pase_manu_run(gs->win, gs->windowWidth, gs->windowHeight)) {
        gs->paused = false;
        set_mouse_captured(gs, true);

        /* Don't count the time spent in the menu */
        gs->lastCounter = SDL_GetPerformanceCounter();
    } else {
        gs->inGame = false;
    }
}

/* ==================================================================== */
/*                                Update                                */
/* ==================================================================== */

/**
 * @brief Advances gameplay systems and requests world data around the camera.
 * @param gs Active application and session state to update.
 * @param dt Elapsed frame time in seconds.
 * @return void. Updates entities, block breaking, dropped items, world streaming, and FPS statistics.
 */
static void update(GameState *gs, float dt)
{
    SDL_GetMouseState(&gs->mouseX, &gs->mouseY);

    entity_object_update(&gs->entityObject, &gs->player, &gs->world, dt);
    update_breaking(gs, dt);
    update_dropped_items(gs, dt);

    world_storage_request_update(&gs->world, gs->cam.x, gs->cam.z, CHUNK_RADIUS);

    update_fps(gs);
}

/**
 * @brief Updates dropped-item entities and collects items that are close enough to the player.
 * @param gs Active application and session state containing the item list, world, player, and inventory.
 * @param dt Elapsed frame time in seconds.
 * @return void. Holds the item-list write lock while updating and removing collected entries.
 */
static void update_dropped_items(GameState *gs, float dt)
{
    List *items = &gs->itemEntities;

    list_write_lock(items);

    size_t i = 0;
    while (i < items->count) {
        ItemEntity *item = (ItemEntity *)list_get_locked(items, i);
        if (!item) {
            i++;
            continue;
        }

        entity_object_update(&gs->entityObject, item, &gs->world, dt);

        float dx = item->entity.x - gs->player.entity.x;
        float dy = item->entity.y - gs->player.entity.y;
        float dz = item->entity.z - gs->player.entity.z;
        float distanceSquared = dx * dx + dy * dy + dz * dz;

        if (distanceSquared <= ITEM_PICKUP_DISTANCE * ITEM_PICKUP_DISTANCE &&
            inventory_add_item(&gs->inventory, item->itemType, item->amount)) {
            list_remove_locked(items, i);
            continue;
        }

        i++;
    }

    list_write_unlock(items);
}

/**
 * @brief Updates block-breaking progress while the player is holding the left mouse button.
 * @param gs Active application and session state containing the player, world, inventory, and breaking state.
 * @param dt Elapsed frame time in seconds.
 * @return void. Resets breaking when interaction is unavailable; otherwise applies completed attacks and tool wear.
 */
static void update_breaking(GameState *gs, float dt)
{
    Uint32 buttons = SDL_GetMouseState(NULL, NULL);
    bool holding = (buttons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;

    if (!holding || !gs->mouseCaptured || gs->inventoryOpen || gs->paused) {
        breaking_reset(&gs->breaking);
        return;
    }

    ItemType heldItem = inventory_get_selected_item(&gs->inventory);
    RaycastHit hit;

    if (breaking_update(&gs->breaking, &gs->player, &gs->world,
                        &gs->itemObject, heldItem, dt, &hit)) {
        item_object_attack(&gs->itemObject, heldItem, &gs->player,
                           &gs->world, &gs->itemEntities);

        /* Instant blocks like flowers don't wear the tool */
        if (block_type_health(hit.blockType) > 0.0f)
            inventory_wear_selected_tool(&gs->inventory);
    }
}

/**
 * @brief Counts rendered frames and updates the window title and console statistics once per second.
 * @param gs Active application state containing the window and FPS counters.
 * @return void. Resets the frame counter after reporting the measured FPS and player position.
 */
static void update_fps(GameState *gs)
{
    gs->fpsFrames++;

    Uint32 currentTime = SDL_GetTicks();
    if (currentTime - gs->fpsLastTime < 1000)
        return;

    char title[64];
    snprintf(title, sizeof(title), "3D Game | FPS: %d", gs->fpsFrames);
    SDL_SetWindowTitle(gs->win, title);

    printf("FPS: %d\n", gs->fpsFrames);
    printf("x:%.2f,y:%.2f,z:%.2f\n",
           gs->player.entity.x, gs->player.entity.y, gs->player.entity.z);
    fflush(stdout);

    gs->fpsFrames = 0;
    gs->fpsLastTime = currentTime;
}

/* ==================================================================== */
/*                                Render                                */
/* ==================================================================== */

/**
 * @brief Renders the 3D world, breaking overlay, dropped items, and inventory interface.
 * @param gs Active application and session state containing the renderable resources and UI state.
 * @return void. Issues OpenGL draw commands for the current frame.
 */
static void render(GameState *gs)
{
    glClearColor(0.5f, 0.7f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* -------- 3D -------- */

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    camera_apply(&gs->cam);

    block_textures_bind();
    block_draw_begin();
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    world_draw(&gs->world);
    block_draw_end();
    block_textures_unbind();

    breaking_draw(&gs->breaking);
    draw_dropped_items(gs);

    /* -------- 2D UI -------- */

    inventory_draw(
        &gs->inventory,
        &gs->itemObject,
        gs->inventoryOpen,
        gs->windowWidth,
        gs->windowHeight,
        gs->mouseX,
        gs->mouseY
    );

    if (!gs->inventoryOpen)
        draw_center_crosshair(0.03f, 1.0f, 1.0f, 1.0f, 2.0f);
}

/**
 * @brief Draws all currently stored dropped-item entities.
 * @param gs Active application and session state containing the item list and entity renderer.
 * @return void. Holds the item-list read lock while traversing and drawing the entries.
 */
static void draw_dropped_items(GameState *gs)
{
    List *items = &gs->itemEntities;

    list_read_lock(items);
    for (size_t i = 0; i < items->count; i++) {
        const ItemEntity *item = list_get_locked(items, i);
        if (item)
            entity_object_draw(&gs->entityObject, item);
    }
    list_read_unlock(items);
}

/**
 * @brief Refreshes logical and drawable window dimensions and rebuilds the OpenGL projection.
 * @param gs Application state containing the SDL window and receiving the updated dimensions.
 * @return void. Updates the OpenGL viewport and camera perspective.
 */
static void refresh_viewport(GameState *gs)
{
    SDL_GetWindowSize(gs->win, &gs->windowWidth, &gs->windowHeight);
    SDL_GL_GetDrawableSize(gs->win, &gs->drawableWidth, &gs->drawableHeight);

    glViewport(0, 0, gs->drawableWidth, gs->drawableHeight);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    camera_set_perspective(
        60.0,
        (double)gs->drawableWidth / (double)gs->drawableHeight,
        0.1,
        200.0
    );
    glMatrixMode(GL_MODELVIEW);
}

/* ==================================================================== */
/*                                Events                                */
/* ==================================================================== */

/**
 * @brief Enables or disables relative mouse mode and records the capture state.
 * @param gs Application state whose mouseCaptured field is updated.
 * @param captured true to capture the mouse; false to release it.
 * @return void. Also updates SDL relative mouse mode.
 */
static void set_mouse_captured(GameState *gs, bool captured)
{
    gs->mouseCaptured = captured;
    SDL_SetRelativeMouseMode(captured ? SDL_TRUE : SDL_FALSE);
}

/**
 * @brief Polls and dispatches pending SDL events for the active gameplay session.
 * @param gs Active application state updated in response to window, keyboard, wheel, and mouse events.
 * @return void. May update gameplay flags, camera orientation, inventory selection, or mouse capture.
 */
static void handle_events(GameState *gs)
{
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                gs->inGame = false;
                gs->running = false;
                break;

            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                    event.window.event == SDL_WINDOWEVENT_RESIZED)
                    refresh_viewport(gs);
                break;

            case SDL_KEYDOWN:
                if (!event.key.repeat)
                    handle_key(gs, event.key.keysym.sym);
                break;

            case SDL_MOUSEWHEEL:
                if (!gs->inventoryOpen)
                    inventory_scroll_hotbar(&gs->inventory, event.wheel.y);
                break;

            case SDL_MOUSEMOTION:
                if (gs->inventoryOpen)
                    inventory_handle_drag(&gs->inventory, event.motion.x, event.motion.y,
                                          gs->windowWidth, gs->windowHeight);

                if (gs->mouseCaptured) {
                    gs->cam.yaw -= event.motion.xrel * MOUSE_SENSITIVITY;
                    gs->cam.pitch -= event.motion.yrel * MOUSE_SENSITIVITY;

                    if (gs->cam.pitch > 89.0f) gs->cam.pitch = 89.0f;
                    if (gs->cam.pitch < -89.0f) gs->cam.pitch = -89.0f;
                }
                break;

            case SDL_MOUSEBUTTONUP:
                if (gs->inventoryOpen && event.button.button == SDL_BUTTON_LEFT)
                    inventory_handle_release(&gs->inventory);
                break;

            case SDL_MOUSEBUTTONDOWN:
                handle_mouse_button(gs, &event.button);
                break;
        }
    }
}

/**
 * @brief Handles a gameplay key press, including pause, inventory, mouse capture, and hotbar controls.
 * @param gs Active application and session state affected by the key.
 * @param key SDL key code to process.
 * @return void. Applies the matching gameplay action, if any.
 */
static void handle_key(GameState *gs, SDL_Keycode key)
{
    if (key == SDLK_ESCAPE) {
        if (gs->inventoryOpen) {
            inventory_return_cursor(&gs->inventory);
            inventory_return_craft_slots(&gs->inventory);
            gs->inventoryOpen = false;
            player_set_controls_enabled(&gs->player, true);
            set_mouse_captured(gs, true);
        } else {
            gs->paused = true;
        }
    }

    if (key == SDLK_e) {
        if (gs->inventoryOpen) {
            inventory_return_cursor(&gs->inventory);
            inventory_return_craft_slots(&gs->inventory);
        }

        gs->inventoryOpen = !gs->inventoryOpen;
        player_set_controls_enabled(&gs->player, !gs->inventoryOpen);
        set_mouse_captured(gs, !gs->inventoryOpen);
    }

    if (key == SDLK_TAB && !gs->inventoryOpen)
        set_mouse_captured(gs, !gs->mouseCaptured);

    if (!gs->inventoryOpen && key >= SDLK_1 && key <= SDLK_9)
        inventory_select_hotbar(&gs->inventory, (int)(key - SDLK_1));
}

/**
 * @brief Handles a mouse-button press for inventory interaction or item use.
 * @param gs Active application and session state used by the interaction.
 * @param button SDL mouse-button event containing the button and cursor coordinates.
 * @return void. Updates the inventory or uses the currently selected item when permitted.
 */
static void handle_mouse_button(GameState *gs, const SDL_MouseButtonEvent *button)
{
    if (gs->inventoryOpen) {
        if (button->button == SDL_BUTTON_LEFT) {
            inventory_handle_click(
                &gs->inventory,
                button->x,
                button->y,
                gs->windowWidth,
                gs->windowHeight,
                button->clicks
            );
        } else if (button->button == SDL_BUTTON_RIGHT) {
            inventory_handle_right_click(
                &gs->inventory,
                button->x,
                button->y,
                gs->windowWidth,
                gs->windowHeight
            );
        }
        return;
    }

    if (!gs->mouseCaptured)
        return;

    /* Left button is held, not clicked: see update_breaking */
    if (button->button != SDL_BUTTON_RIGHT)
        return;

    /* A usable block takes the click before the held item does. */
    if (use_targeted_block(gs))
        return;

    ItemType heldItem = inventory_get_selected_item(&gs->inventory);

    if (item_object_use(&gs->itemObject, heldItem, &gs->player, &gs->world))
        inventory_consume_selected(&gs->inventory, 1);
}

/**
 * @brief Uses the block the player is looking at, such as opening a crafting table.
 * @param gs Active application and session state.
 * @return true if a usable block handled the click; otherwise false.
 */
static bool use_targeted_block(GameState *gs)
{
    if (!player_raycast(&gs->player, &gs->world, BREAK_REACH))
        return false;

    if (block_object_use(gs->player.raycast.blockType) != BLOCK_ACTION_OPEN_CRAFTING)
        return false;

    inventory_open_crafting_table(&gs->inventory);
    gs->inventoryOpen = true;
    player_set_controls_enabled(&gs->player, false);
    set_mouse_captured(gs, false);
    return true;
}
