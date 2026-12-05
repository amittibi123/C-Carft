#ifndef TEXTURES_H
#define TEXTURES_H

#include <stdbool.h>

bool block_textures_init(void);

void block_textures_bind(void);
void block_textures_unbind(void);

void block_textures_free(void);

#endif
