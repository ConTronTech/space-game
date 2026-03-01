#pragma once
// OBJ + MTL loader -- vertices, normals, faces, material colors
// Supports: v, vn, vt, f (all formats), mtllib, usemtl, Kd

#include <GL/gl.h>
#include <vector>
#include <string>
#include <unordered_map>
#include <cstdio>
#include <cstring>
#include <cmath>
#include "../core/math_utils.h"

struct ObjMaterial {
    char name[64];
    float r, g, b;    // diffuse color (Kd)
    float a;           // alpha (d)
    float specR, specG, specB; // specular (Ks)
    float shininess;   // Ns
};

struct ObjVertex {
    float x, y, z;
    float nx, ny, nz;
    float r, g, b, a; // material color + alpha
};

// HUD screen quad extracted from @HUD- tagged materials
struct HudScreen {
    char tag[64];          // e.g. "INFO", "SYSTEMS", "RADAR" (without @HUD- prefix)
    Vec3 corners[4];       // quad corners in model space
    Vec3 normal;           // face normal
    Vec3 center;           // quad center
    float width, height;   // approximate screen dimensions

    void compute() {
        center = (corners[0] + corners[1] + corners[2] + corners[3]) * 0.25f;
        Vec3 e1 = corners[1] - corners[0];
        Vec3 e2 = corners[3] - corners[0];
        normal = Vec3(e1.y*e2.z - e1.z*e2.y, e1.z*e2.x - e1.x*e2.z, e1.x*e2.y - e1.y*e2.x);
        float len = normal.length();
        if (len > 0.0001f) { normal.x /= len; normal.y /= len; normal.z /= len; }
        // Width = average of top and bottom edges, height = average of left and right
        width = ((corners[1] - corners[0]).length() + (corners[2] - corners[3]).length()) * 0.5f;
        height = ((corners[3] - corners[0]).length() + (corners[2] - corners[1]).length()) * 0.5f;
    }
};

struct ObjMesh {
    std::vector<ObjVertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<ObjMaterial> materials;
    std::vector<HudScreen> hudScreens;  // extracted @HUD- tagged quads
    int triCount = 0;

    // Bounding info
    Vec3 boundsMin, boundsMax;
    float boundRadius = 0;

    void loadMTL(const char* filepath) {
        FILE* f = fopen(filepath, "r");
        if (!f) {
            printf("[OBJ] MTL not found: %s\n", filepath);
            return;
        }

        ObjMaterial* current = nullptr;
        char line[512];

        while (fgets(line, sizeof(line), f)) {
            if (strncmp(line, "newmtl ", 7) == 0) {
                ObjMaterial mat = {};
                mat.r = 0.8f; mat.g = 0.8f; mat.b = 0.8f;
                mat.a = 1.0f;
                mat.specR = 0.5f; mat.specG = 0.5f; mat.specB = 0.5f;
                mat.shininess = 32.0f;
                char name[64];
                sscanf(line + 7, "%63s", name);
                strncpy(mat.name, name, 63);
                materials.push_back(mat);
                current = &materials.back();
            } else if (current && strncmp(line, "Kd ", 3) == 0) {
                sscanf(line + 3, "%f %f %f", &current->r, &current->g, &current->b);
            } else if (current && strncmp(line, "Ks ", 3) == 0) {
                sscanf(line + 3, "%f %f %f", &current->specR, &current->specG, &current->specB);
            } else if (current && strncmp(line, "Ns ", 3) == 0) {
                sscanf(line + 3, "%f", &current->shininess);
            } else if (current && strncmp(line, "d ", 2) == 0) {
                sscanf(line + 2, "%f", &current->a);
            }
        }
        fclose(f);
        printf("[OBJ] Loaded MTL: %d materials\n", (int)materials.size());
        for (const auto& m : materials) {
            printf("[OBJ]   %s: Kd(%.3f, %.3f, %.3f)\n", m.name, m.r, m.g, m.b);
        }
    }

    ObjMaterial* findMaterial(const char* name) {
        for (auto& m : materials) {
            if (strcmp(m.name, name) == 0) return &m;
        }
        return nullptr;
    }

