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

/* This file is taken from the t8code pull request https://github.com/DLR-AMR/t8code/pull/1800
 * (commit 09a1b3238b719cb093dc60e97b4aa5f777e4163b) by its original author and adapted
 * to t8code v4 and to be built as a standalone project. */

#include <t8pie_compute_pi.hxx>
#include <sc_refcount.h>
#include <t8_schemes/t8_default/t8_default.hxx>
#include <t8_forest/t8_forest_general.h>
#include <t8_forest/t8_forest_io.h>
#include <t8_forest/t8_forest_iterate.h>
#include <t8_forest/t8_forest_partition.h>
#include <t8_cmesh/t8_cmesh.hxx>
#include <t8_cmesh/t8_cmesh_examples.h>
#include <sstream>

/** Half the side length of the reference square [-x_minmax,x_minmax]^2 in which we embed the unit circle.
 * The coarse mesh covers the unit square [0,1]^2. Its coordinates are transformed to the reference square
 * with \ref t8pie_compute_pi_translate_coordinates. */
static constexpr double t8pie_compute_pi_x_minmax = 1.0;

/** Transform coordinates from the unit square [0,1]x[0,1]x{0} (in 3D) to the
 * square [-x_minmax,x_minmax]x[-y_minmax,y_minmax] (in 2D) that contains the unit circle.
 * \param [in]  x_minmax               Half the side length of the target square in x direction.
 * \param [in]  y_minmax               Half the side length of the target square in y direction.
 * \param [in]  coords_in_unit_square  The x, y and z coordinates of a point in the unit square. z is ignored.
 * \param [out] translated_coords      The x and y coordinates of the point in the target square.
 */
static void
t8pie_compute_pi_translate_coordinates (const double x_minmax, const double y_minmax,
                                        const double coords_in_unit_square[3], double translated_coords[2])
{
  // We expect coordinates in [0,1]
  T8_ASSERT (0 <= coords_in_unit_square[0] && coords_in_unit_square[0] <= 1);
  T8_ASSERT (0 <= coords_in_unit_square[1] && coords_in_unit_square[1] <= 1);

  /* We transform each dimension separately.
   * To transform [0,1] to [-x_minmax,x_minmax]
   * we multiply with the total length, 2*x_minmax.
   * This transforms the coordinate to [0,2*x_minmax].
   * Then we subtract x_minmax to get to the final interval. */

  translated_coords[0] = coords_in_unit_square[0] * 2 * x_minmax - x_minmax;
  translated_coords[1] = coords_in_unit_square[1] * 2 * y_minmax - y_minmax;

  // Check that the coordinates are in range
  T8_ASSERT (-x_minmax <= translated_coords[0] && translated_coords[0] <= x_minmax);
  T8_ASSERT (-y_minmax <= translated_coords[1] && translated_coords[1] <= y_minmax);
}

/** Compute the distance of a point to the center of the unit circle (the origin).
 * The point is given in the unit square [0,1]x[0,1]x{0} and is first transformed to
 * the square [-x_minmax,x_minmax]^2, see \ref t8pie_compute_pi_translate_coordinates.
 * \param [in] x_minmax  Half the side length of the target square.
 * \param [in] point     The x, y and z coordinates of the point in the unit square. z is ignored.
 * \return               The distance of the transformed point to the origin. The point is inside
 *                       the unit circle if and only if this is at most 1.
 */
static double
t8pie_compute_pi_compute_length (const double x_minmax, const double point[3])
{
  double transformed_point[2];
  t8pie_compute_pi_translate_coordinates (x_minmax, x_minmax, point, transformed_point);
  /* Compute the length of the midpoint vector */
  const double distance
    = sqrt (transformed_point[0] * transformed_point[0] + transformed_point[1] * transformed_point[1]);
  return distance;
}

