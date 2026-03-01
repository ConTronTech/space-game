# UI Rework Plan

## Core System: Modular UI Framework

### Architecture
- **Window-based** — every UI element is a window (panel, menu, popup, HUD widget)
- **Dynamic sizing** — windows resize based on their content (items, text, buttons)
- **Screen-aware** — detects resolution, scales/repositions automatically
- **Stackable** — windows layer on top of each other, top window captures input
- **Function buttons** — buttons are defined with a label + callback, no hardcoded behavior

### Window Definition
Each window needs:
- Title (optional)
- Position anchor (center, top-left, bottom-right, etc.)
- Child elements (text, buttons, grids, bars, lists, sub-windows)
- Auto-layout (vertical stack, horizontal stack, grid)
- Padding/margins
- Background style (solid, transparent, bordered)
- Input mode (blocks game input when open, or overlay)

### Element Types
- **Text** — label, dynamic value, color, font size
- **Button** — label + callback function, highlight on select, keyboard/controller navigable
- **Bar** — fill bar (HP, fuel, etc.), color, min/max
- **Grid** — rows x cols of slots (inventory, modules, etc.)
- **List** — scrollable vertical list (save files, blueprints, etc.)
- **Separator** — horizontal line divider
- **Sub-window** — nested window (opens inside parent)

### Screen Detection
- Query SDL drawable size each frame
- All positions use normalized anchors + pixel offsets
- Font sizes scale with resolution bracket (720p / 1080p / 1440p / 4K)

---

## Phase 1: Pause Menu Rework

### Current State
- Hardcoded 4 options (RESUME, SAVE, LOAD, EXIT)
- Fixed 8 save slots
- No settings
- Magic pixel positions everywhere

### New Pause Menu

```
IF PAUSED:

+---------------------------+
|       PAUSED              |
+---------------------------+
|   > RESUME                |
|     SAVE GAME             |
|     LOAD GAME             |
|     SETTINGS              |
|     EXIT                  |
+---------------------------+
```

### RESUME
- Closes pause menu, resumes game

### SAVE GAME (sub-menu)
```
+---------------------------+
|       SAVE GAME           |
+---------------------------+
|   [NEW SAVE]              |
|   Save 1 - 03/01 12:30   |
|   Save 2 - 02/28 22:15   |
|   Save 3 - 02/25 18:00   |
|   ...                     |
|   (scrollable)            |
+---------------------------+
|   [B] Back                |
+---------------------------+
```
- **Dynamic save list** — scans saves/ directory, shows all found
- **No slot limit** — create as many saves as you want
- **NEW SAVE** option at top — creates timestamped save file
- **Overwrite** — selecting existing save overwrites it
- **Shows** — save name, date/time, system seed info

### LOAD GAME (sub-menu)
```
+---------------------------+
|       LOAD GAME           |
+---------------------------+
|   Save 1 - 03/01 12:30   |
|   Save 2 - 02/28 22:15   |
|   Save 3 - 02/25 18:00   |
|   ...                     |
|   (scrollable)            |
+---------------------------+
|   [B] Back                |
+---------------------------+
```
- Same dynamic list as save, minus NEW SAVE option
- Select to load

### SETTINGS (sub-menu)
```
+---------------------------+
|       SETTINGS            |
+---------------------------+
|   FOV        [ 75 ]  -/+ |
|   Master Vol [ 80 ]  -/+ |
|   SFX Vol    [ 80 ]  -/+ |
|   Engine Vol [ 50 ]  -/+ |
|   Fullscreen [  ON ]      |
|   Debug Mode [ OFF ]      |
|   --- CHEATS ---          |
|   +20 All Ores            |
|   Max Fuel                |
|   Full HP                 |
|   God Mode   [ OFF ]      |
+---------------------------+
|   [B] Back                |
+---------------------------+
```
- **FOV** — adjustable slider/value (60-120)
- **Volume controls** — master, SFX, engine hum separate
- **Fullscreen toggle**
- **Debug mode toggle** (F1 equivalent)
- **Cheat buttons** — for testing, all in one place

### EXIT
- Exits game without saving (no confirmation needed — you chose not to save)

---

---

## Core System: Stackable Menu Bar (Tab Template)

### Concept
One unified menu opened with one button. Tabs across the top switch content. Adding a new game system = adding a new tab. No new menu infrastructure needed.

