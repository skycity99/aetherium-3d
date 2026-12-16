#include "aquarium_scene.h"
#include <algorithm>
#include <cmath>

namespace {

static const math3d::Vec3 kFishPrimary[10] = {
    {0.00f, 0.96f, 1.00f}, // Neon Tetra Cyan
    {0.10f, 0.42f, 1.00f}, // Electric Cobalt
    {1.00f, 0.28f, 0.06f}, // Clownfish Coral Orange
    {1.00f, 0.86f, 0.04f}, // Tang Laser Gold
    {1.00f, 0.08f, 0.58f}, // Magenta Orchid
    {0.04f, 1.00f, 0.48f}, // Emerald Reef
    {0.68f, 0.14f, 1.00f}, // Plasma Violet
    {0.16f, 0.96f, 0.88f}, // Crystal Turquoise
    {1.00f, 0.14f, 0.24f}, // Ruby Koi
    {0.85f, 0.96f, 0.20f}  // Electric Lime Gold
};

static const math3d::Vec3 kFishSecondary[10] = {
    {1.00f, 0.12f, 0.52f},
    {0.00f, 1.00f, 0.88f},
    {1.00f, 0.92f, 0.72f},
    {0.08f, 0.65f, 1.00f},
    {0.00f, 0.96f, 1.00f},
    {0.96f, 0.84f, 0.08f},
    {1.00f, 0.22f, 0.72f},
    {0.35f, 0.30f, 1.00f},
    {1.00f, 0.85f, 0.25f},
    {0.00f, 0.86f, 1.00f}
};

inline float SeabedY(float x, float z) {
    return -8.35f + 0.45f * std::sin(x * 0.22f + z * 0.15f) + 0.25f * std::cos(z * 0.34f - x * 0.11f);
}

inline math3d::Vec3 ClampSteer(const math3d::Vec3& v, float maxLen) {
    float l = math3d::length(v);
    if (l > maxLen && l > 1e-5f) return v * (maxLen / l);
    return v;
}

} // namespace

void AquariumScene::Init(uint32_t seed) {
    mRng = math3d::Rng(seed ? seed : 0xF154A0A0u);
    mOpaqueEntities.reserve(1024);
    mAdditiveEntities.reserve(768);
    UpdateTankBounds();
    ResetEcosystem();
}

void AquariumScene::UpdateTankBounds() {
    if (mTankSize == AquariumTankSize::Standard) {
        mHalfX = 18.2f; mMinY = -7.6f; mMaxY = 8.0f;  mMinZ = -9.8f;  mMaxZ = 7.6f;
    } else if (mTankSize == AquariumTankSize::OceanPanorama) {
        mHalfX = 48.0f; mMinY = -7.6f; mMaxY = 14.0f; mMinZ = -30.0f; mMaxZ = 20.5f;
    } else {
        mHalfX = 33.0f; mMinY = -7.6f; mMaxY = 11.2f; mMinZ = -20.0f; mMaxZ = 14.5f;
    }
}

float AquariumScene::GetTankScale() const {
    if (mTankSize == AquariumTankSize::Standard) return 1.0f;
    if (mTankSize == AquariumTankSize::OceanPanorama) return 1.88f;
    return 1.42f;
}

const char* AquariumScene::GetTankSizeName() const {
    if (mTankSize == AquariumTankSize::Standard) return "STD 1.0x";
    if (mTankSize == AquariumTankSize::OceanPanorama) return "OCEAN 2.6x";
    return "REEF 1.8x";
}

AquariumScene::KelpPlant AquariumScene::MakeKelp() {
    KelpPlant k;
    float x = mRng.range(-mHalfX * 0.96f, mHalfX * 0.96f);
    float z = mRng.range(mMinZ * 0.94f, mMaxZ * 0.88f);
    k.pos = { x, SeabedY(x, z) - 0.15f, z };
    float hScale = (mTankSize == AquariumTankSize::OceanPanorama) ? 1.32f
                 : ((mTankSize == AquariumTankSize::GrandReef) ? 1.15f : 1.0f);
    k.height = mRng.range(1.9f, 4.1f) * hScale;
    k.phase = mRng.range(0.0f, math3d::kTwoPi);
    k.seed = mRng.nextFloat();
    return k;
}

AquariumScene::Starfish AquariumScene::MakeStarfish() {
    Starfish s;
    float x = mRng.range(-mHalfX * 0.90f, mHalfX * 0.90f);
    float z = mRng.range(mMinZ * 0.88f, mMaxZ * 0.82f);
    float y = SeabedY(x, z);
    float dx = (SeabedY(x + 0.2f, z) - SeabedY(x - 0.2f, z)) * 2.5f;
    float dz = (SeabedY(x, z + 0.2f) - SeabedY(x, z - 0.2f)) * 2.5f;
    s.normal = math3d::normalize(math3d::Vec3{-dx, 1.0f, -dz});
    s.pos = math3d::Vec3{x, y, z} + s.normal * 0.14f;
    s.size = mRng.range(0.55f, 0.95f);
    s.phase = mRng.range(0.0f, math3d::kTwoPi);
    s.seed = mRng.nextFloat();
    return s;
}

void AquariumScene::ResetEcosystem() {
    mSmallFish.clear();
    mTropicalFish.clear();
    mPredators.clear();
    mJellies.clear();
    mKelp.clear();
    mBubbles.clear();
    mFoodOrbs.clear();
    mBiteRings.clear();
    mAnglers.clear();
    mStarfish.clear();
    mOctopuses.clear();
    for (int i = 0; i < kMaxBiteBursts; ++i) mBursts[i] = BiteBurst{};
    mEatenCount = 0;
    mBloomPulse = 0.0f;

    ApplyDensityCounts();
    ApplyPredatorCount();
    ApplyKelpCount();

    size_t wantBubbles = (mTankSize == AquariumTankSize::Standard) ? 96 : ((mTankSize == AquariumTankSize::GrandReef) ? 160 : 220);
    for (size_t i = 0; i < wantBubbles; ++i) {
        Bubble b;
        float ventFrac = (static_cast<float>(i & 5) - 2.5f) / 3.0f;
        float vx = ventFrac * mHalfX * 0.85f + mRng.range(-1.8f, 1.8f);
        float vz = mRng.range(mMinZ * 0.78f, mMaxZ * 0.68f);
        b.pos = { vx, mRng.range(mMinY - 0.4f, mMaxY), vz };
        b.radius = mRng.range(0.08f, 0.26f);
        b.riseSpeed = mRng.range(1.6f, 3.6f);
        b.phase = mRng.range(0.0f, math3d::kTwoPi);
        b.seed = mRng.nextFloat();
        mBubbles.push_back(b);
    }
}