    bool load(const char* filepath) {
        FILE* f = fopen(filepath, "r");
        if (!f) {
            printf("[OBJ] Failed to open: %s\n", filepath);
            return false;
        }

        std::vector<float> positions; // x,y,z triples
        std::vector<float> normals;   // nx,ny,nz triples

        vertices.clear();
        indices.clear();

        // Derive directory from filepath for MTL loading
        char dir[256] = "";
        const char* lastSlash = strrchr(filepath, '/');
        if (lastSlash) {
            int dirLen = (int)(lastSlash - filepath + 1);
            strncpy(dir, filepath, dirLen);
            dir[dirLen] = 0;
        }

        float curR = 0.8f, curG = 0.8f, curB = 0.8f, curA = 1.0f; // current material color
        bool hasNormals = false;
        bool isHudMaterial = false;
        char hudTag[64] = "";

        char line[512];
        while (fgets(line, sizeof(line), f)) {
            if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;

            if (strncmp(line, "mtllib ", 7) == 0) {
                char mtlFile[256];
                sscanf(line + 7, "%255s", mtlFile);
                char mtlPath[512];
                snprintf(mtlPath, sizeof(mtlPath), "%s%s", dir, mtlFile);
                loadMTL(mtlPath);
            } else if (strncmp(line, "usemtl ", 7) == 0) {
                char matName[64];
                sscanf(line + 7, "%63s", matName);
                // Check for @HUD- tagged material
                if (strncmp(matName, "@HUD-", 5) == 0) {
                    isHudMaterial = true;
                    strncpy(hudTag, matName + 5, 63);
                    hudTag[63] = 0;
                } else {
                    isHudMaterial = false;
                    hudTag[0] = 0;
                }
                ObjMaterial* mat = findMaterial(matName);
                if (mat) {
                    curR = mat->r; curG = mat->g; curB = mat->b; curA = mat->a;
                    // Canopy gets semi-transparent
                    if (strcmp(matName, "CANOPY") == 0) curA = 0.3f;
                }
            } else if (line[0] == 'v' && line[1] == ' ') {
                float x, y, z;
                if (sscanf(line + 2, "%f %f %f", &x, &y, &z) == 3) {
                    positions.push_back(x);
                    positions.push_back(y);
                    positions.push_back(z);
                }
            } else if (line[0] == 'v' && line[1] == 'n') {
                float nx, ny, nz;
                if (sscanf(line + 3, "%f %f %f", &nx, &ny, &nz) == 3) {
                    normals.push_back(nx);
                    normals.push_back(ny);
                    normals.push_back(nz);
                    hasNormals = true;
                }
            } else if (line[0] == 'f' && line[1] == ' ') {
                int vi[4] = {0}, ni[4] = {0}, ti[4] = {0};
                int vertCount = 0;

                char* token = strtok(line + 2, " \t\n\r");
                while (token && vertCount < 4) {
                    vi[vertCount] = 0; ni[vertCount] = 0; ti[vertCount] = 0;

                    if (strchr(token, '/')) {
                        if (strstr(token, "//")) {
                            sscanf(token, "%d//%d", &vi[vertCount], &ni[vertCount]);
                        } else {
                            int matched = sscanf(token, "%d/%d/%d", &vi[vertCount], &ti[vertCount], &ni[vertCount]);
                            if (matched == 2) ni[vertCount] = 0;
                        }
                    } else {
                        sscanf(token, "%d", &vi[vertCount]);
                    }
                    vertCount++;
                    token = strtok(nullptr, " \t\n\r");
                }

                auto makeVert = [&](int vIdx, int nIdx) -> unsigned int {
                    ObjVertex vert = {};
                    int posCount = (int)positions.size() / 3;
                    int normCount = (int)normals.size() / 3;

                    if (vIdx < 0) vIdx = posCount + vIdx + 1;
                    if (nIdx < 0) nIdx = normCount + nIdx + 1;

                    if (vIdx >= 1 && vIdx <= posCount) {
                        vert.x = positions[(vIdx - 1) * 3 + 0];
                        vert.y = positions[(vIdx - 1) * 3 + 1];
                        vert.z = positions[(vIdx - 1) * 3 + 2];
                    }
                    if (nIdx >= 1 && nIdx <= normCount) {
                        vert.nx = normals[(nIdx - 1) * 3 + 0];
                        vert.ny = normals[(nIdx - 1) * 3 + 1];
                        vert.nz = normals[(nIdx - 1) * 3 + 2];
                    }
                    vert.r = curR; vert.g = curG; vert.b = curB; vert.a = curA;

                    unsigned int idx = (unsigned int)vertices.size();
                    vertices.push_back(vert);
                    return idx;
                };

                // Extract @HUD- faces as screen quads instead of mesh geometry
                if (isHudMaterial && vertCount == 4) {
                    HudScreen screen = {};
                    strncpy(screen.tag, hudTag, 63);
                    int posCount = (int)positions.size() / 3;
                    for (int q = 0; q < 4; q++) {
                        int idx = vi[q];
                        if (idx < 0) idx = posCount + idx + 1;
                        if (idx >= 1 && idx <= posCount) {
                            screen.corners[q].x = positions[(idx-1)*3+0];
                            screen.corners[q].y = positions[(idx-1)*3+1];
                            screen.corners[q].z = positions[(idx-1)*3+2];
                        }
                    }
                    screen.compute();
                    hudScreens.push_back(screen);
                    printf("[OBJ] HUD screen '%s': center(%.3f,%.3f,%.3f) %.2fx%.2f\n",
                           screen.tag, screen.center.x, screen.center.y, screen.center.z,
                           screen.width, screen.height);
                } else if (!isHudMaterial) {
                    if (vertCount >= 3) {
                        unsigned int a = makeVert(vi[0], ni[0]);
                        unsigned int b = makeVert(vi[1], ni[1]);
                        unsigned int c = makeVert(vi[2], ni[2]);
                        indices.push_back(a);
                        indices.push_back(b);
                        indices.push_back(c);
                    }
                    if (vertCount == 4) {
                        unsigned int a = makeVert(vi[0], ni[0]);
                        unsigned int c = makeVert(vi[2], ni[2]);
                        unsigned int d = makeVert(vi[3], ni[3]);
                        indices.push_back(a);
                        indices.push_back(c);
                        indices.push_back(d);
                    }
                }
            }
        }

        fclose(f);
        triCount = (int)indices.size() / 3;

        if (!hasNormals) computeNormals();
        computeBounds();

        printf("[OBJ] Loaded %s: %d verts, %d tris, bounds=(%.1f,%.1f,%.1f)-(%.1f,%.1f,%.1f) r=%.1f\n",
               filepath, (int)vertices.size(), triCount,
               boundsMin.x, boundsMin.y, boundsMin.z,
               boundsMax.x, boundsMax.y, boundsMax.z, boundRadius);
        return true;
    }

