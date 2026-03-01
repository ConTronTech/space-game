#pragma once
// Space stations — orbital and planetary, docking system
// Orbital: orbit a planet like moons
// Planetary: locked to planet surface, rotate with planet gravity

#include <vector>
#include <cmath>
#include <cstdio>
#include "../core/math_utils.h"
#include "../core/obj_loader.h"

enum StationType {
    STATION_ORBITAL,
    STATION_PLANETARY
};

struct Station {
    StationType type;
    int parentPlanetIdx;    // which planet this station belongs to

    // Orbital params (orbital stations only — orbit like moons)
    float orbitRadius;
    float orbitSpeed;
    float orbitAngle;
    float orbitTilt;

    // Planetary surface params (planetary stations only)
    float surfaceLat;       // latitude angle on planet surface (radians)
    float surfaceLon;       // longitude angle — rotates with planet

    // Visual
    float scale;
    float rotationAngle;    // self-rotation (orbital only)
    float rotationSpeed;

    // Docking
    float dockRadius;
    static constexpr float DOCK_SPEED_LIMIT = 30.0f;

    // Get orbital station position (same as moons)
    Vec3 getOrbitalPosition(float parentX, float parentY, float parentZ) const {
        float tiltRad = deg2rad(orbitTilt);
        float x = parentX + orbitRadius * cosf(orbitAngle);
        float y = parentY + orbitRadius * sinf(orbitAngle) * sinf(tiltRad);
        float z = parentZ + orbitRadius * sinf(orbitAngle) * cosf(tiltRad);
        return Vec3(x, y, z);
    }

    // Get planetary station position — on surface, rotates with planet
    Vec3 getPlanetaryPosition(float parentX, float parentY, float parentZ,
                              float planetRadius, float planetRotAngle) const {
        // surfaceLon rotates with planet
        float lon = surfaceLon + planetRotAngle;
        float x = parentX + planetRadius * cosf(surfaceLat) * sinf(lon);
        float y = parentY + planetRadius * sinf(surfaceLat);
        float z = parentZ + planetRadius * cosf(surfaceLat) * cosf(lon);
        // Offset slightly above surface so model isn't clipping
        Vec3 pos(x, y, z);
        Vec3 normal = (pos - Vec3(parentX, parentY, parentZ)).normalized();
        pos = pos + normal * (scale * 2.0f); // lift above surface
        return pos;
    }

    // Get surface normal (up direction) for planetary station
    Vec3 getSurfaceUp(float parentX, float parentY, float parentZ,
                      float planetRadius, float planetRotAngle) const {
        float lon = surfaceLon + planetRotAngle;
        float x = parentX + planetRadius * cosf(surfaceLat) * sinf(lon);
        float y = parentY + planetRadius * sinf(surfaceLat);
        float z = parentZ + planetRadius * cosf(surfaceLat) * cosf(lon);
        Vec3 pos(x, y, z);
        return (pos - Vec3(parentX, parentY, parentZ)).normalized();
    }

    void update(float dt) {
        if (type == STATION_ORBITAL) {
            orbitAngle += orbitSpeed * dt;
            if (orbitAngle > 2.0f * (float)M_PI) orbitAngle -= 2.0f * (float)M_PI;
            rotationAngle += rotationSpeed * dt;
        }
        // Planetary stations don't update — they follow planet rotation in getPosition
    }
};

struct StationField {
    std::vector<Station> stations;
    ObjMesh orbitalModel;
    ObjMesh planetaryModel;
    bool orbitalLoaded = false;
    bool planetaryLoaded = false;

    void loadModels() {
        if (orbitalModel.load("assets/models/stations/orbital/station.obj")) {
            orbitalLoaded = true;
            printf("[STATION] Orbital model loaded: %d tris\n", orbitalModel.triCount);
        }
        if (planetaryModel.load("assets/models/stations/planetary/station.obj")) {
            planetaryLoaded = true;
            printf("[STATION] Planetary model loaded: %d tris\n", planetaryModel.triCount);
        }
    }

    void generate(const std::vector<CelestialBody>& planets, unsigned int seed) {
        stations.clear();
        srand(seed + 9999);

        int numStations = 1 + (rand() % 3); // 1-3 stations
        printf("[STATION] Generating %d stations\n", numStations);

        for (int i = 0; i < numStations; i++) {
            Station s;
            s.parentPlanetIdx = rand() % (int)planets.size();
            const auto& parent = planets[s.parentPlanetIdx];

            // 50/50 orbital vs planetary
            s.type = (rand() % 2 == 0) ? STATION_ORBITAL : STATION_PLANETARY;

            // Scale
            s.scale = 2.0f;
            if (parent.radius > 600.0f) s.scale = 3.0f;

            if (s.type == STATION_ORBITAL) {
                // Orbit outside asteroid belts
                float moonClearance = 0;
                for (const auto& m : parent.moons) {
                    float edge = m.orbitRadius + m.radius * 2.0f;
                    if (edge > moonClearance) moonClearance = edge;
                }
                float clusterInner = fmaxf(parent.radius * 2.0f, moonClearance + parent.radius * 1.2f);
                float clusterOuter = clusterInner + parent.radius * 3.0f;
                float safeOrbitMin = clusterOuter + parent.radius * 0.5f;

                s.orbitRadius = safeOrbitMin + randf(100.0f, 500.0f);
                s.orbitSpeed = randf(0.002f, 0.008f) / sqrtf(s.orbitRadius / 500.0f);
                s.orbitAngle = randf(0, 2.0f * (float)M_PI);
                s.orbitTilt = randf(-10.0f, 10.0f);
                s.rotationSpeed = randf(0.01f, 0.05f);
                s.surfaceLat = 0;
                s.surfaceLon = 0;
            } else {
                // Planetary — fixed point on planet surface
                // Latitude between -60 and +60 degrees (avoid poles)
                s.surfaceLat = deg2rad(randf(-60.0f, 60.0f));
                s.surfaceLon = randf(0, 2.0f * (float)M_PI);
                s.orbitRadius = 0;
                s.orbitSpeed = 0;
                s.orbitAngle = 0;
                s.orbitTilt = 0;
                s.rotationSpeed = 0;
            }

            s.rotationAngle = 0;
            s.dockRadius = s.scale * 60.0f;

            printf("[STATION] %s station at P%d, scale=%.1f, dockR=%.1f\n",
                   s.type == STATION_ORBITAL ? "Orbital" : "Planetary",
                   s.parentPlanetIdx + 1, s.scale, s.dockRadius);

            stations.push_back(s);
        }

        srand((unsigned)time(nullptr));
    }