AquariumScene::Swimmer AquariumScene::MakeSwimmer(int type, int idx) {
    Swimmer s;
    s.type = type;
    s.schoolId = idx % 4;
    s.seed = mRng.nextFloat();
    s.phase = mRng.range(0.0f, math3d::kTwoPi);
    s.pos = {
        mRng.range(-mHalfX * 0.86f, mHalfX * 0.86f),
        mRng.range(mMinY + 1.5f, mMaxY - 1.5f),
        mRng.range(mMinZ * 0.85f, mMaxZ * 0.78f)
    };
    float a = mRng.range(0.0f, math3d::kTwoPi);
    if (type == 0) {
        s.size = mRng.range(0.36f, 0.56f);
        s.vel = { std::cos(a) * 4.5f, mRng.range(-0.6f, 0.6f), std::sin(a) * 4.5f };
    } else if (type == 1) {
        s.size = mRng.range(0.68f, 1.00f);
        s.vel = { std::cos(a) * 3.6f, mRng.range(-0.4f, 0.4f), std::sin(a) * 3.6f };
    } else if (type == 2) {
        s.size = mRng.range(1.55f, 2.00f);
        s.vel = { std::cos(a) * 5.2f, mRng.range(-0.4f, 0.4f), std::sin(a) * 5.2f };
    } else {
        s.size = mRng.range(1.65f, 2.20f);
        s.vel = { std::cos(a) * 3.8f, mRng.range(-0.3f, 0.3f), std::sin(a) * 3.8f };
    }
    return s;
}

void AquariumScene::ApplyDensityCounts() {
    size_t wantSmall = 220, wantTrop = 52, wantJelly = 22, wantAngler = 6, wantStar = 28, wantOcto = 6;
    if (mDensity == AquariumDensity::Calm) {
        wantSmall = 60; wantTrop = 18; wantJelly = 10; wantAngler = 4; wantStar = 16; wantOcto = 4;
    } else if (mDensity == AquariumDensity::Rich) {
        wantSmall = 130; wantTrop = 34; wantJelly = 16; wantAngler = 5; wantStar = 22; wantOcto = 5;
    } else if (mDensity == AquariumDensity::MegaSwarm) {
        wantSmall = 360; wantTrop = 80; wantJelly = 30; wantAngler = 10; wantStar = 44; wantOcto = 10;
    }

    while (mSmallFish.size() < wantSmall) {
        mSmallFish.push_back(MakeSwimmer(0, static_cast<int>(mSmallFish.size())));
    }
    if (mSmallFish.size() > wantSmall) mSmallFish.resize(wantSmall);

    while (mTropicalFish.size() < wantTrop) {
        mTropicalFish.push_back(MakeSwimmer(1, static_cast<int>(mTropicalFish.size())));
    }
    if (mTropicalFish.size() > wantTrop) mTropicalFish.resize(wantTrop);

    while (mJellies.size() < wantJelly) {
        Jellyfish j;
        j.pos = { mRng.range(-mHalfX * 0.85f, mHalfX * 0.85f),
                  mRng.range(mMinY + 1.5f, mMaxY - 1.2f),
                  mRng.range(mMinZ * 0.82f, mMaxZ * 0.72f) };
        j.vel = { mRng.range(-0.35f, 0.35f), mRng.range(0.1f, 0.6f), mRng.range(-0.25f, 0.25f) };
        j.scale = mRng.range(0.85f, 1.55f);
        j.phase = mRng.range(0.0f, math3d::kTwoPi);
        j.speed = mRng.range(2.2f, 3.1f);
        j.seed = mRng.nextFloat();
        mJellies.push_back(j);
    }
    if (mJellies.size() > wantJelly) mJellies.resize(wantJelly);

    while (mAnglers.size() < wantAngler) {
        Anglerfish a;
        a.pos = { mRng.range(-mHalfX * 0.82f, mHalfX * 0.82f),
                  mRng.range(mMinY + 2.0f, mMaxY * 0.35f),
                  mRng.range(mMinZ * 0.78f, mMaxZ * 0.70f) };
        float ang = mRng.range(0.0f, math3d::kTwoPi);
        a.vel = { std::cos(ang) * 2.1f, mRng.range(-0.2f, 0.2f), std::sin(ang) * 2.1f };
        a.size = mRng.range(1.05f, 1.38f);
        a.phase = mRng.range(0.0f, math3d::kTwoPi);
        a.seed = mRng.nextFloat();
        mAnglers.push_back(a);
    }
    if (mAnglers.size() > wantAngler) mAnglers.resize(wantAngler);

    while (mStarfish.size() < wantStar) {
        mStarfish.push_back(MakeStarfish());
    }
    if (mStarfish.size() > wantStar) mStarfish.resize(wantStar);

    while (mOctopuses.size() < wantOcto) {
        Octopus o;
        o.pos = { mRng.range(-mHalfX * 0.80f, mHalfX * 0.80f),
                  mRng.range(mMinY + 2.2f, mMaxY * 0.55f),
                  mRng.range(mMinZ * 0.78f, mMaxZ * 0.68f) };
        float ang = mRng.range(0.0f, math3d::kTwoPi);
        o.vel = { std::cos(ang) * 2.2f, mRng.range(0.2f, 0.8f), std::sin(ang) * 2.2f };
        o.size = mRng.range(0.95f, 1.30f);
        o.phase = mRng.range(0.0f, math3d::kTwoPi);
        o.jetCooldown = mRng.range(0.2f, 2.2f);
        o.seed = mRng.nextFloat();
        mOctopuses.push_back(o);
    }
    if (mOctopuses.size() > wantOcto) mOctopuses.resize(wantOcto);
}

void AquariumScene::ApplyKelpCount() {
    size_t wantKelp = 190;
    if (mKelpLevel == AquariumKelpLevel::Light) wantKelp = 45;
    else if (mKelpLevel == AquariumKelpLevel::Lush) wantKelp = 110;
    else if (mKelpLevel == AquariumKelpLevel::Jungle) wantKelp = 300;

    while (mKelp.size() < wantKelp) {
        mKelp.push_back(MakeKelp());
    }
    if (mKelp.size() > wantKelp) mKelp.resize(wantKelp);
}

void AquariumScene::ApplyPredatorCount() {
    size_t want = static_cast<size_t>(std::max(2, std::min(16, mPredatorCount)));
    int sharks = (mPredatorCount * 2 + 1) / 3;
    for (size_t i = 0; i < mPredators.size() && i < want; ++i) {
        mPredators[i].type = (static_cast<int>(i) < sharks) ? 2 : 3;
    }
    while (mPredators.size() < want) {
        int i = static_cast<int>(mPredators.size());
        mPredators.push_back(MakeSwimmer((i < sharks) ? 2 : 3, i));
    }
    if (mPredators.size() > want) mPredators.resize(want);
}

void AquariumScene::SetDensity(AquariumDensity d) {
    mDensity = d;
    ApplyDensityCounts();
}

