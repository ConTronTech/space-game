#pragma once
// MAP tab — top-down 2D system map with planet selection + zoom

#include "../ui_framework.h"
#include "../../world/starsystem.h"
#include "../../world/stations.h"
#include "../../ship/ship.h"
#include <cstdio>
#include <cmath>

struct MapTab {
    int selectedPlanet = 0;

    // References
    StarSystem* starSystem = nullptr;
    Ship* ship = nullptr;
    StationField* stationField = nullptr;

    void build(UIPanel& panel) {
        panel.minWidth = 600;
        panel.maxWidth = 700;

        panel.elements.push_back(UIElement::Custom(500,
            [this](float x, float y, float w, float h, TTF_Font* fs, TTF_Font* fm, bool focused) {
                draw(x, y, w, h, fs, fm, focused);
            },
            [this](int dir, int horiz) -> bool {
                if (!starSystem) return false;
                int count = (int)starSystem->planets.size();
                // L/R = switch planets
                if (horiz != 0) {
                    selectedPlanet += horiz;
                    if (selectedPlanet < 0) selectedPlanet = count - 1;
                    if (selectedPlanet >= count) selectedPlanet = 0;
                    return true;
                }
                // UP/DOWN = exit back to tab bar
                return false;
            },
            nullptr
        ));
    }

