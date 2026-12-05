#pragma once
#include <stdint.h>

// Experimental labels; no method here changes the user's workout selection.
enum class ActivityLabel : uint8_t { Unknown, Stationary, Walking, Running, Active };

// Fixed window of 32 acceleration magnitudes (m/s^2) and gyro magnitudes
// (rad/s), sampled at a consistent rate. Cadence is measured elsewhere and
// explicitly unavailable when cadenceValid is false.
class ActivityClassifier {
public:
    ActivityClassifier();
    void reset();
    void add(float accelerationMagnitude, float gyroMagnitude);
    ActivityLabel classify(float cadenceSpm, bool cadenceValid) const;
private:
    float acceleration_[32], gyro_[32];
    uint8_t index_, count_;
};

struct RepetitionSummary {
    uint32_t repetitions;
    uint32_t sets;
    uint32_t currentSetRepetitions;
    uint32_t restMs;
    bool setOpen;
};

// Experimental generic threshold detector for a preselected signed exercise
// acceleration feature (m/s^2), not for raw magnitude including gravity.
// Call update regularly even during rest. One rep is a high-to-low excursion;
// a quiet interval closes a set. No exercise-general accuracy is implied.
class RepetitionTracker {
public:
    explicit RepetitionTracker(uint32_t restThresholdMs = 5000);
    void reset();
    void update(uint32_t timestampMs, float exerciseAcceleration);
    RepetitionSummary summary(uint32_t timestampMs) const;
private:
    uint32_t restThresholdMs_, lastRepMs_, closedAtMs_, repetitions_, sets_, setReps_;
    bool armed_, open_, haveClosed_, haveRep_;
};
