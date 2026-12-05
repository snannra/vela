#include "BleProtocol.h"

namespace vela_ble {
namespace {
void put16(uint8_t* p, uint16_t v) { p[0] = uint8_t(v); p[1] = uint8_t(v >> 8); }
void put32(uint8_t* p, uint32_t v) { put16(p, uint16_t(v)); put16(p + 2, uint16_t(v >> 16)); }
uint16_t get16(const uint8_t* p) { return uint16_t(p[0]) | uint16_t(uint16_t(p[1]) << 8); }
bool configValid(const Config& c) { return c.walkingStepMm >= 100 && c.walkingStepMm <= 3000 && c.runningStepMm >= 100 && c.runningStepMm <= 3000; }
bool validWorkout(const Workout& w, bool summary) {
    const uint8_t activity = uint8_t(w.activity), state = uint8_t(w.state);
    return w.id != 0 && activity >= 1 && activity <= 6 &&
        (summary ? state == 3 : (state == 1 || state == 2)) &&
        w.elapsedMs != UNKNOWN_U32 && w.activeMs != UNKNOWN_U32 &&
        w.activeMs <= w.elapsedMs && (w.heartBpm == UNKNOWN_U16 || (w.heartBpm >= 30 && w.heartBpm <= 240));
}
bool ready(uint8_t* out, size_t capacity, size_t needed) { return out && capacity >= needed; }
void header(uint8_t* p, Kind k) { p[0] = VERSION; p[1] = uint8_t(k); }
}
size_t encodeDevice(uint8_t* out, size_t cap, const Device& v) {
    constexpr size_t n = 12; if (!ready(out, cap, n)) return 0;
    header(out, Kind::Device); put16(out+2,v.firmwareMajor); put16(out+4,v.firmwareMinor);
    put16(out+6,v.firmwarePatch); put32(out+8,v.capabilities); return n;
}
size_t encodeBattery(uint8_t* out, size_t cap, uint8_t percent) {
    constexpr size_t n = 3; if (!ready(out, cap, n) || (percent > 100 && percent != 255)) return 0;
    header(out, Kind::Battery); out[2] = percent; return n;
}
size_t encodeDaily(uint8_t* out, size_t cap, uint32_t steps) {
    constexpr size_t n = 6; if (!ready(out, cap, n)) return 0;
    header(out, Kind::Daily); put32(out+2, steps); return n;
}
size_t encodeHeart(uint8_t* out, size_t cap, uint16_t bpm) {
    constexpr size_t n = 4; if (!ready(out, cap, n) || (bpm != UNKNOWN_U16 && (bpm < 30 || bpm > 240))) return 0;
    header(out, Kind::Heart); put16(out+2,bpm); return n;
}
size_t encodeWorkout(uint8_t* out, size_t cap, const Workout& w, bool summary) {
    constexpr size_t n = 28; if (!ready(out, cap, n) || !validWorkout(w, summary)) return 0;
    header(out, summary ? Kind::Summary : Kind::Workout); put32(out+2,w.id); out[6] = uint8_t(w.activity); out[7] = uint8_t(w.state);
    put32(out+8,w.elapsedMs); put32(out+12,w.activeMs); put32(out+16,w.steps); put32(out+20,w.distanceCm);
    put16(out+24,w.cadenceSpm); put16(out+26,w.heartBpm); return n;
}
size_t encodeConfig(uint8_t* out, size_t cap, const Config& c) {
    constexpr size_t n = 6; if (!ready(out, cap, n) || !configValid(c)) return 0;
    header(out, Kind::Config); put16(out+2,c.walkingStepMm); put16(out+4,c.runningStepMm); return n;
}
bool decodeConfig(const uint8_t* frame, size_t length, Config& c) {
    if (!frame || length != 6 || frame[0] != VERSION || frame[1] != uint8_t(Kind::Config)) return false;
    Config candidate{get16(frame+2), get16(frame+4)}; if (!configValid(candidate)) return false;
    c = candidate; return true;
}
}
