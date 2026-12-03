<h1 align="center">t8pie</h1>

<p align="center">
  <b>Computing π with adaptive mesh refinement — powered by <a href="https://github.com/DLR-AMR/t8code">t8code</a>.</b>
</p>

<p align="center">
  <img src="doc/images/compute_pi.gif" width="800" alt="Animation: a square mesh of triangles is refined level by level along the unit circle. The triangle count rises from 2 to 194444 while the approximation of pi converges to 3.14160.">
</p>

How do you compute π with a mesh? Take a square, put the unit circle inside, and add up
the area of everything inside the circle — its area is exactly π · 1² = π.
The trick is to be accurate only where it matters: at the circle's boundary.
t8pie refines a triangle mesh **adaptively** along the circle. It reaches six correct digits
with fewer than 400,000 triangles; a uniform mesh of the same resolution would need about 134 million.

t8pie is a small standalone project in the t8code family. It shows how to use t8code
as an external library — fetched and built automatically by CMake — for a complete,
parallel AMR workflow: build a coarse mesh, adapt it recursively, evaluate the
elements in parallel, reduce the result with MPI, and write VTK output.

## How it works

1. **Coarse mesh.** The square [-1,1]² is covered by two triangles.
2. **Adapt.** Every triangle whose midpoint is closer to the circle than its own diameter is
   refined. This is repeated recursively up to a maximum `--level`, so only a thin band of
   elements around the circle gets fine.
3. **Sum up.** Each process adds up the areas of its triangles whose midpoint lies inside the
   circle. An `MPI_Allreduce` gives the global area — the approximation of π.
4. **Visualize.** For levels below 15 the mesh is written to VTK, with a field
   `Elements_in_circle` that marks the counted triangles.

<p align="center">
  <img src="doc/images/compute_pi.jpg" width="900" alt="Left: the adapted mesh at level 13 with 393380 triangles, refined along the red unit circle; the approximation is 3.1415931. Right: a zoom onto the circle's boundary, where the triangles counted as inside are colored green.">
  <br>
  <sub>Level 13: 393,380 triangles give π ≈ 3.1415931. Right: zoom onto the boundary — the triangles counted as inside are green.</sub>
</p>

## Results

The error drops roughly like 1/N in the number of triangles N. It does not drop at every
single level, since triangles that are wrongly counted inside and outside the circle
partly cancel.

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="doc/images/convergence_dark.png">
    <img src="doc/images/convergence_light.png" width="720" alt="Log-log plot of the approximation error against the number of triangles. The error falls from 0.86 with 2 triangles to 7.9e-8 with 3.2 million triangles, roughly along a 1/N reference line.">
  </picture>
</p>

| Level | Triangles | Approximation of π | Error |
|------:|----------:|:-------------------|------:|
| 0 | 2 | 4.0000000 | 8.6 · 10⁻¹ |
| 4 | 362 | 3.1406250 | 9.7 · 10⁻⁴ |
| 8 | 10,772 | 3.1417847 | 1.9 · 10⁻⁴ |
| 12 | 194,444 | 3.1416001 | 7.5 · 10⁻⁶ |
| 13 | 393,380 | 3.1415931 | 4.5 · 10⁻⁷ |
| 16 | 3,202,244 | 3.1415927 | 7.9 · 10⁻⁸ |

The results do not depend on the number of MPI processes.

## Quick start

Requirements: CMake ≥ 3.19, a C/C++20 compiler, MPI and git.
t8code and its dependencies (libsc, p4est, googletest-mpi) are downloaded and built automatically.

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j
mpirun -np 4 ./t8pie_compute_pi --level 12
```

```
[t8] Approximating Pi with parameters:
Level	12
X	1.000000
Shape	Triangle
[t8] Constructed uniform forest with 2 global elements.
[t8] Into t8_forest_adapt from 2 total elements
[t8] Done t8_forest_adapt with 194444 total elements
[t8] Pi is approximately:	3.14160013198852539062
[t8] Error = 7.4784e-06
```

Open the written `t8_compute_Pi__Triangle_x_1p000000_level_12.pvtu` in [ParaView](https://www.paraview.org/)
and color by `Elements_in_circle` to reproduce the pictures above.
`./t8pie_compute_pi --help` lists all options.

Run the tests with:

```bash
ctest --output-on-failure
```

### CMake options

| Option | Default | Meaning |
| --- | --- | --- |
| `T8PIE_T8CODE_GIT_TAG` | `v4.0.0-26.12` | t8code tag, branch or commit to fetch. |
| `T8PIE_USE_SYSTEM_T8CODE` | `OFF` | Use an installed t8code instead (`-DT8CODE_DIR=... -DP4EST_DIR=... -DSC_DIR=...`). |
| `T8PIE_BUILD_TESTS` | `ON` | Build the tests. |
| `T8PIE_TEST_NUM_PROCESSES` | `4` | Number of MPI processes for the tests. |
| `T8CODE_ENABLE_VTK` | `OFF` | Build the fetched t8code with VTK. t8pie then uses VTK as well. |

## Project layout

| Path | Content |
| --- | --- |
| `CMakeLists.txt` | Top-level CMake file, fetches t8code. |
| `src/` | The `t8pie` library with the π approximation (`t8pie_compute_pi.hxx/.cxx`). |
| `t8pie_main.cxx` | The `t8pie_compute_pi` executable. |
| `test/` | GoogleTest tests, run in parallel via CTest. |
| `doc/images/` | Pictures for this README. |
| `AGENTS.md` | Development guide: build, test and coding guidelines. |

## Background and credits

The π code (`src/t8pie_compute_pi.cxx`, `t8pie_main.cxx`) comes from the t8code pull request
[DLR-AMR/t8code#1800](https://github.com/DLR-AMR/t8code/pull/1800) and was adapted to t8code v4.
The animation and the screenshot were made for Pi Approximation Day 2025 (July 22nd).
The full-resolution video, the ParaView state and the VTK files are in
[DLR-AMR/t8data#6](https://github.com/DLR-AMR/t8data/pull/6). The convergence plot was generated with t8pie.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) and [AGENTS.md](AGENTS.md).
The [t8code coding guidelines](https://github.com/DLR-AMR/t8code/wiki/Coding-Guideline) apply.

## License

t8pie is licensed under the GNU General Public License v3 or later, see [LICENSE](LICENSE).
