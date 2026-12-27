# SPDX-License-Identifier: MPL-2.0
# Trusted delivery input. Each row is an existing mis::Expected initializer.
function(expect_words dll rows)
    string(STRIP "${rows}" rows)
    if(NOT dll MATCHES "^[A-Za-z0-9_-]+[.]dll$" OR dll IN_LIST declared OR rows STREQUAL "")
        message(FATAL_ERROR "Invalid or duplicate delivery declaration: ${dll}")
    endif()
    list(APPEND declared "${dll}")
    set(declared "${declared}" PARENT_SCOPE)
    string(APPEND cases
        "    if (file.filename()==L\"${dll}\") {\n"
        "        static constexpr Expected batch[]={${rows}};\n"
        "        static_assert(std::size(batch)>0);\n"
        "        return batch;\n    }\n")
    set(cases "${cases}" PARENT_SCOPE)
endfunction()
set(declared "")
set(cases "")
if(TARGET hello)
    expect_words(hello.dll [=[
        {"mis_hello",false,2,"message:string"},
        {"mis_is_hello",true,2,"message:string"}
    ]=])
endif()
if(TARGET convoy)
    expect_words(convoy.dll [=[
        {"convoy_resupply",false,64,""}
    ]=])
endif()
if(MIS_MAILBOX)
    expect_words(notice.dll [=[
        {"mis28_local_notice",false,4,"point:string",false,true,true},
        {"m23_desc",false,4,"",true}
    ]=])
endif()
if(MIS_POSTTEXT)
    expect_words(posttext.dll [=[
        {"mis_refresh_text",false,4,"channel:string",false,true}
    ]=])
endif()
if(TARGET mis_camera_provider AND MIS_CINEMATOGRAPHY)
    include(plugins/cinematography/spatial_delivery.cmake)
elseif(TARGET mis_camera_provider)
    expect_words(camera.dll [=[
        {"mis_camera_push",false,2,"distance:int seconds:int",false,true},
        {"mis_camera_stern",false,2,"distance:int seconds:int",false,true},
        {"mis_camera_stop",false,2,"",false,true}
    ]=])
endif()
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/expected.inc" CONTENT "${cases}")
