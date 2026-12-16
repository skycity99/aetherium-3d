#include "engine.h"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace {

static const char* kThemeNames[EffectsEngine::kThemeCount] = {
    "TIME MACHINE STREAM",
    "MILKY WAY GALAXY",
    "DEEP SPACE NEBULA",
    "PHYSICS: N-BODY & EM",
    "QUANTUM AURORA FLUID",
    "HYPER-CHAOS ATTRACTORS",
    "SACRED MANDALA & DNA",
    "SUPERNOVA PLASMA STORM",
    "HYPER TETRIS AI",
    "QUANTUM ELECTRONS",
    "CYBERPUNK NEON CITY",
    "3D BOIDS NEON FLOCKING",
    "3D MATRIX DIGITAL RAIN",
    "AUDIO SYNTHWAVE CANYON",
    "3D NEON FIREWORKS",
    "3D AI SNAKE BATTLE",
    "GARGANTUA BLACK HOLE",
    "CYBER NEON AQUARIUM",
    "DREAM KALEIDOSCOPE",
    "BLOOMING GARDEN",
    "MERRY MAX",
    "3D HYPER BREAKOUT"
};

static const PaletteDef kPalettes[EffectsEngine::kPaletteCount] = {
    {"CYBER NEON",     {0.00f, 0.96f, 1.00f}, {0.08f, 0.36f, 1.00f}, {0.68f, 0.08f, 1.00f}, {1.00f, 0.08f, 0.58f}},
    {"TIME VORTEX",    {0.00f, 0.90f, 1.00f}, {1.00f, 0.12f, 0.72f}, {1.00f, 0.72f, 0.04f}, {0.36f, 0.22f, 1.00f}},
    {"AURORA BOREALIS",{0.02f, 1.00f, 0.52f}, {0.00f, 0.88f, 1.00f}, {0.48f, 0.12f, 1.00f}, {1.00f, 0.14f, 0.66f}},
    {"SOLAR FLARE",    {1.00f, 0.82f, 0.04f}, {1.00f, 0.32f, 0.02f}, {1.00f, 0.04f, 0.28f}, {0.88f, 0.06f, 0.95f}},
    {"SAKURA PLASMA",  {1.00f, 0.14f, 0.58f}, {1.00f, 0.42f, 0.18f}, {0.76f, 0.18f, 1.00f}, {0.06f, 0.92f, 1.00f}},
    {"GALACTIC CORE",  {0.06f, 0.32f, 1.00f}, {0.00f, 0.95f, 0.98f}, {0.62f, 0.10f, 1.00f}, {1.00f, 0.68f, 0.10f}},
    {"BIOLUMINESCENT", {0.00f, 1.00f, 0.84f}, {0.06f, 1.00f, 0.38f}, {0.06f, 0.44f, 1.00f}, {0.96f, 0.10f, 0.72f}},
    {"HYPER PRISM",    {0.00f, 0.95f, 1.00f}, {0.04f, 1.00f, 0.42f}, {1.00f, 0.78f, 0.04f}, {1.00f, 0.08f, 0.52f}}
};

} // namespace

void EffectsEngine::SetTheme(int idx) {
    idx = ((idx % kThemeCount) + kThemeCount) % kThemeCount;
    if (idx == mTheme) return;
    mPrevTheme = mTheme;
    mTheme = idx;
    mThemeTransition = 0.0f;
    mThemeTimer = 0.0f;
    mCamShotPrev = 0;
    mCamShotCurr = 0;
    mCamShotBlend = 1.0f;
    mCamShotTimer = 0.0f;
    if (idx == 14) {
        mFireworks.seedOffset = static_cast<float>(NextEntropySeed() & 1023u) * 0.137f;
    }
    if (idx == 19) {
        mGarden.RandomizeGardenLayout(NextEntropySeed());
    }
    if (idx == 20) {
        mChristmas.RandomizeVillageLayout(NextEntropySeed());
    }
}

void EffectsEngine::NextTheme(int delta) {
    SetTheme(mTheme + delta);
}

void EffectsEngine::SetPalette(int idx) {
    idx = ((idx % kPaletteCount) + kPaletteCount) % kPaletteCount;
    if (idx == mPalette) return;
    mPrevPalette = mPalette;
    mPalette = idx;
    mPaletteTransition = 0.0f;
    mPaletteTimer = 0.0f;
}

void EffectsEngine::NextPalette(int delta) {
    SetPalette(mPalette + delta);
}

uint32_t EffectsEngine::NextEntropySeed() {
    static uint32_t sCounter = 0x13579BDFu;
    ++sCounter;
    auto ticks = static_cast<uint64_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    uint64_t x = ticks ^ (static_cast<uint64_t>(sCounter) * 0x9E3779B97F4A7C15ULL) ^ mSeed;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    x = x ^ (x >> 31);
    uint32_t res = static_cast<uint32_t>(x ^ (x >> 32));
    if (res == 0u) res = 0x9E3779B9u;
    mSeed = res;
    return res;
}

void EffectsEngine::MutateParameters() {
    uint32_t nextSeed = NextEntropySeed();
    math3d::Rng rng(nextSeed * 2654435761u + 17u);
    mTargetParamsA = {rng.nextFloat(), rng.nextFloat(), rng.nextFloat(), rng.range(0.25f, 0.95f)};
    mTargetParamsB = {rng.nextFloat(), rng.nextFloat(), rng.nextFloat(), rng.nextFloat()};
    mTetris.Mutate(nextSeed);
    mSnake.Mutate(nextSeed + 19u);
    mAquarium.Mutate(nextSeed + 31u);
    mGarden.Mutate(NextEntropySeed());
    mChristmas.Mutate(NextEntropySeed());
    mBreakout.Mutate(NextEntropySeed());
    mFireworks.seedOffset = static_cast<float>(NextEntropySeed() & 1023u) * 0.137f;
    TriggerKaleidoscopeMorph();
}

void EffectsEngine::SetParticleCount(uint32_t count) {
    if (count < kMinParticles) count = kMinParticles;
    if (count > kMaxParticles) count = kMaxParticles;
    mParticleCount = count;
}

