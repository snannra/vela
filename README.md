# VELA — fitness band firmware

Reconstructed from the working Wokwi prototype in the conversation. The original web project remains the user's authoritative copy; compare if there are local changes not reflected here.

## Build and run

From this folder, with PlatformIO installed:

```
pio run -e esp32dev
pio test -e native
./scripts/test-host.sh
wokwi-cli . --scenario scenarios/workout.yaml
wokwi-cli . --scenario scenarios/pause_resume.yaml
```

The Wokwi extension can open `diagram.json` and simulate the compiled firmware. Wokwi CLI requires a configured API token; do not commit it. For physical hardware, build with `pio run -e hardware` and upload with `pio run -e hardware -t upload` after checking wiring. The hardware build disables synthetic serial motion commands.

For a no-dependency host smoke test (GNU C++):

```
g++ -std=c++17 -DVELA_STANDALONE_TESTS -Iinclude src/stepcount.cpp test/test_motion/test_main.cpp -o /tmp/vela-motion-test
/tmp/vela-motion-test
```

## Controls

- Home: short press opens the workout menu.
- Menu: short press cycles Walking, Running, Lifting, Cycling, Muay Thai, General. Hold 800 ms and release to start.
- Active workout: short press pauses or resumes; hold and release to finish. Summary: press to return home.
- Simulation serial commands: `w` walking (1.8 Hz), `r` running (2.5 Hz), `s` stop simulated movement, `p` print both counters.

## Wiring

ESP32 GPIO 21 = I2C SDA, GPIO 22 = SCL. OLED at 0x3C and MPU6050 at 0x68 share SDA, SCL, 3V3 and ground. Button connects GPIO 25 to GND; internal pull-up enabled. Verify the actual breakout voltage ratings and pinout before building hardware.

## Status

The firmware uses the portable session state machine for pause/resume; the new navigation has not yet been validated in Wokwi. Daily label means since boot, not calendar day. Workout and daily counters are independent, but the algorithm can release a batch of steps after confirming walking, which may affect session-boundary attribution. Distance and pace are estimates. In one deterministic synthetic test, random wrist motion produced 81 false steps in 60 seconds; do not interpret the device's step counts as validated accuracy. Synthetic tests do not establish real-world accuracy.

Experimental portable heart-rate, activity classification and repetition modules and a BLE serialization proposal have host tests but are not connected to sensors or the UI. No MAX30102 driver, active BLE transport, persistence or phone app is implemented. See `PROGRESS.md`, `docs/BLE.md` and `docs/HARDWARE.md` for results and remaining work.

## Third-party code

`src/stepcount.cpp` is ported from [Espruino stepcount.c](https://github.com/espruino/Espruino/blob/master/libs/misc/stepcount.c), copyright Gordon Williams, under MPL-2.0. The original notice is retained. Changes: portable integer square root and reset of activity gate during initialization. See `MPL-2.0.txt`. Preserve these notices when redistributing.
