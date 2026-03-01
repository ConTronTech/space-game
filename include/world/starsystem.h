#pragma once
// Star system — sun, planets, moons, procedural generation
// Designed for multi-system support: each StarSystem is self-contained

#include <GL/gl.h>
#include <GL/glu.h>
#include <vector>
#include <cmath>
#include "../core/math_utils.h"
#include "planet_mesh.h"

// ============ CELESTIAL BODY ============
struct CelestialBody {
    float orbitRadius;      // distance from parent (sun or planet)
    float orbitSpeed;       // radians/sec
    float orbitAngle;       // current angle
    float orbitTilt;        // orbital plane tilt (degrees)
    float radius;           // body radius
    float r, g, b;          // color
    float rotationSpeed;    // self-rotation speed
    float rotationAngle;    // current self-rotation
    bool hasRings;
    std::vector<CelestialBody> moons;

    Vec3 getPosition(float parentX = 0, float parentY = 0, float parentZ = 0) const {
        float tiltRad = deg2rad(orbitTilt);
        float x = parentX + orbitRadius * cosf(orbitAngle);
        float y = parentY + orbitRadius * sinf(orbitAngle) * sinf(tiltRad);
        float z = parentZ + orbitRadius * sinf(orbitAngle) * cosf(tiltRad);
        return Vec3(x, y, z);
    }

    void update(float dt) {
        orbitAngle += orbitSpeed * dt;
        if (orbitAngle > 2.0f * (float)M_PI) orbitAngle -= 2.0f * (float)M_PI;
        rotationAngle += rotationSpeed * dt;
        for (auto& moon : moons) {
            moon.update(dt);
        }
    }
};

// ============ MESH MANAGER ============
struct PlanetMeshManager {
    std::vector<PlanetMesh> planetMeshes;
    std::vector<PlanetMesh> moonMeshes;

    void generateForSystem(const std::vector<CelestialBody>& planets, unsigned int systemSeed, float sunRadius = 150.0f) {
        planetMeshes.clear();
        moonMeshes.clear();

        // Goldilocks zone: based on sun size
        // Inner edge ~15x sun radius, outer edge ~35x sun radius
        float goldiInner = sunRadius * 15.0f;
        float goldiOuter = sunRadius * 35.0f;
        // Too-close zone (scorched): < 10x sun radius
        float scorchedEdge = sunRadius * 10.0f;

        for (size_t i = 0; i < planets.size(); i++) {
            const auto& planet = planets[i];
            PlanetMesh mesh;

            unsigned int pseed = systemSeed * 1337 + (unsigned int)i * 7919;
            PlanetTerrainType type;

            float dist = planet.orbitRadius;

            if (planet.radius > 80.0f) {
                type = TERRAIN_GAS_GIANT;
            } else if (dist < scorchedEdge) {
                // Too close to sun — volcanic/barren
                type = (pseed % 2 == 0) ? TERRAIN_VOLCANIC : TERRAIN_BARREN;
            } else if (dist < goldiInner) {
                // Hot zone — rocky/barren
                type = (pseed % 2 == 0) ? TERRAIN_ROCKY : TERRAIN_BARREN;
            } else if (dist <= goldiOuter) {
                // Goldilocks — oceanic (water!) or rocky with life
                type = (pseed % 3 == 0) ? TERRAIN_ROCKY : TERRAIN_OCEANIC;
            } else {
                // Far from sun — icy
                type = (pseed % 3 == 0) ? TERRAIN_BARREN : TERRAIN_ICY;
            }

            int subdivs = 5;
            if (planet.radius > 60.0f) subdivs = 6;

            mesh.generate(planet.radius, pseed, subdivs, type);
            planetMeshes.push_back(std::move(mesh));

            // Moons inherit zone influence but tend barren/icy
            for (size_t m = 0; m < planet.moons.size(); m++) {
                const auto& moon = planet.moons[m];
                PlanetMesh moonMesh;
                unsigned int mseed = pseed * 31 + (unsigned int)m * 127;

                PlanetTerrainType moonType;
                if (dist <= goldiOuter && dist >= goldiInner) {
                    // Goldilocks moon — could have ice or be rocky
                    switch (mseed % 3) {
                        case 0: moonType = TERRAIN_ICY; break;
                        case 1: moonType = TERRAIN_ROCKY; break;
                        default: moonType = TERRAIN_BARREN; break;
                    }
                } else if (dist < goldiInner) {
                    moonType = (mseed % 2 == 0) ? TERRAIN_BARREN : TERRAIN_ROCKY;
                } else {
                    moonType = (mseed % 2 == 0) ? TERRAIN_ICY : TERRAIN_BARREN;
                }

                moonMesh.generate(moon.radius, mseed, 4, moonType);
                moonMeshes.push_back(std::move(moonMesh));
            }
        }
    }

