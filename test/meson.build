
cmocka_dep = dependency('cmocka', fallback : ['cmocka', 'cmocka_dep'])

test_exe = executable(
    'testing', 
    ['test_main.c', 'test_allocator.c'], 
    include_directories : project_includes,
    dependencies : [cmocka_dep] + project_deps,
    link_with: project_links
)

bench_exe = executable(
  'my_benchmark',
  'benchmark_allocator.cpp',
  include_directories : project_includes,
  cpp_args : ['-O3', '-march=native', '-DNDEBUG'],
  dependencies : [dependency('benchmark'), dependency('benchmark_main')] + project_deps,
  link_with: project_links
)


test('test', test_exe)
