#include "core/game_state.h"
#include "systems/sound.h"

// ============ SOUND ============
static Mix_Chunk* sndEngineHum = nullptr;
static Mix_Chunk* sndBlaster = nullptr;
static Mix_Chunk* sndMissile = nullptr;
static Mix_Chunk* sndImpact = nullptr;
static Mix_Chunk* sndWarpEngage = nullptr;
static Mix_Chunk* sndWarpDisengage = nullptr;
static Mix_Chunk* sndMiningBeam = nullptr;
static int engineChannel = -1;
static int miningChannel = -1;
static int warpChannel = -1;
static bool prevWarping = false;
static bool prevBeamFiring = false;
static std::vector<Uint8*> sndBuffers;

static Mix_Chunk* generateSound(int sampleRate, int durationMs,
    void (*gen)(Sint16*, int, int)) {
    int samples = sampleRate * durationMs / 1000;
    Sint16* mono = new Sint16[samples];
    gen(mono, samples, sampleRate);
    int stereoBytes = samples * 4;
    Uint8* stereo = (Uint8*)SDL_malloc(stereoBytes);
    Sint16* s = (Sint16*)stereo;
    for (int i = 0; i < samples; i++) {
        s[i * 2] = mono[i];
        s[i * 2 + 1] = mono[i];
    }
    delete[] mono;
    sndBuffers.push_back(stereo);
    return Mix_QuickLoad_RAW(stereo, stereoBytes);
}

static void genEngineHum(Sint16* buf, int samples, int sr) {
    for (int i = 0; i < samples; i++) {
        float t = (float)i / samples;
        float v = sinf(i * 2.0f * (float)M_PI * 60.0f / sr) * 0.3f
                + sinf(i * 2.0f * (float)M_PI * 120.0f / sr) * 0.2f
                + sinf(i * 2.0f * (float)M_PI * 30.0f / sr) * 0.15f;
        v += ((float)(rand() % 65536 - 32768) / 32768.0f) * 0.05f;
        float loopEnv = 1.0f;
        if (t < 0.01f) loopEnv = t / 0.01f;
        if (t > 0.99f) loopEnv = (1.0f - t) / 0.01f;
        buf[i] = (Sint16)(v * loopEnv * 6000);
    }
}

static void genBlaster(Sint16* buf, int samples, int sr) {
    for (int i = 0; i < samples; i++) {
        float t = (float)i / samples;
        float freq = 800.0f - t * 400.0f;
        float v = sinf(i * 2.0f * (float)M_PI * freq / sr) * 0.4f;
        v += sinf(i * 2.0f * (float)M_PI * freq * 2.5f / sr) * 0.15f;
        v += ((float)(rand() % 65536 - 32768) / 32768.0f) * 0.1f * (1.0f - t);
        float env = (t < 0.05f) ? t / 0.05f : (1.0f - t) / 0.95f;
        buf[i] = (Sint16)(v * env * 12000);
    }
}

static void genMissile(Sint16* buf, int samples, int sr) {
    for (int i = 0; i < samples; i++) {
        float t = (float)i / samples;
        float v = sinf(i * 2.0f * (float)M_PI * 200.0f / sr) * 0.3f;
        v += sinf(i * 2.0f * (float)M_PI * 80.0f / sr) * 0.4f;
        v += ((float)(rand() % 65536 - 32768) / 32768.0f) * 0.25f;
        float env = (t < 0.1f) ? t / 0.1f : powf(1.0f - t, 0.5f);
        buf[i] = (Sint16)(v * env * 14000);
    }
}

static void genImpact(Sint16* buf, int samples, int sr) {
    for (int i = 0; i < samples; i++) {
        float t = (float)i / samples;
        float v = ((float)(rand() % 65536 - 32768) / 32768.0f) * 0.6f;
        v += sinf(i * 2.0f * (float)M_PI * 50.0f / sr) * 0.4f * (1.0f - t);
        v += sinf(i * 2.0f * (float)M_PI * 120.0f / sr) * 0.2f * (1.0f - t);
        float env = (t < 0.02f) ? t / 0.02f : powf(1.0f - t, 2.0f);
        buf[i] = (Sint16)(v * env * 16000);
    }
}

static void genWarpEngage(Sint16* buf, int samples, int sr) {
    for (int i = 0; i < samples; i++) {
        float t = (float)i / samples;
        float freq = 100.0f + t * 600.0f;
        float v = sinf(i * 2.0f * (float)M_PI * freq / sr) * 0.3f;
        v += sinf(i * 2.0f * (float)M_PI * freq * 0.5f / sr) * 0.2f;
        v += sinf(i * 2.0f * (float)M_PI * freq * 1.5f / sr) * 0.1f;
        v += ((float)(rand() % 65536 - 32768) / 32768.0f) * 0.08f * t;
        float env = (t < 0.05f) ? t / 0.05f : 1.0f;
        buf[i] = (Sint16)(v * env * 10000);
    }
}

static void genWarpDisengage(Sint16* buf, int samples, int sr) {
    for (int i = 0; i < samples; i++) {
        float t = (float)i / samples;
        float freq = 700.0f - t * 550.0f;
        float v = sinf(i * 2.0f * (float)M_PI * freq / sr) * 0.3f;
        v += sinf(i * 2.0f * (float)M_PI * freq * 0.5f / sr) * 0.2f;
        v += ((float)(rand() % 65536 - 32768) / 32768.0f) * 0.1f * (1.0f - t);
        float env = powf(1.0f - t, 1.5f);
        buf[i] = (Sint16)(v * env * 10000);
    }
}

