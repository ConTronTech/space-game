#pragma once
// HUD — flight overlay + world markers

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cstdio>
#include <algorithm>
#include "../../core/math_utils.h"
#include "../../ship/ship.h"
#include "../../world/starsystem.h"
#include "../../world/asteroids.h"
#include "../../combat/weapons.h"
#include "../ui_framework.h"

extern bool showDefaultUI;

struct HUD {
    TTF_Font* fontSmall = nullptr;
    TTF_Font* fontMed = nullptr;
    TTF_Font* fontLarge = nullptr;

    int screenW, screenH;

    void init(int w, int h) {
        screenW = w;
        screenH = h;

        const char* fontPaths[] = {
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
            nullptr
        };
        const char* fontPath = nullptr;
        for (int i = 0; fontPaths[i]; i++) {
            FILE* f = fopen(fontPaths[i], "r");
            if (f) { fclose(f); fontPath = fontPaths[i]; break; }
        }
        if (fontPath) {
            fontSmall = TTF_OpenFont(fontPath, 12);
            fontMed   = TTF_OpenFont(fontPath, 18);
            fontLarge = TTF_OpenFont(fontPath, 28);
        } else {
            fprintf(stderr, "Warning: No font found, HUD text disabled\n");
        }
    }

    void cleanup() {
        if (fontSmall) TTF_CloseFont(fontSmall);
        if (fontMed)   TTF_CloseFont(fontMed);
        if (fontLarge) TTF_CloseFont(fontLarge);
    }

    void beginOverlay() {
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);
        glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
        glOrtho(0, screenW, 0, screenH, -1, 1);
        glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    void endOverlay() {
        glPopMatrix();
        glMatrixMode(GL_PROJECTION); glPopMatrix();
        glMatrixMode(GL_MODELVIEW);
        glEnable(GL_DEPTH_TEST);
    }

