// SPDX-License-Identifier: MIT
#include "members.h"
#include <cassert>
#include <cstdio>
int main() {
    using namespace helm;
    Members m;
    Seat a{7,4,0,2}, b{7,4,1,2}, c{7,4,2,2};
    assert(!m.add(a,3) && !m.add(b,3) && !m.add(c,3));
    assert(m.picking && m.choice.same(a));
    m.step(false); assert(m.choice.same(c));
    m.step(false); assert(m.choice.same(b));
    m.begin();
    assert(!m.add(c,3) && !m.add(b,3) && m.add(a,3));
    assert(!m.picking && m.choice.same(b));
    assert(!m.add(a,3));
    m.begin();
    assert(!m.add(a,2) && !m.add(a,2) && !m.add(c,2));
    assert(m.picking);
    m={}; assert(m.add(c,1));
    Seat dest{7,4,1,3};
    assert(!b.same(dest) && b.arrived(dest,3));
    assert(!b.arrived(dest,4) && !b.arrived(b,2));
    assert(!b.arrived({7,4,0x01000001,3},3));
    assert(!b.arrived({8,4,1,3},3) && !b.arrived({7,9,1,3},3));
    assert(!b.arrived({},3));
    Request r;
    r.begin(2); assert(!r.accept(3,b,dest,true));
    r.begin(3); assert(!r.accept(5,b,b,true));
    r.begin(5); assert(!r.accept(6,b,b,false));
    puts("PASS roster, reorder, duplicate, missing, single, arrival, local receipt");
}
