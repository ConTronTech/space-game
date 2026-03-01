#pragma once
// Asteroid belts — procedural rocky fields between planets

#include <GL/gl.h>
#include <vector>
#include <cmath>
#include "../core/math_utils.h"

// Asteroid mesh with LOD — icosphere-based for proper rocky shapes
// LOD 0 = low (far), LOD 1 = high (close)
constexpr int AST_LOD_LEVELS = 2;

struct AsteroidLODMesh {
    std::vector<float> verts;   // x,y,z per vertex
    std::vector<float> norms;   // nx,ny,nz per vertex
    std::vector<unsigned int> indices;
    int vertCount = 0;
    int triCount = 0;
};

struct AsteroidMesh {
    AsteroidLODMesh lods[AST_LOD_LEVELS];
    unsigned int meshSeed = 0;

    // Simple hash noise for asteroid deformation
    static float astNoise(float x, float y, float z, unsigned int seed) {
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
        float sx = fx*fx*(3-2*fx), sy = fy*fy*(3-2*fy), sz = fz*fz*(3-2*fz);
        float c000 = hash(ix,iy,iz,seed), c100 = hash(ix+1,iy,iz,seed);
        float c010 = hash(ix,iy+1,iz,seed), c110 = hash(ix+1,iy+1,iz,seed);
        float c001 = hash(ix,iy,iz+1,seed), c101 = hash(ix+1,iy,iz+1,seed);
        float c011 = hash(ix,iy+1,iz+1,seed), c111 = hash(ix+1,iy+1,iz+1,seed);
        float c00 = c000+sx*(c100-c000), c10 = c010+sx*(c110-c010);
        float c01 = c001+sx*(c101-c001), c11 = c011+sx*(c111-c011);
        return (c00+sy*(c10-c00)) + sz * ((c01+sy*(c11-c01)) - (c00+sy*(c10-c00)));
    }

    // FBM noise for multi-scale rock detail
    static float astFBM(float x, float y, float z, unsigned int seed, int octaves) {
        float val = 0, amp = 1.0f, freq = 1.0f, totalAmp = 0;
        for (int i = 0; i < octaves; i++) {
            val += astNoise(x*freq, y*freq, z*freq, seed + i*7919) * amp;
            totalAmp += amp;
            amp *= 0.5f;
            freq *= 2.0f;
        }
        return val / totalAmp;
    }

    void generate(unsigned int seed) {
        meshSeed = seed;
        srand(seed);

        // Random stretch factors for non-uniform shape
        float stretchX = randf(0.6f, 1.4f);
        float stretchY = randf(0.5f, 1.3f);
        float stretchZ = randf(0.6f, 1.4f);

        // LOD 0 = low (2 subdivisions ~80 tris), LOD 1 = high (3 subdivisions ~320 tris)
        int lodSubdivs[AST_LOD_LEVELS] = { 2, 3 };

        for (int lod = 0; lod < AST_LOD_LEVELS; lod++) {
            generateIcosphere(lods[lod], lodSubdivs[lod], seed, stretchX, stretchY, stretchZ);
        }
    }

