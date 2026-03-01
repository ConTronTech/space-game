#pragma once
// Input state — combines keyboard (primary) + wheel (secondary)

#include <SDL2/SDL.h>
#include "../../ship/ship.h"
#include "keyboard.h"
#include "wheel.h"

struct InputState {
    WheelInput wheel;
    int logTimer = 0;

    // Convenience accessors (so existing code doesn't break)
    SDL_GameController*& gamepad = wheel.gamepad;
    SDL_Joystick*& joystick = wheel.joystick;
    bool& lbHeld = wheel.lbHeld;
    bool& rbHeld = wheel.rbHeld;
    bool& controllerConfirmed = wheel.confirmed;

    void init() { wheel.init(); }
    void cleanup() { wheel.cleanup(); }
    void onControllerAdded(int deviceIdx) { wheel.onAdded(deviceIdx); }
    void onControllerRemoved(int instanceId) { wheel.onRemoved(instanceId); }
    void calibrate() { wheel.calibrate(); }

    void update(Ship& ship) {
        // Reset all inputs
        ship.yawInput = 0;
        ship.pitchInput = 0;
        ship.rollInput = 0;
        ship.throttle = 0;
        ship.brake = 0;
        ship.clutch = 0;

        bool doLog = (++logTimer % 60 == 0);

        // Keyboard (primary — always active)
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        if (keys[Keyboard::PITCH_UP])   ship.pitchInput = 1.0f;
        if (keys[Keyboard::PITCH_DOWN]) ship.pitchInput = -1.0f;
        if (keys[Keyboard::YAW_LEFT])   ship.yawInput = -1.0f;
        if (keys[Keyboard::YAW_RIGHT])  ship.yawInput = 1.0f;
        if (keys[Keyboard::ROLL_LEFT])  ship.rollInput = 1.0f;
        if (keys[Keyboard::ROLL_RIGHT]) ship.rollInput = -1.0f;
        if (keys[Keyboard::THROTTLE])   ship.throttle = 1.0f;
        if (keys[Keyboard::BRAKE])      ship.brake = 1.0f;
        if (keys[Keyboard::STABILIZER]) ship.clutch = 1.0f;

        // Wheel (secondary — only overrides when confirmed)
        wheel.applyToShip(ship, doLog);
    }
};
