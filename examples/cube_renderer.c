// Copyright 2012-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

// Include shader string headers generated from the source files
#include "shaders_cube_frag.h"
#include "shaders_cube_vert.h"

#include "cube_data.h"
#include "cube_renderer.h"
#include "shader_program.h"
#include "shader_utils.h"

#include "glad/glad.h"

#include <puglutil/mat.h>

#include <stdbool.h>
#include <stddef.h>

static const unsigned cubeStripIndices[14] =
  {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};

ShaderProgram
loadCubeProgram(const char* const headerSource)
{
  ShaderProgram program = {0, 0, 0};

  // Compile (headered) rectangle vertex/fragment shaders into a program
  const char* const vertexSource   = (const char*)shaders_cube_vert;
  const char* const fragmentSource = (const char*)shaders_cube_frag;
  if (headerSource && vertexSource && fragmentSource) {
    program = compileProgram(headerSource, vertexSource, fragmentSource);
  }

  return program;
}

void
setupCubeRenderer(CubeRenderer* const renderer,
                  const GLuint        program,
                  const unsigned      numInitialCubes,
                  const Cube          initialCubes[])
{
  const GLuint globalsIndex = glGetUniformBlockIndex(program, "CubeBlock");

  renderer->program = program;

  // Uniform buffer
  glGenBuffers(1, &renderer->ubo);
  glBindBuffer(GL_UNIFORM_BUFFER, renderer->ubo);
  glBindBufferBase(GL_UNIFORM_BUFFER, globalsIndex, renderer->ubo);

  // VAO contains the structure of the data
  glGenVertexArrays(1, &renderer->vao);
  glBindVertexArray(renderer->vao);

  // Model VBO contains model vertex data
  glGenBuffers(1, &renderer->vbo);
  glBindBuffer(GL_ARRAY_BUFFER, renderer->vbo);
  glBufferData(GL_ARRAY_BUFFER,
               sizeof(cubeStripVertices),
               cubeStripVertices,
               GL_STATIC_DRAW);

  // Attribute 0 is vertex position, 3 floats from the model VBO
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), NULL);

  // Color VBO contains model vertex color data
  glGenBuffers(1, &renderer->colorVbo);
  glBindBuffer(GL_ARRAY_BUFFER, renderer->colorVbo);
  glBufferData(GL_ARRAY_BUFFER,
               sizeof(cubeStripColorVertices),
               cubeStripColorVertices,
               GL_STATIC_DRAW);

  // Attribute 1 is vertex color, 3 floats from the color VBO
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), NULL);

  // Instance VBO contains instance attribute data
  glGenBuffers(1, &renderer->instanceVbo);
  glBindBuffer(GL_ARRAY_BUFFER, renderer->instanceVbo);
  glBufferData(GL_ARRAY_BUFFER,
               (GLsizeiptr)(numInitialCubes * sizeof(Cube)),
               initialCubes,
               GL_STREAM_DRAW);

  // Attribute 1 is world position
  glEnableVertexAttribArray(2);
  glVertexAttribDivisor(2, 14);
  glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Cube), NULL);

  // Attribute 2 is size
  glEnableVertexAttribArray(3);
  glVertexAttribDivisor(3, 14);
  glVertexAttribPointer(
    3, 1, GL_FLOAT, GL_FALSE, sizeof(Cube), (const void*)offsetof(Cube, size));

  // Attribute 3 is xAngle
  glEnableVertexAttribArray(4);
  glVertexAttribDivisor(4, 14);
  glVertexAttribPointer(4,
                        1,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Cube),
                        (const void*)offsetof(Cube, xAngle));

  // Attribute 4 is yAngle
  glEnableVertexAttribArray(5);
  glVertexAttribDivisor(5, 14);
  glVertexAttribPointer(5,
                        1,
                        GL_FLOAT,
                        GL_FALSE,
                        sizeof(Cube),
                        (const void*)offsetof(Cube, yAngle));

  // Set up the IBO to index into the VBO
  glGenBuffers(1, &renderer->ibo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, renderer->ibo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               sizeof(cubeStripIndices),
               cubeStripIndices,
               GL_STATIC_DRAW);
}

void
teardownCubeRenderer(CubeRenderer* const renderer)
{
  glDeleteBuffers(1, &renderer->instanceVbo);
  glDeleteBuffers(1, &renderer->vbo);
  glDeleteVertexArrays(1, &renderer->vao);
  glDeleteBuffers(1, &renderer->ubo);
}

void
renderCube(const CubeRenderer* const renderer,
           const unsigned            numCubes,
           const Cube                cubes[],
           const uint16_t            viewWidth,
           const uint16_t            viewHeight,
           const bool                wireframe)
{
  struct {
    mat4 projection;
    int  wireframe;
    char pad[12]; // Pad to 16 bytes
  } ubo;

  const float aspect = (float)viewWidth / (float)viewHeight;

  perspective(ubo.projection, 1.8f, aspect, 1.0f, 100.0f);
  ubo.wireframe = wireframe;

  glViewport(0, 0, viewWidth, viewHeight);

  if (wireframe) {
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
    glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
  } else {
    glDisable(GL_BLEND);

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CW);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
  }

  glUseProgram(renderer->program);
  glBindVertexArray(renderer->vao);

  glBufferData(GL_UNIFORM_BUFFER, sizeof(ubo), &ubo, GL_STREAM_DRAW);

  glBufferSubData(
    GL_ARRAY_BUFFER, 0, (GLsizeiptr)(numCubes * sizeof(cubes[0])), cubes);

  glDrawElementsInstanced(
    GL_TRIANGLE_STRIP, 14, GL_UNSIGNED_INT, NULL, (GLsizei)numCubes);
}
