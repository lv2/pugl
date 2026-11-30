// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

#ifndef EXAMPLES_CUBE_RENDERER_H
#define EXAMPLES_CUBE_RENDERER_H

#include "cube.h"
#include "shader_program.h"

#include "glad/glad.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
  GLuint program;
  GLuint ubo;
  GLuint vao;
  GLuint vbo;
  GLuint colorVbo;
  GLuint instanceVbo;
  GLuint ibo;
} CubeRenderer;

ShaderProgram
loadCubeProgram(const char* headerSource);

void
setupCubeRenderer(CubeRenderer* renderer,
                  GLuint        program,
                  unsigned      numInitialCubes,
                  const Cube    initialCubes[]);

void
teardownCubeRenderer(CubeRenderer* renderer);

void
renderCube(const CubeRenderer* renderer,
           unsigned            numCubes,
           const Cube          cubes[],
           uint16_t            viewWidth,
           uint16_t            viewHeight,
           bool                wireframe);

#endif // EXAMPLES_CUBE_RENDERER_H
