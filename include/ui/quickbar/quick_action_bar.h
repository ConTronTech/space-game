#pragma once
// Quick Action Bar -- D-Pad flight overlay for instant actions
// Opens with D-PAD UP, scroll L/R, A activates, DOWN/timeout closes
// Does NOT pause the game

#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <functional>
#include <SDL2/SDL.h>
#include "../ui_framework.h"

enum ActionType {
    ACTION_INSTANT,  // tap A, happens now
    ACTION_TOGGLE    // tap A, flip on/off
};

struct QuickAction {
    char name[32];
    ActionType type;
    std::function<bool()> available;  // return true if action can be used
    std::function<void()> activate;   // instant: do the thing
    std::function<bool()> getState;   // toggle: current on/off state (nullptr for instant)
    float cooldown = 0;               // remaining cooldown (seconds)
    float cooldownMax = 0;            // max cooldown time
};

struct QuickActionBar {
    std::vector<QuickAction> actions;
    int selected = 0;
    bool open = false;
    float timeout = 0;                // auto-close timer
    static constexpr float TIMEOUT_DURATION = 5.0f;

    // Add an instant action
    void addInstant(const char* name, std::function<bool()> available,
                    std::function<void()> activate, float cooldownTime = 0.5f) {
        QuickAction a = {};
        strncpy(a.name, name, 31);
        a.type = ACTION_INSTANT;
        a.available = available;
        a.activate = activate;
        a.cooldownMax = cooldownTime;
        actions.push_back(a);
    }

    // Add a toggle action
    void addToggle(const char* name, std::function<bool()> available,
                   std::function<void()> activate, std::function<bool()> getState) {
        QuickAction a = {};
        strncpy(a.name, name, 31);
        a.type = ACTION_TOGGLE;
        a.available = available;
        a.activate = activate;
        a.getState = getState;
        actions.push_back(a);
    }

    void toggle() {
        open = !open;
        if (open) {
            timeout = TIMEOUT_DURATION;
            // Clamp selection
            if (selected < 0 || selected >= (int)actions.size())
                selected = 0;
        }
    }

    void close() { open = false; }

    // Returns true if input was consumed
    bool handleInput(int dpadLR, bool dpadUp, bool dpadDown, bool confirm) {
        if (!open) {
            if (dpadUp && !actions.empty()) {
                toggle();
                return true;
            }
            return false;
        }

        // Bar is open
        timeout = TIMEOUT_DURATION; // reset on any input

        if (dpadDown) {
            close();
            return true;
        }

        if (dpadLR != 0) {
            selected += dpadLR;
            if (selected < 0) selected = (int)actions.size() - 1;
            if (selected >= (int)actions.size()) selected = 0;
            return true;
        }

        if (confirm && selected >= 0 && selected < (int)actions.size()) {
            QuickAction& a = actions[selected];
            if (a.cooldown <= 0 && a.available && a.available()) {
                if (a.activate) a.activate();
                a.cooldown = a.cooldownMax;
            }
            return true;
        }

        return true; // eat all input while open
    }

    void update(float dt) {
        // Update cooldowns
        for (auto& a : actions) {
            if (a.cooldown > 0) a.cooldown -= dt;
        }

        // Auto-close timeout
        if (open) {
            timeout -= dt;
            if (timeout <= 0) close();
        }
    }

    void draw(int screenW, int screenH, TTF_Font* fontSmall, TTF_Font* fontMed) {
        if (!open || actions.empty()) return;

        float itemW = 110;
        float itemH = 40;
        float pad = 6;
        float totalW = actions.size() * (itemW + pad) - pad;
        float barH = itemH + pad * 2 + 18; // extra for label below selected
        float barX = (screenW - totalW) / 2.0f;
        float barY = 100; // above bottom HUD (GL coords, y=0 at bottom)

        // Bar background
        glColor4f(0.02f, 0.03f, 0.06f, 0.85f);
        UIDraw::quad(barX - pad, barY - pad, totalW + pad * 2, barH);
        glColor4f(0.0f, 0.4f, 0.5f, 0.4f);
        UIDraw::border(barX - pad, barY - pad, totalW + pad * 2, barH, 1.5f);

        for (int i = 0; i < (int)actions.size(); i++) {
            const QuickAction& a = actions[i];
            float ix = barX + i * (itemW + pad);
            float iy = barY;
            bool isSel = (i == selected);
            bool avail = a.available && a.available();
            bool onCooldown = a.cooldown > 0;

            // Item background
            if (isSel) {
                float pulse = 0.3f + 0.15f * sinf(SDL_GetTicks() * 0.006f);
                glColor4f(0.05f, pulse, 0.15f, 0.9f);
            } else if (!avail || onCooldown) {
                glColor4f(0.06f, 0.06f, 0.06f, 0.6f);
            } else {
                glColor4f(0.08f, 0.1f, 0.12f, 0.7f);
            }
            UIDraw::quad(ix, iy, itemW, itemH);

            // Border
            if (isSel) {
                glColor4f(0.0f, 1.0f, 0.5f, 0.9f);
                UIDraw::border(ix, iy, itemW, itemH, 2.0f);
            } else {
                glColor4f(0.2f, 0.3f, 0.3f, 0.4f);
                UIDraw::border(ix, iy, itemW, itemH, 1.0f);
            }

            // Action name
            UIColor textCol;
            if (!avail || onCooldown) {
                textCol = UIColor(0.35f, 0.35f, 0.35f, 0.7f);
            } else if (isSel) {
                textCol = UIColors::textBright;
            } else {
                textCol = UIColors::text;
            }
            UIText::render(fontSmall, a.name, ix + itemW / 2, iy + itemH / 2 + 5,
                           textCol, true);

            // Toggle state indicator
            if (a.type == ACTION_TOGGLE && a.getState) {
                bool on = a.getState();
                const char* label = on ? "ON" : "OFF";
                UIColor stateCol = on ? UIColor(0.0f, 0.9f, 0.4f, 1.0f)
                                      : UIColor(0.5f, 0.3f, 0.3f, 0.8f);
                UIText::render(fontSmall, label, ix + itemW / 2, iy + 6, stateCol, true);
            }

            // Cooldown overlay
            if (onCooldown) {
                float pct = a.cooldown / a.cooldownMax;
                glColor4f(0.0f, 0.0f, 0.0f, 0.5f * pct);
                UIDraw::quad(ix, iy, itemW * pct, itemH);
            }
        }

        // Hint text below bar
        UIText::render(fontSmall, "< D-PAD >  A:USE  DOWN:CLOSE",
                       screenW / 2.0f, barY - pad - 14,
                       UIColor(0.4f, 0.5f, 0.5f, 0.6f), true);
    }
};
