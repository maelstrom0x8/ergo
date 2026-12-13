# Ergo architecture

## 1. Product constraints

- Linux is the only supported operating system.
- Ergo has two frontends: a conventional terminal frontend and a graphical frontend.
- The shell language targets POSIX.1-2024 semantics as a major compatibility objective.
- The initial language implementation is an interpreter.
- The graphical frontend is intended to use Vulkan.
- The terminal and graphical frontends must share one language runtime and one execution model.

The POSIX target applies to shell-language semantics. It does not imply that Ergo reimplements
the POSIX utility suite. External utilities remain external programs.

Bash and Zsh extensions are outside the baseline unless explicitly adopted and documented.
Linux-specific behaviour must be identified as an extension rather than silently changing
the POSIX baseline.

## 2. Architectural rules

1. **Language semantics are independent of presentation.** Parsing and evaluation cannot
   depend on whether input came from a terminal or a graphical window.
2. **The evaluator does not own operating-system process primitives.** It requests work
   through the execution interface.
3. **The renderer does not own shell state.** It consumes session events and presentation
   data; it never interprets shell syntax or launches commands.
4. **The execution runtime is frontend-independent.** It supports interactive sessions,
   scripts, command strings and headless tests.
5. **Linux-specific operations stay behind platform interfaces.** Process creation,
   descriptors, signals, PTYs and event notification are not scattered through the language
   implementation.
6. **Ownership is explicit.** C++ resources use RAII; file descriptors are move-only owned
   resources unless explicitly borrowed or duplicated.
7. **Correctness precedes optimization.** Arenas, caches, pools and concurrency are introduced
   only with defined lifetimes and measurements.
8. **No dependency is added merely for a future subsystem.** Vulkan, windowing, font, shaping
   and test dependencies are introduced when the corresponding subsystem is implemented.

## 3. Intended dependency direction

```text
Terminal frontend ─┐
                   ├──> Session / interaction API
Graphical frontend ┘              |
                                  v
                         Shell language runtime
                         lexer -> parser -> AST
                                  |
                         expansion / evaluator
                                  |
                                  v
                           Execution API
                                  |
                         Process and job runtime
                                  |
                                  v
                           Linux platform layer

Graphical frontend -> terminal emulator / PTY -> Linux platform layer
Graphical frontend -> Vulkan renderer
Terminal frontend  -> terminal I/O backend
Headless frontend  -> test and script harness
```

The diagram describes dependency direction, not mandatory process or thread boundaries.
The first implementation should be a modular executable. Separate libraries or processes
are justified only when an actual interface or deployment requirement needs them.

## 4. Planned subsystem responsibilities

### Application

Composition root. Parses process-level options, selects the frontend, constructs dependencies
and controls shutdown. It should contain no shell-language semantics.

### Session

Owns one shell session's persistent state and coordinates input, evaluation, jobs, history
and notifications. A session is the isolation boundary for variables, functions, options,
working directory and job records.

### Language

- **Lexer:** recognises shell tokens and operators while preserving quoting information.
- **Parser:** builds syntax trees and reports source locations. It does not expand variables
  or execute commands.
- **AST:** represents grammatical constructs rather than flattened argument strings.
- **Expansion:** implements context-sensitive POSIX expansion and quote handling.
- **Evaluator:** interprets AST nodes and manages shell control flow.
- **State:** owns variables, functions, positional parameters, options and traps.

Expansion must preserve the distinction between syntax and data. Expanded text is not reparsed
as shell syntax unless a language construct explicitly requires evaluation.

### Execution

Owns command resolution, builtin dispatch, execution plans, redirections, pipelines, process
groups, jobs, exit statuses and child lifecycle. Builtins that affect the current shell state
must execute in the correct shell environment.

### Linux platform

Contains narrow wrappers for process creation, waiting, signals, file descriptors, filesystem
operations, PTYs, terminal control and event notification. Platform wrappers report system
errors without deciding shell-language policy.

### Terminal

Owns terminal protocol state, PTY integration and terminal-emulator behaviour. The graphical
frontend must support terminal applications that expect cursor addressing, control sequences,
alternate screens, input modes and resize notifications.

### Frontends

- **Terminal frontend:** conventional terminal input and output.
- **Graphical frontend:** window, input, workspace and graphical terminal presentation.
- **Headless frontend:** non-interactive execution and deterministic tests.

Frontends translate user interaction into session requests and render session events. They do
not duplicate evaluator or process-manager logic.

### Renderer

The graphical renderer owns Vulkan objects, GPU resources, frame scheduling and presentation.
CPU-side terminal and session state remains authoritative. Renderer failure must not corrupt
shell state or make non-graphical execution unavailable.

