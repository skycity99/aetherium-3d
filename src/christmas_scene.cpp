#include "christmas_scene.h"
#include <algorithm>
#include <cmath>

namespace {

inline float SnowHillY(float x, float z) {
    float hillRise = std::max(0.0f, -4.0f - z) * 0.13f;
    return -7.0f + hillRise
         + 0.45f * std::sin(x * 0.11f + z * 0.09f)
         + 0.30f * std::cos(z * 0.15f - x * 0.07f);
}

inline math3d::Vec3 SafeNorm(const math3d::Vec3& v, const math3d::Vec3& fallback) {
    float len = math3d::length(v);
    if (len < 1e-5f) return fallback;
    return v * (1.0f / len);
}

static const math3d::Vec3 kFestiveBulbs[8] = {
    {1.35f, 0.14f, 0.18f}, // Ruby Red
    {1.38f, 0.96f, 0.14f}, // Warm Gold
    {0.14f, 1.32f, 0.48f}, // Emerald Green
    {0.16f, 0.88f, 1.40f}, // Ice Cyan-Blue
    {1.36f, 0.48f, 0.08f}, // Cozy Tangerine
    {1.32f, 0.22f, 0.98f}, // Festive Magenta
    {0.64f, 0.40f, 1.38f}, // Starlight Violet
    {1.35f, 1.12f, 0.84f}  // Warm Champagne
};

static const math3d::Vec3 kGiftColors[6] = {
    {0.96f, 0.14f, 0.22f},
    {0.12f, 0.72f, 0.36f},
    {0.16f, 0.50f, 1.00f},
    {1.00f, 0.76f, 0.14f},
    {0.82f, 0.22f, 0.92f},
    {0.98f, 0.95f, 0.90f}
};

static const math3d::Vec3 kRibbonColors[6] = {
    {1.10f, 0.90f, 0.22f},
    {1.05f, 0.18f, 0.24f},
    {1.00f, 0.98f, 0.94f},
    {1.05f, 0.14f, 0.22f},
    {1.10f, 0.90f, 0.26f},
    {0.98f, 0.16f, 0.24f}
};

} // namespace

const char* ChristmasScene::GetAtmosphereName() const {
    switch (mAtmosphere) {
        case ChristmasAtmosphere::AuroraWinter: return "AURORA";
        case ChristmasAtmosphere::MoonlitFrost: return "MOON";
        default:                                return "STARRY";
    }
}

const char* ChristmasScene::GetSnowLevelName() const {
    switch (mSnowLevel) {
        case ChristmasSnowLevel::Gentle:   return "GENTLE";
        case ChristmasSnowLevel::Blizzard: return "BLIZZARD";
        default:                           return "COZY";
    }
}

const char* ChristmasScene::GetDensityName() const {
    switch (mDensity) {
        case ChristmasDensity::Village:    return "VILLAGE";
        case ChristmasDensity::Wonderland: return "WONDER";
        default:                           return "TOWN";
    }
}

const char* ChristmasScene::GetLightModeName() const {
    switch (mLightMode) {
        case ChristmasLightMode::WarmClassic:  return "WARM";
        case ChristmasLightMode::FrostPalette: return "PALETTE";
        default:                               return "MULTI";
    }
}

const char* ChristmasScene::GetWildlifeLevelName() const {
    switch (mWildlifeLevel) {
        case ChristmasWildlifeLevel::Calm:       return "CALM";
        case ChristmasWildlifeLevel::Wonderland: return "FULL";
        default:                                 return "LIVELY";
    }
}

int ChristmasScene::GetAnimalCount() const {
    return static_cast<int>(mBunnies.size() + mOwls.size() + mCritters.size() + mRobins.size() + mDeer.size());
}

void ChristmasScene::Init(uint32_t seed) {
    mRng = math3d::Rng(seed ? seed : 0x1225C415u);
    mOpaqueEntities.reserve(1536);
    mAdditiveEntities.reserve(6144);
    RollLayoutParameters();
    RebuildScene();
}

void ChristmasScene::SetSnowLevel(ChristmasSnowLevel s) {
    if (mSnowLevel == s) return;
    mSnowLevel = s;
    RebuildSnowflakes();
}

void ChristmasScene::SetDensity(ChristmasDensity d) {
    if (mDensity == d) return;
    mDensity = d;
    RebuildScene();
}

void ChristmasScene::SetWildlifeLevel(ChristmasWildlifeLevel w) {
    if (mWildlifeLevel == w) return;
    mWildlifeLevel = w;
    RebuildWildlife();
}

void ChristmasScene::RollLayoutParameters() {
    mLayoutStyle = static_cast<int>(mRng.nextU32() % 4u);
    mLayoutSeed = mRng.nextFloat();
}

void ChristmasScene::RandomizeVillageLayout(uint32_t seed) {
    mRng = math3d::Rng(seed ? seed : 0x12257777u);
    RollLayoutParameters();
    RebuildScene();
    mBloomPulse = 0.80f;
}

void ChristmasScene::Mutate(uint32_t seed) {
    RandomizeVillageLayout(seed);
    TriggerMagicSpectacle();
}

void ChristmasScene::TriggerMagicSpectacle() {
    mMeteorShowerActive = 6.5f;
    mSantaLowPassTimer = 8.0f;
    mBloomPulse = 1.0f;
    mMagicBurst = 1.0f;
    for (int i = 0; i < 16; ++i) {
        SpawnMeteor(true);
    }
    for (size_t i = 0; i < mOwls.size(); ++i) {
        if (!mOwls[i].flying && !mTrees.empty()) {
            mOwls[i].perchTimer = std::min(mOwls[i].perchTimer, 0.12f + 0.16f * static_cast<float>(i % 4u));
        }
    }
    for (size_t i = 0; i < mRobins.size(); ++i) {
        if (!mRobins[i].flying) {
            mRobins[i].waitTimer = std::min(mRobins[i].waitTimer, 0.1f + 0.14f * static_cast<float>(i % 5u));
        }
    }
}

math3d::Vec2 ChristmasScene::EvalWind(float x, float z, float time) const {
    float snowScale = (mSnowLevel == ChristmasSnowLevel::Blizzard) ? 1.85f
                    : ((mSnowLevel == ChristmasSnowLevel::Gentle) ? 0.55f : 1.0f);
    float wx = (0.72f + 0.55f * std::sin(time * 0.25f + z * 0.08f)) * snowScale;
    float wz = (0.20f + 0.35f * std::cos(time * 0.21f + x * 0.07f)) * snowScale;
    return {wx, wz};
}

math3d::Vec3 ChristmasScene::GetTreePerchWorldPos(int treeIdx, float heightFrac, float angleRad) const {
    if (mTrees.empty()) return {0.0f, -4.0f, -4.0f};
    const Tree& tr = mTrees[static_cast<size_t>(std::clamp(treeIdx, 0, static_cast<int>(mTrees.size()) - 1))];
    float coneR = (1.0f - math3d::clamp(heightFrac, 0.15f, 0.99f)) * tr.height * 0.42f * tr.aspect;
    if (heightFrac > 0.95f) coneR = 0.02f;
    return {
        tr.pos.x + std::cos(angleRad) * coneR + tr.swayX * heightFrac,
        tr.pos.y + tr.height * heightFrac,
        tr.pos.z + std::sin(angleRad) * coneR + tr.swayZ * heightFrac
    };
}

