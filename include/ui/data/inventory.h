#pragma once
// Inventory system -- ore storage + crafted items

#include "../../core/math_utils.h"
#include "../../world/asteroids.h"
#include <cstdio>
#include <cmath>

// ============ ITEM TYPES ============

enum ItemType {
    ITEM_NONE = 0,
    ITEM_WARP_FUEL_CELL,    // +25 warp fuel
    ITEM_FUEL_CANISTER,     // +50 warp fuel
    ITEM_REPAIR_KIT,        // +30 HP
    ITEM_EMERGENCY_BEACON,  // full HP heal
    ITEM_MISSILE_PACK,      // +3 missiles
    ITEM_HULL_PLATING,      // permanent +10 max HP (caps 200)
    ITEM_SHIELD_GENERATOR,  // enables shield system
    ITEM_ORE_SCANNER,       // shows ore type on HUD markers
    ITEM_COUNT
};

struct ItemInfo {
    const char* name;
    const char* desc;
    float r, g, b;
};

inline const ItemInfo ITEM_TABLE[ITEM_COUNT] = {
    {"Empty",             "",                    0.3f, 0.3f, 0.3f},
    {"Warp Fuel Cell",    "+25 Warp Fuel",       0.2f, 0.5f, 1.0f},
    {"Fuel Canister",     "+50 Warp Fuel",       0.3f, 0.6f, 1.0f},
    {"Repair Kit",        "+30 HP",              0.2f, 0.9f, 0.4f},
    {"Emergency Beacon",  "Full HP Heal",        1.0f, 0.9f, 0.2f},
    {"Missile Pack",      "+3 Missiles",         1.0f, 0.5f, 0.2f},
    {"Hull Plating",      "+10 Max HP (perm)",   0.6f, 0.6f, 0.7f},
    {"Shield Generator",  "Enables Shields",     0.4f, 0.7f, 1.0f},
    {"Ore Scanner",       "Ore on HUD (perm)",   0.3f, 0.8f, 0.6f},
};

// ============ INVENTORY ============

constexpr int CARGO_CAPACITY = 400;
constexpr int ITEM_SLOT_COUNT = 16;

struct Inventory {
    int ore[ORE_COUNT] = {};
    int capacity = CARGO_CAPACITY;

    ItemType items[ITEM_SLOT_COUNT] = {};
    int itemCounts[ITEM_SLOT_COUNT] = {};

    int totalOre() const {
        int total = 0;
        for (int i = 0; i < ORE_COUNT; i++) total += ore[i];
        return total;
    }

    int freeSpace() const { return capacity - totalOre(); }

    int addOre(OreType type, int amount) {
        int space = freeSpace();
        int added = (amount <= space) ? amount : space;
        ore[type] += added;
        return added;
    }

    int removeOre(OreType type, int amount) {
        int removed = (amount <= ore[type]) ? amount : ore[type];
        ore[type] -= removed;
        return removed;
    }

    bool hasOre(OreType type, int amount) const { return ore[type] >= amount; }

    bool addItem(ItemType type) {
        for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
            if (items[i] == type && itemCounts[i] > 0) { itemCounts[i]++; return true; }
        }
        for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
            if (items[i] == ITEM_NONE || itemCounts[i] <= 0) {
                items[i] = type; itemCounts[i] = 1; return true;
            }
        }
        return false;
    }

    bool useItem(int slotIdx) {
        if (slotIdx < 0 || slotIdx >= ITEM_SLOT_COUNT) return false;
        if (items[slotIdx] == ITEM_NONE || itemCounts[slotIdx] <= 0) return false;
        itemCounts[slotIdx]--;
        if (itemCounts[slotIdx] <= 0) items[slotIdx] = ITEM_NONE;
        return true;
    }

    int countItem(ItemType type) const {
        int total = 0;
        for (int i = 0; i < ITEM_SLOT_COUNT; i++)
            if (items[i] == type) total += itemCounts[i];
        return total;
    }
};
