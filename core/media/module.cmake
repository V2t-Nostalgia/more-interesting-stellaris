# SPDX-License-Identifier: MPL-2.0
# Include after host_objects, mis_surface and mis_core in the slice root.
# Keep T-440 internal when linking it into the DLL. No SDK changes.
set(_media_inc "${CMAKE_CURRENT_BINARY_DIR}/private_media")
file(MAKE_DIRECTORY "${_media_inc}/mis")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/include/mis/dynamic_surface.h" _surface_header)
string(REPLACE "__declspec(dllexport)" "" _surface_header "${_surface_header}")
file(WRITE "${_media_inc}/mis/dynamic_surface.h" "${_surface_header}")
target_include_directories(mis_surface BEFORE PRIVATE "${_media_inc}")
target_sources(host_objects PRIVATE "${CMAKE_CURRENT_LIST_DIR}/media.cpp")
target_include_directories(host_objects PRIVATE "${_media_inc}" "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(mis_core PRIVATE mis_surface)
