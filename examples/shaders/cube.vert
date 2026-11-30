// Copyright 2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

precision mediump float;

UBO(binding = 0) uniform CubeBlock
{
  mat4 projection;
  int  wireframe;
}
ubo;

layout(location = 0) in vec3 v_pos;
layout(location = 1) in vec3 v_color;
layout(location = 2) in vec3 v_center;
layout(location = 3) in float v_size;
layout(location = 4) in float v_xAngle;
layout(location = 5) in float v_yAngle;

INTER(location = 0) smooth out vec3 f_uv;
INTER(location = 1) NOPERSPECTIVE out vec4 f_color;
INTER(location = 2) flat out int f_wireframe;

void
main()
{
  float sinX = sin(v_xAngle);
  float cosX = cos(v_xAngle);
  float sinY = sin(v_yAngle);
  float cosY = cos(v_yAngle);

  // clang-format off
  mat4 m = mat4(v_size,       0.0,          0.0,          0.0,
                0.0,          v_size,       0.0,          0.0,
                0.0,          0.0,          v_size,       0.0,
                -v_center[0], -v_center[1], -v_center[2], 1.0);

  mat4 xr = mat4(1.0, 0.0,  0.0,   0.0,
                 0.0, cosX, -sinX, 0.0,
                 0.0, sinX, cosX,  0.0,
                 0.0, 0.0,  0.0,   1.0);

  mat4 yr = mat4(cosY,  0.0, sinY,  0.0,
                 0.0,   1.0, 0.0,   0.0,
                 -sinY, 0.0, cosY,  0.0,
                 0.0,   0.0, 0.0,   1.0);
  // clang-format on

  mat4 MVP = ubo.projection * m * xr * yr;

  f_uv        = v_pos;
  f_color     = vec4(v_color, 1.0);
  f_wireframe = ubo.wireframe;
  gl_Position = MVP * vec4(v_pos, 1.0);
}
