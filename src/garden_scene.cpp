#include "garden_scene.h"
#include <algorithm>
#include <cmath>

namespace {

constexpr float kMeadowHalfX = 42.5f;
constexpr float kMeadowMinZ  = -26.0f;
constexpr float kMeadowMaxZ  =  10.4f;

inline float MeadowY(float x, float z) {
    float hillRise = std::max(0.0f, -4.0f - z) * 0.14f;
    return -7.2f + hillRise
         + 0.75f * std::sin(x * 0.13f + z * 0.10f)
         + 0.48f * std::cos(z * 0.17f - x * 0.08f);
}

inline math3d::Vec3 ClampSteer(const math3d::Vec3& v, float maxLen) {
    float l = math3d::length(v);
    if (l > maxLen && l > 1e-5f) return v * (maxLen / l);
    return v;
}

static const math3d::Vec3 kFlowerPalA[16] = {
    {1.00f, 0.08f, 0.24f}, // Crimson Rose
    {1.00f, 0.24f, 0.62f}, // Sakura Rose Pink
    {1.00f, 0.42f, 0.04f}, // Coral Marigold
    {1.00f, 0.86f, 0.04f}, // Sunflower Gold
    {0.66f, 0.16f, 1.00f}, // Royal Lavender
    {0.12f, 0.64f, 1.00f}, // Sky Delphinium Blue
    {1.00f, 0.58f, 0.78f}, // Soft Cherry Blossom
    {0.96f, 0.10f, 0.82f}, // Magenta Orchid
    {1.00f, 0.18f, 0.06f}, // Scarlet Poppy
    {1.00f, 0.62f, 0.08f}, // Amber Tulip
    {0.08f, 0.96f, 0.72f}, // Mint Lotus
    {0.82f, 0.98f, 0.12f}, // Chartreuse Daisy
    {0.92f, 0.28f, 1.00f}, // Amethyst Violet
    {1.00f, 0.34f, 0.38f}, // Watermelon Peony
    {0.16f, 0.88f, 1.00f}, // Ice Bluebell
    {1.00f, 0.74f, 0.18f}  // Honey Buttercup
};

static const math3d::Vec3 kFlowerPalB[16] = {
    {1.00f, 0.88f, 0.16f},
    {1.00f, 0.92f, 0.86f},
    {1.00f, 0.90f, 0.18f},
    {0.78f, 0.28f, 0.04f},
    {1.00f, 0.68f, 0.18f},
    {0.96f, 0.98f, 1.00f},
    {1.00f, 0.18f, 0.52f},
    {0.98f, 0.88f, 0.14f},
    {0.15f, 0.08f, 0.12f},
    {1.00f, 0.22f, 0.42f},
    {0.96f, 0.24f, 0.88f},
    {1.00f, 0.54f, 0.06f},
    {0.12f, 0.95f, 0.98f},
    {1.00f, 0.92f, 0.28f},
    {0.96f, 0.94f, 0.24f},
    {1.00f, 0.18f, 0.44f}
};

static const math3d::Vec3 kButterflyPalA[12] = {
    {0.02f, 0.68f, 1.00f}, // Blue Morpho
    {1.00f, 0.44f, 0.02f}, // Monarch Orange
    {1.00f, 0.18f, 0.66f}, // Sakura Pink
    {0.04f, 0.98f, 0.56f}, // Emerald Swallowtail
    {0.72f, 0.14f, 1.00f}, // Purple Emperor
    {1.00f, 0.88f, 0.04f}, // Brimstone Gold
    {1.00f, 0.12f, 0.28f}, // Ruby Lacewing
    {0.00f, 0.96f, 0.98f}, // Electric Cyan
    {1.00f, 0.64f, 0.10f}, // Tiger Amber
    {0.88f, 0.28f, 1.00f}, // Orchid Violet
    {0.24f, 0.96f, 0.18f}, // Lime Malachite
    {1.00f, 0.34f, 0.54f}  // Coral Rosewing
};

static const math3d::Vec3 kButterflyPalB[12] = {
    {0.16f, 1.00f, 0.96f},
    {1.00f, 0.90f, 0.14f},
    {0.68f, 0.18f, 1.00f},
    {0.96f, 0.90f, 0.12f},
    {1.00f, 0.72f, 0.10f},
    {1.00f, 0.24f, 0.56f},
    {1.00f, 0.84f, 0.18f},
    {0.20f, 0.36f, 1.00f},
    {1.00f, 0.14f, 0.42f},
    {0.08f, 0.96f, 0.86f},
    {1.00f, 0.94f, 0.24f},
    {1.00f, 0.88f, 0.16f}
};

static const math3d::Vec3 kLeafColors[6] = {
    {0.98f, 0.16f, 0.06f}, // Maple Crimson
    {1.00f, 0.54f, 0.04f}, // Autumn Amber
    {1.00f, 0.82f, 0.06f}, // Golden Ginkgo
    {0.14f, 0.92f, 0.28f}, // Spring Tender Green
    {0.06f, 0.84f, 0.52f}, // Jade Willow
    {0.96f, 0.28f, 0.36f}  // Rose-Copper Leaf
};

} // namespace

void GardenScene::Init(uint32_t seed) {
    mRng = math3d::Rng(seed ? seed : 0xB100F10Au);
    mOpaqueEntities.reserve(2048);
    mAdditiveEntities.reserve(512);
    RollLayoutParameters();
    ResetEcosystem();
}

void GardenScene::ResetEcosystem() {
    mFlowers.clear();
    mButterflies.clear();
    mBees.clear();
    mPetals.clear();
    mLeaves.clear();
    mPollenHalos.clear();
    mGustBoost = 0.0f;
    mBloomPulse = 0.0f;
    ApplyDensityCounts();
}

