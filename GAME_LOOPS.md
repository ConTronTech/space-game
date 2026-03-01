# Space Game — Loop Design

## Philosophy
Space Engineers physics + No Man's Sky gameplay systems. No NPCs required. You vs the universe.

## Main Loop (The Spine)
```
Explore → Discover → Gather → Craft → Upgrade → Push Deeper → Repeat
```
Every sub-loop feeds back into this. Every action should either progress you forward or create tension about going forward.

---

## Sub-Loops (Sine Waves)

### 1. Survival Pressure — The Clock
**Purpose:** You can never just sit. Always a reason to move.

- **Fuel decay** — warp fuel depletes, normal fuel slowly ticks down even idling (life support)
- **Hull degradation** — micro-impacts in asteroid fields, radiation near certain planets
- **Oxygen zones** — some areas require crafted O2 tanks (deep space, gas giant proximity)
- **Heat/Cold** — close to sun = heat tick, far from sun = cold tick. Goldilocks zone is safe

**Feeds main loop:** Need resources to survive → forces exploration and gathering

**Implementation:**
- Passive fuel drain (tiny, but adds up)
- Environmental damage zones (radiation, heat, cold) with visual warnings
- Crafted consumables: Fuel Canister (exists), O2 Tank, Heat Shield, Rad Filter

---

### 2. Risk/Reward Mining — The Gamble
**Purpose:** "One more haul" addiction. Every trip is a bet.

- **Ore quality tiers** — Common (safe zones) → Rare (dangerous zones) → Exotic (death zones)
- **Deep belts** — denser asteroids, richer ore, but harder to navigate, more collision risk
- **Sun mining** — closest orbits have exotic materials, but heat damage is real
- **Cargo limit tension** — 400 units fills up. Do you dump common ore for that rare find?
- **Asteroid storms** — timed events, massive spawns, rich ore but chaos

**Feeds main loop:** Rare ore → better recipes → better gear → access deeper zones

**Implementation:**
- Ore rarity by zone (already have 8 types — assign tiers by distance from sun)
- Environmental hazard overlays (already have collision + sun death)
- Storm events on a timer (random interval, warning on HUD)
- Ore scanner upgrade: shows quality before mining

---

### 3. Discovery — The Curiosity Hook
**Purpose:** "What's over there?" Every system has secrets.

- **Anomalies** — procedural points of interest per star system
  - Derelict ships (lootable, no crew — just floating wrecks)
  - Asteroid caves (hollow asteroids with rare deposits inside)
  - Signal sources (scan to reveal blueprint/location)
  - Ancient structures (on planet surfaces, later)
- **Scanner gameplay** — ore scanner doubles as anomaly detector
  - Passive: blips on HUD at long range
  - Active: hold scan to reveal details, drains energy
- **Blueprints** — found at anomalies, unlock new crafting recipes
  - Can't craft everything from the start
  - Discovery gates progression naturally

**Feeds main loop:** Discoveries → new blueprints → new craftable items → new capabilities

**Implementation:**
- Anomaly spawner per star system (seed-based, 3-8 per system)
- Simple anomaly types: floating container (loot), signal beacon (blueprint), dense ore cluster (jackpot)
- Scanner ping on HUD (directional indicator + distance)
- Blueprint unlock system (list of locked recipes, anomalies drop unlock keys)

---

### 4. Ship Progression — The Build
**Purpose:** Your ship is YOU. Every upgrade is a choice, not just a stat bump.

- **Module slots** — limited number, tradeoffs required
  - Engine: faster but more fuel burn
  - Cargo bay: more space but heavier (slower accel)
  - Shield gen: protection but power drain
  - Scanner: better range but takes a slot
  - Armor plating: more HP but heavier
- **No "best" loadout** — mining build ≠ exploration build ≠ combat build
- **Crafted from gathered materials** — full circle back to mining

**Feeds main loop:** Gathering → crafting modules → changing how you play → accessing new content

**Implementation:**
- Module slot system (start with 4, find more at anomalies)
- Each module: name, stats, resource cost
- Equip/unequip in inventory UI (already have the grid)
- Stats dynamically affect ship (already have accel, max speed, fuel, HP)

---

### 5. Environmental Hazards — The Tension
**Purpose:** The universe fights back. Planning matters.

- **Solar flares** — periodic, damages everything in system not behind a planet
  - Warning: 30s countdown, find shadow or take damage
  - Creates emergent gameplay: positioning, timing trips
- **Asteroid storms** — dense fast-moving rocks, high collision risk, but ore-rich
- **Radiation belts** — around certain planets, need shielding to pass through
- **Nebula zones** — reduced visibility, scanner interference, but rare materials
- **Gravity wells** — near planets/sun, affects trajectory (already have collision)

**Feeds main loop:** Hazards gate content → need crafted protection → need resources → explore more

**Implementation:**
- Solar flare timer (random 3-8 min interval, 30s warning, 10s damage pulse)
- Shadow check: raycast ship→sun, if planet between = safe
- Radiation/nebula as zone spheres with entry/exit detection
- Visual effects: screen tint, particle overlay, HUD warning

---

## Progression Flow

