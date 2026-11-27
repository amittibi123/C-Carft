#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <GL/glu.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <stdlib.h>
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

static void camera_apply(const Camera *cam) {
    glLoadIdentity();

    glRotatef(-cam->pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(-cam->yaw,   0.0f, 1.0f, 0.0f);

    glTranslatef(-cam->x, -cam->y, -cam->z);
}

static void draw_center_crosshair(float size_ndc, float r, float g, float b, float line_width) {
    GLboolean depth_was_enabled = glIsEnabled(GL_DEPTH_TEST);
    if (depth_was_enabled) {
        glDisable(GL_DEPTH_TEST);
    }

    // שומרים את מטריצות ההקרנה והמודל הקיימות של התלת-ממד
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
        // אלכסון ראשון: מפינה שמאלית-עליונה לימנית-תחתונה
        glVertex2f(-size_ndc,  size_ndc);
        glVertex2f( size_ndc, -size_ndc);

        // אלכסון שני: מפינה שמאלית-תחתונה לימנית-עליונה
        glVertex2f(-size_ndc, -size_ndc);
        glVertex2f( size_ndc,  size_ndc);
    glEnd();

    // מחזירים את המטריצות של התלת-ממד בדיוק כפי שהיו
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    if (depth_was_enabled) {
        glEnable(GL_DEPTH_TEST);
    }
}

static void camera_update(Camera *cam, float dt) {
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    const float speed = 16.0f;

    float yaw = cam->yaw * DEG2RAD;

    // Camera direction
    float forward_x = -sinf(yaw);
    float forward_z = -cosf(yaw);

    float right_x = cosf(yaw);
    float right_z = -sinf(yaw);

    float move_x = 0.0f;
    float move_z = 0.0f;
    float move_y = 0.0f;

    // Forward / backward
    if (keys[SDL_SCANCODE_W]) {
        move_x += forward_x;
        move_z += forward_z;
    }

    if (keys[SDL_SCANCODE_S]) {
        move_x -= forward_x;
        move_z -= forward_z;
    }

    // Left / right
    if (keys[SDL_SCANCODE_D]) {
        move_x += right_x;
        move_z += right_z;
    }

    if (keys[SDL_SCANCODE_A]) {
        move_x -= right_x;
        move_z -= right_z;
    }

    // Vertical movement
    if (keys[SDL_SCANCODE_SPACE]) {
        move_y += 1.0f;
    }

    if (keys[SDL_SCANCODE_LSHIFT]) {
        move_y -= 1.0f;
    }

    // Normalize horizontal movement
    float length = sqrtf(move_x * move_x + move_z * move_z);

    if (length > 0.0f) {
        move_x /= length;
        move_z /= length;
    }

    // Apply movement
    float velocity = speed * dt;

    cam->x += move_x * velocity;
    cam->y += move_y * velocity;
    cam->z += move_z * velocity;
}

int main(void) {
    srand((unsigned int)time(NULL));
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window *win = SDL_CreateWindow(
        "3D Camera + Chanks",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H,
        SDL_WINDOW_OPENGL
    );

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(win);
    glEnable(GL_DEPTH_TEST);

    // נעילת העכבר לקבלת תנועה יחסית למצלמה
    SDL_SetRelativeMouseMode(SDL_TRUE);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)SCREEN_W / (double)SCREEN_H, 0.1, 200.0);
    glMatrixMode(GL_MODELVIEW);


    World world = world_create();

    Camera cam = {
        .x = 4.0f,
        .y = 10.0f,
        .z = 12.0f,
        .yaw = 0.0f,
        .pitch = -25.0f
    };

    const int chunk_radius = 10; // 5x5 צ'אנקים סביב המצלמה
    world_update_chunks(&world, cam.x, cam.z, chunk_radius);
    srand((unsigned int)time(NULL));
    const int speed = rand();
    const int scale = 12;
    const float amplitude = 10.0f;

    // רשת של 3x3 צ'אנקים צמודים (כפולות של CHANK_SIZE)
    for (int cx = -10; cx <= 10; cx++) {
        for (int cz = -10; cz <= 10; cz++) {
            Chank ch = chank_gen(
                &world.chunks,
                cx * CHANK_SIZE,
                0,
                cz * CHANK_SIZE,
                speed,
                scale,
                amplitude
            );
            world_add_chunk(&world, ch);
        }
    }


    bool running = true;
    bool mouse_captured = true;
    SDL_Event event;
    Uint64 last_counter = SDL_GetPerformanceCounter();
    double freq = (double)SDL_GetPerformanceFrequency();

    while (running) {
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = (float)((double)(now - last_counter) / freq);
        last_counter = now;
        if (dt > 0.05f) dt = 0.05f;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }
                // מקש TAB לשחרור/החזרת העכבר בזמן בדיקות
                if (event.key.keysym.sym == SDLK_TAB) {
                    mouse_captured = !mouse_captured;
                    SDL_SetRelativeMouseMode(mouse_captured ? SDL_TRUE : SDL_FALSE);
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

        camera_update(&cam, dt);
        world_update_chunks(&world, cam.x, cam.z, chunk_radius);

        glClearColor(0.08f, 0.09f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // קודם מפעילים את המצלמה, ורק אז מציירים את העולם
        camera_apply(&cam);
        world_draw(&world);

        // ציור X במרכז המסך מעל הכל
        draw_center_crosshair(0.03f, 1.0f, 1.0f, 1.0f, 2.0f);

        SDL_GL_SwapWindow(win);
    }

    world_free(&world);
    SDL_GL_DeleteContext(gl_ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
