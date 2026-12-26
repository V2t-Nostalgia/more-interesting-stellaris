// SPDX-License-Identifier: MIT
#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#define MIS_API __declspec(dllexport)
#else
#define MIS_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mis_surface mis_surface;
typedef struct mis_surface_backend mis_surface_backend;
typedef struct mis_engine_texture mis_engine_texture;

typedef enum mis_status {
    MIS_STATUS_OK = 0,
    MIS_STATUS_INVALID_ARGUMENT = 1,
    MIS_STATUS_OUT_OF_MEMORY = 2,
    MIS_STATUS_FRAME_MISMATCH = 3,
    MIS_STATUS_RESOURCE_ERROR = 4,
    MIS_STATUS_PARSE_ERROR = 5
} mis_status;

typedef struct mis_rgba_frame {
    const uint8_t* pixels;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
} mis_rgba_frame;

typedef struct mis_surface_info {
    uint32_t width;
    uint32_t height;
    uint32_t stride;
    uint64_t generation;
    uint64_t uploaded_generation;
    void* attached_target;
} mis_surface_info;

MIS_API mis_status mis_surface_create(
    uint32_t width,
    uint32_t height,
    mis_surface** out_surface);

MIS_API mis_status mis_surface_update_rgba(
    mis_surface* surface,
    const mis_rgba_frame* frame);

/* Called by the build-specific adapter on its render-thread boundary. */
MIS_API mis_status mis_surface_create_backed(
    uint32_t width,
    uint32_t height,
    const mis_surface_backend* backend,
    mis_surface** out_surface);

/* Flush and binding operations run serially on one render thread. The backend
   consumes the frame before returning. Writers may update during upload. */
MIS_API mis_status mis_surface_flush(
    mis_surface* surface,
    uint64_t* out_uploaded_generation);

MIS_API mis_status mis_surface_detach(
    mis_surface* surface);

MIS_API mis_status mis_surface_attach(
    mis_surface* surface,
    void* interface_element);

MIS_API mis_status mis_surface_get_info(
    const mis_surface* surface,
    mis_surface_info* out_info);

MIS_API mis_status mis_surface_copy_rgba(
    const mis_surface* surface,
    uint8_t* destination,
    size_t destination_size);

MIS_API void mis_surface_release(mis_surface* surface);

#ifdef __cplusplus
}
#endif
