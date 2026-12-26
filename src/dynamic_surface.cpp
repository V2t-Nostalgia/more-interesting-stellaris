// SPDX-License-Identifier: MPL-2.0
#include "mis/dynamic_surface.h"
#include "mis/engine_adapter.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <mutex>
#include <new>
#include <vector>

struct mis_surface {
    uint32_t width;
    uint32_t height;
    uint32_t stride;
    uint64_t generation = 0;
    uint64_t uploaded_generation = 0;
    void* attached_target = nullptr;
    const mis_surface_backend* backend = nullptr;
    mis_engine_texture* texture = nullptr;
    mis_engine_binding* binding = nullptr;
    std::vector<uint8_t> pixels;
    std::vector<uint8_t> front;
    uint64_t front_generation = 0;
    mutable std::mutex mutex;

    mis_surface(uint32_t surface_width, uint32_t surface_height,
                const mis_surface_backend* surface_backend)
        : width(surface_width),
          height(surface_height),
          stride(surface_width * 4U),
          backend(surface_backend),
          pixels(static_cast<size_t>(stride) * surface_height, 0U),
          front(surface_backend ? pixels.size() : 0U) {}
};

namespace {

bool valid_dimensions(uint32_t width, uint32_t height) {
    return width != 0U && height != 0U &&
           width <= std::numeric_limits<uint32_t>::max() / 4U &&
           static_cast<size_t>(width) * 4U * height <=
               std::numeric_limits<size_t>::max();
}

mis_status create_surface(
    uint32_t width,
    uint32_t height,
    const mis_surface_backend* backend,
    mis_surface** out_surface) {
    if (out_surface == nullptr || !valid_dimensions(width, height) ||
        (backend != nullptr && mis_surface_backend_validate(backend) != MIS_STATUS_OK)) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    try {
        *out_surface = new mis_surface(width, height, backend);
    } catch (const std::bad_alloc&) {
        *out_surface = nullptr;
        return MIS_STATUS_OUT_OF_MEMORY;
    }
    return MIS_STATUS_OK;
}

mis_status ensure_texture(mis_surface* surface) {
    const mis_surface_backend* backend = surface->backend;
    mis_engine_texture* texture = nullptr;
    {
        std::lock_guard lock(surface->mutex);
        texture = surface->texture;
    }
    if (texture != nullptr) {
        return MIS_STATUS_OK;
    }
    mis_engine_texture* created = nullptr;
    const mis_status status = backend->create_texture(
        backend->context, surface->width, surface->height, &created);
    if (status != MIS_STATUS_OK) {
        return status;
    }
    if (created == nullptr) {
        return MIS_STATUS_RESOURCE_ERROR;
    }
    {
        std::lock_guard lock(surface->mutex);
        surface->texture = created;
    }
    return MIS_STATUS_OK;
}

}  // namespace

extern "C" MIS_API mis_status mis_surface_create(
    uint32_t width,
    uint32_t height,
    mis_surface** out_surface) {
    if (out_surface != nullptr) {
        *out_surface = nullptr;
    }
    return create_surface(width, height, nullptr, out_surface);
}

extern "C" MIS_API mis_status mis_surface_create_backed(
    uint32_t width,
    uint32_t height,
    const mis_surface_backend* backend,
    mis_surface** out_surface) {
    if (out_surface != nullptr) {
        *out_surface = nullptr;
    }
    return create_surface(width, height, backend, out_surface);
}

