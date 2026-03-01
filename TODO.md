# Space Game -- TODO

## Completed
- [x] SDL2 + OpenGL 2.1 + SDL2_ttf + SDL2_mixer scaffold
- [x] Quaternion-based 6DOF flight model (no drag -- space physics)
- [x] PXN-V10 wheel + pedals mapped with auto-calibration (2s min-tracking)
- [x] 5% steering deadzone, input smoothing + drift on release
- [x] Procedural star system: random sun type/color, 3-8 planets with moons, rings, orbit lines
- [x] OpenGL lighting: sun as point light illuminating planets
- [x] F1 debug mode, F2 debug camera, F3 cheat (resources), F11 fullscreen
- [x] Engine hum sound (scales with throttle)
- [x] Scaled orbital distances + slowed planet/moon speeds (Kepler-based)
- [x] Orbit lock system (LEFT JSB / C key) -- 2000m range, 50 m/s limit, smooth braking
- [x] 3D fighter cockpit -- canopy, console, dynamic sun lighting, two-sided + fill
- [x] Asteroid system -- belts, planet clusters, outer rim, icosphere meshes (16 pooled)
- [x] Starfield: 4000 stars at 500K radius
- [x] Consolidated 3-section bottom HUD panel
- [x] Collision detection -- asteroids, planets, moons, sun, stations
- [x] HP system -- 100 HP, speed-based damage, sun = instant death, slow regen
- [x] Death/respawn -- 3s timer, red overlay, full state reset
- [x] Weapon system -- Blaster, Mining beam, Missile (A=fire, X=swap)
- [x] Missile lock-on -- raycast from crosshair, distance-scaled margin, red diamond reticle
- [x] Asteroid destruction -- 8 ore types, HP by size, white hit flash, medium+ split
- [x] Engine exhaust particles -- orange thrust, red brake, blue-white warp
- [x] Warp drive (Y button / X key) -- 2000 m/s, fuel system, auto-disengage
- [x] Skybox system -- dynamic folder scanner, JSON config per set for UV orientation
- [x] Phase 2: World Feel -- warp visuals, procedural sounds, planet atmospheres
- [x] Inventory system -- 400 unit cargo, 8 ores, 16 item slots with stacking
- [x] Crafting system -- 8 recipes, A button/Enter to craft, green/red flash feedback
- [x] Item usage -- all consumables functional
- [x] Shield system -- 200 HP disposable, no regen, no HUD bar, geodesic wireframe visual
- [x] Planet mesh system -- icosphere, FBM noise, 6 terrain types, precomputed colors
- [x] Goldilocks zone -- terrain type by orbital distance, visible green ring on system map
- [x] Multi-biome planet coloring -- 6-band height, polar caps, volcanic lava, gas giant bands
- [x] Pause system + menu -- RESUME, SAVE, LOAD, EXIT
- [x] Save/Load system -- JSON format, seed-based system regeneration
- [x] Planet LOD -- 4 levels, pre-generated at startup, distance-based swap
- [x] Asteroid LOD -- icosphere-based, FBM noise, craters, 2 LOD levels, 16 pooled meshes
- [x] Lighting overhaul -- dual system (sun GL_LIGHT0 + ship spotlight GL_LIGHT1), dark ambient
- [x] 10x planetary scale -- sun 800-2000, planets 150-1200, orbits 20K-80K apart
- [x] OBJ model loader -- v/vn/f parsing, MTL material colors, auto-normals, bounds
- [x] Station system -- orbital + planetary, OBJ models, generation, rendering
- [x] Station docking -- B button dock/undock, speed limit, orientation lock
- [x] Planetary stations -- lat/lon surface placement, rotate with planet gravity
- [x] Station HUD markers -- yellow-green squares, pulsing dock range, brackets
- [x] Station system map integration -- labels on selected planet, type indicators
- [x] Station collision detection
- [x] Save/load dock state persistence

### Codebase Refactor (Complete)
- [x] main.cpp split into modular source files
- [x] Headers organized: core/, combat/, systems/, ship/, ui/, world/
- [x] `include/core/game_state.h` -- centralized globals and config constants
- [x] `goto render` replaced with proper `if (!gamePaused)` control flow
- [x] OBJ loader moved to `include/core/obj_loader.h`
- [x] `Quat::fromAxes()` added to math_utils.h

