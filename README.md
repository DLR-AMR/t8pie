# t8pie

Approximate π with an adaptive mesh, using [t8code](https://github.com/DLR-AMR/t8code) as an external library.

The unit circle is embedded in a square mesh of triangles. Elements close to the circle's
boundary are refined recursively up to a maximum level. π is then approximated as the total
area of all elements whose centroid lies inside the circle.

The π code (`src/t8pie_compute_pi.cxx`, `t8pie_main.cxx`) is taken from the t8code pull request
[DLR-AMR/t8code#1800](https://github.com/DLR-AMR/t8code/pull/1800) and adapted to t8code v4.

## Build

Requirements: CMake ≥ 3.19, a C/C++20 compiler, MPI and git.
t8code (and its dependencies libsc, p4est and googletest-mpi) is downloaded automatically with CMake's `FetchContent`.

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j
ctest --output-on-failure
```

Options:

| Option | Default | Meaning |
| --- | --- | --- |
| `T8PIE_T8CODE_GIT_TAG` | `v4.0.0-26.12` | t8code tag, branch or commit to fetch. |
| `T8PIE_USE_SYSTEM_T8CODE` | `OFF` | Use an installed t8code instead (`-DT8CODE_DIR=... -DP4EST_DIR=... -DSC_DIR=...`). |
| `T8PIE_BUILD_TESTS` | `ON` | Build the tests. |
| `T8PIE_TEST_NUM_PROCESSES` | `4` | Number of MPI processes for the tests. |
| `T8CODE_ENABLE_VTK` | `OFF` | Build the fetched t8code with VTK. t8pie then uses VTK as well. |

## Run

```bash
mpirun -np 4 ./t8pie_compute_pi --level 8
```

```
[t8] Pi is approximately:	3.14178466796875000000
[t8] Error = 0.000192014
```

For levels below 15 the adapted mesh is written to VTK files (`t8_compute_Pi__*.pvtu`)
for viewing in ParaView. `--help` lists all options.

## Folders and files

| Path | Content |
| --- | --- |
| `CMakeLists.txt` | Top-level CMake file, fetches t8code. |
| `src/` | The `t8pie` library with the π approximation (`t8pie_compute_pi.hxx/.cxx`). |
| `t8pie_main.cxx` | The `t8pie_compute_pi` executable. |
| `test/` | GoogleTest tests, run in parallel via CTest. |
| `AGENTS.md` | Development guide: build, test and coding guidelines. |

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) and [AGENTS.md](AGENTS.md).
The [t8code coding guidelines](https://github.com/DLR-AMR/t8code/wiki/Coding-Guideline) apply.