    void generateIcosphere(AsteroidLODMesh& mesh, int subdivs, unsigned int seed,
                           float sx, float sy, float sz) {
        // Start with icosahedron
        const float t = (1.0f + sqrtf(5.0f)) / 2.0f;
        std::vector<Vec3> positions = {
            {-1, t, 0}, {1, t, 0}, {-1,-t, 0}, {1,-t, 0},
            {0,-1, t}, {0, 1, t}, {0,-1,-t}, {0, 1,-t},
            { t, 0,-1}, { t, 0, 1}, {-t, 0,-1}, {-t, 0, 1}
        };
        // Normalize to unit sphere
        for (auto& p : positions) {
            float len = sqrtf(p.x*p.x + p.y*p.y + p.z*p.z);
            p.x /= len; p.y /= len; p.z /= len;
        }

        std::vector<unsigned int> tris = {
            0,11,5, 0,5,1, 0,1,7, 0,7,10, 0,10,11,
            1,5,9, 5,11,4, 11,10,2, 10,7,6, 7,1,8,
            3,9,4, 3,4,2, 3,2,6, 3,6,8, 3,8,9,
            4,9,5, 2,4,11, 6,2,10, 8,6,7, 9,8,1
        };

        // Subdivide
        for (int s = 0; s < subdivs; s++) {
            std::unordered_map<uint64_t, unsigned int> midCache;
            std::vector<unsigned int> newTris;
            newTris.reserve(tris.size() * 4);

            auto getMid = [&](unsigned int a, unsigned int b) -> unsigned int {
                uint64_t key = (a < b) ? ((uint64_t)a << 32 | b) : ((uint64_t)b << 32 | a);
                auto it = midCache.find(key);
                if (it != midCache.end()) return it->second;
                Vec3 mid = {
                    (positions[a].x + positions[b].x) * 0.5f,
                    (positions[a].y + positions[b].y) * 0.5f,
                    (positions[a].z + positions[b].z) * 0.5f
                };
                float len = sqrtf(mid.x*mid.x + mid.y*mid.y + mid.z*mid.z);
                mid.x /= len; mid.y /= len; mid.z /= len;
                unsigned int idx = (unsigned int)positions.size();
                positions.push_back(mid);
                midCache[key] = idx;
                return idx;
            };

            for (size_t i = 0; i < tris.size(); i += 3) {
                unsigned int a = tris[i], b = tris[i+1], c = tris[i+2];
                unsigned int ab = getMid(a,b), bc = getMid(b,c), ca = getMid(c,a);
                newTris.insert(newTris.end(), {a,ab,ca, b,bc,ab, c,ca,bc, ab,bc,ca});
            }
            tris = std::move(newTris);
        }

        // Apply displacement: FBM noise + craters + stretch
        mesh.verts.resize(positions.size() * 3);
        mesh.norms.resize(positions.size() * 3);
        mesh.indices = tris;
        mesh.vertCount = (int)positions.size();
        mesh.triCount = (int)tris.size() / 3;

        for (size_t i = 0; i < positions.size(); i++) {
            float px = positions[i].x, py = positions[i].y, pz = positions[i].z;

            // Multi-octave FBM for rocky surface
            float noise = astFBM(px * 3.0f, py * 3.0f, pz * 3.0f, seed, 4);
            float detail = astFBM(px * 8.0f, py * 8.0f, pz * 8.0f, seed + 5000, 3);

            // Crater punch-ins (random spots with sharp depressions)
            float crater = 0;
            srand(seed + 12345);
            int numCraters = 2 + (seed % 4);
            for (int c = 0; c < numCraters; c++) {
                float cx = randf(-1,1), cy = randf(-1,1), cz = randf(-1,1);
                float cl = sqrtf(cx*cx+cy*cy+cz*cz);
                if (cl > 0.01f) { cx/=cl; cy/=cl; cz/=cl; }
                float craterSize = randf(0.15f, 0.4f);
                float craterDepth = randf(0.05f, 0.15f);
                float dot = px*cx + py*cy + pz*cz;
                float ang = acosf(fminf(fmaxf(dot, -1.0f), 1.0f));
                if (ang < craterSize) {
                    float t = 1.0f - (ang / craterSize);
                    crater -= craterDepth * t * t; // smooth bowl shape
                }
            }

            // Combined displacement
            float disp = 1.0f + (noise - 0.5f) * 0.35f + (detail - 0.5f) * 0.12f + crater;

            // Apply non-uniform stretch for elongated/flattened shapes
            float fx = px * disp * sx;
            float fy = py * disp * sy;
            float fz = pz * disp * sz;

            mesh.verts[i*3+0] = fx;
            mesh.verts[i*3+1] = fy;
            mesh.verts[i*3+2] = fz;
        }

        // Compute face normals and average to vertices
        std::vector<Vec3> normAccum(positions.size(), {0,0,0});
        for (size_t i = 0; i < tris.size(); i += 3) {
            unsigned int a = tris[i], b = tris[i+1], c = tris[i+2];
            Vec3 va = {mesh.verts[a*3], mesh.verts[a*3+1], mesh.verts[a*3+2]};
            Vec3 vb = {mesh.verts[b*3], mesh.verts[b*3+1], mesh.verts[b*3+2]};
            Vec3 vc = {mesh.verts[c*3], mesh.verts[c*3+1], mesh.verts[c*3+2]};
            Vec3 e1 = vb - va, e2 = vc - va;
            Vec3 n = {e1.y*e2.z - e1.z*e2.y, e1.z*e2.x - e1.x*e2.z, e1.x*e2.y - e1.y*e2.x};
            normAccum[a] = normAccum[a] + n;
            normAccum[b] = normAccum[b] + n;
            normAccum[c] = normAccum[c] + n;
        }
        for (size_t i = 0; i < positions.size(); i++) {
            float len = sqrtf(normAccum[i].x*normAccum[i].x + normAccum[i].y*normAccum[i].y + normAccum[i].z*normAccum[i].z);
            if (len > 0.0001f) {
                mesh.norms[i*3+0] = normAccum[i].x / len;
                mesh.norms[i*3+1] = normAccum[i].y / len;
                mesh.norms[i*3+2] = normAccum[i].z / len;
            } else {
                mesh.norms[i*3+0] = mesh.verts[i*3+0];
                mesh.norms[i*3+1] = mesh.verts[i*3+1];
                mesh.norms[i*3+2] = mesh.verts[i*3+2];
            }
        }
    }

