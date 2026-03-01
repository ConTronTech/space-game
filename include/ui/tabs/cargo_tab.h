#pragma once
// CARGO tab -- inventory grid with ore/item display + cargo bar
// Grid is left-aligned within the content area

#include "../ui_framework.h"
#include "../data/inventory.h"
#include "../../ship/ship.h"
#include "tab_common.h"

struct CargoTab {
    int invRow = 0, invCol = 0;
    DisplaySlot slots[INV_SLOTS] = {};

    Inventory* inventory = nullptr;
    Ship* ship = nullptr;

    std::function<void(const char*, UIColor)> showStatus;

    void sync() {
        if (inventory) syncDisplaySlots(slots, *inventory);
    }

    void build(UIPanel& panel) {
        panel.minWidth = 300;
        panel.maxWidth = 700;

        // Calculate height to fit: title + grid + cargo bar
        float slotH = 44, pad = 4;
        float totalH = 24 + INV_ROWS * (slotH + pad) + 30;

        panel.elements.push_back(UIElement::Custom(totalH,
            [this](float x, float y, float w, float h, TTF_Font* fs, TTF_Font* fm, bool focused) {
                draw(x, y, w, h, fs, fm, focused);
            },
            [this](int dir, int horiz) -> bool {
                if (horiz != 0) {
                    invCol += horiz;
                    if (invCol < 0) invCol = INV_COLS - 1;
                    if (invCol >= INV_COLS) invCol = 0;
                    return true;
                }
                // UP at top row = exit to tab bar
                if (dir < 0 && invRow == 0) return false;
                // DOWN at bottom row = stop
                if (dir > 0 && invRow >= INV_ROWS - 1) return true;
                invRow += dir;
                return true;
            },
            [this]() { useSelected(); }
        ));
    }

