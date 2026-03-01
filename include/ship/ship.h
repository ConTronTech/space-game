#pragma once
// Ship state and flight model

#include "../core/math_utils.h"

// Flight config
constexpr float MAX_SPEED = 200.0f;        // feel the distance
constexpr float THRUST_ACCEL = 40.0f;     // slow build up
constexpr float BRAKE_DECEL = 60.0f;      // brake slightly stronger than thrust
constexpr float YAW_RATE = 90.0f;         // degrees/sec at full input
constexpr float PITCH_RATE = 90.0f;
constexpr float ROLL_RATE = 90.0f;

constexpr float INPUT_SMOOTHING = 3.0f;   // how fast rotation ramps up
constexpr float INPUT_DECAY = 1.5f;       // how slowly rotation dies off (lower = more drift)

struct Ship {
    Vec3 position;
    Vec3 velocity;
    Quat orientation;
    float speed;         // current scalar speed

    // Input state (set by input system each frame)
    float throttle;      // 0-1: gas pedal — forward thrust
    float brake;         // 0-1: brake pedal — decelerate, then reverse
    float clutch;        // 0-1: clutch pedal — stabilizer, kills all velocity
    float yawInput;      // -1 to 1: steering wheel
    float pitchInput;    // -1 to 1: wheel trigger mapped to pitch
    float rollInput;     // -1 to 1: roll

    // Smoothed rotation values (actual applied rates)
    float smoothYaw;
    float smoothPitch;
    float smoothRoll;

    // Orbital lock
    bool orbitLocked;
    int orbitTargetIdx;     // planet index in star system
    Vec3 orbitVelocity;     // velocity of the body we're locked to
    bool orbitBraking;      // gradually slowing after lock
    float orbitBrakeTimer;  // time left in braking phase
    bool nearPlanet;        // within lock range of any planet
    int nearPlanetIdx;      // which planet we're near
    float nearPlanetDist;   // distance to nearest lockable planet
    bool lockTooFast;       // tried to lock but going too fast
    float lockTooFastTimer; // fade timer for warning
    bool inAsteroidField;   // near asteroids
    float nearestAsteroidDist; // distance to closest rock
    bool inAsteroidBelt;    // inside a belt's radius range

    // Health
    float hp;
    static constexpr float MAX_HP = 100.0f;

    // Warp
    float warpFuel;
    static constexpr float MAX_WARP_FUEL = 100.0f;
    static constexpr float WARP_DRAIN = 3.33f;     // fuel per second while warping (~30s on full tank)
    static constexpr float WARP_REGEN = 2.0f;     // fuel regen per second (not warping)
    static constexpr float WARP_SPEED = 2000.0f;  // 10x normal max speed
    bool warping;

    // Shield (enabled by crafting Shield Generator)
    bool hasShield;        // player has installed a shield generator (persisted)
    bool shieldEnabled;    // shield currently toggled on (persisted)
    float shield;
    float maxShield;
    float shieldHitTimer;  // unused now, kept for compat

    // Missile ammo
    int missiles;
    static constexpr int MAX_MISSILES = 12;
    static constexpr int START_MISSILES = 6;

    // Docking
    bool docked;
    int dockedStationIdx;    // which station we're docked at
    Vec3 dockVelocity;       // station orbital velocity while docked
    float dockLocalYaw;      // ship's yaw relative to station at dock time (radians)
    bool nearStation;        // within dock range of any station
    int nearStationIdx;      // which station we're near
    float nearStationDist;   // distance to nearest station
    bool dockTooFast;        // tried to dock but going too fast
    float dockTooFastTimer;

    // Upgrades
    bool oreScannerInstalled; // permanently installed (persisted)
    bool oreScanner;          // currently toggled on (persisted)
    float maxHpBonus;      // from hull plating (added to MAX_HP)

    // Collision
    static constexpr float SHIP_RADIUS = 2.0f;
    float screenShake;
    float screenShakeTimer;
    bool justCollided;
    Vec3 collisionNormal;

