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

The editor window needs [SDL3](https://github.com/libsdl-org/SDL) and Dear ImGui (docking branch). It is off by default.

1. Fetch Dear ImGui: `git submodule update --init ThirdParty/ImGui`
2. Install SDL3 from your system or a prebuilt package (for example `brew install sdl3`, `vcpkg install sdl3`, or the conda-forge `sdl3` package). A local copy with `include/` and `lib/` may be placed in `ThirdParty/SDL3/`.
3. Build and run:

```bash
cmake -S . -B build -DQuoinBuildInterface=ON
cmake --build build
./build/Sandbox/Sandbox --Editor path/to/folder-or-file
```

The window holds a title bar, toolbar, activity bar, status bar and dockable panels: project files or search, the editor, outline, properties, terminal, build output and problems. Drag a panel's tab to move it. Every launch starts from the default layout; View > Reset Layout restores it.

Build runs CMake on the imported folder, into `build/<profile>`. Run sends a command you enter to the terminal. The terminal and Build need Linux or macOS. Debugging, extensions, Git operations and accounts are not implemented.

| Keys | Action |
|---|---|
| Ctrl+N, Ctrl+O, Ctrl+Shift+O | New file, open file, import folder |
| Ctrl+S, Ctrl+Shift+S, Ctrl+W | Save, save as, close file |
| Ctrl+Z, Ctrl+Y | Undo, redo |
| Ctrl+X, Ctrl+C, Ctrl+V | Cut, copy, paste |
| Ctrl+F, Ctrl+G, Ctrl+Space | Find and replace, go to line, complete word |
| Ctrl+B, F5 | Build, run |

Settings `Editor.TabSize`, `Editor.InsertSpaces`, `Editor.ShowLineNumbers` and `Editor.FontPath` are read from the application's configuration store. Changes made in the Settings panel last until Quoin closes.
