#  This file is part of t8pie.
#
#  Copyright (C) 2025 the developers
#
#  t8pie is free software; you can redistribute it and/or modify
#  it under the terms of the GNU General Public License as published by
#  the Free Software Foundation; either version 3 of the License, or
#  (at your option) any later version.
#
#  t8pie is distributed in the hope that it will be useful,
#  but WITHOUT ANY WARRANTY; without even the implied warranty of
#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#  GNU General Public License for more details.
#
#  You should have received a copy of the GNU General Public License
#  along with t8pie; if not, write to the Free Software Foundation, Inc.,
#  51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.

# googletest-mpi is declared in the top-level CMakeLists.txt. If t8code was fetched,
# it is already available and this call does nothing.
FetchContent_MakeAvailable( googletest )

# We need mpiexec to run the tests in parallel.
find_package( MPI COMPONENTS C REQUIRED )
set( T8PIE_TEST_NUM_PROCESSES 4 CACHE STRING "Number of MPI processes used to run the tests" )

# Add a C++ test executable built from the given sources and t8pie_gtest_main.cxx
# and register it with CTest. It is run with T8PIE_TEST_NUM_PROCESSES MPI processes.
# Usage: add_t8pie_cpp_test( NAME <name> SOURCES <source files> )
function( add_t8pie_cpp_test )
  cmake_parse_arguments( ADD_T8PIE_CPP_TEST "" "NAME" "SOURCES" ${ARGN} )

  add_executable( ${ADD_T8PIE_CPP_TEST_NAME} ${ADD_T8PIE_CPP_TEST_SOURCES} t8pie_gtest_main.cxx )
  target_link_libraries( ${ADD_T8PIE_CPP_TEST_NAME} PRIVATE t8pie T8CODE::T8 gtest )

  add_test( NAME ${ADD_T8PIE_CPP_TEST_NAME}
            COMMAND ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} ${T8PIE_TEST_NUM_PROCESSES}
                    ${MPIEXEC_PREFLAGS} $<TARGET_FILE:${ADD_T8PIE_CPP_TEST_NAME}> ${MPIEXEC_POSTFLAGS} )
endfunction()

add_t8pie_cpp_test( NAME t8pie_gtest_compute_pi  SOURCES t8pie_gtest_compute_pi.cxx )
add_t8pie_cpp_test( NAME t8pie_gtest_vtk_linkage SOURCES t8pie_gtest_vtk_linkage.cxx )