void EffectsEngine::AdjustParticleCount(int delta) {
    int64_t next = static_cast<int64_t>(mParticleCount) + static_cast<int64_t>(delta);
    if (next < static_cast<int64_t>(kMinParticles)) next = kMinParticles;
    if (next > static_cast<int64_t>(kMaxParticles)) next = kMaxParticles;
    mParticleCount = static_cast<uint32_t>(next);
}

void EffectsEngine::SetTrailLevel(int lvl) {
    mTrailLevel = ((lvl % 4) + 4) % 4;
}

void EffectsEngine::CycleTrailLevel() {
    mTrailLevel = (mTrailLevel + 1) % 4;
}

void EffectsEngine::SetBloomLevel(int lvl) {
    mBloomLevel = ((lvl % 3) + 3) % 3;
}

void EffectsEngine::CycleBloomLevel() {
    mBloomLevel = (mBloomLevel + 1) % 3;
}

void EffectsEngine::SetPerfProfile(PerfProfile p) {
    mPerfProfile = p;
    if (p == PerfProfile::Eco) {
        SetParticleCount(50000);
        mRenderScaleMode = 0;
    } else if (p == PerfProfile::Balanced) {
        SetParticleCount(80000);
        mRenderScaleMode = 0;
    } else {
        SetParticleCount(150000);
        mRenderScaleMode = 0;
    }
    Resize(mWidth, mHeight);
}

const char* EffectsEngine::GetPerfProfileName() const {
    switch (mPerfProfile) {
        case PerfProfile::Eco:      return "ECO";
        case PerfProfile::Balanced: return "BAL";
        default:                    return "ULTRA";
    }
}

void EffectsEngine::SetRenderScaleMode(int pct) {
    if (pct != 0 && pct != 50 && pct != 67 && pct != 75 && pct != 100) pct = 0;
    mRenderScaleMode = pct;
    Resize(mWidth, mHeight);
}

int EffectsEngine::GetEffectiveRenderScalePct() const {
    if (mRenderScaleMode > 0) return mRenderScaleMode;
    if (mPerfProfile == PerfProfile::Eco) return 50;
    if (mPerfProfile == PerfProfile::Ultra) return 100;
    // Balanced: 67% on large / fullscreen (>= 1.2M px), 75% in normal window
    long long pixels = static_cast<long long>(mWidth) * static_cast<long long>(mHeight);
    return (pixels >= 1200000LL) ? 67 : 75;
}

float EffectsEngine::GetQualityFactor() const {
    if (mPerfProfile == PerfProfile::Eco) return 0.60f;
    if (mPerfProfile == PerfProfile::Balanced) return 0.82f;
    return 1.0f;
}

void EffectsEngine::ComputeRenderDimensions(int& outW, int& outH) const {
    int pct = GetEffectiveRenderScalePct();
    outW = std::max(320, (mWidth * pct) / 100);
    outH = std::max(180, (mHeight * pct) / 100);
}

void EffectsEngine::OnOrbitDrag(float dx, float dy) {
    mUserYawOffset += dx * 0.0065f;
    mUserPitchOffset = math3d::clamp(mUserPitchOffset + dy * 0.0055f, -1.25f, 1.25f);
}

void EffectsEngine::OnZoom(float wheelDelta) {
    mCamDist = math3d::clamp(mCamDist - wheelDelta * 1.35f, 6.5f, 64.0f);
}

void EffectsEngine::OnMouseGravity(bool active, bool repulse, float normX, float normY) {
    mMouseActive = active;
    mMouseRepulse = repulse;
    mMouseNormX = normX;
    mMouseNormY = normY;
}

void EffectsEngine::SetCameraAutoMode(CameraAutoMode mode) {
    if (mCamAutoMode == mode) return;
    mCamAutoMode = mode;
    if (mode != CameraAutoMode::Off) {
        mCamShotTimer = 0.0f;
        mCamShotBlend = 1.0f;
    }
}

void EffectsEngine::CycleCameraAutoMode() {
    int next = (static_cast<int>(mCamAutoMode) + 1) % 3;
    SetCameraAutoMode(static_cast<CameraAutoMode>(next));
}

const char* EffectsEngine::GetCameraAutoModeName() const {
    switch (mCamAutoMode) {
        case CameraAutoMode::Off:       return "OFF";
        case CameraAutoMode::Dynamic:   return "DYN";
        default:                        return "CINE";
    }
}

void EffectsEngine::NextCameraShot() {
    mCamShotPrev = mCamShotCurr;
    mCamShotCurr = (mCamShotCurr + 1) % 4;
    mCamShotBlend = 0.0f;
    mCamShotTimer = 0.0f;
}

void EffectsEngine::ResetUserCameraOffset() {
    mUserYawOffset = 0.0f;
    mUserPitchOffset = 0.0f;
    mCamDist = 15.5f;
}

bool EffectsEngine::IsCameraDirectorActiveForTheme(int themeIdx) const {
    if (mCamAutoMode == CameraAutoMode::Off) return false;
    if (mCamAutoScope == CameraAutoScope::AllThemes) return true;
    if (mCamAutoScope == CameraAutoScope::CoreThree) {
        return themeIdx == 14 || themeIdx == 17 || themeIdx == 19 || themeIdx == 20 || themeIdx == 21;
    }
    return themeIdx == 1 || themeIdx == 2 || themeIdx == 9 || themeIdx == 10 ||
           themeIdx == 11 || themeIdx == 12 || themeIdx == 13 || themeIdx == 14 ||
           themeIdx == 16 || themeIdx == 17 || themeIdx == 19 || themeIdx == 20 || themeIdx == 21;
}

void EffectsEngine::UpdateCameraDirector(float dt) {
    if (!IsCameraDirectorActiveForTheme(mTheme)) return;
    float spdMul = (mCamAutoSpeed == CameraAutoSpeed::Slow) ? 0.6f
                 : ((mCamAutoSpeed == CameraAutoSpeed::Fast) ? 1.5f : 1.0f);
    if (mCamAutoMode == CameraAutoMode::Dynamic) spdMul *= 1.25f;

    mCamDirectorTime += dt * spdMul;
    mCamYaw += dt * 0.16f * spdMul;
    mCamPitch = 0.22f + 0.18f * std::sin(mCamDirectorTime * 0.13f);

    if (mCamShotBlend < 1.0f) {
        mCamShotBlend = math3d::clamp(mCamShotBlend + dt * (0.34f * spdMul), 0.0f, 1.0f);
    }
    float shotDur = (mCamAutoMode == CameraAutoMode::Dynamic) ? 7.2f : 10.5f;
    mCamShotTimer += dt * spdMul;
    if (mCamShotTimer >= shotDur) {
        NextCameraShot();
    }
}

