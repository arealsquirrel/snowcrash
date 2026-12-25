
# Define where your header files are located
core_include = include_directories('include')

core_srcs = ['src/core.c', 'src/instance.c', 'src/slab_allocator.c']

flags = []

if get_option('buildtype') == 'debug'
  flags = sc_debug_flags
endif

if get_option('buildtype') == 'release'
  flags = sc_release_flags
endif

# Build the library
core_library = library('sccore', 
  core_srcs,
  include_directories : core_include,
  c_args : flags,
  install : true
)

sc_project_links += core_library
sc_project_includes += core_include
