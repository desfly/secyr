#pragma once
#include <cstdint>
#include <ctime>

namespace hg::boiler {
constexpr int bcd(std::uint8_t x) {
    return (x & 15) < 10 && (x >> 4) < 10 ? (x >> 4)*10+(x & 15) : -1;
}
constexpr int days(int y, int m) {
    constexpr int table[]{31,28,31,30,31,30,31,31,30,31,30,31};
    return m >= 1 && m <= 12 ? table[m-1] + (m == 2 && y%4 == 0 && (y%100 != 0 || y%400 == 0)) : 0;
}
// Strict 24-hour, 2000..2099 interpretation. Never clear OSF or repair time.
inline bool decode_rtc(const std::uint8_t (&r)[7], std::uint8_t status, std::tm& out) {
    if ((status & 0x80) || (r[0]&0x80) || (r[1]&0x80) ||
        (r[2]&0xC0) || r[3]<1 || r[3]>7 || (r[4]&0xC0) || (r[5]&0xE0)) return false;
    const int s=bcd(r[0]), min=bcd(r[1]), h=bcd(r[2]), d=bcd(r[4]), m=bcd(r[5]), y=bcd(r[6]);
    if (s<0 || s>59 || min<0 || min>59 || h<0 || h>23 || y<0 ||
        m<1 || m>12 || d<1 || d>days(2000+y,m)) return false;
    out={}; out.tm_sec=s; out.tm_min=min; out.tm_hour=h; out.tm_mday=d;
    out.tm_mon=m-1; out.tm_year=100+y; out.tm_isdst=-1;
    return true;
}
} // namespace hg::boiler