    // ================================================================
    // MAIN HUD — one container, bottom center
    // ================================================================
    void drawHUD(const Ship& ship, const WeaponSystem& wpn) {
        beginOverlay();

        char buf[128];
        float cx = screenW / 2.0f;
        float cy = screenH / 2.0f;

        // --- CENTER RETICLE ---
        glColor4f(0.0f, 1.0f, 0.4f, 0.7f);
        glLineWidth(2);
        float rSize = 12;
        glBegin(GL_LINES);
        glVertex2f(cx - rSize, cy); glVertex2f(cx - rSize/3, cy);
        glVertex2f(cx + rSize/3, cy); glVertex2f(cx + rSize, cy);
        glVertex2f(cx, cy - rSize/3); glVertex2f(cx, cy + rSize/3);
        glEnd();

        // Orbit lock brackets on reticle
        if (ship.orbitLocked) {
            float pulse = 0.6f + 0.4f * sinf(SDL_GetTicks() * 0.004f);
            glColor4f(0.0f, 1.0f, 0.5f, pulse);
            glLineWidth(2);
            float bk = 22;
            glBegin(GL_LINES);
            glVertex2f(cx - bk, cy + bk*0.6f); glVertex2f(cx - bk, cy - bk*0.6f);
            glVertex2f(cx + bk, cy + bk*0.6f); glVertex2f(cx + bk, cy - bk*0.6f);
            glEnd();
        } else if (ship.nearPlanet) {
            float flash = (((int)(SDL_GetTicks() / 500)) % 2 == 0) ? 0.8f : 0.3f;
            glColor4f(1.0f, 0.9f, 0.2f, flash);
            glLineWidth(1);
            float bk = 24;
            glBegin(GL_LINE_LOOP);
            glVertex2f(cx - bk, cy + bk*0.6f);
            glVertex2f(cx + bk, cy + bk*0.6f);
            glVertex2f(cx + bk, cy - bk*0.6f);
            glVertex2f(cx - bk, cy - bk*0.6f);
            glEnd();
        }

        // --- DEATH OVERLAY (red tint only — text handled by popup) ---
        if (ship.dead) {
            glColor4f(0.8f, 0.0f, 0.0f, 0.35f);
            glBegin(GL_QUADS);
            glVertex2f(0, 0); glVertex2f(screenW, 0);
            glVertex2f(screenW, screenH); glVertex2f(0, screenH);
            glEnd();

            // Respawn countdown
            snprintf(buf, sizeof(buf), "Respawning in %.0f...", ship.deathTimer > 0 ? ship.deathTimer : 0.0f);
            UIText::render(fontSmall, buf, cx, cy - 10, UIColor(0.8f, 0.8f, 0.8f, 0.8f), true);
        }

        // --- COLLISION FLASH (red tint only — text handled by popup) ---
        if (!ship.dead && ship.screenShake > 0.5f) {
            float flashAlpha = (ship.screenShake / 15.0f) * 0.4f;
            if (flashAlpha > 0.4f) flashAlpha = 0.4f;
            glColor4f(1.0f, 0.1f, 0.0f, flashAlpha);
            glBegin(GL_QUADS);
            glVertex2f(0, 0); glVertex2f(screenW, 0);
            glVertex2f(screenW, screenH); glVertex2f(0, screenH);
            glEnd();
        }

        // === BOTTOM HUD — 3 containers (only if no cockpit screens) ===
        if (showDefaultUI) {
        Vec3 fwd = ship.orientation.forward();
        float heading = rad2deg(atan2f(fwd.x, -fwd.z));
        if (heading < 0) heading += 360.0f;
        float pitch = rad2deg(asinf(std::clamp(fwd.y, -1.0f, 1.0f)));

        float hpPct = ship.hp / ship.effectiveMaxHP();
        float warpPct = ship.warpFuel / Ship::MAX_WARP_FUEL;
        UIColor hpCol = (hpPct > 0.6f) ? UIColors::success :
                        (hpPct > 0.3f) ? UIColors::warning : UIColors::danger;
        UIColor fuelCol = (warpPct > 0.4f)  ? UIColors::info :
                          (warpPct > 0.15f) ? UIColors::warning : UIColors::danger;

        int tw, th;
        float pad = 8;
        float lineH = 16;
        float panelH = lineH * 3 + pad * 2 + 6;
        float gap = 8;
        float totalW = screenW - 40;   // 20px margin each side
        float sectionW = (totalW - gap * 2) / 3.0f;  // even third split
        float leftW = sectionW;
        float midW = sectionW;
        float rightW = sectionW;
        float baseY = 6;
        float leftX = 20;
        float midX = leftX + leftW + gap;
        float rightX = midX + midW + gap;

        // --- LEFT PANEL: Flight data ---
        {
            glColor4f(UIColors::bg.r, UIColors::bg.g, UIColors::bg.b, 0.85f);
            UIDraw::quad(leftX, baseY, leftW, panelH);
            glColor4f(UIColors::border.r, UIColors::border.g, UIColors::border.b, UIColors::border.a);
            UIDraw::border(leftX, baseY, leftW, panelH, 1.5f);

            float tx = leftX + pad;
            float row1 = baseY + panelH - pad - 2;
            float row2 = row1 - lineH - 2;
            float row3 = row2 - lineH - 2;

            // Row 1: THR | STB | BRK
            snprintf(buf, sizeof(buf), "THR %3.0f%%", ship.throttle * 100);
            UIText::render(fontSmall, buf, tx, row1, UIColors::textBright, false);
            snprintf(buf, sizeof(buf), "STB %3.0f%%", ship.clutch * 100);
            UIText::render(fontSmall, buf, leftX + leftW/2, row1, UIColors::text, true);
            snprintf(buf, sizeof(buf), "BRK %3.0f%%", ship.brake * 100);
            UIText::measure(fontSmall, buf, tw, th);
            UIText::render(fontSmall, buf, leftX + leftW - pad - tw, row1, UIColors::text, false);

            // Row 2: X Y Z
            snprintf(buf, sizeof(buf), "X:%+.0f  Y:%+.0f  Z:%+.0f",
                     ship.position.x, ship.position.y, ship.position.z);
            UIText::render(fontSmall, buf, leftX + leftW/2, row2, UIColors::textDim, true);

            // Row 3: SPD | HULL% | HDG | PIT
            snprintf(buf, sizeof(buf), "SPD %.0f", ship.speed);
            UIText::render(fontSmall, buf, tx, row3, UIColors::textBright, false);
            snprintf(buf, sizeof(buf), "HULL %.0f%%", hpPct * 100);
            UIText::render(fontSmall, buf, tx + 80, row3, hpCol, false);
            snprintf(buf, sizeof(buf), "HDG %03.0f", heading);
            UIText::render(fontSmall, buf, tx + 175, row3, UIColors::text, false);
            snprintf(buf, sizeof(buf), "PIT %+.1f", pitch);
            UIText::render(fontSmall, buf, tx + 265, row3, UIColors::text, false);
        }

        // --- MIDDLE PANEL: Detection + status ---
        {
            glColor4f(UIColors::bg.r, UIColors::bg.g, UIColors::bg.b, 0.85f);
            UIDraw::quad(midX, baseY, midW, panelH);
            glColor4f(UIColors::border.r, UIColors::border.g, UIColors::border.b, UIColors::border.a);
            UIDraw::border(midX, baseY, midW, panelH, 1.5f);

            float tx = midX + pad;
            float row1 = baseY + panelH - pad - 2;
            float row2 = row1 - lineH - 2;
            float row3 = row2 - lineH - 2;

            // Row 1: Asteroid detection
            if (ship.nearestAsteroidDist < 750.0f) {
                snprintf(buf, sizeof(buf), "AST: %.0fm DANGER", ship.nearestAsteroidDist);
                UIText::render(fontSmall, buf, midX + midW/2, row1, UIColors::danger, true);
            } else if (ship.nearestAsteroidDist < 1500.0f) {
                snprintf(buf, sizeof(buf), "AST: %.0fm", ship.nearestAsteroidDist);
                UIText::render(fontSmall, buf, midX + midW/2, row1, UIColors::warning, true);
            } else {
                UIText::render(fontSmall, "AST: CLEAR", midX + midW/2, row1, UIColors::textDim, true);
            }

            // Row 2: Belt status / lock info
            if (wpn.current == WPN_MISSILE && wpn.hasLock) {
                float lockDist = (wpn.lockTarget - ship.position).length();
                snprintf(buf, sizeof(buf), "LOCK: %.0fm", lockDist);
                float flash = (((int)(SDL_GetTicks() / 300)) % 2 == 0) ? 1.0f : 0.5f;
                UIText::render(fontSmall, buf, midX + midW/2, row2,
                               UIColors::danger.withAlpha(flash), true);
            } else if (ship.inAsteroidBelt) {
                UIText::render(fontSmall, "BELT: INSIDE", midX + midW/2, row2, UIColors::text, true);
            } else {
                UIText::render(fontSmall, "BELT: OUTSIDE", midX + midW/2, row2, UIColors::textDim, true);
            }

            // Row 3: Status (persistent states)
            if (ship.warping) {
                float pulse = 0.7f + 0.3f * sinf(SDL_GetTicks() * 0.008f);
                UIText::render(fontSmall, ">> WARP <<", midX + midW/2, row3,
                               UIColors::info.withAlpha(pulse), true);
            } else if (ship.docked) {
                snprintf(buf, sizeof(buf), "DOCKED STN %d", ship.dockedStationIdx + 1);
                UIText::render(fontSmall, buf, midX + midW/2, row3, UIColors::success, true);
            } else if (ship.orbitLocked) {
                snprintf(buf, sizeof(buf), "ORBIT P%d", ship.orbitTargetIdx + 1);
                UIText::render(fontSmall, buf, midX + midW/2, row3, UIColors::success, true);
            } else {
                UIText::render(fontSmall, "--", midX + midW/2, row3, UIColors::textDim, true);
            }
        }

        // --- RIGHT PANEL: HP bar, Warp bar, Weapon ---
        {
            glColor4f(UIColors::bg.r, UIColors::bg.g, UIColors::bg.b, 0.85f);
            UIDraw::quad(rightX, baseY, rightW, panelH);
            glColor4f(UIColors::border.r, UIColors::border.g, UIColors::border.b, UIColors::border.a);
            UIDraw::border(rightX, baseY, rightW, panelH, 1.5f);

            float tx = rightX + pad;
            float barW = rightW - pad * 2 - 70;  // leave room for label
            float row1 = baseY + panelH - pad - 2;
            float row2 = row1 - lineH - 2;
            float row3 = row2 - lineH - 2;

            // Row 1: HP bar
            {
                UIText::render(fontSmall, "HP", tx, row1, hpCol, false);
                float bx = tx + 28;
                float by = row1 - 10;
                float bh = 10;
                glColor4f(0.1f, 0.1f, 0.1f, 0.8f);
                UIDraw::quad(bx, by, barW, bh);
                glColor4f(hpCol.r, hpCol.g, hpCol.b, 0.85f);
                UIDraw::quad(bx, by, barW * hpPct, bh);
                glColor4f(UIColors::slotBorder.r, UIColors::slotBorder.g, UIColors::slotBorder.b, 0.5f);
                UIDraw::border(bx, by, barW, bh, 1.0f);

                snprintf(buf, sizeof(buf), "%.0f%%", hpPct * 100);
                UIText::measure(fontSmall, buf, tw, th);
                UIText::render(fontSmall, buf, rightX + rightW - pad - tw, row1, hpCol, false);
            }

            // Row 2: Warp fuel bar
            {
                float alpha = 0.85f;
                if (ship.warping) alpha = 0.6f + 0.4f * sinf(SDL_GetTicks() * 0.01f);

                UIText::render(fontSmall, "WRP", tx, row2, fuelCol, false);
                float bx = tx + 28;
                float by = row2 - 10;
                float bh = 10;
                glColor4f(0.1f, 0.1f, 0.1f, 0.8f);
                UIDraw::quad(bx, by, barW, bh);
                glColor4f(fuelCol.r, fuelCol.g, fuelCol.b, alpha);
                UIDraw::quad(bx, by, barW * warpPct, bh);
                glColor4f(UIColors::slotBorder.r, UIColors::slotBorder.g, UIColors::slotBorder.b, 0.5f);
                UIDraw::border(bx, by, barW, bh, 1.0f);

                snprintf(buf, sizeof(buf), "%.0f%%", warpPct * 100);
                UIText::measure(fontSmall, buf, tw, th);
                UIText::render(fontSmall, buf, rightX + rightW - pad - tw, row2, fuelCol, false);
            }

            // Row 3: Weapon type
            {
                UIColor wpnCol;
                switch (wpn.current) {
                    case WPN_BLASTER:     wpnCol = UIColors::success; break;
                    case WPN_MINING_BEAM: wpnCol = UIColors::info; break;
                    case WPN_MISSILE:     wpnCol = UIColor(1.0f, 0.55f, 0.2f, 1.0f); break;
                    default:              wpnCol = UIColors::text; break;
                }
                if (wpn.current == WPN_MISSILE) {
                    snprintf(buf, sizeof(buf), "%s [%d]", weaponName(wpn.current), ship.missiles);
                    if (ship.missiles <= 0) wpnCol = UIColor(0.6f, 0.3f, 0.3f, 1.0f);
                } else {
                    snprintf(buf, sizeof(buf), "%s", weaponName(wpn.current));
                }
                UIText::render(fontSmall, buf, rightX + rightW/2, row3, wpnCol, true);
            }
        }
        } // end showDefaultUI

        endOverlay();
    }

