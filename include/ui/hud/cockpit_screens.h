#pragma once
// Cockpit HUD screens -- renders game data onto @HUD- tagged quads in the ship model
// All rendering is 3D, directly on the screen quad geometry
// Text uses filled quad strips for bold readable strokes

#include <GL/gl.h>
#include <GL/glu.h>
#include <SDL2/SDL_ttf.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>
#include "../../core/math_utils.h"
#include "../../core/obj_loader.h"
#include "../../ship/ship.h"
#include "../../world/starsystem.h"
#include "../../world/asteroids.h"
#include "../../combat/weapons.h"
#include "../ui_framework.h"

struct CockpitScreens {
    Ship* ship = nullptr;
    StarSystem* system = nullptr;
    AsteroidField* asteroids = nullptr;
    WeaponSystem* weapons = nullptr;
    TTF_Font* fontSmall = nullptr;
    TTF_Font* fontMed = nullptr;
    int screenW = 1280, screenH = 720;

    std::vector<HudScreen> screens;

    void init(const std::vector<HudScreen>& hudScreens) {
        screens = hudScreens;
        printf("[CockpitScreens] Initialized with %d screens\n", (int)screens.size());
    }

    bool hasScreens() const { return !screens.empty(); }

    // Draw all cockpit screens (call during cockpit 3D rendering in view space)
    void draw3D() {
        if (screens.empty() || !ship) return;

        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE); // don't write depth so text layers properly