static void genMiningBeam(Sint16* buf, int samples, int sr) {
    for (int i = 0; i < samples; i++) {
        float t = (float)i / samples;
        float v = sinf(i * 2.0f * (float)M_PI * 220.0f / sr) * 0.2f;
        v += sinf(i * 2.0f * (float)M_PI * 440.0f / sr) * 0.15f;
        v += sinf(i * 2.0f * (float)M_PI * 55.0f / sr) * 0.1f;
        v += ((float)(rand() % 65536 - 32768) / 32768.0f) * 0.05f;
        float env = 1.0f;
        if (t < 0.02f) env = t / 0.02f;
        if (t > 0.98f) env = (1.0f - t) / 0.02f;
        buf[i] = (Sint16)(v * env * 5000);
    }
}

void initSounds() {
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0) {
        fprintf(stderr, "Mix_OpenAudio failed: %s\n", Mix_GetError());
        return;
    }
    Mix_AllocateChannels(16);
    sndEngineHum = generateSound(44100, 2000, genEngineHum);
    sndBlaster = generateSound(44100, 150, genBlaster);
    sndMissile = generateSound(44100, 600, genMissile);
    sndImpact = generateSound(44100, 400, genImpact);
    sndWarpEngage = generateSound(44100, 1200, genWarpEngage);
    sndWarpDisengage = generateSound(44100, 800, genWarpDisengage);
    sndMiningBeam = generateSound(44100, 2000, genMiningBeam);
}

void cleanupSounds() {
    Mix_HaltChannel(-1);
    if (sndEngineHum) Mix_FreeChunk(sndEngineHum);
    if (sndBlaster) Mix_FreeChunk(sndBlaster);
    if (sndMissile) Mix_FreeChunk(sndMissile);
    if (sndImpact) Mix_FreeChunk(sndImpact);
    if (sndWarpEngage) Mix_FreeChunk(sndWarpEngage);
    if (sndWarpDisengage) Mix_FreeChunk(sndWarpDisengage);
    if (sndMiningBeam) Mix_FreeChunk(sndMiningBeam);
    for (auto* buf : sndBuffers) SDL_free(buf);
    sndBuffers.clear();
    Mix_CloseAudio();
}

// Scale a raw volume (0-128) by master + category volume (both 0-100)
static int scaleVol(int raw, float category) {
    return (int)(raw * (masterVolume / 100.0f) * (category / 100.0f));
}

void updateSounds() {
    // Engine hum
    if (sndEngineHum) {
        if (engineChannel < 0 || !Mix_Playing(engineChannel)) {
            engineChannel = Mix_PlayChannel(-1, sndEngineHum, -1);
        }
        if (engineChannel >= 0) {
            int vol = (int)(ship.throttle * 100);
            if (ship.warping) vol = 60;
            else if (fabsf(ship.speed) > 1.0f && vol < 10) vol = 10;
            Mix_Volume(engineChannel, scaleVol(vol, engineVolume));
        }
    }

    // Warp engage/disengage
    if (ship.warping && !prevWarping && sndWarpEngage) {
        int ch = Mix_PlayChannel(-1, sndWarpEngage, 0);
        if (ch >= 0) Mix_Volume(ch, scaleVol(100, sfxVolume));
    }
    if (!ship.warping && prevWarping && sndWarpDisengage) {
        int ch = Mix_PlayChannel(-1, sndWarpDisengage, 0);
        if (ch >= 0) Mix_Volume(ch, scaleVol(100, sfxVolume));
    }
    prevWarping = ship.warping;

    // Mining beam loop
    bool beamActive = (weapons.current == WPN_MINING_BEAM && weapons.miningBeam.firing);
    if (beamActive && !prevBeamFiring && sndMiningBeam) {
        miningChannel = Mix_PlayChannel(-1, sndMiningBeam, -1);
        if (miningChannel >= 0) Mix_Volume(miningChannel, scaleVol(50, sfxVolume));
    }
    if (!beamActive && prevBeamFiring && miningChannel >= 0) {
        Mix_HaltChannel(miningChannel);
        miningChannel = -1;
    }
    prevBeamFiring = beamActive;

    // Impact sound on collision
    if (ship.justCollided && sndImpact) {
        int vol = (int)(ship.screenShake / 15.0f * 128);
        if (vol < 30) vol = 30;
        int ch = Mix_PlayChannel(-1, sndImpact, 0);
        if (ch >= 0) Mix_Volume(ch, scaleVol(vol, sfxVolume));
    }
}

void playBlasterSound() {
    if (sndBlaster) {
        int ch = Mix_PlayChannel(-1, sndBlaster, 0);
        if (ch >= 0) Mix_Volume(ch, scaleVol(60, sfxVolume));
    }
}

void playMissileSound() {
    if (sndMissile) {
        int ch = Mix_PlayChannel(-1, sndMissile, 0);
        if (ch >= 0) Mix_Volume(ch, scaleVol(80, sfxVolume));
    }
}
