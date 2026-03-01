#pragma once
// Pause Menu -- built on ui_framework.h
// Views: MAIN -> SAVE/LOAD (scrollable file list) | SETTINGS (sliders/toggles/cheats)

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <GL/gl.h>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>
#include <algorithm>
#include "../ui_framework.h"

enum PauseView {
    PVIEW_MAIN,
    PVIEW_SAVE,
    PVIEW_LOAD,
    PVIEW_SETTINGS
};

// Forward-declared callbacks need game state — handled via function pointers set at init
struct PauseMenu {
    bool open = false;
    PauseView view = PVIEW_MAIN;
    UIWindow window;

    // Callbacks set by game code
    std::function<void()> onResume;
    std::function<void(const std::string& filename)> onSave;
    std::function<void(const std::string& filename)> onLoad;
    std::function<void()> onExit;

    // Settings references (bound at init)
    float* fovRef = nullptr;
    float* masterVolRef = nullptr;
    float* sfxVolRef = nullptr;
    float* engineVolRef = nullptr;
    bool*  fullscreenRef = nullptr;
    bool*  debugRef = nullptr;
    SDL_Window* sdlWindow = nullptr;

    // Cheat callbacks
    std::function<void()> cheatOres;
    std::function<void()> cheatFuel;
    std::function<void()> cheatHP;
    std::function<void()> cheatGod;

    // Input
    std::function<void()> onRecalibrate;
    std::function<bool()> isWheelConnected;
    bool godMode = false;

    void toggle() {
        open = !open;
        if (open) {
            buildMainView();
            window.show();
        } else {
            window.hide();
        }
    }

    void update(float dt) {
        window.update(dt);
    }

    // Navigation — same flipped d-pad convention
    // dRow: +1 = up on screen (d-pad flipped: actual UP press), -1 = down
    void navigateUp()   { window.navigateUp(); }
    void navigateDown() { window.navigateDown(); }
    void adjustLeft()   { window.adjustLeft(); }
    void adjustRight()  { window.adjustRight(); }

    void select() {
        window.confirm();
    }

    void back() {
        if (view != PVIEW_MAIN) {
            buildMainView();
        } else {
            toggle(); // close
        }
    }

    void draw(int screenW, int screenH, TTF_Font* fontSmall, TTF_Font* fontMed) {
        if (!open) return;
        window.draw(screenW, screenH, fontSmall, fontMed);
    }

    void showStatus(const char* msg, bool success) {
        window.showStatus(msg, success ? UIColors::success : UIColors::danger, 2.0f);
    }

private:
    // ============ MAIN VIEW ============
    void buildMainView() {
        view = PVIEW_MAIN;
        window.panels.clear();

        UIPanel panel;
        panel.title = "PAUSED";
        panel.anchor = ANCHOR_CENTER;
        panel.minWidth = 260;
        panel.maxWidth = 300;
        panel.padding = 20;
        panel.spacing = 6;

        panel.elements.push_back(UIElement::Button("RESUME", [this]() {
            if (onResume) onResume();
        }));

        panel.elements.push_back(UIElement::Button("SAVE GAME", [this]() {
            buildSaveView();
        }));

        panel.elements.push_back(UIElement::Button("LOAD GAME", [this]() {
            buildLoadView();
        }));

        panel.elements.push_back(UIElement::Button("SETTINGS", [this]() {
            buildSettingsView();
        }));

        panel.elements.push_back(UIElement::Sep());

        panel.elements.push_back(UIElement::Button("EXIT GAME", [this]() {
            if (onExit) onExit();
        }, UIColors::danger));

        panel.selectFirst();
        panel.active = true;
        window.panels.push_back(std::move(panel));
        window.activePanelIdx = 0;
    }