        for (const auto& scr : screens) {
            // Dark screen background
            glColor4f(0.01f, 0.02f, 0.04f, 0.95f);
            glBegin(GL_QUADS);
            for (int i = 0; i < 4; i++)
                glVertex3f(scr.corners[i].x, scr.corners[i].y, scr.corners[i].z);
            glEnd();

            // Border
            glColor4f(0.0f, 0.3f, 0.4f, 0.4f);
            glLineWidth(2.0f);
            glBegin(GL_LINE_LOOP);
            for (int i = 0; i < 4; i++)
                glVertex3f(scr.corners[i].x, scr.corners[i].y, scr.corners[i].z);
            glEnd();

            // Route to content
            if (strcmp(scr.tag, "INFO") == 0) drawInfoScreen(scr);
            else if (strcmp(scr.tag, "SYSTEMS") == 0) drawSystemsScreen(scr);
            else if (strcmp(scr.tag, "RADAR") == 0) drawRadarScreen(scr);
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // No-op for compat
    void draw2D() {}

private:
    // Bilinear interpolation on quad: u,v in [0,1]
    // v=0 at top (corners[3]/[2]), v=1 at bottom (corners[0]/[1])
    Vec3 sp(const HudScreen& scr, float u, float v) const {
        Vec3 top = scr.corners[3] + (scr.corners[2] - scr.corners[3]) * u;
        Vec3 bot = scr.corners[0] + (scr.corners[1] - scr.corners[0]) * u;
        return top + (bot - top) * v;
    }

    // Normal offset to push text slightly in front of panel
    Vec3 nudge(const HudScreen& scr) const {
        return scr.normal * 0.001f;
    }

    // ====== THICK LINE: draw a line as a filled quad with width ======
    void thickLine(const HudScreen& scr, Vec3 p1, Vec3 p2, float thickness) {
        // Get perpendicular direction on the screen plane
        Vec3 dir = p2 - p1;
        float len = dir.length();
        if (len < 0.00001f) return;
        dir = dir * (1.0f / len);

        // Cross with screen normal to get perpendicular in screen plane
        Vec3 perp = Vec3(
            dir.y * scr.normal.z - dir.z * scr.normal.y,
            dir.z * scr.normal.x - dir.x * scr.normal.z,
            dir.x * scr.normal.y - dir.y * scr.normal.x
        );
        float plen = perp.length();
        if (plen < 0.00001f) return;
        perp = perp * (thickness * 0.5f / plen);

        Vec3 n = nudge(scr);
        Vec3 a = p1 + perp + n;
        Vec3 b = p1 - perp + n;
        Vec3 c = p2 - perp + n;
        Vec3 d = p2 + perp + n;

        glBegin(GL_QUADS);
        glVertex3f(a.x, a.y, a.z);
        glVertex3f(b.x, b.y, b.z);
        glVertex3f(c.x, c.y, c.z);
        glVertex3f(d.x, d.y, d.z);
        glEnd();
    }

    // Draw a filled rect on the screen quad
    void fillRect(const HudScreen& scr, float u, float v, float uw, float vh) {
        Vec3 n = nudge(scr);
        Vec3 tl = sp(scr, u, v) + n;
        Vec3 tr = sp(scr, u + uw, v) + n;
        Vec3 br = sp(scr, u + uw, v + vh) + n;
        Vec3 bl = sp(scr, u, v + vh) + n;
        glBegin(GL_QUADS);
        glVertex3f(tl.x, tl.y, tl.z);
        glVertex3f(tr.x, tr.y, tr.z);
        glVertex3f(br.x, br.y, br.z);
        glVertex3f(bl.x, bl.y, bl.z);
        glEnd();
    }

    // ====== TEXT: thick vector font using filled quads ======
    // charScale: 1.0 = fits ~20 chars across screen width
    void drawText(const HudScreen& scr, float u, float v, const char* text,
                  float r, float g, float b, float charScale = 1.0f) {
        float cw = (1.0f / 22.0f) * charScale;  // char cell width in UV
        float ch = cw * 1.8f;                     // char cell height
        float thickness = scr.width * 0.008f * charScale; // stroke thickness in model units (BOLD)

        glColor4f(r, g, b, 0.95f);

        float cx = u;
        for (int i = 0; text[i]; i++) {
            drawChar(scr, cx, v, cw, ch, text[i], thickness);
            cx += cw + 0.01f; // spacing
        }
    }

    // Draw single character as thick quads
    void drawChar(const HudScreen& scr, float u, float v, float w, float h, char c, float t) {
        struct Seg { float x1,y1,x2,y2; };
        Seg segs[10]; int n = 0;

        auto seg = [&](float x1, float y1, float x2, float y2) {
            if (n < 10) segs[n++] = {x1,y1,x2,y2};
        };

        if (c >= '0' && c <= '9') {
            switch(c) {
                case '0': seg(0,0,1,0); seg(1,0,1,1); seg(1,1,0,1); seg(0,1,0,0); break;
                case '1': seg(0.5f,0,0.5f,1); break;
                case '2': seg(0,0,1,0); seg(1,0,1,0.5f); seg(1,0.5f,0,0.5f); seg(0,0.5f,0,1); seg(0,1,1,1); break;
                case '3': seg(0,0,1,0); seg(1,0,1,1); seg(1,1,0,1); seg(0,0.5f,1,0.5f); break;
                case '4': seg(0,0,0,0.5f); seg(0,0.5f,1,0.5f); seg(1,0,1,1); break;
                case '5': seg(1,0,0,0); seg(0,0,0,0.5f); seg(0,0.5f,1,0.5f); seg(1,0.5f,1,1); seg(1,1,0,1); break;
                case '6': seg(1,0,0,0); seg(0,0,0,1); seg(0,1,1,1); seg(1,1,1,0.5f); seg(1,0.5f,0,0.5f); break;
                case '7': seg(0,0,1,0); seg(1,0,0.5f,1); break;
                case '8': seg(0,0,1,0); seg(1,0,1,1); seg(1,1,0,1); seg(0,1,0,0); seg(0,0.5f,1,0.5f); break;
                case '9': seg(0,0,1,0); seg(1,0,1,1); seg(1,1,0,1); seg(0,0,0,0.5f); seg(0,0.5f,1,0.5f); break;
            }
        } else if (c >= 'A' && c <= 'Z') {
            switch(c) {
                case 'A': seg(0,1,0,0); seg(0,0,1,0); seg(1,0,1,1); seg(0,0.5f,1,0.5f); break;
                case 'B': seg(0,0,0,1); seg(0,0,0.8f,0); seg(0.8f,0,0.8f,0.5f); seg(0,0.5f,0.8f,0.5f); seg(0.8f,0.5f,0.8f,1); seg(0,1,0.8f,1); break;
                case 'C': seg(1,0,0,0); seg(0,0,0,1); seg(0,1,1,1); break;
                case 'D': seg(0,0,0,1); seg(0,0,0.7f,0); seg(0.7f,0,1,0.3f); seg(1,0.3f,1,0.7f); seg(1,0.7f,0.7f,1); seg(0,1,0.7f,1); break;
                case 'E': seg(1,0,0,0); seg(0,0,0,1); seg(0,1,1,1); seg(0,0.5f,0.7f,0.5f); break;
                case 'F': seg(1,0,0,0); seg(0,0,0,1); seg(0,0.5f,0.7f,0.5f); break;
                case 'G': seg(1,0,0,0); seg(0,0,0,1); seg(0,1,1,1); seg(1,1,1,0.5f); seg(1,0.5f,0.5f,0.5f); break;
                case 'H': seg(0,0,0,1); seg(1,0,1,1); seg(0,0.5f,1,0.5f); break;
                case 'I': seg(0.5f,0,0.5f,1); seg(0.2f,0,0.8f,0); seg(0.2f,1,0.8f,1); break;
                case 'J': seg(1,0,1,1); seg(1,1,0,1); seg(0,1,0,0.7f); break;
                case 'K': seg(0,0,0,1); seg(1,0,0,0.5f); seg(0,0.5f,1,1); break;
                case 'L': seg(0,0,0,1); seg(0,1,1,1); break;
                case 'M': seg(0,1,0,0); seg(0,0,0.5f,0.4f); seg(0.5f,0.4f,1,0); seg(1,0,1,1); break;
                case 'N': seg(0,1,0,0); seg(0,0,1,1); seg(1,1,1,0); break;
                case 'O': seg(0,0,1,0); seg(1,0,1,1); seg(1,1,0,1); seg(0,1,0,0); break;
                case 'P': seg(0,0,0,1); seg(0,0,1,0); seg(1,0,1,0.5f); seg(1,0.5f,0,0.5f); break;
                case 'Q': seg(0,0,1,0); seg(1,0,1,1); seg(1,1,0,1); seg(0,1,0,0); seg(0.6f,0.7f,1,1); break;
                case 'R': seg(0,0,0,1); seg(0,0,1,0); seg(1,0,1,0.5f); seg(1,0.5f,0,0.5f); seg(0.5f,0.5f,1,1); break;
                case 'S': seg(1,0,0,0); seg(0,0,0,0.5f); seg(0,0.5f,1,0.5f); seg(1,0.5f,1,1); seg(1,1,0,1); break;
                case 'T': seg(0,0,1,0); seg(0.5f,0,0.5f,1); break;
                case 'U': seg(0,0,0,1); seg(0,1,1,1); seg(1,1,1,0); break;
                case 'V': seg(0,0,0.5f,1); seg(0.5f,1,1,0); break;
                case 'W': seg(0,0,0,1); seg(0,1,0.3f,0.6f); seg(0.3f,0.6f,0.5f,0.8f); seg(0.5f,0.8f,0.7f,0.6f); seg(0.7f,0.6f,1,1); seg(1,1,1,0); break;
                case 'X': seg(0,0,1,1); seg(1,0,0,1); break;
                case 'Y': seg(0,0,0.5f,0.5f); seg(1,0,0.5f,0.5f); seg(0.5f,0.5f,0.5f,1); break;
                case 'Z': seg(0,0,1,0); seg(1,0,0,1); seg(0,1,1,1); break;
                default: break;
            }
        } else {
            switch(c) {
                case '+': seg(0.5f,0.2f,0.5f,0.8f); seg(0.2f,0.5f,0.8f,0.5f); break;
                case '-': seg(0.2f,0.5f,0.8f,0.5f); break;
                case '.': seg(0.4f,0.85f,0.6f,0.85f); seg(0.4f,0.85f,0.4f,0.95f); break;
                case ':': seg(0.4f,0.25f,0.6f,0.25f); seg(0.4f,0.65f,0.6f,0.65f); break;
                case '/': seg(0.8f,0.1f,0.2f,0.9f); break;
                case '%': seg(0.1f,0.1f,0.3f,0.1f); seg(0.1f,0.1f,0.1f,0.3f); seg(0.8f,0,0.2f,1); seg(0.7f,0.7f,0.9f,0.7f); seg(0.9f,0.7f,0.9f,0.9f); break;
                default: break; // space or unknown = blank
            }
        }

        for (int i = 0; i < n; i++) {
            Vec3 p1 = sp(scr, u + segs[i].x1 * w, v + segs[i].y1 * h);
            Vec3 p2 = sp(scr, u + segs[i].x2 * w, v + segs[i].y2 * h);
            thickLine(scr, p1, p2, t);
        }
    }

    // ====== BAR: filled rect with border ======
    void drawBar(const HudScreen& scr, float u, float v, float bw, float bh,
                 float pct, float r, float g, float b) {
        // Background
        glColor4f(0.08f, 0.08f, 0.08f, 0.7f);
        fillRect(scr, u, v, bw, bh);

        // Fill
        if (pct > 0.0f) {
            glColor4f(r, g, b, 0.85f);
            fillRect(scr, u, v, bw * std::min(pct, 1.0f), bh);
        }

        // Border
        Vec3 n = nudge(scr);
        Vec3 tl = sp(scr, u, v) + n;
        Vec3 tr = sp(scr, u + bw, v) + n;
        Vec3 br = sp(scr, u + bw, v + bh) + n;
        Vec3 bl = sp(scr, u, v + bh) + n;
        glColor4f(0.3f, 0.4f, 0.4f, 0.5f);
        glLineWidth(1.5f);
        glBegin(GL_LINE_LOOP);
        glVertex3f(tl.x, tl.y, tl.z);
        glVertex3f(tr.x, tr.y, tr.z);
        glVertex3f(br.x, br.y, br.z);
        glVertex3f(bl.x, bl.y, bl.z);
        glEnd();
    }

    // === INFO SCREEN ===
    void drawInfoScreen(const HudScreen& scr) {
        if (!ship) return;
        char buf[64];
        Vec3 fwd = ship->orientation.forward();
        float heading = rad2deg(atan2f(fwd.x, -fwd.z));
        if (heading < 0) heading += 360.0f;
        float pitch = rad2deg(asinf(std::clamp(fwd.y, -1.0f, 1.0f)));

        float v = 0.06f, step = 0.105f, lm = 0.04f;

        snprintf(buf, 64, "SPD %d", (int)ship->speed);
        drawText(scr, lm, v, buf, 0.0f, 0.9f, 0.7f, 1.1f);
        v += step * 1.1f;

        snprintf(buf, 64, "HDG %03d  PIT %+.1f", (int)heading, pitch);
        drawText(scr, lm, v, buf, 0.5f, 0.7f, 0.9f, 0.75f);
        v += step;

        snprintf(buf, 64, "THR %3d%%", (int)(ship->throttle * 100));
        drawText(scr, lm, v, buf, 0.2f, 0.8f, 0.2f, 0.75f);
        v += step * 0.85f;

        snprintf(buf, 64, "STB %3d%%", (int)(ship->clutch * 100));
        drawText(scr, lm, v, buf, 0.8f, 0.8f, 0.2f, 0.75f);
        v += step * 0.85f;

        snprintf(buf, 64, "BRK %3d%%", (int)(ship->brake * 100));
        drawText(scr, lm, v, buf, 0.8f, 0.3f, 0.2f, 0.75f);
        v += step;

        snprintf(buf, 64, "X:%+.0f", ship->position.x);
        drawText(scr, lm, v, buf, 0.4f, 0.6f, 0.7f, 0.65f);
        v += step * 0.8f;
        snprintf(buf, 64, "Y:%+.0f", ship->position.y);
        drawText(scr, lm, v, buf, 0.4f, 0.6f, 0.7f, 0.65f);
        v += step * 0.8f;
        snprintf(buf, 64, "Z:%+.0f", ship->position.z);
        drawText(scr, lm, v, buf, 0.4f, 0.6f, 0.7f, 0.65f);
    }

    // === SYSTEMS SCREEN ===
    void drawSystemsScreen(const HudScreen& scr) {
        if (!ship) return;
        char buf[64];
        float v = 0.06f, step = 0.16f, lm = 0.04f;
        float barX = 0.22f, barW = 0.50f, barH = 0.06f;

        // HP
        float effMax = ship->effectiveMaxHP();
        float hpPct = ship->hp / effMax;
        float hr, hg, hb;
        if (hpPct > 0.5f) { hr=0.2f; hg=0.8f; hb=0.3f; }
        else if (hpPct > 0.25f) { hr=1.0f; hg=0.6f; hb=0.1f; }
        else { hr=1.0f; hg=0.2f; hb=0.1f; }

        drawText(scr, lm, v, "HP", hr, hg, hb, 0.8f);
        drawBar(scr, barX, v + 0.01f, barW, barH, hpPct, hr, hg, hb);
        snprintf(buf, 64, "%d%%", (int)(hpPct * 100));
        drawText(scr, barX + barW + 0.02f, v, buf, hr, hg, hb, 0.65f);
        v += step;

        // Warp
        float warpPct = ship->warpFuel / Ship::MAX_WARP_FUEL;
        drawText(scr, lm, v, "WRP", 0.3f, 0.5f, 0.9f, 0.8f);
        drawBar(scr, barX, v + 0.01f, barW, barH, warpPct, 0.3f, 0.5f, 0.9f);
        snprintf(buf, 64, "%d%%", (int)(warpPct * 100));
        drawText(scr, barX + barW + 0.02f, v, buf, 0.3f, 0.5f, 0.9f, 0.65f);
        v += step;

        // Shield
        if (ship->shieldEnabled) {
            float shPct = ship->shield / 200.0f;
            drawText(scr, lm, v, "SHD", 0.2f, 0.7f, 0.9f, 0.8f);
            drawBar(scr, barX, v + 0.01f, barW, barH, shPct, 0.2f, 0.7f, 0.9f);
            snprintf(buf, 64, "%d%%", (int)(shPct * 100));
            drawText(scr, barX + barW + 0.02f, v, buf, 0.2f, 0.7f, 0.9f, 0.65f);
        } else {
            drawText(scr, lm, v, "SHD OFF", 0.3f, 0.3f, 0.3f, 0.75f);
        }
        v += step * 1.2f;

        // Weapon
        const char* weapNames[] = {"BLASTER", "MINING", "MISSILE"};
        int wi = weapons ? (int)weapons->current : 0;
        if (wi < 0 || wi > 2) wi = 0;
        drawText(scr, lm, v, weapNames[wi], 0.9f, 0.6f, 0.2f, 0.9f);

        if (wi == 2 && ship) {
            v += step;
            snprintf(buf, 64, "MSL %d/%d", ship->missiles, (int)Ship::MAX_MISSILES);
            drawText(scr, lm, v, buf, 0.9f, 0.4f, 0.2f, 0.7f);
        }
    }

    // === RADAR SCREEN ===
    void drawRadarScreen(const HudScreen& scr) {
        if (!ship) return;

        Vec3 shipFwd = ship->orientation.forward();
        Vec3 shipRight = ship->orientation.right();

        float cx = 0.5f, cy = 0.5f;
        float radius = 0.38f;
        float radarRange = 5000.0f;
        float thick = scr.width * 0.002f;

        // Outer circle
        glColor4f(0.0f, 0.35f, 0.25f, 0.5f);
        for (int i = 0; i < 36; i++) {
            float a1 = (float)i / 36.0f * 6.28318f;
            float a2 = (float)(i + 1) / 36.0f * 6.28318f;
            Vec3 p1 = sp(scr, cx + cosf(a1) * radius, cy + sinf(a1) * radius);
            Vec3 p2 = sp(scr, cx + cosf(a2) * radius, cy + sinf(a2) * radius);
            thickLine(scr, p1, p2, thick);
        }

        // Inner circle
        glColor4f(0.0f, 0.2f, 0.15f, 0.3f);
        for (int i = 0; i < 36; i++) {
            float a1 = (float)i / 36.0f * 6.28318f;
            float a2 = (float)(i + 1) / 36.0f * 6.28318f;
            Vec3 p1 = sp(scr, cx + cosf(a1) * radius * 0.5f, cy + sinf(a1) * radius * 0.5f);
            Vec3 p2 = sp(scr, cx + cosf(a2) * radius * 0.5f, cy + sinf(a2) * radius * 0.5f);
            thickLine(scr, p1, p2, thick * 0.7f);
        }

        // Crosshair
        glColor4f(0.0f, 0.4f, 0.3f, 0.4f);
        thickLine(scr, sp(scr, cx - radius, cy), sp(scr, cx + radius, cy), thick * 0.5f);
        thickLine(scr, sp(scr, cx, cy - radius), sp(scr, cx, cy + radius), thick * 0.5f);

        // Ship dot (small filled square)
        glColor4f(0.0f, 1.0f, 0.5f, 0.9f);
        fillRect(scr, cx - 0.015f, cy - 0.015f, 0.03f, 0.03f);

        // Plot asteroids as small dots
        if (asteroids) {
            glColor4f(0.6f, 0.5f, 0.3f, 0.8f);
            float dotSz = 0.012f;
            for (const auto& belt : asteroids->belts) {
                for (const auto& ast : belt.asteroids) {
                    if (!ast.alive) continue;
                    Vec3 diff = ast.getPosition() - ship->position;
                    float dist = diff.length();
                    if (dist > radarRange || dist < 1.0f) continue;

                    float fx = diff.dot(shipRight);
                    float fz = diff.dot(shipFwd);
                    float ru = (fx / radarRange) * radius;
                    float rv = (-fz / radarRange) * radius;
                    if (ru*ru + rv*rv > radius*radius) continue;

                    fillRect(scr, cx + ru - dotSz*0.5f, cy + rv - dotSz*0.5f, dotSz, dotSz);
                }
            }
        }

        // Plot planets
        if (system) {
            float dotSz = 0.02f;
            for (int i = 0; i < (int)system->planets.size(); i++) {
                Vec3 ppos = system->planets[i].getPosition(
                    system->sun.position.x, system->sun.position.y, system->sun.position.z);
                Vec3 diff = ppos - ship->position;
                if (diff.length() > radarRange) continue;

                float fx = diff.dot(shipRight);
                float fz = diff.dot(shipFwd);
                float ru = (fx / radarRange) * radius;
                float rv = (-fz / radarRange) * radius;
                if (ru*ru + rv*rv > radius*radius) continue;

                glColor4f(0.2f, 0.6f, 0.9f, 0.9f);
                fillRect(scr, cx + ru - dotSz*0.5f, cy + rv - dotSz*0.5f, dotSz, dotSz);
            }

            // Sun
            Vec3 sunDiff = system->sun.position - ship->position;
            if (sunDiff.length() < radarRange) {
                float fx = sunDiff.dot(shipRight);
                float fz = sunDiff.dot(shipFwd);
                float ru = (fx / radarRange) * radius;
                float rv = (-fz / radarRange) * radius;
                if (ru*ru + rv*rv <= radius*radius) {
                    glColor4f(1.0f, 0.8f, 0.2f, 0.9f);
                    fillRect(scr, cx + ru - 0.015f, cy + rv - 0.015f, 0.03f, 0.03f);
                }
            }
        }

        // Labels
        drawText(scr, 0.32f, 0.03f, "RADAR", 0.0f, 0.5f, 0.4f, 0.7f);
        char buf[32];
        snprintf(buf, 32, "%dM", (int)radarRange);
        drawText(scr, 0.68f, 0.88f, buf, 0.0f, 0.4f, 0.3f, 0.55f);
    }
};
