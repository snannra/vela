#include "HeartRate.h"
#include <math.h>

HeartRateProcessor::HeartRateProcessor() { reset(); }
void HeartRateProcessor::reset() {
    dc_ = filtered_ = previous_ = previous2_ = sum_ = minimum_ = maximum_ = bpm_ = 0;
    lastSample_ = lastPeak_ = lastValid_ = count_ = 0;
    consistent_ = 0; initialized_ = havePeak_ = valid_ = false;
}
void HeartRateProcessor::invalidate() {
    initialized_ = havePeak_ = valid_ = false;
    consistent_ = 0;
}
void HeartRateProcessor::add(const OpticalSample& s) {
    // Suppress estimates whenever contact or motion indicates unreliable data.
    if (!s.contact || s.motionArtifact || !isfinite(s.infrared) || s.infrared <= 0) {
        invalidate(); return;
    }
    if (initialized_) {
        uint32_t dt = s.timestampMs - lastSample_;
        if (dt < 10 || dt > 40) invalidate();
    }
    if (!initialized_) {
        dc_ = s.infrared; filtered_ = previous_ = previous2_ = 0;
        lastSample_ = s.timestampMs; initialized_ = true; return;
    }
    uint32_t previousSampleTime = lastSample_;
    lastSample_ = s.timestampMs;
    // 50 Hz: slow DC tracker and a short low-pass filter for the AC component.
    dc_ += 0.01f * (s.infrared - dc_);
    filtered_ += 0.35f * ((s.infrared - dc_) - filtered_);
    if (previous_ > previous2_ && previous_ > filtered_ && previous_ > 80.0f) {
        uint32_t peak = previousSampleTime; // peak belongs to the previous sample
        if (havePeak_) {
            uint32_t interval = peak - lastPeak_;
            if (interval >= 300 && interval <= 1500) {
                float candidate = 60000.0f / interval;
                // Require consecutive, roughly consistent intervals before publishing.
                if (consistent_ == 0 || fabsf(candidate - bpm_) <= bpm_ * 0.20f) {
                    bpm_ = candidate; if (consistent_ < 3) ++consistent_;
                    if (consistent_ >= 3) {
                        valid_ = true; lastValid_ = s.timestampMs;
                        if (!count_) minimum_ = maximum_ = bpm_;
                        if (bpm_ < minimum_) minimum_ = bpm_;
                        if (bpm_ > maximum_) maximum_ = bpm_;
                        sum_ += bpm_; ++count_;
                    }
                } else { bpm_ = candidate; consistent_ = 1; valid_ = false; }
                lastPeak_ = peak;
            } else if (interval > 1500) {
                lastPeak_ = peak; consistent_ = 0; valid_ = false;
            } else {
                // A premature extra peak is a possible motion artifact; don't
                // report the old estimate while the signal is suspect.
                valid_ = false; consistent_ = 0;
            }
        } else { lastPeak_ = peak; havePeak_ = true; }
    }
    previous2_ = previous_; previous_ = filtered_;
}
HeartRateReading HeartRateProcessor::reading(uint32_t nowMs) const {
    bool valid = valid_ && (uint32_t)(nowMs - lastValid_) <= 2000;
    return {valid, valid ? bpm_ : 0.0f, static_cast<uint8_t>(valid ? 100 : 0)};
}
HeartRateStats HeartRateProcessor::stats() const {
    return {count_, count_ ? sum_ / count_ : 0, minimum_, maximum_};
}
