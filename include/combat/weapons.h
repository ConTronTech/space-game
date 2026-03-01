#pragma once
// Weapon systems — blaster, mining beam, lock-on missile

#include <GL/gl.h>
#include <vector>
#include <cmath>
#include "../core/math_utils.h"

enum WeaponType { WPN_BLASTER = 0, WPN_MINING_BEAM, WPN_MISSILE, WPN_COUNT };

inline const char* weaponName(WeaponType w) {
    switch (w) {
        case WPN_BLASTER:     return "BLASTER";
        case WPN_MINING_BEAM: return "MINING BEAM";
        case WPN_MISSILE:     return "MISSILE";
        default:              return "???";
    }
}

// Projectile (blaster bolt or missile)
struct Projectile {
    Vec3 position;
    Vec3 velocity;
    float lifetime;      // seconds remaining
    float damage;
    float radius;        // collision sphere
    WeaponType type;
    bool active;

    // Missile tracking
    int targetType;      // 0=none, 1=asteroid, 2=planet, 3=moon
    Vec3 targetPos;      // updated each frame for homing
    bool hasTarget;
    float turnRate;      // radians/sec for homing
    int targetBeltIdx;   // specific belt index
    int targetAstIdx;    // specific asteroid index

    void update(float dt) {
        if (!active) return;

        // Missile homing
        if (type == WPN_MISSILE && hasTarget) {
            Vec3 toTarget = targetPos - position;
            float dist = toTarget.length();
            if (dist > 1.0f) {
                Vec3 desired = toTarget.normalized();
                Vec3 velDir = velocity.normalized();
                // Steer toward target
                Vec3 steer = desired - velDir;
                float steerLen = steer.length();
                if (steerLen > 0.01f) {
                    steer = steer.normalized();
                    float maxTurn = turnRate * dt;
                    if (steerLen > maxTurn) steerLen = maxTurn;
                    Vec3 newDir = (velDir + steer * steerLen).normalized();
                    float spd = velocity.length();
                    velocity = newDir * spd;
                }
            }
        }

        position = position + velocity * dt;
        lifetime -= dt;
        if (lifetime <= 0) active = false;
    }
};

// Mining beam state
struct MiningBeam {
    bool firing;
    float range;         // max beam distance
    float damage;        // DPS
    float hitDist;       // actual hit distance this frame (for rendering)
    bool hitting;        // beam hit something
    Vec3 hitPoint;       // world position of hit

    void init() {
        firing = false;
        range = 750.0f;
        damage = 15.0f;   // DPS
        hitDist = 200.0f;
        hitting = false;
    }
};

struct WeaponSystem {
    WeaponType current;
    float fireCooldown;    // time until next shot
    std::vector<Projectile> projectiles;
    MiningBeam miningBeam;

    // Fire rates (seconds between shots)
    static constexpr float BLASTER_COOLDOWN = 0.15f;
    static constexpr float MISSILE_COOLDOWN = 1.5f;

    // Projectile speeds
    static constexpr float BLASTER_SPEED = 500.0f;
    static constexpr float MISSILE_SPEED = 150.0f;

    // Lock-on — identifies a specific asteroid
    bool hasLock;
    Vec3 lockTarget;
    float lockRange;
    int lockBeltIdx;    // which belt the locked asteroid is in
    int lockAstIdx;     // which asteroid in that belt

    void init() {
        current = WPN_BLASTER;
        fireCooldown = 0;
        projectiles.clear();
        projectiles.reserve(200);
        miningBeam.init();
        hasLock = false;
        lockRange = 3000.0f;
        lockBeltIdx = -1;
        lockAstIdx = -1;
        muzzleFlash = 0;
    }

    void cycleWeapon() {
        current = (WeaponType)((current + 1) % WPN_COUNT);
        fireCooldown = 0;
        miningBeam.firing = false;
    }

    // Muzzle flash
    float muzzleFlash;  // timer for blaster flash effect

    void fire(const Vec3& shipPos, const Vec3& shipFwd, const Vec3& shipUp,
              const Vec3& shipVelocity, const Vec3& shipOrbitVelocity, bool holding) {
        // Total velocity includes orbit movement
        Vec3 totalVel = shipVelocity + shipOrbitVelocity;
        // Below-cockpit spawn point
        Vec3 gunPos = shipPos + shipFwd * 3.0f - shipUp * 1.5f;

        if (current == WPN_MINING_BEAM) {
            miningBeam.firing = holding;
            return;
        }

        if (!holding) return;
        if (fireCooldown > 0) return;

        Projectile p;
        p.active = true;
        p.position = gunPos;
        p.hasTarget = false;
        p.turnRate = 0;

        if (current == WPN_BLASTER) {
            p.velocity = shipFwd * BLASTER_SPEED + totalVel;
            p.lifetime = 3.0f;
            p.damage = 10.0f;
            p.radius = 0.3f;
            p.type = WPN_BLASTER;
            fireCooldown = BLASTER_COOLDOWN;
            muzzleFlash = 0.06f; // brief flash
        } else if (current == WPN_MISSILE) {
            p.velocity = shipFwd * MISSILE_SPEED + totalVel;
            p.lifetime = 8.0f;
            p.damage = 40.0f;
            p.radius = 0.8f;
            p.type = WPN_MISSILE;
            p.turnRate = 3.0f;
            if (hasLock) {
                p.hasTarget = true;
                p.targetPos = lockTarget;
                p.targetBeltIdx = lockBeltIdx;
                p.targetAstIdx = lockAstIdx;
            }
            fireCooldown = MISSILE_COOLDOWN;
        }

        bool found = false;
        for (auto& existing : projectiles) {
            if (!existing.active) {
                existing = p;
                found = true;
                break;
            }
        }
        if (!found) projectiles.push_back(p);
    }

