// SPDX-License-Identifier: MPL-2.0
// Inside mis::anonymous, after String. This adapter uses the verified reader
// layout of the private host. No lexer storage escapes the current token.
template<class T> T field_at(const void* p, size_t offset) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(p)+offset, sizeof v);
    return v;
}
std::string source_line(void* reader) {
    String s{};
    engine.location(reader,&s);
    std::string line(s.data(),s.length);
    engine.string_drop(&s);
    return line;
}
bool children(void* reader, Params& out) {
    auto lexer = field_at<void*>(reader,engine.reader_key-24);
    auto next = reinterpret_cast<int(*)(void*)>(field_at<Slot*>(lexer,0)[1]);
    std::vector<Params*> stack{&out};
    bool candidate=false, assigned=false;
    while (!stack.empty()) {
        if (!next(lexer)) return false;
        const auto id = field_at<uint32_t>(lexer,24);
        const auto text = field_at<const char*>(lexer,40);
        if (id==19) return false;
        auto& row=*stack.back();
        if (id==4) {
            if (assigned) return false;
            stack.pop_back();
            candidate=false;
            continue;
        }
        if (id==1 || id==0x3cb || id==0x3cc || id==0x1d3 || id==0x1d4 || id==0x427) {
            if (!candidate || !text) return false;
            auto& p=row.back();
            p.key=std::move(p.value);
            p.named=true;
            p.op=text;
            assigned=true;
            candidate=false;
            continue;
        }
        auto& p=assigned ? row.back() : row.emplace_back();
        if (!assigned) p.location=source_line(reader);
        p.token=id;
        p.block=id==3;
        if (p.block) stack.push_back(&p.children);
        else if (text) p.value=text;
        else return false;
        candidate=!assigned && !p.block;
        assigned=false;
    }
    return true;
}
bool pair(Object* self, void* reader, uint32_t, uint64_t) {
    auto& a=instances.at(self).args;
    const auto k=engine.reader_key, v=engine.reader_value;
    auto key=field_at<const char*>(reader,k);
    auto value=field_at<const char*>(reader,v);
    auto op=field_at<const char*>(reader,k+(v-k)/2);
    Param p{};
    p.location=source_line(reader);
    p.token=field_at<uint32_t>(reader,v-16);
    p.block=p.token==3;
    p.named=true;
    if (key) p.key=key;
    if (op) p.op=op;
    if (p.block) {
        if (!children(reader,p.children)) a.valid=false;
    } else if (value) {
        p.value=value;
        if (key) a.values[p.key]=p.value;
    } else a.valid=false;
    if (!key) a.valid=false;
    a.items.push_back(std::move(p));
    return a.valid;
}