    void cleanup() {
        for (auto& m : planetMeshes) m.cleanup();
        for (auto& m : moonMeshes) m.cleanup();
    }
};

// ============ SUN ============
struct Sun {
    float radius;
    float r, g, b;          // base color
    float intensity;         // glow intensity
    Vec3 position;           // always at system origin (0,0,0)

    void draw() {
        // Core sphere only — no glow for now (was causing dark quad artifacts)
        glColor3f(r, g, b);
        glPushMatrix();
        glTranslatef(position.x, position.y, position.z);
        GLUquadric* quad = gluNewQuadric();
        gluSphere(quad, radius, 32, 32);
        gluDeleteQuadric(quad);
        glPopMatrix();
    }
};

// ============ STAR SYSTEM ============
struct StarSystem {
    unsigned int seed;
    Sun sun;
    std::vector<CelestialBody> planets;
    PlanetMeshManager meshManager;

    void generate(unsigned int systemSeed) {
        seed = systemSeed;
        srand(seed);

        // Generate sun — large scale
        sun.position = Vec3(0, 0, 0);
        sun.radius = randf(800.0f, 2000.0f);
        // Sun color variation
        int sunType = rand() % 5;
        switch (sunType) {
            case 0: sun.r = 1.0f;  sun.g = 0.95f; sun.b = 0.8f;  break; // Yellow (G-type)
            case 1: sun.r = 0.7f;  sun.g = 0.85f; sun.b = 1.0f;  break; // Blue-white (A-type)
            case 2: sun.r = 1.0f;  sun.g = 0.6f;  sun.b = 0.3f;  break; // Orange (K-type)
            case 3: sun.r = 1.0f;  sun.g = 0.4f;  sun.b = 0.2f;  break; // Red (M-type)
            case 4: sun.r = 1.0f;  sun.g = 1.0f;  sun.b = 0.95f; break; // White (F-type)
        }
        sun.intensity = randf(0.8f, 1.2f);

        // Generate planets
        int numPlanets = 3 + (rand() % 6); // 3-8 planets
        float orbitDist = sun.radius * 8.0f + randf(20000.0f, 40000.0f);

        planets.clear();
        for (int i = 0; i < numPlanets; i++) {
            CelestialBody planet;
            planet.orbitRadius = orbitDist;
            planet.orbitSpeed = randf(0.0001f, 0.0005f) / sqrtf(orbitDist / 20000.0f); // Kepler, near-realistic slow
            planet.orbitAngle = randf(0, 2.0f * (float)M_PI);
            planet.orbitTilt = randf(-10.0f, 10.0f);
            planet.rotationSpeed = randf(0.005f, 0.02f); // slow realistic spin
            planet.rotationAngle = 0;
            planet.hasRings = (rand() % 6 == 0); // ~16% chance

            // Size — inner planets smaller, outer bigger (10x scale)
            if (i < numPlanets / 2) {
                planet.radius = randf(150.0f, 450.0f);
            } else {
                planet.radius = randf(400.0f, 1200.0f);
            }

            // Color
            int colorType = rand() % 7;
            switch (colorType) {
                case 0: planet.r = 0.3f;  planet.g = 0.5f;  planet.b = 0.8f;  break; // Blue
                case 1: planet.r = 0.8f;  planet.g = 0.4f;  planet.b = 0.2f;  break; // Mars-red
                case 2: planet.r = 0.6f;  planet.g = 0.55f; planet.b = 0.4f;  break; // Sandy
                case 3: planet.r = 0.2f;  planet.g = 0.6f;  planet.b = 0.3f;  break; // Green
                case 4: planet.r = 0.7f;  planet.g = 0.7f;  planet.b = 0.75f; break; // Ice
                case 5: planet.r = 0.8f;  planet.g = 0.6f;  planet.b = 0.4f;  break; // Gas giant tan
                case 6: planet.r = 0.5f;  planet.g = 0.3f;  planet.b = 0.6f;  break; // Purple
            }

            // Moons
            int numMoons = rand() % 3; // 0-2 moons
            if (planet.radius > 30.0f) numMoons += rand() % 2; // bigger planets = more moons
            for (int m = 0; m < numMoons; m++) {
                CelestialBody moon;
                moon.orbitRadius = planet.radius * 2.5f + randf(150.0f, 500.0f) + m * 400.0f;
                // Kepler-ish: closer moons orbit faster
                moon.orbitSpeed = randf(0.001f, 0.005f) / sqrtf(moon.orbitRadius / 500.0f);
                moon.orbitAngle = randf(0, 2.0f * (float)M_PI);
                moon.orbitTilt = randf(-15.0f, 15.0f);
                moon.radius = randf(40.0f, planet.radius * 0.3f);
                moon.rotationSpeed = randf(0.01f, 0.04f); // slow realistic spin
                moon.rotationAngle = 0;
                moon.hasRings = false;
                moon.r = randf(0.4f, 0.7f);
                moon.g = randf(0.4f, 0.7f);
                moon.b = randf(0.4f, 0.7f);
                planet.moons.push_back(moon);
            }

            planets.push_back(planet);
            orbitDist += randf(30000.0f, 80000.0f) + planet.radius * 10.0f;
        }

        // Generate planet meshes (pass sun radius for goldilocks zone calc)
        meshManager.generateForSystem(planets, seed, sun.radius);

        // Restore random seed so it doesn't affect other systems
        srand((unsigned)time(nullptr));
    }