/** Compute the area of the part of a triangle that lies inside the unit circle,
 * where the circle's boundary is replaced by straight chords.
 *
 * The unit circle has its center at the origin and radius 1. A point p is inside if |p|^2 <= 1.
 *
 * Method:
 * 1. Walk once around the triangle, edge by edge: corner 0 -> 1, 1 -> 2, 2 -> 0.
 *    For each edge from \a start to \a end we add, in this order,
 *    - the corner \a start, if it lies inside the circle, and
 *    - every point where the open edge crosses the circle, ordered from \a start to \a end.
 *    Points on the edge are parameterized as x(t) = start + t * (end - start), t in [0,1].
 *    The crossings are the solutions t in (0,1) of |x(t)|^2 = 1, a quadratic equation in t:
 *      a t^2 + 2 b t + c = 0  with  a = |end - start|^2,  b = start . (end - start),  c = |start|^2 - 1,
 *    whose solutions are t = (-b - sqrt (b^2 - a c)) / a and t = (-b + sqrt (b^2 - a c)) / a.
 *    An edge crosses the circle at most twice. Twice happens if both of its corners are outside
 *    and the circle bulges through the edge.
 * 2. The collected points are the corners of a polygon. Since the triangle intersected with the disk
 *    is convex and we collected the points in the order of its boundary, this polygon is convex too.
 *    It has the same corners as (triangle intersected with disk), except that each arc of the circle
 *    is replaced by the chord between its two end points.
 * 3. The area of the polygon is computed with the shoelace formula, see below.
 *
 * Special cases:
 * - All corners inside: the polygon is the triangle itself.
 * - No corner inside and no crossing: the polygon is empty and the area is 0.
 * - An edge only touching the circle (b^2 - a c = 0), or fewer than 3 polygon points: these
 *   regions have area 0 in the polygon. A corner exactly on the circle counts as inside;
 *   crossings at t = 0 or t = 1 are skipped, so such a corner is never added twice.
 *
 * Error: the polygon misses exactly the circular segments between the chords and the arcs.
 * A segment over a chord of length l on the unit circle has the area l^3/12 + O(l^5).
 * Since l <= h, the diameter of the triangle, the error is O(h^3) per triangle and always has
 * the same sign: the returned area is never larger than the exact area.
 * Summed over the O(1/h) triangles along the circle, the total error is O(h^2).
 *
 * \param [in]  corners  The x and y coordinates of the three corners of the triangle, in the coordinates
 *                      in which the circle is the unit circle (the reference square [-t8pie_compute_pi_x_minmax,t8pie_compute_pi_x_minmax]^2).
 *                      The corners may be ordered clockwise or counterclockwise.
 * \param [out] circle_cuts_triangle  True if the circle cuts the triangle, i.e. if not all corners are inside
 *                                   the circle, but at least one corner is inside or an edge crosses the circle.
 *                                   This is exact, while the returned area may be 0 for a cut triangle:
 *                                   if all corners are outside and the circle bulges through only one edge,
 *                                   the polygon consists of the two crossings on this edge.
 * \return              The area of the polygon, i.e. the area of the triangle inside the circle up to
 *                      the circular segments described above.
 */
