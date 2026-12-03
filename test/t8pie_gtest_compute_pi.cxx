/*
  This file is part of t8pie.

  Copyright (C) 2025 the developers

  t8pie is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 3 of the License, or
  (at your option) any later version.

  t8pie is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with t8pie; if not, write to the Free Software Foundation, Inc.,
  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
*/

/** \file t8pie_gtest_compute_pi.cxx
 * Tests for \ref t8_approximate_Pi_by_embedding.
 */

#include <gtest/gtest.h>
#include <t8pie_compute_pi.hxx>

#include <cmath>
#include <utility>

/** Test parameter: the refinement level and the largest accepted error at this level. */
using t8pie_compute_pi_test_param = std::pair<int, double>;

/** Fixture for the pi approximation, parameterized by \ref t8pie_compute_pi_test_param. */
struct t8pie_gtest_compute_pi: public testing::TestWithParam<t8pie_compute_pi_test_param>
{
};

/* The approximation must be close to pi.
 * The error does not decrease monotonically with the level, since elements that are
 * wrongly counted inside and outside of the circle partially cancel. Hence, we check
 * against an upper bound per level. */
TEST_P (t8pie_gtest_compute_pi, error_is_small)
{
  const int level = GetParam ().first;
  const double max_error = GetParam ().second;
  const double pi_approximation = t8_approximate_Pi_by_embedding (level);
  EXPECT_LT (std::fabs (pi_approximation - M_PI), max_error) << "pi approximation: " << pi_approximation;
}

/* The error bounds have a safety margin above the errors observed with t8code v4.0.0
 * (9.7e-4, 1.9e-4 and 4.7e-5). */
INSTANTIATE_TEST_SUITE_P (t8pie_gtest_compute_pi_levels, t8pie_gtest_compute_pi,
                          testing::Values (t8pie_compute_pi_test_param (4, 5e-3), t8pie_compute_pi_test_param (8, 1e-3),
                                           t8pie_compute_pi_test_param (10, 2e-4)));
