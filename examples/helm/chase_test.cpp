// SPDX-License-Identifier: MIT
#include "chase.h"
#include <cassert>
struct Lens {
    bool busy_ = false;
    int starts=0, stops=0;
    bool stern(int,float,float) {
        ++starts;
        if (busy_) return false;
        return busy_=true;
    }
    bool busy() const { return busy_; }
    void stop() { ++stops; busy_=false; }
};
int main() {
    Lens lens;
    helm::Chase chase;
    auto sample=[&](bool on){
        chase.sync(lens,on,1,125.f,.45f);
        chase.observe(lens);
    };
    sample(true); sample(true);
    assert(lens.starts==1);
    assert(chase.ease(3.f,100)==3.f);
    const float turn=chase.ease(-3.f,140);
    assert(turn>3.f && turn<3.14f);
    assert(chase.ease(-3.f,140)==turn);
    sample(false); sample(false);
    assert(lens.stops==1);
    lens.busy_=true;
    sample(true); sample(false);
    assert(lens.stops==1);
    lens.busy_=false;
    sample(true);
    assert(chase.ease(-1.f,300)==-1.f);
    lens.busy_=false;
    chase.observe(lens);
    lens.busy_=true;
    sample(true); sample(false);
    assert(lens.stops==1 && lens.starts==3);
}
