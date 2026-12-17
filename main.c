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

#define SCREEN_W 1600
#define SCREEN_H 900
#define ITEM_PICKUP_DISTANCE 1.35f

static void handle_block_break(
    Player *player,
    World *world,
    List *itemEntities,
    const ItemObject *itemObject
)
{
    if (!player_raycast(player, world, 6.0f))
        return;

    const RaycastHit hit = player->raycast;
    ItemType itemType = item_object_item_from_block(hit.blockType);

    if (!world_set_block_at(world, hit.x, hit.y, hit.z, BLOCK_AIR))
        return;

    if (itemType == ITEM_TYPE_NONE)
        return;

    ItemEntity droppedItem = item_entity_create(
        (float)hit.x,
        (float)hit.y + 0.25f,
        (float)hit.z,
        itemType,
        1,
        itemObject
    );

    list_add(itemEntities, &droppedItem);
}

static void update_dropped_items(
    List *itemEntities,
    EntityObject *entityObject,
    const World *world,
    Player *player,
    Inventory *inventory,
    float dt
)
{
    if (!itemEntities || !entityObject || !player || !inventory)
        return;

    list_write_lock(itemEntities);

    size_t i = 0;
    while (i < itemEntities->count) {
        ItemEntity *item = (ItemEntity *)list_get_locked(itemEntities, i);
        if (!item) {
            i++;
            continue;
        }

        entity_object_update(entityObject, item, world, dt);

        float dx = item->entity.x - player->entity.x;
        float dy = item->entity.y - player->entity.y;
        float dz = item->entity.z - player->entity.z;
        float distanceSquared = dx * dx + dy * dy + dz * dz;

        if (distanceSquared <= ITEM_PICKUP_DISTANCE * ITEM_PICKUP_DISTANCE &&
            inventory_add_item(inventory, item->itemType, item->amount)) {
            list_remove_locked(itemEntities, i);
            continue;
        }

        i++;
    }

    list_write_unlock(itemEntities);
}

static void draw_dropped_items(List *itemEntities, EntityObject *entityObject)
{
    if (!itemEntities || !entityObject)
        return;

    list_read_lock(itemEntities);
    for (size_t i = 0; i < itemEntities->count; i++) {
        const ItemEntity *item = list_get_locked(itemEntities, i);
        if (item)
            entity_object_draw(entityObject, item);
    }
    list_read_unlock(itemEntities);
}