    void draw(int lodLevel = 1) const {
        if (lodLevel < 0) lodLevel = 0;
        if (lodLevel >= AST_LOD_LEVELS) lodLevel = AST_LOD_LEVELS - 1;
        const auto& m = lods[lodLevel];
        if (m.indices.empty()) return;

        glBegin(GL_TRIANGLES);
        for (size_t i = 0; i < m.indices.size(); i++) {
            unsigned int idx = m.indices[i];
            glNormal3fv(&m.norms[idx * 3]);
            glVertex3fv(&m.verts[idx * 3]);
        }
        glEnd();
    }
};

// Pre-generate a pool of unique rock shapes to reuse
constexpr int AST_MESH_POOL = 16;

// Ore types — determines color and future resource drops
enum OreType {
    ORE_IRON = 0,       // grey-brown, common
    ORE_COPPER,         // orange-brown
    ORE_TITANIUM,       // silver-white
    ORE_GOLD,           // yellow
    ORE_COBALT,         // blue-grey
    ORE_URANIUM,        // green tint
    ORE_PLATINUM,       // bright silver
    ORE_CRYSTAL,        // purple/violet
    ORE_COUNT
};

struct OreInfo {
    const char* name;
    float r, g, b;      // base color
    float rarity;        // weight (higher = more common)
};

inline const OreInfo ORE_TABLE[ORE_COUNT] = {
    {"Iron",      0.40f, 0.35f, 0.30f, 40.0f},
    {"Copper",    0.65f, 0.40f, 0.20f, 25.0f},
    {"Titanium",  0.70f, 0.70f, 0.75f, 15.0f},
    {"Gold",      0.80f, 0.70f, 0.20f,  8.0f},
    {"Cobalt",    0.35f, 0.40f, 0.60f, 12.0f},
    {"Uranium",   0.30f, 0.55f, 0.30f,  5.0f},
    {"Platinum",  0.80f, 0.82f, 0.85f,  3.0f},
    {"Crystal",   0.55f, 0.25f, 0.65f,  2.0f},
};

