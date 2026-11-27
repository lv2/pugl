# Copyright 2021-2026 David Robillard <d@drobilla.net>
# SPDX-License-Identifier: 0BSD OR ISC

data_dir = get_option('prefix') / get_option('datadir') / 'pugl-0'
example_defines = ['-DPUGL_DATA_DIR="@0@"'.format(data_dir)]
gl_include_directories = include_directories(['shaders'])
modern_gl_sources = files('cube_renderer.c', 'glad/glad.c', 'shader_utils.c')

stub_examples = ['pugl_print_events.c']

gl_examples = [
  'pugl_clipboard_demo.c',
  'pugl_embed_gl_demo.c',
  'pugl_shader_demo.c',
  'pugl_window_demo.c',
]

if platform != 'web'
  gl_examples += ['pugl_gl2_demo.c']
endif

cairo_examples = [
  'pugl_cairo_demo.c',
  'pugl_embed_cairo_demo.c',
  'pugl_management_demo.c',
]

vulkan_examples = ['pugl_vulkan_demo.c']

# Suppress some additional C warnings in examples
warning_level = get_option('warning_level')
example_c_args = []
if warning_level == 'everything'
  if cc.get_id() in ['clang', 'emscripten']
    example_c_args += [
      '-Wno-float-equal',
      '-Wno-nrvo',
      '-Wno-reserved-id-macro',
      '-Wno-reserved-identifier',
      '-Wno-switch-enum',
    ]

    if host_machine.system() == 'windows'
      example_c_args += [
        '-D_CRT_NONSTDC_NO_WARNINGS',
      ]
    endif
  elif cc.get_id() == 'gcc'
    example_c_args += [
      '-Wno-float-equal',
      '-Wno-strict-overflow',
      '-Wno-switch-enum',
    ]
  elif cc.get_id() == 'msvc'
    example_c_args += [
      '/wd4061',  # enumerator in switch is not explicitly handled
    ]
  endif

  example_c_args = cc.get_supported_arguments(example_c_args)
endif
example_c_args += c_suppressions

if (host_machine.system() == 'windows' and
    warning_level in ['everything', '3', '2'])
  if cc.get_id() == 'msvc'
    example_c_args += ['/D_CRT_SECURE_NO_WARNINGS']
  else
    example_c_args += ['-D_CRT_SECURE_NO_WARNINGS']
  endif
endif

subdir('shaders')

if host_machine.system() == 'darwin'
  # On Darwin, build examples as application bundles (required to work properly)

  if cairo_dep.found()
    subdir('pugl_cairo_demo.app')
    subdir('pugl_embed_cairo_demo.app')
    subdir('pugl_management_demo.app')
  endif

  if opengl_dep.found()
    subdir('pugl_clipboard_demo.app')
    subdir('pugl_embed_gl_demo.app')
    subdir('pugl_shader_demo.app')
    subdir('pugl_window_demo.app')
  endif

  if vulkan_dep.found()
    subdir('pugl_vulkan_demo.app')
  endif

else
  # On all other platforms, build examples as simple programs

  # Build stub examples
  foreach example : stub_examples
    source = [example]
    target = example.split('.')[0]
    dependencies = [pugl_dep, pugl_stub_dep, puglutil_dep]
    defines = []

    executable(
      target,
      source,
      c_args: example_defines + example_c_args + defines,
      dependencies: dependencies,
      implicit_include_directories: false,
      link_args: program_link_args,
      name_suffix: 'html'
    )
  endforeach

  # Build GL examples
  if opengl_dep.found()
    foreach example : gl_examples
      source = [example] + shader_headers
      target = example.split('.')[0]
      c_args = example_defines + example_c_args + opengl_args
      if cc.get_id() == 'gcc' and warning_level in ['everything', '3']
        c_args += ['-Wno-pedantic']
      endif

      dependencies = [dl_dep, m_dep, pugl_dep, pugl_gl_dep, puglutil_dep]

      if target != 'pugl_gl2_demo'
        source += modern_gl_sources
      endif

      if target == 'pugl_shader_demo'
        dependencies += [traje_dep]
        c_args += traje_args
      endif

      executable(
        target,
        source,
        c_args: c_args,
        dependencies: dependencies,
        include_directories: gl_include_directories,
        implicit_include_directories: false,
        link_args: program_link_args + opengl_link_args,
        name_suffix: 'html'
      )
    endforeach
  endif

  # Build Cairo examples
  if cairo_dep.found()
    foreach example : cairo_examples
      target = example.split('.')[0]
      executable(
        target,
        example,
        c_args: example_defines + example_c_args + traje_args,
        dependencies: [m_dep, pugl_dep, pugl_cairo_dep, puglutil_dep, traje_dep],
        implicit_include_directories: false,
        link_args: program_link_args,
        name_suffix: 'html'
      )
    endforeach
  endif

  # Build Vulkan examples
  if vulkan_dep.found()
    foreach example : vulkan_examples
      source = [example]
      target = example.split('.')[0]
      dependencies = [dl_dep, pugl_vulkan_dep, puglutil_dep]

      executable(
        target,
        source,
        c_args: example_defines + example_c_args,
        dependencies: dependencies,
        implicit_include_directories: false,
        link_args: program_link_args,
        name_suffix: 'html'
      )
    endforeach
  endif
endif
