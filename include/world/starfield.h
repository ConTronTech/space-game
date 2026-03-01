#pragma once
// Starfield generation and rendering

#include <GL/gl.h>
#include <vector>
#include "../core/math_utils.h"

constexpr int NUM_STARS = 4000;
constexpr float STAR_FIELD_RADIUS = 500000.0f;  // push way out past largest systems

struct Star {
    Vec3 pos;
    float brightness;
    float size;
    int colorType;
};

struct Starfield {
    std::vector<Star> stars;

    void init() {
        stars.resize(NUM_STARS);
        for (int i = 0; i < NUM_STARS; i++) {
            float theta = randf(0, 2.0f * (float)M_PI);
            float phi = acosf(randf(-1, 1));
            float r = STAR_FIELD_RADIUS * cbrtf(randf(0.3f, 1.0f));
            stars[i].pos = Vec3(
                r * sinf(phi) * cosf(theta),
                r * sinf(phi) * sinf(theta),
                r * cosf(phi)
            );
            stars[i].brightness = randf(0.5f, 1.0f);
            stars[i].size = randf(0.5f, 1.8f);  // smaller, more realistic
            stars[i].colorType = i % 5;
        }
    }

    float warpBlend = 0; // smooth transition 0..1 for warp visuals

    void draw(const Vec3& shipPos, float gameTime, bool warping = false, const Vec3& shipFwd = Vec3(0,0,-1)) {
        glDisable(GL_LIGHTING);
        glDepthMask(GL_FALSE);

        // Smooth warp blend transition
        float targetBlend = warping ? 1.0f : 0.0f;
        warpBlend += (targetBlend - warpBlend) * 0.05f; // smooth ramp
        if (warpBlend < 0.01f) warpBlend = 0;

        bool streaking = warpBlend > 0.01f;

        if (streaking) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE); // additive for streaks
        }

        for (int i = 0; i < NUM_STARS; i++) {
            const Star& s = stars[i];

            Vec3 rel;
            rel.x = s.pos.x - fmodf(shipPos.x, STAR_FIELD_RADIUS * 2);
            rel.y = s.pos.y - fmodf(shipPos.y, STAR_FIELD_RADIUS * 2);
            rel.z = s.pos.z - fmodf(shipPos.z, STAR_FIELD_RADIUS * 2);

            while (rel.x > STAR_FIELD_RADIUS) rel.x -= STAR_FIELD_RADIUS * 2;
            while (rel.x < -STAR_FIELD_RADIUS) rel.x += STAR_FIELD_RADIUS * 2;
            while (rel.y > STAR_FIELD_RADIUS) rel.y -= STAR_FIELD_RADIUS * 2;
            while (rel.y < -STAR_FIELD_RADIUS) rel.y += STAR_FIELD_RADIUS * 2;
            while (rel.z > STAR_FIELD_RADIUS) rel.z -= STAR_FIELD_RADIUS * 2;
            while (rel.z < -STAR_FIELD_RADIUS) rel.z += STAR_FIELD_RADIUS * 2;

            float dist = rel.length();
            if (dist < 10.0f) continue;

            float twinkle = 0.7f + 0.3f * sinf(gameTime * (2.0f + (i % 7) * 0.5f) + i * 1.7f);
            float bright = s.brightness * twinkle;

            float distFade = 1.0f - (dist / STAR_FIELD_RADIUS);
            if (distFade < 0) distFade = 0;
            bright *= distFade;

            float cr = bright, cg = bright, cb = bright;
            if (s.colorType == 0) { cr *= 1.0f; cg *= 0.85f; cb *= 0.7f; }
            else if (s.colorType == 1) { cr *= 0.7f; cg *= 0.8f; cb *= 1.0f; }
            else if (s.colorType == 2) { cr *= 1.0f; cg *= 0.9f; cb *= 0.9f; }

            if (streaking) {
                // Star streaks — lines stretched along ship forward direction
                float streakLen = warpBlend * 800.0f; // longer streaks as warp ramps up
                Vec3 tail = rel - shipFwd * streakLen;

                // Brighten during warp
                float warpBright = 1.0f + warpBlend * 1.5f;
                // Shift toward blue-white
                float wr = cr * warpBright * (1.0f - warpBlend * 0.3f);
                float wg = cg * warpBright * (1.0f - warpBlend * 0.1f);
                float wb = cb * warpBright * (1.0f + warpBlend * 0.4f);

                glLineWidth(s.size * 1.5f);
                glBegin(GL_LINES);
                glColor4f(wr, wg, wb, 0.9f);
                glVertex3f(rel.x, rel.y, rel.z);
                glColor4f(wr * 0.3f, wg * 0.3f, wb * 0.5f, 0.0f);
                glVertex3f(tail.x, tail.y, tail.z);
                glEnd();

                // Bright head point
                glPointSize(s.size * 2.0f);
                glColor4f(wr, wg, wb, 0.8f);
                glBegin(GL_POINTS);
                glVertex3f(rel.x, rel.y, rel.z);
                glEnd();
            } else {
                // Normal star points
                glPointSize(s.size * (bright > 0.7f ? 1.3f : 1.0f));
                glColor3f(cr, cg, cb);
                glBegin(GL_POINTS);
                glVertex3f(rel.x, rel.y, rel.z);
                glEnd();
            }
        }

        if (streaking) {
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }

        glDepthMask(GL_TRUE);
    }
};