void EffectsEngine::UpdateProceduralParams(float dt) {
    float t = mTime;
    float k = math3d::clamp(dt * 1.8f, 0.0f, 1.0f);
    mParamsA.x = math3d::lerp(mParamsA.x, mTargetParamsA.x, k) + 0.04f * std::sin(t * 0.17f) * dt;
    mParamsA.y = math3d::lerp(mParamsA.y, mTargetParamsA.y, k) + 0.04f * std::cos(t * 0.13f) * dt;
    mParamsA.z = math3d::lerp(mParamsA.z, mTargetParamsA.z, k);
    mParamsA.w = math3d::lerp(mParamsA.w, mTargetParamsA.w, k);

    mParamsB.x = math3d::lerp(mParamsB.x, mTargetParamsB.x, k);
    mParamsB.y = math3d::lerp(mParamsB.y, mTargetParamsB.y, k);
    mParamsB.z = math3d::lerp(mParamsB.z, mTargetParamsB.z, k);
    mParamsB.w = math3d::lerp(mParamsB.w, mTargetParamsB.w, k);
}

void EffectsEngine::ComputeCamera(math3d::Vec3& outPos, math3d::Vec3& outFwd, math3d::Vec3& outRight,
                                  math3d::Vec3& outUp, math3d::Mat4& outViewProj, bool dxNdc) const {
    float aspect = static_cast<float>(mWidth) / static_cast<float>(std::max(mHeight, 1));
    float fovY = 2.0f * std::atan(0.72f);
    auto makeProj = [&](float f, float a, float zn, float zf) {
        return dxNdc ? math3d::Mat4::perspectiveDX(f, a, zn, zf) : math3d::Mat4::perspective(f, a, zn, zf);
    };

    struct CamShotPose {
        math3d::Vec3 pos;
        math3d::Vec3 target;
        float roll = 0.0f;
    };

    const bool active = IsCameraDirectorActiveForTheme(mTheme);
    const float t = mCamDirectorTime;
    const float dyn = (mCamAutoMode == CameraAutoMode::Dynamic) ? 1.35f : 1.0f;

    auto orbitPose = [](const math3d::Vec3& target, float yaw, float pitch, float dist, float roll = 0.0f) {
        float cp = std::cos(pitch);
        CamShotPose p;
        p.target = target;
        p.pos = {
            target.x + dist * cp * std::sin(yaw),
            target.y + dist * std::sin(pitch),
            target.z + dist * cp * std::cos(yaw)
        };
        p.roll = roll;
        return p;
    };

    auto evalShot = [&](int shot) -> CamShotPose {
        if (mTheme == 0) {
            if (!active) {
                return {
                    { math3d::clamp(mUserYawOffset, -1.2f, 1.2f) * 0.8f,
                      math3d::clamp(mUserPitchOffset, -1.0f, 1.0f) * 0.8f, 0.0f },
                    { mUserYawOffset * 2.5f, -mUserPitchOffset * 2.5f, 12.0f },
                    0.0f
                };
            }
            float amp = (shot == 1 || shot == 3) ? 1.25f * dyn : 1.0f;
            float camX = std::sin(t * 0.65f) * 0.55f * amp + math3d::clamp(mUserYawOffset, -1.2f, 1.2f) * 0.8f;
            float camY = std::cos(t * 0.52f) * 0.45f * amp + math3d::clamp(mUserPitchOffset, -1.0f, 1.0f) * 0.8f;
            float roll = std::sin(t * 0.42f) * (0.28f * ((shot == 2) ? 1.4f * dyn : 1.0f));
            return {
                { camX, camY, 0.0f },
                { std::sin(t * 0.65f + 0.9f) * 1.15f * amp + mUserYawOffset * 2.5f,
                  std::cos(t * 0.52f + 0.7f) * 0.95f * amp - mUserPitchOffset * 2.5f, 12.0f },
                roll
            };
        }

        if (mTheme == 8 || mTheme == 15 || mTheme == 21) {
            float halfH = (mTheme == 8) ? 10.7f : 11.2f;
            float halfW = (mTheme == 8) ? 18.6f : 19.6f;
            float minDistH = halfH / 0.72f;
            float minDistW = halfW / std::max(aspect * 0.72f, 0.35f);
            float baseDist = math3d::clamp(std::max(minDistH, minDistW), 10.5f, 38.0f);
            float shake = (mTheme == 15) ? mSnake.GetCameraShake()
                        : ((mTheme == 21) ? mBreakout.GetCameraShake() : mTetris.GetCameraShake());
            float extraShake = std::max(0.0f, shake - 0.35f);
            float baseAmp = (mTheme == 21) ? (shake * 0.28f) : (shake * 0.45f);
            float boostAmp = (mTheme == 21) ? 0.0f : (extraShake * (0.95f + 0.85f * extraShake));
            float sx = std::sin(mTime * 57.0f) * baseAmp + (std::sin(mTime * 71.0f) * 0.70f + std::sin(mTime * 113.0f) * 0.30f) * boostAmp;
            float sy = std::cos(mTime * 63.0f) * baseAmp + (std::cos(mTime * 83.0f) * 0.70f + std::sin(mTime * 127.0f) * 0.30f) * boostAmp;
            float shakeRoll = (mTheme == 21) ? 0.0f : (std::sin(mTime * 61.0f) * extraShake * 0.068f);
            float shakeKickZ = (mTheme == 21) ? 0.0f : (extraShake * 1.45f);
            math3d::Vec3 tgt{ sx * 0.3f, sy * 0.3f, 0.0f };
            if (!active) {
                float idlePitch = (mTheme == 21) ? -0.10f : 0.0f;
                CamShotPose mp = orbitPose(tgt, 0.0f, idlePitch, std::max(8.5f, baseDist - shakeKickZ), shakeRoll);
                mp.pos.x += sx * 1.15f;
                mp.pos.y += sy * 1.15f;
                return mp;
            }
            float yaw = 0.0f, pitch = 0.0f, distMul = 1.0f, roll = 0.0f;
            if (shot == 0) {
                yaw = std::sin(t * 0.32f) * 0.16f * dyn;
                pitch = ((mTheme == 21) ? -0.10f : 0.0f) + std::cos(t * 0.24f) * 0.08f * dyn;
            } else if (shot == 1) {
                yaw = 0.24f * dyn + std::sin(t * 0.28f) * 0.10f;
                pitch = 0.14f + std::cos(t * 0.22f) * 0.06f;
                distMul = 0.92f;
                roll = std::sin(t * 0.30f) * ((mTheme == 21) ? 0.025f : 0.04f) * dyn;
            } else if (shot == 2) {
                yaw = ((mTheme == 21) ? -0.12f : -0.22f) * dyn + std::sin(t * 0.26f) * 0.10f;
                pitch = ((mTheme == 21) ? -0.24f : -0.10f) + std::sin(t * 0.20f) * 0.08f;
                distMul = 0.90f;
            } else {
                yaw = std::sin(t * 0.22f) * 0.28f * dyn;
                pitch = 0.18f * std::cos(t * 0.19f);
                distMul = 1.04f;
            }
            float kickDist = std::max(8.5f, baseDist * distMul - shakeKickZ);
            CamShotPose p = orbitPose(tgt, yaw, pitch, kickDist, roll + shakeRoll);
            p.pos.x += sx * 1.15f;
            p.pos.y += sy * 1.15f;
            return p;
        }

        if (mTheme == 10 || mTheme == 13) {
            float baseY = (mTheme == 13) ? 0.6f : 1.8f;
            float tgtY = (mTheme == 13) ? 0.2f : 1.0f;
            if (!active) {
                return { {0.0f, baseY, 12.0f}, {0.0f, tgtY, -14.0f}, 0.0f };
            }
            if (shot == 0) {
                float sx = std::sin(t * 0.45f) * 1.6f * dyn;
                float sy = baseY + std::cos(t * 0.38f) * 0.7f * dyn;
                return { {sx, sy, 12.0f}, {sx * 0.3f, tgtY, -14.0f}, std::sin(t * 0.35f) * 0.09f * dyn };
            } else if (shot == 1) {
                float sx = std::sin(t * 0.38f) * 3.8f * dyn;
                float sy = baseY + 0.6f + std::sin(t * 0.42f) * 0.8f;
                return { {sx, sy, 11.2f}, {sx * 0.45f, tgtY + 0.2f, -14.0f}, -sx * 0.032f * dyn };
            } else if (shot == 2) {
                float sx = std::cos(t * 0.30f) * 2.4f;
                float sy = ((mTheme == 13) ? 4.2f : 5.2f) + std::sin(t * 0.25f) * 0.6f;
                return { {sx, sy, 13.5f}, {sx * 0.2f, tgtY - 0.6f, -14.0f}, std::cos(t * 0.28f) * 0.06f * dyn };
            } else {
                float sx = std::sin(t * 0.52f) * 2.2f * dyn;
                float sy = baseY - 0.1f + std::cos(t * 0.48f) * 0.9f;
                return { {sx, sy, 10.5f}, {sx * 0.25f, tgtY + 0.4f, -14.0f}, std::sin(t * 0.45f) * 0.12f * dyn };
            }
        }

        if (mTheme == 14) {
            // 3D Neon Fireworks: 4 cinematic festival shots
            if (!active) {
                return { {0.0f, 0.5f, 20.0f}, {0.0f, 4.0f, 0.0f}, 0.0f };
            }
            if (shot == 0) {
                // Low hero upward vista
                float yaw = std::sin(t * 0.18f) * 0.42f * dyn;
                float r = 20.5f;
                return { {std::sin(yaw) * r, -0.4f + std::sin(t * 0.22f) * 0.9f, std::cos(yaw) * r},
                         {0.0f, 4.8f, 0.0f}, 0.0f };
            } else if (shot == 1) {
                // Mid-air 360 degree wide orbit
                float yaw = t * 0.28f * dyn;
                float r = 18.2f;
                return { {std::sin(yaw) * r, 4.6f + std::sin(t * 0.24f) * 1.4f, std::cos(yaw) * r},
                         {0.0f, 4.5f, 0.0f}, std::sin(t * 0.20f) * 0.05f * dyn };
            } else if (shot == 2) {
                // Burst-core dolly-in through sparks
                float yaw = -0.50f + std::sin(t * 0.22f) * 0.55f * dyn;
                float r = 11.8f + std::sin(t * 0.26f) * 1.8f;
                return { {std::sin(yaw) * r, 3.2f + std::cos(t * 0.22f) * 1.5f, std::cos(yaw) * r},
                         {std::sin(t * 0.20f) * 2.0f, 5.2f, 0.0f}, std::sin(t * 0.25f) * 0.09f * dyn };
            } else {
                // High crane aerial overview
                float yaw = 0.45f + std::cos(t * 0.17f) * 0.48f * dyn;
                float r = 22.0f;
                return { {std::sin(yaw) * r, 11.0f + std::sin(t * 0.20f) * 1.2f, std::cos(yaw) * r},
                         {0.0f, 3.6f, 0.0f}, 0.0f };
            }
        }

        if (mTheme == 16) {
            // Gargantua Black Hole: 4 dramatic lensing perspectives
            math3d::Vec3 tgt{0.0f, 0.0f, 0.0f};
            if (!active) return orbitPose(tgt, 0.25f, 0.22f, 15.5f);
            if (shot == 0) {
                return orbitPose(tgt, t * 0.20f, 0.10f + std::sin(t * 0.18f) * 0.05f, 14.0f, 0.04f * std::sin(t * 0.2f) * dyn);
            } else if (shot == 1) {
                return orbitPose(tgt, t * 0.24f + 0.7f, 0.78f + std::cos(t * 0.16f) * 0.10f, 16.5f);
            } else if (shot == 2) {
                return orbitPose(tgt, t * 0.30f + 1.5f, -0.20f + std::sin(t * 0.20f) * 0.14f,
                                 9.6f + std::sin(t * 0.25f) * 1.2f, 0.14f * std::sin(t * 0.22f) * dyn);
            } else {
                return orbitPose(tgt, t * 0.16f - 0.6f, 0.32f + std::sin(t * 0.15f) * 0.12f, 20.0f);
            }
        }

        if (mTheme == 17) {
            // Cyber Neon Aquarium: 4 underwater camera shots scaled dynamically by Tank Size
            float ts = mAquarium.GetTankScale();
            math3d::Vec3 tgt{0.0f, -0.3f, -1.2f * ts};
            if (!active) return orbitPose(tgt, 0.0f, 0.06f, 22.0f * ts);
            if (shot == 0) {
                float yaw = std::sin(t * 0.18f) * 0.42f * dyn;
                float pitch = 0.06f + std::cos(t * 0.15f) * 0.08f;
                return orbitPose(tgt, yaw, pitch, 22.0f * ts);
            } else if (shot == 1) {
                // Dive inside schooling neon fish
                float x = std::sin(t * 0.25f) * 6.8f * ts * dyn;
                return { {x, -0.5f + std::cos(t * 0.21f) * 2.2f * ts, 10.2f * ts + std::sin(t * 0.17f) * 1.8f},
                         {-x * 0.32f, -0.4f, -4.5f * ts}, std::sin(t * 0.23f) * 0.07f * dyn };
            } else if (shot == 2) {
                // Low seabed skim near starfish, octopus & swaying kelp forest
                return { {std::cos(t * 0.22f) * 8.2f * ts * dyn, -4.4f + std::sin(t * 0.28f) * 0.5f, 13.5f * ts + std::sin(t * 0.19f) * 1.5f},
                         {0.0f, 0.2f, -4.0f * ts}, std::cos(t * 0.20f) * 0.05f * dyn };
            } else {
                // Elevated 3/4 wide ocean panorama crane angle
                float yaw = 0.62f + std::sin(t * 0.19f) * 0.30f * dyn;
                float r = 21.0f * ts;
                return { {std::sin(yaw) * r, 4.8f * ts + std::cos(t * 0.18f) * 1.0f, std::cos(yaw) * r},
                         {0.0f, -1.2f, -1.8f * ts}, 0.0f };
            }
        }

        if (mTheme == 18) {
            // Dream Kaleidoscope: symmetric breathing dolly + silky roll
            math3d::Vec3 tgt{0.0f, 0.0f, 0.0f};
            if (!active) return orbitPose(tgt, 0.0f, 0.0f, 15.0f, 0.0f);
            float yaw = std::sin(t * 0.12f) * 0.20f * dyn;
            float pitch = std::cos(t * 0.09f) * 0.12f * dyn;
            float dist = (shot == 1) ? (12.6f + std::sin(t * 0.25f) * 1.0f)
                       : ((shot == 3) ? (16.8f + std::cos(t * 0.18f) * 1.0f)
                       : (15.0f + std::sin(t * 0.20f) * 1.2f));
            float roll = std::sin(t * 0.17f) * 0.26f * dyn;
            return orbitPose(tgt, yaw, pitch, dist, roll);
        }

        if (mTheme == 19) {
            // Blooming Garden: 4 meadow & flower-sea camera shots
            if (!active) {
                float yaw = 0.0f, pitch = 0.11f, cp = std::cos(pitch);
                return { {12.2f * cp * std::sin(yaw), -3.0f + 12.2f * std::sin(pitch), 12.2f * cp * std::cos(yaw)},
                         {0.0f, -2.9f, -6.5f}, 0.0f };
            }
            if (shot == 0) {
                // Full flower-sea valley sweep
                float yaw = std::sin(t * 0.15f) * 0.32f * dyn;
                float pitch = 0.11f + std::cos(t * 0.12f) * 0.04f;
                float cp = std::cos(pitch);
                return { {12.2f * cp * std::sin(yaw), -3.0f + 12.2f * std::sin(pitch), 12.2f * cp * std::cos(yaw)},
                         {0.0f, -2.9f, -6.5f}, 0.0f };
            } else if (shot == 1) {
                // Butterfly low-skim glide over blooms
                float x = std::sin(t * 0.24f) * 6.2f * dyn;
                return { {x, -2.9f + std::sin(t * 0.32f) * 0.45f, 7.6f + std::cos(t * 0.18f) * 1.8f},
                         {x * 0.30f, -2.6f, -9.5f}, std::sin(t * 0.24f) * 0.06f * dyn };
            } else if (shot == 2) {
                // Foreground bee & blossom close-up
                float x = -2.0f + std::sin(t * 0.20f) * 4.8f * dyn;
                return { {x, -2.2f + std::cos(t * 0.22f) * 0.40f, 6.4f + std::cos(t * 0.16f) * 1.2f},
                         {std::sin(t * 0.20f) * 2.0f, -3.5f, -2.2f}, 0.0f };
            } else {
                // Elevated hillside flower-sea crane panorama
                return { {std::cos(t * 0.14f) * 7.2f * dyn, 2.4f + std::sin(t * 0.16f) * 0.7f, 14.2f},
                         {0.0f, -3.4f, -10.5f}, 0.0f };
            }
        }

        if (mTheme == 20) {
            // Merry Max Christmas Night: 4 eye-level immersive shots blending cozy village & starry sky
            if (!active) {
                return { {0.0f, -3.8f, 11.2f}, {0.0f, -1.6f, -6.5f}, 0.0f };
            }
            if (shot == 0) {
                // Eye-level plaza panorama: hero tree, glowing cabins, bunnies, owls + moon & Santa sky
                float yaw = std::sin(t * 0.14f) * 0.34f * dyn;
                float r = 11.8f;
                return { {std::sin(yaw) * r, -3.5f + std::cos(t * 0.13f) * 0.35f, -0.8f + std::cos(yaw) * r},
                         {0.0f, -1.3f, -6.0f}, 0.0f };
            } else if (shot == 1) {
                // Low foreground wildlife, candy canes, gifts & blinking owls gliding tree-to-tree
                float x = std::sin(t * 0.22f) * 6.8f * dyn;
                return { {x, -4.65f + std::sin(t * 0.28f) * 0.25f, 7.4f + std::cos(t * 0.17f) * 1.4f},
                         {x * 0.30f, -3.55f, -5.8f}, std::sin(t * 0.20f) * 0.03f * dyn };
            } else if (shot == 2) {
                // Eye-level cozy cabin track: hearth windows, rising chimney smoke, porch pet & starry ridge
                float x = -6.5f + std::sin(t * 0.19f) * 3.4f * dyn;
                return { {x, -4.0f + std::cos(t * 0.21f) * 0.30f, 6.8f + std::sin(t * 0.15f) * 1.2f},
                         {-4.2f + std::sin(t * 0.16f) * 4.2f, -2.0f, -5.0f}, 0.0f };
            } else {
                // Wide immersive upward-tilted vista: glowing tree forest, moon, Santa, meteors & comet
                float yaw = std::cos(t * 0.15f) * 0.38f * dyn;
                return { {std::sin(yaw) * 13.0f, -2.2f, 13.0f},
                         {std::sin(yaw * 0.5f) * 2.8f, 1.6f, -16.0f}, 0.0f };
            }
        }

        // General 3D Orbital / Particle / Physics / Space themes (1..7, 9, 11, 12)
        math3d::Vec3 tgt{0.0f, 0.0f, 0.0f};
        if (!active) return orbitPose(tgt, 0.25f, 0.22f, 15.5f, 0.0f);
        if (shot == 0) {
            return orbitPose(tgt, mCamYaw, mCamPitch, 15.5f, std::sin(t * 0.25f) * 0.12f * dyn);
        } else if (shot == 1) {
            return orbitPose(tgt, mCamYaw * 1.25f, 0.05f + 0.25f * std::cos(t * 0.19f),
                             9.8f + 1.4f * std::sin(t * 0.22f), 0.15f * std::sin(t * 0.24f) * dyn);
        } else if (shot == 2) {
            return orbitPose(tgt, mCamYaw * 0.90f + 0.8f, 0.82f + 0.12f * std::sin(t * 0.16f), 16.8f, 0.0f);
        } else {
            return orbitPose(tgt, -mCamYaw * 0.85f + 1.6f, -0.46f + 0.12f * std::cos(t * 0.20f),
                             12.8f, -0.08f * std::cos(t * 0.22f) * dyn);
        }
    };

    CamShotPose pose = evalShot(mCamShotCurr);
    if (active && mCamShotBlend < 0.999f && mCamShotPrev != mCamShotCurr) {
        CamShotPose prevPose = evalShot(mCamShotPrev);
        float u = math3d::clamp(mCamShotBlend, 0.0f, 1.0f);
        float w = u * u * u * (u * (u * 6.0f - 15.0f) + 10.0f);
        pose.pos = math3d::lerp(prevPose.pos, pose.pos, w);
        pose.target = math3d::lerp(prevPose.target, pose.target, w);
        pose.roll = math3d::lerp(prevPose.roll, pose.roll, w);
    }

    // Apply user LMB orbit + wheel zoom cleanly on top of any pose (except Theme 0 Z=0 tunnel lock)
    if (mTheme != 0) {
        math3d::Vec3 offset = pose.pos - pose.target;
        float dist = std::max(math3d::length(offset), 0.1f);
        float zoomMul = math3d::clamp(1.0f + (mCamDist - 15.5f) * 0.055f, 0.45f, 3.60f);
        float baseYaw = std::atan2(offset.x, offset.z);
        float basePitch = std::asin(math3d::clamp(offset.y / dist, -0.999f, 0.999f));
        float totalYaw = baseYaw + mUserYawOffset;
        float totalPitch = math3d::clamp(basePitch + mUserPitchOffset, -1.35f, 1.35f);
        float finalDist = math3d::clamp(dist * zoomMul, 3.0f, 96.0f);
        float cp = std::cos(totalPitch);
        pose.pos = {
            pose.target.x + finalDist * cp * std::sin(totalYaw),
            pose.target.y + finalDist * std::sin(totalPitch),
            pose.target.z + finalDist * cp * std::cos(totalYaw)
        };
        if (mTheme == 19) {
            // Keep Garden camera above sloped meadow even under manual pitch/zoom
            float hillRise = std::max(0.0f, -4.0f - pose.pos.z) * 0.14f;
            float minCamY = -5.6f + hillRise;
            if (pose.pos.y < minCamY) pose.pos.y = minCamY;
        }
        if (mTheme == 20) {
            float hillRise = std::max(0.0f, -4.0f - pose.pos.z) * 0.13f;
            float minCamY = -5.4f + hillRise;
            if (pose.pos.y < minCamY) pose.pos.y = minCamY;
        }
    }

    outPos = pose.pos;
    outFwd = math3d::normalize(pose.target - pose.pos);
    math3d::Vec3 baseUp{0.0f, 1.0f, 0.0f};
    if (std::fabs(outFwd.y) > 0.98f) baseUp = {0.0f, 0.0f, -1.0f};
    outRight = math3d::normalize(math3d::cross(outFwd, baseUp));
    outUp = math3d::cross(outRight, outFwd);
    if (std::fabs(pose.roll) > 1e-5f) {
        float cr = std::cos(pose.roll), sr = std::sin(pose.roll);
        math3d::Vec3 rolledRight = outRight * cr + outUp * sr;
        math3d::Vec3 rolledUp = -outRight * sr + outUp * cr;
        outRight = rolledRight;
        outUp = rolledUp;
    }
    outViewProj = makeProj(fovY, aspect, 0.1f, 280.0f) * math3d::Mat4::lookAt(outPos, pose.target, outUp);
}

