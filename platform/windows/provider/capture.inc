// SPDX-License-Identifier: MPL-2.0
bool capture(const Native& n,Picture& out) noexcept {
    if(at(reinterpret_cast<Ptr>(base),0x2a42b00)!=reinterpret_cast<Ptr>(base+0x1eb98d0))return false;
    auto t=at(n.type,0x1b0);
    if(!t)return false;
    auto effective=at(t,0x18);
    if(!effective)effective=t;
    auto srv=at<media::View*>(effective);
    if(!srv)return false;
    out={t,effective,srv,at<uint32_t>(effective,0x3c),at<uint32_t>(effective,0x40)};
    return true;
}
