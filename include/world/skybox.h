#pragma once
// Skybox -- cubemap from 6 face images
// Structure: baseDir/colorFolder/setFolder/face.png
// Picks random color, then random set within that color

#include <GL/gl.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <dirent.h>
#include <algorithm>

// Per-face UV transform: flip_u, flip_v, rotate (0/90/180/270)
struct FaceUV {
    bool flipU = false;
    bool flipV = false;
    int rotate = 0; // degrees: 0, 90, 180, 270

    // Get transformed UV coordinates for corners
    // Input: standard quad corners (0,0), (1,0), (1,1), (0,1)
    void transform(float inU, float inV, float& outU, float& outV) const {
        float u = inU, v = inV;
        if (flipU) u = 1.0f - u;
        if (flipV) v = 1.0f - v;
        // Rotate around center
        if (rotate == 90) { float t = u; u = v; v = 1.0f - t; }
        else if (rotate == 180) { u = 1.0f - u; v = 1.0f - v; }
        else if (rotate == 270) { float t = u; u = 1.0f - v; v = t; }
        outU = u; outV = v;
    }
};

struct SkyboxSet {
    std::string color;   // e.g. "red"
    std::string setName; // e.g. "set2"
    std::string faces[6]; // front, back, left, right, top, bottom (full paths)
    FaceUV faceUV[6];    // per-face UV config
};

struct Skybox {
    GLuint textures[6] = {};
    FaceUV faceUV[6];  // active set's UV config
    bool loaded = false;
    int loadedIdx = -1; // which set is currently loaded
    std::vector<SkyboxSet> sets;

    // Match filename to face index: 0=front,1=back,2=left,3=right,4=top,5=bottom
    int matchFace(const std::string& name) {
        std::string low = name;
        std::transform(low.begin(), low.end(), low.begin(), ::tolower);
        auto dot = low.rfind('.');
        if (dot != std::string::npos) low = low.substr(0, dot);

        if (low.find("front") != std::string::npos || low.find("_ft") != std::string::npos) return 0;
        if (low.find("back")  != std::string::npos || low.find("_bk") != std::string::npos) return 1;
        if (low.find("left")  != std::string::npos || low.find("_lf") != std::string::npos) return 2;
        if (low.find("right") != std::string::npos || low.find("_rt") != std::string::npos) return 3;
        if (low.find("top")   != std::string::npos || low.find("_up") != std::string::npos) return 4;
        if (low.find("bot")   != std::string::npos || low.find("_dn") != std::string::npos
         || low.find("down")  != std::string::npos) return 5;
        return -1;
    }

    bool isImageFile(const std::string& name) {
        auto dot = name.rfind('.');
        if (dot == std::string::npos) return false;
        std::string ext = name.substr(dot + 1);
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        return (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp");
    }

    bool isDir(const std::string& path) {
        DIR* d = opendir(path.c_str());
        if (!d) return false;
        closedir(d);
        return true;
    }

    // Parse skybox.json for UV config
    // Format: { "top": {"flip_v": true}, "bottom": {"rotate": 90}, "front": {"flip_u": true} }
    void parseConfig(const std::string& path, SkyboxSet& set) {
        FILE* f = fopen(path.c_str(), "r");
        if (!f) return;
        char buf[2048];
        size_t len = fread(buf, 1, sizeof(buf)-1, f);
        fclose(f);
        buf[len] = 0;

        // Minimal JSON parser for our simple format
        const char* faceNames[] = {"front", "back", "left", "right", "top", "bottom"};
        for (int i = 0; i < 6; i++) {
            const char* pos = strstr(buf, faceNames[i]);
            if (!pos) continue;
            // Find the block after this face name
            const char* brace = strchr(pos, '{');
            if (!brace) continue;
            const char* end = strchr(brace, '}');
            if (!end) continue;

            std::string block(brace, end - brace + 1);

            if (block.find("\"flip_u\"") != std::string::npos) {
                if (block.find("true", block.find("\"flip_u\"")) != std::string::npos)
                    set.faceUV[i].flipU = true;
            }
            if (block.find("\"flip_v\"") != std::string::npos) {
                if (block.find("true", block.find("\"flip_v\"")) != std::string::npos)
                    set.faceUV[i].flipV = true;
            }
            if (block.find("\"rotate\"") != std::string::npos) {
                size_t rp = block.find("\"rotate\"") + 9;
                // skip to digits
                while (rp < block.size() && !isdigit(block[rp]) && block[rp] != '-') rp++;
                if (rp < block.size()) set.faceUV[i].rotate = atoi(block.c_str() + rp);
            }
        }
        printf("[SKYBOX] Loaded config: %s\n", path.c_str());
    }

    // Try to load 6 faces from a folder
    bool tryFolder(const std::string& dir, SkyboxSet& set) {
        DIR* d = opendir(dir.c_str());
        if (!d) return false;
        int found = 0;
        struct dirent* ent;
        while ((ent = readdir(d)) != nullptr) {
            std::string fn = ent->d_name;
            if (fn[0] == '.' || !isImageFile(fn)) continue;
            int face = matchFace(fn);
            if (face >= 0 && set.faces[face].empty()) {
                set.faces[face] = dir + "/" + fn;
                found++;
            }
        }
        closedir(d);

        if (found == 6) {
            // Check for skybox.json config
            std::string cfgPath = dir + "/skybox.json";
            parseConfig(cfgPath, set);
        }

        return (found == 6);
    }

    // Scan: baseDir / colorFolders / setFolders / faces
    void scanAll(const std::string& baseDir) {
        DIR* bd = opendir(baseDir.c_str());
        if (!bd) { fprintf(stderr, "[SKYBOX] Cannot open %s\n", baseDir.c_str()); return; }

        struct dirent* colorEnt;
        while ((colorEnt = readdir(bd)) != nullptr) {
            if (colorEnt->d_name[0] == '.') continue;
            std::string colorPath = baseDir + "/" + colorEnt->d_name;
            if (!isDir(colorPath)) continue;

            // Scan set folders inside this color
            DIR* cd = opendir(colorPath.c_str());
            if (!cd) continue;
            struct dirent* setEnt;
            while ((setEnt = readdir(cd)) != nullptr) {
                if (setEnt->d_name[0] == '.') continue;
                std::string setPath = colorPath + "/" + setEnt->d_name;
                if (!isDir(setPath)) continue;

                SkyboxSet set;
                set.color = colorEnt->d_name;
                set.setName = setEnt->d_name;
                if (tryFolder(setPath, set)) {
                    sets.push_back(set);
                }
            }
            closedir(cd);
        }
        closedir(bd);

        printf("[SKYBOX] Found %d skybox sets:\n", (int)sets.size());
        for (int i = 0; i < (int)sets.size(); i++) {
            printf("[SKYBOX]   %d: %s/%s\n", i + 1, sets[i].color.c_str(), sets[i].setName.c_str());
        }
    }

    GLuint loadFace(const char* path) {
        SDL_Surface* surf = IMG_Load(path);
        if (!surf) {
            fprintf(stderr, "[SKYBOX] Failed to load %s: %s\n", path, IMG_GetError());
            return 0;
        }
        SDL_Surface* rgb = SDL_ConvertSurfaceFormat(surf, SDL_PIXELFORMAT_RGB24, 0);
        SDL_FreeSurface(surf);
        if (!rgb) return 0;

        GLuint tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, rgb->w, rgb->h, 0,
                     GL_RGB, GL_UNSIGNED_BYTE, rgb->pixels);
        SDL_FreeSurface(rgb);
        return tex;
    }

