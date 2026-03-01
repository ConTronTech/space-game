#pragma once
// CRAFTING tab — scrollable recipe list with ingredient display

#include "../ui_framework.h"
#include "../data/inventory.h"
#include "../data/recipes.h"
#include "../../ship/ship.h"

struct CraftingTab {
    int craftIdx = 0;
    int craftScroll = 0;
    float craftFlash = 0;
    bool craftSuccess = false;

    // References
    Inventory* inventory = nullptr;
    Ship* ship = nullptr;

    // Status callback
    std::function<void(const char*, UIColor)> showStatus;
    // Sync callback (refresh cargo after craft)
    std::function<void()> onCraft;

    void update(float dt) {
        if (craftFlash > 0) craftFlash -= dt;
    }

    void build(UIPanel& panel) {
        panel.minWidth = 600;
        panel.maxWidth = 700;

        float contentH = 500;
        panel.elements.push_back(UIElement::Custom(contentH,
            [this](float x, float y, float w, float h, TTF_Font* fs, TTF_Font* fm, bool focused) {
                draw(x, y, w, h, fs, fm, focused);
            },
            [this](int dir, int horiz) -> bool {
                if (dir < 0 && craftIdx == 0) return false; // exit to tab bar
                if (dir != 0) {
                    craftIdx += dir;
                    if (craftIdx >= RECIPE_COUNT) craftIdx = RECIPE_COUNT - 1;
                    if (craftIdx < 0) craftIdx = 0;
                    return true;
                }
                return false;
            },
            [this]() { craft(); }
        ));
    }

    void draw(float x, float y, float w, float h, TTF_Font* fs, TTF_Font* fm, bool focused = true) {
        UIText::render(fm, "CRAFTING", x + w / 2, y, UIColors::textBright, true);
        float startY = y - 24;

        float craftItemH = 56, pad = 4;
        float craftW = w;
        float craftX = x;

        float areaH = h - 24;
        int visibleCount = (int)(areaH / (craftItemH + pad));
        if (visibleCount < 1) visibleCount = 1;
        if (visibleCount > RECIPE_COUNT) visibleCount = RECIPE_COUNT;

        if (craftIdx < craftScroll) craftScroll = craftIdx;
        if (craftIdx >= craftScroll + visibleCount) craftScroll = craftIdx - visibleCount + 1;
        if (craftScroll < 0) craftScroll = 0;

        for (int i = craftScroll; i < RECIPE_COUNT && i < craftScroll + visibleCount + 1; i++) {
            const Recipe& r = RECIPES[i];
            bool selected = focused && (i == craftIdx);
            bool alreadyInstalled = (r.resultItem == ITEM_ORE_SCANNER && ship && ship->oreScannerInstalled);
            bool affordable = (!alreadyInstalled && inventory) ? canCraft(r, *inventory) : false;

            float sy = startY - (i - craftScroll) * (craftItemH + pad);
            float ey = sy - craftItemH;

            if (selected && craftFlash > 0) {
                glColor4f(craftSuccess ? 0.0f : 0.5f, craftSuccess ? 0.5f : 0.1f,
                          craftSuccess ? 0.2f : 0.0f, 0.8f);
            } else if (selected) {
                float p = 0.3f + 0.15f * sinf(SDL_GetTicks() * 0.006f);
                glColor4f(0.1f, p, 0.2f, 0.8f);
            } else {
                glColor4f(UIColors::slotBg.r, UIColors::slotBg.g, UIColors::slotBg.b, UIColors::slotBg.a);
            }
            UIDraw::quad(craftX, ey, craftW, craftItemH);

            if (selected) {
                glColor4f(0, 1, 0.5f, 0.9f);
                UIDraw::border(craftX, ey, craftW, craftItemH, 2.0f);
            } else {
                glColor4f(UIColors::slotBorder.r, UIColors::slotBorder.g,
                          UIColors::slotBorder.b, UIColors::slotBorder.a);
                UIDraw::border(craftX, ey, craftW, craftItemH, 1.0f);
            }

            UIColor nameCol = alreadyInstalled ? UIColor(0.3f, 0.3f, 0.3f, 0.6f) : (affordable ? UIColors::success : UIColors::danger);
            UIText::render(fs, r.name, craftX + 8, sy - 6, nameCol, false);

            const ItemInfo& ri = ITEM_TABLE[r.resultItem];
            const char* desc = alreadyInstalled ? "ALREADY INSTALLED" : ri.desc;
            UIColor descCol = alreadyInstalled ? UIColor(0.4f, 0.4f, 0.2f, 0.6f) : UIColors::text;
            UIText::render(fs, desc, craftX + 8, sy - 20, descCol, false);

            char ingBuf[128] = ""; int pos = 0;
            for (int j = 0; j < r.ingredientCount; j++) {
                const OreInfo& oi = ORE_TABLE[r.ingredients[j].ore];
                bool have = inventory && inventory->ore[r.ingredients[j].ore] >= r.ingredients[j].amount;
                if (j > 0) pos += snprintf(ingBuf + pos, sizeof(ingBuf) - pos, "  ");
                pos += snprintf(ingBuf + pos, sizeof(ingBuf) - pos, "%d %s%s",
                    r.ingredients[j].amount, oi.name, have ? "" : "!");
            }
            UIColor ingCol = affordable ? UIColors::textDim : UIColor(0.7f, 0.4f, 0.3f, 0.8f);
            UIText::render(fs, ingBuf, craftX + 8, sy - 38, ingCol, false);
        }

        if (craftScroll > 0)
            UIText::render(fs, "^", craftX + craftW / 2, startY + 4, UIColors::textDim, true);
        if (craftScroll + visibleCount < RECIPE_COUNT) {
            float arrowY = startY - visibleCount * (craftItemH + pad) + pad;
            UIText::render(fs, "v", craftX + craftW / 2, arrowY, UIColors::textDim, true);
        }
    }

private:
    void craft() {
        if (!inventory) return;
        if (craftIdx < 0 || craftIdx >= RECIPE_COUNT) return;
        const Recipe& r = RECIPES[craftIdx];
        if (r.resultItem == ITEM_ORE_SCANNER && ship && ship->oreScannerInstalled) {
            craftFlash = 0.5f; craftSuccess = false;
            if (showStatus) showStatus("ALREADY INSTALLED", UIColors::danger);
            return;
        }
        if (!canCraft(r, *inventory)) {
            craftFlash = 0.5f; craftSuccess = false;
            if (showStatus) showStatus("MISSING INGREDIENTS", UIColors::danger);
            return;
        }
        consumeIngredients(r, *inventory);
        if (!inventory->addItem(r.resultItem)) {
            craftFlash = 0.5f; craftSuccess = false;
            if (showStatus) showStatus("NO ITEM SLOTS", UIColors::danger);
            return;
        }
        craftFlash = 0.5f; craftSuccess = true;
        char msg[64];
        snprintf(msg, sizeof(msg), "CRAFTED %s", r.name);
        if (showStatus) showStatus(msg, UIColors::success);
        if (onCraft) onCraft();
    }
};