```
+=========================================================+
| PLAYER INV | SHIP INV | CRAFTING | MAP | SCANNER | +    |
+=========================================================+
|                                                         |
|            (content area swaps per tab)                  |
|                                                         |
|                                                         |
+=========================================================+
```

### How It Works
- **Single open/close** — one button opens the menu bar (BACK / I key)
- **Tab bar** — horizontal row of labeled tabs at the top
- **D-pad left/right** (or Q/E) to switch tabs
- **D-pad up/down** (or W/S) to navigate within the active tab's content
- **Active tab** — highlighted, content below changes instantly
- **Each tab** — registers itself with: name, content draw function, input handler
- **Blank tab slot** — reserved `+` tab for future systems (does nothing until registered)

### Tab Registration
```
menuBar.addTab("PLAYER INV", drawPlayerInv, handlePlayerInvInput);
menuBar.addTab("SHIP INV",   drawShipInv,   handleShipInvInput);
menuBar.addTab("CRAFTING",   drawCrafting,   handleCraftingInput);
menuBar.addTab("MAP",        drawMap,        handleMapInput);
menuBar.addTab("SCANNER",    drawScanner,    handleScannerInput);
```

Adding a new system later:
```
menuBar.addTab("DRONES", drawDrones, handleDronesInput);
```
That's it. Tab appears, content works.

### Tab Content Types
Each tab's content area uses the same modular window elements:
- Grids (inventory slots, module slots)
- Lists (save files, blueprints, scan results)
- Info panels (item details, ship stats)
- Buttons (craft, equip, deploy, etc.)

### Input Flow
1. Menu closed → game input active
2. Open menu → tab bar captures input
3. Left/right → switch tab
4. Up/down/A/B → routed to active tab's handler
5. Close menu → back to game

### Sub-Content Slots (Nested Tabs / Split Panels)
Tabs can have their own internal content slots — sub-panels that swap independently.

```
+=========================================================+
| PLAYER INV | SHIP INV | CRAFTING | MAP | SCANNER | +    |
+=========================================================+
|  [ INV ]  [ UPGRADES ]                                  |
+---------------------------------------------------------+
|                                                         |
|   (sub-content swaps based on sub-tab)                  |
|                                                         |
+=========================================================+
```

**SHIP INV tab has 2 sub-slots:**
- **INV** — ship cargo (ore, items, consumables)
- **UPGRADES** — installed modules, swap/remove/add

**Sub-content is a callable function**, not hardcoded to one tab. Any tab can call any sub-content panel:

```
// SHIP INV tab calls its own inventory
drawSubContent("SHIP_INV");

// CRAFTING tab calls ship inventory AS a sub-panel alongside crafting grid
drawSubContent("SHIP_INV");   // left side: what you have
drawSubContent("CRAFTING");   // right side: recipes + pick-and-place
```

### Pick-and-Place Crafting
The crafting sub-content uses a pick-and-place scheme:
- Left panel: ship inventory (callable via `drawSubContent("SHIP_INV")`)
- Right panel: crafting grid / recipe list
- Select item from inventory → place into recipe slot → craft
- Same interaction model everywhere: select, confirm, done

### Why Callable Sub-Content Matters
- **Reuse** — ship inventory panel written once, used in SHIP INV tab, CRAFTING tab, TRADE tab (later)
- **Consistency** — same layout, same controls wherever it appears
- **Future-proof** — drone management needs inventory? Call `drawSubContent("SHIP_INV")` + `drawSubContent("DRONE_CARGO")`

### Sub-Content Registry
```
registerSubContent("SHIP_INV",   drawShipInvContent,   handleShipInvInput);
registerSubContent("UPGRADES",   drawUpgradesContent,  handleUpgradesInput);
registerSubContent("CRAFTING",   drawCraftingContent,   handleCraftingInput);
registerSubContent("PLAYER_INV", drawPlayerInvContent,  handlePlayerInvInput);
```

Any tab can compose itself from any combination of sub-content panels.

---

### What This Replaces
- Current inventory UI (becomes PLAYER INV tab)
- Current crafting panel (becomes CRAFTING tab)
- Current system map (becomes MAP tab)
- Future: scanner, modules, drones, trade — all just new tabs

---

---

## Core System: OBJ Material Tags (In-World HUD Screens)

