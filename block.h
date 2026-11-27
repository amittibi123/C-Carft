#ifndef BLOCK_H
#define BLOCK_H

#ifndef CHANK_SIZE
#define CHANK_SIZE 9
#endif

typedef struct {
    int x;
    int y;
    int z;
    float size;
    float colorRed;
    float colorGreen;
    float colorBlue;
} Block;

Block block_create(int x, int y, int z, float size, float colorRed, float colorGreen, float colorBlue);
void block_drew(const Block blocks[][CHANK_SIZE], int x, int z);
int block_get_drawn_faces(void);
void block_reset_drawn_faces(void);

#endif
