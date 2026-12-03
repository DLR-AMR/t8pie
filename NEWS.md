# Release notes of t8pie

## t8pie 1.0.0 (2026-12-03)

First release of t8pie: approximating π with adaptive mesh refinement, as a standalone
project that uses [t8code](https://github.com/DLR-AMR/t8code) as an external library.

### Build

- t8code `v4.0.0-26.12` is fetched and built automatically with CMake's `FetchContent`.
  Another version can be chosen with `T8PIE_T8CODE_GIT_TAG`, an installed t8code can be used
  with `T8PIE_USE_SYSTEM_T8CODE=ON`.
- t8pie and t8code share one googletest-mpi; the copy vendored in the template is removed.
- The library `t8pie` (`src/t8pie_compute_pi.hxx`) and the executable `t8pie_compute_pi`.
  The executable prints the t8pie version at startup.

### π approximation

- The algorithm from t8code pull request
  [#1800](https://github.com/DLR-AMR/t8code/pull/1800): refine a triangle mesh of a square along
  the unit circle and add up the area inside the circle. Adapted to the t8code v4 API.
- **Fractional areas** (`-f`, `--fractional`): each triangle contributes the part of its area
  inside the circle, with the arcs replaced by chords. The error drops by a factor of 4 per
  level (order 2), and the result is always below π.
- **Richardson extrapolation** (`-r`, `--richardson`): the area is computed at `level − 1` and
  `level` on the same mesh and extrapolated with (4 · A<sub>level</sub> − A<sub>level−1</sub>) / 3.
- With fractional areas, only the triangles that the circle cuts are refined, level by level.
  `t8_forest_iterate_replace` carries over which triangles are cut, so this is computed only for
  new triangles. This needs about 2.4 times fewer triangles than the band refined by the midpoint method.
- After each adaptation step the forest and the cut indicators are repartitioned
  (`t8_forest_set_partition`, `t8_forest_partition_data`), so that all processes have the same load.
- Fractional areas and Richardson extrapolation are on by default. `-f0` selects the original
  midpoint method, `-r0` turns off the extrapolation.
- Results at level 12: error 7.5 · 10⁻⁶ (midpoint, 194,444 triangles),
  6.0 · 10⁻⁸ (fractional, 83,630 triangles), 8.5 · 10⁻¹⁰ (fractional + Richardson).
- The public function is `t8pie_approximate_pi_by_embedding (level, use_fractional_area, use_richardson)`.

### Tests and documentation

- GoogleTest tests, run with 4 MPI processes: error bounds of the midpoint method, second-order
  convergence of the fractional areas, correctness and gain of the Richardson extrapolation.
- GitHub Actions CI builds t8pie, runs the tests and checks the indentation.
- `CITATION.cff` with the citation metadata of t8pie and a reference to t8code.
- README with an animation and a screenshot of the default method, in the style of
  [DLR-AMR/t8data#6](https://github.com/DLR-AMR/t8data/pull/6), and a convergence plot of all three
  methods. AGENTS.md describes the build, the tests and the coding guidelines.
