
project(
  'snowcrash engine', 
  ['c', 'cpp'],
  default_options : ['c_std=c17', 'warning_level=3', 'buildtype=debugoptimized']
)

sc_project_includes = []
sc_project_includes = []
sc_project_deps = []
sc_project_links = []
sc_build_args = []

sc_debug_flags = ['-Wall' , '-Og', '-Wpedantic', '-DDEBUG', '-Wextra', '-DSC_BUILD_TYPE_DEBUG']
sc_release_flags = ['-O3', '-DSC_BUILD_TYPE_RELEASE']

subdir('engine')

subdir('test')

subdir('sandbox')

  subdir('docs')