
cmocka = dependency('cmocka')

tests = ['test_allocator']

flags = []

if get_option('buildtype') == 'debug'
  flags = sc_debug_flags
endif

if get_option('buildtype') == 'release'
  flags = sc_release_flags
endif

foreach name : tests
  exe = executable('sc_tests',
    [name + '.c'],
    include_directories: sc_project_includes,
    dependencies: [cmocka] + sc_project_deps,
    c_args : flags,
    link_with: sc_project_links
)

  test(name, exe, suite: 'memory')
endforeach

bench_exe = executable(
  'my_benchmark',
  'benchmark_allocator.cpp',
  include_directories : sc_project_includes,
  dependencies : [dependency('benchmark'), dependency('benchmark_main')] + sc_project_deps,
  link_with: sc_project_links
)