void EffectsEngine::GetBlendedPalette(math3d::Vec3& a, math3d::Vec3& b, math3d::Vec3& c, math3d::Vec3& d) const {
    const PaletteDef& pCur = kPalettes[mPalette];
    const PaletteDef& pPrev = kPalettes[mPrevPalette];
    float t = math3d::smoothstep(0.0f, 1.0f, mPaletteTransition);
    a = math3d::lerp(pPrev.a, pCur.a, t);
    b = math3d::lerp(pPrev.b, pCur.b, t);
    c = math3d::lerp(pPrev.c, pCur.c, t);
    d = math3d::lerp(pPrev.d, pCur.d, t);
}

const char* EffectsEngine::GetThemeName(int idx) const {
    if (idx < 0 || idx >= kThemeCount) return "";
    return kThemeNames[idx];
}

const char* EffectsEngine::GetPaletteName(int idx) const {
    if (idx < 0 || idx >= kPaletteCount) return "";
    return kPalettes[idx].name;
}

namespace {
static float KaleidoPaceScale(KaleidoscopePace p) {
    if (p == KaleidoscopePace::Dreamy) return 0.65f;
    if (p == KaleidoscopePace::VividFast) return 1.80f;
    return 1.15f;
}

static float KaleidoCycleDur(KaleidoscopePace p) {
    if (p == KaleidoscopePace::Dreamy) return 9.0f;
    if (p == KaleidoscopePace::VividFast) return 3.6f;
    return 5.8f;
}

static int PickKaleidoFolds(math3d::Rng& rng, int forced, int avoid) {
    if (forced > 0) return forced;
    static const int kFolds[7] = { 5, 6, 7, 8, 9, 10, 12 };
    int idx = static_cast<int>(rng.nextU32() % 7u);
    int picked = kFolds[idx];
    if (picked == avoid) picked = kFolds[(idx + 2) % 7];
    return picked;
}

static int PickKaleidoStyle(math3d::Rng& rng, KaleidoscopeStyle mode, int avoid) {
    if (mode != KaleidoscopeStyle::AutoMorph) return static_cast<int>(mode);
    int s = static_cast<int>(rng.nextU32() % 6u);
    if (s == avoid) s = (s + 1 + static_cast<int>(rng.nextU32() % 5u)) % 6;
    return s;
}

static int PickKaleidoTopo(math3d::Rng& rng, int avoid) {
    int t = static_cast<int>(rng.nextU32() % 4u);
    if (t == avoid) t = (t + 1) % 4;
    return t;
}
} // namespace

