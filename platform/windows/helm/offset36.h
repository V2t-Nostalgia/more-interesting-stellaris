// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cmath>
namespace helm {
struct Offset { long long x,y; };
inline Offset offset36(int sector) {
 const double angle=sector*(3.14159265358979323846/36.);
 return {std::llround(3600000.*std::cos(angle)),std::llround(3600000.*std::sin(angle))};
}
}