inline OreType rollOreType(unsigned int seed) {
    srand(seed);
    // Weighted random based on rarity
    float totalWeight = 0;
    for (int i = 0; i < ORE_COUNT; i++) totalWeight += ORE_TABLE[i].rarity;
    float roll = randf(0, totalWeight);
    float accum = 0;
    for (int i = 0; i < ORE_COUNT; i++) {
        accum += ORE_TABLE[i].rarity;
        if (roll <= accum) return (OreType)i;
    }
    return ORE_IRON;
}

inline float asteroidMaxHP(float radius) {
    if (radius < 5.0f)  return 15.0f;
    if (radius < 30.0f) return 60.0f;
    if (radius < 60.0f) return 150.0f;
    return 300.0f;
}

struct Asteroid {
    Vec3 orbitCenter;
    float orbitRadius;
    float orbitAngle;
    float orbitSpeed;
    float orbitTilt;
    float radius;
    float rotSpeed;
    float rotAngle;
    float rotAxisX, rotAxisY, rotAxisZ;
    float r, g, b;
    int meshIdx;       // index into mesh pool
    OreType ore;
    float hp;
    float maxHp;
    bool alive;
    float hitFlash;    // white flash timer on hit
    float respawnTimer; // time until eligible for respawn (seconds)

    // Free-floating mode (for split fragments — not orbiting anything)
    bool freeFloat;
    Vec3 freePos;
    Vec3 freeVel;

    Vec3 getPosition() const {
        if (freeFloat) return freePos;
        float tiltRad = deg2rad(orbitTilt);
        float x = orbitCenter.x + orbitRadius * cosf(orbitAngle);
        float y = orbitCenter.y + orbitRadius * sinf(orbitAngle) * sinf(tiltRad);
        float z = orbitCenter.z + orbitRadius * sinf(orbitAngle) * cosf(tiltRad);
        return Vec3(x, y, z);
    }

    void update(float dt) {
        if (!alive) return;
        if (freeFloat) {
            freePos = freePos + freeVel * dt;
            // Slow down fragments gradually
            freeVel = freeVel * (1.0f - 0.1f * dt);
        } else {
            orbitAngle += orbitSpeed * dt;
            if (orbitAngle > 2.0f * (float)M_PI) orbitAngle -= 2.0f * (float)M_PI;
        }
        rotAngle += rotSpeed * dt;
        if (hitFlash > 0) hitFlash -= dt;
    }

    void takeDamage(float dmg) {
        if (!alive) return;
        hp -= dmg;
        hitFlash = 0.08f; // brief white flash
        if (hp <= 0) {
            hp = 0;
            alive = false;
            respawnTimer = 30.0f + randf(0, 30.0f); // 30-60s before respawn eligible
        }
    }
};

struct AsteroidBelt {
    float innerRadius;
    float outerRadius;
    Vec3 center;
    bool isPlanetCluster;   // orbits a planet, not the sun
    int planetIndex;        // which planet (-1 if belt)
    std::vector<Asteroid> asteroids;
    AsteroidMesh meshPool[AST_MESH_POOL];