    void update(float dt) {
        for (auto& planet : planets) {
            planet.update(dt);
        }
    }

    void drawOrbit(const CelestialBody& body, float px, float py, float pz) {
        glColor4f(0.3f, 0.3f, 0.3f, 0.15f);
        glLineWidth(1);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 64; i++) {
            float a = i * 2.0f * (float)M_PI / 64.0f;
            float tiltRad = deg2rad(body.orbitTilt);
            float ox = px + body.orbitRadius * cosf(a);
            float oy = py + body.orbitRadius * sinf(a) * sinf(tiltRad);
            float oz = pz + body.orbitRadius * sinf(a) * cosf(tiltRad);
            glVertex3f(ox, oy, oz);
        }
        glEnd();
    }

    void drawRings(const CelestialBody& body) {
        if (!body.hasRings) return;
        glColor4f(body.r * 0.7f, body.g * 0.7f, body.b * 0.7f, 0.5f);
        glPushMatrix();
        glRotatef(75.0f, 1, 0, 0);
        float innerR = body.radius * 1.4f;
        float outerR = body.radius * 2.2f;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 48; i++) {
            float a = i * 2.0f * (float)M_PI / 48.0f;
            glVertex3f(cosf(a) * innerR, sinf(a) * innerR, 0);
            glVertex3f(cosf(a) * outerR, sinf(a) * outerR, 0);
        }
        glEnd();
        glPopMatrix();
    }

    // Legacy drawBody for fallback (unused now but kept)
    void drawBody(const CelestialBody& body, float px, float py, float pz) {
        Vec3 pos = body.getPosition(px, py, pz);
        drawOrbit(body, px, py, pz);

        glColor3f(body.r, body.g, body.b);
        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);
        glRotatef(rad2deg(body.rotationAngle), 0, 1, 0);
        GLUquadric* quad = gluNewQuadric();
        gluQuadricNormals(quad, GLU_SMOOTH);
        gluSphere(quad, body.radius, 24, 24);
        drawRings(body);
        gluDeleteQuadric(quad);
        glPopMatrix();

        for (const auto& moon : body.moons) {
            drawBody(moon, pos.x, pos.y, pos.z);
        }
    }

    void setupLighting(const Vec3& shipPos) {
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_LIGHT1); // ship spotlight (set up in main.cpp)

        // Sun position relative to camera (already translated by ship pos in main)
        float lightPos[] = {sun.position.x, sun.position.y, sun.position.z, 1.0f};
        float lightDiffuse[] = {sun.r * sun.intensity, sun.g * sun.intensity, sun.b * sun.intensity, 1.0f};
        float lightAmbient[] = {0.02f, 0.02f, 0.03f, 1.0f};
        float lightSpecular[] = {0.5f, 0.5f, 0.5f, 1.0f};

        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
        glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
        glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);

        // Attenuation — very gentle so distant planets still get some light
        // No attenuation — sun lights everything in the system equally
        glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.0f);
        glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.0f);

        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

        float matSpec[] = {0.3f, 0.3f, 0.3f, 1.0f};
        glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
        glMaterialf(GL_FRONT, GL_SHININESS, 20.0f);

        // Dark global ambient so shadow sides are properly dark
        float globalAmbient[] = {0.01f, 0.01f, 0.015f, 1.0f};
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);
    }

    void disableLighting() {
        glDisable(GL_LIGHTING);
        glDisable(GL_LIGHT0);
        glDisable(GL_COLOR_MATERIAL);
    }

    void drawAtmosphere(const CelestialBody& body, const Vec3& pos, const Vec3& camPos) {
        float dist = (pos - camPos).length();
        float atmRange = body.radius * 15.0f; // visible from 15x radius away
        if (dist > atmRange) return;

        float atmR = body.radius * 1.15f; // slightly larger than planet

        float alpha;
        if (dist < atmR) {
            // Inside atmosphere — draw as screen tint, no depth test
            // Closer to surface = stronger tint
            float surfaceDist = dist - body.radius;
            float atmThickness = atmR - body.radius;
            alpha = 0.15f * (1.0f - fmaxf(surfaceDist / atmThickness, 0.0f));
        } else {
            alpha = 1.0f - (dist / atmRange);
            alpha *= 0.25f; // subtle glow from outside
        }

        glPushMatrix();
        glTranslatef(pos.x, pos.y, pos.z);

        bool insideAtm = (dist < atmR);

        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        if (insideAtm) glDisable(GL_DEPTH_TEST); // don't let cockpit block atmosphere

        // Atmosphere color tinted by planet color but shifted blue
        float ar = body.r * 0.4f + 0.2f;
        float ag = body.g * 0.4f + 0.3f;
        float ab = body.b * 0.3f + 0.5f;

        // Draw multiple transparent shells for glow effect
        for (int shell = 0; shell < 3; shell++) {
            float shellR = atmR + body.radius * 0.05f * shell;
            float shellAlpha = alpha * (1.0f - shell * 0.3f);
            glColor4f(ar, ag, ab, shellAlpha);
            GLUquadric* quad = gluNewQuadric();
            gluQuadricNormals(quad, GLU_NONE);
            gluSphere(quad, shellR, 24, 24);
            gluDeleteQuadric(quad);
        }

        glDepthMask(GL_TRUE);
        if (insideAtm) glEnable(GL_DEPTH_TEST);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glPopMatrix();
    }

    void draw(const Vec3& camPos = Vec3(0,0,0)) {
        glEnable(GL_DEPTH_TEST);

        // Sun draws without lighting (it's emissive) — disable all lights
        glDisable(GL_LIGHTING);
        glDisable(GL_LIGHT1);
        sun.draw();
        glEnable(GL_LIGHT1); // re-enable ship spotlight

        // Enable lighting for planets
        setupLighting(Vec3(0,0,0));

        // Draw planets with mesh system
        int moonIdx = 0;
        for (size_t i = 0; i < planets.size(); i++) {
            const auto& planet = planets[i];
            Vec3 pos = planet.getPosition(sun.position.x, sun.position.y, sun.position.z);

            // Orbit line
            drawOrbit(planet, sun.position.x, sun.position.y, sun.position.z);

            // Planet mesh
            glPushMatrix();
            glTranslatef(pos.x, pos.y, pos.z);
            glRotatef(rad2deg(planet.rotationAngle), 0, 1, 0);

            if (i < meshManager.planetMeshes.size()) {
                float dist = (pos - camPos).length();
                meshManager.planetMeshes[i].updateLOD(dist);
                meshManager.planetMeshes[i].draw();
            }

            drawRings(planet);
            glPopMatrix();

            // Moons
            for (size_t m = 0; m < planet.moons.size(); m++) {
                const auto& moon = planet.moons[m];
                Vec3 mpos = moon.getPosition(pos.x, pos.y, pos.z);

                drawOrbit(moon, pos.x, pos.y, pos.z);

                glPushMatrix();
                glTranslatef(mpos.x, mpos.y, mpos.z);
                glRotatef(rad2deg(moon.rotationAngle), 0, 1, 0);

                if (moonIdx < (int)meshManager.moonMeshes.size()) {
                    float mdist = (mpos - camPos).length();
                    meshManager.moonMeshes[moonIdx].updateLOD(mdist);
                    meshManager.moonMeshes[moonIdx].draw();
                }

                glPopMatrix();
                moonIdx++;
            }
        }

        disableLighting();

        // Draw atmospheres (after lighting disabled, additive blend)
        for (const auto& planet : planets) {
            Vec3 ppos = planet.getPosition(sun.position.x, sun.position.y, sun.position.z);
            drawAtmosphere(planet, ppos, camPos);
        }
    }
};