void ChristmasScene::RebuildScene() {
    mTrees.clear();
    mCabins.clear();
    mProps.clear();
    mFestoons.clear();
    mSmokePuffs.clear();
    mComets.clear();
    mMeteors.clear();
    mSparks.clear();

    // 1. Place Cozy Cabins in a warm semicircle / village lane
    int cabinCount = (mDensity == ChristmasDensity::Village) ? 4
                   : ((mDensity == ChristmasDensity::Wonderland) ? 7 : 5);
    for (int i = 0; i < cabinCount; ++i) {
        Cabin c;
        float frac = (cabinCount > 1) ? (static_cast<float>(i) / static_cast<float>(cabinCount - 1)) : 0.5f;
        float ang = -1.15f + frac * 2.30f + mRng.range(-0.12f, 0.12f);
        float rad = (i % 2 == 0) ? mRng.range(10.5f, 14.5f) : mRng.range(15.0f, 20.5f);
        c.pos.x = std::sin(ang) * rad;
        c.pos.z = -3.8f - std::cos(ang) * rad * 0.55f;
        c.yaw = -ang * 0.72f + mRng.range(-0.20f, 0.20f);
        c.pos.x = math3d::clamp(c.pos.x, -26.0f, 26.0f);
        c.pos.z = math3d::clamp(c.pos.z, -21.0f, 3.5f);
        c.pos.y = SnowHillY(c.pos.x, c.pos.z) - 0.08f;
        c.scale = mRng.range(2.1f, 2.8f);
        c.aspect = mRng.range(0.95f, 1.15f);
        c.smokeTimer = mRng.range(0.0f, 0.3f);
        c.seed = mRng.nextFloat();
        mCabins.push_back(c);

        // Slender Victorian streetlamp beside each cabin porch (off-center so never blocking view)
        Prop lamp;
        float lx = c.pos.x + std::sin(c.yaw) * (c.scale * 1.2f) + std::cos(c.yaw) * 1.5f;
        float lz = c.pos.z + std::cos(c.yaw) * (c.scale * 1.2f) - std::sin(c.yaw) * 1.5f;
        lamp.pos = {lx, SnowHillY(lx, lz) - 0.04f, lz};
        lamp.yaw = c.yaw;
        lamp.scale = mRng.range(1.9f, 2.3f);
        lamp.subStyle = 3;
        lamp.colA = {0.10f, 0.12f, 0.18f};
        lamp.colB = {1.25f, 0.84f, 0.28f};
        lamp.seed = mRng.nextFloat();
        mProps.push_back(lamp);
    }

    // 2. Grand Hero Plaza Christmas Tree + Dense Forest of Varied-Size Christmas Trees
    {
        Tree hero;
        float hx = (mLayoutStyle == 1) ? mRng.range(-2.5f, 2.5f) : 0.0f;
        float hz = -4.0f;
        hero.pos = {hx, SnowHillY(hx, hz) - 0.05f, hz};
        hero.height = mRng.range(6.6f, 7.6f);
        hero.aspect = mRng.range(0.95f, 1.08f);
        hero.phase = mRng.range(0.0f, math3d::kTwoPi);
        hero.bulbCount = 96;
        hero.ornCount = 24;
        hero.isHero = true;
        hero.seed = mRng.nextFloat();
        mTrees.push_back(hero);
    }

    int extraTrees = (mDensity == ChristmasDensity::Village) ? 54
                   : ((mDensity == ChristmasDensity::Wonderland) ? 119 : 84);
    for (int i = 0; i < extraTrees; ++i) {
        Tree tr;
        float x = 0.0f, z = 0.0f;
        for (int attempt = 0; attempt < 10; ++attempt) {
            if (i < 16) {
                // Intimate foreground & plaza-framing varied trees (highly visible at eye level!)
                float side = (i % 2 == 0) ? -1.0f : 1.0f;
                x = side * mRng.range(3.6f, 15.5f);
                z = mRng.range(-6.5f, 6.0f);
            } else if (mLayoutStyle == 3 && (i % 3) != 0) {
                float laneSide = (i % 2 == 0) ? -1.0f : 1.0f;
                z = mRng.range(-24.0f, 5.5f);
                x = laneSide * mRng.range(4.0f, 19.0f) + mRng.range(-2.5f, 2.5f);
            } else {
                z = mRng.range(-26.0f, 6.5f);
                x = mRng.range(-33.0f, 33.0f);
            }
            bool clear = true;
            float dxH = x - mTrees[0].pos.x;
            float dzH = z - mTrees[0].pos.z;
            if (dxH * dxH + dzH * dzH < 13.5f) clear = false;
            // Keep open central camera corridor x in [-3.0, 3.0], z > 0.5 clear
            if (std::fabs(x) < 2.8f && z > 0.2f) clear = false;
            for (const auto& cb : mCabins) {
                float dx = x - cb.pos.x;
                float dz = z - cb.pos.z;
                float minD = cb.scale * 1.38f;
                if (dx * dx + dz * dz < minD * minD) { clear = false; break; }
            }
            if (clear) break;
        }
        tr.pos = {x, SnowHillY(x, z) - 0.06f, z};
        float sizeRoll = mRng.nextFloat();
        if (sizeRoll < 0.28f) {
            tr.height = mRng.range(1.55f, 2.45f);
            tr.bulbCount = 16;
            tr.ornCount = 4;
        } else if (sizeRoll < 0.72f) {
            tr.height = mRng.range(2.65f, 4.10f);
            tr.bulbCount = 28;
            tr.ornCount = 7;
        } else {
            tr.height = mRng.range(4.20f, 5.65f);
            tr.bulbCount = 42;
            tr.ornCount = 10;
        }
        tr.aspect = mRng.range(0.82f, 1.24f);
        tr.phase = mRng.range(0.0f, math3d::kTwoPi);
        tr.seed = mRng.nextFloat();
        mTrees.push_back(tr);
    }

    // 3. Overhead Festoon Fairy-Light Strings linking Hero Tree -> Cabins & Foreground Trees
    for (size_t i = 0; i < mCabins.size(); ++i) {
        FestoonStrand fs;
        fs.a = { mTrees[0].pos.x, mTrees[0].pos.y + mTrees[0].height * 0.72f, mTrees[0].pos.z };
        fs.b = { mCabins[i].pos.x, mCabins[i].pos.y + mCabins[i].scale * 1.15f, mCabins[i].pos.z };
        fs.sag = 1.25f;
        fs.bulbs = 12;
        fs.seed = mCabins[i].seed;
        mFestoons.push_back(fs);
    }
    for (size_t i = 1; i < std::min<size_t>(mTrees.size(), 9); ++i) {
        FestoonStrand fs;
        size_t nextIdx = (i + 1 < std::min<size_t>(mTrees.size(), 9)) ? (i + 1) : 1;
        fs.a = { mTrees[i].pos.x, mTrees[i].pos.y + mTrees[i].height * 0.70f, mTrees[i].pos.z };
        fs.b = { mTrees[nextIdx].pos.x, mTrees[nextIdx].pos.y + mTrees[nextIdx].height * 0.70f, mTrees[nextIdx].pos.z };
        if (math3d::length(fs.b - fs.a) < 18.0f) {
            fs.sag = 0.85f;
            fs.bulbs = 10;
            fs.seed = mTrees[i].seed;
            mFestoons.push_back(fs);
        }
    }

    // 4. Abundant Gift Piles around Hero Tree, Trees, and Cabins
    int giftCount = (mDensity == ChristmasDensity::Village) ? 45
                  : ((mDensity == ChristmasDensity::Wonderland) ? 90 : 65);
    for (int i = 0; i < giftCount; ++i) {
        Prop g;
        int hostTree = (i < giftCount / 2) ? 0 : static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(std::min<int>(18, static_cast<int>(mTrees.size()))));
        const Tree& tr = mTrees[static_cast<size_t>(hostTree)];
        float ang = mRng.range(0.0f, math3d::kTwoPi);
        float rad = (hostTree == 0) ? mRng.range(1.1f, 3.8f) : mRng.range(0.65f, 1.55f);
        g.pos.x = tr.pos.x + std::cos(ang) * rad;
        g.pos.z = tr.pos.z + std::sin(ang) * rad;
        g.pos.y = SnowHillY(g.pos.x, g.pos.z) - 0.02f;
        g.yaw = mRng.range(0.0f, math3d::kTwoPi);
        g.scale = mRng.range(0.42f, 0.92f);
        g.subStyle = 0;
        int ci = static_cast<int>(mRng.nextU32() % 6u);
        g.colA = kGiftColors[ci];
        g.colB = kRibbonColors[ci];
        g.seed = mRng.nextFloat();
        mProps.push_back(g);
    }

    // 5. Giant Walkway Candy Canes lining the central festive avenue
    int caneCount = (mDensity == ChristmasDensity::Village) ? 14
                  : ((mDensity == ChristmasDensity::Wonderland) ? 28 : 20);
    for (int i = 0; i < caneCount; ++i) {
        Prop cc;
        float side = (i % 2 == 0) ? -1.0f : 1.0f;
        float row = static_cast<float>(i / 2) * 1.45f;
        cc.pos.x = side * (2.6f + 0.35f * std::sin(row * 0.5f));
        cc.pos.z = 5.5f - row * 0.95f;
        cc.pos.y = SnowHillY(cc.pos.x, cc.pos.z) - 0.03f;
        cc.yaw = (side < 0.0f) ? 0.35f : -0.35f;
        cc.scale = mRng.range(1.15f, 1.45f);
        cc.subStyle = 2;
        cc.colA = {1.05f, 0.12f, 0.16f};
        cc.colB = {1.02f, 1.02f, 1.06f};
        cc.seed = 1.0f; // flag > 0.5 means Candy Cane
        mProps.push_back(cc);
    }

    // 6. Chubby Jolly Snowmen
    int snowmanCount = (mDensity == ChristmasDensity::Village) ? 3
                     : ((mDensity == ChristmasDensity::Wonderland) ? 6 : 4);
    for (int i = 0; i < snowmanCount; ++i) {
        Prop sm;
        float sx = (i == 0) ? -3.8f : ((i == 1) ? 4.1f : mRng.range(-15.0f, 15.0f));
        float sz = (i < 2) ? 0.8f : mRng.range(-10.0f, 4.8f);
        sm.pos = {sx, SnowHillY(sx, sz) - 0.04f, sz};
        sm.yaw = std::atan2(-sx, 10.0f - sz) + mRng.range(-0.30f, 0.30f);
        sm.scale = mRng.range(1.25f, 1.65f);
        sm.subStyle = 1;
        sm.colA = {0.95f, 0.97f, 1.00f};
        sm.colB = {1.02f, 0.14f, 0.18f};
        sm.phase = mRng.range(0.0f, math3d::kTwoPi);
        sm.seed = mRng.nextFloat();
        mProps.push_back(sm);
    }

    // 7. Side-Path Slender Victorian Streetlamps (kept away from dead-center lens)
    for (int i = 0; i < 4; ++i) {
        Prop lamp;
        float side = (i % 2 == 0) ? -1.0f : 1.0f;
        float lx = side * (4.6f + static_cast<float>(i / 2) * 3.8f);
        float lz = 3.2f - static_cast<float>(i / 2) * 4.8f;
        lamp.pos = {lx, SnowHillY(lx, lz) - 0.04f, lz};
        lamp.scale = 2.15f;
        lamp.subStyle = 3;
        lamp.colA = {0.10f, 0.12f, 0.18f};
        lamp.colB = {1.25f, 0.84f, 0.28f};
        lamp.seed = mRng.nextFloat();
        mProps.push_back(lamp);
    }

    // 8. Grand Dual-Tail Comets clearly visible across the pure black sky
    for (int i = 0; i < 2; ++i) {
        Comet cm;
        cm.pos = { -26.0f + i * 24.0f, 7.2f + i * 2.4f, -34.0f - i * 6.0f };
        cm.vel = { 1.65f - i * 0.45f, -0.18f, 0.12f };
        cm.scale = (i == 0) ? 2.6f : 1.9f;
        cm.headColor = (i == 0) ? math3d::Vec3{0.96f, 1.00f, 1.32f} : math3d::Vec3{1.25f, 0.98f, 0.72f};
        cm.tailColor = (i == 0) ? math3d::Vec3{0.35f, 0.80f, 1.32f} : math3d::Vec3{0.62f, 0.90f, 1.25f};
        cm.seed = mRng.nextFloat();
        mComets.push_back(cm);
    }

    for (int i = 0; i < 7; ++i) {
        SpawnMeteor(false);
    }

    RebuildSnowflakes();
    RebuildWildlife();
}

void ChristmasScene::RebuildSnowflakes() {
    mSnowflakes.clear();
    int count = (mSnowLevel == ChristmasSnowLevel::Gentle) ? 380
              : ((mSnowLevel == ChristmasSnowLevel::Blizzard) ? 1050 : 680);
    mSnowflakes.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        Snowflake s;
        bool isBokeh = (i % 7) == 0;
        s.style = isBokeh ? 1 : 0;
        s.pos = {
            mRng.range(-26.0f, 26.0f),
            mRng.range(-6.5f, 12.5f),
            isBokeh ? mRng.range(3.0f, 11.5f) : mRng.range(-22.0f, 11.0f)
        };
        s.vel = { mRng.range(-0.4f, 0.9f), mRng.range(-2.3f, -1.0f), mRng.range(-0.3f, 0.3f) };
        s.size = isBokeh ? mRng.range(0.42f, 0.78f) : mRng.range(0.18f, 0.38f);
        s.phase = mRng.range(0.0f, math3d::kTwoPi);
        s.spinRate = mRng.range(1.2f, 3.4f);
        s.alpha = isBokeh ? mRng.range(0.32f, 0.56f) : mRng.range(0.68f, 0.98f);
        s.seed = mRng.nextFloat();
        mSnowflakes.push_back(s);
    }
}

