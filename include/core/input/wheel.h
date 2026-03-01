#pragma once
// PXN-V10 Steering Wheel handler
// Manages gamepad/joystick lifecycle, calibration, axis reading.
// Secondary input — only overrides keyboard when a real controller is confirmed.

#include <SDL2/SDL.h>
#include <cstdio>
#include <cmath>
#include "controls.h"
#include "../math_utils.h"

constexpr float STICK_DEADZONE = 0.08f;
constexpr float WHEEL_DEADZONE = 0.05f;
constexpr float TRIGGER_DEADZONE = 0.05f;

struct WheelInput {
    SDL_GameController* gamepad = nullptr;
    SDL_Joystick* joystick = nullptr;

    // Calibration — track minimum axis values over first N frames
    float restGas = 999.0f;
    float restClutch = 999.0f;
    float restBrake = 999.0f;
    float restPitchDown = 999.0f;
    float restPitchUp = 999.0f;
    int calibFrames = 0;
    static constexpr int CALIB_SETTLE_FRAMES = 60;   // wait 1s for SDL to propagate real values
    static constexpr int CALIB_SAMPLE_FRAMES = 30;   // then sample for 0.5s to get stable rest
    static constexpr int CALIB_MAX_FRAMES = 300;     // give up after 5s even if all zeros
    bool calibrated = false;
    bool calibrating = false; // true during manual recalibration

    // True once a button press or sane calibration confirms a real controller
    bool confirmed = false;

    // Button hold state (roll via bumpers)
    bool lbHeld = false;
    bool rbHeld = false;

    // --- Lifecycle ---

    void init() {
        for (int i = 0; i < SDL_NumJoysticks(); i++) {
            if (SDL_IsGameController(i)) {
                gamepad = SDL_GameControllerOpen(i);
                if (gamepad) {
                    printf("[WHEEL] Game controller: %s\n", SDL_GameControllerName(gamepad));
                    break;
                }
            }
        }
        if (!gamepad && SDL_NumJoysticks() > 0) {
            joystick = SDL_JoystickOpen(0);
            if (joystick) {
                printf("[WHEEL] Joystick fallback: %s (%d axes)\n",
                       SDL_JoystickName(joystick), SDL_JoystickNumAxes(joystick));
            }
        }
    }

    void cleanup() {
        if (gamepad) { SDL_GameControllerClose(gamepad); gamepad = nullptr; }
        if (joystick) { SDL_JoystickClose(joystick); joystick = nullptr; }
    }

    void onAdded(int deviceIdx) {
        if (!gamepad) {
            gamepad = SDL_GameControllerOpen(deviceIdx);
            if (gamepad)
                printf("[WHEEL] Connected: %s\n", SDL_GameControllerName(gamepad));
        }
    }

    void onRemoved(int instanceId) {
        if (gamepad && instanceId == SDL_JoystickInstanceID(
                SDL_GameControllerGetJoystick(gamepad))) {
            SDL_GameControllerClose(gamepad);
            gamepad = nullptr;
            reset();
            printf("[WHEEL] Disconnected - keyboard only\n");
        }
    }

    // Called when any controller button is pressed
    void onButtonPress() { confirmed = true; }

    // --- Calibration ---

