#pragma once
// Crafting Recipes — data definitions only

#include "inventory.h"

struct RecipeIngredient {
    OreType ore;
    int amount;
};

struct Recipe {
    const char* name;
    ItemType resultItem;
    RecipeIngredient ingredients[4];
    int ingredientCount;
};

inline const Recipe RECIPES[] = {
    { "Warp Fuel Cell",    ITEM_WARP_FUEL_CELL,   {{ORE_IRON, 5}, {ORE_URANIUM, 3}},                          2 },
    { "Fuel Canister",     ITEM_FUEL_CANISTER,     {{ORE_IRON, 8}, {ORE_URANIUM, 5}, {ORE_PLATINUM, 2}},       3 },
    { "Repair Kit",        ITEM_REPAIR_KIT,        {{ORE_IRON, 5}, {ORE_COPPER, 3}, {ORE_TITANIUM, 2}},        3 },
    { "Emergency Beacon",  ITEM_EMERGENCY_BEACON,  {{ORE_GOLD, 5}, {ORE_PLATINUM, 5}, {ORE_CRYSTAL, 3}},       3 },
    { "Missile Pack",      ITEM_MISSILE_PACK,      {{ORE_IRON, 3}, {ORE_GOLD, 2}, {ORE_COBALT, 1}},            3 },
    { "Hull Plating",      ITEM_HULL_PLATING,      {{ORE_TITANIUM, 8}, {ORE_IRON, 4}},                         2 },
    { "Shield Generator",  ITEM_SHIELD_GENERATOR,  {{ORE_TITANIUM, 10}, {ORE_CRYSTAL, 8}, {ORE_PLATINUM, 5}, {ORE_GOLD, 5}}, 4 },
    { "Ore Scanner",       ITEM_ORE_SCANNER,       {{ORE_COBALT, 6}, {ORE_CRYSTAL, 4}, {ORE_GOLD, 2}},         3 },
};
constexpr int RECIPE_COUNT = sizeof(RECIPES) / sizeof(RECIPES[0]);

inline bool canCraft(const Recipe& r, const Inventory& inv) {
    for (int i = 0; i < r.ingredientCount; i++) {
        if (inv.ore[r.ingredients[i].ore] < r.ingredients[i].amount) return false;
    }
    return true;
}

inline void consumeIngredients(const Recipe& r, Inventory& inv) {
    for (int i = 0; i < r.ingredientCount; i++) {
        inv.removeOre(r.ingredients[i].ore, r.ingredients[i].amount);
    }
}