void ChristmasScene::RebuildWildlife() {
    mBunnies.clear();
    mOwls.clear();
    mCritters.clear();
    mRobins.clear();
    mDeer.clear();

    int famCount = (mWildlifeLevel == ChristmasWildlifeLevel::Calm) ? 2
                 : ((mWildlifeLevel == ChristmasWildlifeLevel::Wonderland) ? 4 : 3);
    static const math3d::Vec3 kBunnyFurs[4] = {
        {0.98f, 0.98f, 1.02f}, // Snow White
        {0.96f, 0.88f, 0.76f}, // Warm Cream
        {0.86f, 0.74f, 0.64f}, // Soft Cocoa
        {0.98f, 0.92f, 0.95f}  // Blossom White
    };

    // 1. Snow Bunny Families prominent in the foreground lit plaza
    for (int f = 0; f < famCount; ++f) {
        float cx = -4.8f + static_cast<float>(f) * (9.6f / std::max(famCount - 1, 1)) + mRng.range(-0.8f, 0.8f);
        float cz = mRng.range(-1.8f, 4.8f);
        int parentIdx = static_cast<int>(mBunnies.size());
        math3d::Vec3 famFur = kBunnyFurs[f % 4];

        int adults = (mWildlifeLevel == ChristmasWildlifeLevel::Calm) ? 1 : 2;
        for (int a = 0; a < adults; ++a) {
            Bunny b;
            float bx = cx + (a == 0 ? 0.0f : 1.0f);
            float bz = cz + (a == 0 ? 0.0f : -0.6f);
            b.pos = {bx, SnowHillY(bx, bz), bz};
            b.homePos = b.pos;
            b.targetPos = {cx + mRng.range(-4.8f, 4.8f), 0.0f, cz + mRng.range(-3.2f, 2.8f)};
            b.targetPos.y = SnowHillY(b.targetPos.x, b.targetPos.z);
            b.familyId = f;
            b.parentIdx = (a == 0) ? -1 : parentIdx;
            b.isBaby = false;
            b.scale = mRng.range(0.92f, 1.12f);
            b.hopPhase = mRng.range(0.0f, math3d::kTwoPi);
            b.furColor = famFur;
            b.seed = mRng.nextFloat();
            mBunnies.push_back(b);
        }

        int babies = (mWildlifeLevel == ChristmasWildlifeLevel::Wonderland) ? 3 : 2;
        for (int k = 0; k < babies; ++k) {
            Bunny baby;
            float bx = cx - 0.85f * static_cast<float>(k + 1) + mRng.range(-0.3f, 0.3f);
            float bz = cz + mRng.range(-0.6f, 0.6f);
            baby.pos = {bx, SnowHillY(bx, bz), bz};
            baby.homePos = baby.pos;
            baby.targetPos = baby.pos;
            baby.familyId = f;
            baby.parentIdx = parentIdx;
            baby.isBaby = true;
            baby.scale = mRng.range(0.54f, 0.68f);
            baby.hopPhase = mRng.range(0.0f, math3d::kTwoPi);
            baby.furColor = famFur;
            baby.seed = mRng.nextFloat();
            mBunnies.push_back(baby);
        }
    }

    // 2. Expressive Blinking Owls perched on foreground/midground trees & flying between them
    int owlCount = (mWildlifeLevel == ChristmasWildlifeLevel::Calm) ? 5
                 : ((mWildlifeLevel == ChristmasWildlifeLevel::Wonderland) ? 10 : 7);
    int nearTreeCap = std::max(1, std::min<int>(18, static_cast<int>(mTrees.size())));
    for (int i = 0; i < owlCount; ++i) {
        Owl o;
        o.perchTreeIdx = (i * 2) % nearTreeCap;
        o.targetTreeIdx = o.perchTreeIdx;
        float hFrac = (o.perchTreeIdx == 0) ? mRng.range(0.52f, 0.84f) : mRng.range(0.74f, 0.96f);
        float ang = 1.57f + mRng.range(-0.85f, 0.85f);
        o.pos = GetTreePerchWorldPos(o.perchTreeIdx, hFrac, ang);
        o.fwd = SafeNorm({mRng.range(-0.35f, 0.35f), 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f});
        o.perchTimer = mRng.range(1.2f, 5.2f);
        o.blinkTimer = mRng.range(0.3f, 2.8f);
        o.blinkOpen = 1.0f;
        o.style = i % 2;
        o.scale = mRng.range(0.68f, 0.88f);
        o.seed = mRng.nextFloat();
        mOwls.push_back(o);
    }

    // 3. Winter Foxes
    int foxCount = (mWildlifeLevel == ChristmasWildlifeLevel::Calm) ? 2
                 : ((mWildlifeLevel == ChristmasWildlifeLevel::Wonderland) ? 4 : 3);
    for (int i = 0; i < foxCount; ++i) {
        GroundCritter fx;
        float x = mRng.range(-12.0f, 12.0f);
        float z = mRng.range(-7.5f, 4.8f);
        fx.pos = {x, SnowHillY(x, z), z};
        fx.homePos = fx.pos;
        fx.targetPos = {mRng.range(-11.0f, 11.0f), 0.0f, mRng.range(-6.5f, 4.8f)};
        fx.targetPos.y = SnowHillY(fx.targetPos.x, fx.targetPos.z);
        fx.subStyle = 0;
        fx.scale = mRng.range(0.82f, 0.98f);
        if (i == foxCount - 1 && foxCount >= 3) {
            fx.colA = {0.94f, 0.96f, 1.02f};
            fx.colB = {0.72f, 0.86f, 1.00f};
        } else {
            fx.colA = {1.00f, 0.44f, 0.12f};
            fx.colB = {0.98f, 0.96f, 0.94f};
        }
        fx.phase = mRng.range(0.0f, math3d::kTwoPi);
        fx.seed = mRng.nextFloat();
        mCritters.push_back(fx);
    }

    // 4. Fluffy Squirrels near foreground trees & gifts
    int sqCount = (mWildlifeLevel == ChristmasWildlifeLevel::Calm) ? 3
                : ((mWildlifeLevel == ChristmasWildlifeLevel::Wonderland) ? 7 : 5);
    for (int i = 0; i < sqCount; ++i) {
        GroundCritter sq;
        const Tree& host = mTrees[static_cast<size_t>(i % std::min(nearTreeCap, 8))];
        float x = host.pos.x + mRng.range(-2.2f, 2.2f);
        float z = host.pos.z + mRng.range(0.7f, 2.6f);
        sq.pos = {x, SnowHillY(x, z), z};
        sq.homePos = host.pos;
        sq.targetPos = sq.pos;
        sq.subStyle = 1;
        sq.scale = mRng.range(0.52f, 0.64f);
        sq.colA = {0.78f, 0.42f, 0.18f};
        sq.colB = {0.96f, 0.86f, 0.74f};
        sq.phase = mRng.range(0.0f, math3d::kTwoPi);
        sq.seed = mRng.nextFloat();
        mCritters.push_back(sq);
    }

    // 5. Cozy Cabin Porch Pets
    int petCount = std::min<int>(2, static_cast<int>(mCabins.size()));
    for (int i = 0; i < petCount; ++i) {
        const Cabin& cb = mCabins[static_cast<size_t>(i)];
        GroundCritter pet;
        float px = cb.pos.x + std::sin(cb.yaw) * (cb.scale * 1.15f);
        float pz = cb.pos.z + std::cos(cb.yaw) * (cb.scale * 1.15f);
        pet.pos = {px, SnowHillY(px, pz), pz};
        pet.homePos = pet.pos;
        pet.targetPos = pet.pos;
        pet.fwd = SafeNorm({std::sin(cb.yaw), 0.0f, std::cos(cb.yaw)}, {0.0f, 0.0f, 1.0f});
        pet.subStyle = 2;
        pet.scale = 0.76f;
        pet.colA = (i == 0) ? math3d::Vec3{0.90f, 0.60f, 0.24f} : math3d::Vec3{0.96f, 0.66f, 0.30f};
        pet.colB = {0.98f, 0.95f, 0.88f};
        pet.phase = mRng.range(0.0f, math3d::kTwoPi);
        pet.seed = mRng.nextFloat();
        mCritters.push_back(pet);
    }

    // 6. Christmas Robins & Red Cardinals
    int robinCount = (mWildlifeLevel == ChristmasWildlifeLevel::Calm) ? 8
                   : ((mWildlifeLevel == ChristmasWildlifeLevel::Wonderland) ? 18 : 12);
    for (int i = 0; i < robinCount; ++i) {
        Robin rb;
        rb.perchTreeIdx = (i * 2 + 1) % nearTreeCap;
        rb.targetTreeIdx = rb.perchTreeIdx;
        float hFrac = mRng.range(0.32f, 0.84f);
        float ang = mRng.range(0.3f, 2.8f);
        rb.pos = GetTreePerchWorldPos(rb.perchTreeIdx, hFrac, ang);
        rb.fwd = SafeNorm({std::cos(ang), 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f});
        rb.waitTimer = mRng.range(0.6f, 3.8f);
        rb.style = i % 2;
        rb.scale = mRng.range(0.36f, 0.48f);
        rb.seed = mRng.nextFloat();
        mRobins.push_back(rb);
    }

    // 7. Woodland Deer & Spotted Fawns
    int deerCount = (mWildlifeLevel == ChristmasWildlifeLevel::Calm) ? 2
                  : ((mWildlifeLevel == ChristmasWildlifeLevel::Wonderland) ? 5 : 3);
    for (int i = 0; i < deerCount; ++i) {
        WoodlandDeer d;
        float side = (i % 2 == 0) ? -1.0f : 1.0f;
        float x = side * mRng.range(6.8f, 15.0f);
        float z = mRng.range(-9.5f, 2.5f);
        d.pos = {x, SnowHillY(x, z), z};
        d.targetPos = {side * mRng.range(5.8f, 16.0f), 0.0f, mRng.range(-10.5f, 3.2f)};
        d.targetPos.y = SnowHillY(d.targetPos.x, d.targetPos.z);
        d.isFawn = (i % 2 == 1);
        d.scale = d.isFawn ? 0.78f : 1.18f;
        d.walkPhase = mRng.range(0.0f, math3d::kTwoPi);
        d.pauseTimer = mRng.range(0.5f, 3.2f);
        d.seed = mRng.nextFloat();
        mDeer.push_back(d);
    }
}

void ChristmasScene::SpawnMeteor(bool showerBurst) {
    if (mMeteors.size() >= 36) return;
    Meteor m;
    float x0 = mRng.range(-28.0f, 28.0f);
    float y0 = mRng.range(2.5f, 13.5f);
    float z0 = mRng.range(-34.0f, -18.0f);
    m.pos = {x0, y0, z0};
    float vx = (x0 > 0.0f ? -1.0f : 1.0f) * mRng.range(13.0f, 22.0f) + mRng.range(-2.5f, 2.5f);
    float vy = mRng.range(-8.5f, -3.2f);
    float vz = mRng.range(-1.5f, 1.5f);
    m.vel = {vx, vy, vz};
    m.maxAge = showerBurst ? mRng.range(0.75f, 1.35f) : mRng.range(0.95f, 1.65f);
    m.scale = showerBurst ? mRng.range(1.10f, 1.75f) : mRng.range(0.95f, 1.45f);
    float tint = mRng.nextFloat();
    if (tint < 0.45f) m.color = {0.90f, 0.98f, 1.35f};
    else if (tint < 0.80f) m.color = {1.30f, 1.02f, 0.62f};
    else m.color = {0.62f, 1.22f, 1.18f};
    m.seed = mRng.nextFloat();
    mMeteors.push_back(m);
}

