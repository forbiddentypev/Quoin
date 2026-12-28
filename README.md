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