void AquariumScene::SetTankSize(AquariumTankSize s) {
    if (mTankSize == s) return;
    mTankSize = s;
    UpdateTankBounds();

    // Redistribute rooted floor & bubble entities cleanly across the expanded ocean floor
    mKelp.clear();
    ApplyKelpCount();
    mStarfish.clear();
    size_t wantStar = (mDensity == AquariumDensity::Calm) ? 16 : ((mDensity == AquariumDensity::Rich) ? 22 : ((mDensity == AquariumDensity::MegaSwarm) ? 44 : 28));
    for (size_t i = 0; i < wantStar; ++i) mStarfish.push_back(MakeStarfish());

    mBubbles.clear();
    size_t wantBubbles = (mTankSize == AquariumTankSize::Standard) ? 96 : ((mTankSize == AquariumTankSize::GrandReef) ? 160 : 220);
    for (size_t i = 0; i < wantBubbles; ++i) {
        Bubble b;
        float ventFrac = (static_cast<float>(i & 5) - 2.5f) / 3.0f;
        float vx = ventFrac * mHalfX * 0.85f + mRng.range(-1.8f, 1.8f);
        float vz = mRng.range(mMinZ * 0.78f, mMaxZ * 0.68f);
        b.pos = { vx, mRng.range(mMinY - 0.4f, mMaxY), vz };
        b.radius = mRng.range(0.08f, 0.26f);
        b.riseSpeed = mRng.range(1.6f, 3.6f);
        b.phase = mRng.range(0.0f, math3d::kTwoPi);
        b.seed = mRng.nextFloat();
        mBubbles.push_back(b);
    }

    // Spread swimmers slightly so enlarging tank doesn't leave outer zones empty
    float scaleSpread = (mTankSize == AquariumTankSize::OceanPanorama) ? 1.45f : 1.15f;
    for (auto& f : mSmallFish) {
        f.pos.x = math3d::clamp(f.pos.x * scaleSpread, -mHalfX + 2.0f, mHalfX - 2.0f);
        f.pos.z = math3d::clamp(f.pos.z * scaleSpread, mMinZ + 2.0f, mMaxZ - 2.0f);
    }
    for (auto& f : mTropicalFish) {
        f.pos.x = math3d::clamp(f.pos.x * scaleSpread, -mHalfX + 2.0f, mHalfX - 2.0f);
        f.pos.z = math3d::clamp(f.pos.z * scaleSpread, mMinZ + 2.0f, mMaxZ - 2.0f);
    }
    mBloomPulse = std::min(mBloomPulse + 0.40f, 1.0f);
}

void AquariumScene::SetKelpLevel(AquariumKelpLevel k) {
    mKelpLevel = k;
    ApplyKelpCount();
}

void AquariumScene::SetPredatorCount(int count) {
    mPredatorCount = std::max(2, std::min(16, count));
    ApplyPredatorCount();
}

const char* AquariumScene::GetColorModeName() const {
    switch (mColorMode) {
        case TetrisColorMode::ClassicNeon: return "CLASSIC NEON";
        case TetrisColorMode::PaletteSync: return "PALETTE SYNC";
        default:                           return "HYBRID BLEND";
    }
}

void AquariumScene::Mutate(uint32_t seed) {
    mRng = math3d::Rng(seed ? seed : 0xF1549999u);
    for (auto& f : mSmallFish) f.seed = mRng.nextFloat();
    for (auto& f : mTropicalFish) f.seed = mRng.nextFloat();
    for (auto& j : mJellies) j.seed = mRng.nextFloat();
    for (auto& a : mAnglers) a.seed = mRng.nextFloat();
    for (auto& s : mStarfish) s.seed = mRng.nextFloat();
    for (auto& o : mOctopuses) o.seed = mRng.nextFloat();
    TriggerFeedFrenzy();
}

void AquariumScene::TriggerFeedFrenzy() {
    for (int i = 0; i < 36 && mFoodOrbs.size() < 110; ++i) {
        FoodOrb fo;
        fo.pos = {
            mRng.range(-mHalfX * 0.85f, mHalfX * 0.85f),
            mRng.range(mMaxY * 0.65f, mMaxY),
            mRng.range(mMinZ * 0.78f, mMaxZ * 0.72f)
        };
        fo.vy = mRng.range(-1.1f, -0.55f);
        fo.life = mRng.range(10.0f, 16.0f);
        fo.seed = mRng.nextFloat();
        mFoodOrbs.push_back(fo);
    }
    mBloomPulse = std::min(mBloomPulse + 0.45f, 1.0f);
}

void AquariumScene::EmitBurst(const math3d::Vec3& pos) {
    mBursts[mBurstCursor].pos = pos;
    mBursts[mBurstCursor].age = 0.0f;
    mBurstCursor = (mBurstCursor + 1) % kMaxBiteBursts;
}

int AquariumScene::GetFishCount() const {
    int cnt = 0;
    for (const auto& f : mSmallFish) if (f.alive) ++cnt;
    cnt += static_cast<int>(mTropicalFish.size());
    return cnt;
}

void AquariumScene::GetBiteBursts(math3d::Vec4 out[kMaxBiteBursts]) const {
    for (int i = 0; i < kMaxBiteBursts; ++i) {
        out[i] = { mBursts[i].pos.x, mBursts[i].pos.y, mBursts[i].pos.z, mBursts[i].age };
    }
}

void AquariumScene::PickColors(int type, float seed, float time,
                               const math3d::Vec3& palA, const math3d::Vec3& palB,
                               const math3d::Vec3& palC, const math3d::Vec3& palD,
                               math3d::Vec3& outA, math3d::Vec3& outB) const {
    int idx = static_cast<int>(seed * 100.0f) % 10;
    math3d::Vec3 cPrimary = kFishPrimary[idx];
    math3d::Vec3 cSecond  = kFishSecondary[idx];
    if (type == 2) {
        cPrimary = {0.06f, 0.56f, 1.25f};
        cSecond  = {1.15f, 0.14f, 0.62f};
    } else if (type == 3) {
        cPrimary = {0.42f, 0.16f, 1.25f};
        cSecond  = {0.00f, 1.15f, 0.96f};
    } else if (type == 4) {
        cPrimary = math3d::evalPalette4(seed + time * 0.03f,
                                        {0.72f, 0.12f, 1.00f}, {0.00f, 0.96f, 1.00f},
                                        {1.00f, 0.14f, 0.68f}, {1.00f, 0.82f, 0.14f});
        cSecond = {0.20f, 1.10f, 1.25f};
    } else if (type == 5) {
        cPrimary = {0.04f, 0.95f, 0.45f};
        cSecond  = {0.00f, 1.10f, 0.92f};
    } else if (type == 7) {
        cPrimary = {0.26f, 0.14f, 0.95f};
        cSecond  = {1.25f, 0.86f, 0.12f};
    } else if (type == 8) {
        static const math3d::Vec3 kStarA[4] = {
            {1.05f, 0.20f, 0.12f}, {1.05f, 0.10f, 0.62f}, {1.05f, 0.78f, 0.04f}, {0.04f, 1.00f, 0.72f}
        };
        static const math3d::Vec3 kStarB[4] = {
            {1.15f, 0.85f, 0.10f}, {0.10f, 0.96f, 1.15f}, {1.15f, 0.22f, 0.45f}, {0.85f, 0.18f, 1.15f}
        };
        int si = static_cast<int>(seed * 40.0f) & 3;
        cPrimary = kStarA[si];
        cSecond  = kStarB[si];
    } else if (type == 9) {
        cPrimary = math3d::evalPalette4(seed + time * 0.06f,
                                        {0.96f, 0.10f, 0.65f}, {0.42f, 0.14f, 1.05f},
                                        {1.00f, 0.32f, 0.08f}, {0.04f, 0.92f, 1.00f});
        cSecond  = {0.06f, 1.05f, 0.96f};
    }

    if (mColorMode == TetrisColorMode::ClassicNeon || type >= 2) {
        if (type >= 2 && mColorMode == TetrisColorMode::PaletteSync) {
            outA = math3d::evalPalette4(seed + time * 0.04f, palA, palB, palC, palD);
            outB = math3d::evalPalette4(seed + 0.35f + time * 0.04f, palA, palB, palC, palD);
        } else {
            outA = cPrimary;
            outB = cSecond;
        }
    } else if (mColorMode == TetrisColorMode::PaletteSync) {
        outA = math3d::evalPalette4(seed + time * 0.05f, palA, palB, palC, palD);
        outB = math3d::evalPalette4(seed + 0.30f + time * 0.05f, palA, palB, palC, palD);
    } else {
        math3d::Vec3 pA = math3d::evalPalette4(seed + time * 0.04f, palA, palB, palC, palD);
        math3d::Vec3 pB = math3d::evalPalette4(seed + 0.32f + time * 0.04f, palA, palB, palC, palD);
        outA = math3d::lerp(cPrimary, pA, 0.38f);
        outB = math3d::lerp(cSecond, pB, 0.38f);
    }
}

