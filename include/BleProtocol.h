#pragma once
#include <stddef.h>
#include <stdint.h>

// Transport-independent VELA GATT v1 wire format. All integer fields are LE.
namespace vela_ble {
constexpr uint8_t VERSION = 1;
constexpr uint16_t UNKNOWN_U16 = 0xffff;
constexpr uint32_t UNKNOWN_U32 = 0xffffffffu;
enum class Kind : uint8_t { Device = 1, Battery = 2, Daily = 3, Heart = 4,
                            Workout = 5, Summary = 6, Config = 7 };
// Type codes are protocol values, not C++ workout enum ordinals.
enum class Activity : uint8_t { Walking = 1, Running = 2, Lifting = 3,
                                Cycling = 4, MuayThai = 5, General = 6 };
enum class WorkoutState : uint8_t { None = 0, Active = 1, Paused = 2, Finished = 3 };
struct Device { uint16_t firmwareMajor, firmwareMinor, firmwarePatch; uint32_t capabilities; };
struct Workout {
    uint32_t id; // boot-local, zero reserved for none
    Activity activity;
    WorkoutState state;
    uint32_t elapsedMs, activeMs, steps, distanceCm; // UNKNOWN_U32 if unavailable
    uint16_t cadenceSpm, heartBpm; // UNKNOWN_U16 if unavailable
};
struct Config { uint16_t walkingStepMm, runningStepMm; };
// Returns bytes written, or 0 on invalid input or insufficient capacity.
// On failure the output buffer is unchanged.
size_t encodeDevice(uint8_t* out, size_t capacity, const Device& value);
size_t encodeBattery(uint8_t* out, size_t capacity, uint8_t percent); // 255 unavailable
size_t encodeDaily(uint8_t* out, size_t capacity, uint32_t steps);
size_t encodeHeart(uint8_t* out, size_t capacity, uint16_t bpm); // UNKNOWN_U16 unavailable
size_t encodeWorkout(uint8_t* out, size_t capacity, const Workout& value, bool summary);
size_t encodeConfig(uint8_t* out, size_t capacity, const Config& value);
// Validates the entire frame and leaves value untouched on failure.
bool decodeConfig(const uint8_t* frame, size_t length, Config& value);

// Integration layer owns connection lifecycle, security, notification and MTU handling.
class Transport {
public:
    virtual ~Transport() = default;
    virtual bool publish(Kind characteristic, const uint8_t* bytes, size_t length) = 0;
};
}
