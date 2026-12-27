# SPDX-License-Identifier: MPL-2.0
set(MIS_GROUPS "" CACHE STRING "Semicolon separated frozen group names")
set(known life files refs script text media)
foreach(name IN LISTS MIS_GROUPS)
    if(NOT name IN_LIST known)
        message(FATAL_ERROR "Unknown service group: ${name}")
    endif()
endforeach()
if(NOT "life" IN_LIST MIS_GROUPS)
    target_compile_definitions(host_objects PRIVATE MIS_NO_LIFE)
endif()
set(headers "")
set(bindings "")
foreach(name IN LISTS known)
    if(name IN_LIST MIS_GROUPS)
        set(dir "${CMAKE_CURRENT_LIST_DIR}/${name}")
        if(NOT EXISTS "${dir}/bind.h" OR NOT EXISTS "${dir}/module.cmake")
            message(FATAL_ERROR "Missing frozen group: ${name}")
        endif()
        target_compile_definitions(host_objects PRIVATE MIS_WITH_${name})
        include("${dir}/module.cmake")
        string(APPEND headers "#include \"${name}/bind.h\"\n")
        string(APPEND bindings "    g.${name} = &mis::${name}::bind;\n")
    endif()
endforeach()
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/groups.inc" CONTENT
"${headers}namespace mis::services {
static Groups selected() {
    Groups g{};
${bindings}    return g;
}
}
")
target_include_directories(host_objects PRIVATE "${CMAKE_CURRENT_LIST_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
target_sources(host_objects PRIVATE "${CMAKE_CURRENT_LIST_DIR}/services.cpp")
install(TARGETS mis_core RUNTIME DESTINATION bin COMPONENT Host)
if(TARGET hello)
    install(TARGETS hello RUNTIME DESTINATION mis/plugins COMPONENT Hello)
    install(DIRECTORY examples/hello/mod/ DESTINATION examples/hello/mod COMPONENT Hello)
endif()
