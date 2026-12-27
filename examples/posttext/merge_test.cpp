// SPDX-License-Identifier: MIT
#include "merge_controls.hpp"
#include <cstdlib>
#include <cstdio>
#include <vector>
using namespace mis::posttext;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"failed line %d\n",__LINE__); std::abort(); } } while(false)
int main(){
    std::string out;
    auto run=[&](std::vector<Declaration> v){return merge_controls(v,out);};
    CHECK(run({{"alpha","a=alpha.x\r\nb=alpha.x"},{"beta","c=beta.y\n"}}));
    CHECK(out=="a=alpha.x\nb=alpha.x\nc=beta.y\n");
    const auto saved=out;
    CHECK(!run({{"alpha","a=x"},{"beta","a=y"}}));
    CHECK(!run({{"alpha","a=x"},{"beta","b=x"}}));
    CHECK(!run({{"alpha","a=x"},{"alpha","b=y"}}));
    CHECK(!run({{"alpha","a=x\na=x"}}));
    CHECK(!run({{"","a=x"}}));
    CHECK(!run({}));
    for(auto bad:{"", "a=", "=v","a","a=v\n\n","a=x=y","a=A","a-=z","0123456789abcdef=x"})
        CHECK(!run({{"alpha",bad}}));
    CHECK(!run({{"alpha","a="+std::string(49,'x')}}));
    CHECK(!run({{"alpha",std::string("a=x\0x",5)}}));
    CHECK(out==saved);
    std::string rows;
    for(int i=0;i<32;i++)rows+="a"+std::to_string(i)+"=owner.key\n";
    CHECK(run({{"owner",rows}}));
    CHECK(!run({{"owner",rows},{"other","c=other.key"}}));
    CHECK(run({{"owner","a=owner.key"}}));
    CHECK(out=="a=owner.key\n");
    std::puts("PASS merge, syntax, per-owner channels, bounds, failure atomicity, removal");
}