    void stopFiring() {
        miningBeam.firing = false;
    }

    void update(float dt) {
        if (fireCooldown > 0) fireCooldown -= dt;
        if (muzzleFlash > 0) muzzleFlash -= dt;

        for (auto& p : projectiles) {
            p.update(dt);
        }
    }

    // Find closest target in front of ship for missile lock
    void updateLock(const Vec3& shipPos, const Vec3& shipFwd) {
        // Lock is updated externally from main.cpp where we have access to asteroids/planets
        // This just stores the result
    }

    void draw(const Vec3& shipPos, const Vec3& shipFwd, const Vec3& shipUp) {
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);

        Vec3 gunPos = shipPos + shipFwd * 3.0f - shipUp * 1.5f;

        // Blaster muzzle flash
        if (muzzleFlash > 0) {
            float intensity = muzzleFlash / 0.06f;
            glPushMatrix();
            glTranslatef(gunPos.x, gunPos.y, gunPos.z);
            glPointSize(12.0f * intensity);
            glColor4f(0.5f, 1.0f, 0.5f, intensity * 0.8f);
            glBegin(GL_POINTS);
            glVertex3f(0, 0, 0);
            glEnd();
            // Wider glow
            glPointSize(20.0f * intensity);
            glColor4f(0.3f, 1.0f, 0.3f, intensity * 0.3f);
            glBegin(GL_POINTS);
            glVertex3f(0, 0, 0);
            glEnd();
            glPopMatrix();
        }

        // Draw projectiles
        for (const auto& p : projectiles) {
            if (!p.active) continue;

            glPushMatrix();
            glTranslatef(p.position.x, p.position.y, p.position.z);

            if (p.type == WPN_BLASTER) {
                // Bright green bolt
                Vec3 dir = p.velocity.normalized();
                float len = 2.0f;
                Vec3 tail = dir * (-len);
                // Glow trail
                glLineWidth(5.0f);
                glColor4f(0.2f, 0.8f, 0.2f, 0.3f);
                glBegin(GL_LINES);
                glVertex3f(0, 0, 0);
                glVertex3f(tail.x * 1.5f, tail.y * 1.5f, tail.z * 1.5f);
                glEnd();
                // Core bolt
                glLineWidth(3.0f);
                glColor4f(0.3f, 1.0f, 0.3f, 0.9f);
                glBegin(GL_LINES);
                glVertex3f(0, 0, 0);
                glVertex3f(tail.x, tail.y, tail.z);
                glEnd();
                // Bright tip
                glPointSize(6.0f);
                glColor4f(0.7f, 1.0f, 0.7f, 1.0f);
                glBegin(GL_POINTS);
                glVertex3f(0, 0, 0);
                glEnd();
            } else if (p.type == WPN_MISSILE) {
                Vec3 dir = p.velocity.normalized();
                float len = 3.0f;
                Vec3 tail = dir * (-len);
                // Body
                glLineWidth(4.0f);
                glColor4f(1.0f, 0.5f, 0.1f, 0.9f);
                glBegin(GL_LINES);
                glVertex3f(0, 0, 0);
                glVertex3f(tail.x, tail.y, tail.z);
                glEnd();
                // Exhaust trail
                glColor4f(1.0f, 0.3f, 0.0f, 0.5f);
                glLineWidth(2.0f);
                Vec3 trail = dir * (-len * 2.5f);
                glBegin(GL_LINES);
                glVertex3f(tail.x, tail.y, tail.z);
                glVertex3f(trail.x, trail.y, trail.z);
                glEnd();
                // Tip
                glPointSize(6.0f);
                glColor4f(1.0f, 0.8f, 0.3f, 1.0f);
                glBegin(GL_POINTS);
                glVertex3f(0, 0, 0);
                glEnd();
            }

            glPopMatrix();
        }

        // Draw mining beam — from below cockpit
        if (miningBeam.firing && current == WPN_MINING_BEAM) {
            Vec3 beamStart = gunPos;
            Vec3 beamEnd = gunPos + shipFwd * miningBeam.hitDist;

            // Core beam
            glLineWidth(6.0f);
            float pulse = 0.7f + 0.3f * sinf(SDL_GetTicks() * 0.015f);
            glColor4f(0.2f, 0.8f, 1.0f, 0.8f * pulse);
            glBegin(GL_LINES);
            glVertex3f(beamStart.x, beamStart.y, beamStart.z);
            glVertex3f(beamEnd.x, beamEnd.y, beamEnd.z);
            glEnd();

            // Wider glow beam
            glLineWidth(12.0f);
            glColor4f(0.1f, 0.5f, 0.8f, 0.2f * pulse);
            glBegin(GL_LINES);
            glVertex3f(beamStart.x, beamStart.y, beamStart.z);
            glVertex3f(beamEnd.x, beamEnd.y, beamEnd.z);
            glEnd();

            // Hit spark
            if (miningBeam.hitting) {
                glPointSize(10.0f);
                glColor4f(0.5f, 1.0f, 1.0f, pulse);
                glBegin(GL_POINTS);
                glVertex3f(beamEnd.x, beamEnd.y, beamEnd.z);
                glEnd();
            }
        }

        glLineWidth(1.0f);
        glPointSize(1.0f);
    }
};
