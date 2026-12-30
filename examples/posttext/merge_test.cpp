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
    CHECK(run({{"alpha","a=x"},{"beta","a=y\nb=x"}}));
    CHECK(out=="a=x\nb=x\n");
    const auto saved=out;
    CHECK(!run({{"alpha","a=x"},{"alpha","b=y"}}));
    CHECK(!run({{"","a=x"}}));
    CHECK(!run({}));
    for(auto bad:{"", "a=", "=v","a","a=x=y","a=A","a-=z"})
        CHECK(!run({{"alpha",bad}}));
    CHECK(!run({{"alpha",std::string("a=x\0x",5)}}));
    CHECK(out==saved);
    std::string rows;
    for(int i=0;i<100;i++)rows+="long_control_name_"+std::to_string(i)+"="+std::string(60,'x')+"\n";
    CHECK(run({{"owner","\xef\xbb\xbf # heading\n\nbad\n"+rows}}));
    CHECK(out==rows);
    std::puts("PASS merge, syntax, shared channels, long declarations, failure atomicity");
}