static double
t8pie_compute_pi_triangle_area_inside_circle (const double corners[3][2], int *circle_cuts_triangle)
{
  const int num_corners = 3;
  // Each edge adds at most 3 points: its start corner and up to 2 crossings.
  const int max_polygon_points = 3 * num_corners;
  // The corners of the polygon (x and y), in the order in which we walk around the triangle.
  double polygon[max_polygon_points][2];
  int num_polygon_points = 0;
  int num_corners_inside = 0;

  // Step 1: walk around the triangle and collect the polygon's corners.
  for (int icorner = 0; icorner < num_corners; ++icorner) {
    // The current edge goes from corner icorner to the next corner.
    const double *start = corners[icorner];
    const double *end = corners[(icorner + 1) % num_corners];
    // |start|^2, the squared distance of the start corner to the circle's center.
    const double start_dist_squared = start[0] * start[0] + start[1] * start[1];
    if (start_dist_squared <= 1) {
      num_corners_inside++;
      polygon[num_polygon_points][0] = start[0];
      polygon[num_polygon_points][1] = start[1];
      num_polygon_points++;
    }
    /* Find all t in (0,1) with |start + t * direction|^2 = 1, where direction = end - start.
     * This is the quadratic equation a t^2 + 2 b t + c = 0 with the coefficients below. */
    const double direction[2] = { end[0] - start[0], end[1] - start[1] };
    const double a = direction[0] * direction[0] + direction[1] * direction[1];  // |direction|^2 > 0
    const double b = start[0] * direction[0] + start[1] * direction[1];          // start . direction
    const double c = start_dist_squared - 1;  // < 0 if start is inside, > 0 if outside
    /* The infinite line through the edge crosses the circle twice if the discriminant is positive,
     * touches it if it is 0, and misses it if it is negative. */
    const double discriminant = b * b - a * c;
    if (discriminant > 0) {
      const double sqrt_discriminant = sqrt (discriminant);
      // Both solutions in ascending order, so that the points are added in the order of the edge.
      const double roots[2] = { (-b - sqrt_discriminant) / a, (-b + sqrt_discriminant) / a };
      for (const double t : roots) {
        // Only crossings strictly between the corners. The corners themselves are handled above.
        if (0 < t && t < 1) {
          polygon[num_polygon_points][0] = start[0] + t * direction[0];
          polygon[num_polygon_points][1] = start[1] + t * direction[1];
          num_polygon_points++;
        }
      }
    }
  }
  T8_ASSERT (num_polygon_points <= max_polygon_points);

  /* The polygon has a point if a corner is inside or an edge crosses the circle.
   * If all corners are inside, the triangle is inside, since the disk is convex. */
  *circle_cuts_triangle = num_polygon_points > 0 && num_corners_inside < num_corners;

  /* Step 3: shoelace formula. For a polygon with corners p_0, ..., p_{n-1} in boundary order,
   * its area is |sum_i (x_i * y_{i+1} - x_{i+1} * y_i)| / 2, with indices modulo n.
   * The sum is positive for counterclockwise and negative for clockwise order, hence the absolute value.
   * With fewer than 3 points the sum is 0. */
  double twice_area = 0;
  for (int ipoint = 0; ipoint < num_polygon_points; ++ipoint) {
    const double *point = polygon[ipoint];
    const double *next_point = polygon[(ipoint + 1) % num_polygon_points];
    twice_area += point[0] * next_point[1] - next_point[0] * point[1];
  }
  return fabs (twice_area) / 2;
}

/** Compute the coordinates of the corners of a triangle element in the reference square,
 * in which the circle is the unit circle.
 * \param [in]  forest         The forest.
 * \param [in]  ltree_id       The local id of the tree of \a element.
 * \param [in]  element        A triangle element.
 * \param [out] corner_coords  The x and y coordinates of the three corners.
 */
static void
t8pie_compute_pi_element_corners (const t8_forest_t forest, const t8_locidx_t ltree_id, const t8_element_t *element,
                                  double corner_coords[3][2])
{
  T8_ASSERT (t8_forest_get_tree_class (forest, ltree_id) == T8_ECLASS_TRIANGLE);
  const int num_corners = 3;
  for (int icorner = 0; icorner < num_corners; ++icorner) {
    double corner_in_unit_square[3];
    t8_forest_element_coordinate (forest, ltree_id, element, icorner, corner_in_unit_square);
    t8pie_compute_pi_translate_coordinates (t8pie_compute_pi_x_minmax, t8pie_compute_pi_x_minmax, corner_in_unit_square,
                                            corner_coords[icorner]);
  }
}

/** Compute the area of the part of a triangle element that lies inside the unit circle,
 * see \ref t8pie_compute_pi_triangle_area_inside_circle.
 * \param [in] forest    The forest.
 * \param [in] ltree_id  The local id of the tree of \a element.
 * \param [in] element   A triangle element.
 * \return               The area inside the circle, in the coordinates of the reference square.
 */
static double
t8pie_compute_pi_element_area_inside_circle (const t8_forest_t forest, const t8_locidx_t ltree_id,
                                             const t8_element_t *element)
{
  double corner_coords[3][2];
  t8pie_compute_pi_element_corners (forest, ltree_id, element, corner_coords);
  int circle_cuts_triangle;
  return t8pie_compute_pi_triangle_area_inside_circle (corner_coords, &circle_cuts_triangle);
}

/** Check whether the unit circle cuts a triangle element, see \ref t8pie_compute_pi_triangle_area_inside_circle.
 * \param [in] forest    The forest.
 * \param [in] ltree_id  The local id of the tree of \a element.
 * \param [in] element   A triangle element.
 * \return               1 if the circle cuts the triangle, 0 if the triangle lies completely inside or outside.
 */
static int
t8pie_compute_pi_circle_cuts_element (const t8_forest_t forest, const t8_locidx_t ltree_id, const t8_element_t *element)
{
  double corner_coords[3][2];
  t8pie_compute_pi_element_corners (forest, ltree_id, element, corner_coords);
  int circle_cuts_triangle;
  t8pie_compute_pi_triangle_area_inside_circle (corner_coords, &circle_cuts_triangle);
  return circle_cuts_triangle;
}

