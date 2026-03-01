#include "core/game_state.h"
#include "core/input/input_handler.h"
#include "core/input/controls.h"
#include "core/input/keyboard.h"
#include "systems/sound.h"
#include "ui/quickbar/quick_action_bar.h"

// Helper: popup with format string
static void notify(const char* msg, UIPopupPriority p = POPUP_INFO, float dur = 0) {
    uiManager.popup(msg, p, dur);
}

void handleInput(float dt, SDL_Window* window) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
            case SDL_QUIT: running = false; break;

            case SDL_KEYUP:
                if (ev.key.keysym.sym == Keyboard::FIRE) {
                    fireHeld = false;
                    weapons.stopFiring();
                }
                break;

            case SDL_KEYDOWN: {
                auto key = ev.key.keysym.sym;

                // Escape = close menu or exit
                if (key == Keyboard::QUIT) {
                    if (gameMenu.open) gameMenu.toggle();
                    else running = false;
                }

                // Pause menu
                if (key == Keyboard::PAUSE && !gameMenu.open) {
                    pauseMenu.toggle();
                    gamePaused = pauseMenu.open;
                    printf("[GAME] %s\n", gamePaused ? "PAUSED" : "RESUMED");
                }

                // Pause menu navigation
                if (pauseMenu.open) {
                    if (Keyboard::isUp(key))    pauseMenu.navigateUp();
                    if (Keyboard::isDown(key))  pauseMenu.navigateDown();
                    if (Keyboard::isLeft(key))  pauseMenu.adjustLeft();
                    if (Keyboard::isRight(key)) pauseMenu.adjustRight();
                    if (key == Keyboard::CONFIRM) pauseMenu.select();
                    if (key == Keyboard::BACK)    pauseMenu.back();
                }

                // Game menu toggle
                if (key == Keyboard::GAME_MENU && !pauseMenu.open) {
                    gameMenu.toggle();
                    if (gameMenu.open) gameMenu.syncInventory();
                }

                // Map shortcut
                if (key == Keyboard::MAP && !pauseMenu.open && !gameMenu.open) {
                    gameMenu.toggle();
                    if (gameMenu.open) {
                        gameMenu.tabBar.activeTab = 2;
                        gameMenu.tabBar.rebuildContent();
                    }
                }

                // Game menu navigation
                if (gameMenu.open) {
                    if (Keyboard::isUp(key))    gameMenu.handleUp();
                    if (Keyboard::isDown(key))  gameMenu.handleDown();
                    if (Keyboard::isLeft(key))  gameMenu.handleLeft();
                    if (Keyboard::isRight(key)) gameMenu.handleRight();
                    if (key == Keyboard::CONFIRM) gameMenu.handleConfirm();
                    if (key == Keyboard::BACK) {
                        if (!gameMenu.handleBack()) gameMenu.toggle();
                    }
                }

                // Quick action bar (keyboard — arrow keys when no menu open)
                if (!gameMenu.open && !pauseMenu.open) {
                    quickBar.handleInput(
                        Keyboard::isRight(key) ? 1 : Keyboard::isLeft(key) ? -1 : 0,
                        Keyboard::isUp(key),
                        Keyboard::isDown(key),
                        key == Keyboard::CONFIRM && quickBar.open
                    );
                }

                // Fire
                if (key == Keyboard::FIRE && !gameMenu.open && !quickBar.open) {
                    fireHeld = true;
                }

                // Warp
                if (key == Keyboard::WARP && !gameMenu.open) {
                    ship.warping = !ship.warping;
                    if (ship.warping && ship.warpFuel <= 0) ship.warping = false;
                    if (ship.warping && ship.orbitLocked) {
                        ship.orbitLocked = false;
                        ship.orbitTargetIdx = -1;
                    }
                    printf("[WARP] %s (fuel=%.0f)\n", ship.warping ? "ENGAGED" : "DISENGAGED", ship.warpFuel);
                    notify(ship.warping ? "WARP DRIVE ENGAGED" : "WARP DRIVE DISENGAGED");
                }

                // Orbit lock
                if (key == Keyboard::ORBIT_LOCK && !gameMenu.open) {
                    constexpr float LOCK_MAX_SPEED = 50.0f;
                    if (ship.orbitLocked) {
                        ship.orbitLocked = false;
                        ship.orbitTargetIdx = -1;
                        notify("ORBIT LOCK DISENGAGED");
                    } else if (ship.nearPlanet && fabsf(ship.speed) <= LOCK_MAX_SPEED) {
                        ship.orbitLocked = true;
                        ship.orbitTargetIdx = ship.nearPlanetIdx;
                        ship.orbitBraking = true;
                        ship.orbitBrakeTimer = 2.5f;
                        char nbuf[64]; snprintf(nbuf, 64, "ORBIT LOCKED - PLANET %d", ship.nearPlanetIdx + 1);
                        notify(nbuf);
                    } else if (ship.nearPlanet) {
                        ship.lockTooFast = true;
                        ship.lockTooFastTimer = 2.0f;
                        notify("TOO FAST TO LOCK", POPUP_WARNING);
                    }
                }

                // Dock/undock
                if (key == Keyboard::DOCK && !gameMenu.open && !pauseMenu.open) {
                    if (ship.docked) {
                        ship.docked = false;
                        int idx = ship.dockedStationIdx;
                        ship.dockedStationIdx = -1;
                        Vec3 upBoost = ship.orientation.up();
                        ship.velocity = upBoost * 30.0f;
                        printf("[DOCK] Undocked from station %d\n", idx + 1);
                        notify("UNDOCKED");
                    } else if (ship.nearStation) {
                        float spd = ship.velocity.length();
                        if (spd <= Station::DOCK_SPEED_LIMIT) {
                            ship.docked = true;
                            ship.dockedStationIdx = ship.nearStationIdx;
                            ship.velocity = Vec3(0, 0, 0);
                            ship.speed = 0;
                            ship.warping = false;
                            ship.orbitLocked = false;
                            ship.orbitTargetIdx = -1;
                            printf("[DOCK] Docked at station %d\n", ship.nearStationIdx + 1);
                            char nbuf[64]; snprintf(nbuf, 64, "DOCKED - STATION %d", ship.nearStationIdx + 1);
                            notify(nbuf);
                        } else {
                            ship.dockTooFast = true;
                            ship.dockTooFastTimer = 2.0f;
                            notify("TOO FAST TO DOCK", POPUP_WARNING);
                        }
                    }
                }

                // Debug keys
                if (key == Keyboard::DEBUG_MODE) debugMode = !debugMode;
                if (key == Keyboard::DEBUG_CAM) {
                    debugCamera = !debugCamera;
                    printf("[DEBUG CAM] %s\n", debugCamera ? "ON" : "OFF");
                }
                if (key == Keyboard::CHEAT_ORES) {
                    for (int i = 0; i < ORE_COUNT; i++) inventory.addOre((OreType)i, 20);
                    printf("[CHEAT] +20 of all ores\n");
                    if (gameMenu.open) gameMenu.syncInventory();
                }
                if (key == Keyboard::FULLSCREEN) {
                    fullscreen = !fullscreen;
                    SDL_SetWindowFullscreen(window,
                        fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
                }
                break;
            }

            case SDL_CONTROLLERBUTTONUP: {
                auto btn = (SDL_GameControllerButton)ev.cbutton.button;
                if (btn == Controls::LB) input.lbHeld = false;
                if (btn == Controls::RB) input.rbHeld = false;
                if (btn == Controls::CONFIRM) {
                    fireHeld = false;
                    weapons.stopFiring();
                }
                break;
            }

            case SDL_CONTROLLERBUTTONDOWN: {
                auto btn = (SDL_GameControllerButton)ev.cbutton.button;
                input.controllerConfirmed = true; // real controller is present
                printf("[BTN] Button pressed: %d (%s)\n", btn,
                       SDL_GameControllerGetStringForButton(btn));

                // LB/RB — roll
                if (btn == Controls::LB) input.lbHeld = true;
                if (btn == Controls::RB) input.rbHeld = true;

                // START = pause menu
                if (btn == Controls::START && !gameMenu.open) {
                    pauseMenu.toggle();
                    gamePaused = pauseMenu.open;
                    printf("[GAME] %s\n", gamePaused ? "PAUSED" : "RESUMED");
                }

                // Pause menu controller navigation
                if (pauseMenu.open) {
                    if (btn == Controls::DPAD_UP)    pauseMenu.navigateUp();
                    if (btn == Controls::DPAD_DOWN)  pauseMenu.navigateDown();
                    if (btn == Controls::DPAD_LEFT)  pauseMenu.adjustLeft();
                    if (btn == Controls::DPAD_RIGHT) pauseMenu.adjustRight();
                    if (btn == Controls::CONFIRM)    pauseMenu.select();
                    if (btn == Controls::BACK)       pauseMenu.back();
                }

                // SELECT = toggle game menu
                if (btn == Controls::SELECT && !pauseMenu.open) {
                    gameMenu.toggle();
                    if (gameMenu.open) gameMenu.syncInventory();
                }

                // GUIDE = open game menu to MAP tab
                if (btn == Controls::GUIDE && !pauseMenu.open && !gameMenu.open) {
                    gameMenu.toggle();
                    if (gameMenu.open) {
                        gameMenu.tabBar.activeTab = 2;
                        gameMenu.tabBar.rebuildContent();
                    }
                }

                // Game menu controller navigation
                if (gameMenu.open) {
                    if (btn == Controls::DPAD_UP)    gameMenu.handleUp();
                    if (btn == Controls::DPAD_DOWN)  gameMenu.handleDown();
                    if (btn == Controls::DPAD_LEFT)  gameMenu.handleLeft();
                    if (btn == Controls::DPAD_RIGHT) gameMenu.handleRight();
                    if (btn == Controls::CONFIRM)    gameMenu.handleConfirm();
                    if (btn == Controls::BACK) {
                        if (!gameMenu.handleBack()) gameMenu.toggle();
                    }
                }

                // Quick action bar (D-PAD when no menu is open)
                if (!gameMenu.open && !pauseMenu.open) {
                    quickBar.handleInput(
                        (btn == Controls::DPAD_RIGHT) ? 1 : (btn == Controls::DPAD_LEFT) ? -1 : 0,
                        btn == Controls::DPAD_UP,
                        btn == Controls::DPAD_DOWN,
                        btn == Controls::CONFIRM && quickBar.open
                    );
                }

                // B = dock/undock (not while in menu, not while quick bar open)
                if (btn == Controls::BACK && !gameMenu.open && !pauseMenu.open) {
                    if (ship.docked) {
                        ship.docked = false;
                        int idx = ship.dockedStationIdx;
                        ship.dockedStationIdx = -1;
                        Vec3 upBoost = ship.orientation.up();
                        ship.velocity = upBoost * 30.0f;
                        printf("[DOCK] Undocked from station %d\n", idx + 1);
                        notify("UNDOCKED");
                    } else if (ship.nearStation) {
                        float spd = ship.velocity.length();
                        if (spd <= Station::DOCK_SPEED_LIMIT) {
                            ship.docked = true;
                            ship.dockedStationIdx = ship.nearStationIdx;
                            ship.velocity = Vec3(0, 0, 0);
                            ship.speed = 0;
                            ship.warping = false;
                            ship.orbitLocked = false;
                            ship.orbitTargetIdx = -1;
                            printf("[DOCK] Docked at station %d\n", ship.nearStationIdx + 1);
                            char nbuf[64]; snprintf(nbuf, 64, "DOCKED - STATION %d", ship.nearStationIdx + 1);
                            notify(nbuf);
                        } else {
                            ship.dockTooFast = true;
                            ship.dockTooFastTimer = 2.0f;
                            notify("TOO FAST TO DOCK", POPUP_WARNING);
                        }
                    }
                }

                // A = fire weapon (not while in menu or quick bar)
                if (btn == Controls::CONFIRM && !gameMenu.open && !pauseMenu.open && !quickBar.open) {
                    fireHeld = true;
                }

                // Y = toggle warp drive
                if (btn == Controls::WARP && !gameMenu.open) {
                    ship.warping = !ship.warping;
                    if (ship.warping && ship.warpFuel <= 0) ship.warping = false;
                    if (ship.warping && ship.orbitLocked) {
                        ship.orbitLocked = false;
                        ship.orbitTargetIdx = -1;
                    }
                    printf("[WARP] %s (fuel=%.0f)\n", ship.warping ? "ENGAGED" : "DISENGAGED", ship.warpFuel);
                    notify(ship.warping ? "WARP DRIVE ENGAGED" : "WARP DRIVE DISENGAGED");
                }

                // X = cycle weapon
                if (btn == Controls::WEAPON && !gameMenu.open) {
                    weapons.cycleWeapon();
                    printf("[WEAPON] Switched to: %s\n", weaponName(weapons.current));
                    char nbuf[64]; snprintf(nbuf, 64, "WEAPON: %s", weaponName(weapons.current));
                    notify(nbuf);
                }

                // LEFT STICK = toggle orbit lock
                if (btn == Controls::LEFT_STICK && !gameMenu.open) {
                    constexpr float LOCK_MAX_SPEED = 50.0f;
                    if (ship.orbitLocked) {
                        ship.orbitLocked = false;
                        ship.orbitTargetIdx = -1;
                        printf("[ORBIT] Lock disengaged\n");
                        notify("ORBIT LOCK DISENGAGED");
                    } else if (ship.nearPlanet && fabsf(ship.speed) <= LOCK_MAX_SPEED) {
                        ship.orbitLocked = true;
                        ship.orbitTargetIdx = ship.nearPlanetIdx;
                        ship.orbitBraking = true;
                        ship.orbitBrakeTimer = 2.5f;
                        ship.lockTooFast = false;
                        printf("[ORBIT] Locked to planet %d\n", ship.nearPlanetIdx + 1);
                        char nbuf[64]; snprintf(nbuf, 64, "ORBIT LOCKED - PLANET %d", ship.nearPlanetIdx + 1);
                        notify(nbuf);
                    } else if (ship.nearPlanet) {
                        ship.lockTooFast = true;
                        ship.lockTooFastTimer = 2.0f;
                        notify("TOO FAST TO LOCK", POPUP_WARNING);
                    }
                }
                break;
            }

            case SDL_CONTROLLERDEVICEADDED:
                input.onControllerAdded(ev.cdevice.which);
                break;
            case SDL_CONTROLLERDEVICEREMOVED:
                input.onControllerRemoved(ev.cdevice.which);
                break;
        }
    }

    // Auto-calibrate: track minimum axis values over first 2 seconds
    input.calibrate();
}
