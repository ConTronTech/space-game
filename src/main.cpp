// Space Flight Simulator
// SDL2 + OpenGL 2.1 + SDL2_ttf + SDL2_mixer

#include "core/game_state.h"
#include "systems/sound.h"
#include "core/physics.h"
#include "core/input/input_handler.h"
#include "combat/weapons_update.h"
#include "core/render.h"
#include "ui/hud/cockpit_screens.h"
#include "ship/ship_loader.h"
#include "ui/quickbar/quick_action_bar.h"

// ============ GLOBAL DEFINITIONS ============
Ship ship;
InputState input;
Starfield starfield;
HUD hud;
Cockpit cockpit;
ObjMesh shipModel;
bool useObjCockpit = false;
bool showDefaultUI = true;
CockpitScreens cockpitScreens;
QuickActionBar quickBar;
StarSystem starSystem;
AsteroidField asteroidField;
StationField stationField;
WeaponSystem weapons;
ParticleSystem particles;
Skybox skybox;
Inventory inventory;
bool fireHeld = false;
bool gamePaused = false;
PauseMenu pauseMenu;
UIManager uiManager;
GameMenu gameMenu;
unsigned int currentSystemSeed = 0;
float gameTime = 0.0f;
float baseFOV = 100.0f;
float currentFOV = 100.0f;
float masterVolume = 80.0f;
float sfxVolume = 80.0f;
float engineVolume = 50.0f;
bool fullscreen = true;
bool running = true;
bool debugMode = false;
bool debugCamera = false;
float debugCamAngle = 0.0f;
float debugCamPitch = 0.2f;
float debugCamDist = 5.0f;

// Direct ore collection on asteroid destroy
void collectOreFromAsteroid(OreType ore, float radius) {
    int amount;
    if (radius < 5.0f)        amount = 1 + rand() % 3;
    else if (radius < 15.0f)  amount = 3 + rand() % 5;
    else if (radius < 30.0f)  amount = 8 + rand() % 12;
    else                      amount = 15 + rand() % 20;
    int added = inventory.addOre(ore, amount);
    printf("[CARGO] +%d %s (total: %d/%d)\n", added, ORE_TABLE[ore].name,
           inventory.totalOre(), inventory.capacity);
    if (added < amount) {
        printf("[CARGO] FULL! Lost %d %s\n", amount - added, ORE_TABLE[ore].name);
        uiManager.popup("CARGO FULL", POPUP_WARNING, 2.0f);
    }
}

