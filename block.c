#include "block.h"
#include <GL/gl.h>

Block block_create(int x, int y, int z, float size, const float colorRed, const float colorGreen, const float colorBlue) {
  Block b = {x, y, z, size, colorRed, colorGreen, colorBlue};
  return b;
}

void block_drew(const Block* block) {
  if (!block) return;

  float h = block->size * 0.5f;

  glPushMatrix();
  glTranslatef((float)block->x, (float)block->y, (float)block->z);

  glColor3f(block->colorRed, block->colorGreen, block->colorBlue);

  glBegin(GL_QUADS);

  // חזית
  glVertex3f(-h, -h,  h);
  glVertex3f( h, -h,  h);
  glVertex3f( h,  h,  h);
  glVertex3f(-h,  h,  h);

  // אחורה
  glVertex3f(-h, -h, -h);
  glVertex3f(-h,  h, -h);
  glVertex3f( h,  h, -h);
  glVertex3f( h, -h, -h);

  // ימין
  glVertex3f( h, -h, -h);
  glVertex3f( h,  h, -h);
  glVertex3f( h,  h,  h);
  glVertex3f( h, -h,  h);

  // שמאל
  glVertex3f(-h, -h, -h);
  glVertex3f(-h, -h,  h);
  glVertex3f(-h,  h,  h);
  glVertex3f(-h,  h, -h);

  // למעלה
  glVertex3f(-h,  h, -h);
  glVertex3f(-h,  h,  h);
  glVertex3f( h,  h,  h);
  glVertex3f( h,  h, -h);

  // למטה
  glVertex3f(-h, -h, -h);
  glVertex3f( h, -h, -h);
  glVertex3f( h, -h,  h);
  glVertex3f(-h, -h,  h);

  glEnd();
  glPopMatrix();
}
