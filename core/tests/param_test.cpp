// SPDX-License-Identifier: MIT
#include "../param_check.h"
#include <cassert>
#include <vector>
#ifdef WITH_ITEMS
#include "../params.h"
using Row = mis::Param;
#else
struct Row {
    std::string key, value, location, op;
    unsigned token{};
    bool named{}, block{};
    std::vector<Row> children;
};
#endif

int main() {
    using namespace mis::param;
    assert(parse<int>(nullptr).status == Status::missing);
    assert(parse<int>("0") && parse<int>("0").value == 0);
    assert(parse<int>("-2147483648").value == (-2147483647-1));
    for (auto s : {"", " 1", "1 ", "0x10", "2.0", "2e0", "2147483648", "-2147483649"})
        assert(parse<int>(s).status == Status::invalid);
    assert(parse<double>("-1.25e2").value == -125);
    assert(parse<double>("0") && parse<double>("0").value == 0);
    for (auto s : {"", "nan", "inf", "1e400", "1e-999", "1.2x", "1,5"})
        assert(!parse<double>(s));
    assert(parse<bool>("no") && !parse<bool>("no").value);
    assert(parse<bool>("yes").value && !parse<bool>("false") && !parse<bool>("1"));
    assert(parse<std::string_view>("") && !parse<std::string_view>(nullptr));
    assert(number<int>(0.0) && number<int>(-2.0).value == -2);
    assert(!number<int>(0.25) && !number<int>(2147483648.0));
    assert(number<double>({}).status == Status::missing);
    assert(!number<double>(std::numeric_limits<double>::infinity()));
    std::vector<Row> rows{
        {"shot","","a:1","=",3,true,true,{{"t","bad","a:2","=",0,true,false,{}},
                                          {"t","0","a:3","=",0,true,false,{}}}},
        {"shot","","a:4","=",3,true,true,{}},
        {"queue","yes","a:5","=",0,true,false,{}}};
    std::vector<std::string> errors;
    auto report = [&](auto loc, auto text){ errors.emplace_back(loc + " " + text); };
    assert(ordered("draw","shot:block",rows,"a:0",report));
    assert(!ordered("draw","t:int",rows[0].children,"a:1",report));
    assert(!ordered("draw","t:int",rows[1].children,"a:4",report));
    assert(errors.size()==2 && errors[0]=="a:2 draw: invalid parameter t (expected int)" &&
           errors[1]=="a:4 draw: missing parameter t (expected int)");
    assert(!ordered("draw","shot:string",rows,"a:0",report));
    assert(!ordered("draw","queue:block",rows,"a:0",report));
    assert(errors.size()==5);
}
