#  This file is part of t8pie.
#
#  Copyright (C) 2026 the developers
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

# t8code itself requires CMake 3.19.
cmake_minimum_required( VERSION 3.19 )

project(
  T8PIE
  DESCRIPTION "Approximate pi with an adaptive mesh using t8code."
  LANGUAGES C CXX
  VERSION "1.0.0"
)

include( CTest )
include( FetchContent )
include( GNUInstallDirs )

option( T8PIE_BUILD_TESTS "Build the t8pie tests" ON )
option( T8PIE_USE_SYSTEM_T8CODE "Use an installed t8code (find_package) instead of fetching it" OFF )
set( T8PIE_T8CODE_GIT_REPOSITORY "https://github.com/DLR-AMR/t8code.git" CACHE STRING "Git repository from which t8code is fetched" )
set( T8PIE_T8CODE_GIT_TAG "v4.0.0-26.12" CACHE STRING "Git tag, branch or commit of t8code to fetch" )

set( CMAKE_CXX_STANDARD 20 )
set( CMAKE_CXX_STANDARD_REQUIRED ON )

# Set a default build type if none was specified.
if( NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES )
  message( STATUS "Setting build type to 'Release' as none was specified." )
  set( CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the type of build." FORCE )
endif()

# The tests use googletest-mpi. A fetched t8code fetches it as well. We declare it before
# t8code (FetchContent uses the first declaration of a name), so that t8code and t8pie
# share one gtest target. Keep repository and commit in sync with t8code's cmake/thirdparty.json.
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/DLR-SC/googletest_mpi.git
  GIT_TAG        fd961ee4e57c0c58588a978d490cc43ba909dea9
)

if( T8PIE_USE_SYSTEM_T8CODE )
  # To add search paths use -DT8CODE_DIR=PATH -DP4EST_DIR=PATH -DSC_DIR=PATH.
  find_package( T8CODE REQUIRED )
else()
  # We only need the t8code library, not its tests, examples, tutorials and benchmarks.
  set( T8CODE_BUILD_TESTS OFF CACHE BOOL "" )
  set( T8CODE_BUILD_EXAMPLES OFF CACHE BOOL "" )
  set( T8CODE_BUILD_TUTORIALS OFF CACHE BOOL "" )
  set( T8CODE_BUILD_BENCHMARKS OFF CACHE BOOL "" )

  FetchContent_Declare(
    t8code
    GIT_REPOSITORY ${T8PIE_T8CODE_GIT_REPOSITORY}
    GIT_TAG        ${T8PIE_T8CODE_GIT_TAG}
  )
  FetchContent_MakeAvailable( t8code )
endif()

# If t8code uses VTK, t8pie uses it as well.
if( T8CODE_ENABLE_VTK )
  message( STATUS "t8code links against VTK, enabling VTK in t8pie." )
  # t8code links VTK publicly, so we only need the version for our own macros.
  find_package( VTK REQUIRED )
  set( T8PIE_VTK_VERSION_USED "${VTK_VERSION_MAJOR}.${VTK_VERSION_MINOR}" )
  if( DEFINED T8CODE_VTK_VERSION_USED AND NOT T8CODE_VTK_VERSION_USED STREQUAL T8PIE_VTK_VERSION_USED )
    message( FATAL_ERROR "VTK version mismatch. t8code uses ${T8CODE_VTK_VERSION_USED} and t8pie uses ${T8PIE_VTK_VERSION_USED}." )
  endif()
  add_compile_definitions( T8PIE_ENABLE_VTK=1 T8PIE_VTK_VERSION_USED="${T8PIE_VTK_VERSION_USED}" )
endif()

add_subdirectory( src )

# The pi approximation example (from t8code PR #1800).
add_executable( t8pie_compute_pi t8pie_main.cxx )
target_link_libraries( t8pie_compute_pi PRIVATE t8pie T8CODE::T8 )
# Make the project version available to the executable, which prints it at startup.
target_compile_definitions( t8pie_compute_pi PRIVATE T8PIE_VERSION="${PROJECT_VERSION}" )
install( TARGETS t8pie_compute_pi RUNTIME )

if( BUILD_TESTING AND T8PIE_BUILD_TESTS )
  add_subdirectory( test )
endif()
