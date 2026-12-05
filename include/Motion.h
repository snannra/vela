#pragma once
#include <math.h>
#include <limits.h>

constexpr float GRAVITY = 9.80665f;
constexpr unsigned SAMPLE_INTERVAL = 80;
inline int squaredMagnitude(float x, float y, float z) {
    constexpr double scale = 8192.0 / GRAVITY;
    double mag = (double(x)*x + double(y)*y + double(z)*z) * scale * scale;
    if (!isfinite(mag) || mag < 0) return 0;
    return mag >= INT_MAX ? INT_MAX : (int)mag;
}
inline float syntheticAcceleration(float seconds, float frequency) {
    return GRAVITY + 2.5f * sinf(6.28318530718f * frequency * seconds);
}
