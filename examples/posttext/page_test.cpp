// SPDX-License-Identifier: MIT
#include "page_text.hpp"
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"failed line %d\n",__LINE__); std::abort(); } } while(false)
int main() {
    mis::posttext::PageText page;
    std::array<bool,4> slots{true,false,true,false};
    const char* source[] = {nullptr,"unused","second","unused"};
    unsigned reads{}, writes{};
    auto read = [&](unsigned i){ CHECK(i==0 || i==2); ++reads; return source[i]; };
    auto write = [&](unsigned, const char*){ ++writes; return true; };
    auto step = [&]{ return page.update(1,slots,read,write); };
    CHECK(!step() && !reads && !page.begin(0));
    CHECK(page.begin(1) && !page.begin(1) && !page.retire(2));
    CHECK(step() && writes==1);
    source[0]="first";
    CHECK(step() && step() && writes==2);
    source[0]=""; source[2]=nullptr;
    CHECK(step() && writes==2);
    source[0]="first"; source[2]="second";
    CHECK(step() && writes==2);
    source[0]="changed";
    CHECK(!page.update(1,slots,read,[](unsigned,const char*){return false;}));
    CHECK(step() && writes==3);
    source[0]="again";
    try { page.update(1,slots,read,[](unsigned,const char*)->bool{throw std::runtime_error("write");}); CHECK(false); }
    catch(const std::runtime_error&) {}
    CHECK(page.update(1,slots,read,[&](unsigned i,const char*){
        CHECK(!step() && i==0); ++writes; return true;
    }));
    CHECK(page.retire(1) && !page.retire(1) && !page.begin(1));
    auto n=reads;
    CHECK(!step() && reads==n && page.begin(2) && !step());
    CHECK(!page.update(2,std::array<bool,33>{},read,write));
    CHECK(page.update(2,slots,read,write) && writes==6);
    CHECK(!page.update(2,slots,[&](unsigned){ CHECK(page.retire(2)); return "late"; },write));
    CHECK(writes==6 && page.begin(3));
    CHECK(!page.update(3,slots,read,[&](unsigned,const char*){
        ++writes; CHECK(page.retire(3) && !page.begin(3)); return true;
    }));
    CHECK(writes==7 && !page.update(3,slots,read,write));
    CHECK(page.begin(4) && page.begin(5));
    CHECK(page.update(4,slots,read,write) && writes==9);
    CHECK(page.update(5,slots,read,write) && writes==11);
    CHECK(page.update(4,slots,read,write) && writes==11);
    CHECK(page.retire(4) && !page.update(4,slots,read,write));
    source[2]="third";
    CHECK(page.update(5,slots,read,write) && writes==12 && page.retire(5));
    std::puts("PASS simultaneous pages, independent caches and retirement");
    std::puts("PASS per-slot late, unchanged, empty, failed write, throw, reentry, retire during read/write, next page");
}