    bool loadSet(int idx) {
        if (idx < 0 || idx >= (int)sets.size()) return false;
        if (loaded) { glDeleteTextures(6, textures); loaded = false; }

        auto& s = sets[idx];
        for (int i = 0; i < 6; i++) {
            textures[i] = loadFace(s.faces[i].c_str());
            faceUV[i] = s.faceUV[i];
        }
        loaded = (textures[0] && textures[1] && textures[2] &&
                  textures[3] && textures[4] && textures[5]);
        if (loaded) {
            loadedIdx = idx;
            printf("[SKYBOX] Loaded: %s/%s (idx %d)\n", s.color.c_str(), s.setName.c_str(), idx);
        } else {
            fprintf(stderr, "[SKYBOX] Failed: %s/%s\n", s.color.c_str(), s.setName.c_str());
        }
        return loaded;
    }

    bool loadRandom() {
        if (sets.empty()) return false;
        return loadSet(rand() % (int)sets.size());
    }

    // Helper: emit a textured quad with UV transform applied
    void drawFace(int faceIdx, float v0x, float v0y, float v0z,
                  float v1x, float v1y, float v1z,
                  float v2x, float v2y, float v2z,
                  float v3x, float v3y, float v3z) {
        // Default UVs: (0,1), (1,1), (1,0), (0,0) — bottom-left CW
        float u0, v0u, u1, v1u, u2, v2u, u3, v3u;
        faceUV[faceIdx].transform(0, 1, u0, v0u);
        faceUV[faceIdx].transform(1, 1, u1, v1u);
        faceUV[faceIdx].transform(1, 0, u2, v2u);
        faceUV[faceIdx].transform(0, 0, u3, v3u);

        glBindTexture(GL_TEXTURE_2D, textures[faceIdx]);
        glBegin(GL_QUADS);
        glTexCoord2f(u0, v0u); glVertex3f(v0x, v0y, v0z);
        glTexCoord2f(u1, v1u); glVertex3f(v1x, v1y, v1z);
        glTexCoord2f(u2, v2u); glVertex3f(v2x, v2y, v2z);
        glTexCoord2f(u3, v3u); glVertex3f(v3x, v3y, v3z);
        glEnd();
    }

    void draw() {
        if (!loaded) return;
        float s = 45000.0f;

        glDisable(GL_LIGHTING);
        glDepthMask(GL_FALSE);
        glEnable(GL_TEXTURE_2D);
        glColor4f(1, 1, 1, 1);

        // Front (-Z)
        drawFace(0, -s,-s,-s,  s,-s,-s,  s,s,-s,  -s,s,-s);
        // Back (+Z)
        drawFace(1, s,-s,s,  -s,-s,s,  -s,s,s,  s,s,s);
        // Left (-X)
        drawFace(2, -s,-s,s,  -s,-s,-s,  -s,s,-s,  -s,s,s);
        // Right (+X)
        drawFace(3, s,-s,-s,  s,-s,s,  s,s,s,  s,s,-s);
        // Top (+Y)
        drawFace(4, -s,s,-s,  s,s,-s,  s,s,s,  -s,s,s);
        // Bottom (-Y)
        drawFace(5, -s,-s,s,  s,-s,s,  s,-s,-s,  -s,-s,-s);

        glDisable(GL_TEXTURE_2D);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    }

    void cleanup() {
        if (loaded) {
            glDeleteTextures(6, textures);
            loaded = false;
        }
    }
};
