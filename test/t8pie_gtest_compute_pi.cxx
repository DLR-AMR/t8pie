/*
  This file is part of t8pie.

  Copyright (C) 2026 the developers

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
 * Tests for \ref t8pie_approximate_pi_by_embedding.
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
  const double pi_approximation = t8pie_approximate_pi_by_embedding (level, 0, 0);
  EXPECT_LT (std::fabs (pi_approximation - M_PI), max_error) << "pi approximation: " << pi_approximation;
}

/* The error bounds have a safety margin above the errors observed with t8code v4.0.0
 * (9.7e-4, 1.9e-4 and 4.7e-5). */
INSTANTIATE_TEST_SUITE_P (t8pie_gtest_compute_pi_levels, t8pie_gtest_compute_pi,
                          testing::Values (t8pie_compute_pi_test_param (4, 5e-3), t8pie_compute_pi_test_param (8, 1e-3),
                                           t8pie_compute_pi_test_param (10, 2e-4)));

/** Fixture for the pi approximation with fractional element areas, parameterized by the refinement level. */
struct t8pie_gtest_compute_pi_fractional: public testing::TestWithParam<int>
{
};

/* With fractional areas the circle's boundary is replaced by chords, so the approximation
 * is always smaller than pi and the error is O(h^2): halving h (one level more) divides the
 * error by about 4. Observed ratios with t8code v4.0.0 are between 3.96 and 4.14 for levels 7 to 16. */
TEST_P (t8pie_gtest_compute_pi_fractional, second_order_convergence_from_below)
{
  const int level = GetParam ();
  const int use_fractional_area = 1;
  const double pi_coarse = t8pie_approximate_pi_by_embedding (level, use_fractional_area, 0);
  const double pi_fine = t8pie_approximate_pi_by_embedding (level + 1, use_fractional_area, 0);
  EXPECT_LT (pi_coarse, M_PI);
  EXPECT_LT (pi_fine, M_PI);

  const double error_ratio = (M_PI - pi_coarse) / (M_PI - pi_fine);
  const double min_error_ratio = 3.5;
  const double max_error_ratio = 4.5;
  EXPECT_GT (error_ratio, min_error_ratio) << "errors: " << M_PI - pi_coarse << ", " << M_PI - pi_fine;
  EXPECT_LT (error_ratio, max_error_ratio) << "errors: " << M_PI - pi_coarse << ", " << M_PI - pi_fine;
}

INSTANTIATE_TEST_SUITE_P (t8pie_gtest_compute_pi_fractional_levels, t8pie_gtest_compute_pi_fractional,
                          testing::Values (7, 9));

/** Fixture for the pi approximation with Richardson extrapolation, parameterized by the refinement level. */
struct t8pie_gtest_compute_pi_richardson: public testing::TestWithParam<int>
{
};

/* The Richardson extrapolation must combine the fractional approximations at level - 1 and level,
 * and it must be considerably more accurate than the approximation at level.
 * Observed with t8code v4.0.0 for levels 7 to 16: the extrapolation is 22 to 2000 times more accurate. */
TEST_P (t8pie_gtest_compute_pi_richardson, extrapolates_and_improves)
{
  const int level = GetParam ();
  const int use_fractional_area = 1;
  const double pi_coarse = t8pie_approximate_pi_by_embedding (level - 1, use_fractional_area, 0);
  const double pi_fine = t8pie_approximate_pi_by_embedding (level, use_fractional_area, 0);
  const double pi_richardson = t8pie_approximate_pi_by_embedding (level, use_fractional_area, 1);

  // The forests are equal, so only the rounding of the extrapolation formula may differ.
  const double expected_richardson = (4 * pi_fine - pi_coarse) / 3;
  const double rounding_tolerance = 1e-14;
  EXPECT_NEAR (pi_richardson, expected_richardson, rounding_tolerance);

  const double min_improvement = 10;
  EXPECT_LT (std::fabs (pi_richardson - M_PI) * min_improvement, M_PI - pi_fine)
    << "errors without and with extrapolation: " << M_PI - pi_fine << ", " << pi_richardson - M_PI;
}

INSTANTIATE_TEST_SUITE_P (t8pie_gtest_compute_pi_richardson_levels, t8pie_gtest_compute_pi_richardson,
                          testing::Values (8, 10));