/** The data that the adaptation and the replace step need, passed as the forest's user data. */
struct t8pie_compute_pi_adapt_data
{
  int use_fractional_area;        /**< Whether elements are refined if the circle cuts them (true)
                                    * or by the distance of their midpoint to the circle (false). */
  const int *circle_cuts_element; /**< If \a use_fractional_area: one entry per local leaf element of the forest
                                    * that is adapted, 1 if the circle cuts the element and 0 otherwise. */
  int *circle_cuts_element_new;   /**< If \a use_fractional_area: one entry per local leaf element of the adapted
                                    * forest, filled by \ref t8pie_compute_pi_replace_cut_indicator. */
};

/** Adapt callback that refines elements at the boundary of the unit circle.
 * With fractional areas, an element is refined if the circle cuts it (from \a circle_cuts_element of the
 * user data), since only these elements contribute to the error. Otherwise, an element is
 * refined if the distance of its midpoint to the circle is smaller than its diameter (both in the reference square).
 * Elements are never coarsened. We adapt non-recursively, one level per call.
 * The parameters are those of t8_forest_adapt_t, see t8_forest/t8_forest_general.h.
 * \param [in] forest        The forest that is created. Its user data is a \ref t8pie_compute_pi_adapt_data.
 * \param [in] forest_from   The forest that is adapted.
 * \param [in] ltree_id      The local id of the tree of the element in \a forest_from.
 * \param [in] tree_class    The class of this tree (unused).
 * \param [in] lelement_id   The local id of the element in its tree.
 * \param [in] scheme        The refinement scheme (unused).
 * \param [in] is_family     Whether \a elements form a family (unused).
 * \param [in] num_elements  The number of entries in \a elements (unused).
 * \param [in] elements      The element to check is elements[0].
 * \return                   1 if the element should be refined, 0 if it remains unchanged.
 */
static int
t8pie_compute_pi_adapt_circle (t8_forest_t forest, t8_forest_t forest_from, t8_locidx_t ltree_id,
                               [[maybe_unused]] const t8_eclass_t tree_class, t8_locidx_t lelement_id,
                               [[maybe_unused]] const t8_scheme *scheme, [[maybe_unused]] const int is_family,
                               [[maybe_unused]] const int num_elements, t8_element_t *elements[])
{
  const t8pie_compute_pi_adapt_data *adapt_data
    = (const t8pie_compute_pi_adapt_data *) t8_forest_get_user_data (forest);
  const t8_element_t *element = elements[0];

  if (adapt_data->use_fractional_area) {
    const t8_locidx_t element_index = t8_forest_get_tree_element_offset (forest_from, ltree_id) + lelement_id;
    const int element_is_cut = adapt_data->circle_cuts_element[element_index];
    T8_ASSERT (element_is_cut == t8pie_compute_pi_circle_cuts_element (forest_from, ltree_id, element));
    return element_is_cut;
  }

  double midpoint[3];
  t8_forest_element_centroid (forest_from, ltree_id, element, midpoint);

  const double distance = fabs (1 - t8pie_compute_pi_compute_length (t8pie_compute_pi_x_minmax, midpoint));

  /* If the midpoint in closer to the circle then the diameter of the element (scaled to the reference square),
   * we refine the element */
  const double element_diam = t8_forest_element_diam (forest_from, ltree_id, element);
  /* The diameter in the reference geometry is the unit square diameter times
   * the side length size of the reference square. */
  const double scaled_element_diam = element_diam * t8pie_compute_pi_x_minmax * 2;

  const bool element_is_close_to_circle = distance < scaled_element_diam;

  return element_is_close_to_circle;
}

/** Replace callback that carries the indicator whether the circle cuts an element over from the forest
 * before an adaptation step to the adapted forest. Unchanged elements keep their indicator, which is 0
 * since every element that the circle cuts is refined. For refined elements the indicator of each child is computed.
 * The parameters are those of t8_forest_replace_t, see t8_forest/t8_forest_general.h.
 * \param [in] forest_old      The forest before the adaptation step.
 * \param [in] forest_new      The adapted forest. Its user data is a \ref t8pie_compute_pi_adapt_data.
 * \param [in] which_tree      The local id of the tree.
 * \param [in] tree_class      The class of the tree (unused).
 * \param [in] scheme          The refinement scheme (unused).
 * \param [in] refine          0 if the element is unchanged, 1 if it was refined.
 * \param [in] num_outgoing    The number of elements of \a forest_old (only used in debugging mode).
 * \param [in] first_outgoing  The tree-local index of the (first) element of \a forest_old.
 * \param [in] num_incoming    The number of elements of \a forest_new.
 * \param [in] first_incoming  The tree-local index of the first element of \a forest_new.
 */