### Concept
Ship cockpit OBJ model has faces tagged with special material names. At runtime, those faces become dynamic screens that display game data — speed, fuel, radar, system warnings. The content mapped to each screen is defined in a JSON file alongside the model.

### Material Tag Format
```
@HUD-<SCREEN_NAME>
```
Examples in Blender material names:
- `@HUD-INFO` — primary info screen (speed, altitude, HP)
- `@HUD-SYSTEMS` — ship systems (fuel, shield, warp, heat)
- `@HUD-RADAR` — minimap / proximity display
- `@HUD-COMMS` — messages, warnings, beacon signals
- `@HUD-AUX1` — extra screen (ship-dependent)

### How It Works
1. **OBJ loader** parses materials — any name starting with `@HUD-` is flagged as a dynamic screen
2. **Faces with that material** are stored separately — position, normal, UV bounds
3. **JSON config** (same folder as OBJ) maps each tag to a content function:

```json
// assets/models/ship/screens.json
{
  "screens": [
    {
      "tag": "@HUD-INFO",
      "content": "FLIGHT_DATA",
      "layout": "vertical",
      "elements": ["speed", "altitude", "heading", "hp_bar"]
    },
    {
      "tag": "@HUD-SYSTEMS",
      "content": "SHIP_SYSTEMS",
      "layout": "vertical",
      "elements": ["fuel_bar", "warp_bar", "shield_status", "heat_gauge"]
    },
    {
      "tag": "@HUD-RADAR",
      "content": "PROXIMITY_RADAR",
      "layout": "custom",
      "range": 2000
    }
  ]
}
```

### Modularity
- **Different ships = different screens** — one ship has 1 screen, another has 3. JSON defines what's where.
- **Same content system** — content functions are registered globally, JSON just assigns them to tagged faces
- **Content is callable** — same `drawSubContent()` pattern as the menu tabs
- **Screen count is dynamic** — loader counts how many `@HUD-` materials exist, no hardcoded limit

### Rendering Pipeline
1. Draw cockpit OBJ normally (opaque pass)
2. For each `@HUD-` tagged face group:
   - Calculate screen quad from face vertices (world-space plane)
   - Render content to texture (FBO) or draw directly in screen-space projected onto the quad
   - Apply slight emissive glow (screens are self-lit, not affected by sun lighting)

### Content Registry
```
registerScreenContent("FLIGHT_DATA",     drawFlightData);
registerScreenContent("SHIP_SYSTEMS",    drawShipSystems);
registerScreenContent("PROXIMITY_RADAR", drawProximityRadar);
registerScreenContent("COMMS_LOG",       drawCommsLog);
```

### What Tags Look Like in Blender
- Create material named `@HUD-INFO`
- Assign it to the faces of the screen mesh in the cockpit
- Give it a bright color (placeholder — gets overwritten at runtime)
- Export OBJ — material name preserved in MTL file

### Fallback
If no JSON config found, `@HUD-` faces render with a default "NO SIGNAL" static pattern. Ship still works, screens just aren't configured.

---

---

## Core System: Base HUD (Always-On Overlay)

### Concept
The base HUD is what the player ALWAYS sees — in cockpit, outside ship, no matter what. It's the bare minimum info layer that exists independent of cockpit screens. If the ship has `@HUD-` screens, detailed data lives there. The base HUD stays minimal.

### Why Modular
- **In cockpit with screens** — base HUD is minimal (crosshair, warnings only). Screens handle the rest.
- **In cockpit, no screens** — base HUD expands to show flight data, fuel, HP (fallback mode)
- **Outside ship** (future: EVA, station walk) — base HUD shows player status, no ship data
- **Context switches automatically** — no hardcoded "if in ship draw this"

### Base HUD Elements

#### Always Visible
- **Crosshair** — center dot/reticle
- **Warning popups** — bottom center, stackable, auto-dismiss
- **Task list** — top right corner, current objectives

#### Context: In Ship (with screens)
- Crosshair only
- Warnings/popups
- Task list
- Everything else is on cockpit screens

#### Context: In Ship (no screens / fallback)
- Crosshair
- Speed / heading — bottom center
- HP bar — bottom left
- Fuel / warp — bottom right
- Warnings/popups
- Task list

#### Context: Outside Ship (future)
- Crosshair
- Player HP
- O2 / suit status
- Warnings/popups
- Task list

