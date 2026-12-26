// SPDX-License-Identifier: MIT
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "mis/dynamic_surface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*mis_resource_path_callback)(const char* path, void* user_data);

typedef mis_status (*mis_resource_enumerate_fn)(
    void* context,
    const char* directory,
    mis_resource_path_callback callback,
    void* user_data);

typedef mis_status (*mis_resource_read_fn)(
    void* context,
    const char* path,
    const uint8_t** data,
    size_t* size,
    void** allocation);

typedef void (*mis_resource_release_fn)(
    void* context,
    void* allocation);

typedef struct mis_resource_provider {
    uint32_t abi_version;
    uint32_t struct_size;
    void* context;
    mis_resource_enumerate_fn enumerate;
    mis_resource_read_fn read;
    mis_resource_release_fn release;
} mis_resource_provider;

typedef struct mis_event_media_error {
    mis_status status;
    char message[512];
} mis_event_media_error;

typedef struct mis_event_media_entry {
    const char* picture_key;
    const char* resource_path;
    uint8_t loop;
    const char* source_file;
    uint32_t source_line;
} mis_event_media_entry;

typedef struct mis_event_media_catalog mis_event_media_catalog;

MIS_API mis_status mis_event_media_scan(
    const mis_resource_provider* provider,
    const char* directory,
    mis_event_media_catalog** out_catalog,
    mis_event_media_error* out_error);

MIS_API size_t mis_event_media_count(
    const mis_event_media_catalog* catalog);

MIS_API mis_status mis_event_media_get(
    const mis_event_media_catalog* catalog,
    size_t index,
    mis_event_media_entry* out_entry);

MIS_API void mis_event_media_release(
    mis_event_media_catalog* catalog);

#ifdef __cplusplus
}
#endif
