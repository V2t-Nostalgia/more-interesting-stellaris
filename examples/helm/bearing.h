// SPDX-License-Identifier: MIT
#pragma once
namespace helm {
// Simulation only. Nearest of 24 fixed directions. Inputs are unit-vector
// components in hundred-thousandths. Lower index wins exact ties.
inline int sector(long long x, long long y) {
    if (x < -110000 || x > 110000 || y < -110000 || y > 110000 ||
        x*x+y*y < 9000000000LL || x*x+y*y > 11000000000LL) return -1;
    constexpr int c[] = {100000,96593,86603,70711,50000,25882,0,-25882,
        -50000,-70711,-86603,-96593,-100000,-96593,-86603,-70711,-50000,
        -25882,0,25882,50000,70711,86603,96593};
    long long best=0;
    int result=-1;
    for (int i=0;i<24;++i) {
        const auto dot=x*c[i]+y*c[(i+18)%24];
        if (dot>best) { best=dot; result=i; }
    }
    return result;
}
}
