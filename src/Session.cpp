#include "Session.h"
#include <cmath>
#include <limits>

namespace vela {
Session::Session(float walk, float run) : walkLength_(0.75f), runLength_(1.0f) {
    configureStepLengths(walk, run);
}
bool Session::configureStepLengths(float walk, float run) {
    if (!std::isfinite(walk) || !std::isfinite(run) || walk <= 0 || run <= 0) return false;
    // Do not retroactively change a recorded session's distance.
    if (state_ == SessionState::Running || state_ == SessionState::Paused || state_ == SessionState::Finished) return false;
    walkLength_ = walk; runLength_ = run; return true;
}
bool Session::reset() {
    if (state_ == SessionState::Running || state_ == SessionState::Paused) return false;
    state_ = SessionState::Idle; elapsed_ = active_ = movement_ = 0; steps_ = 0; clearWindow(); return true;
}
bool Session::start(Activity a, uint32_t now) {
    if (state_ == SessionState::Running || state_ == SessionState::Paused || static_cast<unsigned>(a) > static_cast<unsigned>(Activity::General)) return false;
    activity_ = a; state_ = SessionState::Running; lastTime_ = now;
    elapsed_ = active_ = movement_ = 0; steps_ = 0; clearWindow(); return true;
}
void Session::tick(uint32_t now, bool moving) {
    if (state_ != SessionState::Running && state_ != SessionState::Paused) return;
    uint32_t delta = now - lastTime_; lastTime_ = now; elapsed_ += delta;
    if (state_ == SessionState::Running) { active_ += delta; if (moving) movement_ += delta; }
}
bool Session::pause(uint32_t now) {
    if (state_ != SessionState::Running) return false;
    tick(now); state_ = SessionState::Paused; clearWindow(); return true;
}
bool Session::resume(uint32_t now) {
    if (state_ != SessionState::Paused) return false;
    tick(now); state_ = SessionState::Running; clearWindow(); return true;
}
bool Session::finish(uint32_t now) {
    if (state_ != SessionState::Running && state_ != SessionState::Paused) return false;
    tick(now); state_ = SessionState::Finished; clearWindow(); return true;
}
void Session::clearWindow() { head_ = size_ = 0; windowOverflow_ = false; }
void Session::pruneWindow(uint32_t now) {
    while (size_ && now - times_[head_] > WINDOW_MS) { head_ = (head_ + 1) % WINDOW_SIZE; --size_; }
    if (!size_) windowOverflow_ = false;
}
void Session::addSteps(uint32_t now, uint32_t count) {
    tick(now); if (state_ != SessionState::Running || !count) return;
    if (count > std::numeric_limits<uint32_t>::max() - steps_) steps_ = std::numeric_limits<uint32_t>::max();
    else steps_ += count;
    pruneWindow(now);
    if (size_ == WINDOW_SIZE) { windowOverflow_ = true; head_ = (head_ + 1) % WINDOW_SIZE; --size_; }
    unsigned index = (head_ + size_) % WINDOW_SIZE; times_[index] = now; counts_[index] = count; ++size_;
}
SessionMetrics Session::metrics(uint32_t now) {
    tick(now); SessionMetrics m{}; m.steps = steps_; m.elapsedMs = elapsed_; m.activeMs = active_; m.movementMs = movement_;
    bool locomotion = activity_ == Activity::Walking || activity_ == Activity::Running;
    float length = activity_ == Activity::Walking ? walkLength_ : runLength_;
    m.distanceAvailable = locomotion; m.distanceMeters = locomotion ? steps_ * length : 0;
    m.averageCadenceAvailable = locomotion && active_ > 0;
    if (m.averageCadenceAvailable) m.averageCadence = steps_ * (60000.0f / active_);
    m.averagePaceAvailable = locomotion && active_ > 0 && m.distanceMeters > 0;
    if (m.averagePaceAvailable) m.averagePaceSecondsPerKm = active_ / m.distanceMeters;
    if (state_ == SessionState::Running && locomotion) {
        pruneWindow(now);
        if (size_ >= 2 && !windowOverflow_) {
            uint32_t duration = times_[(head_ + size_ - 1) % WINDOW_SIZE] - times_[head_];
            uint64_t count = 0;
            // The first event marks the beginning of the interval, not a step
            // within it; batches cannot recover their actual timestamps.
            for (unsigned i = 1; i < size_; ++i) count += counts_[(head_ + i) % WINDOW_SIZE];
            if (duration && count && now - times_[(head_ + size_ - 1) % WINDOW_SIZE] <= 2000) {
                m.rollingCadenceAvailable = true; m.rollingCadence = count * (60000.0f / duration);
                m.rollingPaceAvailable = true; m.rollingPaceSecondsPerKm = duration / (count * length);
            }
        }
    }
    return m;
}
}