void GardenScene::RollLayoutParameters() {
    mLayoutStyle = static_cast<int>(mRng.nextU32() % 5u);
    mAreaHalfX = mRng.range(23.0f, 43.0f);
    mAreaMinZ = mRng.range(-29.0f, -18.0f);
    mAreaMaxZ = mRng.range(8.2f, 11.8f);
    mAreaOffsetX = mRng.range(-6.5f, 6.5f);
    mAreaOffsetZ = mRng.range(-2.8f, 2.2f);
    mSizeMin = mRng.range(0.58f, 0.96f);
    mSizeMax = mRng.range(1.28f, 2.02f);
    mRibbonAngle = mRng.range(-0.95f, 0.95f);

    mFlowerCountMul = mRng.range(0.68f, 1.42f);
    mButterflyCountMul = mRng.range(0.72f, 1.40f);
    mBeeCountMul = mRng.range(0.75f, 1.45f);
    mPetalCountMul = mRng.range(0.75f, 1.38f);
    mLeafCountMul = mRng.range(0.70f, 1.40f);

    for (int s = 0; s < 6; ++s) {
        mSpeciesWeights[s] = 1 + static_cast<int>(mRng.nextU32() % 4u);
    }

    int clusterCount = 5 + static_cast<int>(mRng.nextU32() % 5u); // 5..9
    mClusters.clear();
    mClusters.reserve(static_cast<size_t>(clusterCount));
    for (int i = 0; i < clusterCount; ++i) {
        FlowerCluster c;
        c.cx = mAreaOffsetX + mRng.range(-mAreaHalfX * 0.85f, mAreaHalfX * 0.85f);
        c.cz = mAreaOffsetZ + mRng.range(mAreaMinZ + 3.0f, mAreaMaxZ - 2.0f);
        c.radiusX = mRng.range(5.0f, 14.5f);
        c.radiusZ = mRng.range(4.5f, 12.5f);
        c.sizeBias = mRng.range(0.75f, 1.40f);
        c.dominantSpecies = static_cast<int>(mRng.nextU32() % 6u);
        c.dominantColor = static_cast<int>(mRng.nextU32()) & 15;
        mClusters.push_back(c);
    }
}

int GardenScene::PickWeightedSpecies() {
    int total = 0;
    for (int w : mSpeciesWeights) total += w;
    int pick = static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(std::max(total, 1)));
    int acc = 0;
    for (int s = 0; s < 6; ++s) {
        acc += mSpeciesWeights[s];
        if (pick < acc) return s;
    }
    return 0;
}

void GardenScene::RandomizeGardenLayout(uint32_t seed) {
    mRng = math3d::Rng(seed ? seed : 0xB1007777u);
    RollLayoutParameters();
    ResetEcosystem();
    mBloomPulse = 0.65f;
}

GardenScene::Flower GardenScene::MakeFlower(int idx) {
    Flower f;
    float zMin = mAreaMinZ + mAreaOffsetZ;
    float zMax = mAreaMaxZ + mAreaOffsetZ;
    float x = mAreaOffsetX;
    float z = 0.5f * (zMin + zMax);
    float sizeBias = 1.0f;
    int species = PickWeightedSpecies();
    int colorIdx = (static_cast<int>(mRng.nextU32()) + idx * 3) & 15;

    // 30% broad meadow blanket (eliminates sharp V-cone silhouettes), 70% follows active randomized layout recipe
    bool inBroadBlanket = (idx % 10) < 3 || mLayoutStyle == 0;
    if (inBroadBlanket) {
        z = mRng.range(zMin, zMax);
        float spreadX = mAreaHalfX * (0.72f + 0.32f * std::sin(z * 0.11f + mRibbonAngle));
        x = mAreaOffsetX + mRng.range(-spreadX, spreadX);
        if (mLayoutStyle == 0 && !mClusters.empty() && (idx % 3) == 0) {
            const FlowerCluster& c = mClusters[idx % static_cast<int>(mClusters.size())];
            sizeBias = c.sizeBias;
        }
    } else if (mLayoutStyle == 1 && !mClusters.empty()) {
        // Multi-cluster flower beds with organic radial falloff
        const FlowerCluster& c = mClusters[idx % static_cast<int>(mClusters.size())];
        float r = std::sqrt(mRng.nextFloat());
        float a = mRng.range(0.0f, math3d::kTwoPi);
        x = c.cx + std::cos(a) * r * c.radiusX;
        z = c.cz + std::sin(a) * r * c.radiusZ;
        sizeBias = c.sizeBias;
        if (mRng.nextFloat() < 0.65f) species = c.dominantSpecies;
        if (mRng.nextFloat() < 0.60f) colorIdx = (c.dominantColor + static_cast<int>(mRng.nextU32() % 3u)) & 15;
    } else if (mLayoutStyle == 2) {
        // Hokkaido rainbow ribbon waves
        z = mRng.range(zMin, zMax);
        float spreadX = mAreaHalfX * 0.92f;
        x = mAreaOffsetX + mRng.range(-spreadX, spreadX);
        float waveU = (x - mAreaOffsetX) * std::cos(mRibbonAngle)
                    + (z - mAreaOffsetZ) * std::sin(mRibbonAngle)
                    + 4.5f * std::sin(z * 0.14f + mRibbonAngle);
        int stripe = static_cast<int>(std::floor((waveU + 60.0f) * 0.16f)) & 15;
        species = stripe % 6;
        colorIdx = (stripe * 3 + (static_cast<int>(mRng.nextU32()) & 1)) & 15;
        sizeBias = 0.88f + 0.28f * std::sin(waveU * 0.28f);
    } else if (mLayoutStyle == 3) {
        // Concentric undulating flower rings
        float cx = mAreaOffsetX;
        float cz = mAreaOffsetZ - 5.0f;
        int ringIdx = idx % 5;
        float baseR = 4.5f + static_cast<float>(ringIdx) * (mAreaHalfX * 0.19f);
        float r = baseR + mRng.range(-2.6f, 2.6f);
        float ang = mRng.range(0.0f, math3d::kTwoPi);
        x = cx + std::cos(ang) * r * 1.15f;
        z = cz + std::sin(ang) * r * 0.68f;
        species = (ringIdx + static_cast<int>(mRng.nextU32() % 2u)) % 6;
        colorIdx = (ringIdx * 3 + static_cast<int>(mRng.nextU32() % 3u)) & 15;
        sizeBias = 0.85f + 0.12f * static_cast<float>(ringIdx);
    } else {
        // Asymmetric wildflower valley with contrasting tall groves
        float biasSide = (mRibbonAngle >= 0.0f) ? 1.0f : -1.0f;
        z = mRng.range(zMin, zMax);
        float u = mRng.nextFloat();
        float xNorm = (u < 0.65f) ? mRng.range(-0.25f, 1.0f) * biasSide : mRng.range(-1.0f, 1.0f);
        x = mAreaOffsetX + xNorm * mAreaHalfX * 0.90f;
        if (mRng.nextFloat() < 0.45f && !mClusters.empty()) {
            const FlowerCluster& c = mClusters[idx % static_cast<int>(mClusters.size())];
            sizeBias = c.sizeBias * 1.12f;
            species = c.dominantSpecies;
        }
    }

    // Clamp cleanly within wide hillside domain & nudge away from camera lens
    x = math3d::clamp(x, -46.0f, 46.0f);
    z = math3d::clamp(z, -31.0f, 11.8f);
    if (z > 8.6f && std::fabs(x) < 1.8f) {
        x = (x >= 0.0f) ? 1.8f : -1.8f;
    }

    f.pos = { x, MeadowY(x, z) - 0.15f, z };
    f.species = species;
    float baseH;
    if (f.species == 4) {
        baseH = mRng.range(2.2f, 3.6f); // Tall lavender/lupine spires
    } else if (f.species == 3) {
        baseH = mRng.range(2.0f, 3.3f); // Cherry blossom clusters
    } else {
        baseH = mRng.range(1.45f, 2.85f);
    }
    float depthBoost = math3d::lerp(0.92f, 1.35f, math3d::clamp((10.0f - z) / 36.0f, 0.0f, 1.0f));
    f.height = baseH * mRng.range(mSizeMin, mSizeMax) * sizeBias * depthBoost;
    f.bloom = mRng.range(0.55f, 0.98f);
    f.targetBloom = mRng.range(0.88f, 1.08f);
    f.phase = mRng.range(0.0f, math3d::kTwoPi);
    f.colorIdx = colorIdx;
    f.seed = mRng.nextFloat();
    return f;
}