void AquariumScene::Update(float dt, float time,
                           const math3d::Vec3& palA, const math3d::Vec3& palB,
                           const math3d::Vec3& palC, const math3d::Vec3& palD,
                           const math3d::Vec4& mouseWorld) {
    float paceMul = (mSwimPace == AquariumSwimPace::Calm) ? 0.68f
                  : ((mSwimPace == AquariumSwimPace::Lively) ? 1.42f : 1.0f);
    float safeDt = math3d::clamp(dt, 0.0001f, 0.05f) * paceMul;
    mBloomPulse = std::max(0.0f, mBloomPulse - safeDt * 1.4f);
    for (int i = 0; i < kMaxBiteBursts; ++i) {
        mBursts[i].age += safeDt;
    }

    auto tankBoundsForce = [&](const math3d::Vec3& p) -> math3d::Vec3 {
        math3d::Vec3 f{0.0f, 0.0f, 0.0f};
        if (p.x >  mHalfX - 2.6f) f.x -= (p.x - (mHalfX - 2.6f)) * 5.2f;
        if (p.x < -mHalfX + 2.6f) f.x -= (p.x - (-mHalfX + 2.6f)) * 5.2f;
        if (p.y >  mMaxY  - 1.6f) f.y -= (p.y - (mMaxY  - 1.6f)) * 5.5f;
        if (p.y <  mMinY  + 1.6f) f.y -= (p.y - (mMinY  + 1.6f)) * 6.0f;
        if (p.z >  mMaxZ  - 2.2f) f.z -= (p.z - (mMaxZ  - 2.2f)) * 5.2f;
        if (p.z <  mMinZ  + 2.2f) f.z -= (p.z - (mMinZ  + 2.2f)) * 5.2f;
        return f;
    };

    // 1. Small Fish (3D Boids with O(1) strided neighbor sampling for large swarms)
    size_t peerStep = std::max<size_t>(1, mSmallFish.size() / 64);
    for (size_t i = 0; i < mSmallFish.size(); ++i) {
        Swimmer& f = mSmallFish[i];
        if (!f.alive) {
            f.respawnTimer -= safeDt;
            if (f.respawnTimer <= 0.0f) {
                f.alive = true;
                float side = (mRng.nextFloat() > 0.5f) ? 1.0f : -1.0f;
                f.pos = {
                    side * mRng.range(mHalfX * 0.55f, mHalfX * 0.88f),
                    mRng.range(mMinY + 1.4f, mMinY + 4.4f),
                    mRng.range(mMinZ * 0.78f, mMaxZ * 0.72f)
                };
                f.vel = { -side * 4.0f, mRng.range(0.5f, 1.8f), mRng.range(-1.5f, 1.5f) };
                f.flash = 0.8f;
            }
            continue;
        }
        f.flash = std::max(0.0f, f.flash - safeDt * 1.8f);

        math3d::Vec3 align{0.0f, 0.0f, 0.0f};
        math3d::Vec3 coh{0.0f, 0.0f, 0.0f};
        math3d::Vec3 sep{0.0f, 0.0f, 0.0f};
        int neighbors = 0;

        for (size_t k = (i % peerStep); k < mSmallFish.size(); k += peerStep) {
            if (k == i || !mSmallFish[k].alive) continue;
            math3d::Vec3 d = mSmallFish[k].pos - f.pos;
            float d2 = math3d::dot(d, d);
            if (d2 < 24.0f && d2 > 1e-4f) {
                if (mSmallFish[k].schoolId == f.schoolId) {
                    align = align + mSmallFish[k].vel;
                    coh = coh + mSmallFish[k].pos;
                    ++neighbors;
                }
                if (d2 < 2.2f) {
                    sep = sep - d * (2.6f / d2);
                }
            }
        }

        math3d::Vec3 acc = tankBoundsForce(f.pos) + sep;
        if (neighbors > 0) {
            float inv = 1.0f / static_cast<float>(neighbors);
            acc = acc + ((coh * inv - f.pos) * 0.95f) + ((align * inv - f.vel) * 0.55f);
        }

        size_t chaseIdx = (i + 7) % mSmallFish.size();
        if (mSmallFish[chaseIdx].alive && (i % 4 == 0)) {
            acc = acc + math3d::normalize(mSmallFish[chaseIdx].pos - f.pos) * 2.2f;
        }

        bool panicked = false;
        for (const auto& p : mPredators) {
            math3d::Vec3 away = f.pos - p.pos;
            float d2 = math3d::dot(away, away);
            float avoidR2 = (p.type == 2) ? 48.0f : 22.0f;
            if (d2 < avoidR2 && d2 > 1e-4f) {
                float strength = (p.type == 2) ? 46.0f : 18.0f;
                acc = acc + math3d::normalize(away) * (strength / (0.6f + std::sqrt(d2)));
                if (p.type == 2 && d2 < 24.0f) panicked = true;
            }
        }

        float bestFoodD2 = 180.0f;
        int bestFood = -1;
        for (int fi = 0; fi < static_cast<int>(mFoodOrbs.size()); ++fi) {
            float d2 = math3d::dot(mFoodOrbs[fi].pos - f.pos, mFoodOrbs[fi].pos - f.pos);
            if (d2 < bestFoodD2) {
                bestFoodD2 = d2;
                bestFood = fi;
            }
        }
        if (bestFood >= 0) {
            acc = acc + math3d::normalize(mFoodOrbs[bestFood].pos - f.pos) * 9.5f;
        } else if (!panicked) {
            for (const auto& a : mAnglers) {
                math3d::Vec3 afwd = math3d::normalize(a.vel + math3d::Vec3{1e-5f, 0, 0});
                math3d::Vec3 lantern = a.pos + afwd * (a.size * 1.4f);
                math3d::Vec3 toLure = lantern - f.pos;
                float d2 = math3d::dot(toLure, toLure);
                if (d2 < 32.0f && d2 > 0.25f) {
                    acc = acc + math3d::normalize(toLure) * 4.8f;
                }
            }
        }

        float swirlA = time * 0.35f + static_cast<float>(f.schoolId) * 2.1f;
        acc = acc + math3d::Vec3{-f.pos.z, std::sin(time + f.seed * 6.0f) * 1.2f, f.pos.x} * 0.10f;
        acc.x += std::cos(swirlA) * 1.2f;
        if (std::fabs(mouseWorld.w) > 0.01f) {
            math3d::Vec3 mPos{mouseWorld.x, mouseWorld.y, mouseWorld.z};
            math3d::Vec3 toM = mPos - f.pos;
            float d2 = math3d::dot(toM, toM) + 1.0f;
            if (d2 < 240.0f) {
                acc = acc + math3d::normalize(toM) * (mouseWorld.w * 20.0f / std::sqrt(d2));
            }
        }

        f.vel = f.vel + ClampSteer(acc, 24.0f) * safeDt;
        float minSpd = 2.6f;
        float maxSpd = panicked ? 9.6f : ((bestFood >= 0) ? 7.8f : 5.8f);
        float spd = math3d::length(f.vel);
        if (spd > maxSpd) f.vel = f.vel * (maxSpd / spd);
        else if (spd < minSpd && spd > 1e-4f) f.vel = f.vel * (minSpd / spd);

        f.pos = f.pos + f.vel * safeDt;
        f.phase += safeDt * (6.5f + spd * 1.9f);
        f.roll = math3d::lerp(f.roll, math3d::clamp(acc.x * 0.03f, -0.55f, 0.55f), safeDt * 5.0f);
    }

    // 2. Tropical Fish
    for (size_t i = 0; i < mTropicalFish.size(); ++i) {
        Swimmer& f = mTropicalFish[i];
        f.flash = std::max(0.0f, f.flash - safeDt * 1.8f);

        math3d::Vec3 acc = tankBoundsForce(f.pos);
        for (size_t k = 0; k < mTropicalFish.size(); ++k) {
            if (k == i) continue;
            math3d::Vec3 d = mTropicalFish[k].pos - f.pos;
            float d2 = math3d::dot(d, d);
            if (d2 < 3.6f && d2 > 1e-4f) acc = acc - d * (3.2f / d2);
        }
        size_t chaseT = (i + 3) % mTropicalFish.size();
        if (i % 2 == 0) {
            acc = acc + math3d::normalize(mTropicalFish[chaseT].pos - f.pos) * 2.4f;
        }
        for (const auto& p : mPredators) {
            math3d::Vec3 away = f.pos - p.pos;
            float d2 = math3d::dot(away, away);
            if (d2 < 30.0f && d2 > 1e-4f) {
                acc = acc + math3d::normalize(away) * (16.0f / (0.8f + std::sqrt(d2)));
            }
        }
        for (const auto& fo : mFoodOrbs) {
            math3d::Vec3 toF = fo.pos - f.pos;
            float d2 = math3d::dot(toF, toF);
            if (d2 < 140.0f && d2 > 1e-4f) {
                acc = acc + math3d::normalize(toF) * 5.5f;
                break;
            }
        }
        if (std::fabs(mouseWorld.w) > 0.01f) {
            math3d::Vec3 toM = math3d::Vec3{mouseWorld.x, mouseWorld.y, mouseWorld.z} - f.pos;
            float d2 = math3d::dot(toM, toM) + 1.0f;
            acc = acc + math3d::normalize(toM) * (mouseWorld.w * 14.0f / std::sqrt(d2));
        }

        acc.y += std::sin(time * 0.9f + f.seed * 11.0f) * 1.4f;
        f.vel = f.vel + ClampSteer(acc, 16.0f) * safeDt;
        float spd = math3d::length(f.vel);
        if (spd > 5.6f) f.vel = f.vel * (5.6f / spd);
        else if (spd < 2.2f && spd > 1e-4f) f.vel = f.vel * (2.2f / spd);

        f.pos = f.pos + f.vel * safeDt;
        f.phase += safeDt * (5.0f + spd * 1.6f);
        f.roll = math3d::lerp(f.roll, math3d::clamp(-acc.x * 0.04f, -0.45f, 0.45f), safeDt * 4.0f);
    }

    // 3. Large Predators (Sharks & Mantas)
    for (size_t i = 0; i < mPredators.size(); ++i) {
        Swimmer& p = mPredators[i];
        p.flash = std::max(0.0f, p.flash - safeDt * 1.4f);
        math3d::Vec3 acc = tankBoundsForce(p.pos) * 1.3f;

        for (size_t k = 0; k < mPredators.size(); ++k) {
            if (k == i) continue;
            math3d::Vec3 d = mPredators[k].pos - p.pos;
            float d2 = math3d::dot(d, d);
            if (d2 < 20.0f && d2 > 1e-4f) acc = acc - d * (8.0f / d2);
        }

        if (p.type == 2 && mPredationEnabled && !mSmallFish.empty()) {
            int bestIdx = -1;
            float bestD2 = 600.0f;
            for (int si = 0; si < static_cast<int>(mSmallFish.size()); ++si) {
                if (!mSmallFish[si].alive) continue;
                math3d::Vec3 d = mSmallFish[si].pos - p.pos;
                float d2 = math3d::dot(d, d);
                if (d2 < bestD2) {
                    bestD2 = d2;
                    bestIdx = si;
                }
            }
            if (bestIdx >= 0) {
                math3d::Vec3 toPrey = mSmallFish[bestIdx].pos - p.pos;
                float dist = std::sqrt(bestD2);
                acc = acc + math3d::normalize(toPrey + math3d::Vec3{1e-5f, 0, 0}) * (dist < 5.5f ? 15.5f : 7.8f);
                if (dist < 1.18f) {
                    Swimmer& victim = mSmallFish[bestIdx];
                    victim.alive = false;
                    victim.respawnTimer = 1.4f;
                    ++mEatenCount;
                    p.flash = 1.45f;
                    mBloomPulse = std::min(mBloomPulse + 0.65f, 1.0f);

                    BiteRing ring;
                    ring.pos = victim.pos;
                    math3d::Vec3 dummyB;
                    PickColors(0, victim.seed, time, palA, palB, palC, palD, ring.color, dummyB);
                    ring.age = 0.0f;
                    ring.maxAge = 0.58f;
                    if (mBiteRings.size() < 24) mBiteRings.push_back(ring);
                    EmitBurst(victim.pos);
                }
            }
        } else {
            float patrolA = time * 0.36f + static_cast<float>(i) * 1.9f;
            math3d::Vec3 patrolTgt{
                std::sin(patrolA) * (mHalfX * 0.72f),
                std::sin(patrolA * 2.0f) * ((mMaxY - mMinY) * 0.28f) + (p.type == 3 ? 2.2f : -0.5f),
                std::cos(patrolA * 0.7f) * ((mMaxZ - mMinZ) * 0.36f) + (mMinZ + mMaxZ) * 0.5f
            };
            acc = acc + math3d::normalize(patrolTgt - p.pos) * 5.2f;
        }

        p.vel = p.vel + ClampSteer(acc, 18.0f) * safeDt;
        float maxP = (p.type == 2) ? (p.flash > 0.2f ? 11.4f : 8.8f) : 5.2f;
        float minP = (p.type == 2) ? 3.5f : 2.6f;
        float spd = math3d::length(p.vel);
        if (spd > maxP) p.vel = p.vel * (maxP / spd);
        else if (spd < minP && spd > 1e-4f) p.vel = p.vel * (minP / spd);

        p.pos = p.pos + p.vel * safeDt;
        p.phase += safeDt * ((p.type == 2) ? (4.5f + spd * 1.25f) : (3.4f + spd * 0.6f));
        p.roll = math3d::lerp(p.roll, math3d::clamp(-acc.x * 0.035f, -0.45f, 0.45f), safeDt * 3.5f);
    }

    // 4. Jellyfish
    for (auto& j : mJellies) {
        j.phase += safeDt * j.speed;
        float thrust = std::max(0.0f, std::sin(j.phase));
        j.vel.y = math3d::lerp(j.vel.y, -0.25f + thrust * 1.75f, safeDt * 3.5f);
        j.vel.x = std::sin(time * 0.35f + j.seed * 12.0f) * 0.65f;
        j.vel.z = std::cos(time * 0.28f + j.seed * 9.0f) * 0.45f;
        j.pos = j.pos + j.vel * safeDt;
        if (j.pos.y > mMaxY + 1.0f) j.pos.y = mMinY + 0.5f;
        if (j.pos.y < mMinY)        j.pos.y = mMaxY - 0.5f;
        if (j.pos.x >  mHalfX)      j.pos.x = -mHalfX;
        if (j.pos.x < -mHalfX)      j.pos.x =  mHalfX;
    }

    // 5. Food Orbs
    for (int i = static_cast<int>(mFoodOrbs.size()) - 1; i >= 0; --i) {
        FoodOrb& fo = mFoodOrbs[i];
        fo.pos.y += fo.vy * safeDt;
        fo.pos.x += std::sin(time * 2.0f + fo.seed * 15.0f) * 0.4f * safeDt;
        fo.life -= safeDt;
        bool eaten = (fo.life <= 0.0f || fo.pos.y < mMinY - 0.3f);
        if (!eaten) {
            for (auto& f : mSmallFish) {
                if (f.alive && math3d::dot(f.pos - fo.pos, f.pos - fo.pos) < 1.05f) {
                    f.flash = 0.85f;
                    eaten = true;
                    break;
                }
            }
        }
        if (!eaten) {
            for (auto& f : mTropicalFish) {
                if (math3d::dot(f.pos - fo.pos, f.pos - fo.pos) < 1.35f) {
                    f.flash = 0.9f;
                    eaten = true;
                    break;
                }
            }
        }
        if (eaten) {
            mFoodOrbs[i] = mFoodOrbs.back();
            mFoodOrbs.pop_back();
        }
    }

    // 6. Rising Bubbles across scaled seabed vents
    for (size_t i = 0; i < mBubbles.size(); ++i) {
        Bubble& b = mBubbles[i];
        b.phase += safeDt * 3.8f;
        b.pos.y += b.riseSpeed * safeDt;
        b.pos.x += std::sin(b.phase) * 0.55f * safeDt;
        b.pos.z += std::cos(b.phase * 0.8f) * 0.35f * safeDt;
        if (b.pos.y > mMaxY + 0.8f) {
            float ventFrac = (static_cast<float>(i & 5) - 2.5f) / 3.0f;
            float vx = ventFrac * mHalfX * 0.85f + mRng.range(-1.6f, 1.6f);
            float vz = mRng.range(mMinZ * 0.78f, mMaxZ * 0.68f);
            b.pos = { vx, SeabedY(vx, vz) + 0.2f, vz };
        }
    }

    // 7. Bite Rings
    for (int i = static_cast<int>(mBiteRings.size()) - 1; i >= 0; --i) {
        mBiteRings[i].age += safeDt;
        if (mBiteRings[i].age >= mBiteRings[i].maxAge) {
            mBiteRings[i] = mBiteRings.back();
            mBiteRings.pop_back();
        }
    }

    // 7.5 Anglerfish
    for (size_t i = 0; i < mAnglers.size(); ++i) {
        Anglerfish& a = mAnglers[i];
        a.flash = std::max(0.0f, a.flash - safeDt * 1.4f);
        math3d::Vec3 acc = tankBoundsForce(a.pos) * 1.1f;
        if (a.pos.y > 2.2f) acc.y -= (a.pos.y - 2.2f) * 3.5f;

        if (mPredationEnabled && !mSmallFish.empty()) {
            int bestIdx = -1;
            float bestD2 = 64.0f;
            math3d::Vec3 afwd = math3d::normalize(a.vel + math3d::Vec3{1e-5f, 0, 0});
            math3d::Vec3 lantern = a.pos + afwd * (a.size * 1.35f);
            for (int si = 0; si < static_cast<int>(mSmallFish.size()); ++si) {
                if (!mSmallFish[si].alive) continue;
                math3d::Vec3 d = mSmallFish[si].pos - lantern;
                float d2 = math3d::dot(d, d);
                if (d2 < bestD2) {
                    bestD2 = d2;
                    bestIdx = si;
                }
            }
            if (bestIdx >= 0) {
                acc = acc + math3d::normalize(mSmallFish[bestIdx].pos - a.pos + math3d::Vec3{1e-5f, 0, 0}) * 6.5f;
                if (math3d::dot(mSmallFish[bestIdx].pos - a.pos, mSmallFish[bestIdx].pos - a.pos) < 1.35f) {
                    Swimmer& victim = mSmallFish[bestIdx];
                    victim.alive = false;
                    victim.respawnTimer = 1.6f;
                    ++mEatenCount;
                    a.flash = 1.4f;
                    mBloomPulse = std::min(mBloomPulse + 0.5f, 1.0f);
                    BiteRing ring;
                    ring.pos = victim.pos;
                    ring.color = {1.15f, 0.88f, 0.14f};
                    ring.age = 0.0f;
                    ring.maxAge = 0.55f;
                    if (mBiteRings.size() < 24) mBiteRings.push_back(ring);
                    EmitBurst(victim.pos);
                }
            }
        }
        float pa = time * 0.25f + static_cast<float>(i) * 1.7f;
        acc = acc + math3d::Vec3{ std::cos(pa) * 2.4f, std::sin(pa * 1.3f) * 0.7f, std::sin(pa * 0.8f) * 2.4f };
        a.vel = a.vel + ClampSteer(acc, 8.5f) * safeDt;
        float spd = math3d::length(a.vel);
        if (spd > 3.5f) a.vel = a.vel * (3.5f / spd);
        else if (spd < 1.3f && spd > 1e-4f) a.vel = a.vel * (1.3f / spd);
        a.pos = a.pos + a.vel * safeDt;
        a.phase += safeDt * (3.2f + spd * 0.8f);
        a.roll = math3d::lerp(a.roll, math3d::clamp(-acc.x * 0.04f, -0.35f, 0.35f), safeDt * 3.0f);
    }

    // 7.6 Starfish
    for (auto& s : mStarfish) {
        s.phase += safeDt * 2.1f;
    }

    // 7.7 Octopuses
    for (size_t i = 0; i < mOctopuses.size(); ++i) {
        Octopus& o = mOctopuses[i];
        o.flash = std::max(0.0f, o.flash - safeDt * 1.5f);
        o.jetCooldown -= safeDt;
        math3d::Vec3 acc = tankBoundsForce(o.pos) * 0.9f;
        acc.y -= 0.45f;
        if (o.jetCooldown <= 0.0f) {
            o.jetCooldown = 1.6f + o.seed * 1.2f;
            float jAng = time * 0.8f + o.seed * 19.0f + static_cast<float>(i) * 2.1f;
            o.vel = o.vel + math3d::Vec3{ std::cos(jAng) * 3.6f, 2.8f, std::sin(jAng) * 3.0f };
            o.flash = 0.75f;
        }
        if (std::fabs(mouseWorld.w) > 0.01f) {
            math3d::Vec3 toM = math3d::Vec3{mouseWorld.x, mouseWorld.y, mouseWorld.z} - o.pos;
            float d2 = math3d::dot(toM, toM) + 1.0f;
            if (d2 < 160.0f) {
                acc = acc + math3d::normalize(toM) * (mouseWorld.w * 9.0f / std::sqrt(d2));
            }
        }
        o.vel = o.vel * (1.0f - std::min(safeDt * 1.4f, 0.5f)) + ClampSteer(acc, 10.0f) * safeDt;
        float spd = math3d::length(o.vel);
        if (spd > 5.6f) o.vel = o.vel * (5.6f / spd);
        o.pos = o.pos + o.vel * safeDt;
        o.phase += safeDt * (3.6f + spd * 1.1f);
    }

    // 8. Pack GPU Entity Buffers
    mOpaqueEntities.clear();
    mAdditiveEntities.clear();

    auto pushSwimmers = [&](const std::vector<Swimmer>& list) {
        for (const auto& s : list) {
            if (!s.alive || static_cast<int>(mOpaqueEntities.size()) >= kMaxEntities) continue;
            math3d::Vec3 d = math3d::normalize(s.vel);
            math3d::Vec3 cA, cB;
            PickColors(s.type, s.seed, time, palA, palB, palC, palD, cA, cB);
            AquariumEntity e{};
            float scaleBoost = (s.type == 2) ? (1.0f + s.flash * 0.14f) : 1.0f;
            e.posScale[0] = s.pos.x; e.posScale[1] = s.pos.y; e.posScale[2] = s.pos.z; e.posScale[3] = s.size * scaleBoost;
            e.dirPhase[0] = d.x;     e.dirPhase[1] = d.y;     e.dirPhase[2] = d.z;     e.dirPhase[3] = s.phase;
            e.colorA[0]   = cA.x;    e.colorA[1]   = cA.y;    e.colorA[2]   = cA.z;    e.colorA[3]   = static_cast<float>(s.type);
            e.colorB[0]   = cB.x;    e.colorB[1]   = cB.y;    e.colorB[2]   = cB.z;    e.colorB[3]   = 1.0f + s.flash;
            e.extra[0]    = s.roll;  e.extra[1]    = 0.0f;    e.extra[2]    = 1.0f;    e.extra[3]    = s.seed;
            mOpaqueEntities.push_back(e);
        }
    };

    pushSwimmers(mSmallFish);
    pushSwimmers(mTropicalFish);
    pushSwimmers(mPredators);

    for (const auto& k : mKelp) {
        if (static_cast<int>(mOpaqueEntities.size()) >= kMaxEntities) break;
        math3d::Vec3 cA, cB;
        PickColors(5, k.seed, time, palA, palB, palC, palD, cA, cB);
        AquariumEntity e{};
        e.posScale[0] = k.pos.x; e.posScale[1] = k.pos.y; e.posScale[2] = k.pos.z; e.posScale[3] = k.height;
        e.dirPhase[0] = 0.0f;    e.dirPhase[1] = 0.0f;    e.dirPhase[2] = 1.0f;    e.dirPhase[3] = k.phase + time * 1.4f;
        e.colorA[0]   = cA.x;    e.colorA[1]   = cA.y;    e.colorA[2]   = cA.z;    e.colorA[3]   = 5.0f;
        e.colorB[0]   = cB.x;    e.colorB[1]   = cB.y;    e.colorB[2]   = cB.z;    e.colorB[3]   = 1.05f;
        e.extra[0]    = 0.0f;    e.extra[1]    = 0.0f;    e.extra[2]    = 1.0f;    e.extra[3]    = k.seed;
        mOpaqueEntities.push_back(e);
    }

    for (const auto& a : mAnglers) {
        if (static_cast<int>(mOpaqueEntities.size()) >= kMaxEntities) break;
        math3d::Vec3 d = math3d::normalize(a.vel + math3d::Vec3{1e-5f, 0, 0});
        math3d::Vec3 cA, cB;
        PickColors(7, a.seed, time, palA, palB, palC, palD, cA, cB);
        AquariumEntity e{};
        e.posScale[0] = a.pos.x; e.posScale[1] = a.pos.y; e.posScale[2] = a.pos.z; e.posScale[3] = a.size;
        e.dirPhase[0] = d.x;     e.dirPhase[1] = d.y;     e.dirPhase[2] = d.z;     e.dirPhase[3] = a.phase;
        e.colorA[0]   = cA.x;    e.colorA[1]   = cA.y;    e.colorA[2]   = cA.z;    e.colorA[3]   = 7.0f;
        e.colorB[0]   = cB.x;    e.colorB[1]   = cB.y;    e.colorB[2]   = cB.z;    e.colorB[3]   = 1.25f + a.flash;
        e.extra[0]    = a.roll;  e.extra[1]    = 0.0f;    e.extra[2]    = 1.0f;    e.extra[3]    = a.seed;
        mOpaqueEntities.push_back(e);
    }

    for (const auto& s : mStarfish) {
        if (static_cast<int>(mOpaqueEntities.size()) >= kMaxEntities) break;
        math3d::Vec3 cA, cB;
        PickColors(8, s.seed, time, palA, palB, palC, palD, cA, cB);
        AquariumEntity e{};
        e.posScale[0] = s.pos.x;    e.posScale[1] = s.pos.y;    e.posScale[2] = s.pos.z;    e.posScale[3] = s.size;
        e.dirPhase[0] = s.normal.x; e.dirPhase[1] = s.normal.y; e.dirPhase[2] = s.normal.z; e.dirPhase[3] = s.phase;
        e.colorA[0]   = cA.x;       e.colorA[1]   = cA.y;       e.colorA[2]   = cA.z;       e.colorA[3]   = 8.0f;
        e.colorB[0]   = cB.x;       e.colorB[1]   = cB.y;       e.colorB[2]   = cB.z;       e.colorB[3]   = 1.30f;
        e.extra[0]    = s.seed * math3d::kTwoPi; e.extra[1] = 0.0f; e.extra[2] = 1.0f; e.extra[3] = s.seed;
        mOpaqueEntities.push_back(e);
    }

    for (const auto& o : mOctopuses) {
        if (static_cast<int>(mOpaqueEntities.size()) >= kMaxEntities) break;
        math3d::Vec3 d = math3d::normalize(o.vel + math3d::Vec3{0.0f, 1e-5f, 1e-4f});
        math3d::Vec3 cA, cB;
        PickColors(9, o.seed, time, palA, palB, palC, palD, cA, cB);
        AquariumEntity e{};
        e.posScale[0] = o.pos.x; e.posScale[1] = o.pos.y; e.posScale[2] = o.pos.z; e.posScale[3] = o.size;
        e.dirPhase[0] = d.x;     e.dirPhase[1] = d.y;     e.dirPhase[2] = d.z;     e.dirPhase[3] = o.phase;
        e.colorA[0]   = cA.x;    e.colorA[1]   = cA.y;    e.colorA[2]   = cA.z;    e.colorA[3]   = 9.0f;
        e.colorB[0]   = cB.x;    e.colorB[1]   = cB.y;    e.colorB[2]   = cB.z;    e.colorB[3]   = 1.25f + o.flash;
        e.extra[0]    = 0.0f;    e.extra[1]    = 0.0f;    e.extra[2]    = 1.0f;    e.extra[3]    = o.seed;
        mOpaqueEntities.push_back(e);
    }

    for (const auto& j : mJellies) {
        if (static_cast<int>(mAdditiveEntities.size()) >= kMaxEntities) break;
        math3d::Vec3 cA, cB;
        PickColors(4, j.seed, time, palA, palB, palC, palD, cA, cB);
        AquariumEntity e{};
        e.posScale[0] = j.pos.x; e.posScale[1] = j.pos.y; e.posScale[2] = j.pos.z; e.posScale[3] = j.scale;
        e.dirPhase[0] = 0.0f;    e.dirPhase[1] = 1.0f;    e.dirPhase[2] = 0.0f;    e.dirPhase[3] = j.phase;
        e.colorA[0]   = cA.x;    e.colorA[1]   = cA.y;    e.colorA[2]   = cA.z;    e.colorA[3]   = 4.0f;
        e.colorB[0]   = cB.x;    e.colorB[1]   = cB.y;    e.colorB[2]   = cB.z;    e.colorB[3]   = 1.25f;
        e.extra[0]    = 0.0f;    e.extra[1]    = 0.0f;    e.extra[2]    = 0.85f;   e.extra[3]    = j.seed;
        mAdditiveEntities.push_back(e);
    }

    for (const auto& b : mBubbles) {
        if (static_cast<int>(mAdditiveEntities.size()) >= kMaxEntities) break;
        float heightGrow = 1.0f + math3d::clamp((b.pos.y - mMinY) / 18.0f, 0.0f, 1.0f) * 0.45f;
        AquariumEntity e{};
        e.posScale[0] = b.pos.x; e.posScale[1] = b.pos.y; e.posScale[2] = b.pos.z; e.posScale[3] = b.radius * heightGrow;
        e.dirPhase[0] = 0.0f;    e.dirPhase[1] = 0.0f;    e.dirPhase[2] = 1.0f;    e.dirPhase[3] = b.phase;
        e.colorA[0]   = 0.25f;   e.colorA[1]   = 0.95f;   e.colorA[2]   = 1.35f;   e.colorA[3]   = 6.0f;
        e.colorB[0]   = 0.92f;   e.colorB[1]   = 0.28f;   e.colorB[2]   = 1.25f;   e.colorB[3]   = 1.25f;
        e.extra[0]    = 0.0f;    e.extra[1]    = 0.0f;    e.extra[2]    = 0.72f;   e.extra[3]    = b.seed;
        mAdditiveEntities.push_back(e);
    }

    for (const auto& fo : mFoodOrbs) {
        if (static_cast<int>(mAdditiveEntities.size()) >= kMaxEntities) break;
        AquariumEntity e{};
        e.posScale[0] = fo.pos.x; e.posScale[1] = fo.pos.y; e.posScale[2] = fo.pos.z; e.posScale[3] = 0.22f;
        e.dirPhase[0] = 0.0f;     e.dirPhase[1] = 0.0f;     e.dirPhase[2] = 1.0f;     e.dirPhase[3] = time * 4.0f + fo.seed * 6.28f;
        e.colorA[0]   = 1.25f;    e.colorA[1]   = 0.92f;    e.colorA[2]   = 0.14f;    e.colorA[3]   = 6.0f;
        e.colorB[0]   = 0.14f;    e.colorB[1]   = 1.15f;    e.colorB[2]   = 0.98f;    e.colorB[3]   = 1.65f;
        e.extra[0]    = 0.0f;     e.extra[1]    = 1.0f;     e.extra[2]    = 0.95f;    e.extra[3]    = fo.seed;
        mAdditiveEntities.push_back(e);
    }

    for (const auto& r : mBiteRings) {
        if (static_cast<int>(mAdditiveEntities.size()) >= kMaxEntities) break;
        float u = r.age / r.maxAge;
        float radius = 0.45f + u * 2.8f;
        AquariumEntity e{};
        e.posScale[0] = r.pos.x;   e.posScale[1] = r.pos.y;   e.posScale[2] = r.pos.z;   e.posScale[3] = radius;
        e.dirPhase[0] = 0.0f;      e.dirPhase[1] = 0.0f;      e.dirPhase[2] = 1.0f;      e.dirPhase[3] = u;
        e.colorA[0]   = r.color.x; e.colorA[1] = r.color.y; e.colorA[2] = r.color.z; e.colorA[3] = 6.0f;
        e.colorB[0]   = 0.10f;     e.colorB[1] = 1.00f;     e.colorB[2] = 1.25f;     e.colorB[3] = 2.1f * (1.0f - u);
        e.extra[0]    = 0.0f;      e.extra[1]  = 2.0f;      e.extra[2]  = (1.0f - u); e.extra[3]   = 0.5f;
        mAdditiveEntities.push_back(e);
    }
}
