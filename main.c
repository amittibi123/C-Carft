#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <GL/glu.h>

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
#include "textures.h"


#define SCREEN_W 1600
#define SCREEN_H 1200


/* -------------------- Main -------------------- */

int main(void)
{
    srand((unsigned int)time(NULL));


    /* -------------------- Initialize SDL -------------------- */

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {

        fprintf(
            stderr,
            "SDL_Init failed: %s\n",
            SDL_GetError()
        );

        return 1;
    }


    SDL_Window *win = SDL_CreateWindow(
        "3D Camera + Chanks",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_W,
        SCREEN_H,
        SDL_WINDOW_OPENGL
    );


    if (!win) {

        fprintf(
            stderr,
            "Window creation failed: %s\n",
            SDL_GetError()
        );

        SDL_Quit();

        return 1;
    }


    /* -------------------- OpenGL Context -------------------- */

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(win);


    if (!gl_ctx) {

        fprintf(
            stderr,
            "OpenGL context failed: %s\n",
            SDL_GetError()
        );

        SDL_DestroyWindow(win);
        SDL_Quit();

        return 1;
    }


    glEnable(GL_DEPTH_TEST);


    /* -------------------- Initialize Textures -------------------- */

    if (!block_textures_init()) {

        fprintf(
            stderr,
            "Failed to initialize block textures.\n"
        );

        SDL_GL_DeleteContext(gl_ctx);
        SDL_DestroyWindow(win);
        SDL_Quit();

        return 1;
    }


    /* -------------------- Mouse -------------------- */

    SDL_SetRelativeMouseMode(SDL_TRUE);


    /* -------------------- Projection -------------------- */

    glMatrixMode(GL_PROJECTION);

    glLoadIdentity();

    gluPerspective(
        60.0,
        (double)SCREEN_W / (double)SCREEN_H,
        0.1,
        200.0
    );

    glMatrixMode(GL_MODELVIEW);


    /* -------------------- World -------------------- */

    World world = world_create();


    /* -------------------- Camera -------------------- */

    Camera cam = {
        .x = 4.0f,
        .y = 10.0f,
        .z = 12.0f,

        .yaw = 0.0f,
        .pitch = -25.0f
    };


    /* -------------------- Player -------------------- */

    Player player = player_create(
        4.0f,
        60.0f,
        12.0f,
        &cam
    );


    /* -------------------- World Settings -------------------- */

    const int chunk_radius = 7;

    const int seed = rand();

    const int scale = 25;

    const float amplitude = 20.0f;


    /* -------------------- FPS -------------------- */

    Uint32 fps_last_time = SDL_GetTicks();

    int fps_frames = 0;
    int fps = 0;


    /* -------------------- Storage Thread -------------------- */

    if (!world_storage_start(
        &world,
        seed,
        scale,
        amplitude
    )) {

        fprintf(
            stderr,
            "Failed to start storage thread.\n"
        );

        world_free(&world);

        block_textures_free();

        SDL_GL_DeleteContext(gl_ctx);
        SDL_DestroyWindow(win);

        SDL_Quit();

        return 1;
    }


    /* -------------------- Initial Chunks -------------------- */

    world_storage_request_update(
        &world,
        cam.x,
        cam.z,
        chunk_radius
    );


    /* -------------------- Game Loop -------------------- */

    bool running = true;

    bool mouse_captured = true;

    SDL_Event event;


    Uint64 last_counter = SDL_GetPerformanceCounter();

    double freq = (double)SDL_GetPerformanceFrequency();


    while (running) {


        /* -------------------- Delta Time -------------------- */

        Uint64 now = SDL_GetPerformanceCounter();

        float dt = (float)(
            (double)(now - last_counter) / freq
        );

        last_counter = now;


        if (dt > 0.05f)
            dt = 0.05f;


        /* -------------------- Events -------------------- */

        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_QUIT) {
                running = false;
            }


            if (event.type == SDL_KEYDOWN) {

                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }


                if (event.key.keysym.sym == SDLK_TAB) {

                    mouse_captured = !mouse_captured;

                    SDL_SetRelativeMouseMode(
                        mouse_captured ? SDL_TRUE : SDL_FALSE
                    );
                }
            }



            /* -------------------- Mouse Movement -------------------- */

            if (
                event.type == SDL_MOUSEMOTION &&
                mouse_captured
            ) {

                const float sensitivity = 0.15f;

                cam.yaw -= event.motion.xrel * sensitivity;

                cam.pitch -= event.motion.yrel * sensitivity;


                if (cam.pitch > 89.0f)
                    cam.pitch = 89.0f;

                if (cam.pitch < -89.0f)
                    cam.pitch = -89.0f;


            }

            if (event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {

                Block *block = player_raycast(&player, &world, 6.0f);

                if (block) {
                    block->type = BLOCK_AIR;
                }
            }
        }


        /* -------------------- Update Camera -------------------- */

        camera_update(&cam, dt);


        /* -------------------- Request Chunk Updates -------------------- */

        world_storage_request_update(
            &world,
            cam.x,
            cam.z,
            chunk_radius
        );


        /* -------------------- Clear Screen -------------------- */

        glClearColor(0.5f, 0.7f, 1.0f, 1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );


        /* -------------------- FPS -------------------- */

        fps_frames++;

        Uint32 current_time = SDL_GetTicks();


        if (current_time - fps_last_time >= 1000) {

            fps = fps_frames;

            fps_frames = 0;

            fps_last_time = current_time;


            char title[64];

            snprintf(
                title,
                sizeof(title),
                "3D Game | FPS: %d",
                fps
            );

            SDL_SetWindowTitle(win, title);

            printf("FPS: %d\n", fps);

            printf("x:%.2f,y:%.2f,z:%.2f\n", player.entity.x, player.entity.y, player.entity.z);
            fflush(stdout);
        }




        /* -------------------- Model View -------------------- */

        glMatrixMode(GL_MODELVIEW);

        glLoadIdentity();


        /* -------------------- Player Update -------------------- */

        player_update(
            &player,
            &world,
            dt
        );


        /* -------------------- Camera -------------------- */

        camera_apply(&cam);


        /* -------------------- Block Rendering -------------------- */

        /*
         * Bind the atlas once for the entire frame.
         */

        block_textures_bind();


        /*
         * Enable batch rendering.
         *
         * block_drew starts glBegin lazily after
         * world_draw calculates the frustum.
         */

        block_draw_begin();


        world_draw(&world);


        /*
         * Finish the batch.
         */

        block_draw_end();


        /*
         * No more block textures are needed this frame.
         */

        block_textures_unbind();


        /* -------------------- Crosshair -------------------- */

        draw_center_crosshair(
            0.03f,
            1.0f,
            1.0f,
            1.0f,
            2.0f
        );


        /* -------------------- Present Frame -------------------- */

        SDL_GL_SwapWindow(win);
    }


    /* -------------------- Shutdown -------------------- */

    /*
     * Stop and join the storage thread.
     */

    world_free(&world);


    /*
     * Delete OpenGL textures while the context
     * is still alive.
     */

    block_textures_free();


    SDL_GL_DeleteContext(gl_ctx);

    SDL_DestroyWindow(win);

    SDL_Quit();


    return 0;
}