static void
t8pie_compute_pi_replace_cut_indicator (t8_forest_t forest_old, t8_forest_t forest_new, t8_locidx_t which_tree,
                                        [[maybe_unused]] const t8_eclass_t tree_class,
                                        [[maybe_unused]] const t8_scheme *scheme, const int refine,
                                        [[maybe_unused]] const int num_outgoing, const t8_locidx_t first_outgoing,
                                        const int num_incoming, const t8_locidx_t first_incoming)
{
  t8pie_compute_pi_adapt_data *adapt_data = (t8pie_compute_pi_adapt_data *) t8_forest_get_user_data (forest_new);
  const t8_locidx_t old_index = t8_forest_get_tree_element_offset (forest_old, which_tree) + first_outgoing;
  const t8_locidx_t new_index = t8_forest_get_tree_element_offset (forest_new, which_tree) + first_incoming;
  if (refine == 0) {
    T8_ASSERT (num_outgoing == 1 && num_incoming == 1);
    // Elements that the circle cuts are always refined, so an unchanged element is not cut.
    T8_ASSERT (adapt_data->circle_cuts_element[old_index] == 0);
    adapt_data->circle_cuts_element_new[new_index] = adapt_data->circle_cuts_element[old_index];
  }
  else if (refine == 1) {
    for (int ichild = 0; ichild < num_incoming; ++ichild) {
      const t8_element_t *child = t8_forest_get_leaf_element_in_tree (forest_new, which_tree, first_incoming + ichild);
      adapt_data->circle_cuts_element_new[new_index + ichild]
        = t8pie_compute_pi_circle_cuts_element (forest_new, which_tree, child);
    }
  }
  else {
    // We never coarsen or remove elements.
    SC_ABORT_NOT_REACHED ();
  }
}

/** Repartition a forest, so that each process has about the same number of leaf elements,
 * and send the cut indicators along with their elements.
 * This function is collective.
 * The use of t8_forest_set_partition and t8_forest_partition_data follows the advection example of t8code
 * (example/advect/t8_advection.cxx, GPL-2.0-or-later).
 * \param [in,out] forest               The committed forest. On output, the repartitioned forest.
 *                                      We take ownership of the input forest.
 * \param [in,out] circle_cuts_element  If not NULL, an array with one entry per local leaf element of \a forest,
 *                                      1 if the circle cuts the element and 0 otherwise (see
 *                                      \ref t8pie_compute_pi_circle_cuts_element). On output, it is freed and replaced
 *                                      by the newly allocated array of the repartitioned forest.
 */
static void
t8pie_compute_pi_partition (t8_forest_t *forest, int **circle_cuts_element)
{
  const t8_forest_t forest_from = *forest;
  // Keep forest_from alive for the data partition. t8_forest_set_partition takes ownership of it.
  t8_forest_ref (forest_from);
  t8_forest_t forest_partition;
  t8_forest_init (&forest_partition);
  const int partition_for_coarsening = 0;
  t8_forest_set_partition (forest_partition, forest_from, partition_for_coarsening);
  t8_forest_commit (forest_partition);
  t8_debugf ("Local number of leaf elements before/after partition: %i/%i\n",
             t8_forest_get_local_num_leaf_elements (forest_from),
             t8_forest_get_local_num_leaf_elements (forest_partition));

  if (*circle_cuts_element != NULL) {
    const t8_locidx_t num_elements_from = t8_forest_get_local_num_leaf_elements (forest_from);
    const t8_locidx_t num_elements_partition = t8_forest_get_local_num_leaf_elements (forest_partition);
    int *circle_cuts_element_partition = T8_ALLOC (int, num_elements_partition);
    sc_array_t data_from;
    sc_array_t data_partition;
    sc_array_init_data (&data_from, *circle_cuts_element, sizeof (int), num_elements_from);
    sc_array_init_data (&data_partition, circle_cuts_element_partition, sizeof (int), num_elements_partition);
    t8_forest_partition_data (forest_from, forest_partition, &data_from, &data_partition);
    T8_FREE (*circle_cuts_element);
    *circle_cuts_element = circle_cuts_element_partition;
  }
  t8_forest_t forest_to_release = forest_from;
  t8_forest_unref (&forest_to_release);
  *forest = forest_partition;
}