### UI Framework (Complete)
- [x] `include/ui/ui_framework.h` -- modular UI system:
  - UIColors, UIScreen (resolution scaling), UIText, UIDraw (rendering primitives)
  - UIElement (Text, Button, Slider, Toggle, Bar, Grid, List, Separator, Spacer, Custom)
  - UIPanel (auto-layout, navigation, anchor/offset system, fixed size support)
  - UIWindow (panel manager, dimming, status messages)
  - UITabBar (horizontal tabs, two-level focus: tab row vs content)
  - UIPopupManager (INFO/WARNING/URGENT, auto-dismiss, stackable)
  - UISubContentRegistry (callable panels by name)
  - UIManager (window stack, input blocking, popup overlay)
- [x] Pause menu rebuilt on framework -- 5 views (Main/Save/Load/Settings)
  - Unlimited saves (`save_YYYYMMDD_HHMMSS.json`), directory scan, newest-first
  - Settings: FOV, volumes, fullscreen, debug, cheats, wheel calibration
  - Callback pattern (onSave/onLoad/onResume/onExit)
- [x] Game menu (`include/ui/tabs/game_menu.h`) -- UITabBar with 5 tabs:
  - CARGO: inventory grid (left-aligned), cargo bar, item use on confirm
  - CRAFTING: scrollable recipe list, ingredient display, craft on confirm
  - MAP: system map with planet orbits, selection, ship marker, station info
  - SCANNER: placeholder
  - MODULES: placeholder
- [x] Unified cursor system -- ONE selection cursor across tab bar and content
- [x] Fixed-size UI panel -- 700x550 content area, no size fluctuation between tabs
- [x] Notification popups moved to top-left, stacking downward with accent line
- [x] Sun death auto-dismisses popup on respawn
- [x] Popup system wired into gameplay events throughout

### Quick Action Bar (Complete)
- [x] D-pad UP opens, L/R scroll, A activate, DOWN/timeout close
- [x] 5 actions: REFUEL, REPAIR, SHIELDS, SCANNER, SWAP WPN
- [x] Greyed out when unavailable, cooldown overlay, pulse highlight on selected
- [x] A button blocked from firing weapons while bar is open
- [x] Keyboard support (arrow keys when no menu open)
- [x] Centered on screen (uses HUD overlay coordinate space)
- [x] REFUEL/REPAIR show "TANK FULL"/"HULL FULL" popup if already maxed (still available if item exists)
- [x] SHIELDS: install from inventory (consumes item, hasShield=true), then toggle on/off freely
  - hasShield + shieldEnabled both persisted in save file
  - Shield destroyed (0 HP) resets hasShield, need new generator
- [x] SCANNER: one-time permanent install from inventory (oreScannerInstalled=true), then toggle on/off
  - oreScannerInstalled + oreScanner toggle state both persisted in save file
  - Crafting UI shows "ALREADY INSTALLED" greyed out if scanner already installed
  - Crafting blocked for installed upgrades

### Input System Overhaul (Complete)
- [x] `include/core/input/controls.h` -- unified controller button/axis mapping (PXN-V10 quirks)
- [x] `include/core/input/keyboard.h` -- unified keyboard bindings (primary input, always active)
- [x] `include/core/input/wheel.h` -- PXN-V10 wheel handler (secondary input)
  - Gamepad/joystick lifecycle (init, hot-plug connect/disconnect)
  - Smart calibration: 1s settle (skip SDL init zeros), 0.5s sampling, all-zero detection
  - Calibrates all 5 axes: gas, clutch, brake, pitch-down paddle, pitch-up paddle
  - remapTrigger() for all axes (gas/clutch included, not just brake/paddles)
  - `confirmed` flag -- only overrides keyboard after button press or sane calibration
  - Full state reset on disconnect (calibration, rest values, confirmed flag)
  - Manual recalibration via `startRecalibration()` (wired to pause menu settings)
- [x] `include/core/input/input_state.h` -- thin wrapper combining keyboard + wheel
  - Keyboard reads first (always), wheel overrides second (if confirmed)
  - Reference aliases for backward compat
- [x] Zero raw SDL constants outside controls.h/keyboard.h
- [x] Old `invUI`/`systemMap` globals replaced by `gameMenu`
- [x] LB/RB always roll, even with menu open -- never switch tabs

### HUD Rework (Complete)
- [x] Bottom HUD -- 3 even-split containers (flight data, detection, ship status)
- [x] FOV default changed to 100
- [x] HUD screen size updated each frame from SDL_GL_GetDrawableSize
- [x] Stripped popup-handled text from HUD (TOO FAST, IMPACT, etc.)
- [x] Status indicators above container for persistent states (WARP/DOCKED/ORBIT)

