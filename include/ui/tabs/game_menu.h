#pragma once
// Unified Game Menu — Tab bar manager
// Each tab lives in its own file under tabs/
// Adding a new tab: 1) create tabs/foo_tab.h  2) include it here  3) addTab() in init()

#include "../ui_framework.h"
#include "../data/inventory.h"
#include "cargo_tab.h"
#include "crafting_tab.h"
#include "map_tab.h"
#include "placeholder_tab.h"

struct GameMenu {
    UITabBar tabBar;
    bool open = false;
    UIPopupManager* popups = nullptr;  // set after uiManager init

    // Tab instances
    CargoTab cargoTab;
    CraftingTab craftingTab;
    MapTab mapTab;
    PlaceholderTab scannerTab;
    PlaceholderTab modulesTab;

    // Status overlay
    float statusTimer = 0;
    char statusMsg[128] = "";
    UIColor statusColor = UIColors::success;

    void init() {
        // Wire status callbacks
        auto statusFn = [this](const char* msg, UIColor col) {
            showStatus(msg, col);
            // Also fire a popup so it's visible after menu closes
            if (popups) {
                UIPopupPriority p = POPUP_INFO;
                if (col.r > 0.8f && col.g < 0.4f) p = POPUP_WARNING;
                popups->push(msg, p, 2.0f);
            }
        };
        cargoTab.showStatus = statusFn;
        craftingTab.showStatus = statusFn;
        craftingTab.onCraft = [this]() { cargoTab.sync(); };

        // Placeholder names
        scannerTab.tabName = "SCANNER";
        modulesTab.tabName = "MODULES";

        // Register tabs -- order = tab order
        tabBar.addTab("CARGO", [this](UIPanel& p) { cargoTab.build(p); });
        tabBar.addTab("CRAFTING", [this](UIPanel& p) { craftingTab.build(p); });
        tabBar.addTab("MAP", [this](UIPanel& p) { mapTab.build(p); });
        tabBar.addTab("SCANNER", [this](UIPanel& p) { scannerTab.build(p); });
        tabBar.addTab("MODULES", [this](UIPanel& p) { modulesTab.build(p); });
    }

    // Bind game references — call once after game objects are created
    void bind(Inventory* inv, Ship* ship, StarSystem* sys, StationField* stations) {
        cargoTab.inventory = inv;
        cargoTab.ship = ship;
        craftingTab.inventory = inv;
        craftingTab.ship = ship;
        mapTab.starSystem = sys;
        mapTab.ship = ship;
        mapTab.stationField = stations;
    }

    void toggle() {
        open = !open;
        if (open) {
            cargoTab.sync();
            tabBar.show();
        } else {
            tabBar.hide();
        }
    }

    void syncInventory() { cargoTab.sync(); }

    // D-pad navigation — routes through tab bar's two-level focus system
    void handleUp()      { tabBar.handleUp(); }
    void handleDown()    { tabBar.handleDown(); }
    void handleLeft()    { tabBar.handleLeft(); }
    void handleRight()   { tabBar.handleRight(); }
    void handleConfirm() { tabBar.handleConfirm(); }
    // Returns true if handled internally (back to tab bar), false if menu should close
    bool handleBack()    { return tabBar.handleBack(); }

    void update(float dt) {
        craftingTab.update(dt);
        if (statusTimer > 0) statusTimer -= dt;
    }

    void draw(int screenW, int screenH, TTF_Font* fontSmall, TTF_Font* fontMed) {
        if (!open) return;
        tabBar.draw(screenW, screenH, fontSmall, fontMed);

        if (statusTimer > 0 && statusMsg[0]) {
            UIDraw::begin2D(screenW, screenH);
            float alpha = statusTimer > 0.5f ? 1.0f : statusTimer / 0.5f;
            UIColor sc = statusColor.withAlpha(alpha);
            UIText::render(fontSmall, statusMsg, screenW / 2.0f, 40, sc, true);
            UIDraw::end2D();
        }
    }

    void showStatus(const char* msg, UIColor col, float dur = 2.0f) {
        snprintf(statusMsg, sizeof(statusMsg), "%s", msg);
        statusColor = col;
        statusTimer = dur;
    }
};