void EffectsEngine::SetKaleidoscopeStyle(KaleidoscopeStyle s) {
    mKaleido.mode = s;
    if (s != KaleidoscopeStyle::AutoMorph) {
        int want = static_cast<int>(s);
        if (mKaleido.styleBlend <= 0.01f) {
            mKaleido.styleB = want;
            float cycleDur = KaleidoCycleDur(mKaleido.pace);
            mKaleido.morphTimer = std::max(mKaleido.morphTimer, cycleDur * 0.35f);
            mKaleido.morphSpeedBoost = std::max(mKaleido.morphSpeedBoost, 2.0f);
        } else {
            mKaleido.morphSpeedBoost = std::max(mKaleido.morphSpeedBoost, 2.4f);
        }
    }
}

void EffectsEngine::SetKaleidoscopeFolds(int folds) {
    mKaleido.forcedFolds = folds;
    if (folds > 0) {
        if (mKaleido.styleBlend <= 0.01f) {
            mKaleido.foldsB = folds;
            float cycleDur = KaleidoCycleDur(mKaleido.pace);
            mKaleido.morphTimer = std::max(mKaleido.morphTimer, cycleDur * 0.35f);
            mKaleido.morphSpeedBoost = std::max(mKaleido.morphSpeedBoost, 2.0f);
        } else {
            mKaleido.morphSpeedBoost = std::max(mKaleido.morphSpeedBoost, 2.4f);
        }
    }
}

