#pragma once
// Procedural planet/moon mesh — icosphere with UV mapping + terrain displacement
// Each body gets a unique mesh based on its seed

#include <GL/gl.h>
#include <vector>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include "../core/math_utils.h"

// ============ VERTEX ============
struct PlanetVertex {
    float x, y, z;       // position (displaced)
    float nx, ny, nz;    // normal
    float u, v;           // UV coordinates
    float ox, oy, oz;    // original unit sphere position
    float cr, cg, cb;    // precomputed terrain color
};

// ============ SIMPLE NOISE ============
// Hash-based noise for terrain generation — no external deps
inline float hashNoise(float x, float y, float z, unsigned int seed) {
    // Simple 3D hash noise
    auto hash = [](int x, int y, int z, unsigned int s) -> float {
        unsigned int h = s;
        h ^= (unsigned int)(x * 374761393);
        h ^= (unsigned int)(y * 668265263);
        h ^= (unsigned int)(z * 1274126177);
        h = (h ^ (h >> 13)) * 1274126177;
        h = h ^ (h >> 16);
        return (float)(h & 0x7FFFFFFF) / (float)0x7FFFFFFF;
    };

    int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
    float fx = x - ix, fy = y - iy, fz = z - iz;

    // Smoothstep
    float sx = fx * fx * (3.0f - 2.0f * fx);
    float sy = fy * fy * (3.0f - 2.0f * fy);
    float sz = fz * fz * (3.0f - 2.0f * fz);

    // Trilinear interpolation of hash values
    float c000 = hash(ix, iy, iz, seed);
    float c100 = hash(ix+1, iy, iz, seed);
    float c010 = hash(ix, iy+1, iz, seed);
    float c110 = hash(ix+1, iy+1, iz, seed);
    float c001 = hash(ix, iy, iz+1, seed);
    float c101 = hash(ix+1, iy, iz+1, seed);
    float c011 = hash(ix, iy+1, iz+1, seed);
    float c111 = hash(ix+1, iy+1, iz+1, seed);

    float c00 = c000 + sx * (c100 - c000);
    float c10 = c010 + sx * (c110 - c010);
    float c01 = c001 + sx * (c101 - c001);
    float c11 = c011 + sx * (c111 - c011);

    float c0 = c00 + sy * (c10 - c00);
    float c1 = c01 + sy * (c11 - c01);

    return c0 + sz * (c1 - c0);
}

// Fractal brownian motion (layered noise)
inline float fbm(float x, float y, float z, unsigned int seed, int octaves = 5) {
    float value = 0, amplitude = 1.0f, frequency = 1.0f, maxVal = 0;
    for (int i = 0; i < octaves; i++) {
        value += amplitude * hashNoise(x * frequency, y * frequency, z * frequency, seed + i * 31);
        maxVal += amplitude;
        amplitude *= 0.5f;
        frequency *= 2.0f;
    }
    return value / maxVal; // normalized 0..1
}

// ============ PLANET TERRAIN TYPES ============
enum PlanetTerrainType {
    TERRAIN_ROCKY,      // high displacement, sharp features
    TERRAIN_OCEANIC,    // low areas flat (water), high areas = continents
    TERRAIN_ICY,        // moderate displacement, white-blue coloring
    TERRAIN_VOLCANIC,   // extreme peaks, dark with red cracks
    TERRAIN_GAS_GIANT,  // near-zero displacement, banded colors
    TERRAIN_BARREN,     // moderate, grey/brown, cratered
    TERRAIN_COUNT
};

// ============ SINGLE LOD MESH ============
struct LODMesh {
    std::vector<PlanetVertex> vertices;
    std::vector<unsigned int> indices;
    int subdivisions = 0;
};

// ============ PLANET MESH (multi-LOD) ============
struct PlanetMesh {
    static constexpr int LOD_LEVELS = 4; // low, mid, high, ultra detail
    LODMesh lods[LOD_LEVELS];
    int currentLOD = 1; // default mid

    // Shared across LODs
    std::vector<PlanetVertex> vertices; // active LOD vertices (for draw)
    std::vector<unsigned int> indices;  // active LOD indices
    GLuint vbo = 0, ibo = 0;
    bool uploaded = false;
    int subdivisions = 0;
    float baseRadius = 1.0f;
    float displacementScale = 0.0f;
    PlanetTerrainType terrainType = TERRAIN_ROCKY;
    unsigned int terrainSeed = 0;

