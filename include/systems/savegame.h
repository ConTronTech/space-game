#pragma once
// Save/Load system -- JSON-based save files
// Saves: ship state, inventory, upgrades, system seed

#include <cstdio>
#include <cstring>
#include <cmath>
#include "../ship/ship.h"
#include "../ui/data/inventory.h"
#include "../world/starsystem.h"

constexpr const char* SAVE_DIR = "saves";
constexpr const char* SAVE_FILE = "saves/savegame.json";

#include <sys/stat.h>
inline void ensureSaveDir() {
    mkdir(SAVE_DIR, 0755);
}

struct SaveData {
    // System
    unsigned int systemSeed;

    // Ship
    float posX, posY, posZ;
    float velX, velY, velZ;
    float hp, warpFuel;
    float maxHpBonus;
    bool shieldEnabled;
    float shield;
    bool oreScanner;
    int missiles;
    // Quaternion orientation
    float qw, qx, qy, qz;

    // Inventory -- ores
    int ore[8]; // ORE_COUNT = 8

    // Inventory -- items
    int items[16];      // ItemType per slot
    int itemCounts[16]; // count per slot
};

inline bool saveGame(const Ship& ship, const Inventory& inv, unsigned int systemSeed,
                     int skyboxIdx = -1, int weaponType = 0, float gameTime = 0,
                     const StarSystem* starSys = nullptr,
                     const char* filename = SAVE_FILE) {
    ensureSaveDir();
    FILE* f = fopen(filename, "w");
    if (!f) {
        printf("[SAVE] Failed to open %s for writing\n", SAVE_FILE);
        return false;
    }

    fprintf(f, "{\n");
    fprintf(f, "  \"systemSeed\": %u,\n", systemSeed);
    fprintf(f, "  \"skyboxIdx\": %d,\n", skyboxIdx);
    fprintf(f, "  \"weaponType\": %d,\n", weaponType);
    fprintf(f, "  \"gameTime\": %.4f,\n", gameTime);
    fprintf(f, "  \"ship\": {\n");
    fprintf(f, "    \"posX\": %.4f, \"posY\": %.4f, \"posZ\": %.4f,\n", ship.position.x, ship.position.y, ship.position.z);
    fprintf(f, "    \"velX\": %.4f, \"velY\": %.4f, \"velZ\": %.4f,\n", ship.velocity.x, ship.velocity.y, ship.velocity.z);
    fprintf(f, "    \"hp\": %.2f, \"warpFuel\": %.2f,\n", ship.hp, ship.warpFuel);
    fprintf(f, "    \"maxHpBonus\": %.2f,\n", ship.maxHpBonus);
    fprintf(f, "    \"hasShield\": %s, \"shieldEnabled\": %s, \"shield\": %.2f,\n", ship.hasShield ? "true" : "false", ship.shieldEnabled ? "true" : "false", ship.shield);
    fprintf(f, "    \"oreScannerInstalled\": %s, \"oreScanner\": %s,\n", ship.oreScannerInstalled ? "true" : "false", ship.oreScanner ? "true" : "false");
    fprintf(f, "    \"missiles\": %d,\n", ship.missiles);
    fprintf(f, "    \"qw\": %.6f, \"qx\": %.6f, \"qy\": %.6f, \"qz\": %.6f,\n",
            ship.orientation.w, ship.orientation.x, ship.orientation.y, ship.orientation.z);
    fprintf(f, "    \"orbitLocked\": %s, \"orbitTargetIdx\": %d,\n",
            ship.orbitLocked ? "true" : "false", ship.orbitTargetIdx);
    fprintf(f, "    \"docked\": %s, \"dockedStationIdx\": %d,\n",
            ship.docked ? "true" : "false", ship.dockedStationIdx);
    fprintf(f, "    \"warping\": %s, \"speed\": %.4f\n",
            ship.warping ? "true" : "false", ship.speed);
    fprintf(f, "  },\n");

    // Ores
    fprintf(f, "  \"ore\": [");
    for (int i = 0; i < ORE_COUNT; i++) {
        fprintf(f, "%d%s", inv.ore[i], i < ORE_COUNT - 1 ? ", " : "");
    }
    fprintf(f, "],\n");

    // Items
    fprintf(f, "  \"items\": [");
    for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
        fprintf(f, "%d%s", (int)inv.items[i], i < ITEM_SLOT_COUNT - 1 ? ", " : "");
    }
    fprintf(f, "],\n");
    fprintf(f, "  \"itemCounts\": [");
    for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
        fprintf(f, "%d%s", inv.itemCounts[i], i < ITEM_SLOT_COUNT - 1 ? ", " : "");
    }
    fprintf(f, "],\n");

    // Planet orbit angles + moon angles
    fprintf(f, "  \"planetAngles\": [");
    if (starSys) {
        for (size_t i = 0; i < starSys->planets.size(); i++) {
            fprintf(f, "%.6f%s", starSys->planets[i].orbitAngle,
                    i < starSys->planets.size() - 1 ? ", " : "");
        }
    }
    fprintf(f, "],\n");

    fprintf(f, "  \"moonAngles\": [");
    if (starSys) {
        bool first = true;
        for (const auto& planet : starSys->planets) {
            for (const auto& moon : planet.moons) {
                if (!first) fprintf(f, ", ");
                fprintf(f, "%.6f", moon.orbitAngle);
                first = false;
            }
        }
    }
    fprintf(f, "]\n");

    fprintf(f, "}\n");
    fclose(f);
    printf("[SAVE] Game saved to %s\n", filename);
    return true;
}

