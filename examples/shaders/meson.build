# Copyright 2021-2026 David Robillard <d@drobilla.net>
# SPDX-License-Identifier: 0BSD OR ISC

file2c = find_program('../../scripts/file2c.py')

shader_names = [
  ['header_300_es', 'glsl'],
  ['header_330', 'glsl'],
  ['header_420', 'glsl'],
  ['rect', 'frag'],
  ['rect', 'vert'],
  ['cube', 'frag'],
  ['cube', 'vert'],
]

shader_headers = []
foreach entry : shader_names
  name = entry[0]
  ext = entry[1]
  symbol = 'shaders_' + name + '_' + ext
  header_name = symbol + '.h'

  shader_headers += [
    custom_target(
      header_name,
      build_by_default: true,
      command: [file2c, '-n', symbol, '-o', '@OUTPUT0@', '@INPUT@'],
      input: files(name + '.' + ext),
      output: header_name,
    ),
  ]
endforeach
