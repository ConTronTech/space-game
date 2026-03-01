#pragma once
// Ship loader -- scans ship folders, parses ship.json, loads selected ship OBJ
// Each ship is a subfolder under assets/models/ship/ with a ship.json + OBJ/MTL

#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
#include <dirent.h>
#include "../core/obj_loader.h"

struct ShipConfig {
    char name[64];
    char folder[256];    // full path to ship folder
    char modelFile[128]; // OBJ filename
    bool showDefaultUI;
    bool hasScreens;
};

struct ShipRegistry {
    std::vector<ShipConfig> ships;
    int activeShip = -1;

    void scan(const char* baseDir = "assets/models/ship/") {
        ships.clear();
        DIR* dir = opendir(baseDir);
        if (!dir) {
            printf("[ShipRegistry] Cannot open %s\n", baseDir);
            return;
        }

        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            if (entry->d_name[0] == '.') continue;

            char shipDir[512];
            snprintf(shipDir, 512, "%s%s/", baseDir, entry->d_name);

            // Check for ship.json
            char jsonPath[512];
            snprintf(jsonPath, 512, "%sship.json", shipDir);
            FILE* jf = fopen(jsonPath, "r");
            if (!jf) continue;

            char jbuf[4096];
            size_t jlen = fread(jbuf, 1, sizeof(jbuf) - 1, jf);
            jbuf[jlen] = 0;
            fclose(jf);

            ShipConfig cfg = {};
            strncpy(cfg.folder, shipDir, 255);
            cfg.showDefaultUI = true;
            cfg.hasScreens = false;

            // Parse "name"
            parseString(jbuf, "name", cfg.name, 63, entry->d_name);

            // Parse "model"
            parseString(jbuf, "model", cfg.modelFile, 127, "ship.obj");

            // Parse "showDefaultUI"
            char* uiStr = strstr(jbuf, "\"showDefaultUI\"");
            if (uiStr) {
                cfg.showDefaultUI = (strstr(uiStr, "false") == nullptr) ||
                                    (strstr(uiStr, "false") > strstr(uiStr, "true") && strstr(uiStr, "true"));
                // Simpler: just check for false
                char* val = uiStr + 15;
                while (*val && (*val == ' ' || *val == ':' || *val == '\t')) val++;
                cfg.showDefaultUI = (strncmp(val, "false", 5) != 0);
            }

            // Check for screens
            cfg.hasScreens = (strstr(jbuf, "@HUD-") != nullptr);

            ships.push_back(cfg);
            printf("[ShipRegistry] Found: %s (%s%s) defaultUI=%s screens=%s\n",
                   cfg.name, cfg.folder, cfg.modelFile,
                   cfg.showDefaultUI ? "yes" : "no",
                   cfg.hasScreens ? "yes" : "no");
        }
        closedir(dir);
        printf("[ShipRegistry] %d ships found\n", (int)ships.size());
    }

    // Load a specific ship by index into the given mesh
    bool load(int index, ObjMesh& mesh, bool& outShowDefaultUI) {
        if (index < 0 || index >= (int)ships.size()) return false;

        const ShipConfig& cfg = ships[index];
        char objPath[512];
        snprintf(objPath, 512, "%s%s", cfg.folder, cfg.modelFile);

        if (!mesh.load(objPath)) return false;

        outShowDefaultUI = cfg.showDefaultUI;
        activeShip = index;
        printf("[ShipRegistry] Loaded ship '%s' from %s\n", cfg.name, objPath);
        return true;
    }

    // Find ship by name, returns index or -1
    int find(const char* name) const {
        for (int i = 0; i < (int)ships.size(); i++) {
            if (strcasecmp(ships[i].name, name) == 0) return i;
        }
        return -1;
    }

    const ShipConfig* active() const {
        if (activeShip >= 0 && activeShip < (int)ships.size())
            return &ships[activeShip];
        return nullptr;
    }

private:
    static void parseString(const char* json, const char* key, char* out, int maxLen, const char* fallback) {
        char search[128];
        snprintf(search, 128, "\"%s\"", key);
        const char* found = strstr(json, search);
        if (found) {
            const char* q1 = strchr(found + strlen(search), '"');
            if (q1) {
                const char* q2 = strchr(q1 + 1, '"');
                if (q2) {
                    int len = (int)(q2 - q1 - 1);
                    if (len > 0 && len <= maxLen) {
                        strncpy(out, q1 + 1, len);
                        out[len] = 0;
                        return;
                    }
                }
            }
        }
        strncpy(out, fallback, maxLen);
        out[maxLen] = 0;
    }
};