// ============ MAIN ============
int main(int argc, char* argv[]) {
    srand((unsigned)time(nullptr));

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    if (TTF_Init() < 0) {
        fprintf(stderr, "TTF_Init failed: %s\n", TTF_GetError());
        return 1;
    }

    input.init();

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    Uint32 winFlags = SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN;
    if (fullscreen) winFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;

    SDL_Window* window = SDL_CreateWindow("Space Flight Sim",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H, winFlags);
    if (!window) {
        fprintf(stderr, "Window failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_GLContext glCtx = SDL_GL_CreateContext(window);
    SDL_GL_SetSwapInterval(1);

    initSounds();
    ship.init();
    ship.position = Vec3(0, 200, 3000);
    ship.spawnPosition = ship.position;
    weapons.init();
    particles.init();
    starfield.init();
    hud.init(SCREEN_W, SCREEN_H);
    cockpit.init(SCREEN_W, SCREEN_H);

    // Scan and load ships
    ShipRegistry shipRegistry;
    shipRegistry.scan("assets/models/ship/");

    // Load preferred ship (ShipV2), fallback to first available
    {
        int idx = shipRegistry.find("ShipV2");
        if (idx < 0 && !shipRegistry.ships.empty()) idx = 0;

        if (idx >= 0 && shipRegistry.load(idx, shipModel, showDefaultUI)) {
            useObjCockpit = true;
            printf("[SHIP] Using ship '%s', showDefaultUI=%s\n",
                   shipRegistry.ships[idx].name, showDefaultUI ? "true" : "false");

            // Initialize cockpit HUD screens from @HUD- tagged materials
            if (!shipModel.hudScreens.empty()) {
                cockpitScreens.init(shipModel.hudScreens);
                cockpitScreens.ship = &ship;
                cockpitScreens.system = &starSystem;
                cockpitScreens.asteroids = &asteroidField;
                cockpitScreens.weapons = &weapons;
                cockpitScreens.fontSmall = hud.fontSmall;
                cockpitScreens.fontMed = hud.fontMed;
                cockpitScreens.screenW = SCREEN_W;
                cockpitScreens.screenH = SCREEN_H;
            }
        }
    }
    currentSystemSeed = (unsigned int)time(nullptr);
    starSystem.generate(currentSystemSeed);

    // Load skybox
    IMG_Init(IMG_INIT_PNG);
    skybox.scanAll("assets/skybox/bkg");
    skybox.loadRandom();

    // Generate asteroid belts, planet clusters, and outer rim
    {
        std::vector<float> orbits, radii;
        for (const auto& p : starSystem.planets) {
            orbits.push_back(p.orbitRadius);
            radii.push_back(p.radius);
        }
        asteroidField.generate(starSystem.sun.position, orbits, radii, starSystem.planets, currentSystemSeed + 42);
        printf("[ASTEROIDS] %d belts generated\n", (int)asteroidField.belts.size());
        for (const auto& b : asteroidField.belts)
            printf("  Belt: %.0f-%.0f, %d rocks\n", b.innerRadius, b.outerRadius, (int)b.asteroids.size());
    }

    // Load and generate stations
    stationField.loadModels();
    stationField.generate(starSystem.planets, currentSystemSeed);

    // Wire up game menu (tab bar)
    gameMenu.bind(&inventory, &ship, &starSystem, &stationField);
    gameMenu.popups = &uiManager.popups;
    gameMenu.init();

    // Wire up pause menu callbacks
    pauseMenu.sdlWindow = window;
    pauseMenu.fovRef = &baseFOV;
    pauseMenu.masterVolRef = &masterVolume;
    pauseMenu.sfxVolRef = &sfxVolume;
    pauseMenu.engineVolRef = &engineVolume;
    pauseMenu.fullscreenRef = &fullscreen;
    pauseMenu.debugRef = &debugMode;
    pauseMenu.onResume = [&]() {
        pauseMenu.toggle();
        gamePaused = false;
    };
    pauseMenu.onSave = [&](const std::string& filename) {
        if (saveGame(ship, inventory, currentSystemSeed, skybox.loadedIdx,
                     (int)weapons.current, gameTime, &starSystem, filename.c_str())) {
            pauseMenu.showStatus("GAME SAVED", true);
        } else {
            pauseMenu.showStatus("SAVE FAILED", false);
        }
    };
    pauseMenu.onLoad = [&](const std::string& filename) {
        unsigned int loadSeed = 0;
        int loadSkybox = -1, loadWeapon = 0;
        float loadTime = 0;
        if (loadGame(ship, inventory, loadSeed, loadSkybox, loadWeapon, loadTime, &starSystem, filename.c_str())) {
            if (loadSeed != currentSystemSeed) {
                currentSystemSeed = loadSeed;
                starSystem.generate(currentSystemSeed);
                std::vector<float> orbits, radii;
                for (const auto& p : starSystem.planets) {
                    orbits.push_back(p.orbitRadius);
                    radii.push_back(p.radius);
                }
                asteroidField.generate(starSystem.sun.position, orbits, radii,
                                       starSystem.planets, currentSystemSeed + 42);
                stationField.generate(starSystem.planets, currentSystemSeed);
            }
            if (loadSkybox >= 0 && loadSkybox < (int)skybox.sets.size())
                skybox.loadSet(loadSkybox);
            weapons.current = (WeaponType)loadWeapon;
            gameTime = loadTime;
            pauseMenu.showStatus("GAME LOADED", true);
        } else {
            pauseMenu.showStatus("LOAD FAILED", false);
        }
    };
    pauseMenu.onExit = [&]() { running = false; };
    pauseMenu.cheatOres = [&]() {
        for (int i = 0; i < ORE_COUNT; i++) inventory.addOre((OreType)i, 20);
        printf("[CHEAT] +20 of all ores\n");
    };
    pauseMenu.cheatFuel = [&]() {
        ship.warpFuel = 100.0f;
        printf("[CHEAT] Warp fuel maxed\n");
    };
    pauseMenu.cheatHP = [&]() {
        ship.hp = 100.0f + ship.maxHpBonus;
        printf("[CHEAT] HP restored\n");
    };
    pauseMenu.cheatGod = [&]() {
        printf("[CHEAT] God mode %s\n", pauseMenu.godMode ? "ON" : "OFF");
    };
    pauseMenu.onRecalibrate = [&]() {
        input.wheel.startRecalibration();
    };
    pauseMenu.isWheelConnected = [&]() -> bool {
        return input.wheel.gamepad != nullptr || input.wheel.joystick != nullptr;
    };

    // Register quick action bar actions
    quickBar.addInstant("REFUEL", [&]() {
        // Available if have warp fuel cell in inventory
        for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
            if (inventory.items[i] == ITEM_WARP_FUEL_CELL && inventory.itemCounts[i] > 0)
                return true;
        }
        return false;
    }, [&]() {
        if (ship.warpFuel >= Ship::MAX_WARP_FUEL) {
            uiManager.popup("WARP TANK FULL", POPUP_WARNING, 2.0f);
            return;
        }
        for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
            if (inventory.items[i] == ITEM_WARP_FUEL_CELL && inventory.itemCounts[i] > 0) {
                inventory.useItem(i);
                ship.warpFuel = fminf(ship.warpFuel + 25.0f, Ship::MAX_WARP_FUEL);
                uiManager.popup("WARP FUEL +25", POPUP_INFO, 2.0f);
                return;
            }
        }
    });

    quickBar.addInstant("REPAIR", [&]() {
        // Available if have repair kit in inventory
        for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
            if (inventory.items[i] == ITEM_REPAIR_KIT && inventory.itemCounts[i] > 0)
                return true;
        }
        return false;
    }, [&]() {
        if (ship.hp >= ship.effectiveMaxHP()) {
            uiManager.popup("HULL INTEGRITY FULL", POPUP_WARNING, 2.0f);
            return;
        }
        for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
            if (inventory.items[i] == ITEM_REPAIR_KIT && inventory.itemCounts[i] > 0) {
                inventory.useItem(i);
                ship.hp = fminf(ship.hp + 30.0f, ship.effectiveMaxHP());
                uiManager.popup("HP +30", POPUP_INFO, 2.0f);
                return;
            }
        }
    });

    quickBar.addToggle("SHIELDS", [&]() {
        // Available if we have a shield installed OR have a generator in inventory
        if (ship.hasShield) return true;
        for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
            if (inventory.items[i] == ITEM_SHIELD_GENERATOR && inventory.itemCounts[i] > 0)
                return true;
        }
        return false;
    }, [&]() {
        if (ship.hasShield) {
            // Toggle on/off
            ship.shieldEnabled = !ship.shieldEnabled;
            uiManager.popup(ship.shieldEnabled ? "SHIELDS ONLINE" : "SHIELDS OFFLINE", POPUP_INFO, 2.0f);
        } else {
            // Install new shield generator from inventory
            for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
                if (inventory.items[i] == ITEM_SHIELD_GENERATOR && inventory.itemCounts[i] > 0) {
                    inventory.useItem(i);
                    ship.hasShield = true;
                    ship.shieldEnabled = true;
                    ship.shield = 200.0f;
                    uiManager.popup("SHIELD GENERATOR INSTALLED", POPUP_INFO, 2.0f);
                    return;
                }
            }
        }
    }, [&]() -> bool { return ship.shieldEnabled; });

    quickBar.addToggle("SCANNER", [&]() {
        // Available if scanner is installed OR we have one in inventory
        if (ship.oreScannerInstalled) return true;
        for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
            if (inventory.items[i] == ITEM_ORE_SCANNER && inventory.itemCounts[i] > 0)
                return true;
        }
        return false;
    }, [&]() {
        if (ship.oreScannerInstalled) {
            // Toggle on/off
            ship.oreScanner = !ship.oreScanner;
            uiManager.popup(ship.oreScanner ? "ORE SCANNER ON" : "ORE SCANNER OFF", POPUP_INFO, 2.0f);
        } else {
            // Install from inventory (one-time, permanent)
            for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
                if (inventory.items[i] == ITEM_ORE_SCANNER && inventory.itemCounts[i] > 0) {
                    inventory.useItem(i);
                    ship.oreScannerInstalled = true;
                    ship.oreScanner = true;
                    uiManager.popup("ORE SCANNER INSTALLED", POPUP_INFO, 2.0f);
                    return;
                }
            }
        }
    }, [&]() -> bool { return ship.oreScanner; });

    quickBar.addInstant("SWAP WPN", [&]() { return true; }, [&]() {
        weapons.cycleWeapon();
        uiManager.popup(weaponName(weapons.current), POPUP_INFO, 1.5f);
    }, 0.3f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);

    Uint32 lastTick = SDL_GetTicks();

    while (running) {
        Uint32 now = SDL_GetTicks();
        float dt = (now - lastTick) / 1000.0f;
        if (dt > 0.05f) dt = 0.05f;
        lastTick = now;
        gameTime += dt;

        handleInput(dt, window);

        if (!gamePaused) {
            updatePhysics(dt);
            updateWeapons(dt);

            // Engine exhaust particles
            {
                Vec3 eFwd = ship.orientation.forward();
                Vec3 eUp = ship.orientation.up();
                Vec3 eRgt = ship.orientation.right();
                particles.emitExhaust(dt, ship.position, eFwd, eUp, eRgt,
                                      ship.velocity, ship.orbitVelocity,
                                      ship.throttle, ship.brake, ship.warping);
                particles.update(dt);
            }

            pauseMenu.update(dt);
            gameMenu.update(dt);
            quickBar.update(dt);
            uiManager.update(dt);
            updateSounds();
        }

        render(dt, window);
    }

    // Cleanup
    skybox.cleanup();
    IMG_Quit();
    cleanupSounds();
    hud.cleanup();
    input.cleanup();
    SDL_GL_DeleteContext(glCtx);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
