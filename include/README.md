# Include Files

## Core
- `math_utils.h` -- Vec3, Quat, math helpers
- `input.h` -- controller/keyboard input state + auto-calibration

## Ship & Player
- `ship.h` -- ship physics, HP, warp, orbit lock
- `cockpit.h` -- procedural cockpit (legacy, replaced by OBJ model)
- `obj_loader.h` -- OBJ + MTL model loader

## World
- `starsystem.h` -- sun, planets, moons, lighting, atmospheres
- `planet_mesh.h` -- icosphere terrain mesh with LOD
- `asteroids.h` -- asteroid belts, ore types, LOD meshes
- `starfield.h` -- background star points
- `skybox.h` -- cubemap skybox loader

## Combat & Effects
- `weapons.h` -- blaster, mining beam, missiles
- `particles.h` -- engine exhaust, hit effects

## UI & Menus
- `hud.h` -- heads-up display, markers, bars
- `inventory.h` -- cargo/item data
- `inventory_ui.h` -- inventory/crafting overlay
- `pause_menu.h` -- pause menu with save slots
- `system_map.h` -- top-down star system view

## Systems
- `savegame.h` -- JSON save/load