GardenScene::Butterfly GardenScene::MakeButterfly(int idx) {
    Butterfly b;
    int tierMod = idx % 10;
    b.flightTier = (tierMod < 3) ? 0 : ((tierMod < 7) ? 1 : 2);
    if (b.flightTier == 0) {
        // Tier 0: Foreground hero close-up flybys
        b.pos = { mRng.range(-10.0f, 10.0f), mRng.range(-3.6f, 3.6f), mRng.range(3.0f, 9.2f) };
        b.size = mRng.range(0.85f, 1.38f);
    } else if (b.flightTier == 1) {
        // Tier 1: Meadow dancers across full horizontal span
        b.pos = { mRng.range(-24.0f, 24.0f), mRng.range(-4.2f, 5.8f), mRng.range(-14.0f, 3.5f) };
        b.size = mRng.range(0.95f, 1.50f);
    } else {
        // Tier 2: High sky soarers filling upper frame
        b.pos = { mRng.range(-28.0f, 28.0f), mRng.range(2.2f, 11.2f), mRng.range(-18.0f, 2.5f) };
        b.size = mRng.range(1.05f, 1.65f);
    }
    float a = mRng.range(0.0f, math3d::kTwoPi);
    b.vel = { std::cos(a) * 3.8f, mRng.range(-0.4f, 0.6f), std::sin(a) * 3.8f };
    b.phase = mRng.range(0.0f, math3d::kTwoPi);
    b.wingShape = static_cast<int>(mRng.nextU32() % 3u);
    b.colorIdx = (static_cast<int>(mRng.nextU32()) + idx) % 12;
    b.seed = mRng.nextFloat();
    return b;
}

GardenScene::Bee GardenScene::MakeBee(int idx) {
    Bee b;
    b.nearCamera = (idx % 10) < 5;
    if (b.nearCamera) {
        b.pos = { mRng.range(-11.5f, 11.5f), mRng.range(-4.5f, 1.5f), mRng.range(-2.0f, 9.2f) };
        b.size = mRng.range(0.85f, 1.18f);
    } else {
        b.pos = { mRng.range(-22.0f, 22.0f), mRng.range(-4.5f, 3.5f), mRng.range(-14.0f, 4.0f) };
        b.size = mRng.range(0.98f, 1.36f);
    }
    float a = mRng.range(0.0f, math3d::kTwoPi);
    b.vel = { std::cos(a) * 4.5f, mRng.range(-0.5f, 0.5f), std::sin(a) * 4.5f };
    b.phase = mRng.range(0.0f, math3d::kTwoPi);
    b.targetFlower = 0;
    if (!mFlowers.empty()) {
        b.targetFlower = (idx * 5) % static_cast<int>(mFlowers.size());
        if (b.nearCamera) {
            for (int attempt = 0; attempt < 8; ++attempt) {
                int cand = static_cast<int>(mRng.nextU32() % mFlowers.size());
                const Flower& fl = mFlowers[cand];
                if (fl.pos.z > -2.5f && std::fabs(fl.pos.x) < 13.0f) {
                    b.targetFlower = cand;
                    break;
                }
            }
        }
    }
    b.forageTimer = mRng.range(0.5f, 2.5f);
    b.seed = mRng.nextFloat();
    return b;
}