int main(void)
{
    srand((unsigned int)time(NULL));

    /* -------------------- Initialize SDL -------------------- */

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    SDL_Window *win = SDL_CreateWindow(
        "3D Camera + Chanks",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_W,
        SCREEN_H,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );

    if (!win) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    /* -------------------- Fullscreen -------------------- */

    if (SDL_SetWindowFullscreen(win, SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) {
        fprintf(stderr, "Failed to enter fullscreen: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    /* Window dimensions are used by the 2D UI and mouse coordinates.
       Drawable dimensions are used by OpenGL's viewport and projection. */
    int windowWidth = 0;
    int windowHeight = 0;
    SDL_GetWindowSize(win, &windowWidth, &windowHeight);

    /* -------------------- OpenGL Context -------------------- */

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(win);
    if (!gl_ctx) {
        fprintf(stderr, "OpenGL context failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    /* OpenGL uses drawable pixels; SDL mouse/UI coordinates use window units. */
    int drawableWidth = 0;
    int drawableHeight = 0;
    SDL_GL_GetDrawableSize(win, &drawableWidth, &drawableHeight);
    glViewport(0, 0, drawableWidth, drawableHeight);
    glEnable(GL_DEPTH_TEST);

    bool appRunning = true;

    while (appRunning) {
        /* -------------------- Main Menu -------------------- */

        SDL_SetRelativeMouseMode(SDL_FALSE);
        SDL_ShowCursor(SDL_ENABLE);      /* תפריט ההשהיה מסתיר את הסמן */
        glDisable(GL_DEPTH_TEST);        /* המשחק משאיר אותו דלוק */

        SDL_GetWindowSize(win, &windowWidth, &windowHeight);

        char selected_save[SAVE_NAME_MAX] = {0};
        bool paused = false;

        if (!menu_run(win, windowWidth, windowHeight,
                      selected_save, sizeof(selected_save)))
            break;

        /* ייתכן שגודל החלון השתנה בזמן התפריט */
        SDL_GetWindowSize(win, &windowWidth, &windowHeight);
        SDL_GL_GetDrawableSize(win, &drawableWidth, &drawableHeight);
        glViewport(0, 0, drawableWidth, drawableHeight);
        glEnable(GL_DEPTH_TEST);

        SaveMeta saveMeta;

        if (!save_load_meta(selected_save, &saveMeta)) {
            save_meta_defaults(&saveMeta);
            saveMeta.seed = rand();

            if (!save_write_meta(selected_save, &saveMeta)) {
                fprintf(stderr, "Failed to create save metadata.\n");
                SDL_GL_DeleteContext(gl_ctx);
                SDL_DestroyWindow(win);
                SDL_Quit();
                return 1;
            }
        }

        /* -------------------- Initialize Textures -------------------- */

        if (!block_textures_init()) {
            fprintf(stderr, "Failed to initialize block textures.\n");
            SDL_GL_DeleteContext(gl_ctx);
            SDL_DestroyWindow(win);
            SDL_Quit();
            return 1;
        }

        ItemObject itemObject = {0};
        if (!item_object_init(&itemObject)) {
            fprintf(stderr, "Failed to initialize items.\n");
            block_textures_free();
            SDL_GL_DeleteContext(gl_ctx);
            SDL_DestroyWindow(win);
            SDL_Quit();
            return 1;
        }

        /* -------------------- Projection -------------------- */

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        camera_set_perspective(
            60.0,
            (double)drawableWidth / (double)drawableHeight,
            0.1,
            200.0
        );
        glMatrixMode(GL_MODELVIEW);



        /* -------------------- World -------------------- */

        World world = world_create();

        char chunkDir[WORLD_DIR_MAX];
        save_chunk_dir(selected_save, chunkDir, sizeof(chunkDir));

        if (!world_set_directory(&world, chunkDir)) {
            fprintf(stderr, "Failed to set world directory: %s\n", chunkDir);
            world_free(&world);
            SDL_GL_DeleteContext(gl_ctx);
            SDL_DestroyWindow(win);
            SDL_Quit();
            return 1;
        }
        /* -------------------- Camera -------------------- */

        Camera cam = {
            .x = saveMeta.playerX,
            .y = saveMeta.playerY,
            .z = saveMeta.playerZ,
            .yaw = 0.0f,
            .pitch = -25.0f
        };

        /* -------------------- Entity System -------------------- */

        EntityObject entityObject;
        entity_object_init(&entityObject);

        Player player = player_create(saveMeta.playerX, saveMeta.playerY, saveMeta.playerZ, &cam);
        init_player(&entityObject);
        init_item_entity(&entityObject);

        /* List stores ItemEntity values. Entity is the first member of ItemEntity. */
        List itemEntities = list_create(sizeof(ItemEntity));
        if (!itemEntities.lock) {
            fprintf(stderr, "Failed to create item entity list.\n");
            item_object_free(&itemObject);
            world_free(&world);
            block_textures_free();
            SDL_GL_DeleteContext(gl_ctx);
            SDL_DestroyWindow(win);
            SDL_Quit();
            return 1;
        }

        Inventory inventory;
        inventory_init(&inventory);

        bool inventoryOpen = false;
        bool mouseCaptured = true;
        int mouseX = windowWidth / 2;
        int mouseY = windowHeight / 2;
        SDL_SetRelativeMouseMode(SDL_TRUE);

        /* -------------------- World Settings -------------------- */

        const int chunk_radius = 7;
        const int seed = saveMeta.seed;
        const int scale = saveMeta.scale;
        const float amplitude = saveMeta.amplitude;
        /* -------------------- FPS -------------------- */

        Uint32 fps_last_time = SDL_GetTicks();
        int fps_frames = 0;
        int fps = 0;

        /* -------------------- Storage Thread -------------------- */

        if (!world_storage_start(&world, seed, scale, amplitude)) {
            fprintf(stderr, "Failed to start storage thread.\n");
            list_free(&itemEntities);
            world_free(&world);
            item_object_free(&itemObject);
            block_textures_free();
            SDL_GL_DeleteContext(gl_ctx);
            SDL_DestroyWindow(win);
            SDL_Quit();
            return 1;
        }

        world_storage_request_update(&world, cam.x, cam.z, chunk_radius);

        /* -------------------- Game Loop -------------------- */

        bool running = true;
        SDL_Event event;
        Uint64 last_counter = SDL_GetPerformanceCounter();
        double freq = (double)SDL_GetPerformanceFrequency();

        while (running) {
            Uint64 now = SDL_GetPerformanceCounter();
            float dt = (float)((double)(now - last_counter) / freq);
            last_counter = now;
            if (dt > 0.05f)
                dt = 0.05f;

            /* -------------------- Events -------------------- */

            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT)
                    running = false;

                if (event.type == SDL_WINDOWEVENT &&
                    (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                     event.window.event == SDL_WINDOWEVENT_RESIZED)) {

                    SDL_GetWindowSize(win, &windowWidth, &windowHeight);
                    SDL_GL_GetDrawableSize(win, &drawableWidth, &drawableHeight);

                    glViewport(0, 0, drawableWidth, drawableHeight);

                    glMatrixMode(GL_PROJECTION);
                    glLoadIdentity();
                    camera_set_perspective(
                        60.0,
                        (double)drawableWidth / (double)drawableHeight,
                        0.1,
                        200.0
                    );
                    glMatrixMode(GL_MODELVIEW);
                     }

                if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                    SDL_Keycode key = event.key.keysym.sym;

                    if (key == SDLK_ESCAPE) {
                        if (inventoryOpen) {
                            inventory_return_cursor(&inventory);
                            inventoryOpen = false;
                            player_set_controls_enabled(&player, true);
                            mouseCaptured = true;
                            SDL_SetRelativeMouseMode(SDL_TRUE);
                        } else {
                            paused = true;
                        }
                    }
                    if (key == SDLK_e) {
                        if (inventoryOpen)
                            inventory_return_cursor(&inventory);
                        inventoryOpen = !inventoryOpen;
                        player_set_controls_enabled(&player, !inventoryOpen);
                        mouseCaptured = !inventoryOpen;
                        SDL_SetRelativeMouseMode(mouseCaptured ? SDL_TRUE : SDL_FALSE);
                    }

                    if (key == SDLK_TAB && !inventoryOpen) {
                        mouseCaptured = !mouseCaptured;
                        SDL_SetRelativeMouseMode(mouseCaptured ? SDL_TRUE : SDL_FALSE);
                    }

                    if (!inventoryOpen && key >= SDLK_1 && key <= SDLK_9)
                        inventory_select_hotbar(&inventory, (int)(key - SDLK_1));
                }

                if (event.type == SDL_MOUSEWHEEL && !inventoryOpen)
                    inventory_scroll_hotbar(&inventory, event.wheel.y);

                if (event.type == SDL_MOUSEMOTION && mouseCaptured) {
                    const float sensitivity = 0.15f;
                    cam.yaw -= event.motion.xrel * sensitivity;
                    cam.pitch -= event.motion.yrel * sensitivity;

                    if (cam.pitch > 89.0f) cam.pitch = 89.0f;
                    if (cam.pitch < -89.0f) cam.pitch = -89.0f;
                }

                if (event.type == SDL_MOUSEBUTTONDOWN) {
                    if (inventoryOpen) {
                        if (event.button.button == SDL_BUTTON_LEFT) {
                            inventory_handle_click(
                                &inventory,
                                event.button.x,
                                event.button.y,
                                windowWidth,
                                windowHeight
                            );
                        }
                    } else if (mouseCaptured) {
                        ItemType heldItem = inventory_get_selected_item(&inventory);

                        if (event.button.button == SDL_BUTTON_LEFT) {
                            item_object_attack(&itemObject, heldItem, &player, &world);
                            handle_block_break(&player, &world, &itemEntities, &itemObject);
                        } else if (event.button.button == SDL_BUTTON_RIGHT) {
                            if (item_object_use(&itemObject, heldItem, &player, &world))
                                inventory_consume_selected(&inventory, 1);
                        }
                    }
                }
            }

            SDL_GetMouseState(&mouseX, &mouseY);

            /* -------------------- Update Entities -------------------- */

            entity_object_update(&entityObject, &player, &world, dt);
            update_dropped_items(
                &itemEntities,
                &entityObject,
                &world,
                &player,
                &inventory,
                dt
            );

            /* -------------------- Request Chunk Updates -------------------- */

            world_storage_request_update(&world, cam.x, cam.z, chunk_radius);

            /* -------------------- Clear Screen -------------------- */

            glClearColor(0.5f, 0.7f, 1.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            /* -------------------- FPS -------------------- */

            fps_frames++;
            Uint32 current_time = SDL_GetTicks();
            if (current_time - fps_last_time >= 1000) {
                fps = fps_frames;
                fps_frames = 0;
                fps_last_time = current_time;

                char title[64];
                snprintf(title, sizeof(title), "3D Game | FPS: %d", fps);
                SDL_SetWindowTitle(win, title);

                printf("FPS: %d\n", fps);
                printf("x:%.2f,y:%.2f,z:%.2f\n", player.entity.x, player.entity.y, player.entity.z);
                fflush(stdout);
            }

            /* -------------------- 3D Rendering -------------------- */

            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();
            camera_apply(&cam);

            block_textures_bind();
            block_draw_begin();
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(GL_LESS);
            glDepthMask(GL_TRUE);
            world_draw(&world);
            block_draw_end();
            block_textures_unbind();

            draw_dropped_items(&itemEntities, &entityObject);

            /* -------------------- 2D UI -------------------- */

            inventory_draw(
                &inventory,
                &itemObject,
                inventoryOpen,
                windowWidth,
                windowHeight,
                mouseX,
                mouseY
            );

            if (!inventoryOpen) {
                draw_center_crosshair(0.03f, 1.0f, 1.0f, 1.0f, 2.0f);
            }
            if (paused) {
                SDL_SetRelativeMouseMode(SDL_FALSE);
                mouseCaptured = false;

                if (pase_manu_run(win, windowWidth, windowHeight)) {
                    paused = false;
                    mouseCaptured = true;
                    SDL_SetRelativeMouseMode(SDL_TRUE);

                    last_counter = SDL_GetPerformanceCounter();
                    continue;
                } else {
                    running = false;
                    break;
                }
            }

            SDL_GL_SwapWindow(win);
        }

        /* -------------------- Shutdown -------------------- */
        saveMeta.hasPlayer = true;
        saveMeta.playerX = player.entity.x;
        saveMeta.playerY = player.entity.y;
        saveMeta.playerZ = player.entity.z;

        if (!save_write_meta(selected_save, &saveMeta))
            fprintf(stderr, "Failed to save world metadata.\n");

        world_free(&world);
        list_free(&itemEntities);
        item_object_free(&itemObject);
        block_textures_free();
    }
    SDL_GL_DeleteContext(gl_ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