    void calibrate() {
        if (calibrated || !gamepad) return;

        calibFrames++;

        // Wait for SDL to settle after connect, then snapshot current values as rest
        if (calibFrames < CALIB_SETTLE_FRAMES) return;

        // Sample current axis values over several frames and average them
        float gas = SDL_GameControllerGetAxis(gamepad, Controls::GAS) / 32767.0f;
        float clt = SDL_GameControllerGetAxis(gamepad, Controls::CLUTCH) / 32767.0f;
        float brk = SDL_GameControllerGetAxis(gamepad, Controls::BRAKE) / 32767.0f;
        float pdn = SDL_GameControllerGetAxis(gamepad, Controls::PADDLE_LEFT) / 32767.0f;
        float pup = SDL_GameControllerGetAxis(gamepad, Controls::PADDLE_RIGHT) / 32767.0f;

        int sampleIdx = calibFrames - CALIB_SETTLE_FRAMES;
        if (sampleIdx == 0) {
            // First sample — initialize
            restGas = gas; restClutch = clt; restBrake = brk;
            restPitchDown = pdn; restPitchUp = pup;
        } else {
            // Running average: accumulate and we'll use the last stable reading
            // Use min to catch the true rest (lowest point = not being pressed)
            if (gas < restGas) restGas = gas;
            if (clt < restClutch) restClutch = clt;
            if (brk < restBrake) restBrake = brk;
            if (pdn < restPitchDown) restPitchDown = pdn;
            if (pup < restPitchUp) restPitchUp = pup;
        }

        // Check if axes have changed from initial 0 (SDL settled)
        // If all axes are still exactly 0.000, SDL hasn't propagated real values yet
        if (sampleIdx >= CALIB_SAMPLE_FRAMES) {
            bool allZero = (fabsf(restGas) < 0.001f && fabsf(restClutch) < 0.001f &&
                            fabsf(restBrake) < 0.001f && fabsf(restPitchDown) < 0.001f &&
                            fabsf(restPitchUp) < 0.001f);

            if (allZero && calibFrames < CALIB_MAX_FRAMES) {
                // Still all zeros — SDL hasn't caught up yet, keep waiting
                return;
            }

            calibrated = true;
            calibrating = false;
            confirmed = true;
            printf("[WHEEL] Calibrated: GAS=%.3f CLT=%.3f BRK=%.3f P_DN=%.3f P_UP=%.3f%s\n",
                   restGas, restClutch, restBrake, restPitchDown, restPitchUp,
                   allZero ? " (WARNING: all zero — may need manual recalibration)" : "");
        }
    }

    // Start manual recalibration (called from settings menu)
    void startRecalibration() {
        calibrated = false;
        calibrating = true;
        calibFrames = 0;
        restGas = 999.0f;
        restClutch = 999.0f;
        restBrake = 999.0f;
        restPitchDown = 999.0f;
        restPitchUp = 999.0f;
        printf("[WHEEL] Manual recalibration started - release all pedals!\n");
    }

    bool isActive() const {
        return confirmed && ((gamepad && SDL_GameControllerGetAttached(gamepad)) ||
                             (joystick && SDL_JoystickGetAttached(joystick)));
    }

    // --- Axis Reading ---

    float remapTrigger(float raw, float rest) const {
        if (!calibrated) return 0;
        float range = 1.0f - rest;
        if (range < 0.1f) range = 0.1f;
        float mapped = (raw - rest) / range;
        if (mapped < TRIGGER_DEADZONE) return 0;
        return (mapped - TRIGGER_DEADZONE) / (1.0f - TRIGGER_DEADZONE);
    }

    float readTrigger(SDL_GameControllerAxis axis) const {
        if (!gamepad) return 0;
        float v = SDL_GameControllerGetAxis(gamepad, axis) / 32767.0f;
        if (v < TRIGGER_DEADZONE) return 0;
        return (v - TRIGGER_DEADZONE) / (1.0f - TRIGGER_DEADZONE);
    }

    float readStick(SDL_GameControllerAxis axis) const {
        if (!gamepad) return 0;
        float v = SDL_GameControllerGetAxis(gamepad, axis) / 32767.0f;
        return applyDeadzone(v, STICK_DEADZONE);
    }

    float readJoyTrigger(int axisIdx) const {
        if (!joystick) return 0;
        if (axisIdx >= SDL_JoystickNumAxes(joystick)) return 0;
        float v = SDL_JoystickGetAxis(joystick, axisIdx) / 32767.0f;
        if (v < 0) v = 0;
        if (v < TRIGGER_DEADZONE) return 0;
        return (v - TRIGGER_DEADZONE) / (1.0f - TRIGGER_DEADZONE);
    }

