#pragma once

// Space Flight Simulator — shared state and config constants

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_image.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <cmath>

#include "core/math_utils.h"
#include "core/input/input_state.h"
#include "ship/ship.h"
#include "ship/cockpit.h"
#include "core/obj_loader.h"
#include "world/starsystem.h"
#include "world/stations.h"
#include "world/asteroids.h"
#include "world/starfield.h"
#include "world/skybox.h"
#include "combat/weapons.h"
#include "combat/particles.h"
#include "ui/hud/hud.h"
#include "ui/data/inventory.h"
#include "ui/pause/pause_menu.h"
#include "ui/tabs/game_menu.h"
#include "systems/savegame.h"

// ============ CONFIG ============
constexpr int SCREEN_W = 1280;
constexpr int SCREEN_H = 720;
extern float baseFOV;          // settable base FOV (default 100)
constexpr float NEAR_PLANE = 0.1f;
constexpr float FAR_PLANE = 1000000.0f;

// ============ EXTERN GLOBALS ============
extern Ship ship;
extern InputState input;
extern Starfield starfield;
extern HUD hud;
extern Cockpit cockpit;
extern ObjMesh shipModel;
extern bool useObjCockpit;
extern bool showDefaultUI;  // false = cockpit screens handle HUD data, true = fallback overlay

// Cockpit screens (defined in main.cpp)
struct CockpitScreens;
extern CockpitScreens cockpitScreens;

// Quick action bar (defined in main.cpp)
struct QuickActionBar;
extern QuickActionBar quickBar;
extern StarSystem starSystem;
extern AsteroidField asteroidField;
extern StationField stationField;
extern WeaponSystem weapons;
extern ParticleSystem particles;
extern Skybox skybox;
extern Inventory inventory;
extern bool fireHeld;
extern bool gamePaused;
extern PauseMenu pauseMenu;
extern UIManager uiManager;
extern GameMenu gameMenu;
extern unsigned int currentSystemSeed;
extern float gameTime;
extern float currentFOV;

// Volume settings (0-100)
extern float masterVolume;
extern float sfxVolume;
extern float engineVolume;
extern bool fullscreen;
extern bool running;
extern bool debugMode;
extern bool debugCamera;
extern float debugCamAngle;
extern float debugCamPitch;
extern float debugCamDist;

// Shared helper
void collectOreFromAsteroid(OreType ore, float radius);
