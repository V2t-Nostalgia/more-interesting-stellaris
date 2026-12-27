// SPDX-License-Identifier: MIT
#pragma once
namespace helm {
// Simulation only. Nearest of 72 fixed directions. Inputs are unit-vector
// components in hundred-thousandths. Lower index wins exact ties.
inline int sector(long long x, long long y) {
    if (x < -110000 || x > 110000 || y < -110000 || y > 110000 ||
        x*x+y*y < 9000000000LL || x*x+y*y > 11000000000LL) return -1;
    constexpr int c[] = {
        100000,99619,98481,96593,93969,90631,86603,81915,76604,
        70711,64279,57358,50000,42262,34202,25882,17365,8716,
        0,-8716,-17365,-25882,-34202,-42262,-50000,-57358,-64279,
        -70711,-76604,-81915,-86603,-90631,-93969,-96593,-98481,-99619,
        -100000,-99619,-98481,-96593,-93969,-90631,-86603,-81915,-76604,
        -70711,-64279,-57358,-50000,-42262,-34202,-25882,-17365,-8716,
        0,8716,17365,25882,34202,42262,50000,57358,64279,
        70711,76604,81915,86603,90631,93969,96593,98481,99619};
    long long best=0;
    int result=-1;
    for (int i=0;i<72;++i) {
        const auto dot=x*c[i]+y*c[(i+54)%72];
        if (dot>best) { best=dot; result=i; }
    }
    return result;
}
}
