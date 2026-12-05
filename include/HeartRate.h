#pragma once
#include <stdint.h>

// Samples and contact/motion flags must be provided by the sensor adapter.
// A contact flag is an observation, not proof of reliable skin contact.
struct OpticalSample {
    uint32_t timestampMs;
    float infrared;
    bool contact;
    bool motionArtifact;
};
class OpticalSensor {
public:
    virtual ~OpticalSensor() = default;
    virtual bool read(OpticalSample& sample) = 0;
};
struct HeartRateReading {
    bool valid;
    float bpm;
    // Signal quality indicator, not calibrated confidence or medical validity.
    uint8_t quality;
};
struct HeartRateStats {
    uint32_t count;
    float averageBpm;
    float minimumBpm;
    float maximumBpm;
};
// Experimental 50 Hz peak detector. Optical units are raw IR counts; thresholds
// are provisional and must be calibrated against a physical sensor.
class HeartRateProcessor {
public:
    HeartRateProcessor();
    void reset();
    void add(const OpticalSample& sample);
    HeartRateReading reading(uint32_t nowMs) const;
    HeartRateStats stats() const;
private:
    void invalidate();
    float dc_, filtered_, previous_, previous2_, sum_, minimum_, maximum_, bpm_;
    uint32_t lastSample_, lastPeak_, lastValid_, count_;
    uint8_t consistent_;
    bool initialized_, havePeak_, valid_;
};
