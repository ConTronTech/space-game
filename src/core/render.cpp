#include "core/game_state.h"
#include "core/render.h"
#include "ui/hud/cockpit_screens.h"
#include "ui/quickbar/quick_action_bar.h"

void render(float dt, SDL_Window* window) {
    int drawW, drawH;
    SDL_GL_GetDrawableSize(window, &drawW, &drawH);
    glViewport(0, 0, drawW, drawH);
    hud.screenW = drawW;
    hud.screenH = drawH;
    if (debugMode)
        glClearColor(0.6f, 0.6f, 0.6f, 1.0f);
    else
        glClearColor(0.01f, 0.01f, 0.04f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // FOV zoom — warp + speed-based
    float speedFOV = baseFOV + (fabsf(ship.speed) / MAX_SPEED) * 10.0f;
    float targetFOV = ship.warping ? 105.0f : speedFOV;
    currentFOV += (targetFOV - currentFOV) * 3.0f * dt;

    // 3D perspective
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(currentFOV, (float)drawW / drawH, NEAR_PLANE, FAR_PLANE);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Camera rotation (ship orientation inverse)
    Quat camRot = ship.orientation.conjugate();

    // Calculate sun direction in view space for cockpit lighting
    Vec3 toSun = starSystem.sun.position - ship.position;
    float sunDist = toSun.length();
    if (sunDist > 0.01f) { toSun.x /= sunDist; toSun.y /= sunDist; toSun.z /= sunDist; }
    Vec3 sunView = camRot.rotate(toSun);

    // Screen shake offset
    float shakeX = 0, shakeY = 0;
    if (ship.screenShake > 0.1f) {
        shakeX = ((rand() % 1000) / 500.0f - 1.0f) * ship.screenShake;
        shakeY = ((rand() % 1000) / 500.0f - 1.0f) * ship.screenShake;
    }

    if (debugCamera) {
        float cx = debugCamDist * cosf(debugCamPitch) * sinf(debugCamAngle);
        float cy = debugCamDist * sinf(debugCamPitch);
        float cz = debugCamDist * cosf(debugCamPitch) * cosf(debugCamAngle);
        gluLookAt(cx, cy, cz,  0, 0, -1.0f,  0, 1, 0);

        if (useObjCockpit) {
            shipModel.drawLit();
        } else {
            cockpit.draw(sunView.x, sunView.y, sunView.z,
                         starSystem.sun.r, starSystem.sun.g, starSystem.sun.b,
                         starSystem.sun.intensity);
        }
    } else {
        if (shakeX != 0 || shakeY != 0) {
            glTranslatef(shakeX * 0.01f, shakeY * 0.01f, 0);
        }

        if (useObjCockpit) {
            glEnable(GL_DEPTH_TEST);
            glEnable(GL_LIGHTING);
            glEnable(GL_LIGHT0);
            float cockpitLight[] = {sunView.x, sunView.y, sunView.z, 0.0f};
            float cockpitDiff[] = {starSystem.sun.r * starSystem.sun.intensity,
                                   starSystem.sun.g * starSystem.sun.intensity,
                                   starSystem.sun.b * starSystem.sun.intensity, 1.0f};
            float cockpitAmb[] = {0.08f, 0.08f, 0.1f, 1.0f};
            glLightfv(GL_LIGHT0, GL_POSITION, cockpitLight);
            glLightfv(GL_LIGHT0, GL_DIFFUSE, cockpitDiff);
            glLightfv(GL_LIGHT0, GL_AMBIENT, cockpitAmb);
            shipModel.drawLit();
            glDisable(GL_LIGHTING);
            glDisable(GL_LIGHT0);

            // Draw cockpit HUD screen backgrounds (3D, in view space)
            if (cockpitScreens.hasScreens()) {
                cockpitScreens.draw3D();
            }
        } else {
            cockpit.draw(sunView.x, sunView.y, sunView.z,
                         starSystem.sun.r, starSystem.sun.g, starSystem.sun.b,
                         starSystem.sun.intensity);
        }

        float rotMatrix[16];
        camRot.toMatrix(rotMatrix);
        glMultMatrixf(rotMatrix);
    }

    // Draw space
    skybox.draw();
    starfield.draw(ship.position, gameTime, ship.warping, ship.orientation.forward());

    // Draw star system (translated relative to ship)
    glPushMatrix();
    glTranslatef(-ship.position.x, -ship.position.y, -ship.position.z);

    // Ship spotlight
    {
        Vec3 sFwd = ship.orientation.forward();
        float spotPos[] = {ship.position.x, ship.position.y, ship.position.z, 1.0f};
        float spotDir[] = {sFwd.x, sFwd.y, sFwd.z};
        float spotDiffuse[] = {1.2f, 1.25f, 1.3f, 1.0f};
        float spotAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
        float spotSpecular[] = {0.7f, 0.7f, 0.8f, 1.0f};
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT1);
        glLightfv(GL_LIGHT1, GL_POSITION, spotPos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, spotDir);
        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 30.0f);
        glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 15.0f);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, spotDiffuse);
        glLightfv(GL_LIGHT1, GL_AMBIENT, spotAmbient);
        glLightfv(GL_LIGHT1, GL_SPECULAR, spotSpecular);
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.005f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.00001f);
    }

    starSystem.draw(ship.position);
    asteroidField.draw(ship.position);
    stationField.draw(ship.position, starSystem.planets, starSystem.sun.position);
    weapons.draw(ship.position, ship.orientation.forward(), ship.orientation.up());
    particles.draw();

    // Capture markers
    hud.captureMarkerPositions(ship, starSystem);
    hud.captureAsteroidMarkers(ship, asteroidField);
    {
        std::vector<Vec3> stationPositions;
        for (int si = 0; si < (int)stationField.stations.size(); si++) {
            stationPositions.push_back(stationField.getStationWorldPos(si, starSystem.planets, starSystem.sun.position));
        }
        hud.captureStationMarkers(ship, stationPositions);
    }
    hud.captureLockPosition(ship, weapons);
    glPopMatrix();
    glDisable(GL_LIGHT1);

    // Shield bubble
    if (ship.shieldEnabled && ship.shield > 0) {
        glPushMatrix();

        float shieldRadius = 6.0f;
        float alpha = 0.15f + 0.05f * sinf(SDL_GetTicks() * 0.003f);
        float rot = SDL_GetTicks() * 0.02f;

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glDepthMask(GL_FALSE);
        glLineWidth(1.5f);

        for (int pass = 0; pass < 2; pass++) {
            glPushMatrix();
            if (pass == 0) glRotatef(rot, 0.3f, 1.0f, 0.1f);
            else glRotatef(-rot * 0.7f, 0.1f, 0.6f, 1.0f);

            float a = pass == 0 ? alpha : alpha * 0.6f;
            glColor4f(0.3f, 0.6f, 1.0f, a);

            const float t = 1.618033988749895f;
            const float s = shieldRadius / sqrtf(1.0f + t * t);
            const float ts = t * s;
            const float icoV[][3] = {
                {-s, ts, 0}, {s, ts, 0}, {-s, -ts, 0}, {s, -ts, 0},
                {0, -s, ts}, {0, s, ts}, {0, -s, -ts}, {0, s, -ts},
                {ts, 0, -s}, {ts, 0, s}, {-ts, 0, -s}, {-ts, 0, s}
            };
            const int icoF[][3] = {
                {0,11,5}, {0,5,1}, {0,1,7}, {0,7,10}, {0,10,11},
                {1,5,9}, {5,11,4}, {11,10,2}, {10,7,6}, {7,1,8},
                {3,9,4}, {3,4,2}, {3,2,6}, {3,6,8}, {3,8,9},
                {4,9,5}, {2,4,11}, {6,2,10}, {8,6,7}, {9,8,1}
            };

            for (int f = 0; f < 20; f++) {
                float v0[3] = {icoV[icoF[f][0]][0], icoV[icoF[f][0]][1], icoV[icoF[f][0]][2]};
                float v1[3] = {icoV[icoF[f][1]][0], icoV[icoF[f][1]][1], icoV[icoF[f][1]][2]};
                float v2[3] = {icoV[icoF[f][2]][0], icoV[icoF[f][2]][1], icoV[icoF[f][2]][2]};

                auto mid = [&](const float a[3], const float b[3], float out[3]) {
                    out[0]=(a[0]+b[0])*0.5f; out[1]=(a[1]+b[1])*0.5f; out[2]=(a[2]+b[2])*0.5f;
                    float len=sqrtf(out[0]*out[0]+out[1]*out[1]+out[2]*out[2]);
                    out[0]*=shieldRadius/len; out[1]*=shieldRadius/len; out[2]*=shieldRadius/len;
                };
                float m01[3], m12[3], m20[3];
                mid(v0, v1, m01); mid(v1, v2, m12); mid(v2, v0, m20);

                glBegin(GL_LINE_LOOP); glVertex3fv(v0); glVertex3fv(m01); glVertex3fv(m20); glEnd();
                glBegin(GL_LINE_LOOP); glVertex3fv(m01); glVertex3fv(v1); glVertex3fv(m12); glEnd();
                glBegin(GL_LINE_LOOP); glVertex3fv(m12); glVertex3fv(v2); glVertex3fv(m20); glEnd();
                glBegin(GL_LINE_LOOP); glVertex3fv(m01); glVertex3fv(m12); glVertex3fv(m20); glEnd();
            }
            glPopMatrix();
        }

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_TRUE);
        glPopMatrix();
    }

    // Draw HUD + markers (2D overlay)
    hud.drawHUD(ship, weapons);
    hud.drawPlanetMarkers(ship, starSystem);

    // Quick action bar (drawn in HUD overlay space)
    if (quickBar.open && !gamePaused && !gameMenu.open) {
        hud.beginOverlay();
        quickBar.draw(hud.screenW, hud.screenH, hud.fontSmall, hud.fontMed);
        hud.endOverlay();
    }

    // Game menu (tabs: cargo, crafting, map)
    gameMenu.draw(drawW, drawH, hud.fontSmall, hud.fontMed);
    pauseMenu.draw(drawW, drawH, hud.fontSmall, hud.fontMed);

    // Popup overlay (always on top of everything)
    uiManager.updateScreenSize(drawW, drawH);
    UIDraw::begin2D(drawW, drawH);
    uiManager.popups.draw(drawW, drawH, hud.fontSmall);
    UIDraw::end2D();

    SDL_GL_SwapWindow(window);
}