// Minimal JSON parser -- handles our specific format
namespace SaveParser {
    inline void skipWhitespace(const char*& p) {
        while (*p && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++;
    }

    inline bool matchKey(const char*& p, const char* key) {
        skipWhitespace(p);
        if (*p != '"') return false;
        p++;
        size_t len = strlen(key);
        if (strncmp(p, key, len) != 0) return false;
        p += len;
        if (*p != '"') return false;
        p++;
        skipWhitespace(p);
        if (*p != ':') return false;
        p++;
        skipWhitespace(p);
        return true;
    }

    inline float readFloat(const char*& p) {
        skipWhitespace(p);
        char* end;
        float v = strtof(p, &end);
        p = end;
        skipWhitespace(p);
        if (*p == ',') p++;
        return v;
    }

    inline int readInt(const char*& p) {
        skipWhitespace(p);
        char* end;
        int v = (int)strtol(p, &end, 10);
        p = end;
        skipWhitespace(p);
        if (*p == ',') p++;
        return v;
    }

    inline unsigned int readUInt(const char*& p) {
        skipWhitespace(p);
        char* end;
        unsigned int v = (unsigned int)strtoul(p, &end, 10);
        p = end;
        skipWhitespace(p);
        if (*p == ',') p++;
        return v;
    }

    inline bool readBool(const char*& p) {
        skipWhitespace(p);
        bool v = false;
        if (strncmp(p, "true", 4) == 0) { v = true; p += 4; }
        else if (strncmp(p, "false", 5) == 0) { v = false; p += 5; }
        skipWhitespace(p);
        if (*p == ',') p++;
        return v;
    }

    inline const char* findKey(const char* json, const char* key) {
        char search[128];
        snprintf(search, sizeof(search), "\"%s\"", key);
        const char* pos = strstr(json, search);
        if (!pos) return nullptr;
        pos += strlen(search);
        while (*pos && (*pos == ' ' || *pos == ':' || *pos == '\t')) pos++;
        return pos;
    }

    inline void readIntArray(const char* json, const char* key, int* arr, int count) {
        const char* p = findKey(json, key);
        if (!p || *p != '[') return;
        p++; // skip [
        for (int i = 0; i < count; i++) {
            arr[i] = readInt(p);
        }
    }
}

inline bool loadGame(Ship& ship, Inventory& inv, unsigned int& systemSeed,
                     int& skyboxIdx, int& weaponType, float& gameTime,
                     StarSystem* starSys = nullptr,
                     const char* filename = SAVE_FILE) {
    FILE* f = fopen(filename, "r");
    if (!f) {
        printf("[LOAD] No save file found (%s)\n", filename);
        return false;
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* buf = new char[size + 1];
    size_t bytesRead = fread(buf, 1, size, f);
    (void)bytesRead;
    buf[size] = 0;
    fclose(f);

    using namespace SaveParser;

    // System seed + extras
    const char* p = findKey(buf, "systemSeed");
    if (p) systemSeed = readUInt(p);
    p = findKey(buf, "skyboxIdx");
    if (p) skyboxIdx = readInt(p);
    p = findKey(buf, "weaponType");
    if (p) weaponType = readInt(p);
    p = findKey(buf, "gameTime");
    if (p) gameTime = readFloat(p);

    // Ship
    p = findKey(buf, "posX"); if (p) ship.position.x = readFloat(p);
    p = findKey(buf, "posY"); if (p) ship.position.y = readFloat(p);
    p = findKey(buf, "posZ"); if (p) ship.position.z = readFloat(p);
    p = findKey(buf, "velX"); if (p) ship.velocity.x = readFloat(p);
    p = findKey(buf, "velY"); if (p) ship.velocity.y = readFloat(p);
    p = findKey(buf, "velZ"); if (p) ship.velocity.z = readFloat(p);
    p = findKey(buf, "hp"); if (p) ship.hp = readFloat(p);
    p = findKey(buf, "warpFuel"); if (p) ship.warpFuel = readFloat(p);
    p = findKey(buf, "maxHpBonus"); if (p) ship.maxHpBonus = readFloat(p);
    p = findKey(buf, "hasShield"); if (p) ship.hasShield = readBool(p);
    p = findKey(buf, "shieldEnabled"); if (p) ship.shieldEnabled = readBool(p);
    p = findKey(buf, "shield"); if (p) ship.shield = readFloat(p);
    p = findKey(buf, "oreScannerInstalled"); if (p) ship.oreScannerInstalled = readBool(p);
    p = findKey(buf, "oreScanner"); if (p) ship.oreScanner = readBool(p);
    p = findKey(buf, "missiles"); if (p) ship.missiles = readInt(p);
    p = findKey(buf, "qw"); if (p) ship.orientation.w = readFloat(p);
    p = findKey(buf, "qx"); if (p) ship.orientation.x = readFloat(p);
    p = findKey(buf, "qy"); if (p) ship.orientation.y = readFloat(p);
    p = findKey(buf, "qz"); if (p) ship.orientation.z = readFloat(p);

    p = findKey(buf, "orbitLocked"); if (p) ship.orbitLocked = readBool(p);
    p = findKey(buf, "orbitTargetIdx"); if (p) ship.orbitTargetIdx = readInt(p);
    p = findKey(buf, "docked"); if (p) ship.docked = readBool(p);
    p = findKey(buf, "dockedStationIdx"); if (p) ship.dockedStationIdx = readInt(p);
    p = findKey(buf, "warping"); if (p) ship.warping = readBool(p);
    p = findKey(buf, "speed"); if (p) ship.speed = readFloat(p);

    ship.spawnPosition = ship.position;

    // Ores
    int oreArr[8] = {};
    readIntArray(buf, "ore", oreArr, ORE_COUNT);
    for (int i = 0; i < ORE_COUNT; i++) inv.ore[i] = oreArr[i];

    // Items
    int itemArr[16] = {}, countArr[16] = {};
    readIntArray(buf, "items", itemArr, ITEM_SLOT_COUNT);
    readIntArray(buf, "itemCounts", countArr, ITEM_SLOT_COUNT);
    for (int i = 0; i < ITEM_SLOT_COUNT; i++) {
        inv.items[i] = (ItemType)itemArr[i];
        inv.itemCounts[i] = countArr[i];
    }

    // Restore planet orbit angles
    if (starSys) {
        const char* pa = findKey(buf, "planetAngles");
        if (pa && *pa == '[') {
            pa++;
            for (size_t i = 0; i < starSys->planets.size(); i++) {
                starSys->planets[i].orbitAngle = SaveParser::readFloat(pa);
            }
        }

        const char* ma = findKey(buf, "moonAngles");
        if (ma && *ma == '[') {
            ma++;
            for (auto& planet : starSys->planets) {
                for (auto& moon : planet.moons) {
                    moon.orbitAngle = SaveParser::readFloat(ma);
                }
            }
        }
    }

    delete[] buf;
    printf("[LOAD] Game loaded from %s\n", filename);
    return true;
}

inline bool saveExists() {
    FILE* f = fopen(SAVE_FILE, "r");
    if (f) { fclose(f); return true; }
    return false;
}
