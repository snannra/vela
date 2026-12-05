# VELA hardware and power readiness

This is a preliminary engineering plan, not a verified wiring specification or a battery-life claim. The current target is the simulated ESP32 DevKit, SSD1306, MPU6050 and single button described by `diagram.json`. The current firmware has not been validated with physical hardware. Confirm the exact board, breakout revisions, power rails and wiring before any hardware upload or connection.

## Current simulated connections

| Item | Interface and wiring | Notes |
| --- | --- | --- |
| ESP32 development board | 3V3 and GND rails | USB development board power is not representative of a compact battery design. |
| MPU6050 | I²C SDA GPIO21, SCL GPIO22, address 0x68; 3V3 and GND | Current firmware samples at 12.5 Hz. The bare IC supply range is 2.375–3.46 V; breakout regulators, pull-ups and logic levels must be checked independently. [MPU-6050 electrical specifications](https://partsplanai.com/datasheet/a4fdf69590b8cbab1cf0a5bcd359327b0ac022061fb233855aff2e191e7e3584/tdk-invensense-mpu-6050). |
| SSD1306 OLED | I²C GPIO21/22, address 0x3C; 3V3 and GND | Check the particular display module's supply, I²C pull-up voltage and charge-pump configuration. |
| Button | GPIO25 to GND, internal pull-up | Active low. Check pin availability and wake capability before moving to a different chip. |
| Serial | ESP32 TX/RX to Wokwi serial monitor | Synthetic motion commands are compiled only for the simulation environment. |
| Optical sensor (future) | MAX30102 I²C, typically address 0x57; interrupt optional | Not present in `diagram.json`, not wired, and no sensor driver is integrated. The bare MAX30102 uses a 1.8 V supply and a separate 3.3 V LED supply; verify level shifting, pull-up voltage and the specific breakout regulator before connecting it. Do not assume a breakout accepts the same voltages as the IC. [Analog Devices product information](https://www.analog.com/en/products/max30102.html), [datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/max30102.pdf). |
| Battery and power circuit (future) | Protected cell, suitable charger and regulator, power switch and fuel measurement | Exact components and protection depend on the selected cell and board. None is specified or verified here. |

The I²C bus needs pull-ups to a voltage safe for **every** connected device; multiple boards may each include pull-ups. Check their effective resistance and the actual voltage with a meter. Check whether the OLED and sensor breakouts already contain regulators or level shifters. Do not connect a Li-ion cell directly to an unverified board power pin.

## Preliminary power architecture

Power policy should be a separate, hardware-independent state machine; drivers expose optional sleep, wake and sampling controls and return failures explicitly. The actual power transitions below are future work, not features currently verified in firmware.

- Keep time-sensitive motion sampling and the display on separate schedules, using unsigned elapsed-time comparisons. Prevent sleep when a sample or radio deadline is due. Detect and expose missed samples, since the existing step algorithm assumes 80 ms intervals; merely reducing the rate would change its behavior and requires revalidation.
- Dim or blank the display after inactivity; wake on button input without resetting activity or workout state. Check display controller and module current while blanked, since blanking pixels does not necessarily power down the display circuitry.
- Investigate the MPU6050 FIFO and interrupt in a hardware-specific adapter for batching or wake-on-motion, while testing missed steps around sleep and wake transitions. Establish whether the actual breakout exposes the interrupt and whether the chosen ESP32 wake pin supports the intended sleep mode. A wake-only strategy can miss steps and cannot be assumed to preserve 12.5 Hz processing.
- Stop or duty-cycle the gyroscope when the selected mode does not require it, subject to sensor-driver support and validation. Optical LED current, pulse width, sampling cadence and contact state should be configurable; contact loss must produce unavailable readings rather than invented BPM. The [MAX30102 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/max30102.pdf) describes programmable sample rate and LED current.
- Use idle/light-sleep only after validating timer, GPIO, I²C, display and BLE behavior. Deep sleep can restart application execution and risks losing unpersisted daily and workout state; it is unsuitable as a transparent optimization without an explicit retention strategy. Espressif documents required radio shutdown and wake constraints for [ESP32-C3 sleep](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/api-reference/system/sleep_modes.html); details vary by chip, framework and Bluetooth stack.
- Keep BLE advertising, connection interval and notifications configurable. Test that optimizing advertising or connection behavior does not silently lose workout summaries; security and reconnect behavior require phone and hardware testing.

## Initial power estimates and measurement plan

The following are **component datasheet figures under specified conditions**, not measurements of VELA and not an additive estimate of total board current:

| Component / mode | Manufacturer or datasheet figure | Qualification |
| --- | --- | --- |
| ESP32-C3 chip | Typical 13 mA at 80 MHz CPU idle with peripheral clocks disabled, 130 µA light sleep, 5 µA deep sleep with RTC timer and memory | Conditions in [ESP32-C3 datasheet, tables 5-8 and 5-9](https://www.espressif.com/sites/default/files/documentation/esp32-c3_datasheet_en.pdf#page=57). This is a possible future chip, not the current simulated ESP32; RF, flash, regulator and board consumption change totals. |
| MPU6050 | 3.9 mA with all six axes and DMP enabled | Datasheet example, not the current firmware's measured configuration. See [device description](https://partsplanai.com/datasheet/a4fdf69590b8cbab1cf0a5bcd359327b0ac022061fb233855aff2e191e7e3584/tdk-invensense-mpu-6050). |
| MAX30102 | Typical 0.6 mA internal supply current at 50 samples/s and specified pulse width; 0.7 µA typical shutdown | See electrical characteristics in the [datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/max30102.pdf); LED drive power is separate and setting-dependent. |
| OLED, regulator, charging, pull-ups, BLE radio | Unknown | Depends on module, duty cycle and configuration; measure rather than assuming. |

For a preliminary budget, characterize each state at the battery input and compute time-weighted average current `sum(current_i × duration_i) / sum(duration_i)`. Record voltage, temperature, radio state, display content, LED pulse settings, sample rate and instrument bandwidth. Include charger/regulator losses, self-discharge and actual usable capacity before estimating endurance. Transient peaks matter for regulator and battery selection. Espressif cautions that development-board circuits contribute current beyond the module itself; see its [measurement guidance](https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32c3/api-guides/current-consumption-measurement-modules.html). No VELA current or battery life has been measured.

## Compact controller candidates

- [ESP32-C3-MINI-1](https://documentation.espressif.com/esp32-c3-mini-1_datasheet_en.pdf): Bluetooth LE-capable compact module, nominal 13.2 × 16.6 mm; single-core RISC-V and fewer GPIOs require a new pin map and firmware compatibility checks. Antenna clearance adds board area.
- [ESP32-S3-MINI-1](https://documentation.espressif.com/esp32-s3-mini-1_mini-1u_datasheet_en.pdf): Bluetooth LE-capable dual-core alternative with more peripheral capacity; evaluate board size, current and actual need before choosing it.

Module dimensions are not complete product dimensions: include antenna keep-out, battery, charging, regulator, sensors, display, button, straps, enclosure, skin contact and service access. Both options require new PlatformIO board definitions and hardware validation; neither is established as compatible with the current pin mapping.

## Motion and exercise research notes

For an experimental lightweight activity recognizer, calculate fixed-size acceleration intensity/variance, cadence and periodicity over windows, with optional gyroscope features and an explicit unknown category. Walking recognition literature discusses intensity, periodicity and duration across placements ([walking recognition study](https://www.nature.com/articles/s41746-022-00745-z)); those published findings do not validate VELA or justify fixed thresholds. Wrist gestures can mimic walking, so evaluate false positives, confusion matrix and latency on held-out participants and free-living activities. Manual workout selection must remain authoritative.

Repetition counting needs segmentation of exercise periods, exercise-specific motion features and repetitions; the [RecoFit study](https://www.microsoft.com/en-us/research/publication/recofit-using-wearable-sensor-find-recognize-count-repetitive-exercises/) examines these separately using an arm-worn inertial sensor. Synthetic periodic motion is useful for unit tests but cannot validate general exercise counting. Obtain properly licensed labeled recordings and split subjects and sessions before tuning; verify any dataset's permitted use separately.

## Physical validation checklist

1. Confirm exact board and sensor breakout part numbers, schematic, GPIO map, voltage and pull-up rails with the user before uploading or wiring. Check polarity, grounding, protection and I²C addresses with power disconnected.
2. Test regulated current-limited supply, startup, reset, charging/protection and brownout; verify battery input safety and component temperatures for the actual chosen circuit.
3. Check I²C waveforms, sample timing, FIFO/interrupt behavior, dropped samples, sensor disconnect/reconnect and display/button operation. Verify both simulation and production builds; production must exclude synthetic motion injection.
4. Compare step counts against labeled observed steps across slow/fast walking, running, interruptions, wrist gestures, device orientations and session boundaries. Account for the baseline detector's delayed confirmation batches.
5. Test optical contact and motion artifacts, missing sensor, dropout and range transitions against an appropriate reference device across participants and activities. Clearly label readings experimental until validated; do not interpret unavailable as zero BPM.
6. Measure current by operating state, wake transitions and radio bursts on the finished power path. Verify sleep does not lose counters or corrupt workout state. Test actual runtime only after the full assembled hardware and representative usage exist.
7. Verify BLE pairing, privacy, reconnects, packet loss and summary synchronization with an iPhone; the present simulation does not establish radio interoperability.
