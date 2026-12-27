# SPDX-License-Identifier: MIT
if(MIS_CINEMATOGRAPHY)
    add_subdirectory(../cinematography studio)
elseif(TARGET mis_camera_provider)
    add_library(camera SHARED plugin.cpp)
    target_compile_features(camera PRIVATE cxx_std_20)
    target_link_libraries(camera PRIVATE mis_sdk mis_camera_provider)
    install(TARGETS camera RUNTIME DESTINATION mis/plugins COMPONENT Camera)
endif()
