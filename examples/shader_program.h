// Copyright 2019-2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

#ifndef EXAMPLES_SHADER_PROGRAM_H
#define EXAMPLES_SHADER_PROGRAM_H

#include "glad/glad.h"

typedef struct {
  GLuint vertexShader;
  GLuint fragmentShader;
  GLuint program;
} ShaderProgram;

#endif // EXAMPLES_SHADER_PROGRAM_H
