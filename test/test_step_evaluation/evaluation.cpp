// Deterministic, idealized signal evaluation; not a real-world accuracy test.
// Run: g++ -std=c++17 -Iinclude src/stepcount.cpp test/test_step_evaluation/evaluation.cpp -o /tmp/vela-step-evaluation && /tmp/vela-step-evaluation
#include "Motion.h"
#include "stepcount.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#ifdef PLATFORMIO
#include <unity.h>
void setUp() {}
void tearDown() {}
#endif

namespace {
constexpr float pi = 3.14159265358979323846f;
constexpr float dt = SAMPLE_INTERVAL / 1000.0f;
struct Result { int steps = 0; int firstSample = -1; };
uint32_t rng;
float noise() { rng = 1664525u * rng + 1013904223u; return float((rng >> 8) & 0xffff) / 32767.5f - 1.0f; }
void settle() { for (int i = 0; i < 25; ++i) stepcount_new(squaredMagnitude(0, 0, GRAVITY)); }
void add(Result &r, int i, float x, float y, float z) {
    int n = stepcount_new(squaredMagnitude(x, y, z));
    if (n && r.firstSample < 0) r.firstSample = i;
    r.steps += n;
}
enum class Signal { Stationary, Periodic, Noise, Wrist, Spike, Pauses, Speeds };
Result simulate(Signal signal, float hz, int seconds, int orientation = 0, float noiseAmplitude = 0) {
    stepcount_init(); rng = 123456u; settle(); Result r; float phase = 0;
    for (int i = 0; i < seconds * 1000 / int(SAMPLE_INTERVAL); ++i) {
        float t = i * dt, f = hz, amplitude = 2.5f;
        if (signal == Signal::Stationary || signal == Signal::Noise || signal == Signal::Spike) amplitude = 0;
        if (signal == Signal::Pauses && (int(t) / 10) % 2) amplitude = 0;
        if (signal == Signal::Speeds) f = t < 20 ? 1.2f : t < 40 ? 1.8f : 2.4f;
        phase = fmodf(phase + 2 * pi * f * dt, 2 * pi);
        float a = GRAVITY + amplitude * sinf(phase);
        if (signal == Signal::Wrist) a += 3.5f * noise();
        if (signal == Signal::Spike && i % 125 == 0) a += 8;
        a += noiseAmplitude * noise();
        float x = 0, y = 0, z = 0;
        if (orientation == 0) z = a;
        else if (orientation == 1) x = a;
        else { x = a * 0.6f; y = a * 0.8f; }
        add(r, i, x, y, z);
    }
    return r;
}
void report(const char *name, Result r, int expected, bool locomotion) {
    int error = r.steps - expected;
    std::printf("%-20s detected=%-5d expected=%-5d error=%+6d ", name, r.steps, expected, error);
    if (locomotion && expected) std::printf("accuracy=%.1f%% undercount=%d first_output_ms=%d\n", 100.0 * (1.0 - std::fabs(double(error)) / expected), error < 0 ? -error : 0, r.firstSample < 0 ? -1 : r.firstSample * int(SAMPLE_INTERVAL));
    else std::printf("false_positives=%d first_output_ms=%d\n", r.steps, r.firstSample < 0 ? -1 : r.firstSample * int(SAMPLE_INTERVAL));
}
void require(bool condition, const char *message) { if (!condition) { std::fprintf(stderr, "FAIL: %s\n", message); std::exit(1); } }
}

void test_step_evaluation() {
    Result stationary = simulate(Signal::Stationary, 0, 60);
    Result slow = simulate(Signal::Periodic, 0.8f, 60);
    Result walk = simulate(Signal::Periodic, 1.8f, 60);
    Result fast = simulate(Signal::Periodic, 2.2f, 60);
    Result run = simulate(Signal::Periodic, 2.5f, 60);
    Result paused = simulate(Signal::Pauses, 1.8f, 60);
    Result speeds = simulate(Signal::Speeds, 0, 60);
    Result wrist = simulate(Signal::Wrist, 0, 60);
    Result spike = simulate(Signal::Spike, 0, 60);
    Result noisy = simulate(Signal::Periodic, 1.8f, 60, 0, 0.5f);
    Result longRun = simulate(Signal::Periodic, 1.8f, 3600);
    Result x = simulate(Signal::Periodic, 1.8f, 60, 1);
    Result diagonal = simulate(Signal::Periodic, 1.8f, 60, 2);
    Result randomNoise = simulate(Signal::Noise, 0, 60, 0, 0.5f);
    report("stationary", stationary, 0, false);
    report("slow 0.8 Hz", slow, 48, true);
    report("walk 1.8 Hz", walk, 108, true);
    report("fast 2.2 Hz", fast, 132, true);
    report("run 2.5 Hz", run, 150, true);
    report("intermittent pauses", paused, 54, true);
    report("speed changes", speeds, 108, true);
    report("random wrist", wrist, 0, false);
    report("isolated spikes", spike, 0, false);
    report("noisy walk", noisy, 108, true);
    report("stationary noise", randomNoise, 0, false);
    report("one-hour walk", longRun, 6480, true);
    report("x orientation", x, 108, true);
    report("diagonal orientation", diagonal, 108, true);
    require(stationary.steps == 0, "stationary false steps");
    require(std::abs(walk.steps - 108) <= 6, "normal walk regression");
    require(std::abs(run.steps - 150) <= 6, "run regression");
    require(x.steps == walk.steps && diagonal.steps == walk.steps, "rotated magnitude differs");
    require(spike.steps == 0, "isolated spike false steps");
    require(randomNoise.steps == 0, "stationary noise false steps");
    // Detector confirmations are returned as a batch. Identify a boundary crossed
    // by pending pre-session peaks, demonstrating the current attribution limit.
    stepcount_init(); settle(); int daily = 0, workout = 0, firstBatch = 0;
    for (int i = 0; i < 125; ++i) {
        float a = GRAVITY + 2.5f * sinf(2 * pi * 1.8f * i * dt);
        int n = stepcount_new(squaredMagnitude(0, 0, a)); daily += n;
        if (i >= 25) { workout += n; if (!firstBatch && n) firstBatch = n; }
    }
    std::printf("boundary: daily=%d workout=%d first_workout_batch=%d (session starts at 2000ms)\n", daily, workout, firstBatch);
    require(firstBatch == 6, "expected baseline delayed confirmation batch");
    require(daily == workout, "unexpected pre-session confirmed steps");
    std::puts("PASS: baseline invariants; metrics above are synthetic observations");
}

int main() {
#ifdef PLATFORMIO
    UNITY_BEGIN();
    RUN_TEST(test_step_evaluation);
    return UNITY_END();
#else
    test_step_evaluation();
    return 0;
#endif
}
