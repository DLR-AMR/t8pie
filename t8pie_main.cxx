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

/* This file is taken from the t8code pull request https://github.com/DLR-AMR/t8code/pull/1800
 * (commit 09a1b3238b719cb093dc60e97b4aa5f777e4163b) by its original author and adapted
 * to t8code v4 and to be built as a standalone project. */

#include <t8pie_compute_pi.hxx>
#include <sc_options.h>

int
main (int argc, char **argv)
{
  int mpiret;
  sc_options_t *opt;
  char usage[BUFSIZ];
  char help[BUFSIZ];
  int level;
  int helpme;
  int use_fractional_area;
  int use_richardson;

  /* brief help message */
  snprintf (usage, BUFSIZ,
            "\t%s <OPTIONS>\n\t%s -h\t"
            "for a brief overview of all options.",
            basename (argv[0]), basename (argv[0]));

  /* long help message */
  const int sreturn
    = snprintf (help, BUFSIZ,
                "Approximate pi using an adaptive mesh by refining along a circle embedded in a square domain.\n"
                "Usage: %s\n",
                usage);

  if (sreturn >= BUFSIZ) {
    /* The help message was truncated */
    /* Note: gcc >= 7.1 prints a warning if we
     * do not check the return value of snprintf. */
    t8_debugf ("Warning: Truncated help message to '%s'\n", help);
  }

  mpiret = sc_MPI_Init (&argc, &argv);
  SC_CHECK_MPI (mpiret);

  sc_init (sc_MPI_COMM_WORLD, 1, 1, NULL, SC_LP_ESSENTIAL);
  t8_init (SC_LP_DEFAULT);

  /* initialize command line argument parser */
  opt = sc_options_new (argv[0]);
  sc_options_add_switch (opt, 'h', "help", &helpme, "Display a short help message.");
  sc_options_add_int (
    opt, 'l', "level", &level, 4,
    "The adaptive refinement level of the mesh. Larger values lead to better approximations of Pi. Default: 4");
  sc_options_add_switch (opt, 'f', "fractional", &use_fractional_area,
                         "Count the part of each element inside the circle instead of deciding by the midpoint.");
  sc_options_add_switch (opt, 'r', "richardson", &use_richardson,
                         "Richardson extrapolation of the results at level - 1 and level. Requires --fractional.");
  const int parsed = sc_options_parse (t8_get_package_id (), SC_LP_ERROR, opt, argc, argv);
  if (helpme) {
    /* display help message and usage */
    t8_global_productionf ("%s\n", help);
    sc_options_print_usage (t8_get_package_id (), SC_LP_ERROR, opt, NULL);
  }
  else if (parsed >= 0 && (!use_richardson || (use_fractional_area && level >= 1))) {
    t8_approximate_Pi_by_embedding (level, use_fractional_area, use_richardson);
  }
  else if (parsed >= 0) {
    /* Only reached for an invalid use of --richardson */
    t8_global_productionf ("\n\t ERROR: --richardson requires --fractional and a level of at least 1.\n\n");
    sc_options_print_usage (t8_get_package_id (), SC_LP_ERROR, opt, NULL);
  }
  else {
    /* wrong usage */
    t8_global_productionf ("\n\t ERROR: Wrong usage.\n\n");
    sc_options_print_usage (t8_get_package_id (), SC_LP_ERROR, opt, NULL);
  }

  sc_options_destroy (opt);
  sc_finalize ();

  mpiret = sc_MPI_Finalize ();
  SC_CHECK_MPI (mpiret);

  return 0;
}
