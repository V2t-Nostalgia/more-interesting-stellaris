// SPDX-License-Identifier: MPL-2.0
#include "mis/engine_adapter.h"

extern "C" MIS_API mis_status mis_surface_backend_validate(
    const mis_surface_backend* backend) {
    if (backend == nullptr || backend->abi_version != MIS_SURFACE_BACKEND_ABI ||
        backend->struct_size < sizeof(mis_surface_backend) ||
        backend->create_texture == nullptr || backend->upload_rgba == nullptr ||
        backend->attach_target == nullptr || backend->detach_target == nullptr ||
        backend->destroy_texture == nullptr) {
        return MIS_STATUS_INVALID_ARGUMENT;
    }
    return MIS_STATUS_OK;
}