extern "C" MIS_API mis_status mis_surface_update_rgba(
    mis_surface* surface,
    const mis_rgba_frame* frame) {
    if (surface == nullptr || frame == nullptr || frame->pixels == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    if (frame->width != surface->width || frame->height != surface->height ||
        frame->stride < surface->stride) {
        return MIS_STATUS_FRAME_MISMATCH;
    }

    std::lock_guard lock(surface->mutex);
    for (uint32_t row = 0; row < surface->height; ++row) {
        const auto* source = frame->pixels + static_cast<size_t>(row) * frame->stride;
        auto* destination = surface->pixels.data() + static_cast<size_t>(row) * surface->stride;
        std::memcpy(destination, source, surface->stride);
    }
    ++surface->generation;
    return MIS_STATUS_OK;
}

extern "C" MIS_API mis_status mis_surface_flush(
    mis_surface* surface,
    uint64_t* out_uploaded_generation) {
    if (out_uploaded_generation != nullptr) {
        *out_uploaded_generation = 0U;
    }
    if (surface == nullptr || surface->backend == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    const mis_status texture_status = ensure_texture(surface);
    if (texture_status != MIS_STATUS_OK) {
        return texture_status;
    }

    uint64_t generation;
    {
        std::lock_guard lock(surface->mutex);
        generation = surface->generation;
        if (generation == surface->uploaded_generation) {
            if (out_uploaded_generation != nullptr) {
                *out_uploaded_generation = generation;
            }
            return MIS_STATUS_OK;
        }
        // A failed upload keeps its frame in front until a newer one arrives.
        if (generation != surface->front_generation) {
            surface->front.swap(surface->pixels);
            surface->front_generation = generation;
        }
    }
    const mis_rgba_frame frame{surface->front.data(), surface->width,
                               surface->height, surface->stride};
    const mis_status status = surface->backend->upload_rgba(
        surface->backend->context, surface->texture, &frame);
    if (status != MIS_STATUS_OK) {
        return status;
    }
    {
        std::lock_guard lock(surface->mutex);
        surface->uploaded_generation = generation;
    }
    if (out_uploaded_generation != nullptr) {
        *out_uploaded_generation = generation;
    }
    return MIS_STATUS_OK;
}

extern "C" MIS_API mis_status mis_surface_attach(
    mis_surface* surface,
    void* interface_element) {
    if (surface == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    if (surface->backend == nullptr) {
        std::lock_guard lock(surface->mutex);
        surface->attached_target = interface_element;
        return MIS_STATUS_OK;
    }
    const mis_status flush_status = mis_surface_flush(surface, nullptr);
    if (flush_status != MIS_STATUS_OK) {
        return flush_status;
    }
    mis_surface_detach(surface);
    if (interface_element == nullptr) {
        return MIS_STATUS_OK;
    }
    mis_engine_texture* texture = nullptr;
    {
        std::lock_guard lock(surface->mutex);
        texture = surface->texture;
    }
    mis_engine_binding* binding = nullptr;
    const mis_status status = surface->backend->attach_target(
        surface->backend->context, texture, interface_element, &binding);
    if (status != MIS_STATUS_OK) {
        return status;
    }
    if (binding == nullptr) {
        return MIS_STATUS_RESOURCE_ERROR;
    }
    {
        std::lock_guard lock(surface->mutex);
        surface->attached_target = interface_element;
        surface->binding = binding;
    }
    return MIS_STATUS_OK;
}

extern "C" MIS_API mis_status mis_surface_detach(
    mis_surface* surface) {
    if (surface == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    if (surface->backend == nullptr) {
        std::lock_guard lock(surface->mutex);
        surface->attached_target = nullptr;
        return MIS_STATUS_OK;
    }
    mis_engine_binding* binding = nullptr;
    {
        std::lock_guard lock(surface->mutex);
        binding = surface->binding;
        surface->binding = nullptr;
        surface->attached_target = nullptr;
    }
    if (binding != nullptr) {
        surface->backend->detach_target(surface->backend->context, binding);
    }
    return MIS_STATUS_OK;
}

extern "C" MIS_API mis_status mis_surface_get_info(
    const mis_surface* surface,
    mis_surface_info* out_info) {
    if (surface == nullptr || out_info == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    std::lock_guard lock(surface->mutex);
    out_info->width = surface->width;
    out_info->height = surface->height;
    out_info->stride = surface->stride;
    out_info->generation = surface->generation;
    out_info->uploaded_generation = surface->uploaded_generation;
    out_info->attached_target = surface->attached_target;
    return MIS_STATUS_OK;
}

extern "C" MIS_API mis_status mis_surface_copy_rgba(
    const mis_surface* surface,
    uint8_t* destination,
    size_t destination_size) {
    if (surface == nullptr || destination == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    std::lock_guard lock(surface->mutex);
    if (destination_size < surface->pixels.size()) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    const auto& latest = surface->front_generation != 0U &&
                         surface->front_generation == surface->generation
                             ? surface->front : surface->pixels;
    std::copy(latest.begin(), latest.end(), destination);
    return MIS_STATUS_OK;
}

extern "C" MIS_API void mis_surface_release(mis_surface* surface) {
    if (surface == nullptr) {
        return;
    }
    if (surface->backend != nullptr) {
        mis_surface_detach(surface);
        mis_engine_texture* texture = nullptr;
        {
            std::lock_guard lock(surface->mutex);
            texture = surface->texture;
            surface->texture = nullptr;
        }
        if (texture != nullptr) {
            surface->backend->destroy_texture(surface->backend->context, texture);
        }
    }
    delete surface;
}
