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
 * \param [in] level                The maximum refinement level. Larger values lead to better approximations.
 * \param [in] use_fractional_area  If false, an element counts fully if its midpoint is inside the circle
 *                                  (error O(h), where h is the size of the finest elements).
 *                                  If true, each element contributes the part of its area that is inside
 *                                  the circle, with the circle's boundary replaced by chords
 *                                  (error O(h^2), always below pi). The VTK field Elements_in_circle then
 *                                  holds this fraction instead of 0 or 1.
 * \param [in] use_richardson       If true, also compute the approximation at \a level - 1 and return the
 *                                  Richardson extrapolation (4 A(level) - A(level - 1)) / 3. This cancels the
 *                                  h^2 term of the error. Requires \a use_fractional_area and \a level >= 1,
 *                                  otherwise the function aborts.
 * \return                          The approximation of pi, extrapolated if \a use_richardson is true.
 */
double
t8_approximate_Pi_by_embedding (const int level, const int use_fractional_area, const int use_richardson);

#endif /* T8PIE_COMPUTE_PI_HXX */