GardenScene::FallingPetal GardenScene::MakePetal(bool fromSky) {
    FallingPetal p;
    if (fromSky || mFlowers.empty()) {
        p.pos = { mRng.range(-26.0f, 26.0f), fromSky ? mRng.range(-4.5f, 11.8f) : 11.5f, mRng.range(-16.0f, 9.6f) };
    } else {
        const Flower& fl = mFlowers[mRng.nextU32() % mFlowers.size()];
        p.pos = { fl.pos.x + fl.swayX + mRng.range(-0.8f, 0.8f), fl.pos.y + fl.height, fl.pos.z + fl.swayZ + mRng.range(-0.8f, 0.8f) };
    }
    p.vel = { mRng.range(-0.6f, 1.4f), mRng.range(-1.6f, -0.7f), mRng.range(-0.6f, 0.6f) };
    p.size = mRng.range(0.38f, 0.72f);
    p.phase = mRng.range(0.0f, math3d::kTwoPi);
    p.spinRate = mRng.range(2.2f, 4.8f);
    p.colorIdx = static_cast<int>(mRng.nextU32()) & 15;
    p.alpha = mRng.range(0.84f, 1.0f);
    p.seed = mRng.nextFloat();
    return p;
}

GardenScene::DriftingLeaf GardenScene::MakeLeaf(bool fromSky) {
    DriftingLeaf l;
    l.pos = { mRng.range(-26.0f, 26.0f), fromSky ? mRng.range(-3.5f, 12.0f) : 11.8f, mRng.range(-16.0f, 9.4f) };
    l.vel = { mRng.range(0.2f, 1.6f), mRng.range(-1.5f, -0.65f), mRng.range(-0.5f, 0.5f) };
    l.size = mRng.range(0.55f, 0.95f);
    l.phase = mRng.range(0.0f, math3d::kTwoPi);
    l.spinRate = mRng.range(1.6f, 3.6f);
    l.style = static_cast<int>(mRng.nextU32() & 1u);
    l.colorIdx = static_cast<int>(mRng.nextU32() % 6u);
    l.alpha = mRng.range(0.88f, 1.0f);
    l.seed = mRng.nextFloat();
    return l;
}

void GardenScene::ApplyDensityCounts() {
    size_t baseFl = (mDensity == GardenDensity::Calm) ? 320 : ((mDensity == GardenDensity::Rich) ? 560 : 820);
    size_t baseBf = (mDensity == GardenDensity::Calm) ?  48 : ((mDensity == GardenDensity::Rich) ?  96 : 144);
    size_t baseBe = (mDensity == GardenDensity::Calm) ?  26 : ((mDensity == GardenDensity::Rich) ?  52 :  76);
    size_t basePt = (mDensity == GardenDensity::Calm) ? 130 : ((mDensity == GardenDensity::Rich) ? 240 : 350);
    size_t baseLf = (mDensity == GardenDensity::Calm) ?  60 : ((mDensity == GardenDensity::Rich) ? 110 : 165);

    size_t wantFl = static_cast<size_t>(math3d::clamp(static_cast<float>(baseFl) * mFlowerCountMul, 180.0f, 1200.0f));
    size_t wantBf = static_cast<size_t>(math3d::clamp(static_cast<float>(baseBf) * mButterflyCountMul, 30.0f, 210.0f));
    size_t wantBe = static_cast<size_t>(math3d::clamp(static_cast<float>(baseBe) * mBeeCountMul, 16.0f, 115.0f));
    size_t wantPt = static_cast<size_t>(math3d::clamp(static_cast<float>(basePt) * mPetalCountMul, 80.0f, 500.0f));
    size_t wantLf = static_cast<size_t>(math3d::clamp(static_cast<float>(baseLf) * mLeafCountMul, 35.0f, 240.0f));

    while (mFlowers.size() < wantFl) mFlowers.push_back(MakeFlower(static_cast<int>(mFlowers.size())));
    if (mFlowers.size() > wantFl) mFlowers.resize(wantFl);

    while (mButterflies.size() < wantBf) mButterflies.push_back(MakeButterfly(static_cast<int>(mButterflies.size())));
    if (mButterflies.size() > wantBf) mButterflies.resize(wantBf);

    while (mBees.size() < wantBe) mBees.push_back(MakeBee(static_cast<int>(mBees.size())));
    if (mBees.size() > wantBe) mBees.resize(wantBe);

    while (mPetals.size() < wantPt) mPetals.push_back(MakePetal(true));
    if (mPetals.size() > wantPt) mPetals.resize(wantPt);

    while (mLeaves.size() < wantLf) mLeaves.push_back(MakeLeaf(true));
    if (mLeaves.size() > wantLf) mLeaves.resize(wantLf);
}

void GardenScene::SetDensity(GardenDensity d) {
    mDensity = d;
    ApplyDensityCounts();
}

const char* GardenScene::GetAtmosphereName() const {
    if (mAtmosphere == GardenAtmosphere::NightContrast) return "NIGHT";
    if (mAtmosphere == GardenAtmosphere::Twilight) return "TWILIGHT";
    return "SPRING DAY";
}

const char* GardenScene::GetWindLevelName() const {
    if (mWindLevel == GardenWindLevel::Gentle) return "GENTLE";
    if (mWindLevel == GardenWindLevel::Gusty) return "GUSTY";
    return "BREEZY";
}

const char* GardenScene::GetColorModeName() const {
    switch (mColorMode) {
        case TetrisColorMode::ClassicNeon: return "NATURAL VIVID";
        case TetrisColorMode::PaletteSync: return "PALETTE SYNC";
        default:                           return "HYBRID BLEND";
    }
}

void GardenScene::TriggerWindGustBloom() {
    mGustBoost = 1.0f;
    mBloomPulse = 0.85f;
    for (auto& f : mFlowers) {
        f.targetBloom = 1.06f;
        f.wobble = std::max(f.wobble, 0.8f);
    }
    for (auto& b : mButterflies) {
        b.perchFlower = -1; // Flush perched butterflies into joyful flight
        b.perchTimer = 0.0f;
        b.vel.y += 2.2f;
        b.flash = 0.9f;
    }
    for (size_t i = 0; i < mPetals.size() / 3; ++i) {
        mPetals[i].vel.y += 2.4f;
        mPetals[i].vel.x += mWindX * 2.5f;
    }
}

