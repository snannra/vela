#include "Activity.h"
#include <math.h>

ActivityClassifier::ActivityClassifier() { reset(); }
void ActivityClassifier::reset() {
    index_ = count_ = 0;
    for (unsigned i = 0; i < 32; ++i) acceleration_[i] = gyro_[i] = 0;
}
void ActivityClassifier::add(float a, float g) {
    if (!isfinite(a) || !isfinite(g) || a < 0 || g < 0) { reset(); return; }
    acceleration_[index_] = a; gyro_[index_] = g;
    index_ = (index_ + 1) % 32;
    if (count_ < 32) ++count_;
}
ActivityLabel ActivityClassifier::classify(float cadence, bool cadenceValid) const {
    if (count_ < 32) return ActivityLabel::Unknown;
    float mean = 0, gyroMean = 0;
    for (unsigned i = 0; i < 32; ++i) { mean += acceleration_[i]; gyroMean += gyro_[i]; }
    mean /= 32; gyroMean /= 32;
    float variance = 0;
    for (unsigned i = 0; i < 32; ++i) { float d = acceleration_[i] - mean; variance += d * d; }
    variance /= 32;
    if (variance < 0.08f && gyroMean < 0.15f) return ActivityLabel::Stationary;
    // Cadence is advisory only, and must be accompanied by motion. These
    // heuristics are deliberately experimental, not trained on real data.
    if (cadenceValid && isfinite(cadence) && cadence >= 70 && cadence <= 220 && variance >= 0.15f) {
        if (cadence >= 150) return ActivityLabel::Running;
        return ActivityLabel::Walking;
    }
    return ActivityLabel::Active;
}

RepetitionTracker::RepetitionTracker(uint32_t restThresholdMs) : restThresholdMs_(restThresholdMs < 400 ? 400 : restThresholdMs) { reset(); }
void RepetitionTracker::reset() {
    lastRepMs_ = closedAtMs_ = repetitions_ = sets_ = setReps_ = 0;
    armed_ = open_ = haveClosed_ = haveRep_ = false;
}
void RepetitionTracker::update(uint32_t now, float feature) {
    if (open_ && uint32_t(now - lastRepMs_) >= restThresholdMs_) {
        open_ = false; closedAtMs_ = lastRepMs_; haveClosed_ = true;
        setReps_ = 0; armed_ = false;
    }
    if (!isfinite(feature)) { armed_ = false; return; }
    if (feature >= 1.0f) armed_ = true;
    if (armed_ && feature <= -1.0f) {
        armed_ = false;
        if (haveRep_ && uint32_t(now - lastRepMs_) < 400) return;
        if (!open_) { open_ = true; ++sets_; setReps_ = 0; }
        ++repetitions_; ++setReps_; lastRepMs_ = now; haveRep_ = true;
    }
}
RepetitionSummary RepetitionTracker::summary(uint32_t now) const {
    // If update() has not been called through the timeout, a set is still open.
    return {repetitions_, sets_, setReps_, haveClosed_ && !open_ ? uint32_t(now - closedAtMs_) : 0, open_};
}