    void init() {
        position = Vec3(0, 0, 0);
        velocity = Vec3(0, 0, 0);
        orientation = Quat(); // identity
        speed = 0;
        throttle = 0;
        brake = 0;
        clutch = 0;
        yawInput = 0;
        pitchInput = 0;
        rollInput = 0;
        smoothYaw = 0;
        smoothPitch = 0;
        smoothRoll = 0;
        orbitLocked = false;
        orbitTargetIdx = -1;
        orbitVelocity = Vec3(0, 0, 0);
        orbitBraking = false;
        orbitBrakeTimer = 0;
        nearPlanet = false;
        nearPlanetIdx = -1;
        nearPlanetDist = 0;
        lockTooFast = false;
        lockTooFastTimer = 0;
        hp = MAX_HP;
        warpFuel = MAX_WARP_FUEL;
        warping = false;
        dead = false;
        deathTimer = 0;
        spawnPosition = Vec3(0, 500, 30000);
        inAsteroidField = false;
        nearestAsteroidDist = 99999;
        inAsteroidBelt = false;
        hasShield = false;
        shieldEnabled = false;
        shield = 0;
        maxShield = 200.0f;
        shieldHitTimer = 0;
        missiles = START_MISSILES;
        docked = false;
        dockedStationIdx = -1;
        dockVelocity = Vec3(0, 0, 0);
        dockLocalYaw = 0;
        nearStation = false;
        nearStationIdx = -1;
        nearStationDist = 99999;
        dockTooFast = false;
        dockTooFastTimer = 0;
        oreScannerInstalled = false;
        oreScanner = false;
        maxHpBonus = 0;
        screenShake = 0;
        screenShakeTimer = 0;
        justCollided = false;
        collisionNormal = Vec3(0, 0, 0);
    }

    float effectiveMaxHP() const { return MAX_HP + maxHpBonus; }

    // Apply damage through shield first, then HP
    void takeDamage(float dmg) {
        if (shieldEnabled && shield > 0) {
            if (dmg <= shield) {
                shield -= dmg;
                return;
            }
            dmg -= shield;
            shield = 0;
            shieldEnabled = false;
            hasShield = false; // shield destroyed, need new generator
            printf("[SHIELD] DESTROYED\n");
        }
        hp -= dmg;
        if (hp <= 0) {
            hp = 0;
            dead = true;
            deathTimer = RESPAWN_TIME;
        }
    }

    // Death / respawn
    bool dead;
    float deathTimer;
    Vec3 spawnPosition;
    static constexpr float RESPAWN_TIME = 3.0f;

    // Collision types for damage calculation
    enum CollisionType { COL_ASTEROID_SMALL, COL_ASTEROID_MED, COL_ASTEROID_BIG, COL_PLANET, COL_SUN };

    float calcDamage(float impactSpeed, CollisionType type) {
        float speedFactor = impactSpeed / MAX_SPEED; // 0..1
        float baseDmg;
        switch (type) {
            case COL_ASTEROID_SMALL: baseDmg = 10.0f; break;
            case COL_ASTEROID_MED:   baseDmg = 20.0f; break;
            case COL_ASTEROID_BIG:   baseDmg = 35.0f; break;
            case COL_PLANET:         baseDmg = 50.0f; break;
            case COL_SUN:            baseDmg = 9999.0f; break;
            default:                 baseDmg = 10.0f; break;
        }
        float dmg = speedFactor * baseDmg;
        if (dmg < 1.0f) dmg = 1.0f; // minimum 1 HP scratch
        return dmg;
    }

    CollisionType asteroidCollisionType(float radius) {
        if (radius < 5.0f) return COL_ASTEROID_SMALL;
        if (radius < 30.0f) return COL_ASTEROID_MED;
        return COL_ASTEROID_BIG;
    }

    // Replaced by shield-aware takeDamage in init section

    void respawn() {
        velocity = Vec3(0, 0, 0);
        position = spawnPosition;
        orientation = Quat();
        speed = 0;
        hp = MAX_HP;
        warpFuel = MAX_WARP_FUEL;
        warping = false;
        dead = false;
        deathTimer = 0;
        screenShake = 0;
        screenShakeTimer = 0;
        orbitLocked = false;
        orbitTargetIdx = -1;
        orbitBraking = false;
        docked = false;
        dockedStationIdx = -1;
        smoothYaw = 0;
        smoothPitch = 0;
        smoothRoll = 0;
    }

