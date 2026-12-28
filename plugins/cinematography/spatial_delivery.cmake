# SPDX-License-Identifier: MPL-2.0
# The borrow-enabled source validates fleet and ship subjects itself.
# Core rejects borrowed scopes for world_effect. The plugin guards its lifetime.
if(MIS_CAMERA_SPATIAL_BORROW)
    if(NOT "life" IN_LIST MIS_GROUPS OR NOT "refs" IN_LIST MIS_GROUPS OR NOT "script" IN_LIST MIS_GROUPS)
        message(FATAL_ERROR "Camera borrowing requires life, refs and script")
    endif()
    set(_camera_scope "planet country fleet ship")
else()
    set(_camera_scope "planet country")
endif()
# Trusted external delivery data alongside the plugin. No word names in core.
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/camera.dll.words" CONTENT
"effect mis_camera_stop ${_camera_scope}|
effect mis_camera_anchor ${_camera_scope}|
effect mis_camera_target ${_camera_scope}|
effect mis_camera_shot ${_camera_scope}|anchor:string target:string distance:float yaw:float pitch:float seconds:float
")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/camera.dll.words" DESTINATION mis/plugins COMPONENT Camera)
unset(_camera_scope)
