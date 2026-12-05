# VELA handoff

Goal: build a compact fitness band, prioritizing reliable measurement over UI polish. Use PlatformIO Arduino ESP32 firmware and Wokwi for device integration. Ultimately sync to an iPhone app via BLE; defer long-term history and persistence until later. Preserve the existing source attribution for Espruino.

Current features: MPU6050 motion sampling at 12.5 Hz, SSD1306 OLED, GPIO25 button, Bangle.js step counting, workout sessions, walking/running average cadence and estimated distance/pace, serial synthetic-motion injection (simulation only).

Next tasks:
1. Build firmware and run native tests. Validate Wokwi navigation scenario and add comprehensive synthetic test cases (stationary, slow walk, running, irregular wrist movements, pauses, speed changes). Report errors and regressions; do not claim real accuracy from synthetic tests.
2. Replay labeled real motion recordings; validate walking/running accuracy, false positives, and session-boundary accounting. Do not silently modify the base algorithm or tune on the test set alone.
3. Investigate open-source heart-rate algorithms and MAX30102 input simulation. Then integrate real sensor and validate against reference hardware; distinguish unavailable readings from actual measurements.
4. Separate display, hardware abstraction and workout logic as complexity increases. Preserve timing and testable algorithms.
5. Later: specialized activity metrics, bounded local buffering, BLE phone sync, an iPhone app, smaller hardware and enclosure.

Before uploading to hardware, confirm physical board and wiring with the user. Do not include synthetic motion in production firmware. Run native tests and compile after edits; report actual results. Keep API tokens outside the repository.
