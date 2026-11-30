# Copyright 2021-2026 David Robillard <d@drobilla.net>
# SPDX-License-Identifier: 0BSD OR ISC

executable(
  'pugl_shader_demo',
  ['../../pugl_shader_demo.c'] + modern_gl_sources + shader_headers,
  c_args: example_defines + example_c_args + opengl_args,
  dependencies: [pugl_dep, pugl_gl_dep, dl_dep, puglutil_dep, traje_dep],
  implicit_include_directories: false,
  include_directories: gl_include_directories,
)
