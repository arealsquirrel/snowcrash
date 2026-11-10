
cmocka_dep = dependency('cmocka', fallback : ['cmocka', 'cmocka_dep'])

test_exe = executable(
    'testing', 
    'test_main.c', 
    include_directories : project_includes,
    dependencies : [cmocka_dep] + project_deps,
    link_with: project_links
)

test('test', test_exe)