    // Multi-biome color palette
    struct BiomeColors {
        // Water/low
        float waterR, waterG, waterB;
        // Beach/shore
        float shoreR, shoreG, shoreB;
        // Lowland
        float lowR, lowG, lowB;
        // Highland
        float highR, highG, highB;
        // Mountain/peak
        float peakR, peakG, peakB;
        // Polar ice caps
        float polarR, polarG, polarB;
    } colors;

    void generate(float radius, unsigned int seed, int subdivs, PlanetTerrainType type) {
        baseRadius = radius;
        subdivisions = subdivs;
        terrainType = type;
        terrainSeed = seed;

        // Set displacement based on terrain type
        switch (type) {
            case TERRAIN_ROCKY:     displacementScale = radius * 0.08f; break;
            case TERRAIN_OCEANIC:   displacementScale = radius * 0.04f; break;
            case TERRAIN_ICY:       displacementScale = radius * 0.03f; break;
            case TERRAIN_VOLCANIC:  displacementScale = radius * 0.10f; break;
            case TERRAIN_GAS_GIANT: displacementScale = radius * 0.005f; break;
            case TERRAIN_BARREN:    displacementScale = radius * 0.06f; break;
            default:                displacementScale = radius * 0.05f; break;
        }

        // Set biome color palettes
        // Slight random variation per planet
        srand(seed + 777);
        float rv = randf(-0.05f, 0.05f); // tiny color variation

        switch (type) {
            case TERRAIN_ROCKY:
                colors = {
                    0.35f+rv, 0.25f+rv, 0.15f,     // deep crevice
                    0.5f+rv,  0.4f+rv,  0.25f,      // sandy shore
                    0.55f+rv, 0.45f+rv, 0.3f,       // lowland dirt
                    0.65f+rv, 0.55f+rv, 0.4f,       // highland
                    0.8f,     0.75f,    0.65f,       // peaks
                    0.7f,     0.7f,     0.72f        // polar dust
                };
                break;
            case TERRAIN_OCEANIC:
                colors = {
                    0.05f,    0.15f+rv, 0.55f+rv,   // deep ocean
                    0.7f,     0.65f,    0.45f,       // beach/sand
                    0.2f+rv,  0.5f+rv,  0.15f+rv,   // grassland
                    0.35f+rv, 0.55f+rv, 0.2f+rv,    // forest
                    0.6f,     0.55f,    0.45f,       // mountain rock
                    0.85f,    0.9f,     0.95f        // polar ice
                };
                break;
            case TERRAIN_ICY:
                colors = {
                    0.4f+rv,  0.5f+rv,  0.65f,      // frozen ocean
                    0.6f+rv,  0.65f+rv, 0.7f,       // ice shore
                    0.7f+rv,  0.75f+rv, 0.8f,       // ice plain
                    0.8f,     0.85f,    0.9f,        // snow
                    0.95f,    0.95f,    1.0f,        // bright peaks
                    0.9f,     0.92f,    0.98f        // polar (all ice anyway)
                };
                break;
            case TERRAIN_VOLCANIC:
                colors = {
                    0.06f,    0.02f,    0.01f,       // deep basalt
                    0.12f+rv, 0.04f,    0.01f,       // cooled lava crust
                    0.2f+rv,  0.08f,    0.02f,       // dark rock
                    0.6f,     0.15f,    0.02f,       // hot rock
                    1.0f,     0.4f+rv,  0.05f,       // LAVA GLOW (bright orange-red)
                    0.1f,     0.05f,    0.03f        // ash polar
                };
                break;
            case TERRAIN_GAS_GIANT:
                colors = {
                    0.55f+rv, 0.4f+rv,  0.2f,       // band dark
                    0.65f+rv, 0.5f+rv,  0.3f,       // band mid
                    0.7f+rv,  0.55f+rv, 0.35f,      // band light
                    0.75f+rv, 0.6f+rv,  0.4f,       // storm
                    0.8f+rv,  0.65f+rv, 0.45f,      // bright band
                    0.6f+rv,  0.5f+rv,  0.35f       // polar band
                };
                break;
            case TERRAIN_BARREN:
                colors = {
                    0.22f+rv, 0.2f+rv,  0.18f,      // crater floor
                    0.3f+rv,  0.28f+rv, 0.24f,      // regolith
                    0.4f+rv,  0.38f+rv, 0.34f,      // plain
                    0.5f+rv,  0.48f+rv, 0.44f,      // ridge
                    0.6f,     0.58f,    0.52f,       // peak
                    0.45f,    0.43f,    0.4f         // polar dust
                };
                break;
            default: break;
        }

        // Generate 4 LOD levels: low, mid, high, ultra
        int lodSubdivs[LOD_LEVELS];
        lodSubdivs[0] = std::max(subdivs - 2, 2); // low (far)
        lodSubdivs[1] = std::max(subdivs - 1, 3); // mid
        lodSubdivs[2] = subdivs;                    // high
        lodSubdivs[3] = subdivs + 1;                // ultra (close approach)

        for (int lod = 0; lod < LOD_LEVELS; lod++) {
            generateIcosphere(lodSubdivs[lod]);
            applyDisplacement(seed);
            computeNormals();
            computeColors();

            lods[lod].vertices = vertices;
            lods[lod].indices = indices;
            lods[lod].subdivisions = lodSubdivs[lod];
        }

        // Default to mid LOD
        setLOD(1);
    }

