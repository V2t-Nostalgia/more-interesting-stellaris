# SPDX-License-Identifier: MPL-2.0
# The borrow-enabled source validates fleet and ship subjects itself.
# Core rejects borrowed scopes for world_effect. The plugin guards its lifetime.
if(MIS_CAMERA_SPATIAL_BORROW)
    if(NOT "life" IN_LIST MIS_GROUPS OR NOT "refs" IN_LIST MIS_GROUPS OR NOT "script" IN_LIST MIS_GROUPS)
        message(FATAL_ERROR "Camera borrowing requires life, refs and script")
    endif()
    set(_camera_scope "78")
else()
    set(_camera_scope "6")
endif()
# Trusted external delivery data alongside the plugin. No word names in core.
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/camera.words" CONTENT
"${_camera_scope}
mis_camera_stop
mis_camera_anchor
mis_camera_target
mis_camera_shot anchor:string target:string distance:float yaw:float pitch:float seconds:float
")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/camera.words" DESTINATION mis/plugins COMPONENT Camera)
unset(_camera_scope)
