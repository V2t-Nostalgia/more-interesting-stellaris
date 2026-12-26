// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

#include "mis/dynamic_surface.h"
#include "mis/engine_adapter.h"
#include "mis/event_media.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mis_event_media_session mis_event_media_session;

typedef struct mis_event_media_session_info {
    const char* picture_key;
    const char* resource_path;
    uint8_t loop;
    uint32_t width;
    uint32_t height;
    uint64_t frame_generation;
    uint64_t uploaded_generation;
} mis_event_media_session_info;

/* interface_element is resolved by the media plugin's build-specific code. */
MIS_API mis_status mis_event_media_session_create(
    const mis_surface_backend* backend,
    void* interface_element,
    const mis_event_media_entry* entry,
    uint32_t width,
    uint32_t height,
    mis_event_media_session** out_session);

/* Decoder thread entry point. It only writes the CPU surface. */
MIS_API mis_status mis_event_media_session_update_rgba(
    mis_event_media_session* session,
    const mis_rgba_frame* frame);

/* Render-thread entry point. It may call the backend upload callback. */
MIS_API mis_status mis_event_media_session_flush(
    mis_event_media_session* session);

MIS_API mis_status mis_event_media_session_get_info(
    const mis_event_media_session* session,
    mis_event_media_session_info* out_info);

MIS_API void mis_event_media_session_release(
    mis_event_media_session* session);

#ifdef __cplusplus
}
#endif