    void setLOD(int level) {
        if (level < 0) level = 0;
        if (level >= LOD_LEVELS) level = LOD_LEVELS - 1;
        if (level == currentLOD && !vertices.empty()) return;
        currentLOD = level;
        vertices = lods[level].vertices;
        indices = lods[level].indices;
        subdivisions = lods[level].subdivisions;
    }

    // Pick LOD based on distance from camera
    void updateLOD(float distance) {
        float ratio = distance / baseRadius;
        int lod;
        if (ratio < 4.0f)       lod = 3; // ultra close: maximum detail
        else if (ratio < 10.0f) lod = 2; // close: high detail
        else if (ratio < 30.0f) lod = 1; // medium
        else                    lod = 0; // far: low detail
        setLOD(lod);
    }

    void generateIcosphere(int subdivs) {
        vertices.clear();
        indices.clear();

        // Base icosahedron
        const float t = 1.618033988749895f;
        const float len = sqrtf(1.0f + t * t);
        const float s = 1.0f / len;
        const float ts = t / len;

        // 12 base vertices (unit sphere)
        float baseV[][3] = {
            {-s, ts, 0}, {s, ts, 0}, {-s, -ts, 0}, {s, -ts, 0},
            {0, -s, ts}, {0, s, ts}, {0, -s, -ts}, {0, s, -ts},
            {ts, 0, -s}, {ts, 0, s}, {-ts, 0, -s}, {-ts, 0, s}
        };

        for (int i = 0; i < 12; i++) {
            PlanetVertex v;
            v.ox = baseV[i][0]; v.oy = baseV[i][1]; v.oz = baseV[i][2];
            v.x = v.ox; v.y = v.oy; v.z = v.oz;
            v.nx = v.ox; v.ny = v.oy; v.nz = v.oz;
            // Spherical UV
            v.u = 0.5f + atan2f(v.oz, v.ox) / (2.0f * (float)M_PI);
            v.v = 0.5f - asinf(v.oy) / (float)M_PI;
            vertices.push_back(v);
        }

        // 20 base faces
        unsigned int baseFaces[][3] = {
            {0,11,5}, {0,5,1}, {0,1,7}, {0,7,10}, {0,10,11},
            {1,5,9}, {5,11,4}, {11,10,2}, {10,7,6}, {7,1,8},
            {3,9,4}, {3,4,2}, {3,2,6}, {3,6,8}, {3,8,9},
            {4,9,5}, {2,4,11}, {6,2,10}, {8,6,7}, {9,8,1}
        };

        for (int i = 0; i < 20; i++) {
            indices.push_back(baseFaces[i][0]);
            indices.push_back(baseFaces[i][1]);
            indices.push_back(baseFaces[i][2]);
        }

        // Subdivide
        for (int s = 0; s < subdivs; s++) {
            subdivide();
        }
    }