    void update(float dt) {
        for (auto& s : stations) {
            s.update(dt);
        }
    }

    // Get world position of a station
    Vec3 getStationWorldPos(int idx, const std::vector<CelestialBody>& planets, const Vec3& sunPos) const {
        const auto& s = stations[idx];
        const auto& parent = planets[s.parentPlanetIdx];
        Vec3 parentPos = parent.getPosition(sunPos.x, sunPos.y, sunPos.z);

        if (s.type == STATION_ORBITAL) {
            return s.getOrbitalPosition(parentPos.x, parentPos.y, parentPos.z);
        } else {
            return s.getPlanetaryPosition(parentPos.x, parentPos.y, parentPos.z,
                                          parent.radius, parent.rotationAngle);
        }
    }

    // Get surface up for planetary station (for orienting docked ship)
    Vec3 getStationUp(int idx, const std::vector<CelestialBody>& planets, const Vec3& sunPos) const {
        const auto& s = stations[idx];
        if (s.type != STATION_PLANETARY) return Vec3(0, 1, 0);
        const auto& parent = planets[s.parentPlanetIdx];
        Vec3 parentPos = parent.getPosition(sunPos.x, sunPos.y, sunPos.z);
        return s.getSurfaceUp(parentPos.x, parentPos.y, parentPos.z,
                              parent.radius, parent.rotationAngle);
    }

    // Get the full orientation of a station as a quaternion
    // This is the exact same transform used in draw() — ship copies this when docked
    Quat getStationOrientation(int idx, const std::vector<CelestialBody>& planets, const Vec3& sunPos) const {
        const auto& s = stations[idx];
        const auto& parent = planets[s.parentPlanetIdx];
        Vec3 parentPos = parent.getPosition(sunPos.x, sunPos.y, sunPos.z);
        Vec3 pos = getStationWorldPos(idx, planets, sunPos);

        if (s.type == STATION_PLANETARY) {
            Vec3 up = (pos - parentPos).normalized();
            Vec3 arb = (fabsf(up.y) < 0.9f) ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
            Vec3 right = up.cross(arb).normalized();
            Vec3 fwd = right.cross(up).normalized();
            return Quat::fromAxes(right, up, fwd);
        } else {
            // Orbital — just Y-rotation
            Vec3 fwd(sinf(s.rotationAngle), 0, cosf(s.rotationAngle));
            Vec3 up(0, 1, 0);
            Vec3 right = up.cross(fwd).normalized();
            return Quat::fromAxes(right, up, fwd);
        }
    }

    void draw(const Vec3& camPos, const std::vector<CelestialBody>& planets, const Vec3& sunPos) {
        if (!orbitalLoaded && !planetaryLoaded) return;

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_LIGHT1);
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

        for (int i = 0; i < (int)stations.size(); i++) {
            const auto& s = stations[i];
            const auto& parent = planets[s.parentPlanetIdx];
            Vec3 parentPos = parent.getPosition(sunPos.x, sunPos.y, sunPos.z);
            Vec3 pos = getStationWorldPos(i, planets, sunPos);

            float dist = (pos - camPos).length();
            if (dist > 50000.0f) continue;

            ObjMesh* model = nullptr;
            if (s.type == STATION_ORBITAL && orbitalLoaded) model = &orbitalModel;
            else if (s.type == STATION_PLANETARY && planetaryLoaded) model = &planetaryModel;
            if (!model) continue;

            glPushMatrix();
            glTranslatef(pos.x, pos.y, pos.z);

            if (s.type == STATION_PLANETARY) {
                // Orient station so Y-up aligns with surface normal (away from planet center)
                Vec3 up = (pos - parentPos).normalized();
                Vec3 arbitrary = (fabsf(up.y) < 0.9f) ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
                Vec3 right = up.cross(arbitrary).normalized();
                Vec3 fwd = right.cross(up).normalized();

                // Build rotation matrix: right=X, up=Y, fwd=Z
                float m[16] = {
                    right.x, right.y, right.z, 0,
                    up.x,    up.y,    up.z,    0,
                    fwd.x,   fwd.y,   fwd.z,   0,
                    0,       0,       0,       1
                };
                glMultMatrixf(m);
            } else {
                glRotatef(rad2deg(s.rotationAngle), 0, 1, 0);
            }

            glScalef(s.scale, s.scale, s.scale);
            model->draw();

            glPopMatrix();
        }

        glDisable(GL_COLOR_MATERIAL);
    }
};