### Cockpit Screen System (Complete)
- [x] OBJ loader detects `@HUD-` material tags, extracts screen quads separately
- [x] `HudScreen` struct -- quad corners, normal, center, width/height from OBJ geometry
- [x] `CockpitScreens` renderer (`include/ui/hud/cockpit_screens.h`):
  - 3D vector font with filled quad strokes (thick/bold, readable)
  - Bilinear UV interpolation for text/bar placement on angled quads
  - `thickLine()` draws each segment as a filled quad with proper perpendicular width
  - `fillRect()` for bars and dots on screen plane
  - `drawBar()` with background, fill, border
- [x] @HUD-INFO screen -- SPD, HDG/PIT, THR/STB/BRK, XYZ coordinates
- [x] @HUD-SYSTEMS screen -- HP bar, warp fuel bar, shield status, weapon + missiles
- [x] @HUD-RADAR screen -- proximity radar (circle, crosshair, asteroid/planet/sun dots)
- [x] Screens rendered in 3D view space, directly on model geometry
- [x] `glDepthMask(GL_FALSE)` for proper text layering

### Ship Config System (Complete)
- [x] `ship.json` per ship -- name, model filename, showDefaultUI flag, screen list
- [x] `ShipRegistry` (`include/ship/ship_loader.h`) -- scans `assets/models/ship/` subfolders
  - Parses ship.json, finds ships by name, loads by index
  - Dynamic: drop a folder with ship.json + OBJ = new ship in game
- [x] `showDefaultUI` flag -- false hides bottom HUD overlay (cockpit screens handle data)
- [x] Ship folder structure: `assets/models/ship/{shipv1,shipv2}/` each self-contained
- [x] ShipV2 loaded by default (3 cockpit screens, no default UI)
- [x] ShipV1 preserved (no screens, uses default HUD overlay)

### Build
```
g++ -std=c++17 -O2 -o space_game src/main.cpp src/core/*.cpp src/core/input/*.cpp src/combat/*.cpp src/systems/*.cpp -I include -lSDL2 -lSDL2_ttf -lSDL2_mixer -lSDL2_image -lGL -lGLU -lm
```

---

## Current -- Remaining UI Rework (See UI_REWORK.md)
- [ ] Base HUD context-awareness -- on-foot mode (future)
- [ ] Task list -- top right, dynamic add/remove/complete
- [ ] Sub-content slots -- callable panels reusable across tabs

## Next -- Game Loops (See GAME_LOOPS.md)
Priority order:
1. [ ] Anomalies + Scanner -- procedural POI, directional ping, scan-to-reveal
2. [ ] Blueprint unlocks -- found at anomalies, gate crafting progression
3. [ ] Ore tiers by zone -- risk/reward mining (common->rare->exotic by distance)
4. [ ] Solar flares -- 30s warning, shadow-check, damage pulse
5. [ ] Distress beacons + black boxes -- breadcrumbs to content
6. [ ] Cargo pods -- drifting loot, time-sensitive interception
7. [ ] Ship modules -- slot system, meaningful tradeoffs
8. [ ] Defense turrets at derelicts -- automated threats
9. [ ] Solar wind + gravity assists -- physics-based travel rewards
10. [ ] Mining drones -- automation multiplier
11. [ ] Environmental zones -- radiation, nebula, magnetic anomalies
12. [ ] Asteroid storms -- chaos events
13. [ ] Satellite/probe network -- scanner expansion
14. [ ] Comets -- rare timed events with exotic materials

## Phase 5: Combat & AI
- [ ] Enemy ships -- AI pirates, patrol routes, aggro range
- [ ] Ship-to-ship combat -- enemies fire back, evasion
- [ ] Targeting system -- cycle through enemies, lead indicator
- [ ] Loot drops from enemy ships

## Phase 6: Multi-System
- [ ] Jump gates / hyperspace -- travel between star systems
- [ ] Galaxy map -- overview of discovered systems
- [ ] Procedural galaxy -- multiple systems with trade routes

## In Progress
- [ ] Dock rotation fix -- ship orientation on planetary stations

