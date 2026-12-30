// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "plugins/cinematography/shared_view.h"
// Include only once in the reviewed private provider, never in a plugin.
extern "C" __declspec(dllexport) void* mis_private_viewer() noexcept {
 static camera::spatial::native::Viewer one;
 return &one;
}
