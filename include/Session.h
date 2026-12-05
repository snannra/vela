#pragma once

#include <stdint.h>

// This module consumes detector output as it arrives. A detector that defers a
// batch of steps cannot attribute individual steps across a session boundary.
namespace vela {
enum class Activity : uint8_t { Walking, Running, Weightlifting, Cycling, MuayThai, General };
enum class SessionState : uint8_t { Idle, Running, Paused, Finished };

struct SessionMetrics {
    uint32_t steps;
    uint64_t elapsedMs;       // includes manually paused intervals
    uint64_t activeMs;        // session running time, not movement duration
    uint64_t movementMs;      // externally supplied movement intervals
    bool distanceAvailable;
    float distanceMeters;     // estimated from configured step length
    bool averageCadenceAvailable;
    float averageCadence;     // steps per minute over running time
    bool averagePaceAvailable;
    float averagePaceSecondsPerKm; // estimated over running time
    bool rollingCadenceAvailable;
    float rollingCadence;
    bool rollingPaceAvailable;
    float rollingPaceSecondsPerKm;
};

class Session {
public:
    explicit Session(float walkingStepMeters = 0.75f, float runningStepMeters = 1.0f);
    bool configureStepLengths(float walkingMeters, float runningMeters);
    // Discard a finished summary before changing configuration.
    bool reset();
    bool start(Activity activity, uint32_t now);
    bool pause(uint32_t now);
    bool resume(uint32_t now);
    bool finish(uint32_t now);
    // Call at least once per uint32_t timer period (about 49.7 days).
    // moving represents the interval since the previous tick; unknown motion
    // should be passed as false, not interpreted as confirmed stillness.
    void tick(uint32_t now, bool moving = false);
    void addSteps(uint32_t now, uint32_t count);
    SessionMetrics metrics(uint32_t now);
    SessionState state() const { return state_; }
    Activity activity() const { return activity_; }
private:
    static constexpr unsigned WINDOW_SIZE = 32;
    static constexpr uint32_t WINDOW_MS = 10000;
    void clearWindow();
    void pruneWindow(uint32_t now);
    SessionState state_ = SessionState::Idle;
    Activity activity_ = Activity::Walking;
    float walkLength_, runLength_;
    uint32_t lastTime_ = 0, steps_ = 0;
    uint64_t elapsed_ = 0, active_ = 0, movement_ = 0;
    uint32_t times_[WINDOW_SIZE]{};
    uint32_t counts_[WINDOW_SIZE]{};
    unsigned head_ = 0, size_ = 0;
    bool windowOverflow_ = false;
};
}