    void computeNormals() {
        for (auto& v : vertices) { v.nx = 0; v.ny = 0; v.nz = 0; }
        for (size_t i = 0; i < indices.size(); i += 3) {
            auto& a = vertices[indices[i]];
            auto& b = vertices[indices[i+1]];
            auto& c = vertices[indices[i+2]];
            float e1x = b.x-a.x, e1y = b.y-a.y, e1z = b.z-a.z;
            float e2x = c.x-a.x, e2y = c.y-a.y, e2z = c.z-a.z;
            float nx = e1y*e2z - e1z*e2y;
            float ny = e1z*e2x - e1x*e2z;
            float nz = e1x*e2y - e1y*e2x;
            a.nx += nx; a.ny += ny; a.nz += nz;
            b.nx += nx; b.ny += ny; b.nz += nz;
            c.nx += nx; c.ny += ny; c.nz += nz;
        }
        for (auto& v : vertices) {
            float len = sqrtf(v.nx*v.nx + v.ny*v.ny + v.nz*v.nz);
            if (len > 0.0001f) { v.nx /= len; v.ny /= len; v.nz /= len; }
        }
    }

    void computeBounds() {
        if (vertices.empty()) return;
        boundsMin = Vec3(vertices[0].x, vertices[0].y, vertices[0].z);
        boundsMax = boundsMin;
        for (const auto& v : vertices) {
            if (v.x < boundsMin.x) boundsMin.x = v.x;
            if (v.y < boundsMin.y) boundsMin.y = v.y;
            if (v.z < boundsMin.z) boundsMin.z = v.z;
            if (v.x > boundsMax.x) boundsMax.x = v.x;
            if (v.y > boundsMax.y) boundsMax.y = v.y;
            if (v.z > boundsMax.z) boundsMax.z = v.z;
        }
        Vec3 center = (boundsMin + boundsMax) * 0.5f;
        boundRadius = 0;
        for (const auto& v : vertices) {
            float d = (Vec3(v.x, v.y, v.z) - center).length();
            if (d > boundRadius) boundRadius = d;
        }
    }

    void scale(float s) {
        for (auto& v : vertices) { v.x *= s; v.y *= s; v.z *= s; }
        computeBounds();
    }

    void center() {
        Vec3 mid = (boundsMin + boundsMax) * 0.5f;
        for (auto& v : vertices) { v.x -= mid.x; v.y -= mid.y; v.z -= mid.z; }
        computeBounds();
    }

    void draw() const {
        if (indices.empty()) return;

        // First pass: opaque faces
        glBegin(GL_TRIANGLES);
        for (size_t i = 0; i < indices.size(); i += 3) {
            const auto& v0 = vertices[indices[i]];
            if (v0.a < 0.99f) continue; // skip transparent
            for (int j = 0; j < 3; j++) {
                const auto& v = vertices[indices[i + j]];
                glColor4f(v.r, v.g, v.b, v.a);
                glNormal3f(v.nx, v.ny, v.nz);
                glVertex3f(v.x, v.y, v.z);
            }
        }
        glEnd();

        // Second pass: transparent faces (blended)
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glBegin(GL_TRIANGLES);
        for (size_t i = 0; i < indices.size(); i += 3) {
            const auto& v0 = vertices[indices[i]];
            if (v0.a >= 0.99f) continue; // skip opaque
            for (int j = 0; j < 3; j++) {
                const auto& v = vertices[indices[i + j]];
                glColor4f(v.r, v.g, v.b, v.a);
                glNormal3f(v.nx, v.ny, v.nz);
                glVertex3f(v.x, v.y, v.z);
            }
        }
        glEnd();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void drawLit() const {
        if (indices.empty()) return;
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_LIGHT1);
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        draw();
        glDisable(GL_COLOR_MATERIAL);
    }
};
