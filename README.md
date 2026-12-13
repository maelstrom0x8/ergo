# Ergo

Ergo is a Linux shell project exploring a POSIX-oriented command language and two
interfaces: a conventional terminal interface and a graphical terminal environment.

The repository is being reset from an early C prototype to a deliberately small C++20
foundation. The current executable is only a buildable entry point. No shell language,
process runtime, terminal emulator, or renderer has been implemented yet.

## Build

Requirements:

- Linux
- CMake 3.25 or newer
- A C++20 compiler (GCC or Clang)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/bin/ergo
```

Optional development checks:

```sh
cmake -S . -B build-asan \
  -DCMAKE_BUILD_TYPE=Debug \
  -DERGO_ENABLE_SANITIZERS=ON \
  -DERGO_WARNINGS_AS_ERRORS=ON
cmake --build build-asan
```

## Architecture

The intended subsystem boundaries and dependency rules are documented in
[docs/architecture.md](docs/architecture.md).

## Current status

This is an architectural bootstrap, not a usable shell. The initial commit intentionally
contains only `main()` as executable code. Subsystems will be introduced incrementally
behind tested contracts.