    void generate(Vec3 beltCenter, float inner, float outer, int count, unsigned int seed,
                  bool planetCluster = false, int pIndex = -1) {
        center = beltCenter;
        innerRadius = inner;
        outerRadius = outer;
        isPlanetCluster = planetCluster;
        planetIndex = pIndex;

        // Generate mesh pool — 16 unique rock shapes
        for (int m = 0; m < AST_MESH_POOL; m++) {
            meshPool[m].generate(seed + m * 7919);
        }

        srand(seed);
        asteroids.resize(count);

        for (int i = 0; i < count; i++) {
            Asteroid& a = asteroids[i];
            a.orbitCenter = beltCenter;
            a.orbitRadius = randf(inner, outer);
            a.orbitAngle = randf(0, 2.0f * (float)M_PI);
            a.orbitSpeed = randf(0.001f, 0.008f) / sqrtf(a.orbitRadius / 1000.0f);
            a.orbitTilt = randf(-8.0f, 8.0f);
            // Size variety: depends on belt type (maxSize set by caller)
            int sizeRoll = rand() % 100;
            if (sizeRoll < 50)       a.radius = randf(1.0f, 5.0f);
            else if (sizeRoll < 75)  a.radius = randf(5.0f, 15.0f);
            else if (sizeRoll < 90)  a.radius = randf(15.0f, 35.0f);
            else if (sizeRoll < 97)  a.radius = randf(35.0f, 60.0f);
            else                     a.radius = randf(60.0f, 120.0f);

            // Planet clusters: cap size to small rocks
            if (planetCluster) {
                a.radius = randf(0.5f, 4.0f);
                if (rand() % 10 == 0) a.radius = randf(4.0f, 10.0f);
            }

            a.rotSpeed = randf(0.3f, 3.0f);
            a.rotAngle = randf(0, 360.0f);
            a.rotAxisX = randf(-1, 1);
            a.rotAxisY = randf(-1, 1);
            a.rotAxisZ = randf(-1, 1);
            float axLen = sqrtf(a.rotAxisX*a.rotAxisX + a.rotAxisY*a.rotAxisY + a.rotAxisZ*a.rotAxisZ);
            if (axLen > 0.01f) { a.rotAxisX /= axLen; a.rotAxisY /= axLen; a.rotAxisZ /= axLen; }
            else { a.rotAxisX = 0; a.rotAxisY = 1; a.rotAxisZ = 0; }

            // Ore type determines color
            a.ore = rollOreType(seed + i * 997);
            const OreInfo& oi = ORE_TABLE[a.ore];
            a.r = oi.r + randf(-0.06f, 0.06f);
            a.g = oi.g + randf(-0.06f, 0.06f);
            a.b = oi.b + randf(-0.06f, 0.06f);
            a.meshIdx = rand() % AST_MESH_POOL;
            a.maxHp = asteroidMaxHP(a.radius);
            a.hp = a.maxHp;
            a.alive = true;
            a.hitFlash = 0;
            a.respawnTimer = 0;
            a.freeFloat = false;
            a.freeVel = Vec3(0,0,0);
        }
    }

    void update(float dt) {
        for (auto& a : asteroids) {
            if (a.alive) a.update(dt);
        }
    }