    void subdivide() {
        std::unordered_map<uint64_t, unsigned int> midpointCache;
        std::vector<unsigned int> newIndices;

        auto getMidpoint = [&](unsigned int i1, unsigned int i2) -> unsigned int {
            uint64_t key = (i1 < i2) ? ((uint64_t)i1 << 32 | i2) : ((uint64_t)i2 << 32 | i1);
            auto it = midpointCache.find(key);
            if (it != midpointCache.end()) return it->second;

            const PlanetVertex& v1 = vertices[i1];
            const PlanetVertex& v2 = vertices[i2];

            PlanetVertex mid;
            mid.ox = (v1.ox + v2.ox) * 0.5f;
            mid.oy = (v1.oy + v2.oy) * 0.5f;
            mid.oz = (v1.oz + v2.oz) * 0.5f;

            // Project to unit sphere
            float len = sqrtf(mid.ox * mid.ox + mid.oy * mid.oy + mid.oz * mid.oz);
            mid.ox /= len; mid.oy /= len; mid.oz /= len;
            mid.x = mid.ox; mid.y = mid.oy; mid.z = mid.oz;
            mid.nx = mid.ox; mid.ny = mid.oy; mid.nz = mid.oz;

            // UV
            mid.u = 0.5f + atan2f(mid.oz, mid.ox) / (2.0f * (float)M_PI);
            mid.v = 0.5f - asinf(mid.oy) / (float)M_PI;

            unsigned int idx = (unsigned int)vertices.size();
            vertices.push_back(mid);
            midpointCache[key] = idx;
            return idx;
        };

        for (size_t i = 0; i < indices.size(); i += 3) {
            unsigned int i0 = indices[i], i1 = indices[i+1], i2 = indices[i+2];
            unsigned int m01 = getMidpoint(i0, i1);
            unsigned int m12 = getMidpoint(i1, i2);
            unsigned int m20 = getMidpoint(i2, i0);

            newIndices.push_back(i0);  newIndices.push_back(m01); newIndices.push_back(m20);
            newIndices.push_back(m01); newIndices.push_back(i1);  newIndices.push_back(m12);
            newIndices.push_back(m20); newIndices.push_back(m12); newIndices.push_back(i2);
            newIndices.push_back(m01); newIndices.push_back(m12); newIndices.push_back(m20);
        }

        indices = newIndices;
    }

    // Get processed height for a vertex (used by both displacement and coloring)
    float getProcessedHeight(float ox, float oy, float oz) const {
        float noiseScale = 3.0f;

        // Layer multiple noise frequencies for detail
        float h1 = fbm(ox * noiseScale, oy * noiseScale, oz * noiseScale, terrainSeed, 5);
        float h2 = fbm(ox * noiseScale * 2.7f + 100.0f, oy * noiseScale * 2.7f + 100.0f, oz * noiseScale * 2.7f + 100.0f, terrainSeed + 42, 3);
        float h3 = fbm(ox * noiseScale * 0.5f + 200.0f, oy * noiseScale * 0.5f + 200.0f, oz * noiseScale * 0.5f + 200.0f, terrainSeed + 99, 4);

        // Combine: large features + medium detail + fine detail
        float height = h3 * 0.5f + h1 * 0.35f + h2 * 0.15f;

        // Stretch to use more of the 0-1 range
        height = fminf(fmaxf((height - 0.3f) * 2.5f, 0.0f), 1.0f);

        // Terrain-specific processing
        switch (terrainType) {
            case TERRAIN_OCEANIC: {
                // Sea level at 0.35 — below = water, above = land
                float seaLevel = 0.35f;
                if (height < seaLevel) {
                    height = height / seaLevel * 0.12f; // compress underwater to 0..0.12
                } else {
                    height = 0.15f + (height - seaLevel) / (1.0f - seaLevel) * 0.85f; // land: 0.15..1.0
                }
                break;
            }
            case TERRAIN_VOLCANIC:
                // Sharp contrast — dark rock with lava rivers
                height = powf(height, 0.5f);
                // Lava cracks throughout low and mid terrain
                if (height < 0.55f) {
                    float crack = fbm(ox * 8.0f, oy * 8.0f, oz * 8.0f, terrainSeed + 200, 4);
                    float crack2 = fbm(ox * 15.0f, oy * 15.0f, oz * 15.0f, terrainSeed + 300, 3);
                    // Wide lava rivers + thin crack veins
                    if (crack > 0.55f || crack2 > 0.65f) {
                        float intensity = fmaxf(crack - 0.55f, 0.0f) / 0.45f;
                        float intensity2 = fmaxf(crack2 - 0.65f, 0.0f) / 0.35f;
                        height = fminf(0.85f + fmaxf(intensity, intensity2) * 0.15f, 1.0f);
                    }
                }
                break;
            case TERRAIN_GAS_GIANT: {
                // Horizontal bands based on latitude + turbulence
                float lat = oy; // -1 to 1
                float band = sinf(lat * 25.0f + h1 * 4.0f) * 0.5f + 0.5f;
                float turb = h2 * 0.3f; // storm turbulence
                height = band * 0.7f + turb + h3 * 0.1f;
                height = fminf(fmaxf(height, 0.0f), 1.0f);
                break;
            }
            case TERRAIN_ICY:
                // Smoother but with crevasses
                height = height * 0.6f + 0.2f;
                break;
            case TERRAIN_BARREN:
                // Add crater-like features
                if (h2 > 0.65f) {
                    float craterDepth = (h2 - 0.65f) / 0.35f;
                    height = fmaxf(height - craterDepth * 0.4f, 0.0f);
                }
                break;
            default:
                break;
        }

        return height;
    }