    void draw(float x, float y, float w, float h, TTF_Font* fs, TTF_Font* fm, bool focused = true) {
        // Slot sizing — fit within bounding box
        float pad = 4;
        float slotW = 72, slotH = 44;
        float gridW = INV_COLS * (slotW + pad) - pad;

        // Clamp grid to fit width
        if (gridW > w) {
            slotW = (w - (INV_COLS - 1) * pad) / INV_COLS;
            gridW = INV_COLS * (slotW + pad) - pad;
        }

        // Left-aligned
        float startX = x;
        float startY = y;

        // Title
        UIText::render(fm, "CARGO HOLD", startX + gridW / 2, startY, UIColors::textBright, true);
        startY -= 22;

        // Clamp rows to fit height
        float availH = h - 22 - 28; // minus title and cargo bar
        int visRows = INV_ROWS;
        if (visRows * (slotH + pad) > availH) {
            visRows = (int)(availH / (slotH + pad));
            if (visRows < 1) visRows = 1;
        }

        for (int row = 0; row < visRows; row++) {
            for (int col = 0; col < INV_COLS; col++) {
                int idx = row * INV_COLS + col;
                float sx = startX + col * (slotW + pad);
                float sy = startY - row * (slotH + pad);
                float ey = sy - slotH;
                bool selected = focused && (row == invRow && col == invCol);

                if (selected) {
                    float p = 0.3f + 0.15f * sinf(SDL_GetTicks() * 0.006f);
                    glColor4f(0.1f, p, 0.2f, 0.8f);
                } else {
                    glColor4f(UIColors::slotBg.r, UIColors::slotBg.g, UIColors::slotBg.b, UIColors::slotBg.a);
                }
                UIDraw::quad(sx, ey, slotW, slotH);

                if (selected) {
                    glColor4f(0, 1, 0.5f, 0.9f);
                    UIDraw::border(sx, ey, slotW, slotH, 2.0f);
                } else {
                    glColor4f(UIColors::slotBorder.r, UIColors::slotBorder.g,
                              UIColors::slotBorder.b, UIColors::slotBorder.a);
                    UIDraw::border(sx, ey, slotW, slotH, 1.0f);
                }

                DisplaySlot& ds = slots[idx];
                if (ds.type == SLOT_ORE) {
                    const OreInfo& oi = ORE_TABLE[ds.ore];
                    glColor4f(oi.r, oi.g, oi.b, 0.9f);
                    UIDraw::quad(sx + 4, sy - 18, 10, 10);
                    UIText::render(fs, oi.name, sx + 18, sy - 12,
                                   UIColor(oi.r, oi.g, oi.b, 1.0f), false);
                    char buf[16]; snprintf(buf, 16, "x%d", ds.oreAmount);
                    UIText::render(fs, buf, sx + 4, sy - 30, UIColors::text, false);
                } else if (ds.type == SLOT_ITEM) {
                    const ItemInfo& ii = ITEM_TABLE[ds.item];
                    glColor4f(ii.r, ii.g, ii.b, 0.9f);
                    UIDraw::quad(sx + 4, sy - 18, 10, 10);
                    UIText::render(fs, ii.name, sx + 18, sy - 12,
                                   UIColor(ii.r, ii.g, ii.b, 1.0f), false);
                    char buf[16]; snprintf(buf, 16, "x%d", ds.itemAmount);
                    UIText::render(fs, buf, sx + 4, sy - 30, UIColors::text, false);
                }
            }
        }

        // Cargo bar — below grid
        if (inventory) {
            int total = inventory->totalOre();
            float cargoPct = (float)total / inventory->capacity;
            if (cargoPct > 1.0f) cargoPct = 1.0f;
            float barW = gridW, barH = 10;
            float barX = startX;
            float barY = startY - visRows * (slotH + pad) - 6;

            glColor4f(0.1f, 0.1f, 0.1f, 0.7f);
            UIDraw::quad(barX, barY, barW, barH);

            float cr, cg, cb;
            if (cargoPct < 0.7f)      { cr=0.2f; cg=0.7f; cb=0.8f; }
            else if (cargoPct < 0.9f) { cr=1.0f; cg=0.6f; cb=0.1f; }
            else                      { cr=1.0f; cg=0.2f; cb=0.1f; }

            glColor4f(cr, cg, cb, 0.85f);
            UIDraw::quad(barX, barY, barW * cargoPct, barH);
            glColor4f(0.3f, 0.5f, 0.5f, 0.5f);
            UIDraw::border(barX, barY, barW, barH, 1.0f);

            char buf[32]; snprintf(buf, 32, "CARGO %d / %d", total, inventory->capacity);
            UIText::render(fs, buf, barX + barW / 2, barY + barH + 12,
                           UIColor(cr, cg, cb, 1.0f), true);
        }
    }

private:
    void useSelected() {
        if (!inventory || !ship) return;
        int idx = invRow * INV_COLS + invCol;
        if (idx < 0 || idx >= INV_SLOTS) return;
        DisplaySlot& s = slots[idx];
        if (s.type != SLOT_ITEM) return;

        ItemType it = s.item;
        int slotIdx = s.itemSlotIdx;
        float effMax = ship->effectiveMaxHP();

        switch (it) {
            case ITEM_WARP_FUEL_CELL:
                if (ship->warpFuel >= Ship::MAX_WARP_FUEL) return;
                inventory->useItem(slotIdx);
                ship->warpFuel = fminf(ship->warpFuel + 25.0f, Ship::MAX_WARP_FUEL);
                if (showStatus) showStatus("WARP FUEL +25", UIColors::info);
                break;
            case ITEM_FUEL_CANISTER:
                if (ship->warpFuel >= Ship::MAX_WARP_FUEL) return;
                inventory->useItem(slotIdx);
                ship->warpFuel = fminf(ship->warpFuel + 50.0f, Ship::MAX_WARP_FUEL);
                if (showStatus) showStatus("WARP FUEL +50", UIColors::info);
                break;
            case ITEM_REPAIR_KIT:
                if (ship->hp >= effMax) return;
                inventory->useItem(slotIdx);
                ship->hp = fminf(ship->hp + 30.0f, effMax);
                if (showStatus) showStatus("HP +30", UIColors::success);
                break;
            case ITEM_EMERGENCY_BEACON:
                if (ship->hp >= effMax) return;
                inventory->useItem(slotIdx);
                ship->hp = effMax;
                if (showStatus) showStatus("FULL HEAL", UIColors::success);
                break;
            case ITEM_MISSILE_PACK:
                if (ship->missiles >= Ship::MAX_MISSILES) return;
                inventory->useItem(slotIdx);
                ship->missiles = std::min(ship->missiles + 3, (int)Ship::MAX_MISSILES);
                if (showStatus) showStatus("MISSILES +3", UIColors::info);
                break;
            case ITEM_HULL_PLATING:
                if (ship->maxHpBonus >= 100.0f) return;
                inventory->useItem(slotIdx);
                ship->maxHpBonus += 10.0f;
                if (showStatus) showStatus("MAX HP +10", UIColors::success);
                break;
            case ITEM_SHIELD_GENERATOR:
                if (ship->shieldEnabled) return;
                inventory->useItem(slotIdx);
                ship->shieldEnabled = true;
                ship->shield = 200.0f;
                if (showStatus) showStatus("SHIELDS ONLINE", UIColors::info);
                break;
            case ITEM_ORE_SCANNER:
                if (ship->oreScanner) return;
                inventory->useItem(slotIdx);
                ship->oreScanner = true;
                if (showStatus) showStatus("ORE SCANNER INSTALLED", UIColors::success);
                break;
            default: return;
        }
        sync();
    }
};