### Warning / Info Popup System
```
+----------------------------------+
|  ⚠ SOLAR FLARE IN 30s           |  ← urgent, red, stays until resolved
|  ℹ Ore Scanner: Titanium nearby  |  ← info, cyan, fades after 5s
|  ⚠ TOO FAST TO DOCK             |  ← warning, yellow, fades after 2s
+----------------------------------+
```
- **Stackable** — multiple popups queue vertically
- **Priority levels** — URGENT (red, persistent), WARNING (yellow, timed), INFO (cyan, short fade)
- **Auto-dismiss** — timed popups fade out, urgent stays until condition clears
- **Dynamic call:**
```
hud.popup("SOLAR FLARE IN 30s", POPUP_URGENT);
hud.popup("Titanium nearby", POPUP_INFO, 5.0f);
hud.popup("TOO FAST TO DOCK", POPUP_WARNING, 2.0f);
```
Replaces all current hardcoded warning text (lockTooFast, dockTooFast, etc.)

### Task / Mission List
```
  TASKS
  ─────────────
  ◆ Mine 10 Titanium  [7/10]
  ◇ Find anomaly signal
  ◇ Return to STN 2
```
- **Top right corner**, subtle, doesn't block gameplay
- **Dynamic add/remove/update:**
```
hud.addTask("Mine 10 Titanium", 7, 10);
hud.addTask("Find anomaly signal");
hud.completeTask(0);
```
- **Auto-tracks** from game systems (anomaly scanner, crafting goals, etc.)
- **Collapsible** — button to minimize to just "TASKS (3)" if player wants clean screen

### HUD Mode — Ship JSON Flag
The ship's JSON config controls whether the default HUD overlay shows:

```json
// assets/models/ship/ship.json
{
  "showDefaultUI": false,
  "screens": [ ... ]
}
```

- `"showDefaultUI": false` — ship has cockpit screens, base HUD is minimal (crosshair + popups + tasks only)
- `"showDefaultUI": true` — ship has no screens, base HUD shows full flight data overlay
- **Outside ship** (future) — always shows on-foot HUD regardless of flag

One flag. No auto-detection magic. You decide per ship what the player sees.

---

---

## Core System: Quick Action Bar (D-Pad Flight UI)

### Concept
D-pad is unused during flight. Use it for a quick-action popup — instant access to common functions without opening a full menu. Ship keeps flying while you use it.

### Controls
- **D-PAD UP** — opens the quick action bar
- **D-PAD LEFT / RIGHT** — scroll through actions
- **A / confirm** — activate selected action
- **D-PAD DOWN** — close the bar

### Layout
```
                      [ selected ]
    REFUEL | HOLD TO WARP | SCAN | OPEN LOGS | DEPLOY DRONE
                           ^^^^
                        highlighted
```
- Horizontal bar, center screen, semi-transparent
- Selected item highlighted / enlarged
- Does NOT pause the game — ship keeps moving, you keep flying
- Auto-closes after action or timeout (5s no input)

### Action Types
- **Instant** — tap A, happens now (REFUEL, SCAN, DEPLOY)
- **Hold** — hold A to charge/activate (HOLD TO WARP — replaces Y button?)
- **Toggle** — tap to turn on/off (SHIELDS, ORE SCANNER)
- **Open** — opens a sub-panel (OPEN LOGS → shows comms history overlay)

### Action Registry (Dynamic)
```
quickBar.addAction("REFUEL",        ACTION_INSTANT, onRefuel);
quickBar.addAction("WARP",          ACTION_HOLD,    onWarpHold, onWarpRelease);
quickBar.addAction("SCAN",          ACTION_INSTANT, onScan);
quickBar.addAction("OPEN LOGS",     ACTION_OPEN,    onOpenLogs);
quickBar.addAction("DEPLOY DRONE",  ACTION_INSTANT, onDeployDrone);
quickBar.addAction("SHIELDS",       ACTION_TOGGLE,  onToggleShields);
```

Adding new actions later = one line. Bar auto-expands.

### Context Awareness
- Some actions only available in certain states:
  - REFUEL — only if you have fuel canisters
  - DEPLOY DRONE — only if you have a drone
  - DOCK — only when near a station
- Unavailable actions greyed out or hidden

---

## Pending Sections
- HUD rework
- Per-tab content specs (inventory layout, crafting layout, etc.)
- Station/Trade UI (docked-only tab?)
- Scanner UI tab
- Module system UI tab

*Waiting for Contolis specs on each*