void ChristmasScene::Update(float dt, float time,
                            const math3d::Vec3& palA, const math3d::Vec3& palB,
                            const math3d::Vec3& palC, const math3d::Vec3& palD,
                            const math3d::Vec4& mouseWorld, float audioBass) {
    float safeDt = std::clamp(dt, 0.001f, 0.05f);
    mBloomPulse = std::max(0.0f, mBloomPulse - safeDt * 0.75f);
    mMagicBurst = std::max(0.0f, mMagicBurst - safeDt * 0.55f);
    mSantaLowPassTimer = std::max(0.0f, mSantaLowPassTimer - safeDt);
    mLightCycleTimer += safeDt;

    math3d::Vec2 windCenter = EvalWind(0.0f, 0.0f, time);
    mWindX = windCenter.x;
    mWindZ = windCenter.y;

    for (auto& tr : mTrees) {
        math3d::Vec2 w = EvalWind(tr.pos.x, tr.pos.z, time);
        float swayAmp = 0.014f + 0.010f * std::sin(time * 1.4f + tr.phase);
        tr.swayX = w.x * swayAmp;
        tr.swayZ = w.y * swayAmp;
    }

    // Cabins fireplace flicker & abundant billowing chimney smoke
    for (auto& cb : mCabins) {
        cb.windowFlicker = 0.84f + 0.18f * std::sin(time * 7.8f + cb.seed * 20.0f)
                         + 0.12f * std::sin(time * 14.3f + cb.seed * 41.0f);
        cb.smokeTimer -= safeDt;
        if (cb.smokeTimer <= 0.0f) {
            cb.smokeTimer = mRng.range(0.18f, 0.34f);
            if (mSmokePuffs.size() < 160) {
                float cy = std::cos(cb.yaw), sy = std::sin(cb.yaw);
                float lx = 0.42f * cb.scale * cb.aspect;
                float ly = 1.42f * cb.scale;
                float lz = -0.22f * cb.scale;
                SmokePuff sp;
                sp.pos = {
                    cb.pos.x + lx * cy + lz * sy,
                    cb.pos.y + ly,
                    cb.pos.z - lx * sy + lz * cy
                };
                sp.vel = {
                    mWindX * 0.62f + mRng.range(-0.18f, 0.18f),
                    mRng.range(1.05f, 1.45f),
                    mWindZ * 0.50f + mRng.range(-0.15f, 0.15f)
                };
                sp.size = mRng.range(0.36f, 0.56f);
                sp.maxAge = mRng.range(4.2f, 6.2f);
                sp.seed = mRng.nextFloat();
                mSmokePuffs.push_back(sp);
            }
        }
    }

    for (int i = static_cast<int>(mSmokePuffs.size()) - 1; i >= 0; --i) {
        SmokePuff& sp = mSmokePuffs[static_cast<size_t>(i)];
        sp.age += safeDt;
        if (sp.age >= sp.maxAge) {
            mSmokePuffs[static_cast<size_t>(i)] = mSmokePuffs.back();
            mSmokePuffs.pop_back();
            continue;
        }
        math3d::Vec2 w = EvalWind(sp.pos.x, sp.pos.z, time);
        sp.vel.x = math3d::lerp(sp.vel.x, w.x * 1.15f + std::sin(time * 1.5f + sp.seed * 12.0f) * 0.40f, safeDt * 1.8f);
        sp.vel.z = math3d::lerp(sp.vel.z, w.y * 0.90f + std::cos(time * 1.3f + sp.seed * 9.0f) * 0.35f, safeDt * 1.8f);
        sp.vel.y = math3d::lerp(sp.vel.y, 0.80f, safeDt * 0.8f);
        sp.pos = sp.pos + sp.vel * safeDt;
        sp.size += safeDt * 0.34f;
    }

    // Santa Sleigh & Reindeer flying right inside eye-level sky band (y = 2.0..6.2)
    mSantaPrevPos = mSantaPos;
    float sAng = time * 0.30f;
    float lowDip = (mSantaLowPassTimer > 0.0f) ? 2.2f : (1.2f * std::max(0.0f, std::sin(time * 0.16f)));
    mSantaPos = {
        std::sin(sAng) * 16.5f + std::sin(sAng * 2.0f) * 2.8f,
        4.6f - lowDip + std::sin(sAng * 2.0f + 0.6f) * 1.6f,
        -9.5f + std::cos(sAng) * 8.5f
    };
    math3d::Vec3 sDelta = mSantaPos - mSantaPrevPos;
    if (math3d::length(sDelta) > 1e-4f) {
        mSantaFwd = SafeNorm(sDelta, mSantaFwd);
    }
    mSantaRoll = math3d::clamp(-std::cos(sAng) * 0.25f, -0.35f, 0.35f);

    mSantaMagicTimer -= safeDt;
    if (mSantaMagicTimer <= 0.0f) {
        mSantaMagicTimer = (mSantaLowPassTimer > 0.0f) ? 0.02f : 0.04f;
        if (mSparks.size() < 260) {
            MagicSpark ms;
            ms.pos = mSantaPos - mSantaFwd * 0.9f + math3d::Vec3{mRng.range(-0.6f, 0.6f), mRng.range(-0.3f, 0.3f), mRng.range(-0.6f, 0.6f)};
            ms.vel = {mRng.range(-0.9f, 0.9f), mRng.range(-1.8f, -0.4f), mRng.range(-0.9f, 0.9f)};
            ms.color = (mRng.nextFloat() < 0.68f) ? math3d::Vec3{1.32f, 0.96f, 0.28f} : math3d::Vec3{1.25f, 0.36f, 0.58f};
            ms.maxAge = mRng.range(1.6f, 2.8f);
            ms.size = mRng.range(0.24f, 0.52f);
            mSparks.push_back(ms);
        }
    }
    for (int i = static_cast<int>(mSparks.size()) - 1; i >= 0; --i) {
        MagicSpark& ms = mSparks[static_cast<size_t>(i)];
        ms.age += safeDt;
        if (ms.age >= ms.maxAge) {
            mSparks[static_cast<size_t>(i)] = mSparks.back();
            mSparks.pop_back();
            continue;
        }
        ms.vel.x += std::sin(time * 3.0f + ms.pos.y) * safeDt * 0.8f;
        ms.pos = ms.pos + ms.vel * safeDt;
    }

    // Update Bunnies
    for (size_t i = 0; i < mBunnies.size(); ++i) {
        Bunny& b = mBunnies[i];
        if (b.parentIdx >= 0 && b.parentIdx < static_cast<int>(mBunnies.size())) {
            const Bunny& p = mBunnies[static_cast<size_t>(b.parentIdx)];
            float followSlot = static_cast<float>((i % 4) + 1);
            float sideOff = ((i & 1u) == 0u ? 1.0f : -1.0f) * (0.55f + 0.25f * followSlot);
            math3d::Vec3 right{p.fwd.z, 0.0f, -p.fwd.x};
            b.targetPos = p.pos - p.fwd * (0.85f * followSlot) + right * sideOff;
            b.targetPos.y = SnowHillY(b.targetPos.x, b.targetPos.z);
        }

        if (b.pauseTimer > 0.0f) {
            b.pauseTimer -= safeDt;
            b.hopHeight = math3d::lerp(b.hopHeight, 0.0f, safeDt * 12.0f);
            b.squash = math3d::lerp(b.squash, 1.0f, safeDt * 10.0f);
            b.earWiggle = std::sin(time * 9.0f + b.seed * 25.0f) * 0.28f;
            if (b.pauseTimer <= 0.0f && b.parentIdx < 0) {
                float nx = math3d::clamp(b.homePos.x + mRng.range(-6.5f, 6.5f), -18.0f, 18.0f);
                float nz = math3d::clamp(b.homePos.z + mRng.range(-4.5f, 3.8f), -11.0f, 6.2f);
                b.targetPos = {nx, SnowHillY(nx, nz), nz};
            }
        } else {
            math3d::Vec3 toT = b.targetPos - b.pos;
            toT.y = 0.0f;
            float dist = math3d::length(toT);
            float stopDist = b.isBaby ? 0.45f : 0.65f;
            if (dist < stopDist) {
                if (b.parentIdx < 0) b.pauseTimer = mRng.range(1.0f, 2.8f);
                else {
                    b.hopHeight = math3d::lerp(b.hopHeight, 0.0f, safeDt * 12.0f);
                    b.squash = math3d::lerp(b.squash, 1.0f, safeDt * 10.0f);
                    b.earWiggle = std::sin(time * 7.5f + b.seed * 19.0f) * 0.24f;
                }
            } else {
                math3d::Vec3 dir = toT * (1.0f / dist);
                b.fwd = SafeNorm(math3d::lerp(b.fwd, dir, std::min(safeDt * 7.0f, 1.0f)), dir);
                float hopRate = b.isBaby ? 9.8f : 7.2f;
                b.hopPhase += safeDt * hopRate;
                float hopArc = std::max(0.0f, std::sin(b.hopPhase));
                float spd = (b.isBaby ? 2.6f : 2.2f) * (0.45f + 0.85f * hopArc);
                b.pos.x += b.fwd.x * spd * safeDt;
                b.pos.z += b.fwd.z * spd * safeDt;
                b.pos.y = SnowHillY(b.pos.x, b.pos.z);
                b.hopHeight = hopArc * (b.isBaby ? 0.38f : 0.54f);
                b.squash = 0.82f + 0.34f * hopArc;
                b.earWiggle = -hopArc * 0.24f;
            }
        }
    }

    // Update Blinking & Tree-Hopping Owls
    int treeN = std::max(1, static_cast<int>(mTrees.size()));
    int owlHopSpan = std::min(treeN, 22);
    for (size_t i = 0; i < mOwls.size(); ++i) {
        Owl& o = mOwls[i];
        o.blinkTimer -= safeDt;
        if (o.blinkTimer <= 0.0f) {
            o.sleepySquint = (mRng.nextFloat() < 0.28f) && !o.flying;
            o.blinkTimer = o.sleepySquint ? mRng.range(1.8f, 3.4f) : mRng.range(1.4f, 3.8f);
        }
        float blinkTarget = 1.0f;
        if (o.blinkTimer < 0.28f) {
            float u = o.blinkTimer / 0.28f;
            blinkTarget = std::abs(u * 2.0f - 1.0f);
        } else if (o.sleepySquint && !o.flying && o.blinkTimer > 1.0f) {
            blinkTarget = 0.10f;
        }
        o.blinkOpen = math3d::lerp(o.blinkOpen, blinkTarget, std::min(safeDt * 18.0f, 1.0f));

        if (!o.flying) {
            o.flightBlend = math3d::lerp(o.flightBlend, 0.0f, std::min(safeDt * 8.0f, 1.0f));
            o.headTilt = std::sin(time * 1.5f + o.seed * 17.0f) * 0.24f;
            float perchAng = 1.57f + std::sin(o.seed * 31.0f) * 0.85f;
            float perchH = (o.perchTreeIdx == 0) ? (0.52f + 0.30f * o.seed) : (0.76f + 0.18f * o.seed);
            o.pos = GetTreePerchWorldPos(o.perchTreeIdx, perchH, perchAng);

            o.perchTimer -= safeDt;
            if (o.perchTimer <= 0.0f && owlHopSpan > 1) {
                int nextT = (o.perchTreeIdx + 1 + static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(owlHopSpan - 1))) % owlHopSpan;
                o.targetTreeIdx = nextT;
                o.flightStart = o.pos;
                float nextAng = 1.57f + mRng.range(-0.85f, 0.85f);
                float nextH = (nextT == 0) ? mRng.range(0.52f, 0.86f) : mRng.range(0.74f, 0.96f);
                o.flightEnd = GetTreePerchWorldPos(nextT, nextH, nextAng);
                o.flying = true;
                o.flightProgress = 0.0f;
                float dist = math3d::length(o.flightEnd - o.flightStart);
                o.flightDuration = math3d::clamp(dist * 0.22f, 1.5f, 4.0f);
            }
        } else {
            o.flightBlend = math3d::lerp(o.flightBlend, 1.0f, std::min(safeDt * 10.0f, 1.0f));
            o.flightProgress += safeDt / std::max(o.flightDuration, 0.5f);
            o.wingPhase += safeDt * 14.0f;
            if (o.flightProgress >= 1.0f) {
                o.flying = false;
                o.perchTreeIdx = o.targetTreeIdx;
                o.pos = o.flightEnd;
                o.perchTimer = mRng.range(2.6f, 6.8f);
                o.fwd = SafeNorm({mRng.range(-0.35f, 0.35f), 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f});
                o.headTilt = 0.0f;
            } else {
                float u = math3d::smoothstep(0.0f, 1.0f, o.flightProgress);
                math3d::Vec3 p = math3d::lerp(o.flightStart, o.flightEnd, u);
                p.y += std::sin(u * math3d::kPi) * 2.5f;
                math3d::Vec3 velDir = p - o.pos;
                if (math3d::length(velDir) > 1e-4f) o.fwd = SafeNorm(velDir, o.fwd);
                o.pos = p;
                o.headTilt = std::sin(o.wingPhase * 0.3f) * 0.14f;
            }
        }
    }

    // Update Critters (Foxes, Squirrels, Cabin Pets)
    for (auto& cr : mCritters) {
        if (cr.subStyle == 2) {
            cr.tailWag = std::sin(time * 8.0f + cr.seed * 12.0f);
            cr.phase = std::sin(time * 2.6f + cr.seed * 8.0f) * 0.06f;
            continue;
        }
        if (cr.waitTimer > 0.0f) {
            cr.waitTimer -= safeDt;
            cr.tailWag = std::sin(time * (cr.subStyle == 0 ? 4.0f : 6.4f) + cr.seed * 15.0f);
            if (cr.waitTimer <= 0.0f) {
                float range = (cr.subStyle == 0) ? 12.0f : 3.2f;
                float nx = math3d::clamp(cr.homePos.x + mRng.range(-range, range), -20.0f, 20.0f);
                float nz = math3d::clamp(cr.homePos.z + mRng.range(-range * 0.6f, range * 0.6f), -13.0f, 6.5f);
                cr.targetPos = {nx, SnowHillY(nx, nz), nz};
            }
        } else {
            math3d::Vec3 toT = cr.targetPos - cr.pos;
            toT.y = 0.0f;
            float dist = math3d::length(toT);
            if (dist < 0.55f) {
                cr.waitTimer = mRng.range(1.4f, 3.6f);
            } else {
                math3d::Vec3 dir = toT * (1.0f / dist);
                cr.fwd = SafeNorm(math3d::lerp(cr.fwd, dir, std::min(safeDt * 6.0f, 1.0f)), dir);
                float spd = (cr.subStyle == 0) ? 2.8f : 2.5f;
                cr.phase += safeDt * (cr.subStyle == 0 ? 9.0f : 13.0f);
                cr.pos.x += cr.fwd.x * spd * safeDt;
                cr.pos.z += cr.fwd.z * spd * safeDt;
                cr.pos.y = SnowHillY(cr.pos.x, cr.pos.z)
                          + ((cr.subStyle == 1) ? std::max(0.0f, std::sin(cr.phase)) * 0.30f : 0.0f);
                cr.tailWag = std::sin(cr.phase * 0.6f);
            }
        }
    }

    // Update Robins & Cardinals
    for (auto& rb : mRobins) {
        if (!rb.flying) {
            rb.waitTimer -= safeDt;
            rb.wingPhase = 0.0f;
            float pAng = 1.57f + std::sin(rb.seed * 43.0f) * 1.1f;
            float pH = 0.36f + 0.48f * rb.seed;
            rb.pos = GetTreePerchWorldPos(rb.perchTreeIdx, pH, pAng);
            if (rb.waitTimer <= 0.0f && owlHopSpan > 1) {
                int nextT = (rb.perchTreeIdx + 1 + static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(owlHopSpan - 1))) % owlHopSpan;
                rb.targetTreeIdx = nextT;
                rb.flightStart = rb.pos;
                rb.flightEnd = GetTreePerchWorldPos(nextT, 0.36f + 0.48f * rb.seed, 1.57f + mRng.range(-1.0f, 1.0f));
                rb.flying = true;
                rb.flightProgress = 0.0f;
            }
        } else {
            rb.flightProgress += safeDt * 0.78f;
            rb.wingPhase += safeDt * 24.0f;
            if (rb.flightProgress >= 1.0f) {
                rb.flying = false;
                rb.perchTreeIdx = rb.targetTreeIdx;
                rb.pos = rb.flightEnd;
                rb.waitTimer = mRng.range(1.4f, 4.2f);
            } else {
                float u = math3d::smoothstep(0.0f, 1.0f, rb.flightProgress);
                math3d::Vec3 p = math3d::lerp(rb.flightStart, rb.flightEnd, u);
                p.y += std::sin(u * math3d::kPi) * 1.35f;
                math3d::Vec3 d = p - rb.pos;
                if (math3d::length(d) > 1e-4f) rb.fwd = SafeNorm(d, rb.fwd);
                rb.pos = p;
            }
        }
    }

    // Update Woodland Deer
    for (auto& d : mDeer) {
        if (d.pauseTimer > 0.0f) {
            d.pauseTimer -= safeDt;
            d.lookSky = 0.5f + 0.5f * std::sin(time * 0.8f + d.seed * 9.0f);
            if (d.pauseTimer <= 0.0f) {
                float side = (d.pos.x < 0.0f) ? -1.0f : 1.0f;
                float nx = math3d::clamp(side * mRng.range(6.0f, 16.5f), -22.0f, 22.0f);
                float nz = mRng.range(-11.0f, 3.5f);
                d.targetPos = {nx, SnowHillY(nx, nz), nz};
            }
        } else {
            d.lookSky = math3d::lerp(d.lookSky, 0.0f, safeDt * 4.0f);
            math3d::Vec3 toT = d.targetPos - d.pos;
            toT.y = 0.0f;
            float dist = math3d::length(toT);
            if (dist < 0.65f) {
                d.pauseTimer = mRng.range(2.0f, 4.8f);
            } else {
                math3d::Vec3 dir = toT * (1.0f / dist);
                d.fwd = SafeNorm(math3d::lerp(d.fwd, dir, std::min(safeDt * 4.5f, 1.0f)), dir);
                float spd = d.isFawn ? 1.65f : 1.45f;
                d.walkPhase += safeDt * 5.4f;
                d.pos.x += d.fwd.x * spd * safeDt;
                d.pos.z += d.fwd.z * spd * safeDt;
                d.pos.y = SnowHillY(d.pos.x, d.pos.z);
            }
        }
    }

    // Update 3D Snowflakes
    for (size_t i = 0; i < mSnowflakes.size(); ++i) {
        Snowflake& s = mSnowflakes[i];
        math3d::Vec2 w = EvalWind(s.pos.x, s.pos.z, time);
        s.phase += safeDt * s.spinRate;
        s.vel.x = math3d::lerp(s.vel.x, w.x * 1.55f + std::sin(s.phase) * 0.72f, safeDt * 2.2f);
        s.vel.z = math3d::lerp(s.vel.z, w.y * 1.30f + std::cos(s.phase * 0.8f) * 0.60f, safeDt * 2.2f);
        s.vel.y = math3d::lerp(s.vel.y, -1.45f * ((mSnowLevel == ChristmasSnowLevel::Blizzard) ? 1.45f : 1.0f), safeDt * 2.0f);

        if (std::fabs(mouseWorld.w) > 0.01f) {
            math3d::Vec3 toM{mouseWorld.x - s.pos.x, mouseWorld.y - s.pos.y, mouseWorld.z - s.pos.z};
            float d2 = math3d::dot(toM, toM) + 2.5f;
            if (d2 < 65.0f) {
                math3d::Vec3 swirl{-toM.z, 0.25f, toM.x};
                s.vel = s.vel + swirl * (safeDt * 6.5f / d2);
            }
        }

        s.pos = s.pos + s.vel * safeDt;
        if (s.pos.y < SnowHillY(s.pos.x, s.pos.z) - 0.1f || std::fabs(s.pos.x) > 28.0f || s.pos.z > 12.2f || s.pos.z < -25.0f) {
            s.pos = { mRng.range(-25.0f, 25.0f), mRng.range(9.5f, 13.5f),
                      (s.style == 1) ? mRng.range(3.0f, 11.5f) : mRng.range(-22.0f, 11.0f) };
        }
    }

    // Update Meteor Shower & Grand Comets
    mMeteorShowerTimer -= safeDt;
    if (mMeteorShowerTimer <= 0.0f) {
        mMeteorShowerActive = mRng.range(4.0f, 6.2f);
        mMeteorShowerTimer = mRng.range(11.0f, 19.0f);
    }
    if (mMeteorShowerActive > 0.0f) {
        mMeteorShowerActive = std::max(0.0f, mMeteorShowerActive - safeDt);
        if (mRng.nextFloat() < safeDt * 5.2f) SpawnMeteor(true);
    } else if (mRng.nextFloat() < safeDt * 1.4f) {
        SpawnMeteor(false);
    }

    for (int i = static_cast<int>(mMeteors.size()) - 1; i >= 0; --i) {
        Meteor& m = mMeteors[static_cast<size_t>(i)];
        m.age += safeDt;
        if (m.age >= m.maxAge) {
            mMeteors[static_cast<size_t>(i)] = mMeteors.back();
            mMeteors.pop_back();
            continue;
        }
        m.pos = m.pos + m.vel * safeDt;
    }

    for (size_t i = 0; i < mComets.size(); ++i) {
        Comet& cm = mComets[i];
        cm.phase += safeDt;
        cm.pos = cm.pos + cm.vel * safeDt;
        if (cm.pos.x > 34.0f) {
            cm.pos.x = -34.0f;
            cm.pos.y = 6.5f + mRng.range(0.0f, 4.5f);
        }
    }

    // Pack GPU Entity Buffers
    mOpaqueEntities.clear();
    mAdditiveEntities.clear();

    // 8 Vivid Auto-Cycling Light Choreography Modes (switching every 4.5s!)
    int lightShow = static_cast<int>(time / 4.5f) % 8;
    float audioPulse = std::clamp(audioBass * 0.75f, 0.0f, 0.95f);

    auto evalLightBulb = [&](int bIdx, float u, float treeSeed, const math3d::Vec3& worldPos,
                             math3d::Vec3& outCol, float& outPulse) {
        outPulse = 0.85f;
        if (mLightMode == ChristmasLightMode::WarmClassic) {
            outCol = (bIdx % 3 == 0) ? math3d::Vec3{1.40f, 0.96f, 0.24f}
                   : ((bIdx % 3 == 1) ? math3d::Vec3{1.35f, 0.18f, 0.18f} : math3d::Vec3{1.38f, 1.12f, 0.78f});
        } else if (mLightMode == ChristmasLightMode::FrostPalette) {
            outCol = math3d::evalPalette4(u + treeSeed + time * 0.08f, palA, palB, palC, palD) * 1.35f;
        } else {
            int ci = (bIdx + static_cast<int>(treeSeed * 16.0f)) & 7;
            outCol = kFestiveBulbs[ci];
        }

        if (lightShow == 0) {
            // 0: Double-Helix Upward Spiral Chase
            float chase = std::fmod(u * 3.0f - time * 1.15f + 20.0f, 1.0f);
            outPulse = 0.45f + 1.25f * std::exp(-chase * 4.5f);
        } else if (lightShow == 1) {
            // 1: Village-Wide Rainbow Sweep Wave
            float wave = worldPos.x * 0.09f + worldPos.z * 0.06f - time * 0.42f;
            if (mLightMode == ChristmasLightMode::MulticolorAuto) {
                outCol = math3d::evalPalette4(wave, kFestiveBulbs[0], kFestiveBulbs[1], kFestiveBulbs[2], kFestiveBulbs[3]);
            }
            outPulse = 0.65f + 0.95f * (0.5f + 0.5f * std::sin(wave * math3d::kTwoPi));
        } else if (lightShow == 2) {
            // 2: Top-to-Bottom Cascade Waterfall
            float fall = std::fmod((1.0f - u) * 2.5f - time * 1.35f + 20.0f, 1.0f);
            outPulse = 0.40f + 1.30f * std::exp(-fall * 4.2f);
        } else if (lightShow == 3) {
            // 3: Diamond Fairy Sparkle Strobe
            float tw = 0.5f + 0.5f * std::sin(time * 9.5f + bIdx * 2.7f + treeSeed * 37.0f);
            outPulse = 0.35f + 1.45f * std::pow(tw, 4.0f);
        } else if (lightShow == 4) {
            // 4: Rotating Candy-Cane Red/White/Gold Stripes
            if (mLightMode == ChristmasLightMode::MulticolorAuto) {
                int band = (bIdx + static_cast<int>(time * 3.2f)) % 3;
                outCol = (band == 0) ? kFestiveBulbs[0] : ((band == 1) ? math3d::Vec3{1.35f, 1.32f, 1.28f} : kFestiveBulbs[1]);
            }
            outPulse = 0.85f + 0.55f * std::sin(time * 5.0f + bIdx);
        } else if (lightShow == 5) {
            // 5: Radial Hero-Tree Pulse Ripple
            float rDist = std::sqrt(worldPos.x * worldPos.x + (worldPos.z + 4.0f) * (worldPos.z + 4.0f));
            float ring = std::fmod(rDist * 0.14f - time * 0.90f + 20.0f, 1.0f);
            outPulse = 0.45f + 1.35f * std::exp(-ring * 5.0f);
        } else if (lightShow == 6) {
            // 6: Aurora Emerald / Violet / Cyan Shimmer
            if (mLightMode == ChristmasLightMode::MulticolorAuto) {
                outCol = math3d::evalPalette4(u * 0.8f + time * 0.15f + treeSeed,
                                              kFestiveBulbs[2], kFestiveBulbs[3], kFestiveBulbs[6], kFestiveBulbs[5]);
            }
            outPulse = 0.72f + 0.65f * std::sin(time * 2.8f + u * 6.0f);
        } else {
            // 7: Full 8-Color Jewel Gala
            outPulse = 0.90f + 0.65f * std::sin(time * 4.2f + bIdx * 1.4f);
        }
        outPulse = (outPulse + audioPulse) * 1.15f;
    };

    // --- Trees (0) + Exterior Glowing Bulbs (9) + Glossy Ornaments (2) + Ground Snow Glow Pool (9, sub=2) ---
    for (const auto& tr : mTrees) {
        if (mOpaqueEntities.size() < kMaxEntities) {
            ChristmasEntity e{};
            e.posScale[0] = tr.pos.x; e.posScale[1] = tr.pos.y; e.posScale[2] = tr.pos.z; e.posScale[3] = tr.height;
            e.dirPhase[0] = tr.swayX; e.dirPhase[1] = 0.0f;     e.dirPhase[2] = tr.swayZ; e.dirPhase[3] = tr.phase;
            e.colorA[0]   = 0.06f;    e.colorA[1]   = 0.36f + 0.10f * tr.seed; e.colorA[2] = 0.14f; e.colorA[3] = 0.0f;
            e.colorB[0]   = 1.38f;    e.colorB[1]   = 1.04f;    e.colorB[2]   = 0.24f;    e.colorB[3] = 1.08f + audioPulse * 0.3f;
            e.extra[0]    = tr.aspect; e.extra[1]   = tr.isHero ? 1.0f : 0.0f; e.extra[2] = 1.0f; e.extra[3] = tr.seed;
            mOpaqueEntities.push_back(e);
        }

        // Top star radiant halo
        if (mAdditiveEntities.size() < kMaxEntities) {
            ChristmasEntity st{};
            st.posScale[0] = tr.pos.x + tr.swayX; st.posScale[1] = tr.pos.y + tr.height * 1.03f; st.posScale[2] = tr.pos.z + tr.swayZ;
            st.posScale[3] = tr.isHero ? 2.10f : 0.95f;
            st.dirPhase[2] = 1.0f; st.dirPhase[3] = time * 1.5f + tr.seed * 6.0f;
            st.colorA[0]   = 1.40f; st.colorA[1] = 1.06f; st.colorA[2] = 0.34f; st.colorA[3] = 9.0f;
            st.colorB[0]   = 1.00f; st.colorB[1] = 0.94f; st.colorB[2] = 0.72f; st.colorB[3] = 1.55f + audioPulse * 0.55f;
            st.extra[1]    = 1.0f;  st.extra[2]  = 0.98f; st.extra[3]  = tr.seed;
            mAdditiveEntities.push_back(st);
        }

        // Warm festive light pool on the dark snow beneath hero & large trees
        if ((tr.isHero || tr.height > 4.0f) && mAdditiveEntities.size() < kMaxEntities) {
            ChristmasEntity gp{};
            gp.posScale[0] = tr.pos.x; gp.posScale[1] = tr.pos.y + 0.06f; gp.posScale[2] = tr.pos.z;
            gp.posScale[3] = tr.isHero ? 9.5f : 4.2f;
            gp.dirPhase[2] = 1.0f;
            gp.colorA[0] = 1.15f; gp.colorA[1] = 0.68f; gp.colorA[2] = 0.24f; gp.colorA[3] = 9.0f;
            gp.colorB[3] = tr.isHero ? 1.15f : 0.65f;
            gp.extra[1] = 2.0f; gp.extra[2] = 0.85f; gp.extra[3] = tr.seed;
            mAdditiveEntities.push_back(gp);
        }

        // Double-helix / dense colorful bulbs strictly OUTSIDE pine cone so zero bulbs clip inside tree
        int strands = tr.isHero ? 2 : 1;
        for (int b = 0; b < tr.bulbCount; ++b) {
            if (mAdditiveEntities.size() >= kMaxEntities) break;
            int localB = b / strands;
            int strand = b % strands;
            int perStrand = std::max(1, tr.bulbCount / strands);
            float u = (static_cast<float>(localB) + 0.5f) / static_cast<float>(perStrand);
            float hFrac = 0.13f + u * 0.82f;
            float ang = u * (tr.isHero ? 30.0f : 18.0f) + tr.seed * math3d::kTwoPi + static_cast<float>(strand) * math3d::kPi;
            float coneR = (1.0f - hFrac) * tr.height * 0.45f * tr.aspect + 0.14f;
            math3d::Vec3 bp{
                tr.pos.x + std::cos(ang) * coneR + tr.swayX * hFrac,
                tr.pos.y + tr.height * hFrac,
                tr.pos.z + std::sin(ang) * coneR + tr.swayZ * hFrac
            };
            math3d::Vec3 bc;
            float bPulse = 1.0f;
            evalLightBulb(b, u, tr.seed, bp, bc, bPulse);

            ChristmasEntity bl{};
            bl.posScale[0] = bp.x; bl.posScale[1] = bp.y; bl.posScale[2] = bp.z;
            bl.posScale[3] = tr.isHero ? 0.52f : (tr.height > 3.8f ? 0.42f : 0.34f);
            bl.dirPhase[2] = 1.0f; bl.dirPhase[3] = time + b * 0.5f;
            bl.colorA[0]   = bc.x; bl.colorA[1]   = bc.y; bl.colorA[2]   = bc.z; bl.colorA[3]   = 9.0f;
            bl.colorB[0]   = 1.0f; bl.colorB[1]   = 1.0f; bl.colorB[2]   = 1.0f; bl.colorB[3]   = bPulse;
            bl.extra[1]    = 0.0f; bl.extra[2]    = 0.96f; bl.extra[3]   = tr.seed;
            mAdditiveEntities.push_back(bl);
        }

        // Hanging glossy baubles & mini candy canes on tree exterior
        for (int o = 0; o < tr.ornCount; ++o) {
            if (mOpaqueEntities.size() >= kMaxEntities) break;
            float u = (static_cast<float>(o) + 0.5f) / static_cast<float>(tr.ornCount);
            float hFrac = 0.20f + u * 0.66f;
            float ang = u * 14.5f + tr.seed * 9.0f + 1.1f;
            float coneR = (1.0f - hFrac) * tr.height * 0.44f * tr.aspect + 0.11f;
            ChristmasEntity orn{};
            orn.posScale[0] = tr.pos.x + std::cos(ang) * coneR + tr.swayX * hFrac;
            orn.posScale[1] = tr.pos.y + tr.height * hFrac;
            orn.posScale[2] = tr.pos.z + std::sin(ang) * coneR + tr.swayZ * hFrac;
            orn.posScale[3] = tr.isHero ? 0.36f : 0.25f;
            orn.dirPhase[0] = std::cos(ang); orn.dirPhase[2] = std::sin(ang); orn.dirPhase[3] = time + o;
            math3d::Vec3 oc = kFestiveBulbs[(o + static_cast<int>(tr.seed * 8.0f)) & 7];
            orn.colorA[0] = oc.x * 0.92f; orn.colorA[1] = oc.y * 0.92f; orn.colorA[2] = oc.z * 0.92f; orn.colorA[3] = 2.0f;
            orn.colorB[0] = 1.1f; orn.colorB[1] = 0.95f; orn.colorB[2] = 0.55f; orn.colorB[3] = 1.15f;
            orn.extra[1] = 2.0f; orn.extra[2] = (o % 3 == 0) ? 1.0f : 0.0f; orn.extra[3] = tr.seed;
            mOpaqueEntities.push_back(orn);
        }
    }

    // --- Overhead Festoon Fairy-Light Strings (catenary draped bulbs in the air!) ---
    for (const auto& fs : mFestoons) {
        for (int b = 0; b < fs.bulbs; ++b) {
            if (mAdditiveEntities.size() >= kMaxEntities) break;
            float u = (static_cast<float>(b) + 0.5f) / static_cast<float>(fs.bulbs);
            math3d::Vec3 p = math3d::lerp(fs.a, fs.b, u);
            p.y -= std::sin(u * math3d::kPi) * fs.sag;
            p.x += std::sin(time * 1.4f + u * 4.0f + fs.seed * 10.0f) * 0.08f;
            math3d::Vec3 bc;
            float bp = 1.0f;
            evalLightBulb(b + 3, u, fs.seed, p, bc, bp);
            ChristmasEntity bl{};
            bl.posScale[0] = p.x; bl.posScale[1] = p.y; bl.posScale[2] = p.z; bl.posScale[3] = 0.32f;
            bl.dirPhase[2] = 1.0f; bl.dirPhase[3] = time + b;
            bl.colorA[0] = bc.x; bl.colorA[1] = bc.y; bl.colorA[2] = bc.z; bl.colorA[3] = 9.0f;
            bl.colorB[0] = 1.0f; bl.colorB[1] = 1.0f; bl.colorB[2] = 1.0f; bl.colorB[3] = bp * 0.95f;
            bl.extra[1] = 0.0f; bl.extra[2] = 0.95f; bl.extra[3] = fs.seed;
            mAdditiveEntities.push_back(bl);
        }
    }

    // --- Cozy Cabins (1) + Warm Additive Snow Pool + Roof Fairy Lights ---
    for (size_t ci = 0; ci < mCabins.size(); ++ci) {
        const auto& cb = mCabins[ci];
        if (mOpaqueEntities.size() < kMaxEntities) {
            ChristmasEntity e{};
            e.posScale[0] = cb.pos.x; e.posScale[1] = cb.pos.y; e.posScale[2] = cb.pos.z; e.posScale[3] = cb.scale;
            e.dirPhase[0] = std::sin(cb.yaw); e.dirPhase[2] = std::cos(cb.yaw); e.dirPhase[3] = time;
            e.colorA[0]   = 0.40f; e.colorA[1] = 0.22f; e.colorA[2] = 0.13f; e.colorA[3] = 1.0f;
            e.colorB[0]   = 1.32f; e.colorB[1] = 0.80f; e.colorB[2] = 0.28f; e.colorB[3] = cb.windowFlicker * 1.40f;
            e.extra[0]    = cb.aspect; e.extra[1] = cb.windowFlicker; e.extra[2] = 1.0f; e.extra[3] = cb.seed;
            mOpaqueEntities.push_back(e);
        }

        float cy = std::cos(cb.yaw), sy = std::sin(cb.yaw);
        if (mAdditiveEntities.size() < kMaxEntities) {
            // Soft warm circular window light pool on the dark snow outside porch (NO brown rectangle!)
            float px = cb.pos.x + std::sin(cb.yaw) * (cb.scale * 1.15f);
            float pz = cb.pos.z + std::cos(cb.yaw) * (cb.scale * 1.15f);
            ChristmasEntity gp{};
            gp.posScale[0] = px; gp.posScale[1] = cb.pos.y + 0.08f; gp.posScale[2] = pz; gp.posScale[3] = cb.scale * 2.2f;
            gp.dirPhase[2] = 1.0f;
            gp.colorA[0] = 1.20f; gp.colorA[1] = 0.72f; gp.colorA[2] = 0.22f; gp.colorA[3] = 9.0f;
            gp.colorB[3] = cb.windowFlicker * 0.95f;
            gp.extra[1] = 2.0f; gp.extra[2] = 0.88f; gp.extra[3] = cb.seed;
            mAdditiveEntities.push_back(gp);
        }

        for (int b = 0; b < 11; ++b) {
            if (mAdditiveEntities.size() >= kMaxEntities) break;
            float lx = (-0.82f + static_cast<float>(b) * 0.164f) * cb.scale * cb.aspect;
            float ly = 0.70f * cb.scale;
            float lz = 0.72f * cb.scale;
            math3d::Vec3 wp{
                cb.pos.x + lx * cy + lz * sy,
                cb.pos.y + ly,
                cb.pos.z - lx * sy + lz * cy
            };
            math3d::Vec3 bc;
            float bp = 1.0f;
            evalLightBulb(b + static_cast<int>(ci) * 3, static_cast<float>(b) / 11.0f, cb.seed, wp, bc, bp);
            ChristmasEntity bl{};
            bl.posScale[0] = wp.x; bl.posScale[1] = wp.y; bl.posScale[2] = wp.z; bl.posScale[3] = 0.28f;
            bl.dirPhase[2] = 1.0f; bl.dirPhase[3] = time + b;
            bl.colorA[0] = bc.x; bl.colorA[1] = bc.y; bl.colorA[2] = bc.z; bl.colorA[3] = 9.0f;
            bl.colorB[0] = 1.0f; bl.colorB[1] = 0.96f; bl.colorB[2] = 0.88f; bl.colorB[3] = bp;
            bl.extra[1] = 0.0f; bl.extra[2] = 0.95f; bl.extra[3] = cb.seed;
            mAdditiveEntities.push_back(bl);
        }
    }

    // --- Props: Gifts (0), Snowmen (1), Candy Canes (2), Streetlamps (3) ---
    for (const auto& pr : mProps) {
        if (mOpaqueEntities.size() < kMaxEntities) {
            ChristmasEntity e{};
            e.posScale[0] = pr.pos.x; e.posScale[1] = pr.pos.y; e.posScale[2] = pr.pos.z; e.posScale[3] = pr.scale;
            e.dirPhase[0] = std::sin(pr.yaw); e.dirPhase[2] = std::cos(pr.yaw); e.dirPhase[3] = pr.phase + time * 1.2f;
            e.colorA[0]   = pr.colA.x; e.colorA[1] = pr.colA.y; e.colorA[2] = pr.colA.z; e.colorA[3] = 2.0f;
            e.colorB[0]   = pr.colB.x; e.colorB[1] = pr.colB.y; e.colorB[2] = pr.colB.z; e.colorB[3] = 1.12f;
            e.extra[1]    = static_cast<float>(pr.subStyle);
            e.extra[2]    = (pr.subStyle == 2) ? pr.seed : 1.0f;
            e.extra[3]    = pr.seed;
            mOpaqueEntities.push_back(e);
        }
        if (pr.subStyle == 3 && mAdditiveEntities.size() < kMaxEntities) {
            ChristmasEntity halo{};
            halo.posScale[0] = pr.pos.x; halo.posScale[1] = pr.pos.y + pr.scale * 0.96f; halo.posScale[2] = pr.pos.z;
            halo.posScale[3] = 1.25f;
            halo.dirPhase[2] = 1.0f; halo.dirPhase[3] = time * 2.0f + pr.seed * 6.0f;
            halo.colorA[0] = 1.30f; halo.colorA[1] = 0.86f; halo.colorA[2] = 0.30f; halo.colorA[3] = 9.0f;
            halo.colorB[0] = 1.30f; halo.colorB[1] = 0.95f; halo.colorB[2] = 0.52f; halo.colorB[3] = 1.20f;
            halo.extra[1] = 0.0f; halo.extra[2] = 0.85f; halo.extra[3] = pr.seed;
            mAdditiveEntities.push_back(halo);
        }
    }

    // --- Santa Sleigh (3) + 5 Prancing Reindeer (4) ---
    if (mOpaqueEntities.size() < kMaxEntities) {
        ChristmasEntity sl{};
        sl.posScale[0] = mSantaPos.x; sl.posScale[1] = mSantaPos.y; sl.posScale[2] = mSantaPos.z; sl.posScale[3] = 1.68f;
        sl.dirPhase[0] = mSantaFwd.x; sl.dirPhase[1] = mSantaFwd.y; sl.dirPhase[2] = mSantaFwd.z; sl.dirPhase[3] = time * 5.0f;
        sl.colorA[0]   = 1.05f; sl.colorA[1] = 0.12f; sl.colorA[2] = 0.16f; sl.colorA[3] = 3.0f;
        sl.colorB[0]   = 1.28f; sl.colorB[1] = 0.94f; sl.colorB[2] = 0.24f; sl.colorB[3] = 1.28f;
        sl.extra[0]    = mSantaRoll; sl.extra[2] = 1.0f; sl.extra[3] = 0.11f;
        mOpaqueEntities.push_back(sl);
    }
    math3d::Vec3 sRight = SafeNorm(math3d::cross({0.0f, 1.0f, 0.0f}, mSantaFwd), {0.0f, 0.0f, 1.0f});
    for (int r = 0; r < 5; ++r) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        bool isRudolph = (r == 0);
        float row = isRudolph ? 3.05f : (1.85f + static_cast<float>((r - 1) / 2) * 0.72f);
        float lat = isRudolph ? 0.0f : (((r % 2 == 1) ? -1.0f : 1.0f) * 0.52f);
        math3d::Vec3 rPos = mSantaPos + mSantaFwd * row + sRight * lat;
        rPos.y += std::sin(time * 6.5f + r * 1.1f) * 0.15f;

        ChristmasEntity re{};
        re.posScale[0] = rPos.x; re.posScale[1] = rPos.y; re.posScale[2] = rPos.z; re.posScale[3] = isRudolph ? 1.04f : 0.96f;
        re.dirPhase[0] = mSantaFwd.x; re.dirPhase[1] = mSantaFwd.y; re.dirPhase[2] = mSantaFwd.z; re.dirPhase[3] = time * 9.5f + r * 1.3f;
        re.colorA[0] = 0.60f; re.colorA[1] = 0.38f; re.colorA[2] = 0.22f; re.colorA[3] = 4.0f;
        re.colorB[0] = isRudolph ? 1.45f : 0.98f; re.colorB[1] = isRudolph ? 0.14f : 0.88f; re.colorB[2] = isRudolph ? 0.16f : 0.74f;
        re.colorB[3] = 1.20f;
        re.extra[0] = mSantaRoll; re.extra[1] = isRudolph ? 0.0f : 1.0f; re.extra[2] = 1.0f; re.extra[3] = 0.2f * r;
        mOpaqueEntities.push_back(re);

        if (isRudolph && mAdditiveEntities.size() < kMaxEntities) {
            math3d::Vec3 nosePos = rPos + mSantaFwd * 0.68f + math3d::Vec3{0.0f, 0.32f, 0.0f};
            ChristmasEntity rn{};
            rn.posScale[0] = nosePos.x; rn.posScale[1] = nosePos.y; rn.posScale[2] = nosePos.z; rn.posScale[3] = 0.62f;
            rn.dirPhase[2] = 1.0f; rn.dirPhase[3] = time * 6.0f;
            rn.colorA[0] = 1.55f; rn.colorA[1] = 0.12f; rn.colorA[2] = 0.16f; rn.colorA[3] = 9.0f;
            rn.colorB[0] = 1.35f; rn.colorB[1] = 0.35f; rn.colorB[2] = 0.30f; rn.colorB[3] = 1.55f;
            rn.extra[1] = 3.0f; rn.extra[2] = 0.96f; rn.extra[3] = 0.5f;
            mAdditiveEntities.push_back(rn);
        }
    }

    // --- Snow Bunny Families (5) ---
    for (const auto& b : mBunnies) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        ChristmasEntity e{};
        e.posScale[0] = b.pos.x; e.posScale[1] = b.pos.y + b.hopHeight; e.posScale[2] = b.pos.z; e.posScale[3] = b.scale;
        e.dirPhase[0] = b.fwd.x; e.dirPhase[1] = b.fwd.y; e.dirPhase[2] = b.fwd.z; e.dirPhase[3] = b.hopPhase;
        e.colorA[0]   = b.furColor.x; e.colorA[1] = b.furColor.y; e.colorA[2] = b.furColor.z; e.colorA[3] = 5.0f;
        e.colorB[0]   = 1.04f; e.colorB[1] = 0.56f; e.colorB[2] = 0.68f; e.colorB[3] = 1.18f;
        e.extra[0]    = b.squash; e.extra[1] = b.earWiggle; e.extra[2] = b.isBaby ? 1.0f : 0.0f; e.extra[3] = b.seed;
        mOpaqueEntities.push_back(e);
    }

    // --- Blinking & Tree-Hopping Owls (6) ---
    for (const auto& o : mOwls) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        ChristmasEntity e{};
        e.posScale[0] = o.pos.x; e.posScale[1] = o.pos.y; e.posScale[2] = o.pos.z; e.posScale[3] = o.scale;
        e.dirPhase[0] = o.fwd.x; e.dirPhase[1] = o.fwd.y; e.dirPhase[2] = o.fwd.z; e.dirPhase[3] = o.wingPhase;
        if (o.style == 0) {
            e.colorA[0] = 0.98f; e.colorA[1] = 0.98f; e.colorA[2] = 1.02f;
            e.colorB[0] = 0.72f; e.colorB[1] = 0.78f; e.colorB[2] = 0.88f;
        } else {
            e.colorA[0] = 0.72f; e.colorA[1] = 0.48f; e.colorA[2] = 0.30f;
            e.colorB[0] = 0.94f; e.colorB[1] = 0.84f; e.colorB[2] = 0.70f;
        }
        e.colorA[3] = 6.0f;
        e.colorB[3] = 1.20f;
        e.extra[0]  = o.headTilt;
        e.extra[1]  = o.blinkOpen;
        e.extra[2]  = o.flightBlend;
        e.extra[3]  = o.seed;
        mOpaqueEntities.push_back(e);
    }

    // --- Winter Foxes, Fluffy Squirrels & Cozy Cabin Pets (7) ---
    for (const auto& cr : mCritters) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        ChristmasEntity e{};
        e.posScale[0] = cr.pos.x; e.posScale[1] = cr.pos.y; e.posScale[2] = cr.pos.z; e.posScale[3] = cr.scale;
        e.dirPhase[0] = cr.fwd.x; e.dirPhase[1] = cr.fwd.y; e.dirPhase[2] = cr.fwd.z; e.dirPhase[3] = cr.phase;
        e.colorA[0]   = cr.colA.x; e.colorA[1] = cr.colA.y; e.colorA[2] = cr.colA.z; e.colorA[3] = 7.0f;
        e.colorB[0]   = cr.colB.x; e.colorB[1] = cr.colB.y; e.colorB[2] = cr.colB.z; e.colorB[3] = 1.18f;
        e.extra[0]    = cr.tailWag; e.extra[1] = static_cast<float>(cr.subStyle); e.extra[2] = 1.0f; e.extra[3] = cr.seed;
        mOpaqueEntities.push_back(e);
    }

    // --- Christmas Robins & Cardinals (8) ---
    for (const auto& rb : mRobins) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        ChristmasEntity e{};
        e.posScale[0] = rb.pos.x; e.posScale[1] = rb.pos.y; e.posScale[2] = rb.pos.z; e.posScale[3] = rb.scale;
        e.dirPhase[0] = rb.fwd.x; e.dirPhase[1] = rb.fwd.y; e.dirPhase[2] = rb.fwd.z; e.dirPhase[3] = rb.wingPhase;
        if (rb.style == 0) {
            e.colorA[0] = 1.04f; e.colorA[1] = 0.14f; e.colorA[2] = 0.18f;
            e.colorB[0] = 1.06f; e.colorB[1] = 0.42f; e.colorB[2] = 0.24f;
        } else {
            e.colorA[0] = 0.58f; e.colorA[1] = 0.42f; e.colorA[2] = 0.30f;
            e.colorB[0] = 1.08f; e.colorB[1] = 0.46f; e.colorB[2] = 0.14f;
        }
        e.colorA[3] = 8.0f;
        e.colorB[3] = 1.20f;
        e.extra[1]  = static_cast<float>(rb.style); e.extra[2] = rb.flying ? 1.0f : 0.0f; e.extra[3] = rb.seed;
        mOpaqueEntities.push_back(e);
    }

    // --- Woodland Deer & Spotted Fawns (4, subStyle 2/3) ---
    for (const auto& d : mDeer) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        ChristmasEntity e{};
        e.posScale[0] = d.pos.x; e.posScale[1] = d.pos.y; e.posScale[2] = d.pos.z; e.posScale[3] = d.scale;
        e.dirPhase[0] = d.fwd.x; e.dirPhase[1] = d.fwd.y; e.dirPhase[2] = d.fwd.z; e.dirPhase[3] = d.walkPhase;
        e.colorA[0]   = d.isFawn ? 0.74f : 0.64f; e.colorA[1] = d.isFawn ? 0.50f : 0.42f; e.colorA[2] = 0.26f;
        e.colorA[3]   = 4.0f;
        e.colorB[0]   = 0.98f; e.colorB[1] = 0.95f; e.colorB[2] = 0.88f; e.colorB[3] = 1.12f;
        e.extra[0]    = d.lookSky * 0.25f; e.extra[1] = d.isFawn ? 3.0f : 2.0f; e.extra[2] = 1.0f; e.extra[3] = d.seed;
        mOpaqueEntities.push_back(e);
    }

    // --- 3D Snowflakes + Foreground Bokeh Snow Orbs (10) ---
    for (const auto& sf : mSnowflakes) {
        if (mAdditiveEntities.size() >= kMaxEntities) break;
        ChristmasEntity e{};
        e.posScale[0] = sf.pos.x; e.posScale[1] = sf.pos.y; e.posScale[2] = sf.pos.z; e.posScale[3] = sf.size;
        e.dirPhase[0] = sf.vel.x; e.dirPhase[1] = sf.vel.y; e.dirPhase[2] = sf.vel.z; e.dirPhase[3] = sf.phase;
        e.colorA[0]   = 0.92f; e.colorA[1] = 0.97f; e.colorA[2] = 1.18f; e.colorA[3] = 10.0f;
        e.colorB[0]   = 1.12f; e.colorB[1] = 1.14f; e.colorB[2] = 1.24f; e.colorB[3] = 1.18f;
        e.extra[1]    = static_cast<float>(sf.style); e.extra[2] = sf.alpha; e.extra[3] = sf.seed;
        mAdditiveEntities.push_back(e);
    }

    // --- Chimney Smoke Puffs (11) ---
    for (const auto& sp : mSmokePuffs) {
        if (mAdditiveEntities.size() >= kMaxEntities) break;
        float u = sp.age / sp.maxAge;
        float fade = std::sin(u * math3d::kPi) * (1.0f - u * 0.40f);
        ChristmasEntity e{};
        e.posScale[0] = sp.pos.x; e.posScale[1] = sp.pos.y; e.posScale[2] = sp.pos.z; e.posScale[3] = sp.size;
        e.dirPhase[1] = 1.0f; e.dirPhase[3] = time + sp.seed * 6.0f;
        e.colorA[0]   = 0.86f; e.colorA[1] = 0.90f; e.colorA[2] = 1.02f; e.colorA[3] = 11.0f;
        e.colorB[0]   = 1.05f; e.colorB[1] = 0.88f; e.colorB[2] = 0.68f; e.colorB[3] = 0.95f;
        e.extra[0]    = u; e.extra[2] = fade * 0.78f; e.extra[3] = sp.seed;
        mAdditiveEntities.push_back(e);
    }

    // --- Shooting Stars / Meteor Shower (12) ---
    for (const auto& m : mMeteors) {
        if (mAdditiveEntities.size() >= kMaxEntities) break;
        float u = m.age / m.maxAge;
        float env = std::sin(u * math3d::kPi);
        math3d::Vec3 dir = SafeNorm(m.vel, {-1.0f, -0.5f, 0.0f});
        ChristmasEntity e{};
        e.posScale[0] = m.pos.x; e.posScale[1] = m.pos.y; e.posScale[2] = m.pos.z; e.posScale[3] = m.scale;
        e.dirPhase[0] = dir.x;   e.dirPhase[1] = dir.y;   e.dirPhase[2] = dir.z;   e.dirPhase[3] = u;
        e.colorA[0]   = m.color.x; e.colorA[1] = m.color.y; e.colorA[2] = m.color.z; e.colorA[3] = 12.0f;
        e.colorB[0]   = 1.35f;   e.colorB[1] = 1.35f;   e.colorB[2] = 1.42f;   e.colorB[3] = 1.80f * env;
        e.extra[2]    = env;     e.extra[3]  = m.seed;
        mAdditiveEntities.push_back(e);
    }

    // --- Grand Comets (13) ---
    for (const auto& cm : mComets) {
        if (mAdditiveEntities.size() >= kMaxEntities) break;
        math3d::Vec3 dir = SafeNorm(cm.vel, {1.0f, -0.15f, 0.0f});
        ChristmasEntity e{};
        e.posScale[0] = cm.pos.x; e.posScale[1] = cm.pos.y; e.posScale[2] = cm.pos.z; e.posScale[3] = cm.scale;
        e.dirPhase[0] = dir.x;    e.dirPhase[1] = dir.y;    e.dirPhase[2] = dir.z;    e.dirPhase[3] = cm.phase;
        e.colorA[0]   = cm.headColor.x; e.colorA[1] = cm.headColor.y; e.colorA[2] = cm.headColor.z; e.colorA[3] = 13.0f;
        e.colorB[0]   = cm.tailColor.x; e.colorB[1] = cm.tailColor.y; e.colorB[2] = cm.tailColor.z; e.colorB[3] = 1.65f;
        e.extra[2]    = 1.0f; e.extra[3] = cm.seed;
        mAdditiveEntities.push_back(e);
    }

    // --- Santa Magic Stardust (14) ---
    for (const auto& ms : mSparks) {
        if (mAdditiveEntities.size() >= kMaxEntities) break;
        float u = ms.age / ms.maxAge;
        ChristmasEntity e{};
        e.posScale[0] = ms.pos.x; e.posScale[1] = ms.pos.y; e.posScale[2] = ms.pos.z; e.posScale[3] = ms.size;
        e.dirPhase[2] = 1.0f; e.dirPhase[3] = time * 4.0f + ms.age * 3.0f;
        e.colorA[0]   = ms.color.x; e.colorA[1] = ms.color.y; e.colorA[2] = ms.color.z; e.colorA[3] = 14.0f;
        e.colorB[0]   = 1.35f; e.colorB[1] = 1.12f; e.colorB[2] = 0.58f; e.colorB[3] = 1.48f * (1.0f - u);
        e.extra[2]    = (1.0f - u); e.extra[3] = u;
        mAdditiveEntities.push_back(e);
    }
}

void ChristmasScene::GetSceneBursts(math3d::Vec4 out[kMaxSceneBursts]) const {
    float snowScale = (mSnowLevel == ChristmasSnowLevel::Blizzard) ? 1.85f
                    : ((mSnowLevel == ChristmasSnowLevel::Gentle) ? 0.55f : 1.0f);
    float auroraStr = (mAtmosphere == ChristmasAtmosphere::AuroraWinter) ? 1.25f
                    : ((mAtmosphere == ChristmasAtmosphere::MoonlitFrost) ? 0.14f : 0.28f);
    out[0] = { mWindX, mWindZ, snowScale, auroraStr };
    out[1] = { mSantaPos.x, mSantaPos.y, mSantaPos.z, mMagicBurst };
    math3d::Vec3 cometP = mComets.empty() ? math3d::Vec3{0.0f, 9.0f, -34.0f} : mComets[0].pos;
    out[2] = { cometP.x, cometP.y, cometP.z, 1.0f };
    out[3] = { (mMeteorShowerActive > 0.0f) ? 1.0f : 0.2f, 1.0f,
               static_cast<float>(static_cast<int>(mLightMode)), mLayoutSeed };
}