    float readJoyStick(int axisIdx) const {
        if (!joystick) return 0;
        if (axisIdx >= SDL_JoystickNumAxes(joystick)) return 0;
        float v = SDL_JoystickGetAxis(joystick, axisIdx) / 32767.0f;
        return applyDeadzone(v, STICK_DEADZONE);
    }

    // --- Apply to Ship (overrides keyboard values) ---

    void applyToShip(Ship& ship, bool doLog) {
        if (!isActive()) return;

        if (gamepad) {
            // Steering wheel -> yaw
            float lx_raw = SDL_GameControllerGetAxis(gamepad, Controls::STEERING) / 32767.0f;
            float lx = applyDeadzone(lx_raw, WHEEL_DEADZONE);
            if (fabsf(lx) > 0.001f) ship.yawInput = lx;

            // Gas pedal -> throttle (calibrated)
            float gas_raw = SDL_GameControllerGetAxis(gamepad, Controls::GAS) / 32767.0f;
            float gas = remapTrigger(gas_raw, restGas);
            if (gas > 0.01f) ship.throttle = gas;

            // Clutch pedal -> stabilizer (calibrated)
            float clutch_raw = SDL_GameControllerGetAxis(gamepad, Controls::CLUTCH) / 32767.0f;
            float clutchVal = remapTrigger(clutch_raw, restClutch);
            if (clutchVal > 0.01f) ship.clutch = clutchVal;

            // Brake pedal -> brake
            float brk_raw = SDL_GameControllerGetAxis(gamepad, Controls::BRAKE) / 32767.0f;
            float brkMapped = remapTrigger(brk_raw, restBrake);
            if (brkMapped > 0.01f) ship.brake = brkMapped;

            // Left paddle -> pitch down
            float ly_raw = SDL_GameControllerGetAxis(gamepad, Controls::PADDLE_LEFT) / 32767.0f;
            float lyMapped = remapTrigger(ly_raw, restPitchDown);

            // Right paddle -> pitch up
            float rx_raw = SDL_GameControllerGetAxis(gamepad, Controls::PADDLE_RIGHT) / 32767.0f;
            float rxMapped = remapTrigger(rx_raw, restPitchUp);

            float controllerPitch = rxMapped - lyMapped;
            if (fabsf(controllerPitch) > 0.01f) ship.pitchInput = controllerPitch;

            // Roll via bumpers
            if (lbHeld) ship.rollInput = 1.0f;
            if (rbHeld) ship.rollInput = -1.0f;

            if (doLog) {
                printf("[WHEEL] YAW:%.3f GAS:%.3f CLT:%.3f BRK:%.3f PITCH:%.3f\n",
                    lx, gas, clutchVal, brkMapped, ship.pitchInput);
            }

        } else if (joystick) {
            float yaw = SDL_JoystickGetAxis(joystick, 0) / 32767.0f;
            yaw = applyDeadzone(yaw, WHEEL_DEADZONE);
            if (fabsf(yaw) > 0.001f) ship.yawInput = yaw;

            float gas = readJoyTrigger(2);
            if (gas > 0) ship.throttle = gas;

            float clutchVal = readJoyTrigger(5);
            if (clutchVal > 0) ship.clutch = clutchVal;

            float brk = readJoyStick(4);
            float brkMapped = (brk + 1.0f) * 0.5f;
            if (brkMapped > TRIGGER_DEADZONE) ship.brake = brkMapped;

            float pitch = readJoyStick(3);
            if (fabsf(pitch) > 0.001f) ship.pitchInput = -pitch;

            float roll = readJoyStick(1);
            if (fabsf(roll) > 0.001f) ship.rollInput = roll;
        }
    }

private:
    void reset() {
        calibrated = false;
        calibrating = false;
        confirmed = false;
        restGas = 999.0f;
        restClutch = 999.0f;
        restBrake = 999.0f;
        restPitchDown = 999.0f;
        restPitchUp = 999.0f;
        calibFrames = 0;
        lbHeld = false;
        rbHeld = false;
    }
};
