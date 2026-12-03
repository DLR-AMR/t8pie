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

# The t8pie library with the pi approximation.
add_library( t8pie t8pie_compute_pi.cxx )

# t8code headers are part of t8pie's public header, hence PUBLIC.
target_link_libraries( t8pie PUBLIC T8CODE::T8 )

target_include_directories( t8pie PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

install( FILES t8pie_compute_pi.hxx TYPE INCLUDE )
install( TARGETS t8pie LIBRARY ARCHIVE )
