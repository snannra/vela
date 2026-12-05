#pragma once
#include <stdint.h>

enum WorkoutType { WALKING, RUNNING, LIFTING, CYCLING, MUAY_THAI, GENERAL, WORKOUT_COUNT };
struct Workout {
    WorkoutType type;
    uint32_t startedAt;
    uint32_t duration;
    uint32_t steps;
};
struct WorkoutMetrics {
    float cadence;
    float distanceMeters;
    float paceSecondsPerKm;
};
inline WorkoutMetrics calculateMetrics(const Workout& session, uint32_t durationMs) {
    WorkoutMetrics metrics{};
    if (!durationMs) return metrics;
    metrics.cadence = session.steps / (durationMs / 60000.0f);
    const float stepLength = session.type == WALKING ? 0.75f : session.type == RUNNING ? 1.0f : 0.0f;
    metrics.distanceMeters = session.steps * stepLength;
    if (metrics.distanceMeters > 0)
        metrics.paceSecondsPerKm = durationMs / metrics.distanceMeters;
    return metrics;
}
