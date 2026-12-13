# Ergo

Ergo is a Linux shell project targeting POSIX.1-2024 shell semantics, with a conventional terminal interface and a graphical terminal environment.

The repository is being reset from an early C prototype to a C++20 foundation. The current executable contains only `main()`. The parser, evaluator, process/job handling, interactive reader, terminal emulator and graphical interface have not been implemented.

## Default build

Requirements:

- Linux
- CMake 3.25 or newer
- A C++20 compiler (GCC or Clang)
- A C compiler for optional third-party GUI dependencies

The default build does not fetch third-party libraries:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/bin/ergo
```

## Optional dependencies

The graphical dependency set uses SDL3, Vulkan, Vulkan Memory Allocator, FreeType and HarfBuzz:

```sh
cmake -S . -B build-gui \
  -DCMAKE_BUILD_TYPE=Debug \
  -DERGO_ENABLE_GUI_DEPS=ON
cmake --build build-gui
```

Vulkan development headers and the loader must be installed on the host and discoverable by CMake. The Vulkan driver itself remains a system dependency.

GoogleTest and Google Benchmark are opt-in:

```sh
cmake -S . -B build-test -DERGO_BUILD_TESTS=ON
cmake -S . -B build-bench -DERGO_BUILD_BENCHMARKS=ON
```

These switches currently configure dependency targets. Test, benchmark and GUI application targets will be added with their source code.

## Development checks

```sh
cmake -S . -B build-asan \
  -DCMAKE_BUILD_TYPE=Debug \
  -DERGO_ENABLE_SANITIZERS=ON \
  -DERGO_WARNINGS_AS_ERRORS=ON
cmake --build build-asan
```

## Architecture

See [docs/architecture.md](docs/architecture.md) for the source vocabulary, subsystem ownership, execution flow, dependency choices and verification strategy.

## Current status

This is an architectural bootstrap, not a usable shell. The only executable source is `src/main.cpp`, containing `main()`. Subsystems will be added incrementally behind tested contracts.