    // ================================================================
    // WORLD MARKERS — 3D projected to 2D
    // ================================================================
    bool worldToScreen(const Vec3& worldPos, const Ship& ship, float& outX, float& outY) {
        double modelview[16], projection[16];
        int viewport[4];
        glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
        glGetDoublev(GL_PROJECTION_MATRIX, projection);
        glGetIntegerv(GL_VIEWPORT, viewport);

        double sx, sy, sz;
        if (gluProject(worldPos.x, worldPos.y, worldPos.z,
                       modelview, projection, viewport, &sx, &sy, &sz) == GL_FALSE)
            return false;
        if (sz > 1.0 || sz < 0.0) return false;

        outX = (float)(sx * screenW / viewport[2]);
        outY = (float)(sy * screenH / viewport[3]);
        return true;
    }

    struct MarkerInfo {
        float sx, sy, dist, radius;
        int index;      // -1=sun, -2=asteroid, -3=moon, -4=station
        bool close;
        int oreType;
        int stationIdx;
    };

    std::vector<MarkerInfo> markers;
    bool lockOnScreen = false;
    float lockSX = 0, lockSY = 0;

    void captureLockPosition(const Ship& ship, const WeaponSystem& wpn) {
        lockOnScreen = false;
        if (wpn.current == WPN_MISSILE && wpn.hasLock) {
            float sx, sy;
            if (worldToScreen(wpn.lockTarget, ship, sx, sy)) {
                lockOnScreen = true;
                lockSX = sx; lockSY = sy;
            }
        }
    }

