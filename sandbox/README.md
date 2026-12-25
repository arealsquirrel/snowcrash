# Snowcrash application sandbox

Use this directory for small applications that exercise the Snowcrash engine
without mixing application code into the engine's unit tests. The sandbox
executable is built as part of the repository's Meson project and links
directly to the in-tree core library.

Configure a debug or release build from the repository root:

```sh
meson setup build --buildtype=debug
# Or: meson setup build --buildtype=release
```

For an existing build directory, change its build type with
`meson configure build --buildtype=release`. Meson build types control the
optimization and debug-symbol settings for all targets.

Pass extra C/C++ compiler flags and project-wide include directories as
comma-separated Meson arrays when configuring:

```sh
meson setup build --buildtype=debug \
  -Dextra_c_args=-Wall,-Wextra \
  -Dextra_cpp_args=-Wall,-Wextra \
  -Dextra_include_dirs=/path/to/headers
```

Use `meson configure build` to inspect or change these options later. Build and
run the sandbox from the repository root:

```sh
meson compile -C build snowcrash_sandbox
./build/sandbox/snowcrash_sandbox
```

Add application code under `src/` and update `meson.build` as needed. Include
engine headers through their public path, for example
`#include <snowcrash/core.h>`. The initial app calls `scInit()` as a minimal
engine-link smoke test; replace or extend it as the engine API grows.