void EffectsEngine::TriggerKaleidoscopeMorph() {
    math3d::Rng rng(mKaleido.rngState ^ (mSeed * 2654435761u + 0x9E3779B9u));
    static const float kBaseVel[4] = { 0.78f, 0.58f, 0.46f, 0.66f };
    for (int i = 0; i < 4; ++i) {
        mKaleido.targetDnaVel[i] = kBaseVel[i] * rng.range(0.85f, 1.40f);
    }
    if (mKaleido.styleBlend <= 0.01f) {
        mKaleido.styleB = PickKaleidoStyle(rng, mKaleido.mode, mKaleido.styleA);
        mKaleido.foldsB = PickKaleidoFolds(rng, mKaleido.forcedFolds, mKaleido.foldsA);
        mKaleido.topoB = PickKaleidoTopo(rng, mKaleido.topoA);
        float cycleDur = KaleidoCycleDur(mKaleido.pace);
        mKaleido.morphTimer = cycleDur * 0.35f;
        mKaleido.morphSpeedBoost = 1.8f;
    } else {
        mKaleido.morphSpeedBoost = 2.4f;
    }
    mKaleido.rngState = rng.nextU32();
    mKaleido.bloomBurst = 0.85f;
}

void EffectsEngine::UpdateKaleidoscope(float dt) {
    float paceScale = KaleidoPaceScale(mKaleido.pace);
    float cycleDur = KaleidoCycleDur(mKaleido.pace);

    float vk = math3d::clamp(dt * 1.8f, 0.0f, 1.0f);
    for (int i = 0; i < 4; ++i) {
        mKaleido.dnaVel[i] = math3d::lerp(mKaleido.dnaVel[i], mKaleido.targetDnaVel[i], vk);
        mKaleido.dna[i] += dt * paceScale * mKaleido.dnaVel[i];
    }
    mKaleido.bloomBurst = std::max(0.0f, mKaleido.bloomBurst - dt * 0.9f);
    mKaleido.morphSpeedBoost = math3d::lerp(mKaleido.morphSpeedBoost, 1.0f, math3d::clamp(dt * 2.2f, 0.0f, 1.0f));

    float tx = mMouseActive ? mMouseNormX : 0.0f;
    float ty = mMouseActive ? mMouseNormY : 0.0f;
    float lk = math3d::clamp(dt * 4.0f, 0.0f, 1.0f);
    mKaleido.mouseShiftX = math3d::lerp(mKaleido.mouseShiftX, tx, lk);
    mKaleido.mouseShiftY = math3d::lerp(mKaleido.mouseShiftY, ty, lk);

    mKaleido.morphTimer += dt * mKaleido.morphSpeedBoost;
    float phase = math3d::clamp(mKaleido.morphTimer / cycleDur, 0.0f, 1.0f);
    mKaleido.styleBlend = (phase <= 0.35f) ? 0.0f : math3d::smoothstep(0.35f, 1.0f, phase);

    if (mKaleido.morphTimer >= cycleDur) {
        mKaleido.morphTimer -= cycleDur;
        mKaleido.styleA = mKaleido.styleB;
        mKaleido.foldsA = mKaleido.foldsB;
        mKaleido.topoA = mKaleido.topoB;
        mKaleido.styleBlend = 0.0f;

        math3d::Rng rng(mKaleido.rngState);
        mKaleido.styleB = PickKaleidoStyle(rng, mKaleido.mode, mKaleido.styleA);
        mKaleido.foldsB = PickKaleidoFolds(rng, mKaleido.forcedFolds, mKaleido.foldsA);
        mKaleido.topoB = PickKaleidoTopo(rng, mKaleido.topoA);
        static const float kBaseVel[4] = { 0.78f, 0.58f, 0.46f, 0.66f };
        for (int i = 0; i < 4; ++i) {
            mKaleido.targetDnaVel[i] = kBaseVel[i] * rng.range(0.80f, 1.35f);
        }
        mKaleido.rngState = rng.nextU32();
    }
}

