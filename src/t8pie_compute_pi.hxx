/*
  This file is part of t8code.
  t8code is a C library to manage a collection (a forest) of multiple
  connected adaptive space-trees of general element types in parallel.

  Copyright (C) 2015 the developers

  t8code is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  t8code is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with t8code; if not, write to the Free Software Foundation, Inc.,
  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
*/

/** \file t8pie_compute_pi.hxx
 * Approximate pi by computing the area of the unit circle on an adaptive mesh.
 * The implementation is taken from the t8code pull request https://github.com/DLR-AMR/t8code/pull/1800.
 */

#ifndef T8PIE_COMPUTE_PI_HXX
#define T8PIE_COMPUTE_PI_HXX

#include <t8.h>

/** Approximate pi by refining a mesh of a square along the embedded unit circle
 * and summing up the area of all elements whose midpoint lies inside the circle.
 * Prints the approximation and its error. For \a level < 15 the adapted mesh is
 * written to VTK files with prefix t8_compute_Pi__<shape>_x_<x_minmax>_level_<level>.
 * This function is collective over sc_MPI_COMM_WORLD.
 * \param [in] level  The maximum refinement level. Larger values lead to better approximations.
 * \return            The approximation of pi.
 */
double
t8_approximate_Pi_by_embedding (const int level);

#endif /* T8PIE_COMPUTE_PI_HXX */
