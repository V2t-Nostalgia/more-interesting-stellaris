void control_key(Key& key,const char* name) noexcept {
    key.size=strlen(name);
    if(key.size<sizeof key.bytes)memcpy(key.bytes,name,key.size+1);
    else{

        memcpy(key.bytes,&name,sizeof name);
        key.capacity=key.size;
    }
}
bool observe_window(uintptr_t module,Ptr window,Native& n) noexcept {
    const auto image=reinterpret_cast<Ptr>(module);
    const auto g=at(image,0x3359b98), h=at(image,0x335a3d8),w=window;
    if(!g||!h)return why(__LINE__);

    const int nw=at<int>(h,0x17c),ne=at<int>(g,0x18c);
    auto windows=at(h,0x170),events=at(g,0x180);
    if(!windows||!events||nw<=0||ne<=0)return why(__LINE__);

    if(nw>4096||ne>4096){
        diagnostic("Window or event table exceeds the native read guard (4096), skipping observation");
        return false;
    }
    int found=0;
    for(int i=0;i<nw;++i)found+=at(windows,8ull*i)==w;
    if(found!=1)return why(__LINE__);
    const bool custom=at(w)==add(image,0x2635110);
    if((!custom && at(w)!=add(image,0x25fb380))||at(w,0xa8)!=h||
       !at<uint8_t>(w,0x228))return why(__LINE__);
    auto wn=at<uint32_t>(w,0x98),en=at<uint32_t>(w,0xa1c);
    if(!wn||wn==UINT32_MAX||en==UINT32_MAX)return why(__LINE__);
    auto d=at(w,0xb0),container=at(w,0x78);
    if(!container||at(container)!=add(image,0x2789d50)||at<uint8_t>(container,0x40)||
       !d||!at(d))return why(__LINE__);
    auto e=at(d);
    if(!at<uint64_t>(e,0x30))return why(__LINE__);
    for(int i=0;i<nw;++i){
        auto other=at(windows,8ull*i);
        if(!other)continue;
        if(other==w)continue;
        if(at<uint32_t>(other,0x98)==wn)return why(__LINE__);
        if((at(other)==add(image,0x25fb380)||at(other)==add(image,0x2635110)) &&
           (at<uint32_t>(other,0xa1c)==en || at(other,0xb0)==d || at(other,0x78)==container))return why(__LINE__);
    }
    Ptr p{};
    for(int i=0;i<ne;++i){
        auto row=at(events,8ull*i);
        if(!row)continue;


        if(at<uint32_t>(row,0x180)!=en)continue;
        if(p)return why(__LINE__);
        p=row;
    }
    if(!p||p==at(image,0x3358cc0)||at(p,8)!=d||!at(p))return why(__LINE__);
    using Valid=bool(*)(Ptr);
    if(!reinterpret_cast<Valid>(at(at(p),0x38))(p))return why(__LINE__);
    using Player=Ptr(*)(Ptr);
    auto player=reinterpret_cast<Player>(module+0x3037c0)(g);
    if(!player||player==at(image,0x3358118)||at<uint32_t>(player,0x20)==UINT32_MAX||
       at<uint32_t>(p,0x184)!=at<uint32_t>(player,0x20)||
       !local_scope(add(w,0xb8),player)||!local_scope(add(p,0x10),player))return why(__LINE__);
    n={g,h,w,p,d,e,container,nullptr,nullptr,nullptr,nullptr,nullptr,player,wn,en,at<uint32_t>(e,8)};
    return true;
}
Ptr find_box(uintptr_t module,Ptr container,const char* name) noexcept {
    if(!name||!*name)return nullptr;
    Key key("");control_key(key,name);
    using Lookup=Ptr(*)(Ptr,const Key*);
    auto box=reinterpret_cast<Lookup>(module+0x1de4a70)(container,&key);
    return box && at(box)==reinterpret_cast<Ptr>(module+0x2788de8)?box:nullptr;
}
bool bind_picture(uintptr_t module,Native& n,Ptr icon) noexcept {
    auto image=reinterpret_cast<Ptr>(module);
    if(!icon || at(icon)!=add(image,0x278ba08))return false;
    auto sprite=at(icon,0x188),graphics=at(icon,0x198),app=at(n.idler,0xe8);
    if(!sprite || !graphics || !app || at(app,0x58)!=graphics || at(sprite)!=add(image,0x278ff90))return false;
    auto type=at(sprite,0x38);
    if(!type || type!=at(sprite,0x160))return false;
    n.icon=icon;n.sprite=sprite;n.type=type;n.graphics=graphics;
    return true;
}
bool ordinary_picture(uintptr_t module,Native& n) noexcept {
    n.body=find_box(module,n.container,"description");
    using Named=Ptr(*)(const Key*,Ptr,Ptr);
    Key picture("event_picture");
    auto icon=reinterpret_cast<Named>(module+0x1de3170)(&picture,add(n.container,0x6a8),add(n.container,0x690));
    return n.body && n.body!=icon && bind_picture(module,n,icon);
}


bool recheck_picture(uintptr_t module,Native& n,Ptr expected) noexcept {
    if(at(n.window)!=reinterpret_cast<Ptr>(module+0x2635110))return ordinary_picture(module,n);
    auto check=[&](Ptr icon,Ptr){return icon!=expected || bind_picture(module,n,icon);};
    return picture462::engine::icons(n.container,check) && n.icon==expected;
}
std::string_view native_name(Ptr str) noexcept {
    auto len=at<size_t>(str,16),cap=at<size_t>(str,24);
    auto data=static_cast<const char*>(cap<16?str:at(str));
    return data && cap>=len?std::string_view(data,len):std::string_view{};
}

Ptr candidateGraphics{};
Ptr candidate_lookup(const char* key) noexcept {return resolve_picture(candidateGraphics,key);}
const char* match_picture(const Native& n,size_t work) noexcept {
    candidateGraphics=n.graphics;
    auto key=f::match(n.type,candidate_lookup,work);
    candidateGraphics=nullptr;
    return key;
}
const char* choose_picture(uintptr_t module,Native& n,size_t work,std::string& skipped) {
    if(work==SIZE_MAX)return nullptr;
    if(at(n.window)!=reinterpret_cast<Ptr>(module+0x2635110))
        return ordinary_picture(module,n)?match_picture(n,work):nullptr;
    auto owner=filmPanels.find(native_name(add(n.window,0x58)));
    if(owner==filmPanels.end() || owner->second!=work)return nullptr;
    const char* first=nullptr;
    auto select=[&](Ptr icon,Ptr label){
        Native candidate=n;
        if(!bind_picture(module,candidate,icon))return true;
        auto key=match_picture(candidate,work);
        if(!key)return true;
        if(!first){first=key;n=candidate;}
        else if(!windows.contains(n.window)){
            if(!skipped.empty())skipped+=", ";
            skipped+=native_name(add(label,offsetof(Key,bytes)));
        }
        return true;
    };
    return picture462::engine::icons(n.container,select)?first:nullptr;
}
// SPDX-License-Identifier: MPL-2.0