void EffectsEngine::FillKaleidoscopeBursts(math3d::Vec4 out[4]) const {
    out[0] = { static_cast<float>(mKaleido.styleA), static_cast<float>(mKaleido.styleB),
               mKaleido.styleBlend, static_cast<float>(mKaleido.foldsA) };
    out[1] = { mKaleido.dna[0], mKaleido.dna[1], mKaleido.dna[2], mKaleido.dna[3] };
    out[2] = { static_cast<float>(mKaleido.foldsB), static_cast<float>(mKaleido.topoA),
               static_cast<float>(mKaleido.topoB), mKaleido.bloomBurst };
    out[3] = { mKaleido.mouseShiftX, mKaleido.mouseShiftY,
               static_cast<float>(static_cast<int>(mKaleido.colorMode)),
               KaleidoPaceScale(mKaleido.pace) };
}

const char* EffectsEngine::GetKaleidoscopeStyleName() const {
    int active = (mKaleido.styleBlend > 0.5f) ? mKaleido.styleB : mKaleido.styleA;
    static const char* kNames[6] = {
        "STAINED GLASS",
        "SACRED LOTUS",
        "MOBIUS FRACTAL",
        "PEACOCK LACE",
        "CRYSTAL PRISM",
        "OPAL SILK"
    };
    const char* name = (active >= 0 && active < 6) ? kNames[active] : "DREAM";
    if (mKaleido.mode == KaleidoscopeStyle::AutoMorph) {
        static char buf[48];
        std::snprintf(buf, sizeof(buf), "AUTO:%s", name);
        return buf;
    }
    return name;
}

