# Quoin
A lightweight, C++-first IDE engineered for performance, precision, and extensibility.

## Building

Requires CMake 3.21 or newer and a C++20 compiler.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build -C Debug --output-on-failure
```

Add `-DQuoinWarningsAsErrors=ON` to the first command to fail the build on warnings.

## Editor

The editor window needs [SDL3](https://github.com/libsdl-org/SDL) and Dear ImGui. It is off by default.

1. Fetch Dear ImGui: `git submodule update --init ThirdParty/ImGui`
2. Install SDL3 from your system or a prebuilt package (for example `brew install sdl3`, `vcpkg install sdl3`, or the conda-forge `sdl3` package). A local copy with `include/` and `lib/` may be placed in `ThirdParty/SDL3/`.
3. Build and run:

```bash
cmake -S . -B build -DQuoinBuildInterface=ON
cmake --build build
./build/Sandbox/Sandbox --Editor path/to/File.cpp
```

| Keys | Action |
|---|---|
| Ctrl+N, Ctrl+O | New, open |
| Ctrl+S, Ctrl+Shift+S | Save, save as |
| Ctrl+Z, Ctrl+Y | Undo, redo |
| Ctrl+X, Ctrl+C, Ctrl+V | Cut, copy, paste |
| Ctrl+F, Ctrl+G | Find and replace, go to line |

Settings `Editor.TabSize`, `Editor.InsertSpaces`, `Editor.ShowLineNumbers` and `Editor.FontPath` are read from the application's configuration store.
