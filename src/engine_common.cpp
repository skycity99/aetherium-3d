#include "engine.h"
#include <algorithm>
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
    "GARGANTUA BLACK HOLE"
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

void EffectsEngine::MutateParameters() {
    ++mSeed;
    math3d::Rng rng(mSeed * 2654435761u + 17u);
    mTargetParamsA = {rng.nextFloat(), rng.nextFloat(), rng.nextFloat(), rng.range(0.25f, 0.95f)};
    mTargetParamsB = {rng.nextFloat(), rng.nextFloat(), rng.nextFloat(), rng.nextFloat()};
    mTetris.Mutate(mSeed);
    mSnake.Mutate(mSeed + 19u);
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
    mCamDist = math3d::clamp(mCamDist - wheelDelta * 1.15f, 6.5f, 34.0f);
}

void EffectsEngine::OnMouseGravity(bool active, bool repulse, float normX, float normY) {
    mMouseActive = active;
    mMouseRepulse = repulse;
    mMouseNormX = normX;
    mMouseNormY = normY;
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

    if (mTheme == 0) {
        float camX = std::sin(mTime * 0.65f) * 0.55f + math3d::clamp(mUserYawOffset, -1.2f, 1.2f) * 0.8f;
        float camY = std::cos(mTime * 0.52f) * 0.45f + math3d::clamp(mUserPitchOffset, -1.0f, 1.0f) * 0.8f;
        outPos = {camX, camY, 0.0f};
        math3d::Vec3 target = {
            std::sin(mTime * 0.65f + 0.9f) * 1.15f + mUserYawOffset * 2.5f,
            std::cos(mTime * 0.52f + 0.7f) * 0.95f - mUserPitchOffset * 2.5f,
            12.0f
        };
        float roll = std::sin(mTime * 0.42f) * 0.28f;
        math3d::Vec3 up = {std::sin(roll), std::cos(roll), 0.0f};
        outFwd = math3d::normalize(target - outPos);
        outRight = math3d::normalize(math3d::cross(outFwd, up));
        outUp = math3d::cross(outRight, outFwd);
        outViewProj = makeProj(fovY, aspect, 0.1f, 160.0f) * math3d::Mat4::lookAt(outPos, target, outUp);
        return;
    }

    if (mTheme == 8 || mTheme == 15) {
        float halfH = (mTheme == 15) ? 11.2f : 10.7f;
        float halfW = (mTheme == 15) ? 19.6f : 18.6f;
        float minDistH = halfH / 0.72f;
        float minDistW = halfW / std::max(aspect * 0.72f, 0.35f);
        float baseDist = std::max(minDistH, minDistW) + (mCamDist - 15.5f) * 0.6f;
        baseDist = math3d::clamp(baseDist, 10.5f, 38.0f);

        float swayYaw = std::sin(mTime * 0.32f) * 0.14f + mUserYawOffset;
        float swayPitch = std::cos(mTime * 0.24f) * 0.07f + math3d::clamp(mUserPitchOffset, -1.1f, 1.1f);
        float shake = (mTheme == 15) ? mSnake.GetCameraShake() : mTetris.GetCameraShake();
        float sx = std::sin(mTime * 57.0f) * shake * 0.45f;
        float sy = std::cos(mTime * 63.0f) * shake * 0.45f;

        float cp = std::cos(swayPitch);
        outPos = {
            baseDist * cp * std::sin(swayYaw) + sx,
            baseDist * std::sin(swayPitch) + sy,
            baseDist * cp * std::cos(swayYaw)
        };
        math3d::Vec3 target{sx * 0.3f, sy * 0.3f, 0.0f};
        math3d::Vec3 upHint{0.0f, 1.0f, 0.0f};
        outFwd = math3d::normalize(target - outPos);
        outRight = math3d::normalize(math3d::cross(outFwd, upHint));
        outUp = math3d::cross(outRight, outFwd);
        outViewProj = makeProj(fovY, aspect, 0.1f, 160.0f) * math3d::Mat4::lookAt(outPos, target, outUp);
        return;
    }

    if (mTheme == 10 || mTheme == 13) {
        float sx = std::sin(mTime * 0.45f) * 1.4f + math3d::clamp(mUserYawOffset, -1.6f, 1.6f) * 1.5f;
        float sy = (mTheme == 13 ? 0.6f : 1.8f) + std::cos(mTime * 0.38f) * 0.6f - math3d::clamp(mUserPitchOffset, -1.0f, 1.0f) * 1.5f;
        outPos = {sx, sy, 12.0f};
        math3d::Vec3 target{sx * 0.3f + mUserYawOffset * 4.0f, (mTheme == 13 ? 0.2f : 1.0f) - mUserPitchOffset * 4.0f, -14.0f};
        float roll = std::sin(mTime * 0.35f) * 0.08f;
        math3d::Vec3 upHint{std::sin(roll), std::cos(roll), 0.0f};
        outFwd = math3d::normalize(target - outPos);
        outRight = math3d::normalize(math3d::cross(outFwd, upHint));
        outUp = math3d::cross(outRight, outFwd);
        outViewProj = makeProj(fovY, aspect, 0.1f, 160.0f) * math3d::Mat4::lookAt(outPos, target, outUp);
        return;
    }

    if (mTheme == 14) {
        float yaw = std::sin(mTime * 0.18f) * 0.35f + mUserYawOffset;
        float pitch = math3d::clamp(0.08f + mUserPitchOffset, -0.7f, 0.9f);
        outPos = {std::sin(yaw) * 20.0f, 0.5f + std::sin(pitch) * 6.0f, std::cos(yaw) * 20.0f};
        math3d::Vec3 target{0.0f, 4.0f, 0.0f};
        math3d::Vec3 upHint{0.0f, 1.0f, 0.0f};
        outFwd = math3d::normalize(target - outPos);
        outRight = math3d::normalize(math3d::cross(outFwd, upHint));
        outUp = math3d::cross(outRight, outFwd);
        outViewProj = makeProj(fovY, aspect, 0.1f, 160.0f) * math3d::Mat4::lookAt(outPos, target, outUp);
        return;
    }

    float yaw = mCamYaw + mUserYawOffset;
    float pitch = math3d::clamp(mCamPitch + mUserPitchOffset, -1.35f, 1.35f);
    float cp = std::cos(pitch);
    outPos = {
        mCamDist * cp * std::sin(yaw),
        mCamDist * std::sin(pitch),
        mCamDist * cp * std::cos(yaw)
    };

    math3d::Vec3 target{0.0f, 0.0f, 0.0f};
    float bank = std::sin(mTime * 0.25f) * 0.12f;
    math3d::Vec3 upHint{std::sin(bank), std::cos(bank), 0.0f};

    outFwd = math3d::normalize(target - outPos);
    outRight = math3d::normalize(math3d::cross(outFwd, upHint));
    outUp = math3d::cross(outRight, outFwd);
    outViewProj = makeProj(fovY, aspect, 0.1f, 160.0f) * math3d::Mat4::lookAt(outPos, target, outUp);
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
