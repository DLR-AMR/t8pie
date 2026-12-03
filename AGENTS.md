# AGENTS.md

Guidance for coding agents (and humans) working on **t8pie**.

t8pie is a small standalone project that uses the adaptive mesh library
[t8code](https://github.com/DLR-AMR/t8code) as an external library.
It approximates π by adaptively refining a mesh of a square along the
unit circle and summing up the area of all elements whose centroid lies inside
the circle. The π code (`src/t8pie_compute_pi.cxx`, `t8pie_main.cxx`) is taken from the t8code draft PR
[DLR-AMR/t8code#1800](https://github.com/DLR-AMR/t8code/pull/1800) by its original
author (also the author of t8pie) and adapted to t8code v4. t8pie is part of the
t8code family; depending on t8code (GPL) is intended.

## Repository layout

| Path | Purpose |
| --- | --- |
| `CMakeLists.txt` | Top-level build. Pulls in t8code via `FetchContent` (or `find_package` if `T8PIE_USE_SYSTEM_T8CODE=ON`). |
| `src/` | The `t8pie` library. `t8pie_compute_pi.hxx/.cxx` (from t8code PR #1800): mesh setup, adaptation, area computation, VTK output. |
| `t8pie_main.cxx` | The `t8pie_compute_pi` executable: command line parsing, MPI/sc/t8code setup, calls `t8pie_approximate_pi_by_embedding`. |
| `test/` | GoogleTest (googletest-mpi) tests, run with `mpirun -np 4` via CTest. |
| `NEWS.md` | Release notes. Add every user-visible change to the section of the next release. |
| `CITATION.cff` | Citation metadata. Update `version` and `date-released` with every release. |
| `doc/images/` | README pictures. `compute_pi.gif`/`.jpg` are rendered from the VTK output of t8pie runs (levels 0–13, in the style of DLR-AMR/t8data#6); `convergence_*.png` are generated from t8pie runs (levels 0–16). |
| `build*/` | Build directories (git-ignored). `build/_deps/` holds the fetched sources of t8code, libsc, p4est and googletest-mpi. |

## Dependencies

- CMake ≥ 3.19 (required by t8code), a C/C++20 compiler, MPI (e.g. MPICH or OpenMPI), git.
- t8code is fetched at configure time. The version is pinned by the cache variable
  `T8PIE_T8CODE_GIT_TAG` in the top-level `CMakeLists.txt`. Update it deliberately and
  check the API (see "t8code API notes" below) when doing so.
- t8code itself fetches libsc, p4est and googletest-mpi. t8pie declares googletest-mpi
  *before* t8code (same repository and commit as t8code's `cmake/thirdparty.json`) so
  that both projects share one `gtest` target. Keep the two refs in sync when bumping t8code.
- t8code and its dependencies (GPL/LGPL) are intended. Do not add other dependencies with a copyleft license without asking the maintainers first.

## Build and test

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug   # Debug enables T8_ASSERT checks
make -j
ctest --output-on-failure
```

Run the example:

```bash
mpirun -np 4 ./t8pie_compute_pi --level 8
./t8pie_compute_pi --help
```

Useful CMake options:

- `-DT8PIE_USE_SYSTEM_T8CODE=ON -DT8CODE_DIR=<install>/cmake` (and `P4EST_DIR`, `SC_DIR`)
  to use an already installed t8code instead of fetching it.
- `-DT8PIE_T8CODE_GIT_TAG=<tag/branch/sha>` to build against a different t8code version.
- `-DT8PIE_BUILD_TESTS=OFF` to skip the tests.
- `-DT8CODE_ENABLE_VTK=ON` to build the fetched t8code with VTK (requires a VTK installation).

GitHub Actions (`.github/workflows/ci.yml`) builds in Debug mode, runs `ctest` and the example,
and checks the indentation with clang-format 17 on every push to `main` and every pull request.

Before finishing a change: the project must configure and build without warnings
in our own code, `ctest` must pass, and new code must be valgrind-clean
(`valgrind --leak-check=full ./t8pie_compute_pi -l 5`).

## Coding guidelines

We follow the [t8code coding guidelines](https://github.com/DLR-AMR/t8code/wiki/Coding-Guideline).
The rules most relevant for this project:

### Formatting

- Format all C/C++ files with **clang-format 17.0** and t8code's style file:
  ```bash
  clang-format --style=file:build/_deps/t8code-src/.clang-format -i <files>
  ```
  (two-space indent, 120 columns, return type on its own line, function braces on their own line,
  space before the opening parenthesis of calls and declarations).
- Check the result by hand. Use `/* clang-format off */` … `/* clang-format on */` only where the formatter produces unreadable code.
- Keep formatting-only changes out of feature commits.

### Naming

- Every free function, struct and file-level variable uses the prefix `t8pie_` (analogous to `t8_` in t8code),
  also for code taken over from t8code.
  Functions that belong together share a longer prefix (`t8pie_compute_pi_...`).
- `snake_case` for functions, structs, variables and members; members have no prefix.
- Macros: `SCREAMING_SNAKE_CASE` with prefix `T8PIE_`. Configuration macros start with `T8PIE_ENABLE_` and are tested with `#if`, never `#ifdef`.
- Template parameters: `CamelCase` with a leading `T` (e.g. `TValue`).
- Type names must **not** end in `_t` (reserved by POSIX).
- Use `struct`, not `class`.
- Loop variables have descriptive names that start with `i`, `j` or `k`: `itree`, `ielement`, not `i`.
- Say explicitly whether a function or variable works on *leaf* elements or on all elements (`num_leaf_elements`).

### Variables and types

- Declare variables at their first use, in the smallest possible scope, one declaration per line.
- If a variable can be `const`, make it `const`. Use several `const` variables rather than reusing one for several purposes.
- No magic numbers: use named `const` variables (or t8code macros such as `T8_ECLASS_MAX_DIM`).
- Use standard or t8code types (`int`, `double`, `size_t`, `t8_locidx_t`, `t8_gloidx_t`, …), never `uint`.
- In function signatures, input parameters come before output parameters.

### Memory, errors and debugging

- Allocate heap memory with `T8_ALLOC`, `T8_ALLOC_ZERO`, `T8_REALLOC` and release it with `T8_FREE`
  (or use RAII containers such as `std::vector`). No leaks: check with valgrind.
- Use `T8_ASSERT (...)` generously for internal assumptions. It is only active in debug builds
  (`T8_ENABLE_DEBUG`), so it must not have side effects that the program relies on.
- Code that only exists for debugging goes inside `#if T8_ENABLE_DEBUG` … `#endif`.
- The caller handles errors. Document error return values (e.g. `NULL`). Abort with `SC_ABORT`, `SC_ABORTF` or
  `SC_ABORT_NOT_REACHED` and a meaningful message. Report errors with `t8_errorf`.
- MPI specific code is guarded by `#if T8_ENABLE_MPI`. Always check MPI return values with `SC_CHECK_MPI`.
- Print through t8code's logging (`t8_global_productionf`, `t8_productionf`, `t8_debugf`, `t8_global_errorf`) instead of `printf`/`std::cout`.

### API design

- Keep the API minimal (YAGNI). Only what other translation units need goes into headers.
  Helpers are `static` in the `.cxx` file.

### Comments and documentation

- Comments are complete sentences with a final period. Prefer `//`. Multi-line `/* */` comments start each line with `*`.
- Every function, struct and member gets a Doxygen comment, including `static` functions in `.cxx` files:
  a description, `\param [in]` / `\param [out]` / `\param [in,out]` for every parameter, `\return` for the return value,
  and `\a name` to refer to a parameter in the text.
- Every source file starts with the t8pie GPL license header (see existing files).
  If you base code on someone else's work, name the source and its license in a comment. Do not copy third-party code verbatim
  (code by the t8pie/t8code authors themselves, such as from t8code PRs, is fine; name the source).

### Headers

- Header files end in `.hxx` (C++) or `.h` (C-compatible), sources in `.cxx` / `.c`.
- Include guards are named after the file, e.g. `T8PIE_FOO_HXX` for `t8pie_foo.hxx`.
- Include t8code headers with their subfolder, as installed: `#include <t8_forest/t8_forest_general.h>`.

### Tests

- New functionality gets a GoogleTest in `test/`, registered in `test/CMakeLists.txt` via `add_t8pie_cpp_test`.
- Tests run with 4 MPI processes. They must give the same result for any number of processes.

## t8code API notes (v4)

t8code changes its API between major versions. Things that differ from older examples:

- `t8_cmesh_new_hypercube` and `t8_cmesh_new_hypercube_pad` no longer return a cmesh. They take an *initialized*
  cmesh (`t8_cmesh_init (&cmesh)`; `new_hypercube` takes its address) and fill and commit it.
- Headers are grouped in subfolders (`t8_cmesh/`, `t8_forest/`, `t8_schemes/`, `t8_vtk/`, `t8_eclass/`).
- Element functions are members of `t8_scheme` and take the tree class: `scheme->element_get_level (tree_class, element)`.

When unsure, read the fetched headers in `build/_deps/t8code-src/src/` rather than guessing.

## Git and pull requests

- Use `pull_request_template.md` for pull requests. PR titles start with
  `Documentation:`, `Bugfix:`, `Feature:`, `Improvement:` or `Other:`.
- Mark every commit, issue and pull request written with AI help with `[with assistance from claude]`.
- Do not commit build directories, fetched dependencies, or personal configure scripts.