    // ============ SAVE VIEW ============
    void buildSaveView() {
        view = PVIEW_SAVE;
        window.panels.clear();

        auto saves = scanSaveFiles();

        UIPanel panel;
        panel.title = "SAVE GAME";
        panel.anchor = ANCHOR_CENTER;
        panel.minWidth = 320;
        panel.maxWidth = 400;
        panel.padding = 20;
        panel.spacing = 6;

        // NEW SAVE button
        panel.elements.push_back(UIElement::Button("[ NEW SAVE ]", [this]() {
            // Generate timestamped filename
            time_t now = time(nullptr);
            struct tm* t = localtime(&now);
            char fname[128];
            snprintf(fname, sizeof(fname), "saves/save_%04d%02d%02d_%02d%02d%02d.json",
                     t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                     t->tm_hour, t->tm_min, t->tm_sec);
            if (onSave) onSave(std::string(fname));
        }, UIColors::info));

        // Existing saves as a list
        if (!saves.empty()) {
            panel.elements.push_back(UIElement::Sep());

            std::vector<std::string> labels;
            std::vector<std::string> filenames;
            for (auto& s : saves) {
                labels.push_back(s.displayName);
                filenames.push_back(s.filename);
            }

            auto capturedFiles = filenames; // copy for lambda
            auto listElem = UIElement::List(labels, 0,
                [this, capturedFiles](int idx, const std::string&) {
                    if (idx >= 0 && idx < (int)capturedFiles.size()) {
                        if (onSave) onSave(capturedFiles[idx]);
                    }
                }, std::min((int)saves.size(), 8));

            panel.elements.push_back(std::move(listElem));
        }

        panel.elements.push_back(UIElement::Sep());
        panel.elements.push_back(UIElement::Button("BACK", [this]() {
            buildMainView();
        }, UIColors::textDim));

        panel.selectFirst();
        panel.active = true;
        window.panels.push_back(std::move(panel));
        window.activePanelIdx = 0;
    }

    // ============ LOAD VIEW ============
    void buildLoadView() {
        view = PVIEW_LOAD;
        window.panels.clear();

        auto saves = scanSaveFiles();

        UIPanel panel;
        panel.title = "LOAD GAME";
        panel.anchor = ANCHOR_CENTER;
        panel.minWidth = 320;
        panel.maxWidth = 400;
        panel.padding = 20;
        panel.spacing = 6;

        if (saves.empty()) {
            panel.elements.push_back(UIElement::Text("No save files found.", UIColors::textDim));
        } else {
            std::vector<std::string> labels;
            std::vector<std::string> filenames;
            for (auto& s : saves) {
                labels.push_back(s.displayName);
                filenames.push_back(s.filename);
            }

            auto capturedFiles = filenames;
            auto listElem = UIElement::List(labels, 0,
                [this, capturedFiles](int idx, const std::string&) {
                    if (idx >= 0 && idx < (int)capturedFiles.size()) {
                        if (onLoad) onLoad(capturedFiles[idx]);
                    }
                }, std::min((int)saves.size(), 8));

            panel.elements.push_back(std::move(listElem));
        }

        panel.elements.push_back(UIElement::Sep());
        panel.elements.push_back(UIElement::Button("BACK", [this]() {
            buildMainView();
        }, UIColors::textDim));

        panel.selectFirst();
        panel.active = true;
        window.panels.push_back(std::move(panel));
        window.activePanelIdx = 0;
    }

