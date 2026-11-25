#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <GL/glu.h>
#include <stdbool.h>
#include <stdint.h>
#include "block.h"

#define SCREEN_W 800
#define SCREEN_H 600


int main(void) {
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window *win = SDL_CreateWindow(
        "3D game",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H,
        SDL_WINDOW_OPENGL
    );

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(win);
    glEnable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)SCREEN_W / (double)SCREEN_H, 0.1, 100.0);

    bool running = true;
    SDL_Event event;

    Block block = block_create(0.0f, 0.0f, 0.0f, 1.5f, 0.5f, 0.5f, 0.5f);     

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                running = false;
            }
        }


        glClearColor(0.08f, 0.08f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // הזזת "העולם" אחורה כדי שהקובייה ב-(0,0,0) תהיה מול המצלמה
        glTranslatef(0.0f, 0.0f, -4.0f);

        block_drew(&block);

        SDL_GL_SwapWindow(win);
        SDL_Delay(16);
    }

    SDL_GL_DeleteContext(gl_ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
