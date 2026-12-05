# VELA development report and handoff

Updated 2026-12-05. This is an incremental implementation, not completion of all requested milestones. The measurement algorithms remain unvalidated on a person or reference device.

## Actual validation

- ESP32 simulation build: **passed**, `PLATFORMIO_CORE_DIR=/tmp/vela-pio PLATFORMIO_SETTING_ENABLE_TELEMETRY=no pio run -e esp32dev`. Final build used 25,280 bytes RAM and 335,497 bytes flash. The normal global PlatformIO directory is read-only in this environment; the temporary core reused installed packages.
- Hardware-target compilation: **passed**, same command with `-e hardware` (25,280 bytes RAM, 331,273 bytes flash). Hardware was not flashed. Production motion injection is compiled out of the main loop.
- Standalone host suite: **passed**, `./scripts/test-host.sh`; includes original regression tests, step evaluation, PPG, session, activity and BLE codec tests. These use deterministic synthetic input.
- PlatformIO native test runner: **blocked**, installed PlatformIO native platform missing; attempted `pio test -e native` with writable core, but installation did not finish within 15 seconds in the network-restricted environment. The standalone suite is not a claim that this runner passed.
- Wokwi navigation and pause/resume scenarios: **blocked**, CLI was run with locally configured credentials and both failed to connect (`getaddrinfo EPERM wokwi.com`). Neither scenario passed. Never publish the local credentials.
- Git milestone commits: **blocked**, `.git` is an empty read-only environment mount; `git status` reports this is not a Git repository.

## Baseline and synthetic step evaluation

The Espruino implementation and attribution remain unchanged. The original host smoke test reported stationary 0, walking 108/108 and running 150/150. Additional deterministic tests: slow walking 48/48, fast walking 132/132, pauses 54/54, speed changes 106/108, noisy walk 107/108, and one-hour ideal walk 6480/6480. Stationary noise and isolated spikes gave zero; two ideal orientations matched. The deterministic random-wrist fixture produced **81 false steps in 60 seconds**, an important failure mode. First reported output was 6.72 seconds for slow walking, 3.12 seconds for walking, 2.32 seconds for running. These figures describe only these fixtures, not real-world accuracy. The six-step confirmation batch is released all at once and can cross a workout boundary; the existing device attributes the batch at release time. No labeled real recordings were available, and no tuning or algorithm replacement was performed.

## Milestone status

1. **Infrastructure: partial.** Both targets compile, host suite and two Wokwi scenario files exist. Native PlatformIO and Wokwi were blocked as above. Hardware I/O integration is not verified.
2. **Architecture: partial.** Portable session, optical processing, activity/repetition and BLE serialization modules were added. Existing display, button, sensor driver and scheduling remain in `src/main.cpp`; step detector remains global. The ESP32 loop still has a 1 ms delay and startup sensor failure blocks indefinitely.
3. **Step counting: partial.** Synthetic evaluation completed and serious limitations recorded; real-recording accuracy and false-positive evaluation remain pending.
4. **Walking/running metrics: partial.** Portable session module supports configured step lengths, average and rolling cadence/pace, distance estimate, elapsed/unpaused/movement durations, zero/unavailable handling and timer rollover. The existing display still uses the prior average metric helper; rolling metrics and configuration are not wired into the device. Movement duration needs a reliable caller-supplied movement signal. Rolling cadence based on delayed batches is unreliable.
5. **Workouts: partial.** Six types and start/pause/resume/finish are implemented in the portable state machine, integrated into the button flow; daily steps remain independent and short press pauses/resumes. State tests pass on host, but integration navigation was not simulated. Weightlifting, cycling, Muay Thai and general do not yet expose specialized metrics. Steps pending in the detector remain boundary-ambiguous.
6. **Heart rate: experimental, not integrated.** `HeartRate` is a fixed-memory optical input interface and experimental 50 Hz filtered peak detector. Ideal synthetic 45/60/75/100/140/180 BPM estimates were 46.15/60/73.17/100/136.36/176.47 BPM; synthetic contact-loss, explicit motion flag, stale/gap and rollover cases pass. Signal quality is uncalibrated, motion/contact flags depend on an adapter, and periodic artifacts can be mistaken for pulse. No MAX30102 adapter, real contact detection, workout integration, reference comparison or validated HR is present. Compared approaches: [SparkFun MAX3010x detector](https://github.com/sparkfun/SparkFun_MAX3010x_Sensor_Library/blob/master/src/heartRate.cpp) and [Bangle.js documentation](https://github.com/espruino/EspruinoDocs/blob/master/boards/Bangle.js.md). The experimental implementation is independently written.
7. **Weightlifting: experimental, not integrated.** The fixed-memory hysteresis rep/set/rest tracker passes synthetic tests; its input requires an exercise-specific signed feature and may count repetitive non-exercise motion. No real-world accuracy claim.
8. **Activity recognition: experimental, not integrated.** Fixed-memory variance/gyro/cadence classifier has synthetic tests and cannot change a manually selected workout. Thresholds, orientation and overlap require labeled real data.
9. **BLE: design and codec only.** `docs/BLE.md` describes v1, missing-value sentinels, configuration validation, bounded synchronization and MTU limits. Host codec and mock tests pass. No BLE GATT server, radio, iOS integration or persistent history exists.
10. **Power and hardware: preliminary documentation only.** `docs/HARDWARE.md` covers wiring, power proposals, alternatives, current estimates from sources, and physical validation. No device power measurements or implemented sleep architecture.
11. **Final validation: incomplete.** Host suite and both builds passed; Wokwi and PlatformIO native blocked. Device failure recovery, end-to-end metrics and hardware behavior are not verified. Session/heart/rep rollover and a synthetic one-hour step run were tested; multi-day device behavior was not.

## Next pending work

1. Restore a writable Git repository and make reviewable commits; install PlatformIO's native platform and Unity where network access is available.
2. Run both Wokwi scenarios and expand simulator checks for sensor failures, daily/session counters and pause boundaries. Resolve any regressions before hardware upload.
3. Refactor hardware/display/button independently, make sensor failures observable without hanging and verify sampling intervals.
4. Obtain appropriately licensed labeled wrist recordings; evaluate step false positives, undercounts and session-boundary policy before changing the base algorithm.
5. Integrate and validate remaining metrics, then MAX30102 and optical quality with reference hardware; integrate activity and repetitions only after real-data testing. Add actual BLE transport and power management only after the corresponding physical test plan is ready.
