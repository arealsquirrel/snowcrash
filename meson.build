
project(
  'snowcrash engine', 
  ['c', 'cpp'],
  default_options : ['c_std=c17', 'b_lundef=false', 'b_sanitize=address']
)

sc_project_includes = []
sc_project_deps = []
sc_project_links = []
sc_build_args = []

subdir('engine')
subdir('test')
subdir('sandbox')
