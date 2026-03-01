#pragma once
// Keyboard binding definitions
// Change keys here, everything else picks them up.

#include <SDL2/SDL.h>

namespace Keyboard {
    // ===== Flight (continuous — checked via SDL_GetKeyboardState scancode) =====
    inline constexpr SDL_Scancode PITCH_UP   = SDL_SCANCODE_W;
    inline constexpr SDL_Scancode PITCH_DOWN = SDL_SCANCODE_S;
    inline constexpr SDL_Scancode YAW_LEFT   = SDL_SCANCODE_A;
    inline constexpr SDL_Scancode YAW_RIGHT  = SDL_SCANCODE_D;
    inline constexpr SDL_Scancode ROLL_LEFT  = SDL_SCANCODE_Q;
    inline constexpr SDL_Scancode ROLL_RIGHT = SDL_SCANCODE_E;
    inline constexpr SDL_Scancode THROTTLE   = SDL_SCANCODE_LSHIFT;
    inline constexpr SDL_Scancode BRAKE      = SDL_SCANCODE_LCTRL;
    inline constexpr SDL_Scancode STABILIZER = SDL_SCANCODE_Z;

    // ===== Actions (event — checked via SDLK keycode) =====
    inline constexpr SDL_Keycode FIRE        = SDLK_k;
    inline constexpr SDL_Keycode WARP        = SDLK_x;
    inline constexpr SDL_Keycode ORBIT_LOCK  = SDLK_c;
    inline constexpr SDL_Keycode DOCK        = SDLK_b;

    // ===== Menus =====
    inline constexpr SDL_Keycode PAUSE       = SDLK_p;
    inline constexpr SDL_Keycode GAME_MENU   = SDLK_i;
    inline constexpr SDL_Keycode MAP         = SDLK_m;
    inline constexpr SDL_Keycode QUIT        = SDLK_ESCAPE;

    // ===== Menu Navigation =====
    inline constexpr SDL_Keycode NAV_UP      = SDLK_UP;
    inline constexpr SDL_Keycode NAV_DOWN    = SDLK_DOWN;
    inline constexpr SDL_Keycode NAV_LEFT    = SDLK_LEFT;
    inline constexpr SDL_Keycode NAV_RIGHT   = SDLK_RIGHT;
    inline constexpr SDL_Keycode NAV_UP2     = SDLK_w;      // WASD alternative
    inline constexpr SDL_Keycode NAV_DOWN2   = SDLK_s;
    inline constexpr SDL_Keycode NAV_LEFT2   = SDLK_a;
    inline constexpr SDL_Keycode NAV_RIGHT2  = SDLK_d;
    inline constexpr SDL_Keycode CONFIRM     = SDLK_RETURN;
    inline constexpr SDL_Keycode BACK        = SDLK_BACKSPACE;

    // ===== Debug =====
    inline constexpr SDL_Keycode DEBUG_MODE  = SDLK_F1;
    inline constexpr SDL_Keycode DEBUG_CAM   = SDLK_F2;
    inline constexpr SDL_Keycode CHEAT_ORES  = SDLK_F3;
    inline constexpr SDL_Keycode FULLSCREEN  = SDLK_F11;

    // ===== Debug Camera (continuous — scancodes) =====
    inline constexpr SDL_Scancode DCAM_LEFT  = SDL_SCANCODE_LEFT;
    inline constexpr SDL_Scancode DCAM_RIGHT = SDL_SCANCODE_RIGHT;
    inline constexpr SDL_Scancode DCAM_UP    = SDL_SCANCODE_UP;
    inline constexpr SDL_Scancode DCAM_DOWN  = SDL_SCANCODE_DOWN;
    inline constexpr SDL_Scancode DCAM_IN    = SDL_SCANCODE_EQUALS;
    inline constexpr SDL_Scancode DCAM_IN2   = SDL_SCANCODE_KP_PLUS;
    inline constexpr SDL_Scancode DCAM_OUT   = SDL_SCANCODE_MINUS;
    inline constexpr SDL_Scancode DCAM_OUT2  = SDL_SCANCODE_KP_MINUS;

    // Helper: is this a nav key? (for menu input routing)
    inline bool isNavKey(SDL_Keycode k) {
        return k == NAV_UP || k == NAV_DOWN || k == NAV_LEFT || k == NAV_RIGHT ||
               k == NAV_UP2 || k == NAV_DOWN2 || k == NAV_LEFT2 || k == NAV_RIGHT2 ||
               k == CONFIRM || k == BACK;
    }

    inline bool isUp(SDL_Keycode k)    { return k == NAV_UP || k == NAV_UP2; }
    inline bool isDown(SDL_Keycode k)  { return k == NAV_DOWN || k == NAV_DOWN2; }
    inline bool isLeft(SDL_Keycode k)  { return k == NAV_LEFT || k == NAV_LEFT2; }
    inline bool isRight(SDL_Keycode k) { return k == NAV_RIGHT || k == NAV_RIGHT2; }
}
