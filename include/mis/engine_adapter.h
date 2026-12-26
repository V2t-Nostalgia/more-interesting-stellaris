// SPDX-License-Identifier: MIT
#pragma once

#include <stdint.h>

#include "mis/dynamic_surface.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * A build-specific adapter owns all Stellaris C++ objects and version data.
 * MIS only sees opaque presentation handles and a synchronous upload callback.
 */
typedef struct mis_engine_texture mis_engine_texture;
typedef struct mis_engine_binding mis_engine_binding;

typedef struct mis_surface_backend {
    uint32_t abi_version;
    uint32_t struct_size;
    void* context;

    mis_status (*create_texture)(
        void* context,
        uint32_t width,
        uint32_t height,
        mis_engine_texture** out_texture);

    mis_status (*upload_rgba)(
        void* context,
        mis_engine_texture* texture,
        const mis_rgba_frame* frame);

    mis_status (*attach_target)(
        void* context,
        mis_engine_texture* texture,
        void* interface_element,
        mis_engine_binding** out_binding);

    void (*detach_target)(
        void* context,
        mis_engine_binding* binding);

    void (*destroy_texture)(
        void* context,
        mis_engine_texture* texture);
} mis_surface_backend;

enum { MIS_SURFACE_BACKEND_ABI = 1U };

MIS_API mis_status mis_surface_backend_validate(
    const mis_surface_backend* backend);

#ifdef __cplusplus
}
#endif