/** Given a triangle in the forest compute its area in our reference geometry.
 * \param [in] forest    The forest.
 * \param [in] itree     The local id of the tree of \a triangle.
 * \param [in] triangle  A triangle element.
 * \return               The area of the triangle in our reference geometry.
 */
static inline double
t8pie_compute_triangle_area (const t8_forest_t forest, const t8_locidx_t itree, const t8_element_t *triangle)
{
  return t8_forest_element_volume (forest, itree, triangle) * 2 * t8pie_compute_pi_x_minmax * 2
         * t8pie_compute_pi_x_minmax;
}

/** Approximate the area of the unit circle, which is pi * r^2 = pi, on a forest.
 * Each process sums up the contributions of its local leaf elements, the global sum is
 * computed with an MPI_Allreduce over sc_MPI_COMM_WORLD. This function is collective.
 * \param [in]  forest                  A committed forest of triangles.
 * \param [in]  use_fractional_area     If false, an element contributes its full area if its midpoint is inside
 *                                      the circle and nothing otherwise. If true, each element contributes the
 *                                      part of its area inside the circle, see
 *                                      \ref t8pie_compute_pi_element_area_inside_circle.
 * \param [out] inner_circle_indicator  An array with one entry per local leaf element. On output, the
 *                                      contributed fraction of each element: 0 or 1 if \a use_fractional_area
 *                                      is false, a value in [0,1] otherwise.
 * \param [out] pi_on_each_element      An array with one entry per local leaf element. On output, every entry
 *                                      holds the global approximation of pi (for VTK output).
 * \return                              The global approximation of pi.
 */
static double
t8pie_approximate_pi_compute_embedded (t8_forest_t forest, const int use_fractional_area,
                                       double *inner_circle_indicator, double *pi_on_each_element)
{
  // Iterate over all elements.
  // If they are inside the circle, i.e. their midpoint is
  // add their volume.
  // This will compute the area of the unit circle, which is
  //  A = Pi*r*r = Pi
  //
  // Possible optimization: use a search to discard elements whose midpoint is outside of the circle.
  const t8_locidx_t num_trees = t8_forest_get_num_local_trees (forest);
  double partition_area = 0;  // The volume on this process
  t8_locidx_t local_element_id = 0;
  for (t8_locidx_t itree = 0; itree < num_trees; ++itree) {
    const t8_locidx_t num_elements = t8_forest_get_tree_num_leaf_elements (forest, itree);
    for (t8_locidx_t ielement = 0; ielement < num_elements; ++ielement) {
      const t8_element_t *element = t8_forest_get_leaf_element_in_tree (forest, itree, ielement);
      if (use_fractional_area) {
        // Add the part of the element that is inside the circle.
        // The indicator is the fraction of the element inside the circle.
        const double element_volume = t8pie_compute_triangle_area (forest, itree, element);
        const double area_inside = t8pie_compute_pi_element_area_inside_circle (forest, itree, element);
        partition_area += area_inside;
        inner_circle_indicator[local_element_id] = area_inside / element_volume;
      }
      else {  // not use_fractional_area
        double element_midpoint[3];
        t8_forest_element_centroid (forest, itree, element, element_midpoint);
        const double distance = t8pie_compute_pi_compute_length (t8pie_compute_pi_x_minmax, element_midpoint);
        if (distance <= 1) {
          // The element is inside the circle,
          // add its area to our computation.
          // We nee to scale the volume from the unit square to the reference square
          const double element_volume = t8pie_compute_triangle_area (forest, itree, element);
          partition_area += element_volume;
          inner_circle_indicator[local_element_id] = 1;
        }
        else {
          inner_circle_indicator[local_element_id] = 0;
        }
      }
      local_element_id++;
    }
  }
  t8_debugf ("This partition's area is %f.\n", partition_area);
  double global_pi = 0;
  const int mpiret = sc_MPI_Allreduce (&partition_area, &global_pi, 1, sc_MPI_DOUBLE, sc_MPI_SUM, sc_MPI_COMM_WORLD);
  SC_CHECK_MPI (mpiret);
  {
    const t8_locidx_t num_trees = t8_forest_get_num_local_trees (forest);
    t8_locidx_t local_element_id = 0;
    for (t8_locidx_t itree = 0; itree < num_trees; ++itree) {
      const t8_locidx_t num_elements = t8_forest_get_tree_num_leaf_elements (forest, itree);
      for (t8_locidx_t ielement = 0; ielement < num_elements; ++ielement) {
        pi_on_each_element[local_element_id] = global_pi;
        local_element_id++;
      }
    }
  }

  return global_pi;
}