## File Structure
```
include/
  core/
    input/
      controls.h        <- controller button/axis mappings (PXN-V10 quirks)
      keyboard.h        <- keyboard bindings (primary input)
      wheel.h           <- PXN-V10 wheel handler (secondary input, smart calibration)
      input_state.h     <- InputState wrapper (keyboard + wheel combined)
      input_handler.h   <- handleInput() declaration
    game_state.h        <- globals hub
    math_utils.h        <- Vec3, Quat, matrix helpers
    obj_loader.h        <- OBJ/MTL parser + @HUD- screen extraction
    physics.h           <- physics update declaration
    render.h            <- render function declaration
  ship/
    ship.h              <- Ship struct, flight model, hasShield/oreScannerInstalled
    ship_loader.h       <- ShipRegistry, ship.json parser, dynamic ship loading
    cockpit.h           <- procedural cockpit geometry (fallback)
  combat/
    weapons.h           <- weapon types, WeaponSystem struct
    particles.h         <- particle effects
    weapons_update.h    <- weapon update declaration
  systems/
    savegame.h          <- save/load functions
    sound.h             <- audio generation
  ui/
    ui_framework.h      <- base UI system
    quickbar/
      quick_action_bar.h <- D-pad quick action overlay
    data/
      inventory.h       <- Inventory struct, ore/item types
      recipes.h         <- crafting recipes
    hud/
      hud.h             <- flight HUD overlay (hidden when showDefaultUI=false)
      cockpit_screens.h <- @HUD- screen renderer (3D vector font on model quads)
    pause/
      pause_menu.h      <- pause menu (framework-based, settings + wheel calibrate)
    tabs/
      game_menu.h       <- tab bar manager
      cargo_tab.h       <- inventory grid tab
      crafting_tab.h    <- recipe list tab (greys out installed upgrades)
      map_tab.h         <- system map tab
      placeholder_tab.h <- stub for future tabs
      tab_common.h      <- shared types (DisplaySlot, sync)
  world/
    asteroids.h         <- asteroid fields, destruction
    planet_mesh.h       <- icosphere terrain generation
    skybox.h            <- skybox loader/renderer
    starfield.h         <- background star particles
    starsystem.h        <- StarSystem, planets, moons, orbits
    stations.h          <- StationField, orbital/planetary stations
src/
  main.cpp              <- init, game loop, cleanup
  core/
    input/
      input_handler.cpp <- SDL event handling
    physics.cpp         <- collision, proximity, orbit, docking
    render.cpp          <- all rendering
  combat/
    weapons_update.cpp  <- weapons, missiles, mining beam
  systems/
    sound.cpp           <- audio management
assets/
  models/
    ship/
      shipv1/           <- V1 ship (no cockpit screens, uses default HUD)
        ship.json
        ship.obj
        low-polly-ship.mtl
      shipv2/           <- V2 ship (3 cockpit screens, hides default HUD)
        ship.json
        ShipV2.obj
        ShipV2.mtl
    stations/
      orbital/station.obj
      planetary/station.obj
  skybox/               <- skybox texture sets
  saves/                <- save files (save_YYYYMMDD_HHMMSS.json)
```

## Architecture Notes
- StarSystem self-contained for multi-system support
- Ship: 200 m/s normal, 2000 m/s warp, accel 40, brake 60
- No drag -- speed persists until brake/clutch
- Asteroid meshes pooled (16 shapes)
- Weapons track targets by belt/asteroid index
- ASCII only for HUD text (unicode breaks TTF rendering)
- Planet meshes: icosphere with precomputed colors, terrain by orbital zone
- Shield: hasShield (installed) + shieldEnabled (toggled) + shield HP, all persisted
- Ore scanner: oreScannerInstalled (permanent) + oreScanner (toggled), both persisted
- Save system: regenerates world from stored seed
- Station orientation: ship copies exact quaternion when docked
- Source split: game_state.h has extern globals, each .cpp includes it
- Controls: all mappings in controls.h (controller) and keyboard.h (keyboard)
- Input priority: keyboard always active (primary), wheel overrides only when confirmed (secondary)
- Wheel calibration: smart settle-then-sample, skips SDL init zeros, manual recalibrate in settings
- UI: one cursor system, two-level focus (tab bar vs content), fixed-size panels
- Ships: each ship is a folder with ship.json + OBJ/MTL, registry scans on startup
- Cockpit screens: @HUD- material tags in OBJ, 3D vector font rendered on quad geometry
- showDefaultUI: per-ship flag controls whether bottom HUD overlay shows
- HUD screen size synced to drawable size each frame (supports resolution changes)
