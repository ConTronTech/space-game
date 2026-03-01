#pragma once
// Normalized controller input mapping
// PXN-V10 wheel reports all D-pad directions flipped.
// This header provides the canonical mapping so every system
// just uses DPAD_UP/DOWN/LEFT/RIGHT without caring about hardware quirks.

#include <SDL2/SDL.h>

namespace Controls {
    // D-pad: hardware → logical (all flipped on PXN-V10)
    inline constexpr SDL_GameControllerButton DPAD_UP    = SDL_CONTROLLER_BUTTON_DPAD_DOWN;
    inline constexpr SDL_GameControllerButton DPAD_DOWN  = SDL_CONTROLLER_BUTTON_DPAD_UP;
    inline constexpr SDL_GameControllerButton DPAD_LEFT  = SDL_CONTROLLER_BUTTON_DPAD_RIGHT;
    inline constexpr SDL_GameControllerButton DPAD_RIGHT = SDL_CONTROLLER_BUTTON_DPAD_LEFT;

    // Face buttons (not flipped, just aliased for clarity)
    inline constexpr SDL_GameControllerButton CONFIRM = SDL_CONTROLLER_BUTTON_A;
    inline constexpr SDL_GameControllerButton BACK    = SDL_CONTROLLER_BUTTON_B;
    inline constexpr SDL_GameControllerButton WARP    = SDL_CONTROLLER_BUTTON_Y;
    inline constexpr SDL_GameControllerButton WEAPON  = SDL_CONTROLLER_BUTTON_X;

    // Shoulder buttons
    inline constexpr SDL_GameControllerButton LB = SDL_CONTROLLER_BUTTON_LEFTSHOULDER;
    inline constexpr SDL_GameControllerButton RB = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER;

    // Stick clicks
    inline constexpr SDL_GameControllerButton LEFT_STICK  = SDL_CONTROLLER_BUTTON_LEFTSTICK;
    inline constexpr SDL_GameControllerButton RIGHT_STICK = SDL_CONTROLLER_BUTTON_RIGHTSTICK;

    // System buttons
    inline constexpr SDL_GameControllerButton START = SDL_CONTROLLER_BUTTON_START;
    inline constexpr SDL_GameControllerButton SELECT = SDL_CONTROLLER_BUTTON_BACK;
    inline constexpr SDL_GameControllerButton GUIDE = SDL_CONTROLLER_BUTTON_GUIDE;

    // ===== Analog Axes =====
    // PXN-V10 axis mapping (via virtual Xbox controller):
    //   Steering wheel → Left Stick X (ABS_X)
    //   Gas pedal      → Left Trigger (ABS_Z)
    //   Clutch pedal   → Right Trigger (ABS_RZ)
    //   Brake pedal    → Right Stick Y (ABS_RY)
    //   Left paddle    → Left Stick Y (ABS_Y)   → pitch down
    //   Right paddle   → Right Stick X (ABS_RX)  → pitch up

    inline constexpr SDL_GameControllerAxis STEERING   = SDL_CONTROLLER_AXIS_LEFTX;
    inline constexpr SDL_GameControllerAxis GAS        = SDL_CONTROLLER_AXIS_TRIGGERLEFT;
    inline constexpr SDL_GameControllerAxis CLUTCH     = SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
    inline constexpr SDL_GameControllerAxis BRAKE      = SDL_CONTROLLER_AXIS_RIGHTY;
    inline constexpr SDL_GameControllerAxis PADDLE_LEFT  = SDL_CONTROLLER_AXIS_LEFTY;   // pitch down
    inline constexpr SDL_GameControllerAxis PADDLE_RIGHT = SDL_CONTROLLER_AXIS_RIGHTX;  // pitch up

    // Helper: is this button a d-pad button? (checks raw SDL value)
    inline bool isDpad(SDL_GameControllerButton btn) {
        return btn == SDL_CONTROLLER_BUTTON_DPAD_UP ||
               btn == SDL_CONTROLLER_BUTTON_DPAD_DOWN ||
               btn == SDL_CONTROLLER_BUTTON_DPAD_LEFT ||
               btn == SDL_CONTROLLER_BUTTON_DPAD_RIGHT;
    }
}
