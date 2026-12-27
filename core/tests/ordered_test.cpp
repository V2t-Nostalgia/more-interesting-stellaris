// SPDX-License-Identifier: MPL-2.0
#include "item_at.h"
#include <cassert>
#include <cstring>
#include <map>
#include <utility>
#include <initializer_list>
using namespace mis;
using Slot=void*;
struct Object{};
struct Instance{Arguments args;};
std::map<Object*,Instance> instances;
struct String {
    const char* data() const{return "test:1";}
    size_t length=6;
};
struct {
 size_t reader_key=72,reader_value=648;
 void location(void*,String*){}
 void string_drop(String*){}
} engine;
#include "ordered.inc"
struct Token{unsigned id; const char* s;};
struct Lexer {
    Slot* slots;
    unsigned char pad[16]{};
    unsigned id{};
    unsigned char gap[12]{};
    const char* text{};
    const Token *now,*end;
    static int next(void* x){
        auto& l=*static_cast<Lexer*>(x);
        if(l.now==l.end)return 0;
        l.id=l.now->id;l.text=l.now++->s;
        return 1;
    }
};
static_assert(offsetof(Lexer,id)==24 && offsetof(Lexer,text)==40);
bool run(Params& out,std::initializer_list<Token> stream){
    Slot methods[]={nullptr,reinterpret_cast<Slot>(Lexer::next)};
    Lexer l{methods}; l.now=stream.begin();l.end=stream.end();
    struct {unsigned char pad[48];Lexer* l;} r{{},&l};
    return children(&r,out) && l.now==l.end;
}
int main(){
    Arguments a;
    auto& v=a.items;
    Token open{3,"{"},close{4,"}"},eq{1,"="},a1{7,"a"},b{7,"b"};
    assert(run(v,{a1,eq,open,a1,b,a1,close,b,eq,open,close,a1,eq,open,open,b,close,close,close}));
    assert(v.size()==3 && v[0].key=="a" && v[2].key=="a");
    assert(v[1].children.empty() && v[1].block);
    mis_call c{{},a};
    mis_item p{},q{};
    assert(!item_at(nullptr,nullptr,0,&p) && !item_at(&c,nullptr,0,nullptr));
    assert(!item_at(&c,nullptr,3,&p) && item_at(&c,nullptr,0,&p) && !p.value);
    assert(item_at(&c,p.node,1,&q)&&!q.key&&!strcmp(q.value,"b"));
    assert(!item_at(&c,q.node,0,&p));
    assert(v[2].children[0].children[0].value=="b");
    Params bad;
    assert(!run(bad,{a1,eq,close}));
    assert(!run(bad,{open,close}));
    assert(!run(bad,{eq,b,close}));
    assert(!run(bad,{{19,nullptr}}));
    assert(!run(bad,{a1,eq,eq,b,close}));
    puts("PASS ordered, empty, anonymous, repeated, end, malformed");
}
