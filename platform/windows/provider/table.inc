// SPDX-License-Identifier: MPL-2.0
uintptr_t tick(void*,uintptr_t,uintptr_t,uintptr_t);
uintptr_t option(void*,uintptr_t,uintptr_t,uintptr_t);
uintptr_t hide(void*,uintptr_t,uintptr_t,uintptr_t);
Entry entries[]={{0x20,0x11b80d0,tick,nullptr},{0x120,0x11b9b50,option,nullptr},{0x110,0x11b5170,hide,nullptr},
    {0x20,0x14d9df0,tick,nullptr},{0x120,0x14daf30,option,nullptr},{0x110,0x11b5170,hide,nullptr}};
Slot* cell(Entry& e) noexcept {return reinterpret_cast<Slot*>(base+(&e>=entries+3?0x2635110:0x25fb380)+e.offset);}
bool exchange_slot(Slot* slot, Load expected, Load next) {
    DWORD previous, unused;

    if (!VirtualProtect(slot, sizeof(Slot), PAGE_READWRITE, &previous)) return false;
    auto old = InterlockedCompareExchangePointer(slot, reinterpret_cast<Slot>(next),
                                                reinterpret_cast<Slot>(expected));
    VirtualProtect(slot, sizeof(Slot), previous, &unused);
    return old == reinterpret_cast<Slot>(expected);
}