const char* EffectsEngine::GetKaleidoscopePaceName() const {
    if (mKaleido.pace == KaleidoscopePace::Dreamy) return "DREAMY";
    if (mKaleido.pace == KaleidoscopePace::VividFast) return "FAST";
    return "FLOW";
}

const char* EffectsEngine::GetKaleidoscopeColorModeName() const {
    if (mKaleido.colorMode == KaleidoscopeColorMode::PaletteSync) return "PALETTE";
    if (mKaleido.colorMode == KaleidoscopeColorMode::JewelGlass) return "JEWEL";
    return "IRIDESCENT";
}

int EffectsEngine::GetFireworksShellCount() const {
    if (mFireworks.density == FireworksDensity::Standard) return 28;
    if (mFireworks.density == FireworksDensity::GrandFinale) return 68;
    return 44;
}

const char* EffectsEngine::GetFireworksStyleName() const {
    static const char* kFwNames[7] = {
        "ALL 12 MIX",
        "PINWHEEL SHOW",
        "SILVER BLOSSOM",
        "STARLIGHT SHOW",
        "CHRYS & WILLOW",
        "HEART & BUTTERFLY",
        "FINALE SPECIALS"
    };
    int idx = static_cast<int>(mFireworks.styleMode);
    return (idx >= 0 && idx < 7) ? kFwNames[idx] : "ALL 12 MIX";
}

const char* EffectsEngine::GetFireworksTempoName() const {
    if (mFireworks.tempo == FireworksTempo::Slow) return "SLOW";
    if (mFireworks.tempo == FireworksTempo::Rapid) return "RAPID";
    return "NORMAL";
}

const char* EffectsEngine::GetFireworksColorModeName() const {
    if (mFireworks.colorMode == FireworksColorMode::GoldSilverGala) return "GOLD&SILVER";
    if (mFireworks.colorMode == FireworksColorMode::PaletteSync) return "PALETTE";
    return "RAINBOW";
}

void EffectsEngine::TriggerFireworksFinale() {
    mFireworks.finalePulse = 1.0f;
    mFireworks.seedOffset = static_cast<float>(NextEntropySeed() & 1023u) * 0.137f;
}

void EffectsEngine::UpdateFireworks(float dt) {
    mFireworks.finalePulse = std::max(0.0f, mFireworks.finalePulse - dt * 0.40f);
}

void EffectsEngine::FillFireworksBursts(math3d::Vec4 out[4]) const {
    float tempoMul = (mFireworks.tempo == FireworksTempo::Slow) ? 0.75f
                   : ((mFireworks.tempo == FireworksTempo::Rapid) ? 1.35f : 1.0f);
    float sparkleMul = (mFireworks.sparkle == FireworksSparkle::Soft) ? 0.65f
                     : ((mFireworks.sparkle == FireworksSparkle::HyperDiamond) ? 1.55f : 1.0f);
    out[0] = {
        static_cast<float>(GetFireworksShellCount()),
        static_cast<float>(static_cast<int>(mFireworks.styleMode)),
        tempoMul,
        mFireworks.finalePulse
    };
    out[1] = {
        sparkleMul,
        static_cast<float>(static_cast<int>(mFireworks.colorMode)),
        mFireworks.seedOffset,
        0.0f
    };
    out[2] = { 0.0f, 0.0f, 0.0f, 0.0f };
    out[3] = { 0.0f, 0.0f, 0.0f, 0.0f };
}

void EffectsEngine::CycleHdrMode() {
    int next = (static_cast<int>(mHdrMode) + 1) % 3;
    SetHdrMode(static_cast<HdrMode>(next));
}

const char* EffectsEngine::GetHdrModeName() const {
    if (mHdrMode == HdrMode::Off) return "SDR";
    if (mHdrNativeActive) {
        return (mHdrMode == HdrMode::Hyper) ? "scRGB+" : "scRGB";
    }
    return (mHdrMode == HdrMode::Hyper) ? "HYPER" : "HDR";
}