    void applyDisplacement(unsigned int seed) {
        for (auto& v : vertices) {
            float height = getProcessedHeight(v.ox, v.oy, v.oz);

            float disp = baseRadius + displacementScale * (height - 0.5f);
            v.x = v.ox * disp;
            v.y = v.oy * disp;
            v.z = v.oz * disp;
        }
    }

    void computeNormals() {
        // Reset normals
        for (auto& v : vertices) { v.nx = 0; v.ny = 0; v.nz = 0; }

        // Accumulate face normals
        for (size_t i = 0; i < indices.size(); i += 3) {
            PlanetVertex& v0 = vertices[indices[i]];
            PlanetVertex& v1 = vertices[indices[i+1]];
            PlanetVertex& v2 = vertices[indices[i+2]];

            float e1x = v1.x - v0.x, e1y = v1.y - v0.y, e1z = v1.z - v0.z;
            float e2x = v2.x - v0.x, e2y = v2.y - v0.y, e2z = v2.z - v0.z;

            float nx = e1y * e2z - e1z * e2y;
            float ny = e1z * e2x - e1x * e2z;
            float nz = e1x * e2y - e1y * e2x;

            v0.nx += nx; v0.ny += ny; v0.nz += nz;
            v1.nx += nx; v1.ny += ny; v1.nz += nz;
            v2.nx += nx; v2.ny += ny; v2.nz += nz;
        }

        // Normalize
        for (auto& v : vertices) {
            float len = sqrtf(v.nx * v.nx + v.ny * v.ny + v.nz * v.nz);
            if (len > 0.0001f) { v.nx /= len; v.ny /= len; v.nz /= len; }
        }
    }

    // Get terrain color based on height (0..1) and latitude (0=equator, 1=pole)
    void getTerrainColor(float height, float latitude, float& r, float& g, float& b) const {
        // 5-band height coloring
        float cr, cg, cb;
        if (height < 0.15f) {
            // Water/lowest
            float t = height / 0.15f;
            cr = colors.waterR * (1-t) + colors.shoreR * t;
            cg = colors.waterG * (1-t) + colors.shoreG * t;
            cb = colors.waterB * (1-t) + colors.shoreB * t;
        } else if (height < 0.35f) {
            float t = (height - 0.15f) / 0.2f;
            cr = colors.shoreR * (1-t) + colors.lowR * t;
            cg = colors.shoreG * (1-t) + colors.lowG * t;
            cb = colors.shoreB * (1-t) + colors.lowB * t;
        } else if (height < 0.65f) {
            float t = (height - 0.35f) / 0.3f;
            cr = colors.lowR * (1-t) + colors.highR * t;
            cg = colors.lowG * (1-t) + colors.highG * t;
            cb = colors.lowB * (1-t) + colors.highB * t;
        } else {
            float t = (height - 0.65f) / 0.35f;
            if (t > 1.0f) t = 1.0f;
            cr = colors.highR * (1-t) + colors.peakR * t;
            cg = colors.highG * (1-t) + colors.peakG * t;
            cb = colors.highB * (1-t) + colors.peakB * t;
        }

        // Polar ice cap blending (latitude > 0.7 = polar regions)
        if (latitude > 0.65f) {
            float polarT = (latitude - 0.65f) / 0.35f;
            polarT = polarT * polarT; // ease in
            cr = cr * (1-polarT) + colors.polarR * polarT;
            cg = cg * (1-polarT) + colors.polarG * polarT;
            cb = cb * (1-polarT) + colors.polarB * polarT;
        }

        r = cr; g = cg; b = cb;
    }

    void computeColors() {
        for (auto& v : vertices) {
            float height = getProcessedHeight(v.ox, v.oy, v.oz);
            float latitude = fabsf(v.oy);
            getTerrainColor(height, latitude, v.cr, v.cg, v.cb);
        }
    }

    void draw() {
        glBegin(GL_TRIANGLES);
        for (size_t i = 0; i < indices.size(); i++) {
            const PlanetVertex& v = vertices[indices[i]];
            glColor3f(v.cr, v.cg, v.cb);
            glNormal3f(v.nx, v.ny, v.nz);
            glVertex3f(v.x, v.y, v.z);
        }
        glEnd();
    }

    void cleanup() {
        vertices.clear();
        indices.clear();
    }
};

// PlanetMeshManager defined in starsystem.h (needs CelestialBody)
