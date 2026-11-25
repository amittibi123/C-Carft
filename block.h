#ifndef BLOCK_H
#define BLOCK_H

typedef struct{
  int x;
  int y;
  int z;
  float size;
  const float colorRed;
  const float colorGreen;
  const float colorBlue;
} Block;

Block block_create(int x, int y, int z,float size, const float colorRed, const float colorGreen, const float colorBlue);
void block_drew(const Block* block);

#endif