    // ============ SETTINGS VIEW ============
    void buildSettingsView() {
        view = PVIEW_SETTINGS;
        window.panels.clear();

        UIPanel panel;
        panel.title = "SETTINGS";
        panel.anchor = ANCHOR_CENTER;
        panel.minWidth = 340;
        panel.maxWidth = 420;
        panel.padding = 20;
        panel.spacing = 6;

        // FOV
        float fovVal = fovRef ? *fovRef : 75.0f;
        panel.elements.push_back(UIElement::Slider("FOV", fovVal, 60, 120, 5,
            [this](float v) { if (fovRef) *fovRef = v; }));

        // Master volume
        float masterVal = masterVolRef ? *masterVolRef : 80.0f;
        panel.elements.push_back(UIElement::Slider("Master Vol", masterVal, 0, 100, 5,
            [this](float v) { if (masterVolRef) *masterVolRef = v; },
            [](float v) -> std::string {
                char buf[16]; snprintf(buf, sizeof(buf), "%d%%", (int)v); return buf;
            }));

        // SFX volume
        float sfxVal = sfxVolRef ? *sfxVolRef : 80.0f;
        panel.elements.push_back(UIElement::Slider("SFX Vol", sfxVal, 0, 100, 5,
            [this](float v) { if (sfxVolRef) *sfxVolRef = v; },
            [](float v) -> std::string {
                char buf[16]; snprintf(buf, sizeof(buf), "%d%%", (int)v); return buf;
            }));

        // Engine volume
        float engVal = engineVolRef ? *engineVolRef : 50.0f;
        panel.elements.push_back(UIElement::Slider("Engine Vol", engVal, 0, 100, 5,
            [this](float v) { if (engineVolRef) *engineVolRef = v; },
            [](float v) -> std::string {
                char buf[16]; snprintf(buf, sizeof(buf), "%d%%", (int)v); return buf;
            }));

        panel.elements.push_back(UIElement::Sep());

        // Fullscreen
        bool fsVal = fullscreenRef ? *fullscreenRef : false;
        panel.elements.push_back(UIElement::Toggle("Fullscreen", fsVal,
            [this](bool v) {
                if (fullscreenRef) *fullscreenRef = v;
                if (sdlWindow) SDL_SetWindowFullscreen(sdlWindow,
                    v ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
            }));

        // Debug mode
        bool dbgVal = debugRef ? *debugRef : false;
        panel.elements.push_back(UIElement::Toggle("Debug Mode", dbgVal,
            [this](bool v) { if (debugRef) *debugRef = v; }));

        // Controller calibration
        panel.elements.push_back(UIElement::Sep());
        panel.elements.push_back(UIElement::Text("-- CONTROLLER --", UIColors::info));

        panel.elements.push_back(UIElement::Button("Calibrate Wheel", [this]() {
            if (isWheelConnected && !isWheelConnected()) {
                window.showStatus("NO CONTROLLER DETECTED", UIColors::danger, 2.0f);
                return;
            }
            if (onRecalibrate) onRecalibrate();
            window.showStatus("RELEASE ALL PEDALS - CALIBRATING...", UIColors::info, 2.5f);
        }, UIColors::info));

        panel.elements.push_back(UIElement::Sep());
        panel.elements.push_back(UIElement::Text("-- CHEATS --", UIColors::warning));

        panel.elements.push_back(UIElement::Button("+20 All Ores", [this]() {
            if (cheatOres) cheatOres();
            window.showStatus("CHEATER", UIColors::warning, 1.5f);
        }, UIColors::warning));

        panel.elements.push_back(UIElement::Button("Max Fuel", [this]() {
            if (cheatFuel) cheatFuel();
            window.showStatus("FUEL MAXED", UIColors::warning, 1.5f);
        }, UIColors::warning));

        panel.elements.push_back(UIElement::Button("Full HP", [this]() {
            if (cheatHP) cheatHP();
            window.showStatus("HP RESTORED", UIColors::warning, 1.5f);
        }, UIColors::warning));

        panel.elements.push_back(UIElement::Toggle("God Mode", godMode,
            [this](bool v) {
                godMode = v;
                if (cheatGod) cheatGod();
                window.showStatus(v ? "GOD MODE ON" : "GOD MODE OFF", UIColors::warning, 1.5f);
            }));

        panel.elements.push_back(UIElement::Sep());
        panel.elements.push_back(UIElement::Button("BACK", [this]() {
            buildMainView();
        }, UIColors::textDim));

        panel.selectFirst();
        panel.active = true;
        window.panels.push_back(std::move(panel));
        window.activePanelIdx = 0;
    }

    // ============ SAVE FILE SCANNING ============
    struct SaveFileInfo {
        std::string filename;
        std::string displayName;
        time_t modTime;
    };

    std::vector<SaveFileInfo> scanSaveFiles() {
        std::vector<SaveFileInfo> results;

        DIR* dir = opendir("saves");
        if (!dir) return results;

        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            std::string name = entry->d_name;
            if (name.size() < 5) continue;
            if (name.substr(name.size() - 5) != ".json") continue;

            std::string path = "saves/" + name;
            struct stat st;
            if (stat(path.c_str(), &st) != 0) continue;

            SaveFileInfo info;
            info.filename = path;
            info.modTime = st.st_mtime;

            // Format display name from filename + mod time
            struct tm* t = localtime(&st.st_mtime);
            char display[128];
            // Strip "saves/" prefix and ".json" suffix for clean name
            std::string cleanName = name.substr(0, name.size() - 5);
            snprintf(display, sizeof(display), "%s  %02d/%02d %02d:%02d",
                     cleanName.c_str(),
                     t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min);
            info.displayName = display;

            results.push_back(info);
        }
        closedir(dir);

        // Sort by mod time, newest first
        std::sort(results.begin(), results.end(),
                  [](const SaveFileInfo& a, const SaveFileInfo& b) {
                      return a.modTime > b.modTime;
                  });

        return results;
    }
};