    void draw(float x, float y, float w, float h, TTF_Font* fs, TTF_Font* fm, bool focused = true) {
        if (!starSystem || !ship) return;

        UIText::render(fm, "SYSTEM MAP", x + w / 2, y, UIColors::textBright, true);

        // Map area below title, leaving room for info text at bottom
        float titleH = 24;
        float infoH = 36;
        float mapAreaH = h - titleH - infoH;
        float mapCX = x + w / 2;
        float mapCY = y - titleH - mapAreaH / 2;
        float mapR = fminf(w, mapAreaH) / 2.2f;

        float maxOrbit = 1;
        for (auto& p : starSystem->planets) {
            if (p.orbitRadius > maxOrbit) maxOrbit = p.orbitRadius;
        }
        float scale = mapR / maxOrbit;

        // Sun
        glColor4f(starSystem->sun.r, starSystem->sun.g, starSystem->sun.b, 1.0f);
        float sunR = 6.0f;
        if (sunR < 3) sunR = 3;
        glPointSize(sunR * 2);
        glBegin(GL_POINTS); glVertex2f(mapCX, mapCY); glEnd();

        // Goldilocks zone
        {
            float innerGold = starSystem->sun.radius * 15.0f;
            float outerGold = starSystem->sun.radius * 40.0f;
            float gr1 = innerGold * scale;
            float gr2 = outerGold * scale;
            glColor4f(0.0f, 0.6f, 0.3f, 0.1f);
            int segs = 64;
            glBegin(GL_TRIANGLE_STRIP);
            for (int i = 0; i <= segs; i++) {
                float a = (float)i / segs * 2 * M_PI;
                glVertex2f(mapCX + cosf(a) * gr1, mapCY + sinf(a) * gr1);
                glVertex2f(mapCX + cosf(a) * gr2, mapCY + sinf(a) * gr2);
            }
            glEnd();
            glColor4f(0.0f, 0.5f, 0.3f, 0.2f);
            glBegin(GL_LINE_LOOP);
            for (int i = 0; i < segs; i++) {
                float a = (float)i / segs * 2 * M_PI;
                glVertex2f(mapCX + cosf(a) * gr1, mapCY + sinf(a) * gr1);
            }
            glEnd();
            glBegin(GL_LINE_LOOP);
            for (int i = 0; i < segs; i++) {
                float a = (float)i / segs * 2 * M_PI;
                glVertex2f(mapCX + cosf(a) * gr2, mapCY + sinf(a) * gr2);
            }
            glEnd();
        }

        // Planets
        for (int i = 0; i < (int)starSystem->planets.size(); i++) {
            const auto& p = starSystem->planets[i];
            float orbitR = p.orbitRadius * scale;
            bool sel = focused && (i == selectedPlanet);

            // Orbit line
            glColor4f(0.2f, 0.3f, 0.25f, sel ? 0.6f : 0.2f);
            glLineWidth(sel ? 1.5f : 0.5f);
            int segs = 64;
            glBegin(GL_LINE_LOOP);
            for (int s = 0; s < segs; s++) {
                float a = (float)s / segs * 2 * M_PI;
                glVertex2f(mapCX + cosf(a) * orbitR, mapCY + sinf(a) * orbitR);
            }
            glEnd();

            // Planet dot
            float px = mapCX + cosf(p.orbitAngle) * orbitR;
            float py = mapCY + sinf(p.orbitAngle) * orbitR;
            float dotSize = fmaxf(3.0f, p.radius * scale * 0.15f);
            if (dotSize > 10) dotSize = 10;

            glColor4f(p.r, p.g, p.b, 1.0f);
            glPointSize(dotSize * 2);
            glBegin(GL_POINTS); glVertex2f(px, py); glEnd();

            // Selection ring
            if (sel) {
                glColor4f(0.0f, 1.0f, 0.55f, 0.8f);
                glLineWidth(2.0f);
                glBegin(GL_LINE_LOOP);
                for (int s = 0; s < 16; s++) {
                    float a = (float)s / 16 * 2 * M_PI;
                    glVertex2f(px + cosf(a) * (dotSize + 4), py + sinf(a) * (dotSize + 4));
                }
                glEnd();
            }

            // Label
            if (sel) {
                char label[64];
                snprintf(label, sizeof(label), "PLANET %d", i + 1);
                UIText::render(fs, label, px + dotSize + 8, py + 6, UIColors::textBright, false);

                // Info below map (within bounds)
                float infoY = y - h + infoH;
                char info[128];
                const char* terrainNames[] = {"Volcanic","Barren","Rocky","Temperate","Icy","Gas Giant"};
                int tIdx = 2;
                if (i < (int)starSystem->meshManager.planetMeshes.size())
                    tIdx = starSystem->meshManager.planetMeshes[i].terrainType;
                if (tIdx < 0) tIdx = 0; if (tIdx > 5) tIdx = 5;
                snprintf(info, sizeof(info), "%s  R:%.0f  Orbit:%.0f  Moons:%d",
                         terrainNames[tIdx], p.radius, p.orbitRadius, (int)p.moons.size());
                UIText::render(fs, info, x + w / 2, infoY, UIColors::text, true);

                // Station info
                if (stationField) {
                    int orbCount = 0, surfCount = 0;
                    for (auto& st : stationField->stations) {
                        if (st.parentPlanetIdx == i) {
                            if (st.type == STATION_ORBITAL) orbCount++;
                            else surfCount++;
                        }
                    }
                    if (orbCount > 0 || surfCount > 0) {
                        char stInfo[64];
                        snprintf(stInfo, sizeof(stInfo), "Stations: %d Orbital, %d Surface",
                                 orbCount, surfCount);
                        UIText::render(fs, stInfo, x + w / 2, infoY - 16, UIColors::info, true);
                    }
                }
            }

            // Moons
            for (auto& m : p.moons) {
                float moonR = m.orbitRadius * scale * 0.3f;
                if (moonR < 8) moonR = 8;
                float mx = px + cosf(m.orbitAngle) * moonR;
                float my = py + sinf(m.orbitAngle) * moonR;
                glColor4f(0.7f, 0.7f, 0.7f, 0.6f);
                glPointSize(2);
                glBegin(GL_POINTS); glVertex2f(mx, my); glEnd();
            }
        }

        // Ship marker
        {
            float sx = mapCX + ship->position.x * scale;
            float sy = mapCY + ship->position.z * scale;
            glColor4f(0.0f, 1.0f, 0.55f, 1.0f);
            float ms = 5;
            glBegin(GL_TRIANGLES);
            glVertex2f(sx, sy + ms);
            glVertex2f(sx - ms * 0.7f, sy - ms * 0.5f);
            glVertex2f(sx + ms * 0.7f, sy - ms * 0.5f);
            glEnd();
        }

    }
};
