#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "stepcount.h"
#include "Workout.h"
#include "Motion.h"
#include "Session.h"

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_MPU6050 mpu;
constexpr int BUTTON_PIN = 25;
constexpr unsigned LONG_PRESS_MS = 800;
enum Screen { HOME, WORKOUT_MENU, ACTIVE_WORKOUT, WORKOUT_SUMMARY };
const char* workoutNames[] = {"Walking", "Running", "Lifting", "Cycling", "Muay Thai", "General"};
Screen screen = HOME;
WorkoutType selectedWorkout = WALKING;
Workout workout{};
vela::Session session;
uint32_t dailySteps = 0;
unsigned long lastSample = 0, lastDisplay = 0;
bool rawButton = HIGH, stableButton = HIGH;
unsigned long lastButtonChange = 0, buttonPressedAt = 0;
#ifdef VELA_SIMULATION
float walkingFrequency = 0;
#endif

void startWorkout() {
    workout = {selectedWorkout, (uint32_t)millis(), 0, 0};
    session.start(static_cast<vela::Activity>(selectedWorkout), workout.startedAt);
    screen = ACTIVE_WORKOUT;
    Serial.printf("Workout started: %s\n", workoutNames[workout.type]);
}
void endWorkout() {
    uint32_t now = millis();
    session.finish(now);
    workout.duration = static_cast<uint32_t>(session.metrics(now).activeMs);
    screen = WORKOUT_SUMMARY;
    Serial.printf("Workout complete: %s, steps=%lu, duration_ms=%lu\n", workoutNames[workout.type], (unsigned long)workout.steps, (unsigned long)workout.duration);
}
void handleButton(bool longPress) {
    switch (screen) {
        case HOME: screen = WORKOUT_MENU; Serial.println("Workout menu"); break;
        case WORKOUT_MENU:
            if (longPress) startWorkout();
            else selectedWorkout = WorkoutType((selectedWorkout + 1) % WORKOUT_COUNT);
            break;
        case ACTIVE_WORKOUT:
            if (longPress) endWorkout();
            else if (session.state() == vela::SessionState::Running) {
                session.pause(millis()); Serial.println("Workout paused");
            } else if (session.state() == vela::SessionState::Paused) {
                session.resume(millis()); Serial.println("Workout resumed");
            }
            break;
        case WORKOUT_SUMMARY: screen = HOME; break;
    }
}
void updateButton(unsigned long now) {
    bool reading = digitalRead(BUTTON_PIN);
    if (reading != rawButton) { rawButton = reading; lastButtonChange = now; }
    if (now - lastButtonChange < 30 || rawButton == stableButton) return;
    stableButton = rawButton;
    if (stableButton == LOW) buttonPressedAt = now;
    else handleButton(now - buttonPressedAt >= LONG_PRESS_MS);
}
void updateMotion(unsigned long now) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
#ifdef VELA_SIMULATION
    if (walkingFrequency > 0) {
        a.acceleration.x = a.acceleration.y = 0;
        a.acceleration.z = syntheticAcceleration(now / 1000.0f, walkingFrequency);
    }
#endif
    int detected = stepcount_new(squaredMagnitude(a.acceleration.x, a.acceleration.y, a.acceleration.z));
    dailySteps += detected;
    if (screen == ACTIVE_WORKOUT) {
        session.addSteps(now, detected);
        workout.steps = session.metrics(now).steps;
    }
}
void printDuration(unsigned long duration) {
    unsigned long seconds = duration / 1000;
    display.printf("%02lu:%02lu", seconds / 60, seconds % 60);
}
void displayWorkoutMetrics(unsigned long duration) {
    WorkoutMetrics metrics = calculateMetrics(workout, duration);
    display.print("Time: "); printDuration(duration); display.println();
    display.print("Steps: "); display.println(workout.steps);
    if (workout.type == WALKING || workout.type == RUNNING) {
        display.printf("SPM: %.0f\n", metrics.cadence);
        display.printf("Dist: %.2f km\n", metrics.distanceMeters / 1000.0f);
        display.print("Pace: ");
        if (metrics.distanceMeters > 0) {
            int pace = (int)metrics.paceSecondsPerKm;
            display.printf("%d:%02d/km\n", pace / 60, pace % 60);
        } else display.println("--");
    }
}
void updateDisplay(unsigned long now) {
    display.clearDisplay(); display.setTextColor(SSD1306_WHITE); display.setTextSize(1); display.setCursor(0,0);
    switch (screen) {
        case HOME:
            display.println("VELA"); display.setTextSize(3); display.setCursor(0,20); display.print(dailySteps);
            display.setTextSize(1); display.setCursor(0,52); display.println("Steps | Workout >"); break;
        case WORKOUT_MENU:
            display.println("SELECT WORKOUT"); display.setCursor(0,22); display.setTextSize(2); display.println(workoutNames[selectedWorkout]);
            display.setTextSize(1); display.setCursor(0,52); display.println("Hold to start"); break;
        case ACTIVE_WORKOUT:
            display.println(workoutNames[workout.type]); displayWorkoutMetrics(static_cast<uint32_t>(session.metrics(now).activeMs));
            display.setCursor(0,56); display.print(session.state() == vela::SessionState::Paused ? "Paused | Hold end" : "Tap pause | Hold end"); break;
        case WORKOUT_SUMMARY:
            display.println("WORKOUT COMPLETE"); display.println(workoutNames[workout.type]); displayWorkoutMetrics(workout.duration);
            display.setCursor(0,56); display.print("Press to return"); break;
    }
    display.display();
}
void updateSimulation() {
#ifdef VELA_SIMULATION
    while (Serial.available()) {
        switch (Serial.read()) {
            case 'w': walkingFrequency = 1.8f; Serial.println("Simulating walking"); break;
            case 'r': walkingFrequency = 2.5f; Serial.println("Simulating running"); break;
            case 's': walkingFrequency = 0; Serial.println("Movement stopped"); break;
            case 'p': Serial.printf("daily=%lu workout=%lu\n", (unsigned long)dailySteps, (unsigned long)workout.steps); break;
        }
    }
#endif
}
void setup() {
    Serial.begin(115200); Wire.begin(21,22); pinMode(BUTTON_PIN, INPUT_PULLUP);
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { Serial.println("OLED failed"); while (true) delay(100); }
    if (!mpu.begin()) { Serial.println("MPU6050 failed"); while (true) delay(100); }
    stepcount_init(); Serial.println("VELA initialized");
#ifdef VELA_SIMULATION
    Serial.println("w=walk, r=run, s=stop, p=report");
#endif
    lastSample = millis(); lastDisplay = lastSample;
}
void loop() {
    unsigned long now = millis(); updateButton(now); updateSimulation();
    if (now - lastSample >= SAMPLE_INTERVAL) { lastSample = now; updateMotion(now); }
    if (now - lastDisplay >= 250) { lastDisplay = now; updateDisplay(now); }
    delay(1);
}
