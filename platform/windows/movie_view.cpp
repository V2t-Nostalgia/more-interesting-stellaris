// SPDX-License-Identifier: MPL-2.0
#include "plugins/cinematography/shared_view.h"
extern "C" __declspec(dllimport) void* mis_private_viewer() noexcept;
namespace camera::spatial::native {
Viewer& viewer() noexcept { return *static_cast<Viewer*>(mis_private_viewer()); }
}
