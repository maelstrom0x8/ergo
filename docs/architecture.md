# Ergo architecture

## 1. Scope

Ergo is a Linux shell with two ways to interact with the same shell:

- The conventional interface reads and writes through the user's controlling terminal.
- The graphical interface provides a windowed workspace and terminal views.

Both interfaces use the same parser, shell state, evaluator, builtins and process execution code. The graphical interface is not a second shell implementation.

The language target is POSIX.1-2024 shell semantics. External utilities remain external processes; Ergo is not intended to reimplement the POSIX utility suite. Bash and Zsh extensions are excluded unless deliberately added and documented.

The initial implementation is an interpreter. C++20 is the language baseline.

## 2. Names follow the shell's actual concepts

The source tree uses terms already established in shell implementations and operating-system interfaces. It does not introduce generic containers such as `frontend`, `platform`, `session` or `renderer` when a more precise name exists.

| Name | Responsibility |
|---|---|
| `ast` | Shell syntax tree node types and source locations. |
| `parse` | Token recognition, grammar and syntax diagnostics. |
| `expand` | Parameter, command, arithmetic, field-splitting and pathname expansion. |
| `eval` | Shell control flow and evaluation of syntax trees. |
| `env` | Variables, exported attributes, functions, positional parameters, options, traps and shell environment state. |
| `builtins` | Special and regular built-in commands. |
| `exec` | Command lookup, redirections, pipelines and execution setup. |
| `proc` | Child processes, process groups, job control, wait status and reaping. |
| `complete` | Command, option, variable and pathname completion. |
| `history` | Interactive command history and persistence. |
| `input` | Key and input-event decoding. |
| `reader` | Interactive command-line editing, prompts and input modes. |
| `screen` | Updating the command editor display in a conventional terminal. |
| `tty` | Controlling-terminal operations, termios, terminal size and PTY creation. |
| `terminal` | Terminal-emulator state for programs running inside a graphical terminal view. |
| `gui` | Window, workspace, panes and graphical interaction. |
| `gpu` | Graphics resource management and drawing. `gpu/vulkan` contains the Vulkan implementation. |

These names identify code ownership. They do not require one library or CMake target per directory.

## 3. Source organisation

The intended layout is:

```text
ergo/
├── CMakeLists.txt
├── cmake/                 # CMake helpers when they are needed
├── docs/
├── examples/
├── src/
│   ├── main.cpp           # composition root and process entry point
│   ├── ast/
│   ├── parse/
│   ├── expand/
│   ├── eval/
│   ├── env/
│   ├── builtins/
│   ├── exec/
│   ├── proc/
│   ├── complete/
│   ├── history/
│   ├── input/
│   ├── reader/
│   ├── screen/
│   ├── tty/
│   ├── terminal/
│   ├── gui/
│   └── gpu/
│       └── vulkan/
├── test/
│   ├── parse/
│   ├── expand/
│   ├── builtins/
│   ├── exec/
│   ├── proc/
│   ├── terminal/
│   ├── integration/
│   └── posix/
└── benchmark/
```

Directories are created when code is added, not as empty placeholders. There is no public `include/` tree because Ergo is currently an executable, not a library with a supported external API.

The first build remains one executable. Source directories are not automatically turned into separate libraries. A CMake target boundary is introduced when it gives a useful compile boundary, independent test seam, reusable component or ownership boundary.

## 4. Shell execution

The shell path is deliberately conventional:

1. `reader` obtains a complete command input line. Script and command-string input can bypass the interactive reader.
2. `parse` recognises shell tokens and builds an `ast`. Quoting and source positions must survive parsing.
3. `eval` interprets the syntax tree. It asks `expand` to perform expansions in the correct syntactic context.
4. `eval` dispatches builtins from `builtins` or requests external command execution from `exec`.
5. `exec` prepares redirections, pipelines and command search. `proc` creates and tracks child processes and shell jobs.
6. `env` holds the state that must persist between commands. Special builtins execute in the current shell environment when POSIX requires it.

Expansion produces data, not new shell grammar. Text produced by parameter expansion is not reparsed as syntax unless a specific shell construct requires that behaviour.

Pipeline construction and process launch are distinct. `exec` owns the execution plan; `proc` owns child lifecycle, process groups, job state and collection of exit or signal status.

## 5. Terminal and graphical code

The two terminal concepts are separate:

- `tty` manages the shell's relationship with the controlling terminal: foreground process groups, terminal modes, terminal size and PTYs.
- `terminal` implements the terminal protocol and screen state needed to display interactive child programs in a graphical terminal view.

The conventional interface uses `input`, `reader`, `screen` and `tty`. It relies on the host terminal to interpret the output of external programs.

The graphical interface uses `gui` for windows and workspace interaction. Its terminal views consume `terminal` state and are drawn by `gpu`. The shell's environment and execution semantics remain outside the GUI.

Linux system calls live with the code that owns the operation. Process and job-control calls belong with `proc`; terminal and PTY calls belong with `tty`. Linux is the only supported platform, so a generic operating-system abstraction layer is not justified. Shared low-level code can be extracted later if more than one subsystem genuinely needs it.

## 6. Ownership and execution model