    void captureMarkerPositions(const Ship& ship, const StarSystem& sys) {
        markers.clear();
        float sx, sy;

        // Sun
        if (worldToScreen(sys.sun.position, ship, sx, sy)) {
            float dist = (sys.sun.position - ship.position).length();
            markers.push_back({sx, sy, dist, 0, -1, false, -1, -1});
        }

        // Planets + moons
        for (int i = 0; i < (int)sys.planets.size(); i++) {
            Vec3 pos = sys.planets[i].getPosition(
                sys.sun.position.x, sys.sun.position.y, sys.sun.position.z);
            if (worldToScreen(pos, ship, sx, sy)) {
                float dist = (pos - ship.position).length();
                markers.push_back({sx, sy, dist, sys.planets[i].radius, i, dist < 5000.0f, -1, -1});
            }
            float pDist = (pos - ship.position).length();
            if (pDist < 3000.0f) {
                for (int m = 0; m < (int)sys.planets[i].moons.size(); m++) {
                    Vec3 mpos = sys.planets[i].moons[m].getPosition(pos.x, pos.y, pos.z);
                    if (worldToScreen(mpos, ship, sx, sy)) {
                        float mdist = (mpos - ship.position).length();
                        markers.push_back({sx, sy, mdist, sys.planets[i].moons[m].radius, -3, mdist < 2000.0f, -1, -1});
                    }
                }
            }
        }
    }

