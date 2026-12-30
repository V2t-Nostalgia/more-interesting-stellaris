// SPDX-License-Identifier: MPL-2.0
bool unsubscribe(bool h) noexcept {
    if(h!=handler||nested||GetCurrentThreadId()!=tid)return false;
    bool ok=true;
    for(int i=int(std::size(entries))-1;i>=0;--i){
        auto& e=entries[i];auto slot=cell(e);
        if(*slot==reinterpret_cast<Slot>(e.original))continue;
        if(*slot!=reinterpret_cast<Slot>(e.invoke)||!exchange_slot(slot,e.invoke,e.original))ok=false;
    }
    if(ok)handler=false;
    return ok;
}
bool subscribe(bool h) noexcept {
    if(!h||handler||GetCurrentThreadId()!=tid)return false;
    for(auto& e:entries){
        e.original=reinterpret_cast<Fn>(base+e.target);
        if(*cell(e)!=reinterpret_cast<Slot>(e.original))return false;
    }
    handler=h;
    for(auto& e:entries)if(!exchange_slot(cell(e),e.original,e.invoke)){
        if(!unsubscribe(h))diagnostic("window25 install rollback fault");
        return false;
    }
    return true;
}