void GardenScene::Mutate(uint32_t seed) {
    RandomizeGardenLayout(seed ? seed : 0xB1009999u);
    TriggerWindGustBloom();
}

math3d::Vec2 GardenScene::EvalWind(float x, float z, float time) const {
    float windBase = (mWindLevel == GardenWindLevel::Gentle) ? 0.55f
                   : ((mWindLevel == GardenWindLevel::Gusty) ? 1.55f : 1.00f);
    float gustWave = 0.65f + 0.55f * std::sin(x * 0.18f - time * 1.45f + z * 0.11f)
                   + 0.30f * std::cos(z * 0.25f - time * 0.95f);
    float mag = (windBase * gustWave + mGustBoost * 1.65f);
    float dirA = std::sin(time * 0.19f) * 0.45f;
    return { std::cos(dirA) * mag, std::sin(dirA) * mag * 0.65f };
}

void GardenScene::GetWindBursts(math3d::Vec4 out[kMaxWindBursts]) const {
    out[0] = { mWindX, mWindZ, mGustStrength, mBloomPulse };
    for (int i = 1; i < kMaxWindBursts; ++i) {
        out[i] = { 0.0f, 0.0f, 0.0f, 0.0f };
    }
}

void GardenScene::Update(float dt, float time,
                         const math3d::Vec3& palA, const math3d::Vec3& palB,
                         const math3d::Vec3& palC, const math3d::Vec3& palD,
                         const math3d::Vec4& mouseWorld) {
    float safeDt = math3d::clamp(dt, 0.0001f, 0.05f);
    mGustBoost = std::max(0.0f, mGustBoost - safeDt * 0.48f);
    mBloomPulse = std::max(0.0f, mBloomPulse - safeDt * 0.85f);

    math3d::Vec2 centerWind = EvalWind(0.0f, 0.0f, time);
    mWindX = centerWind.x;
    mWindZ = centerWind.y;
    mGustStrength = math3d::clamp(std::sqrt(mWindX * mWindX + mWindZ * mWindZ) * 0.55f, 0.15f, 2.5f);

    // 1. Update Diverse Flowers (wind wave sway + blooming cycle + bee wobble + mouse breeze)
    for (size_t i = 0; i < mFlowers.size(); ++i) {
        Flower& f = mFlowers[i];
        f.phase += safeDt * (2.4f + f.seed * 0.8f);
        f.wobble = std::max(0.0f, f.wobble - safeDt * 2.2f);
        float breathe = 0.92f + 0.09f * std::sin(time * 0.75f + f.seed * 12.0f);
        f.bloom = math3d::lerp(f.bloom, f.targetBloom * breathe, math3d::clamp(safeDt * 1.4f, 0.0f, 1.0f));

        math3d::Vec2 w = EvalWind(f.pos.x, f.pos.z, time);
        float flutter = std::sin(f.phase * 1.6f) * (0.08f + f.wobble * 0.25f);
        float targetSX = math3d::clamp(w.x * 0.22f + flutter, -0.58f, 0.58f);
        float targetSZ = math3d::clamp(w.y * 0.22f + std::cos(f.phase * 1.3f) * 0.06f, -0.48f, 0.48f);

        if (std::fabs(mouseWorld.w) > 0.01f) {
            float dx = f.pos.x - mouseWorld.x;
            float dz = f.pos.z - mouseWorld.z;
            float d2 = dx * dx + dz * dz + 1.2f;
            if (d2 < 36.0f) {
                float push = (3.2f / d2);
                targetSX += dx * push;
                targetSZ += dz * push;
            }
        }
        f.swayX = math3d::lerp(f.swayX, targetSX, math3d::clamp(safeDt * 6.5f, 0.0f, 1.0f));
        f.swayZ = math3d::lerp(f.swayZ, targetSZ, math3d::clamp(safeDt * 6.5f, 0.0f, 1.0f));
    }

    // 2. Update Colorful Butterflies (3D meadow flight, perching on flowers, pair chasing)
    for (size_t i = 0; i < mButterflies.size(); ++i) {
        Butterfly& b = mButterflies[i];
        b.flash = std::max(0.0f, b.flash - safeDt * 1.6f);

        if (b.perchFlower >= 0 && b.perchFlower < static_cast<int>(mFlowers.size())) {
            Flower& fl = mFlowers[b.perchFlower];
            math3d::Vec3 tip = { fl.pos.x + fl.swayX * fl.height * 0.85f, fl.pos.y + fl.height + 0.14f, fl.pos.z + fl.swayZ * fl.height * 0.85f };
            b.pos = math3d::lerp(b.pos, tip, math3d::clamp(safeDt * 8.0f, 0.0f, 1.0f));
            b.phase += safeDt * 4.2f; // Gentle resting wing fan
            b.perchTimer -= safeDt;
            b.roll = 0.0f;
            bool startled = (mGustBoost > 0.4f) || (std::fabs(mouseWorld.w) > 0.01f && math3d::length(b.pos - math3d::Vec3{mouseWorld.x, mouseWorld.y, mouseWorld.z}) < 5.5f);
            if (b.perchTimer <= 0.0f || startled) {
                b.perchFlower = -1;
                b.vel = { mRng.range(-2.2f, 2.2f), mRng.range(1.6f, 2.8f), mRng.range(-2.2f, 2.2f) };
            }
            continue;
        }

        math3d::Vec3 acc{0.0f, 0.0f, 0.0f};
        float xLim = (b.flightTier == 0) ? 10.5f : ((b.flightTier == 1) ? 25.0f : 29.0f);
        float yMin = (b.flightTier == 0) ? -3.8f : ((b.flightTier == 2) ? 1.8f : (MeadowY(b.pos.x, b.pos.z) + 1.4f));
        float yMax = (b.flightTier == 0) ?  4.2f : ((b.flightTier == 2) ? 11.5f : 6.4f);
        float zMin = (b.flightTier == 0) ?  2.2f : ((b.flightTier == 1) ? -15.0f : -19.0f);
        float zMax = (b.flightTier == 0) ?  9.4f : ((b.flightTier == 1) ?   4.5f :   3.5f);

        if (b.pos.x >  xLim) acc.x -= (b.pos.x - xLim) * 3.8f;
        if (b.pos.x < -xLim) acc.x -= (b.pos.x + xLim) * 3.8f;
        if (b.pos.y >  yMax) acc.y -= (b.pos.y - yMax) * 4.2f;
        if (b.pos.y <  yMin) acc.y += (yMin - b.pos.y) * 5.2f;
        if (b.pos.z >  zMax) acc.z -= (b.pos.z - zMax) * 3.8f;
        if (b.pos.z <  zMin) acc.z -= (b.pos.z + zMin) * 3.8f;

        // Playful pair dancing & floral attraction (Tier 2 soars high in sky uninterrupted)
        size_t mateIdx = (i + 1) % mButterflies.size();
        if (i % 3 == 0 && (b.flightTier == mButterflies[mateIdx].flightTier || b.flightTier != 2)) {
            acc = acc + ClampSteer(mButterflies[mateIdx].pos - b.pos, 3.2f);
        }
        int flIdx = (static_cast<int>(time * 0.25f + b.seed * 37.0f) + static_cast<int>(i) * 7) % std::max<int>(static_cast<int>(mFlowers.size()), 1);
        if (!mFlowers.empty() && b.flightTier != 2) {
            const Flower& fl = mFlowers[flIdx];
            if (b.flightTier == 1 || fl.pos.z > 0.5f) {
                math3d::Vec3 flTop = { fl.pos.x + fl.swayX * fl.height, fl.pos.y + fl.height + 0.45f, fl.pos.z + fl.swayZ * fl.height };
                math3d::Vec3 toFl = flTop - b.pos;
                float d = math3d::length(toFl);
                acc = acc + math3d::normalize(toFl + math3d::Vec3{1e-5f, 0, 0}) * 3.2f;
                if (b.flightTier == 1 && d < 0.45f && mGustBoost < 0.25f && (i % 5 == 0)) {
                    b.perchFlower = flIdx;
                    b.perchTimer = mRng.range(1.5f, 3.2f);
                    continue;
                }
            }
        }

        // Bobbing wing-beat lift + breeze drift
        float flap = std::sin(b.phase);
        acc.y += std::cos(time * 2.1f + b.seed * 14.0f) * 2.2f + flap * 1.4f;
        acc.x += mWindX * 0.85f + std::sin(time * 1.3f + b.seed * 19.0f) * 1.8f;
        acc.z += mWindZ * 0.85f + std::cos(time * 1.1f + b.seed * 11.0f) * 1.6f;

        if (std::fabs(mouseWorld.w) > 0.01f) {
            math3d::Vec3 toM = math3d::Vec3{mouseWorld.x, mouseWorld.y, mouseWorld.z} - b.pos;
            float d2 = math3d::dot(toM, toM) + 0.8f;
            if (d2 < 120.0f) acc = acc + math3d::normalize(toM) * (mouseWorld.w * 14.0f / std::sqrt(d2));
        }

        b.vel = b.vel + ClampSteer(acc, 14.0f) * safeDt;
        float spd = math3d::length(b.vel);
        if (spd > 5.2f) b.vel = b.vel * (5.2f / spd);
        else if (spd < 1.8f && spd > 1e-4f) b.vel = b.vel * (1.8f / spd);

        b.pos = b.pos + b.vel * safeDt;
        b.phase += safeDt * (12.0f + spd * 1.6f);
        b.roll = math3d::lerp(b.roll, math3d::clamp(-acc.x * 0.04f, -0.55f, 0.55f), safeDt * 5.0f);
    }

    // 3. Update Foraging Honeybees (dart between flower cores & release pollen glints)
    for (size_t i = 0; i < mBees.size(); ++i) {
        Bee& b = mBees[i];
        b.forageTimer -= safeDt;
        if (!mFlowers.empty() && b.forageTimer <= 0.0f) {
            b.targetFlower = static_cast<int>(mRng.nextU32() % mFlowers.size());
            if (b.nearCamera) {
                for (int attempt = 0; attempt < 8; ++attempt) {
                    int cand = static_cast<int>(mRng.nextU32() % mFlowers.size());
                    const Flower& cf = mFlowers[cand];
                    if (cf.pos.z > -2.5f && std::fabs(cf.pos.x) < 13.0f) {
                        b.targetFlower = cand;
                        break;
                    }
                }
            }
            b.forageTimer = mRng.range(2.2f, 4.5f);
        }
        math3d::Vec3 acc{0.0f, 0.0f, 0.0f};
        if (!mFlowers.empty()) {
            Flower& fl = mFlowers[b.targetFlower % static_cast<int>(mFlowers.size())];
            math3d::Vec3 target = {
                fl.pos.x + fl.swayX * fl.height + std::cos(time * 4.5f + b.seed * 8.0f) * 0.45f,
                fl.pos.y + fl.height + 0.35f + std::sin(time * 6.0f + b.seed * 8.0f) * 0.18f,
                fl.pos.z + fl.swayZ * fl.height + std::sin(time * 4.5f + b.seed * 8.0f) * 0.45f
            };
            math3d::Vec3 toT = target - b.pos;
            float d = math3d::length(toT);
            acc = acc + ClampSteer(toT * 7.5f, 16.0f);
            if (d < 0.75f) {
                fl.wobble = std::max(fl.wobble, 0.55f);
                if (mPollenHalos.size() < 48 && mRng.nextFloat() < safeDt * 2.2f) {
                    PollenHalo ph;
                    ph.pos = target;
                    ph.color = {1.00f, 0.86f, 0.16f};
                    ph.age = 0.0f;
                    ph.maxAge = 0.72f;
                    mPollenHalos.push_back(ph);
                }
            }
        }
        b.vel = b.vel * (1.0f - std::min(safeDt * 2.5f, 0.5f)) + ClampSteer(acc, 18.0f) * safeDt;
        float spd = math3d::length(b.vel);
        if (spd > 6.8f) b.vel = b.vel * (6.8f / spd);
        b.pos = b.pos + b.vel * safeDt;
        b.phase += safeDt * 38.0f; // Fast buzz frequency
    }

    // 4. Update Falling Petals & Drifting Leaves
    for (size_t i = 0; i < mPetals.size(); ++i) {
        FallingPetal& p = mPetals[i];
        math3d::Vec2 w = EvalWind(p.pos.x, p.pos.z, time);
        p.phase += safeDt * p.spinRate;
        p.vel.x = math3d::lerp(p.vel.x, w.x * 1.45f + std::sin(p.phase) * 1.25f, safeDt * 2.5f);
        p.vel.z = math3d::lerp(p.vel.z, w.y * 1.45f + std::cos(p.phase * 0.85f) * 1.05f, safeDt * 2.5f);
        p.vel.y = math3d::lerp(p.vel.y, -1.05f + std::sin(p.phase * 1.4f) * 0.35f, safeDt * 2.2f);
        p.pos = p.pos + p.vel * safeDt;
        if (p.pos.y < MeadowY(p.pos.x, p.pos.z) || std::fabs(p.pos.x) > 28.0f || p.pos.z > 11.5f || p.pos.z < -20.0f) {
            p = MakePetal((i % 2) == 0);
        }
    }

    for (size_t i = 0; i < mLeaves.size(); ++i) {
        DriftingLeaf& l = mLeaves[i];
        math3d::Vec2 w = EvalWind(l.pos.x, l.pos.z, time);
        l.phase += safeDt * l.spinRate;
        l.vel.x = math3d::lerp(l.vel.x, w.x * 1.65f + std::cos(l.phase) * 1.4f, safeDt * 2.2f);
        l.vel.z = math3d::lerp(l.vel.z, w.y * 1.65f + std::sin(l.phase * 0.9f) * 1.15f, safeDt * 2.2f);
        l.vel.y = math3d::lerp(l.vel.y, -0.92f + std::sin(l.phase * 1.2f) * 0.30f, safeDt * 2.0f);
        l.pos = l.pos + l.vel * safeDt;
        if (l.pos.y < MeadowY(l.pos.x, l.pos.z) || std::fabs(l.pos.x) > 28.0f || l.pos.z > 11.5f || l.pos.z < -20.0f) {
            l = MakeLeaf(false);
        }
    }

    for (int i = static_cast<int>(mPollenHalos.size()) - 1; i >= 0; --i) {
        mPollenHalos[i].age += safeDt;
        if (mPollenHalos[i].age >= mPollenHalos[i].maxAge) {
            mPollenHalos[i] = mPollenHalos.back();
            mPollenHalos.pop_back();
        }
    }

    // 5. Pack GPU Entity Buffers
    mOpaqueEntities.clear();
    mAdditiveEntities.clear();

    auto resolveColor = [&](const math3d::Vec3& baseA, const math3d::Vec3& baseB, float seed,
                            math3d::Vec3& outA, math3d::Vec3& outB) {
        if (mColorMode == TetrisColorMode::ClassicNeon) {
            outA = baseA;
            outB = baseB;
        } else if (mColorMode == TetrisColorMode::PaletteSync) {
            outA = math3d::evalPalette4(seed + time * 0.04f, palA, palB, palC, palD);
            outB = math3d::evalPalette4(seed + 0.34f + time * 0.04f, palA, palB, palC, palD);
        } else {
            math3d::Vec3 pA = math3d::evalPalette4(seed + time * 0.03f, palA, palB, palC, palD);
            math3d::Vec3 pB = math3d::evalPalette4(seed + 0.34f + time * 0.03f, palA, palB, palC, palD);
            outA = math3d::lerp(baseA, pA, 0.35f);
            outB = math3d::lerp(baseB, pB, 0.35f);
        }
    };

    float energyBoost = (mAtmosphere == GardenAtmosphere::NightContrast) ? 1.25f : 1.05f;

    // Flowers (Types 0..5)
    for (const auto& f : mFlowers) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        math3d::Vec3 cA, cB;
        resolveColor(kFlowerPalA[f.colorIdx], kFlowerPalB[f.colorIdx], f.seed, cA, cB);
        GardenEntity e{};
        e.posScale[0] = f.pos.x; e.posScale[1] = f.pos.y; e.posScale[2] = f.pos.z; e.posScale[3] = f.height;
        e.dirPhase[0] = f.swayX; e.dirPhase[1] = f.bloom; e.dirPhase[2] = f.swayZ; e.dirPhase[3] = f.phase;
        e.colorA[0]   = cA.x;    e.colorA[1]   = cA.y;    e.colorA[2]   = cA.z;    e.colorA[3]   = static_cast<float>(f.species);
        e.colorB[0]   = cB.x;    e.colorB[1]   = cB.y;    e.colorB[2]   = cB.z;    e.colorB[3]   = energyBoost + f.wobble * 0.35f;
        e.extra[0]    = 0.0f;    e.extra[1]    = 0.0f;    e.extra[2]    = 1.0f;    e.extra[3]    = f.seed;
        mOpaqueEntities.push_back(e);
    }

    // Butterflies (Type 6)
    for (const auto& b : mButterflies) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        math3d::Vec3 d = math3d::normalize(b.vel + math3d::Vec3{1e-5f, 0, 0});
        math3d::Vec3 cA, cB;
        resolveColor(kButterflyPalA[b.colorIdx], kButterflyPalB[b.colorIdx], b.seed, cA, cB);
        GardenEntity e{};
        e.posScale[0] = b.pos.x; e.posScale[1] = b.pos.y; e.posScale[2] = b.pos.z; e.posScale[3] = b.size;
        e.dirPhase[0] = d.x;     e.dirPhase[1] = d.y;     e.dirPhase[2] = d.z;     e.dirPhase[3] = b.phase;
        e.colorA[0]   = cA.x;    e.colorA[1]   = cA.y;    e.colorA[2]   = cA.z;    e.colorA[3]   = 6.0f;
        e.colorB[0]   = cB.x;    e.colorB[1]   = cB.y;    e.colorB[2]   = cB.z;    e.colorB[3]   = energyBoost * 1.15f + b.flash;
        e.extra[0]    = b.roll;  e.extra[1]    = static_cast<float>(b.wingShape); e.extra[2] = 1.0f; e.extra[3] = b.seed;
        mOpaqueEntities.push_back(e);
    }

    // Honeybees (Type 7)
    for (const auto& b : mBees) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        math3d::Vec3 d = math3d::normalize(b.vel + math3d::Vec3{1e-5f, 0, 0});
        GardenEntity e{};
        e.posScale[0] = b.pos.x; e.posScale[1] = b.pos.y; e.posScale[2] = b.pos.z; e.posScale[3] = b.size;
        e.dirPhase[0] = d.x;     e.dirPhase[1] = d.y;     e.dirPhase[2] = d.z;     e.dirPhase[3] = b.phase;
        e.colorA[0]   = 1.05f;   e.colorA[1]   = 0.82f;   e.colorA[2]   = 0.04f;   e.colorA[3]   = 7.0f;
        e.colorB[0]   = 0.14f;   e.colorB[1]   = 0.09f;   e.colorB[2]   = 0.03f;   e.colorB[3]   = energyBoost * 1.10f;
        e.extra[0]    = b.roll;  e.extra[1]    = 0.0f;    e.extra[2]    = 1.0f;    e.extra[3]    = b.seed;
        mOpaqueEntities.push_back(e);
    }

    // Falling Petals (Type 8)
    for (const auto& p : mPetals) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        math3d::Vec3 cA, cB;
        resolveColor(kFlowerPalA[p.colorIdx], kFlowerPalB[p.colorIdx], p.seed, cA, cB);
        math3d::Vec3 d = math3d::normalize(p.vel + math3d::Vec3{1e-5f, 0, 0});
        GardenEntity e{};
        e.posScale[0] = p.pos.x; e.posScale[1] = p.pos.y; e.posScale[2] = p.pos.z; e.posScale[3] = p.size;
        e.dirPhase[0] = d.x;     e.dirPhase[1] = d.y;     e.dirPhase[2] = d.z;     e.dirPhase[3] = p.phase;
        e.colorA[0]   = cA.x;    e.colorA[1]   = cA.y;    e.colorA[2]   = cA.z;    e.colorA[3]   = 8.0f;
        e.colorB[0]   = cB.x;    e.colorB[1]   = cB.y;    e.colorB[2]   = cB.z;    e.colorB[3]   = energyBoost * 1.05f;
        e.extra[0]    = 0.0f;    e.extra[1]    = 0.0f;    e.extra[2]    = p.alpha; e.extra[3]    = p.seed;
        mOpaqueEntities.push_back(e);
    }

    // Drifting Leaves (Type 9)
    for (const auto& l : mLeaves) {
        if (mOpaqueEntities.size() >= kMaxEntities) break;
        math3d::Vec3 cA = kLeafColors[l.colorIdx];
        math3d::Vec3 cB = { std::min(cA.x * 1.15f + 0.12f, 1.2f), std::min(cA.y * 1.15f + 0.08f, 1.2f), cA.z * 0.8f };
        math3d::Vec3 d = math3d::normalize(l.vel + math3d::Vec3{1e-5f, 0, 0});
        GardenEntity e{};
        e.posScale[0] = l.pos.x; e.posScale[1] = l.pos.y; e.posScale[2] = l.pos.z; e.posScale[3] = l.size;
        e.dirPhase[0] = d.x;     e.dirPhase[1] = d.y;     e.dirPhase[2] = d.z;     e.dirPhase[3] = l.phase;
        e.colorA[0]   = cA.x;    e.colorA[1]   = cA.y;    e.colorA[2]   = cA.z;    e.colorA[3]   = 9.0f;
        e.colorB[0]   = cB.x;    e.colorB[1]   = cB.y;    e.colorB[2]   = cB.z;    e.colorB[3]   = energyBoost;
        e.extra[0]    = 0.0f;    e.extra[1]    = static_cast<float>(l.style); e.extra[2] = l.alpha; e.extra[3] = l.seed;
        mOpaqueEntities.push_back(e);
    }

    // Additive Pollen Spark Halos (Type 10)
    for (const auto& ph : mPollenHalos) {
        if (mAdditiveEntities.size() >= kMaxEntities) break;
        float u = ph.age / ph.maxAge;
        GardenEntity e{};
        e.posScale[0] = ph.pos.x;   e.posScale[1] = ph.pos.y;   e.posScale[2] = ph.pos.z;   e.posScale[3] = 0.25f + u * 1.1f;
        e.dirPhase[0] = 0.0f;       e.dirPhase[1] = 0.0f;       e.dirPhase[2] = 1.0f;       e.dirPhase[3] = u;
        e.colorA[0]   = ph.color.x; e.colorA[1]   = ph.color.y; e.colorA[2]   = ph.color.z; e.colorA[3]   = 10.0f;
        e.colorB[0]   = 1.0f;       e.colorB[1]   = 0.96f;      e.colorB[2]   = 0.55f;      e.colorB[3]   = 1.45f * (1.0f - u);
        e.extra[0]    = 0.0f;       e.extra[1]    = 0.0f;       e.extra[2]    = (1.0f - u); e.extra[3]    = 0.5f;
        mAdditiveEntities.push_back(e);
    }
}
