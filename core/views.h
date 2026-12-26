// SPDX-License-Identifier: MIT
#pragma once
#include "text/bind.h"
#include "media/provider.h"
namespace mis::planet_start {
struct Views { text::Direct direct; media::Provider surface; };
Views verified_views() noexcept;
}
