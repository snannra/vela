#include "Activity.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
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
void test_classification() {
    ActivityClassifier a;
    CHECK(a.classify(0, false) == ActivityLabel::Unknown);
    for (int i=0;i<32;++i) a.add(9.80665f, 0.01f);
    CHECK(a.classify(180, true) == ActivityLabel::Stationary);
    for (int i=0;i<32;++i) a.add(9.8f + 2.5f * sinf(i * 0.8f), 0.2f);
    CHECK(a.classify(100, true) == ActivityLabel::Walking);
    CHECK(a.classify(180, true) == ActivityLabel::Running);
    CHECK(a.classify(0, false) == ActivityLabel::Active);
    a.add(NAN, 0); CHECK(a.classify(100, true) == ActivityLabel::Unknown);
}
void test_repetitions_sets() {
    RepetitionTracker r;
    for (uint32_t t=0;t<30000;t+=100) r.update(t, 0.1f);
    CHECK(r.summary(30000).repetitions == 0);
    for (uint32_t t=30000;t<33000;t+=1000) { r.update(t, 1.5f); r.update(t+500, -1.5f); }
    auto x=r.summary(32500); CHECK(x.repetitions==3 && x.sets==1 && x.currentSetRepetitions==3 && x.setOpen);
    r.update(37500, 0); x=r.summary(37500); CHECK(!x.setOpen && x.restMs==5000);
    r.update(38500, 1.2f); r.update(39000, -1.2f); x=r.summary(39000);
    CHECK(x.repetitions==4 && x.sets==2 && x.currentSetRepetitions==1 && x.restMs==0);
    r.update(39100, 2); r.update(39200, -2); CHECK(r.summary(39200).repetitions==4);
    r.reset(); CHECK(r.summary(39200).sets==0);
}
void test_wrap() {
    RepetitionTracker r; uint32_t t=UINT32_MAX-1000;
    r.update(t, 1.2f); r.update(t+500, -1.2f); r.update(t+5500, 0);
    auto x=r.summary(t+5500); CHECK(x.repetitions==1 && x.sets==1 && !x.setOpen && x.restMs==5000);
}
int main() {
#ifndef VELA_STANDALONE_TESTS
    UNITY_BEGIN();
#endif
    RUN(test_classification); RUN(test_repetitions_sets); RUN(test_wrap);
#ifndef VELA_STANDALONE_TESTS
    return UNITY_END();
#else
    puts("activity and repetitions: synthetic tests passed"); return 0;
#endif
}
