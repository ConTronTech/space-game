#pragma once
// Engine exhaust particle system

#include <GL/gl.h>
#include <cmath>
#include "../core/math_utils.h"

constexpr int MAX_PARTICLES = 300;

struct Particle {
    Vec3 pos;
    Vec3 vel;
    float life;      // seconds remaining
    float maxLife;
    float size;
    float r, g, b, a;
    bool active;
};

struct ParticleSystem {
    Particle particles[MAX_PARTICLES];
    int nextSlot;
    float spawnAccum;  // accumulator for spawn timing

    void init() {
        for (int i = 0; i < MAX_PARTICLES; i++) {
            particles[i].active = false;
        }
        nextSlot = 0;
        spawnAccum = 0;
    }

    void emit(const Vec3& pos, const Vec3& baseVel, float spread, float speed,
              float life, float size, float r, float g, float b) {
        Particle& p = particles[nextSlot];
        nextSlot = (nextSlot + 1) % MAX_PARTICLES;

        p.active = true;
        p.pos = pos;
        // Random spread around base velocity direction
        p.vel = Vec3(
            baseVel.x + randf(-spread, spread),
            baseVel.y + randf(-spread, spread),
            baseVel.z + randf(-spread, spread)
        ) * speed;
        p.life = life + randf(-life * 0.2f, life * 0.2f);
        p.maxLife = p.life;
        p.size = size + randf(-size * 0.3f, size * 0.3f);
        p.r = r;
        p.g = g;
        p.b = b;
        p.a = 1.0f;
    }

    void update(float dt) {
        for (int i = 0; i < MAX_PARTICLES; i++) {
            Particle& p = particles[i];
            if (!p.active) continue;
            p.pos = p.pos + p.vel * dt;
            p.life -= dt;
            // Fade out
            float t = p.life / p.maxLife;
            p.a = t;
            // Shrink slightly
            p.size *= (1.0f - 0.5f * dt);
            if (p.life <= 0) p.active = false;
        }
    }

    // Emit engine exhaust — locked to bottom center of view, no vertical spread
    void emitExhaust(float dt, const Vec3& shipPos, const Vec3& shipFwd, const Vec3& shipUp,
                     const Vec3& shipRight,
                     const Vec3& shipVelocity, const Vec3& orbitVelocity,
                     float throttle, float brake, bool warping) {
        if (throttle < 0.01f && brake < 0.01f && !warping) {
            spawnAccum = 0;
            return;
        }

        // Exhaust from behind ship, bottom center — visible from cockpit
        Vec3 exhaustPos = shipPos - shipFwd * 4.0f - shipUp * 1.8f;
        Vec3 exhaustDir = shipFwd * (-1.0f);
        Vec3 totalVel = shipVelocity + orbitVelocity;

        // Dense spawn rates
        float rate;
        if (warping) {
            rate = 250.0f;
        } else if (throttle > 0.01f) {
            rate = 60.0f + throttle * 180.0f; // 60-240 particles/sec
        } else {
            rate = 40.0f + brake * 100.0f;
        }

        spawnAccum += rate * dt;

        while (spawnAccum >= 1.0f) {
            spawnAccum -= 1.0f;

            if (warping) {
                // Warp: bright blue-white streaks, horizontal spread only
                Vec3 spreadDir = exhaustDir + shipRight * randf(-0.2f, 0.2f);
                emit(exhaustPos + shipRight * randf(-0.5f, 0.5f),
                     spreadDir, 0.0f, 80.0f + randf(0, 40.0f),
                     0.6f, 1.5f + randf(0, 1.0f),
                     0.4f, 0.6f, 1.0f);
            } else if (throttle > 0.01f) {
                // Thrust: dense orange-yellow, horizontal spread only
                float intensity = throttle;
                Vec3 spawnOfs = shipRight * randf(-0.6f, 0.6f); // spread left-right
                emit(exhaustPos + spawnOfs + totalVel * randf(0, 0.01f),
                     exhaustDir + shipRight * randf(-0.08f, 0.08f), // slight horizontal spread
                     0.0f, 18.0f + intensity * 35.0f,
                     0.3f + intensity * 0.4f,
                     0.4f + intensity * 0.5f,
                     1.0f, 0.5f + randf(0, 0.3f), 0.1f + randf(0, 0.15f));
            } else {
                // Brake: red from front, horizontal only
                Vec3 brakePos = shipPos + shipFwd * 3.0f - shipUp * 1.0f;
                Vec3 spawnOfs = shipRight * randf(-0.4f, 0.4f);
                emit(brakePos + spawnOfs,
                     shipFwd + shipRight * randf(-0.08f, 0.08f),
                     0.0f, 12.0f + brake * 25.0f,
                     0.3f, 0.3f + brake * 0.3f,
                     1.0f, 0.2f + randf(0, 0.15f), 0.1f);
            }
        }
    }

    void draw() {
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE); // additive blending for glow
        glDepthMask(GL_FALSE);

        glPointSize(1.0f); // will be set per particle

        for (int i = 0; i < MAX_PARTICLES; i++) {
            const Particle& p = particles[i];
            if (!p.active) continue;

            glPointSize(p.size * 3.0f);
            glColor4f(p.r, p.g, p.b, p.a * 0.8f);
            glBegin(GL_POINTS);
            glVertex3f(p.pos.x, p.pos.y, p.pos.z);
            glEnd();

            // Dimmer, larger glow point
            glPointSize(p.size * 6.0f);
            glColor4f(p.r, p.g, p.b, p.a * 0.2f);
            glBegin(GL_POINTS);
            glVertex3f(p.pos.x, p.pos.y, p.pos.z);
            glEnd();
        }

        glDepthMask(GL_TRUE);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glPointSize(1.0f);
    }
};
