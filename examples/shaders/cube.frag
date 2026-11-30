// Copyright 2026 David Robillard <d@drobilla.net>
// SPDX-License-Identifier: ISC

precision mediump float;

const float thickness = 0.05;

INTER(location = 0) smooth in vec3 f_uv;
INTER(location = 1) NOPERSPECTIVE in vec4 f_color;
INTER(location = 2) flat in int f_wireframe;

layout(location = 0) out vec4 FragColor;

void
main()
{
  if (f_wireframe == 0) {
    FragColor = f_color;
  } else {
    vec3 d = vec3(1.0) - abs(f_uv);
    vec3 n = vec3(1.0) - smoothstep(vec3(0.0), vec3(thickness), d);

    FragColor = vec4(vec3(f_color), n.x * n.y + n.y * n.z + n.x * n.z);
  }
}
