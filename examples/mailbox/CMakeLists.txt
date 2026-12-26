# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.20)
project(mis_mailbox LANGUAGES CXX)
find_path(MIS_INCLUDE mis/mis.h REQUIRED)
add_library(notice SHARED notice.cpp)
target_include_directories(notice PRIVATE "${MIS_INCLUDE}")
target_compile_features(notice PRIVATE cxx_std_20)
target_compile_options(notice PRIVATE /W4 /WX /utf-8 /EHsc)
target_link_libraries(notice PRIVATE bcrypt)
install(TARGETS notice RUNTIME DESTINATION mis/plugins)

