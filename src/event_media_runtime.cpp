// SPDX-License-Identifier: MPL-2.0
#include "mis/event_media_runtime.h"

#include <memory>
#include <new>
#include <string>

struct mis_event_media_session {
    const mis_surface_backend* backend;
    mis_surface* surface;
    std::string picture_key;
    std::string resource_path;
    uint8_t loop;
};

extern "C" MIS_API mis_status mis_event_media_session_create(
    const mis_surface_backend* backend,
    void* interface_element,
    const mis_event_media_entry* entry,
    uint32_t width,
    uint32_t height,
    mis_event_media_session** out_session) {
    if (out_session != nullptr) {
        *out_session = nullptr;
    }
    if (mis_surface_backend_validate(backend) != MIS_STATUS_OK ||
        interface_element == nullptr || entry == nullptr || entry->picture_key == nullptr ||
        entry->resource_path == nullptr || out_session == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }

    try {
        auto session = std::make_unique<mis_event_media_session>();
        session->backend = backend;
        session->surface = nullptr;
        session->picture_key = entry->picture_key;
        session->resource_path = entry->resource_path;
        session->loop = entry->loop;

        mis_status status = mis_surface_create_backed(
            width, height, backend, &session->surface);
        if (status != MIS_STATUS_OK) {
            return status;
        }
        status = mis_surface_attach(session->surface, interface_element);
        if (status != MIS_STATUS_OK) {
            mis_surface_release(session->surface);
            return status;
        }
        *out_session = session.release();
        return MIS_STATUS_OK;
    } catch (const std::bad_alloc&) {
        return MIS_STATUS_OUT_OF_MEMORY;
    }
}

extern "C" MIS_API mis_status mis_event_media_session_update_rgba(
    mis_event_media_session* session,
    const mis_rgba_frame* frame) {
    if (session == nullptr || frame == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    return mis_surface_update_rgba(session->surface, frame);
}

extern "C" MIS_API mis_status mis_event_media_session_flush(
    mis_event_media_session* session) {
    if (session == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    return mis_surface_flush(session->surface, nullptr);
}

extern "C" MIS_API mis_status mis_event_media_session_get_info(
    const mis_event_media_session* session,
    mis_event_media_session_info* out_info) {
    if (session == nullptr || out_info == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    mis_surface_info surface_info{};
    const mis_status status = mis_surface_get_info(session->surface, &surface_info);
    if (status != MIS_STATUS_OK) {
        return status;
    }
    out_info->picture_key = session->picture_key.c_str();
    out_info->resource_path = session->resource_path.c_str();
    out_info->loop = session->loop;
    out_info->width = surface_info.width;
    out_info->height = surface_info.height;
    out_info->frame_generation = surface_info.generation;
    out_info->uploaded_generation = surface_info.uploaded_generation;
    return MIS_STATUS_OK;
}

extern "C" MIS_API void mis_event_media_session_release(
    mis_event_media_session* session) {
    if (session == nullptr) {
        return;
    }
    mis_surface_release(session->surface);
    delete session;
}