    void draw(const Vec3& shipPos, float maxDrawDist = 5000.0f) {
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_LIGHT1); // ship spotlight
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        // Use same dark ambient as planets for consistent shadow depth
        float matSpec[] = {0.15f, 0.15f, 0.15f, 1.0f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpec);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 8.0f); // rough rock, low shine

        for (const auto& a : asteroids) {
            if (!a.alive) continue;

            Vec3 pos = a.getPosition();
            float dx = pos.x - shipPos.x;
            float dy = pos.y - shipPos.y;
            float dz = pos.z - shipPos.z;
            float distSq = dx*dx + dy*dy + dz*dz;

            float drawDist = maxDrawDist;
            if (a.radius < 5.0f) drawDist = 2000.0f;
            if (a.radius < 2.0f) drawDist = 1000.0f;
            if (distSq > drawDist * drawDist) continue;

            glPushMatrix();
            glTranslatef(pos.x, pos.y, pos.z);
            glRotatef(rad2deg(a.rotAngle), a.rotAxisX, a.rotAxisY, a.rotAxisZ);
            glScalef(a.radius, a.radius, a.radius);

            // Color: base ore color, shift red as damaged, white flash on hit
            float hpRatio = a.hp / a.maxHp;
            float cr = a.r, cg = a.g, cb = a.b;

            // Damage tint — lerp toward red as HP drops
            if (hpRatio < 0.5f) {
                float dmgT = 1.0f - (hpRatio / 0.5f); // 0 at 50%, 1 at 0%
                cr = cr + (0.8f - cr) * dmgT;
                cg = cg * (1.0f - dmgT * 0.7f);
                cb = cb * (1.0f - dmgT * 0.7f);
            }

            // Hit flash — white
            if (a.hitFlash > 0) {
                float f = a.hitFlash / 0.08f;
                cr = cr + (1.0f - cr) * f;
                cg = cg + (1.0f - cg) * f;
                cb = cb + (1.0f - cb) * f;
            }

            glColor3f(cr, cg, cb);
            // LOD: high detail when close, low when far
            float dist = sqrtf(distSq);
            int lodLevel = (dist < a.radius * 20.0f) ? 1 : 0;
            meshPool[a.meshIdx].draw(lodLevel);

            glPopMatrix();
        }

        glDisable(GL_COLOR_MATERIAL);
        glDisable(GL_LIGHTING);
        glDisable(GL_LIGHT0);
        glDisable(GL_LIGHT1);
    }

    // Spawn fragment asteroids from a destroyed parent
    void spawnFragments(const Asteroid& parent, int count, unsigned int seed) {
        srand(seed);
        for (int i = 0; i < count; i++) {
            Asteroid frag;
            frag.freeFloat = true;
            frag.freePos = parent.getPosition();
            // Scatter outward in random directions
            float angle1 = randf(0, 2.0f * (float)M_PI);
            float angle2 = randf(-0.5f, 0.5f);
            frag.freeVel = Vec3(
                cosf(angle1) * cosf(angle2),
                sinf(angle2),
                sinf(angle1) * cosf(angle2)
            ) * randf(5.0f, 25.0f);
            // Inherit some parent velocity if it was free-floating
            if (parent.freeFloat) {
                frag.freeVel = frag.freeVel + parent.freeVel * 0.5f;
            }
            frag.orbitCenter = Vec3(0,0,0);
            frag.orbitRadius = 0;
            frag.orbitAngle = 0;
            frag.orbitSpeed = 0;
            frag.orbitTilt = 0;
            frag.radius = parent.radius * randf(0.2f, 0.45f);
            if (frag.radius < 0.5f) frag.radius = 0.5f;
            frag.rotSpeed = randf(1.0f, 5.0f);
            frag.rotAngle = randf(0, 360.0f);
            frag.rotAxisX = randf(-1, 1); frag.rotAxisY = randf(-1, 1); frag.rotAxisZ = randf(-1, 1);
            float axLen = sqrtf(frag.rotAxisX*frag.rotAxisX + frag.rotAxisY*frag.rotAxisY + frag.rotAxisZ*frag.rotAxisZ);
            if (axLen > 0.01f) { frag.rotAxisX /= axLen; frag.rotAxisY /= axLen; frag.rotAxisZ /= axLen; }
            else { frag.rotAxisY = 1; }
            frag.ore = parent.ore; // same ore as parent
            const OreInfo& oi = ORE_TABLE[frag.ore];
            frag.r = oi.r + randf(-0.06f, 0.06f);
            frag.g = oi.g + randf(-0.06f, 0.06f);
            frag.b = oi.b + randf(-0.06f, 0.06f);
            frag.meshIdx = rand() % AST_MESH_POOL;
            frag.maxHp = asteroidMaxHP(frag.radius);
            frag.hp = frag.maxHp;
            frag.alive = true;
            frag.hitFlash = 0;
            frag.respawnTimer = 0;
            asteroids.push_back(frag);
        }
    }
};

struct AsteroidField {
    std::vector<AsteroidBelt> belts;

