// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

#ifndef EXAMPLES_CUBE_VIEW_H
#define EXAMPLES_CUBE_VIEW_H

#include "cube.h"
#include "cube_data.h"

#include <puglutil/mat.h>

#include <pugl/gl.h>

#include <stdbool.h>

static inline void
displayCube(const Cube* const cube,
            const uint16_t    viewWidth,
            const uint16_t    viewHeight,
            const bool        wireframe)
{
  const float aspect = (float)viewWidth / (float)viewHeight;

  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CW);

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  glViewport(0, 0, viewWidth, viewHeight);

  mat4 projection;
  perspective(projection, 1.8f, aspect, 1.0f, 100.0f);
  glLoadMatrixf((const float*)projection);

  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glTranslatef(-cube->pos[0], -cube->pos[1], -cube->pos[2]);
  glRotatef(cube->xAngle, 0.0f, 1.0f, 0.0f);
  glRotatef(cube->yAngle, 1.0f, 0.0f, 0.0f);

  if (!wireframe) {
    // Draw cube surfaces
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, cubeStripVertices);
    glColorPointer(3, GL_FLOAT, 0, cubeStripColorVertices);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 14);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
  } else {
    // Draw cube wireframe
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, cubeFrontLineLoop);
    glColorPointer(3, GL_FLOAT, 0, cubeFrontLineLoopColors);
    glDrawArrays(GL_LINE_LOOP, 0, 4);
    glVertexPointer(3, GL_FLOAT, 0, cubeBackLineLoop);
    glColorPointer(3, GL_FLOAT, 0, cubeBackLineLoopColors);
    glDrawArrays(GL_LINE_LOOP, 0, 4);
    glVertexPointer(3, GL_FLOAT, 0, cubeSideLines);
    glColorPointer(3, GL_FLOAT, 0, cubeSideLineColors);
    glDrawArrays(GL_LINES, 0, 8);
    glDisableClientState(GL_VERTEX_ARRAY);
  }
}

#endif // EXAMPLES_CUBE_VIEW_H
