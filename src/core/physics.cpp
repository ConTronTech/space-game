#include "core/game_state.h"
#include "core/physics.h"
#include "core/input/keyboard.h"

void updatePhysics(float dt) {
    // Calculate orbit velocity before system update (need before/after positions)
    Vec3 orbitPosBefore(0,0,0);
    if (ship.orbitLocked && ship.orbitTargetIdx >= 0 && ship.orbitTargetIdx < (int)starSystem.planets.size()) {
        orbitPosBefore = starSystem.planets[ship.orbitTargetIdx].getPosition(
            starSystem.sun.position.x, starSystem.sun.position.y, starSystem.sun.position.z);
    }

    // Block ship controls when inventory, map open, or docked
    if (!gameMenu.open && !ship.docked)
        input.update(ship);
    starSystem.update(dt);
    asteroidField.update(dt, starSystem.planets, starSystem.sun.position, ship.position);
    stationField.update(dt);

    // Calculate orbital velocity from position delta
    if (ship.orbitLocked && ship.orbitTargetIdx >= 0 && ship.orbitTargetIdx < (int)starSystem.planets.size()) {
        Vec3 orbitPosAfter = starSystem.planets[ship.orbitTargetIdx].getPosition(
            starSystem.sun.position.x, starSystem.sun.position.y, starSystem.sun.position.z);
        if (dt > 0.001f) {
            ship.orbitVelocity = (orbitPosAfter - orbitPosBefore) * (1.0f / dt);
        }
    } else {
        ship.orbitVelocity = Vec3(0, 0, 0);
    }

    // Proximity detection — find nearest planet within range
    {
        constexpr float ORBIT_LOCK_SURFACE_RANGE = 2000.0f;
        float bestDist = 999999.0f;
        int bestIdx = -1;
        for (int i = 0; i < (int)starSystem.planets.size(); i++) {
            Vec3 ppos = starSystem.planets[i].getPosition(
                starSystem.sun.position.x, starSystem.sun.position.y, starSystem.sun.position.z);
            float d = (ppos - ship.position).length();
            float surfaceDist = d - starSystem.planets[i].radius;
            float lockRange = ORBIT_LOCK_SURFACE_RANGE + starSystem.planets[i].radius;
            if (d < lockRange && d < bestDist) {
                bestDist = d;
                bestIdx = i;
            }
        }
        ship.nearPlanet = (bestIdx >= 0);
        ship.nearPlanetIdx = bestIdx;
        ship.nearPlanetDist = bestDist;

        // Debug proximity (once per second)
        static int proxTimer = 0;
        if (++proxTimer % 60 == 0 && bestIdx >= 0) {
            printf("[PROX] Near P%d dist=%.0f range=%.0f (radius=%.0f) locked=%d\n",
                bestIdx + 1, bestDist,
                ORBIT_LOCK_SURFACE_RANGE + starSystem.planets[bestIdx].radius,
                starSystem.planets[bestIdx].radius, ship.orbitLocked);
        }

        // Auto-disengage if locked planet drifted out of range
        if (ship.orbitLocked && ship.orbitTargetIdx >= 0) {
            Vec3 lockPos = starSystem.planets[ship.orbitTargetIdx].getPosition(
                starSystem.sun.position.x, starSystem.sun.position.y, starSystem.sun.position.z);
            float lockDist = (lockPos - ship.position).length();
            float disengageRange = ORBIT_LOCK_SURFACE_RANGE + 50.0f + starSystem.planets[ship.orbitTargetIdx].radius;
            if (lockDist > disengageRange) {
                ship.orbitLocked = false;
                ship.orbitTargetIdx = -1;
                printf("[ORBIT] Auto-disengaged — out of range\n");
                uiManager.popup("ORBIT LOCK LOST", POPUP_WARNING);
            }
        }
    }

    // Tick warning timer
    if (ship.lockTooFastTimer > 0) {
        ship.lockTooFastTimer -= dt;
        if (ship.lockTooFastTimer <= 0) ship.lockTooFast = false;
    }

    // Station proximity detection
    {
        float bestDist = 999999.0f;
        int bestIdx = -1;
        Vec3 bestPosBefore(0,0,0);
        for (int i = 0; i < (int)stationField.stations.size(); i++) {
            Vec3 spos = stationField.getStationWorldPos(i, starSystem.planets, starSystem.sun.position);
            float d = (spos - ship.position).length();
            if (d < stationField.stations[i].dockRadius && d < bestDist) {
                bestDist = d;
                bestIdx = i;
                bestPosBefore = spos;
            }
        }
        ship.nearStation = (bestIdx >= 0);
        ship.nearStationIdx = bestIdx;
        ship.nearStationDist = bestDist;

        // Track station velocity for docked movement
        if (ship.docked && ship.dockedStationIdx >= 0 && ship.dockedStationIdx < (int)stationField.stations.size()) {
            Vec3 posAfter = stationField.getStationWorldPos(ship.dockedStationIdx, starSystem.planets, starSystem.sun.position);
            ship.dockVelocity = Vec3(0,0,0);
        }
    }

    // Docked station position tracking (follow station movement)
    if (ship.docked && ship.dockedStationIdx >= 0) {
        int dIdx = ship.dockedStationIdx;
        Vec3 stPos = stationField.getStationWorldPos(dIdx, starSystem.planets, starSystem.sun.position);
        Quat stOri = stationField.getStationOrientation(dIdx, starSystem.planets, starSystem.sun.position);

        Vec3 stUp = stOri.up();
        ship.position = stPos + stUp * (ship.SHIP_RADIUS + 2.0f);
        ship.orientation = stOri;
        ship.dockVelocity = Vec3(0, 0, 0);
    }

    // Debug camera controls
    if (debugCamera) {
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        if (keys[Keyboard::DCAM_LEFT])  debugCamAngle -= 2.0f * dt;
        if (keys[Keyboard::DCAM_RIGHT]) debugCamAngle += 2.0f * dt;
        if (keys[Keyboard::DCAM_UP])    debugCamPitch += 1.5f * dt;
        if (keys[Keyboard::DCAM_DOWN])  debugCamPitch -= 1.5f * dt;
        if (keys[Keyboard::DCAM_IN] || keys[Keyboard::DCAM_IN2])   debugCamDist -= 3.0f * dt;
        if (keys[Keyboard::DCAM_OUT] || keys[Keyboard::DCAM_OUT2]) debugCamDist += 3.0f * dt;
        if (debugCamPitch > 1.5f) debugCamPitch = 1.5f;
        if (debugCamPitch < -1.5f) debugCamPitch = -1.5f;
        if (debugCamDist < 1.0f) debugCamDist = 1.0f;
        if (debugCamDist > 20.0f) debugCamDist = 20.0f;
    }

    // Asteroid proximity + belt detection
    {
        float nearest = 99999.0f;
        bool inBelt = false;

        for (const auto& belt : asteroidField.belts) {
            float shipOrbitDist = (ship.position - belt.center).length();
            if (shipOrbitDist >= belt.innerRadius && shipOrbitDist <= belt.outerRadius)
                inBelt = true;

            float beltMid = (belt.innerRadius + belt.outerRadius) * 0.5f;
            float beltWidth = (belt.outerRadius - belt.innerRadius) * 0.5f;
            if (fabsf(shipOrbitDist - beltMid) > beltWidth + 1000.0f) continue;

            for (const auto& a : belt.asteroids) {
                if (!a.alive) continue;
                Vec3 ap = a.getPosition();
                float dx = ap.x - ship.position.x;
                float dy = ap.y - ship.position.y;
                float dz = ap.z - ship.position.z;
                float dSq = dx*dx + dy*dy + dz*dz;
                if (dSq > 1600.0f * 1600.0f) continue;
                float d = sqrtf(dSq) - a.radius;
                if (d < nearest) nearest = d;
            }
        }
        ship.nearestAsteroidDist = nearest;
        ship.inAsteroidField = (nearest < 1500.0f);
        ship.inAsteroidBelt = inBelt;
    }

    // === COLLISION DETECTION ===
    // Asteroids
    for (const auto& belt : asteroidField.belts) {
        float shipOrbitDist = (ship.position - belt.center).length();
        float beltMid = (belt.innerRadius + belt.outerRadius) * 0.5f;
        float beltWidth = (belt.outerRadius - belt.innerRadius) * 0.5f;
        if (fabsf(shipOrbitDist - beltMid) > beltWidth + 500.0f) continue;

        for (const auto& a : belt.asteroids) {
            if (!a.alive) continue;
            Vec3 apos = a.getPosition();
            Vec3 diff = ship.position - apos;
            float dist = diff.length();
            float collisionDist = Ship::SHIP_RADIUS + a.radius;
            if (dist < collisionDist && dist > 0.01f) {
                Vec3 normal = diff.normalized();
                ship.bounceOff(normal, apos, a.radius, ship.asteroidCollisionType(a.radius));
                printf("[COLLISION] Hit asteroid (r=%.1f) at dist %.1f, speed=%.1f, hp=%.0f\n",
                       a.radius, dist, ship.speed, ship.hp);
                uiManager.popup("COLLISION - ASTEROID", POPUP_WARNING, 2.0f);
                break;
            }
        }
        if (ship.justCollided) break;
    }
    // Planets + their moons
    if (!ship.justCollided) {
        for (int i = 0; i < (int)starSystem.planets.size(); i++) {
            Vec3 ppos = starSystem.planets[i].getPosition(
                starSystem.sun.position.x, starSystem.sun.position.y, starSystem.sun.position.z);
            Vec3 diff = ship.position - ppos;
            float dist = diff.length();
            float collisionDist = Ship::SHIP_RADIUS + starSystem.planets[i].radius;
            if (dist < collisionDist && dist > 0.01f) {
                Vec3 normal = diff.normalized();
                ship.bounceOff(normal, ppos, starSystem.planets[i].radius, Ship::COL_PLANET);
                printf("[COLLISION] Hit planet P%d at dist %.1f, hp=%.0f\n", i + 1, dist, ship.hp);
                uiManager.popup("COLLISION - PLANET", POPUP_WARNING, 2.0f);
                break;
            }
            for (int m = 0; m < (int)starSystem.planets[i].moons.size(); m++) {
                Vec3 mpos = starSystem.planets[i].moons[m].getPosition(ppos.x, ppos.y, ppos.z);
                Vec3 mdiff = ship.position - mpos;
                float mdist = mdiff.length();
                float mcolDist = Ship::SHIP_RADIUS + starSystem.planets[i].moons[m].radius;
                if (mdist < mcolDist && mdist > 0.01f) {
                    Vec3 mnormal = mdiff.normalized();
                    ship.bounceOff(mnormal, mpos, starSystem.planets[i].moons[m].radius, Ship::COL_PLANET);
                    printf("[COLLISION] Hit moon %d of P%d at dist %.1f, hp=%.0f\n", m + 1, i + 1, mdist, ship.hp);
                    uiManager.popup("COLLISION - MOON", POPUP_WARNING, 2.0f);
                    break;
                }
            }
            if (ship.justCollided) break;
        }
    }
    // Sun
    if (!ship.justCollided) {
        Vec3 diff = ship.position - starSystem.sun.position;
        float dist = diff.length();
        float collisionDist = Ship::SHIP_RADIUS + starSystem.sun.radius;
        if (dist < collisionDist && dist > 0.01f) {
            Vec3 normal = diff.normalized();
            ship.bounceOff(normal, starSystem.sun.position, starSystem.sun.radius, Ship::COL_SUN);
            printf("[COLLISION] Hit the sun! You're cooked.\n");
            uiManager.popup("SOLAR IMPACT - CRITICAL", POPUP_URGENT);
        }
    }

    // Stations
    if (!ship.justCollided && !ship.docked) {
        for (int i = 0; i < (int)stationField.stations.size(); i++) {
            Vec3 spos = stationField.getStationWorldPos(i, starSystem.planets, starSystem.sun.position);
            Vec3 diff = ship.position - spos;
            float dist = diff.length();
            float stationR = stationField.stations[i].scale * 16.0f;
            float collisionDist = Ship::SHIP_RADIUS + stationR;
            if (dist < collisionDist && dist > 0.01f) {
                Vec3 normal = diff.normalized();
                ship.bounceOff(normal, spos, stationR, Ship::COL_ASTEROID_MED);
                printf("[COLLISION] Hit station %d\n", i + 1);
                uiManager.popup("COLLISION - STATION", POPUP_WARNING, 2.0f);
                break;
            }
        }
    }

    ship.update(dt);

    // === THRESHOLD WARNINGS ===
    // Low HP warning (once when crossing threshold)
    {
        static bool hpWarnSent = false;
        float hpPct = ship.hp / ship.effectiveMaxHP();
        if (hpPct <= 0.25f && hpPct > 0 && !hpWarnSent) {
            uiManager.popup("HULL CRITICAL", POPUP_URGENT);
            hpWarnSent = true;
        } else if (hpPct > 0.3f) {
            hpWarnSent = false;
            uiManager.dismissPopup("HULL CRITICAL");
        }
    }

    // Low warp fuel (once when crossing threshold)
    {
        static bool fuelWarnSent = false;
        float fuelPct = ship.warpFuel / Ship::MAX_WARP_FUEL;
        if (fuelPct <= 0.15f && fuelPct > 0 && !fuelWarnSent) {
            uiManager.popup("WARP FUEL LOW", POPUP_WARNING, 3.0f);
            fuelWarnSent = true;
        } else if (fuelPct > 0.2f) {
            fuelWarnSent = false;
        }
    }

    // Warp fuel empty
    {
        static bool fuelEmptySent = false;
        if (ship.warpFuel <= 0 && !fuelEmptySent) {
            uiManager.popup("WARP FUEL DEPLETED", POPUP_WARNING, 3.0f);
            fuelEmptySent = true;
        } else if (ship.warpFuel > 0) {
            fuelEmptySent = false;
        }
    }

    // Shield broken
    {
        static bool shieldWasBroken = false;
        if (ship.shieldEnabled && ship.shield <= 0 && !shieldWasBroken) {
            uiManager.popup("SHIELDS DOWN", POPUP_URGENT);
            shieldWasBroken = true;
        }
        if (!ship.shieldEnabled || ship.shield > 0) shieldWasBroken = false;
    }

    // Death
    {
        static bool deathSent = false;
        if (ship.dead && !deathSent) {
            uiManager.popup("SHIP DESTROYED", POPUP_URGENT);
            deathSent = true;
        }
        if (!ship.dead) {
            deathSent = false;
            uiManager.dismissPopup("SHIP DESTROYED");
            uiManager.dismissPopup("SOLAR IMPACT - CRITICAL");
        }
    }
}
