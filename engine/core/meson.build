
# Define where your header files are located
core_include = include_directories('include')

core_srcs = ['src/core.c', 'src/instance.c']

# Build the library
core_library = library('sccore', 
  core_srcs,
  include_directories : core_include,
  install : true # Installs to system directories on 'meson install'
)

project_links += core_library
project_includes += core_include
