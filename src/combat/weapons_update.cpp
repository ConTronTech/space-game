#include "core/game_state.h"
#include "combat/weapons_update.h"
#include "systems/sound.h"

void updateWeapons(float dt) {
    if (ship.dead) return;

    Vec3 shipFwd = ship.orientation.forward();

    // Missile lock — raycast from crosshair along ship forward, lock first asteroid hit
    {
        weapons.hasLock = false;
        weapons.lockBeltIdx = -1;
        weapons.lockAstIdx = -1;
        float bestHitDist = weapons.lockRange;

        for (int bi = 0; bi < (int)asteroidField.belts.size(); bi++) {
            const auto& belt = asteroidField.belts[bi];
            for (int ai = 0; ai < (int)belt.asteroids.size(); ai++) {
                const auto& a = belt.asteroids[ai];
                if (!a.alive) continue;
                Vec3 ap = a.getPosition();
                Vec3 toA = ap - ship.position;
                float dist = toA.length();
                if (dist > weapons.lockRange || dist < 5.0f) continue;

                float proj = toA.dot(shipFwd);
                if (proj < 0) continue;

                Vec3 closestOnRay = ship.position + shipFwd * proj;
                float perpDist = (ap - closestOnRay).length();

                float distMargin = 10.0f + proj * 0.05f;
                float hitRadius = a.radius + distMargin;
                if (perpDist < hitRadius && proj < bestHitDist) {
                    bestHitDist = proj;
                    weapons.hasLock = true;
                    weapons.lockTarget = ap;
                    weapons.lockBeltIdx = bi;
                    weapons.lockAstIdx = ai;
                }
            }
        }
    }

    // Fire if holding (not when inventory open)
    if (fireHeld && !gameMenu.open) {
        bool canFire = true;
        if (weapons.current == WPN_MISSILE && ship.missiles <= 0) canFire = false;

        if (canFire) {
            Vec3 shipFwd2 = ship.orientation.forward();
            Vec3 shipUp2 = ship.orientation.up();
            bool couldFire = (weapons.fireCooldown <= 0 && weapons.current != WPN_MINING_BEAM);
            weapons.fire(ship.position, shipFwd2, shipUp2, ship.velocity, ship.orbitVelocity, true);
            if (couldFire && weapons.fireCooldown > 0) {
                if (weapons.current == WPN_BLASTER) playBlasterSound();
                else if (weapons.current == WPN_MISSILE) {
                    playMissileSound();
                    ship.missiles--;
                    printf("[MISSILE] Fired (remaining: %d)\n", ship.missiles);
                    if (ship.missiles <= 1) {
                        char nbuf[32]; snprintf(nbuf, 32, "MISSILES LOW: %d", ship.missiles);
                        uiManager.popup(nbuf, POPUP_WARNING, 2.0f);
                    }
                }
            }
        }
    }

    // Mining beam raycast
    if (weapons.current == WPN_MINING_BEAM && weapons.miningBeam.firing) {
        weapons.miningBeam.hitting = false;
        weapons.miningBeam.hitDist = weapons.miningBeam.range;

        Vec3 shipUp = ship.orientation.up();
        Vec3 beamOrigin = ship.position + shipFwd * 3.0f - shipUp * 1.5f;
        for (auto& belt : asteroidField.belts) {
            for (auto& a : belt.asteroids) {
                Vec3 ap = a.getPosition();
                Vec3 toA = ap - beamOrigin;
                float proj = toA.dot(shipFwd);
                if (proj < 0 || proj > weapons.miningBeam.range) continue;
                Vec3 closest = beamOrigin + shipFwd * proj;
                float perpDist = (ap - closest).length();
                if (perpDist < a.radius + 1.0f) {
                    float hitD = proj - a.radius;
                    if (hitD < weapons.miningBeam.hitDist) {
                        weapons.miningBeam.hitDist = hitD;
                        weapons.miningBeam.hitting = true;
                        weapons.miningBeam.hitPoint = beamOrigin + shipFwd * hitD;
                    }
                }
            }
        }
    }

    // Update projectiles
    weapons.update(dt);

    // Update missile target positions
    for (auto& p : weapons.projectiles) {
        if (p.active && p.type == WPN_MISSILE && p.hasTarget) {
            if (p.targetBeltIdx >= 0 && p.targetBeltIdx < (int)asteroidField.belts.size() &&
                p.targetAstIdx >= 0 && p.targetAstIdx < (int)asteroidField.belts[p.targetBeltIdx].asteroids.size()) {
                const auto& target = asteroidField.belts[p.targetBeltIdx].asteroids[p.targetAstIdx];
                if (target.alive) {
                    p.targetPos = target.getPosition();
                } else {
                    p.hasTarget = false;
                }
            } else {
                p.hasTarget = false;
            }
        }
    }

    // Projectile collision with asteroids
    for (auto& p : weapons.projectiles) {
        if (!p.active) continue;
        for (auto& belt : asteroidField.belts) {
            for (size_t ai = 0; ai < belt.asteroids.size(); ai++) {
                auto& a = belt.asteroids[ai];
                if (!a.alive) continue;
                Vec3 ap = a.getPosition();
                float dist = (p.position - ap).length();
                if (dist < p.radius + a.radius) {
                    p.active = false;
                    a.takeDamage(p.damage);
                    printf("[HIT] %s hit %s asteroid (r=%.1f) hp=%.0f/%.0f\n",
                           weaponName(p.type), ORE_TABLE[a.ore].name, a.radius, a.hp, a.maxHp);
                    if (!a.alive && a.radius > 3.0f) {
                        int frags = (a.radius > 30.0f) ? 3 : 2;
                        belt.spawnFragments(a, frags, (unsigned)(gameTime * 1000) + (unsigned)ai);
                        collectOreFromAsteroid(a.ore, a.radius);
                        printf("[DESTROY] %s asteroid split into %d fragments\n",
                               ORE_TABLE[a.ore].name, frags);
                        char nbuf[64]; snprintf(nbuf, 64, "+%s ORE", ORE_TABLE[a.ore].name);
                        uiManager.popup(nbuf, POPUP_INFO, 1.5f);
                    } else if (!a.alive) {
                        collectOreFromAsteroid(a.ore, a.radius);
                        printf("[DESTROY] %s asteroid destroyed\n", ORE_TABLE[a.ore].name);
                        char nbuf[64]; snprintf(nbuf, 64, "+%s ORE", ORE_TABLE[a.ore].name);
                        uiManager.popup(nbuf, POPUP_INFO, 1.5f);
                    }
                    break;
                }
            }
            if (!p.active) break;
        }
    }

    // Mining beam damage
    if (weapons.current == WPN_MINING_BEAM && weapons.miningBeam.firing && weapons.miningBeam.hitting) {
        Vec3 shipUp = ship.orientation.up();
        Vec3 beamOrigin = ship.position + shipFwd * 3.0f - shipUp * 1.5f;
        for (auto& belt : asteroidField.belts) {
            for (size_t ai = 0; ai < belt.asteroids.size(); ai++) {
                auto& a = belt.asteroids[ai];
                if (!a.alive) continue;
                Vec3 ap = a.getPosition();
                float proj = (ap - beamOrigin).dot(shipFwd);
                if (proj < 0 || proj > weapons.miningBeam.range) continue;
                Vec3 closest = beamOrigin + shipFwd * proj;
                float perpDist = (ap - closest).length();
                if (perpDist < a.radius + 1.0f) {
                    a.takeDamage(weapons.miningBeam.damage * dt);
                    if (!a.alive && a.radius > 3.0f) {
                        int frags = (a.radius > 30.0f) ? 3 : 2;
                        belt.spawnFragments(a, frags, (unsigned)(gameTime * 1000) + (unsigned)ai);
                        collectOreFromAsteroid(a.ore, a.radius);
                    } else if (!a.alive) {
                        collectOreFromAsteroid(a.ore, a.radius);
                    }
                    break;
                }
            }
        }
    }
}