    void captureAsteroidMarkers(const Ship& ship, const AsteroidField& field) {
        float sx, sy;
        for (const auto& belt : field.belts) {
            for (const auto& a : belt.asteroids) {
                if (!a.alive) continue;
                Vec3 pos = a.getPosition();
                float dist = (pos - ship.position).length();
                if (dist > 750.0f) continue;
                if (worldToScreen(pos, ship, sx, sy))
                    markers.push_back({sx, sy, dist, a.radius, -2, true, (int)a.ore, -1});
            }
        }
    }

    void captureStationMarkers(const Ship& ship, const std::vector<Vec3>& stationPositions) {
        float sx, sy;
        for (int i = 0; i < (int)stationPositions.size(); i++) {
            Vec3 pos = stationPositions[i];
            float dist = (pos - ship.position).length();
            if (dist > 20000.0f) continue;
            if (worldToScreen(pos, ship, sx, sy))
                markers.push_back({sx, sy, dist, 0, -4, dist < 500.0f, -1, i});
        }
    }

    void drawPlanetMarkers(const Ship& ship, const StarSystem& sys) {
        beginOverlay();

        char buf[128];

        // Missile lock reticle
        if (lockOnScreen) {
            float pulse = 0.6f + 0.4f * sinf(SDL_GetTicks() * 0.008f);
            glColor4f(1.0f, 0.2f, 0.1f, pulse);
            glLineWidth(2.0f);
            float lk = 18;
            glBegin(GL_LINE_LOOP);
            glVertex2f(lockSX, lockSY + lk);
            glVertex2f(lockSX + lk, lockSY);
            glVertex2f(lockSX, lockSY - lk);
            glVertex2f(lockSX - lk, lockSY);
            glEnd();
            float tk = 6;
            glBegin(GL_LINES);
            glVertex2f(lockSX - lk - tk, lockSY); glVertex2f(lockSX - lk, lockSY);
            glVertex2f(lockSX + lk, lockSY); glVertex2f(lockSX + lk + tk, lockSY);
            glVertex2f(lockSX, lockSY + lk); glVertex2f(lockSX, lockSY + lk + tk);
            glVertex2f(lockSX, lockSY - lk - tk); glVertex2f(lockSX, lockSY - lk);
            glEnd();
        }

        for (const auto& m : markers) {
            if (m.sx < 10 || m.sx > screenW - 10 || m.sy < 10 || m.sy > screenH - 10) continue;

            if (m.index == -4) {
                // Station — square marker
                bool inRange = m.close;
                float pulse = inRange ? (0.7f + 0.3f * sinf(SDL_GetTicks() * 0.005f)) : 0.6f;
                float alpha = (m.dist < 5000.0f) ? 0.9f : 0.5f;
                float sz = 10;

                glColor4f(0.8f, 1.0f, 0.2f, pulse * alpha);
                glLineWidth(2.0f);
                glBegin(GL_LINE_LOOP);
                glVertex2f(m.sx - sz, m.sy - sz); glVertex2f(m.sx + sz, m.sy - sz);
                glVertex2f(m.sx + sz, m.sy + sz); glVertex2f(m.sx - sz, m.sy + sz);
                glEnd();

                if (inRange) {
                    float bSz = 16, bLen = 6;
                    glColor4f(0.2f, 1.0f, 0.4f, pulse);
                    glBegin(GL_LINES);
                    glVertex2f(m.sx-bSz, m.sy+bSz); glVertex2f(m.sx-bSz, m.sy+bSz-bLen);
                    glVertex2f(m.sx-bSz, m.sy+bSz); glVertex2f(m.sx-bSz+bLen, m.sy+bSz);
                    glVertex2f(m.sx+bSz, m.sy+bSz); glVertex2f(m.sx+bSz, m.sy+bSz-bLen);
                    glVertex2f(m.sx+bSz, m.sy+bSz); glVertex2f(m.sx+bSz-bLen, m.sy+bSz);
                    glVertex2f(m.sx-bSz, m.sy-bSz); glVertex2f(m.sx-bSz, m.sy-bSz+bLen);
                    glVertex2f(m.sx-bSz, m.sy-bSz); glVertex2f(m.sx-bSz+bLen, m.sy-bSz);
                    glVertex2f(m.sx+bSz, m.sy-bSz); glVertex2f(m.sx+bSz, m.sy-bSz+bLen);
                    glVertex2f(m.sx+bSz, m.sy-bSz); glVertex2f(m.sx+bSz-bLen, m.sy-bSz);
                    glEnd();
                }

                UIColor stC(0.8f, 1.0f, 0.3f, alpha);
                if (m.dist > 1000.0f) snprintf(buf, sizeof(buf), "STN %d  %.1fk", m.stationIdx + 1, m.dist / 1000.0f);
                else snprintf(buf, sizeof(buf), "STN %d  %.0f", m.stationIdx + 1, m.dist);
                UIText::render(fontSmall, buf, m.sx, m.sy + sz + 5, stC, true);

            } else if (m.index == -3) {
                // Moon — small circle
                float alpha = (m.dist < 1000.0f) ? 0.9f : 0.5f;
                glColor4f(0.7f, 0.7f, 0.8f, alpha);
                glLineWidth(1.5f);
                float r = 6;
                glBegin(GL_LINE_LOOP);
                for (int s = 0; s < 12; s++) {
                    float a = s * 2.0f * (float)M_PI / 12.0f;
                    glVertex2f(m.sx + cosf(a) * r, m.sy + sinf(a) * r);
                }
                glEnd();

                if (m.dist > 1000.0f) snprintf(buf, sizeof(buf), "M %.1fk", m.dist / 1000.0f);
                else snprintf(buf, sizeof(buf), "M %.0f", m.dist);
                UIText::render(fontSmall, buf, m.sx, m.sy + r + 3, UIColor(0.7f, 0.7f, 0.8f, alpha), true);

            } else if (m.index == -2) {
                // Asteroid — triangle
                float alpha = 1.0f - (m.dist / 750.0f);
                if (alpha < 0.3f) alpha = 0.3f;
                UIColor astC = (m.dist < 250.0f)  ? UIColors::danger :
                               (m.dist < 500.0f) ? UIColors::warning :
                               UIColor(0.7f, 0.7f, 0.7f, 0.8f);

                float sz = 8 + m.radius * 0.4f;
                glColor4f(astC.r, astC.g, astC.b, alpha);
                glLineWidth(2.0f);
                glBegin(GL_LINE_LOOP);
                glVertex2f(m.sx, m.sy + sz);
                glVertex2f(m.sx - sz*0.8f, m.sy - sz*0.5f);
                glVertex2f(m.sx + sz*0.8f, m.sy - sz*0.5f);
                glEnd();

                if (ship.oreScanner && m.oreType >= 0 && m.oreType < ORE_COUNT) {
                    const OreInfo& oi = ORE_TABLE[m.oreType];
                    snprintf(buf, sizeof(buf), "%s %.0fm", oi.name, m.dist);
                    UIText::render(fontSmall, buf, m.sx, m.sy - sz - 8,
                                   UIColor(oi.r, oi.g, oi.b, alpha), true);
                } else {
                    snprintf(buf, sizeof(buf), "%.0fm", m.dist);
                    UIText::render(fontSmall, buf, m.sx, m.sy - sz - 8, astC.withAlpha(alpha), true);
                }

            } else if (m.index == -1) {
                // Sun — diamond
                float sz = 8;
                glColor4f(1.0f, 0.9f, 0.4f, 0.8f);
                glLineWidth(2);
                glBegin(GL_LINE_LOOP);
                glVertex2f(m.sx, m.sy + sz); glVertex2f(m.sx + sz, m.sy);
                glVertex2f(m.sx, m.sy - sz); glVertex2f(m.sx - sz, m.sy);
                glEnd();

                if (m.dist > 1000.0f) snprintf(buf, sizeof(buf), "SUN  %.1fk", m.dist / 1000.0f);
                else snprintf(buf, sizeof(buf), "SUN  %.0f", m.dist);
                UIText::render(fontSmall, buf, m.sx, m.sy + 14, UIColor(1.0f, 0.9f, 0.3f, 0.8f), true);

            } else {
                // Planet — circle
                float r = 12;
                float alpha = (m.dist < 2000.0f) ? 0.9f : 0.6f;
                glColor4f(0.3f, 0.8f, 1.0f, alpha);
                glLineWidth(1.5f);
                glBegin(GL_LINE_LOOP);
                for (int s = 0; s < 16; s++) {
                    float a = s * 2.0f * (float)M_PI / 16.0f;
                    glVertex2f(m.sx + cosf(a) * r, m.sy + sinf(a) * r);
                }
                glEnd();

                if (m.close) {
                    float bSz = 16, bLen = 6;
                    glBegin(GL_LINES);
                    glVertex2f(m.sx-bSz, m.sy+bSz); glVertex2f(m.sx-bSz, m.sy+bSz-bLen);
                    glVertex2f(m.sx-bSz, m.sy+bSz); glVertex2f(m.sx-bSz+bLen, m.sy+bSz);
                    glVertex2f(m.sx+bSz, m.sy+bSz); glVertex2f(m.sx+bSz, m.sy+bSz-bLen);
                    glVertex2f(m.sx+bSz, m.sy+bSz); glVertex2f(m.sx+bSz-bLen, m.sy+bSz);
                    glVertex2f(m.sx-bSz, m.sy-bSz); glVertex2f(m.sx-bSz, m.sy-bSz+bLen);
                    glVertex2f(m.sx-bSz, m.sy-bSz); glVertex2f(m.sx-bSz+bLen, m.sy-bSz);
                    glVertex2f(m.sx+bSz, m.sy-bSz); glVertex2f(m.sx+bSz, m.sy-bSz+bLen);
                    glVertex2f(m.sx+bSz, m.sy-bSz); glVertex2f(m.sx+bSz-bLen, m.sy-bSz);
                    glEnd();
                }

                if (m.dist > 1000.0f) snprintf(buf, sizeof(buf), "P%d  %.1fk", m.index + 1, m.dist / 1000.0f);
                else snprintf(buf, sizeof(buf), "P%d  %.0f", m.index + 1, m.dist);
                UIText::render(fontSmall, buf, m.sx, m.sy + r + 5, UIColor(0.3f, 0.7f, 0.9f, 0.7f), true);
            }
        }

        endOverlay();
    }
};
