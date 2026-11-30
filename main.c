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

#define SCREEN_W 1600
#define SCREEN_H 1200

#define DEG2RAD 0.01745329251994329577f

typedef struct {
    float x, y, z;
    float yaw;
    float pitch;
} Camera;


/* -------------------- Camera -------------------- */

static void camera_apply(const Camera *cam)
{
    glLoadIdentity();

    glRotatef(-cam->pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-cam->yaw, 0.0f, 1.0f, 0.0f);

    glTranslatef(-cam->x, -cam->y, -cam->z);
}


/* -------------------- Crosshair -------------------- */

static void draw_center_crosshair(
    float size_ndc,
    float r,
    float g,
    float b,
    float line_width
) {
    GLboolean depth_was_enabled = glIsEnabled(GL_DEPTH_TEST);

    if (depth_was_enabled)
        glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    glOrtho(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glLineWidth(line_width);
    glColor3f(r, g, b);

    glBegin(GL_LINES);

        glVertex2f(-size_ndc, size_ndc);
        glVertex2f(size_ndc, -size_ndc);

        glVertex2f(-size_ndc, -size_ndc);
        glVertex2f(size_ndc, size_ndc);

    glEnd();

    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    if (depth_was_enabled)
        glEnable(GL_DEPTH_TEST);
}


/* -------------------- Camera Movement -------------------- */

static void camera_update(Camera *cam, float dt)
{
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    const float speed = 16.0f;

    float yaw = cam->yaw * DEG2RAD;

    float forward_x = -sinf(yaw);
    float forward_z = -cosf(yaw);

    float right_x = cosf(yaw);
    float right_z = -sinf(yaw);

    float move_x = 0.0f;
    float move_z = 0.0f;
    float move_y = 0.0f;

    if (keys[SDL_SCANCODE_W]) {
        move_x += forward_x;
        move_z += forward_z;
    }

    if (keys[SDL_SCANCODE_S]) {
        move_x -= forward_x;
        move_z -= forward_z;
    }

    if (keys[SDL_SCANCODE_D]) {
        move_x += right_x;
        move_z += right_z;
    }

    if (keys[SDL_SCANCODE_A]) {
        move_x -= right_x;
        move_z -= right_z;
    }

    if (keys[SDL_SCANCODE_SPACE])
        move_y += 1.0f;

    if (keys[SDL_SCANCODE_LSHIFT])
        move_y -= 1.0f;

    float length = sqrtf(move_x * move_x + move_z * move_z);

    if (length > 0.0f) {
        move_x /= length;
        move_z /= length;
    }

    float velocity = speed * dt;

    cam->x += move_x * velocity;
    cam->y += move_y * velocity;
    cam->z += move_z * velocity;
}


/* -------------------- Main -------------------- */

int main(void)
{
    srand((unsigned int)time(NULL));

    /* Initialize SDL */

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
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
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(win);

    if (!gl_ctx) {
        fprintf(stderr, "OpenGL context failed: %s\n", SDL_GetError());

        SDL_DestroyWindow(win);
        SDL_Quit();

        return 1;
    }

    glEnable(GL_DEPTH_TEST);

    SDL_SetRelativeMouseMode(SDL_TRUE);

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

    Camera cam = {
        .x = 4.0f,
        .y = 10.0f,
        .z = 12.0f,
        .yaw = 0.0f,
        .pitch = -25.0f
    };

    const int chunk_radius = 5;

    const int seed = rand();
    const int scale = 12;
    const float amplitude = 20.0f;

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
        fprintf(stderr, "Failed to start storage thread.\n");

        world_free(&world);

        SDL_GL_DeleteContext(gl_ctx);
        SDL_DestroyWindow(win);
        SDL_Quit();

        return 1;
    }

    /* Request initial chunks */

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

        /* Calculate delta time */

        Uint64 now = SDL_GetPerformanceCounter();

        float dt = (float)((double)(now - last_counter) / freq);

        last_counter = now;

        if (dt > 0.05f)
            dt = 0.05f;


        /* Process events */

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

            if (event.type == SDL_MOUSEMOTION && mouse_captured) {

                const float sensitivity = 0.15f;

                cam.yaw -= event.motion.xrel * sensitivity;
                cam.pitch -= event.motion.yrel * sensitivity;

                if (cam.pitch > 89.0f)
                    cam.pitch = 89.0f;

                if (cam.pitch < -89.0f)
                    cam.pitch = -89.0f;
            }
        }


        /* Update camera */

        camera_update(&cam, dt);


        /* Request chunk updates */

        world_storage_request_update(
            &world,
            cam.x,
            cam.z,
            chunk_radius
        );


        /* Render */

        glClearColor(0.08f, 0.09f, 0.13f, 1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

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
            fflush(stdout);
        }


        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        camera_apply(&cam);

        world_draw(&world);

        draw_center_crosshair(
            0.03f,
            1.0f,
            1.0f,
            1.0f,
            2.0f
        );


        SDL_GL_SwapWindow(win);
    }


    /* -------------------- Shutdown -------------------- */

    /*
     * world_free stops and joins the storage thread
     * before freeing the shared chunk list.
     */

    world_free(&world);

    SDL_GL_DeleteContext(gl_ctx);
    SDL_DestroyWindow(win);

    SDL_Quit();

    return 0;
}
