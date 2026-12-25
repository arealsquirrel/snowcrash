# Snowcrash application sandbox

Use this directory for small applications that exercise the Snowcrash engine
without mixing application code into the engine's unit tests. The sandbox
executable is built as part of the repository's Meson project and links
directly to the in-tree core library.

Build and run it from the repository root:

```sh
meson compile -C build snowcrash_sandbox
./build/sandbox/snowcrash_sandbox
```

Add application code under `src/` and update `meson.build` as needed. Include
engine headers through their public path, for example
`#include <snowcrash/core.h>`. The initial app calls `scInit()` as a minimal
engine-link smoke test; replace or extend it as the engine API grows.