    // Reflect velocity off a surface normal + push ship out of collision
    void bounceOff(const Vec3& normal, const Vec3& contactPoint, float otherRadius,
                   CollisionType colType = COL_ASTEROID_SMALL) {
        if (dead) return;

        // Sun = instant death, no bounce
        if (colType == COL_SUN) {
            takeDamage(9999.0f);
            justCollided = true;
            screenShake = 15.0f;
            screenShakeTimer = 1.0f;
            return;
        }

        // Reflect velocity: v' = v - 2(v.n)n
        float vDotN = velocity.dot(normal);
        float impactSpeed = fabsf(vDotN);

        if (vDotN < 0) { // only bounce if moving INTO the surface
            velocity = velocity - normal * (2.0f * vDotN);
            // Dampen a bit (not perfectly elastic — lose 20% energy)
            velocity = velocity * 0.8f;
        }
        // Push ship out so it's not overlapping
        float overlap = (SHIP_RADIUS + otherRadius) - (position - contactPoint).length();
        if (overlap > 0) {
            position = position + normal * (overlap + 0.5f); // extra 0.5m clearance
        }

        // Damage
        float dmg = calcDamage(impactSpeed, colType);
        takeDamage(dmg);

        // Screen shake proportional to impact speed
        screenShake = std::min(impactSpeed / MAX_SPEED, 1.0f) * 15.0f;
        screenShakeTimer = 0.5f + impactSpeed / MAX_SPEED * 0.5f;
        justCollided = true;
        collisionNormal = normal;
        // Disengage orbit lock on collision
        if (orbitLocked) {
            orbitLocked = false;
            orbitTargetIdx = -1;
            orbitBraking = false;
        }
    }

