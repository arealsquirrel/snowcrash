
project(
  'snowcrash engine', 
  ['c', 'cpp'],
  default_options : ['c_std=c17', 'b_lundef=false', 'b_sanitize=address']
)

add_project_arguments(get_option('extra_c_args'), language : 'c')
add_project_arguments(get_option('extra_cpp_args'), language : 'cpp')

sc_project_includes = include_directories(get_option('extra_include_dirs'))
sc_project_deps = []
sc_project_links = []
sc_build_args = []

subdir('engine')
subdir('test')
subdir('sandbox')
