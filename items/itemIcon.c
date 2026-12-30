#include "itemIcon.h"

#include <stdbool.h>

GLuint item_icon_create(const char *const art[ITEM_ICON_SIZE], const uint8_t headColor[3])
{
    static const uint8_t woodColor[3] = {140, 95, 45};
    uint8_t pixels[ITEM_ICON_SIZE][ITEM_ICON_SIZE][4] = {0};
    GLuint texture = 0;

    for (int y = 0; y < ITEM_ICON_SIZE; y++)
    {
        /* OpenGL rows go from the bottom up */
        const char *row = art[ITEM_ICON_SIZE - 1 - y];

        for (int x = 0; x < ITEM_ICON_SIZE; x++)
        {
            if (row[x] == '.')
            {
                continue;
            }

            const uint8_t *color = row[x] == 'H' ? headColor : woodColor;

            for (int c = 0; c < 3; c++)
            {
                pixels[y][x][c] = color[c];
            }

            pixels[y][x][3] = 255;
        }
    }

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, ITEM_ICON_SIZE, ITEM_ICON_SIZE, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}