    void update(float dt) {
        // Death countdown
        if (dead) {
            deathTimer -= dt;
            if (deathTimer <= 0) respawn();
            // Screen shake decay still runs while dead
            if (screenShakeTimer > 0) {
                screenShakeTimer -= dt;
                if (screenShakeTimer <= 0) { screenShake = 0; screenShakeTimer = 0; }
                else { screenShake *= (1.0f - 3.0f * dt); if (screenShake < 0.1f) screenShake = 0; }
            }
            return; // no flight controls while dead
        }

        // Docked — no flight controls, follow station
        if (docked) {
            position += dockVelocity * dt;
            // Tick dock-too-fast timer even while docked (shouldn't happen but safety)
            if (dockTooFastTimer > 0) { dockTooFastTimer -= dt; if (dockTooFastTimer <= 0) dockTooFast = false; }
            // Still regen HP while docked
            float effMaxHP2 = effectiveMaxHP();
            if (hp < effMaxHP2 && hp > 0) { hp += 0.2f * dt; if (hp > effMaxHP2) hp = effMaxHP2; }
            justCollided = false;
            return;
        }

        // Tick dock warning timer
        if (dockTooFastTimer > 0) {
            dockTooFastTimer -= dt;
            if (dockTooFastTimer <= 0) dockTooFast = false;
        }

        Vec3 fwd = orientation.forward();
        Vec3 rgt = orientation.right();
        Vec3 up  = orientation.up();

        // --- Smooth rotation inputs ---
        // Use faster smoothing when input is active, slower decay when released (drift)
        float smUp   = 1.0f - expf(-INPUT_SMOOTHING * dt);
        float smDown = 1.0f - expf(-INPUT_DECAY * dt);

        float smYaw   = (fabsf(yawInput)   > 0.01f) ? smUp : smDown;
        float smPitch = (fabsf(pitchInput) > 0.01f) ? smUp : smDown;
        float smRoll  = (fabsf(rollInput)  > 0.01f) ? smUp : smDown;

        smoothYaw   = lerp(smoothYaw,   yawInput,   smYaw);
        smoothPitch = lerp(smoothPitch, pitchInput, smPitch);
        smoothRoll  = lerp(smoothRoll,  rollInput,  smRoll);

        // Kill tiny residual
        if (fabsf(smoothYaw)   < 0.002f) smoothYaw   = 0;
        if (fabsf(smoothPitch) < 0.002f) smoothPitch = 0;
        if (fabsf(smoothRoll)  < 0.002f) smoothRoll  = 0;

        // --- Apply rotations ---
        if (fabsf(smoothYaw) > 0.0001f) {
            float angle = deg2rad(-smoothYaw * YAW_RATE * dt);
            orientation = Quat::fromAxisAngle(up, angle) * orientation;
            orientation.normalize();
        }
        if (fabsf(smoothPitch) > 0.0001f) {
            float angle = deg2rad(smoothPitch * PITCH_RATE * dt);
            orientation = Quat::fromAxisAngle(rgt, angle) * orientation;
            orientation.normalize();
        }
        if (fabsf(smoothRoll) > 0.0001f) {
            float angle = deg2rad(-smoothRoll * ROLL_RATE * dt);
            orientation = Quat::fromAxisAngle(fwd, angle) * orientation;
            orientation.normalize();
        }

        // Re-read forward after rotation
        fwd = orientation.forward();

        // --- Clutch: stabilizer — kill all velocity ---
        if (clutch > 0.1f) {
            // Lerp velocity toward zero based on clutch amount
            float dampFactor = 1.0f - (clutch * 5.0f * dt); // higher clutch = faster stop
            if (dampFactor < 0) dampFactor = 0;
            velocity = velocity * dampFactor;
        }

        // --- Thrust (gas pedal) — always forward ---
        if (throttle > 0.01f) {
            velocity += fwd * (throttle * THRUST_ACCEL * dt);
        }

        // --- Brake — decelerate, then reverse ---
        if (brake > 0.01f) {
            // Check if we're moving forward (velocity aligned with facing)
            float fwdSpeed = velocity.dot(fwd);
            float spd = velocity.length();

            if (spd > 1.0f && fwdSpeed > 0) {
                // Moving forward — decelerate along velocity direction
                Vec3 velDir = velocity.normalized();
                float decel = brake * BRAKE_DECEL * dt;
                if (decel > spd) decel = spd;
                velocity = velocity - velDir * decel;
            } else {
                // Stopped or already going backward — apply reverse thrust
                velocity += fwd * (-brake * THRUST_ACCEL * dt);
            }
        }

        // NO DRAG — this is space. Speed persists until brake or clutch.

        // Warp drive
        if (warping && warpFuel > 0) {
            velocity += fwd * (WARP_SPEED * 2.0f * dt); // strong acceleration toward warp speed
            warpFuel -= WARP_DRAIN * dt;
            if (warpFuel <= 0) {
                warpFuel = 0;
                warping = false;
            }
        } else if (warping && warpFuel <= 0) {
            warping = false;
        }

        // No passive warp fuel regen -- must craft Warp Fuel Cells

        // Clamp speed
        float maxSpd = warping ? WARP_SPEED : MAX_SPEED;
        float rawSpeed = velocity.length();
        if (rawSpeed > maxSpd) {
            velocity = velocity.normalized() * maxSpd;
            rawSpeed = maxSpd;
        }
        // Negative speed when moving backward relative to facing
        float fwdDot = velocity.dot(fwd);
        speed = (fwdDot >= 0) ? rawSpeed : -rawSpeed;

        // Orbit lock braking — smooth decel over ~2.5 seconds
        if (orbitBraking) {
            // Ease-out curve: starts strong, gets gentler as you slow down
            float spd = velocity.length();
            float t = orbitBrakeTimer / 2.5f; // 0..1 normalized time remaining
            float dampRate = 2.0f + t * 3.0f;  // stronger at start (5), gentler at end (2)
            float dampFactor = 1.0f - (dampRate * dt);
            if (dampFactor < 0) dampFactor = 0;
            velocity = velocity * dampFactor;
            orbitBrakeTimer -= dt;
            if (orbitBrakeTimer <= 0 || spd < 0.5f) {
                velocity = Vec3(0, 0, 0);
                orbitBraking = false;
            }
        }

        // When orbit locked, add the body's orbital velocity so we follow it
        if (orbitLocked) {
            position += orbitVelocity * dt;
        }

        // Update position
        position += velocity * dt;

        // Passive HP regen — 0.2 HP/sec (1 HP every 5s, ~8.3 min full heal)
        float effMaxHP = effectiveMaxHP();
        if (hp < effMaxHP && hp > 0) {
            hp += 0.2f * dt;
            if (hp > effMaxHP) hp = effMaxHP;
        }

        // Shield: no regen — once broken, it's gone. Craft a new one.

        // Screen shake decay
        if (screenShakeTimer > 0) {
            screenShakeTimer -= dt;
            if (screenShakeTimer <= 0) {
                screenShake = 0;
                screenShakeTimer = 0;
            } else {
                // Decay shake intensity
                screenShake *= (1.0f - 3.0f * dt);
                if (screenShake < 0.1f) screenShake = 0;
            }
        }
        justCollided = false;
    }
};
