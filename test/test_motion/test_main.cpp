#include "Motion.h"
#include "Workout.h"
#include "stepcount.h"
#include <stdio.h>
#ifdef VELA_STANDALONE_TESTS
#include <assert.h>
#define TEST_ASSERT_TRUE(x) assert(x)
#define TEST_ASSERT_EQUAL_INT(a,b) assert((a)==(b))
#define RUN_TEST(x) x()
#define UNITY_BEGIN() ((void)0)
#define UNITY_END() 0
#else
#include <unity.h>
#endif

void setUp() { stepcount_init(); }
void tearDown() {}

static int simulate(float frequency, int seconds) {
    stepcount_init();
    int steps = 0;
    // Settle initial filter state.
    for (int i=0; i<25; ++i) steps += stepcount_new(squaredMagnitude(0,0,GRAVITY));
    for (int i=0; i<seconds*1000/80; ++i)
        steps += stepcount_new(squaredMagnitude(0,0,syntheticAcceleration(i*0.08f, frequency)));
    for (int i=0; i<25; ++i) steps += stepcount_new(squaredMagnitude(0,0,GRAVITY));
    return steps;
}
void test_stationary() { TEST_ASSERT_EQUAL_INT(0, simulate(0,60)); }
void test_walk() {
    int steps = simulate(1.8f,60);
    printf("Walking: detected=%d expected=108\n",steps);
    TEST_ASSERT_TRUE(abs(steps-108)<=6);
}
void test_run() {
    int steps = simulate(2.5f,60);
    printf("Running: detected=%d expected=150\n",steps);
    TEST_ASSERT_TRUE(abs(steps-150)<=6);
}
void test_metrics() {
    Workout session{WALKING,0,60000,108};
    WorkoutMetrics m = calculateMetrics(session,60000);
    TEST_ASSERT_TRUE(fabs(m.cadence-108)<0.01);
    TEST_ASSERT_TRUE(fabs(m.distanceMeters-81)<0.01);
    TEST_ASSERT_TRUE(fabs(m.paceSecondsPerKm-740.7407)<0.1);
    TEST_ASSERT_TRUE(calculateMetrics(session,0).cadence==0);
}
int main() {
    UNITY_BEGIN();
    RUN_TEST(test_stationary);
    RUN_TEST(test_walk);
    RUN_TEST(test_run);
    RUN_TEST(test_metrics);
    return UNITY_END();
}
