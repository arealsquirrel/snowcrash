
cmocka = dependency('cmocka')

tests = ['test_allocator']

foreach name : tests
  exe = executable('sc_tests',
    [name + '.c'],
    include_directories: sc_project_includes,
    c_args : ['-O0', '-g', '-fno-omit-frame-pointer'],
    dependencies: [cmocka] + sc_project_deps,
    link_with: sc_project_links
)

  test(name, exe, suite: 'memory')
endforeach

bench_exe = executable(
  'my_benchmark',
  'benchmark_allocator.cpp',
  include_directories : sc_project_includes,
  cpp_args : ['-O3', '-march=native', '-DNDEBUG'],
  dependencies : [dependency('benchmark'), dependency('benchmark_main')] + sc_project_deps,
  link_with: sc_project_links
)