double
t8pie_approximate_pi_by_embedding (const int level, const int use_fractional_area, const int use_richardson)
{
  // Richardson extrapolation with factor 4 assumes an error of order h^2, which only the fractional method has.
  SC_CHECK_ABORT (!use_richardson || use_fractional_area, "Richardson extrapolation requires fractional areas.");
  SC_CHECK_ABORT (!use_richardson || level >= 1, "Richardson extrapolation requires a level of at least 1.");

  /* Build a unit square cmesh */
  const bool cmesh_bcast = false;
  const bool cmesh_periodic = false;
  const bool cmesh_partition = false;
  sc_MPI_Comm comm = sc_MPI_COMM_WORLD;
  t8_eclass_t eclass = T8_ECLASS_TRIANGLE;
  const char *shape_string = t8_eclass_to_string[eclass];
  t8_cmesh_t square_domain;
  t8_cmesh_init (&square_domain);
  t8_cmesh_new_hypercube (&square_domain, eclass, comm, cmesh_bcast, cmesh_partition, cmesh_periodic);
  /* Build a uniform forest on the cmesh */
  const int uniform_level = 0;
  const t8_scheme *default_scheme = t8_scheme_new_default ();
  const bool forest_do_ghost = false;

  t8_global_productionf (
    "Approximating Pi with parameters:\nLevel\t%i\nX\t%f\nShape\t%s\nFractional\t%i\nRichardson\t%i\n", level,
    t8pie_compute_pi_x_minmax, shape_string, use_fractional_area, use_richardson);
  t8_forest_t forest = t8_forest_new_uniform (square_domain, default_scheme, uniform_level, forest_do_ghost, comm);

  /* With fractional areas, we refine the elements that the circle cuts. We store for each local leaf
   * element whether the circle cuts it and carry this over from one level to the next. */
  t8pie_compute_pi_adapt_data adapt_data;
  adapt_data.use_fractional_area = use_fractional_area;
  int *circle_cuts_element = NULL;
  if (use_fractional_area) {
    circle_cuts_element = T8_ALLOC (int, t8_forest_get_local_num_leaf_elements (forest));
    const t8_locidx_t num_trees = t8_forest_get_num_local_trees (forest);
    t8_locidx_t local_element_id = 0;
    for (t8_locidx_t itree = 0; itree < num_trees; ++itree) {
      const t8_locidx_t num_elements = t8_forest_get_tree_num_leaf_elements (forest, itree);
      for (t8_locidx_t ielement = 0; ielement < num_elements; ++ielement) {
        const t8_element_t *element = t8_forest_get_leaf_element_in_tree (forest, itree, ielement);
        circle_cuts_element[local_element_id] = t8pie_compute_pi_circle_cuts_element (forest, itree, element);
        local_element_id++;
      }
    }
  }

  /* We adapt non-recursively, one level per step. After step ilevel the finest elements have level ilevel + 1.
   * For Richardson extrapolation we need the approximation at level - 1 as well.
   * We compute it on the forest before the last step. */
  double Pi_approx_coarse = 0;
  const int coarse_level = level - 1;
  const bool adapt_recursive = false;
  for (int ilevel = 0; ilevel < level; ++ilevel) {
    if (use_richardson && ilevel == coarse_level) {
      // compute_embedded needs output arrays. We do not write VTK for the coarse forest and discard them.
      const t8_locidx_t local_elements_coarse = t8_forest_get_local_num_leaf_elements (forest);
      double *inner_circle_indicator_coarse = T8_ALLOC (double, local_elements_coarse);
      double *pi_on_each_element_coarse = T8_ALLOC (double, local_elements_coarse);
      Pi_approx_coarse = t8pie_approximate_pi_compute_embedded (
        forest, use_fractional_area, inner_circle_indicator_coarse, pi_on_each_element_coarse);
      T8_FREE (inner_circle_indicator_coarse);
      T8_FREE (pi_on_each_element_coarse);
      t8_global_productionf ("Pi at level %i:\t%.20f\n", coarse_level, Pi_approx_coarse);
      t8_global_productionf ("Error = %g\n", fabs (Pi_approx_coarse - M_PI));
    }
    adapt_data.circle_cuts_element = circle_cuts_element;
    adapt_data.circle_cuts_element_new = NULL;
    // t8_forest_new_adapt takes ownership of forest. We keep a reference for the replace step.
    t8_forest_ref (forest);
    t8_forest_t forest_new
      = t8_forest_new_adapt (forest, t8pie_compute_pi_adapt_circle, adapt_recursive, forest_do_ghost, &adapt_data);
    if (use_fractional_area) {
      // Carry the indicator over to the new forest and compute it for the new elements.
      adapt_data.circle_cuts_element_new = T8_ALLOC (int, t8_forest_get_local_num_leaf_elements (forest_new));
      t8_forest_iterate_replace (forest_new, forest, t8pie_compute_pi_replace_cut_indicator);
      T8_FREE (circle_cuts_element);
      circle_cuts_element = adapt_data.circle_cuts_element_new;
    }
    t8_forest_unref (&forest);
    forest = forest_new;
    // Adapting refines only the elements along the circle, which unbalances the load. Repartition.
    t8pie_compute_pi_partition (&forest, &circle_cuts_element);
  }
  T8_FREE (circle_cuts_element);
  t8_forest_t forest_adapt = forest;

  const t8_locidx_t local_elements = t8_forest_get_local_num_leaf_elements (forest_adapt);

  t8_vtk_data_field_t vtk_data[2];
  vtk_data[0].data = T8_ALLOC (double, local_elements);
  T8_ASSERT (vtk_data[0].data != NULL);
  vtk_data[0].type = T8_VTK_SCALAR;
  snprintf (vtk_data[0].description, BUFSIZ, "Elements_in_circle");
  vtk_data[1].data = T8_ALLOC (double, local_elements);
  T8_ASSERT (vtk_data[1].data != NULL);
  vtk_data[1].type = T8_VTK_SCALAR;
  snprintf (vtk_data[1].description, BUFSIZ, "Pi");

  const double Pi_approx
    = t8pie_approximate_pi_compute_embedded (forest_adapt, use_fractional_area, vtk_data[0].data, vtk_data[1].data);
  t8_global_productionf ("Pi is approximately:\t%.20f\n", Pi_approx);
  const double error = fabs (Pi_approx - M_PI);
  t8_global_productionf ("Error = %g\n", error);
  double Pi_result = Pi_approx;
  if (use_richardson) {
    /* The error of the fractional method is A(h) = pi - C h^2 + higher order terms.
     * One level more halves h, so the error of A(h/2) is about a quarter of that of A(h).
     * Combining both cancels the h^2 term: pi = (4 A(h/2) - A(h)) / 3 + higher order terms. */
    Pi_result = (4 * Pi_approx - Pi_approx_coarse) / 3;
    t8_global_productionf ("Richardson extrapolation of levels %i and %i:\t%.20f\n", coarse_level, level, Pi_result);
    t8_global_productionf ("Error = %g\n", fabs (Pi_result - M_PI));
  }
  char outfile[1024];
  snprintf (outfile, 1024, "t8_compute_Pi__%s_x_%f_level_%i%s", shape_string, t8pie_compute_pi_x_minmax, level,
            use_fractional_area ? "_fractional" : "");
  // We need to remove the decimal point "." from the string and replace it, since
  // paraview interprets the "." as the end of the filename.
  char *decimal_point = strchr (outfile, '.');
  if (decimal_point[0] != '\0') {
    decimal_point[0] = 'p';
  }
  if (level < 15) {
    t8_forest_write_vtk_ext (forest_adapt, outfile, 1, 1, 1, 1, 0, 0, 0, 2, vtk_data);
  }
  T8_FREE (vtk_data[0].data);
  T8_FREE (vtk_data[1].data);
  t8_forest_unref (&forest_adapt);
  return Pi_result;
}
