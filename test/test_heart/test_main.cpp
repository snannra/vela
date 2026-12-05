#include "HeartRate.h"
#include <cmath>
#include <cstdio>
#include <initializer_list>
#ifdef VELA_STANDALONE_TESTS
#include <cassert>
#define CHECK(x) assert(x)
#define RUN(x) x()
#else
#include <unity.h>
#define CHECK(x) TEST_ASSERT_TRUE(x)
#define RUN(x) RUN_TEST(x)
#endif
void setUp() {}
void tearDown() {}
static constexpr float PI = 3.14159265358979323846f;
static void feed(HeartRateProcessor& p, uint32_t start, int milliseconds, float bpm, float noise = 0) {
    uint32_t rng = 12345;
    for (int t = 0; t < milliseconds; t += 20) {
        rng = 1664525u * rng + 1013904223u;
        float n = (float(int((rng >> 16) & 65535) - 32768) / 32768.0f) * noise;
        p.add({start + uint32_t(t), 50000 + 1000 * sinf(2 * PI * bpm * t / 60000.0f) + n, true, false});
    }
}
void test_rates() {
    for (float bpm : {45.f, 60.f, 75.f, 100.f, 140.f, 180.f}) {
        HeartRateProcessor p; feed(p, 0, 20000, bpm, 20);
        HeartRateReading r = p.reading(19980);
        printf("synthetic %.0f bpm: valid=%d estimate=%.2f\n", bpm, r.valid, r.bpm);
        CHECK(r.valid); CHECK(fabsf(r.bpm - bpm) < 6);
        auto s = p.stats(); CHECK(s.count > 0); CHECK(s.minimumBpm <= s.averageBpm); CHECK(s.averageBpm <= s.maximumBpm);
    }
}
void test_invalid_and_recovery() {
    HeartRateProcessor p; feed(p, 0, 12000, 75);
    CHECK(p.reading(11980).valid);
    p.add({12000, 50000, false, false}); CHECK(!p.reading(12000).valid);
    feed(p, 12020, 12000, 75); CHECK(p.reading(24000).valid);
    p.add({24020, 50000, true, true}); CHECK(!p.reading(24020).valid);
    feed(p, 24040, 12000, 75); CHECK(p.reading(36020).valid);
    CHECK(!p.reading(40000).valid);
    p.add({40000, NAN, true, false}); CHECK(!p.reading(40000).valid);
}
void test_no_pulse_and_gap() {
    HeartRateProcessor p;
    for (uint32_t t=0;t<15000;t+=20) p.add({t, 50000, true, false});
    CHECK(!p.reading(14980).valid); CHECK(p.stats().count == 0);
    feed(p, 15000, 12000, 60); CHECK(p.reading(26980).valid);
    p.add({28000, 50000, true, false}); CHECK(!p.reading(28000).valid);
}
void test_rate_change_and_wrap() {
    HeartRateProcessor p; uint32_t start = UINT32_MAX - 8000;
    feed(p, start, 12000, 60); CHECK(p.reading(start + 11980).valid);
    feed(p, start + 12000, 16000, 100);
    auto r = p.reading(start + 27980); CHECK(r.valid); CHECK(fabsf(r.bpm - 100) < 6);
}
int main() {
#ifndef VELA_STANDALONE_TESTS
    UNITY_BEGIN();
#endif
    RUN(test_rates); RUN(test_invalid_and_recovery); RUN(test_no_pulse_and_gap); RUN(test_rate_change_and_wrap);
#ifndef VELA_STANDALONE_TESTS
    return UNITY_END();
#else
    return 0;
#endif
}