```
Early Game (System 1):
  Mine common ore → craft basic items → survive → find anomalies → get blueprints
  
Mid Game (Systems 2-3):
  Better gear → deeper mining → rare ore → ship modules → harder zones
  
Late Game (Systems 4+):
  Exotic materials → advanced modules → environmental mastery → ???
```

## The "One More..." Moments

| Situation | Thought |
|-----------|---------|
| Cargo 380/400, rare ore ahead | "One more rock..." |
| Anomaly blip 2km out, fuel low | "I can make it..." |
| Solar flare warning, mid-mining | "Just 10 more seconds..." |
| New blueprint needs 3 more titanium | "One more run..." |
| Storm incoming, belt is glowing | "Risk it for the biscuit..." |

---

### 6. Drones & Automation — The Workforce
**Purpose:** NPC-like gameplay without actual NPCs. Everything is machines and physics.

- **Mining drones** — find abandoned ones at derelicts, repair with crafted parts, they mine autonomously
  - Send to an asteroid belt, they return with ore over time
  - Can be destroyed by storms/collisions — risk leaving them out
  - Upgrade: better drones = faster mining, more cargo, tougher hull
- **Defense turrets** — old station/derelict turrets still powered, shoot anything in range
  - Navigate around them or find the power source and disable it
  - Salvage disabled turrets for components
  - Later: craft and deploy your own at key locations
- **Cargo pods** — ejected from wrecked ships, drifting on trajectories
  - Track on scanner, intercept before they drift out of the system
  - Time-sensitive — adds urgency without artificial timers
  - Contents random: ore, components, blueprints, junk

**Feeds main loop:** Drones multiply your gathering → turrets gate content → cargo pods reward exploration

**Implementation:**
- Drone: simple state machine (idle → travel to belt → mine → return → deposit)
- Turret: raycast detection cone, fires projectiles at anything in range
- Cargo pods: spawn at derelicts, apply velocity vector, despawn at system edge

---

### 7. Signals & Intelligence — The Breadcrumbs
**Purpose:** Passive discovery that rewards paying attention.

- **Distress beacons** — automated signals from black boxes at wreck sites
  - Follow the signal, find the wreck
  - Download logs (text on screen) — piece together what happened
  - Logs hint at locations of other anomalies / rich zones
- **Satellite network** — old orbital infrastructure
  - Find disabled satellites → hack/repair → extends scanner range in that zone
  - Launch craftable probes to map unexplored areas
  - Probe data reveals anomalies before you fly there
- **Black box data** — collected from derelicts, decoded at stations (later) or with crafted item
  - Contains: system maps, anomaly coords, blueprint fragments

**Feeds main loop:** Signals lead to discoveries → data reveals more content → scanner upgrades open the map

**Implementation:**
- Beacon: point source with audio ping (directional, fades with distance)
- Satellites: static objects in planet orbits, interactable when close
- Probes: craftable, launch in a direction, returns data after time delay

---

### 8. Environmental Physics — The Universe Pushes Back
**Purpose:** Space isn't empty. It has forces that affect everything.

- **Solar wind** — directional force from the sun
  - Ride it for fuel-free travel (plan routes with the wind)
  - Fight against it = burns more fuel
  - Affects cargo pods, debris, drone trajectories too
- **Magnetic anomalies** — localized zones that mess with navigation
  - HUD glitches, compass spins, scanner noise
  - Navigate by visual landmarks (planets, sun position)
  - Hides valuable stuff inside — natural camouflage for rare anomalies
- **Comet trails** — rare comets on long-period orbits
  - Predict their path from scanner data
  - Debris field left behind is rich in exotic materials
  - Be there when it passes or miss it for hours
- **Gravity assists** — use planet gravity to slingshot (fuel savings)
  - Not required, but rewarding for players who learn orbital mechanics

**Feeds main loop:** Physics knowledge = efficiency → plan better routes → reach more content → master the systems

**Implementation:**
- Solar wind: constant force vector from sun position, scaled by distance
- Magnetic zones: sphere volumes, apply random torque + HUD shader noise inside
- Comets: orbital path on timer, spawn debris trail, despawn over time
- Gravity: already have planet positions, add subtle pull force within range

---

## What This Does NOT Need
- NPCs / dialogue
- Quest givers / mission boards
- Story / narrative
- Multiplayer
- Base building (yet)

The loop is: universe generates content → you interact with physics → you progress through discovery and crafting. Pure systems-driven gameplay.

---

## Priority Order (What to Build First)

1. **Anomalies + Scanner** — instant "what's over there?" hook
2. **Blueprint unlocks** — gates progression, gives purpose to exploration
3. **Ore tiers by zone** — risk/reward without new systems
4. **Solar flares** — tension + emergent positioning gameplay
5. **Distress beacons + black boxes** — breadcrumbs that lead to content
6. **Cargo pods** — drifting loot, time-sensitive interception
7. **Ship modules** — meaningful progression choices
8. **Defense turrets at derelicts** — content gating through automated threats
9. **Solar wind + gravity assists** — physics-based travel rewards
10. **Mining drones** — automation multiplier for gathering
11. **Environmental zones** — radiation, nebula, magnetic anomalies
12. **Asteroid storms** — chaos events
13. **Satellite/probe network** — scanner expansion system
14. **Comets** — rare timed events with exotic materials
