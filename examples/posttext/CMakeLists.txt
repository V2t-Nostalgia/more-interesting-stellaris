# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.20)
project(mis_controls LANGUAGES CXX)
find_path(MIS_INCLUDE mis/mis.h REQUIRED)
add_library(posttext SHARED posttext.cpp)
target_include_directories(posttext PRIVATE "${MIS_INCLUDE}")
target_compile_features(posttext PRIVATE cxx_std_20)
target_compile_options(posttext PRIVATE /W4 /WX /utf-8 /EHsc)
target_link_libraries(posttext PRIVATE bcrypt)
install(TARGETS posttext RUNTIME DESTINATION mis/plugins)
install(FILES posttext.dll.words DESTINATION mis/plugins)


option(MIS_PAGE_TEST "Build the standalone page update checks" OFF)
if(MIS_PAGE_TEST)
    add_executable(page_test page_test.cpp)
    target_compile_features(page_test PRIVATE cxx_std_20)
    target_compile_options(page_test PRIVATE /W4 /WX /utf-8 /EHsc)
endif()