## 5. Ownership and lifetime rules

- Input storage lives through parsing.
- An AST lives through evaluation and any diagnostics that reference its source.
- Expansion scratch storage is scoped to the evaluation that creates it.
- Session state outlives individual commands.
- Process specifications live until launch setup has consumed or copied their data.
- Every owned file descriptor has one owner and closes exactly once.
- A process/job record remains valid until child state has been collected and observers release it.
- Vulkan resources are owned only by the renderer and are retired after GPU use completes.

Use value types and unique ownership by default. Shared ownership requires a documented reason.
Borrowed references must not outlive their owner. Avoid global mutable state.

## 6. Concurrency model

The shell session has one logical owner for mutable shell state. Process I/O and terminal events
are delivered through an event loop. The graphical renderer may run on its own thread and owns
its Vulkan state.

Cross-thread communication uses typed messages. The session state is not directly mutated by
the renderer or I/O thread. Output buffering is bounded and applies backpressure or a defined
spill policy; it must not grow without limit.

Do not create a general thread pool by default. Add workers only for measured CPU-bound work
that can be isolated from shell-state mutation.

## 7. Failure boundaries

- Syntax and expansion failures are language results, not application crashes.
- A failed command launch rolls back descriptors and partial job state.
- A failed pipeline launch terminates/reaps already-started children according to the execution
  policy and closes all resources.
- Child exit, signal termination and stop/continue events are distinct process outcomes.
- Renderer or Vulkan initialization failure must leave terminal/headless execution available.
- PTY failure is scoped to the affected terminal session where possible.
- System-call failures preserve the originating errno for diagnostics.
- Internal invariant violations are surfaced explicitly; release code must not rely on assertions
  to validate user input or system-call results.

## 8. Planned repository organisation

Directories are added when they contain real code or documentation. Empty placeholder trees
are not maintained.

```text
src/
  app/
  session/
  language/
    lexer/
    parser/
    ast/
    expansion/
    evaluator/
    state/
  execution/
    builtins/
    commands/
    pipelines/
    redirections/
    jobs/
  platform/
    linux/
  terminal/
  frontend/
    terminal/
    graphical/
    headless/
  renderer/
    vulkan/

tests/
  unit/
  conformance/
  integration/
  pty/
  terminal/
  renderer/
  fuzz/

benchmarks/
docs/
```

This is a responsibility map, not a mandate to create a library for every directory. Keep the
initial build graph simple. Split targets when compile boundaries, ownership or test isolation
benefit from it.

## 9. Build and dependency policy

- C++20 is the initial language baseline.
- CMake target properties and target-scoped compile options are preferred over global flags.
- The core executable must build without Vulkan, windowing, font or terminal-emulator
  dependencies.
- Optional subsystems are controlled by explicit CMake options.
- Third-party dependencies are pinned and documented when introduced.
- Dependency acquisition must not occur implicitly in the default core build.
- Compiler warnings are enabled for project code; warnings-as-errors is an opt-in CI/developer
  setting until supported toolchains are fixed and tested.

## 10. Testing and performance policy

Each subsystem receives tests at its public contract. Language tests are organised by POSIX
language feature. Execution tests cover process lifecycle, environment, redirection, pipelines
and job control. PTY and renderer tests remain separate from language conformance tests.

Differential tests may compare Ergo with reference shells, but the POSIX specification is
normative where implementations differ or where POSIX permits implementation variation.

Benchmarks are separate from correctness tests. Track startup, parse/evaluation overhead,
builtin dispatch, process launch, pipeline throughput, memory, descriptor stability and
graphical frame/input latency. Record hardware, compiler, build type and workload with results.

## 11. Reference projects and adopted lessons

- [RapidJSON](https://github.com/Tencent/rapidjson): cohesive components, explicit build options,
  self-contained core, and separate unit/performance test targets.
- [DuckDB](https://github.com/duckdb/duckdb): clear subsystem organisation, behaviour-focused
  tests, maintained benchmarks and disciplined contribution/build practices.
- [Ashura](https://github.com/lamarrr/ashura): explicit graphics-engine subsystem boundaries.
  Its broad dependency graph is not appropriate for Ergo's bootstrap.
- [fish-shell](https://github.com/fish-shell/fish-shell): practical separation of syntax trees,
  environment, builtins, terminal interaction, tests and benchmarks. Fish language semantics
  are not the POSIX compatibility target.

These are architectural references, not source-code templates. Ergo should adopt practices
that solve its own constraints and avoid copying scale or dependencies that it does not need.