    void generate(const Vec3& sunPos, const std::vector<float>& planetOrbits,
                  const std::vector<float>& planetRadii,
                  const std::vector<CelestialBody>& planets, unsigned int seed) {
        belts.clear();
        srand(seed);

        // === BELTS between planets ===
        for (int i = 0; i < (int)planetOrbits.size() - 1; i++) {
            if (rand() % 5 < 2) {
                float inner = planetOrbits[i] + randf(2000.0f, 5000.0f);
                float outer = planetOrbits[i + 1] - randf(2000.0f, 5000.0f);
                if (outer - inner < 3000.0f) continue;

                int count = 500 + rand() % 500; // dense belts
                AsteroidBelt belt;
                belt.generate(sunPos, inner, outer, count, seed + i * 1337);
                belts.push_back(belt);
            }
        }

        // At least one belt
        if (belts.empty() && planetOrbits.size() >= 3) {
            int gap = 1 + rand() % ((int)planetOrbits.size() - 2);
            float inner = planetOrbits[gap] + 3000.0f;
            float outer = planetOrbits[gap + 1] - 3000.0f;
            if (outer - inner > 2000.0f) {
                AsteroidBelt belt;
                belt.generate(sunPos, inner, outer, 600, seed + 9999);
                belts.push_back(belt);
            }
        }

        // === PLANET CLUSTERS — asteroids orbiting the planet itself ===
        // Must be OUTSIDE moon orbits
        for (int i = 0; i < (int)planetOrbits.size(); i++) {
            float pRadius = planetRadii[i];

            // Find the outermost moon orbit for this planet
            float moonClearance = 0;
            if (i < (int)planets.size()) {
                for (const auto& moon : planets[i].moons) {
                    float moonOuterEdge = moon.orbitRadius + moon.radius * 2.0f;
                    if (moonOuterEdge > moonClearance) moonClearance = moonOuterEdge;
                }
            }

            // Asteroid ring starts outside moon orbits — tighter cluster
            float clusterInner = fmaxf(pRadius * 2.0f, moonClearance + pRadius * 1.2f);
            float clusterOuter = clusterInner + pRadius * 3.0f;

            int count = 80 + rand() % 120; // dense planetary clusters
            AsteroidBelt cluster;
            cluster.generate(Vec3(0,0,0), clusterInner, clusterOuter, count,
                             seed + 5000 + i * 311, true, i);
            belts.push_back(cluster);
        }

        // === OUTER RIM — sparse field beyond the last planet ===
        if (!planetOrbits.empty()) {
            float lastOrbit = planetOrbits.back();
            float outerInner = lastOrbit + randf(10000.0f, 20000.0f);
            float outerOuter = outerInner + randf(30000.0f, 60000.0f);
            AsteroidBelt outer;
            outer.generate(sunPos, outerInner, outerOuter, 800 + rand() % 400, seed + 77777);
            belts.push_back(outer);
        }

        srand((unsigned)time(nullptr));
    }

    void update(float dt, const std::vector<CelestialBody>& planets, const Vec3& sunPos,
                const Vec3& shipPos = Vec3{0,0,0}) {
        for (auto& belt : belts) {
            // Update planet cluster centers to follow their planet
            if (belt.isPlanetCluster && belt.planetIndex >= 0 &&
                belt.planetIndex < (int)planets.size()) {
                Vec3 ppos = planets[belt.planetIndex].getPosition(sunPos.x, sunPos.y, sunPos.z);
                belt.center = ppos;
                for (auto& a : belt.asteroids) {
                    a.orbitCenter = ppos;
                }
            }
            belt.update(dt);

            // Respawn dead asteroids when player is far away and timer expired
            for (auto& a : belt.asteroids) {
                if (a.alive) continue;
                a.respawnTimer -= dt;
                if (a.respawnTimer > 0) continue;
                Vec3 apos = a.getPosition();
                float dist = (apos - shipPos).length();
                if (dist > 5000.0f) {
                    // Respawn: reset HP, alive, clear free-float
                    a.alive = true;
                    a.hp = a.maxHp;
                    a.hitFlash = 0;
                    a.freeFloat = false;
                    a.freeVel = Vec3{0,0,0};
                    // Re-roll ore type for variety
                    a.ore = rollOreType((unsigned)(a.orbitAngle * 10000 + a.radius * 100 + a.respawnTimer));
                }
            }
        }
    }

    void draw(const Vec3& shipPos) {
        for (auto& belt : belts) {
            belt.draw(shipPos);
        }
    }
};
