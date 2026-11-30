// Copyright 2019-2020 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

#ifndef EXAMPLES_SHADER_UTILS_H
#define EXAMPLES_SHADER_UTILS_H

#include "shader_program.h"

#include "glad/glad.h"

#include <stdbool.h>

int
loadOpenGL(GLADloadproc getProcAddress,
           bool         es,
           int          majorVersion,
           int          minorVersion,
           const char** headerSource);

GLuint
compileShader(const char* header, const char* source, GLenum type);

void
deleteProgram(ShaderProgram program);

ShaderProgram
compileProgram(const char* headerSource,
               const char* vertexSource,
               const char* fragmentSource);

#endif // EXAMPLES_SHADER_UTILS_H
