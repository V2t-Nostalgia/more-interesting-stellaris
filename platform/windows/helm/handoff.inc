// SPDX-License-Identifier: MPL-2.0
struct Handoff {
 helm::Seat seat{};
 uint64_t revision{};
 bool queued{},sent{},cameraFailed{};
 void begin(helm::Seat target,uint64_t rev,bool failed=false){
  seat=target;revision=rev;queued=true;sent=false;cameraFailed=failed;
 }
 bool current(helm::Seat live,uint64_t rev) const {
  return revision==rev&&seat.same(live);
 }
 bool confirm(helm::Seat live,uint64_t before,uint64_t after){
  if(!sent||!current(live,before)||after!=before+1)return false;
  *this={};
  return true;
 }
};
