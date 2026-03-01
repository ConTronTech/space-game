#pragma once
// Shared types for tab content

#include "../data/inventory.h"

// Display slot for inventory grid rendering
constexpr int INV_ROWS = 8;
constexpr int INV_COLS = 3;
constexpr int INV_SLOTS = INV_ROWS * INV_COLS;

enum SlotContentType { SLOT_EMPTY, SLOT_ORE, SLOT_ITEM };

struct DisplaySlot {
    SlotContentType type = SLOT_EMPTY;
    OreType ore;
    int oreAmount;
    ItemType item;
    int itemAmount;
    int itemSlotIdx;
};

// Sync display slots from inventory data
inline void syncDisplaySlots(DisplaySlot* slots, const Inventory& inv) {
    for (int i = 0; i < INV_SLOTS; i++) slots[i].type = SLOT_EMPTY;
    int slot = 0;
    for (int i = 0; i < ORE_COUNT && slot < INV_SLOTS; i++) {
        if (inv.ore[i] > 0) {
            slots[slot].type = SLOT_ORE;
            slots[slot].ore = (OreType)i;
            slots[slot].oreAmount = inv.ore[i];
            slot++;
        }
    }
    for (int i = 0; i < ITEM_SLOT_COUNT && slot < INV_SLOTS; i++) {
        if (inv.items[i] != ITEM_NONE && inv.itemCounts[i] > 0) {
            slots[slot].type = SLOT_ITEM;
            slots[slot].item = inv.items[i];
            slots[slot].itemAmount = inv.itemCounts[i];
            slots[slot].itemSlotIdx = i;
            slot++;
        }
    }
}
