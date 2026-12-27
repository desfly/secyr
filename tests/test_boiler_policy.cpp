#include "homeguard/boiler_policy.hpp"
#include "homeguard/boiler_rtc.hpp"
#include <cstdlib>
#include <iostream>
using namespace hg::boiler;
#define CHECK(x) do { if (!(x)) { std::cerr << "failed line " << __LINE__ << '\n'; std::exit(1); } } while (0)
static bool save(Mode, void*) { return true; }
static bool fail(Mode, void*) { return false; }
static Input safe(uint64_t ms, uint16_t minute, bool feedback=false) {
    return {ms,true,minute,true,true,true,true,feedback,Selector::Auto};
}
int main() {
    CHECK(night(0) && night(419) && !night(420) && !night(1379) && night(1380) && !night(1440));
    Controller c(123,Mode::Auto);
    CHECK(!c.tick(safe(0,1379)).demand);
    CHECK(c.tick(safe(1000,1380)).demand);
    CHECK(c.tick(safe(2000,419,true)).demand);
    CHECK(!c.tick(safe(3000,420,true)).demand);
    CHECK(!c.tick(safe(4000,421)).demand);
    auto s=safe(5000,10); s.grid_present_confirmed=false;
    CHECK(c.tick(s).reason==Reason::GridUnsafe);
    s=safe(6000,10); s.clock_valid=false; CHECK(c.tick(s).reason==Reason::ClockUnknown);
    s=safe(7000,10); s.budget_safe_confirmed=false; CHECK(c.tick(s).reason==Reason::BudgetUnsafe);
    s=safe(8000,10); s.thermal_safe_confirmed=false; CHECK(c.tick(s).reason==Reason::ThermalUnsafe);
    s=safe(9000,10); s.feedback_known=false; CHECK(c.tick(s).reason==Reason::FeedbackUnknown);
    Command a{123,1,19000,Mode::Manual,30};
    CHECK(c.command(a,false,10000,save,nullptr)==Ack::Unauthorized);
    CHECK(c.command(a,true,10000,save,nullptr)==Ack::Accepted);
    CHECK(c.command(a,true,10000,save,nullptr)==Ack::Stale);
    CHECK(c.tick(safe(10000,720)).demand);
    s=safe(11000,720,true); s.selector=Selector::Off; CHECK(!c.tick(s).demand);
    CHECK(!c.tick(safe(12000,720)).demand); // OFF cancels manual lease immediately
    CHECK(!c.tick(safe(1810000,720)).demand);
    Command b{123,2,1820000,Mode::Off,0};
    CHECK(c.command(b,true,1810000,fail,nullptr)==Ack::PersistFailed);
    CHECK(c.saved_mode()==Mode::Auto && c.accepted_sequence()==1);
    CHECK(c.command(b,true,1810000,save,nullptr)==Ack::Accepted);
    Controller reboot(456,c.saved_mode());
    CHECK(reboot.command(b,true,1810000,save,nullptr)==Ack::Stale);
    CHECK(!reboot.tick(safe(0,60)).demand);
    Controller stuck(5,Mode::Auto);
    CHECK(stuck.tick(safe(0,60)).demand);
    CHECK(!stuck.tick(safe(3000,60)).demand);
    CHECK(stuck.tick(safe(4000,60)).reason==Reason::FeedbackMismatch);
    Controller ring(7,Mode::Auto);
    for (unsigned i=0;i<100;++i) {
        auto v=safe(i*100,720); v.grid_present_confirmed=i%2;
        ring.tick(v);
    }
    CHECK(ring.event_count()==64 && ring.dropped_events()==36);
    CHECK(ring.event(0).id==37 && ring.event(63).id==100);
    std::tm t{};
    std::uint8_t r[]{0x59,0x59,0x23,1,0x29,0x02,0x24};
    CHECK(decode_rtc(r,0,t) && t.tm_year==124 && t.tm_mday==29 && t.tm_hour==23);
    CHECK(!decode_rtc(r,0x80,t));
    r[6]=0x25; CHECK(!decode_rtc(r,0,t));
    r[6]=0x24; r[2]=0x61; CHECK(!decode_rtc(r,0,t));
    r[2]=0x23; r[1]=0x6A; CHECK(!decode_rtc(r,0,t));
    s=safe(0,60); s.selector=static_cast<Selector>(99);
    Controller invalid(8,Mode::Auto);
    CHECK(!invalid.tick(s).demand);
    std::cout << "boiler policy PASS\n";
}