- The shell environment has one logical owner while a command is evaluated.
- AST and source buffers remain alive through evaluation and diagnostics that refer to them.
- Expansion scratch data is scoped to an evaluation.
- File descriptors have one owning RAII wrapper. Borrowing, duplication and transfer are explicit.
- A process record remains alive until its status is collected and all observers release it.
- PTY buffers are bounded. Backpressure or an explicit spill policy is required.
- GPU resources are owned by `gpu` and are not exposed as shell-state objects.

The initial implementation is synchronous at the language level. Process I/O and child-state collection can use an event loop. A separate render thread is allowed when the GUI is implemented. No general thread pool, shared mutable shell state or speculative allocator framework is required at bootstrap.

## 7. Failure boundaries

- Syntax and expansion errors are shell evaluation results, not process crashes.
- A failed launch must close descriptors already allocated and reap any children already started.
- Pipeline setup must not leave half-registered jobs or leaked pipe ends.
- Child exit, signal termination, and stop/continue transitions remain distinguishable.
- Terminal-mode changes must be restored when foreground execution ends or the shell exits.
- A GUI or Vulkan failure must not invalidate shell state or prevent the conventional interface from running.
- System-call failures retain their originating error for diagnostics.

## 8. Dependencies and CMake

CMake follows the useful part of Ashura's approach: dependencies are declared centrally, revisions are pinned, and optional subsystems have explicit build switches. The default bootstrap build remains small and does not download graphics or test libraries.

| Dependency | Use | Acquisition |
|---|---|---|
| SDL3 3.4.22 | Window creation, input and Vulkan surface integration. | CMake FetchContent, pinned commit. |
| Vulkan | Vulkan headers and loader matching the host driver stack. | System Vulkan development package, discovered with `find_package(Vulkan)`. |
| Vulkan Memory Allocator 3.5.0 | Vulkan allocation management. | CMake FetchContent, pinned commit. |
| FreeType 2.14.1 | Font loading and glyph rasterisation. | CMake FetchContent, pinned commit. |
| HarfBuzz 15.2.0 | Unicode text shaping. | CMake FetchContent, pinned commit. |
| GoogleTest 1.18.0 | Unit and integration tests. | CMake FetchContent, pinned commit. |
| Google Benchmark 1.10.0 | Microbenchmarks and performance regression workloads. | CMake FetchContent, pinned commit. |
| Threads | Native threading support. | CMake `find_package(Threads)`. |

The FetchContent revisions are immutable commit IDs; the corresponding upstream release tags are recorded in `CMakeLists.txt`. Vulkan is intentionally supplied by the host system rather than vendored: the loader and installed driver stack must agree.

Build switches:

- `ERGO_ENABLE_GUI_DEPS=ON` configures the SDL3/Vulkan/font dependency targets.
- `ERGO_BUILD_TESTS=ON` fetches GoogleTest and enables CTest.
- `ERGO_BUILD_BENCHMARKS=ON` fetches Google Benchmark.

Those switches prepare dependency targets. The GUI, test and benchmark source targets will be added when their source code exists. They are not represented by empty targets or placeholder classes.

HarfBuzz's upstream CMake build is community-maintained rather than its primary Meson build. This is a known integration risk to verify in the GUI dependency build before relying on it.

No shell parser, AST, evaluator or expansion library is used: those components implement Ergo's chosen POSIX shell semantics. A terminal-emulation dependency will be selected only after the required terminal protocol coverage and licensing/build constraints are evaluated.

## 9. Tests and performance

Tests follow the subsystem names and verify observable shell behaviour:

- Parser tests cover token recognition, grammar, quoting and source diagnostics.
- Expansion tests cover context-sensitive expansion and field generation.
- Builtin tests distinguish special from regular builtins and verify state changes.
- Execution tests cover command search, redirections and pipelines.
- Process tests cover process groups, job control, signals, status and child cleanup.
- Terminal tests cover control sequences, screen state, input modes and resize.
- POSIX tests are organised by the relevant shell-language requirements.
- Integration tests compare stdout, stderr, status, environment, working directory and filesystem effects.

Differential tests may use `dash` and other shells as comparison points. POSIX.1-2024 remains normative where implementations disagree or where the standard allows variation.

Benchmarks are separate from correctness tests. Measure startup, tokenisation/parsing, expansion, builtin dispatch, process launch, pipeline throughput, memory use, descriptor stability and GUI input-to-display latency. Every result records the machine, compiler, build type and workload.

## 10. Reference projects

- [RapidJSON](https://github.com/Tencent/rapidjson): separate public headers, private implementation, tests, examples and documentation. Ergo does not copy its header-only distribution model.
- [DuckDB](https://github.com/duckdb/duckdb): subsystem-oriented source organisation, domain-oriented tests and separate benchmarks. Ergo borrows the explicit source/test/benchmark separation without copying DuckDB's scale or extension system.
- [Ashura](https://github.com/lamarrr/ashura): explicit graphics and GPU boundaries, central dependency declarations, pinned revisions and feature switches. Ergo uses the dependency-management pattern but keeps its default build much smaller.
- [fish](https://github.com/fish-shell/fish-shell): concrete shell vocabulary such as `ast`, `builtins`, `env`, `exec`, `expand`, `proc`, `reader`, `screen` and `terminal`. Fish's language semantics are not Ergo's POSIX target.

The goal is not to imitate any one repository. It is to use names and boundaries that correspond to code people will actually find in Ergo.
