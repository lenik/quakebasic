project('quakebasic', 'c',
  version : '1.0.0',
  meson_version : '>=1.1.0',
  default_options : [
    'warning_level=3',
    'c_std=c99',
    'buildtype=debugoptimized'
  ]
)

# Add include directory
inc_dir = include_directories('include')

# Additional compiler flags (warning_level=3 already includes -Wall and -Wextra)
# add_project_arguments('-Wall', '-Wextra', language : 'c')

# Source files organized by component
hal_sources = files(
  'src/hal/hal.c',
  'src/hal/console_ansi.c',
  'src/hal/graphics_simple.c'
)

parser_sources = files(
  'src/parser/lexer.c',
  'src/parser/ast.c',
  'src/parser/parser.c'
)

interpreter_sources = files(
  'src/interpreter/interpreter.c'
)

compiler_sources = files(
  'src/compiler/compiler.c'
)

ahtui_sources = files(
  'src/ahtui/ahtui.c',
  'src/ahtui/ahcon.c'
)

ide_sources = files(
  'src/ide.c'
)

utils_sources = files(
  'src/utils.c'
)

main_sources = files(
  'src/main.c'
)

# Create static libraries for each component
hal_lib = static_library('hal',
  hal_sources,
  include_directories : inc_dir
)

parser_lib = static_library('parser',
  parser_sources,
  include_directories : inc_dir
)

interpreter_lib = static_library('interpreter',
  interpreter_sources,
  include_directories : inc_dir
)

compiler_lib = static_library('compiler',
  compiler_sources,
  include_directories : inc_dir
)

ahtui_lib = static_library('ahtui',
  ahtui_sources,
  include_directories : inc_dir
)

ide_lib = static_library('ide',
  ide_sources,
  include_directories : inc_dir
)

utils_lib = static_library('utils',
  utils_sources,
  include_directories : inc_dir
)

# Main executable
quakebasic_exe = executable('quakebasic',
  main_sources,
  include_directories : inc_dir,
  link_with : [
    hal_lib,
    parser_lib,
    interpreter_lib,
    compiler_lib,
    ahtui_lib,
    ide_lib,
    utils_lib
  ],
  install : true
)

# Test executables
if get_option('enable_tests')
  # Comprehensive compiler tests
  test_all_compiler_sources = files(
    'tests/compiler/test_all_compiler.c',
    'tests/compiler/core/test_init.c',
    'tests/compiler/core/test_code_buffer.c',
    'tests/compiler/core/test_compilation.c',
    'tests/compiler/core/test_host_detection.c',
    'tests/compiler/core/test_core.c',
    'tests/compiler/x86/test_real_mode.c',
    'tests/compiler/x86/test_protected_mode.c',
    'tests/compiler/x86/test_long_mode.c',
    'tests/compiler/x86/test_x86.c',
    'tests/compiler/arm/test_arm32.c',
    'tests/compiler/arm/test_arm_thumb.c',
    'tests/compiler/arm/test_arm64.c',
    'tests/compiler/arm/test_arm.c',
    'tests/compiler/riscv/test_riscv32.c',
    'tests/compiler/riscv/test_riscv64.c',
    'tests/compiler/riscv/test_riscv.c'
  )

  test_all_compiler_exe = executable('test_all_compiler',
    test_all_compiler_sources,
    include_directories : inc_dir,
    link_with : [
      hal_lib,
      parser_lib,
      interpreter_lib,
      compiler_lib,
      utils_lib
    ]
  )

  # Legacy compiler test
  test_compiler_exe = executable('test_compiler',
    'tests/compiler/test_compiler.c',
    include_directories : inc_dir,
    link_with : [
      hal_lib,
      parser_lib,
      interpreter_lib,
      compiler_lib,
      utils_lib
    ]
  )

  # Parser test
  test_parser_exe = executable('test_parser',
    'tests/parser/test_parser.c',
    include_directories : inc_dir,
    link_with : [
      hal_lib,
      parser_lib,
      utils_lib
    ]
  )

  # Lexer test
  test_lexer_exe = executable('test_lexer',
    'tests/lexer/test_lexer.c',
    include_directories : inc_dir,
    link_with : [
      parser_lib,
      utils_lib
    ]
  )

  # Register tests
  test('compiler_comprehensive', test_all_compiler_exe)
  test('compiler_legacy', test_compiler_exe)
  test('parser', test_parser_exe)
  test('lexer', test_lexer_exe)

  # Basic QuakeBasic test using test_runner.sh
  test_runner = find_program('test_runner.sh', required : false)
  if test_runner.found()
    test('basic_quakebasic', test_runner,
      args : ['examples/test_basic.bas', '10'],
      depends : quakebasic_exe,
      workdir : meson.current_source_dir()
    )
  endif
endif

# Custom targets for convenience
run_target('debug',
  command : ['meson', 'configure', '-Dbuildtype=debug']
)

run_target('release',
  command : ['meson', 'configure', '-Dbuildtype=release']
)

# Summary
summary({
  'prefix': get_option('prefix'),
  'bindir': get_option('bindir'),
  'buildtype': get_option('buildtype'),
  'tests': get_option('enable_tests'),
}, section: 'Configuration')
