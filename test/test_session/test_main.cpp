#include "Session.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
using namespace vela;
static bool close(float a, float b) { return std::fabs(a-b) < 0.01f; }
int main() {
    Session s; assert(s.state() == SessionState::Idle);
    assert(!s.pause(1) && !s.resume(1) && !s.finish(1));
    assert(!s.configureStepLengths(-1, 1));
    assert(s.configureStepLengths(.8f, 1.2f));
    assert(s.start(Activity::Walking, 1000));
    assert(!s.start(Activity::Running, 1001));
    assert(!s.configureStepLengths(1, 1)); assert(!s.reset());
    s.tick(11000, true);
    s.addSteps(11000, 10);
    s.addSteps(12000, 2);
    auto m = s.metrics(12000);
    assert(m.elapsedMs == 11000 && m.activeMs == 11000 && m.movementMs == 10000);
    assert(m.steps == 12 && m.distanceAvailable && close(m.distanceMeters, 9.6f));
    assert(m.averageCadenceAvailable && close(m.averageCadence, 720000.0f/11000));
    assert(m.averagePaceAvailable && close(m.averagePaceSecondsPerKm, 11000/9.6f));
    assert(m.rollingCadenceAvailable && close(m.rollingCadence,120));
    assert(m.rollingPaceAvailable && close(m.rollingPaceSecondsPerKm,625));
    m = s.metrics(15001); assert(!m.rollingCadenceAvailable);
    assert(s.pause(16000)); assert(!s.pause(16000)); s.addSteps(17000,100);
    assert(s.resume(21000)); assert(!s.resume(21000));
    s.tick(26000,true); s.addSteps(26000,8);
    assert(s.finish(31000)); assert(!s.finish(32000));
    m = s.metrics(40000);
    assert(m.steps == 20 && m.elapsedMs == 30000 && m.activeMs == 25000 && m.movementMs == 15000);
    assert(close(m.distanceMeters,16)); assert(!m.rollingCadenceAvailable);
    assert(s.start(Activity::Running,0xfffffff0u));
    s.tick(0x10u,true); s.addSteps(0x20u, 3); m = s.metrics(0x30u);
    assert(m.elapsedMs == 64 && m.activeMs == 64 && m.movementMs == 32);
    assert(close(m.distanceMeters,3.6f)); assert(s.finish(0x30u));
    const Activity others[] = {Activity::Weightlifting, Activity::Cycling, Activity::MuayThai, Activity::General};
    for (auto a : others) { assert(s.start(a, 0)); s.addSteps(1000, 10); m = s.metrics(1000); assert(m.steps == 10 && !m.distanceAvailable && !m.averageCadenceAvailable && !m.averagePaceAvailable); assert(s.finish(1000)); }
    assert(s.reset()); assert(s.configureStepLengths(.8f, 1.2f));
    assert(!s.start(static_cast<Activity>(255),0));
    assert(s.start(Activity::Walking,0)); m=s.metrics(0); assert(m.distanceAvailable && m.distanceMeters == 0 && !m.averageCadenceAvailable && !m.averagePaceAvailable);
    m=s.metrics(1000); assert(m.averageCadenceAvailable && m.averageCadence == 0 && !m.averagePaceAvailable);
    std::puts("PASS session transitions, metrics, pause, rollover and six activities");
}
