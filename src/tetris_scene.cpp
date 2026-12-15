#include "tetris_scene.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {

struct Offset2i {
    int x, y;
};

// Standard 7 Tetrominoes x 4 rotations (local cell offsets around pivot)
static const Offset2i kShapes[7][4][4] = {
    // 0: I
    {
        {{0, 0}, {1, 0}, {2, 0}, {3, 0}},
        {{1, -1}, {1, 0}, {1, 1}, {1, 2}},
        {{0, 1}, {1, 1}, {2, 1}, {3, 1}},
        {{2, -1}, {2, 0}, {2, 1}, {2, 2}}
    },
    // 1: O
    {
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}},
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}},
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}},
        {{0, 0}, {1, 0}, {0, 1}, {1, 1}}
    },
    // 2: T
    {
        {{0, 0}, {1, 0}, {2, 0}, {1, 1}},
        {{1, -1}, {1, 0}, {1, 1}, {0, 0}},
        {{0, 1}, {1, 1}, {2, 1}, {1, 0}},
        {{1, -1}, {1, 0}, {1, 1}, {2, 0}}
    },
    // 3: S
    {
        {{1, 0}, {2, 0}, {0, 1}, {1, 1}},
        {{0, -1}, {0, 0}, {1, 0}, {1, 1}},
        {{1, 0}, {2, 0}, {0, 1}, {1, 1}},
        {{0, -1}, {0, 0}, {1, 0}, {1, 1}}
    },
    // 4: Z
    {
        {{0, 0}, {1, 0}, {1, 1}, {2, 1}},
        {{1, -1}, {1, 0}, {0, 0}, {0, 1}},
        {{0, 0}, {1, 0}, {1, 1}, {2, 1}},
        {{1, -1}, {1, 0}, {0, 0}, {0, 1}}
    },
    // 5: J
    {
        {{0, 0}, {0, 1}, {1, 0}, {2, 0}},
        {{1, -1}, {1, 0}, {1, 1}, {2, 1}},
        {{0, 1}, {1, 1}, {2, 1}, {2, 0}},
        {{0, -1}, {1, -1}, {1, 0}, {1, 1}}
    },
    // 6: L
    {
        {{0, 0}, {1, 0}, {2, 0}, {2, 1}},
        {{1, -1}, {1, 0}, {1, 1}, {2, -1}},
        {{0, 0}, {0, 1}, {1, 1}, {2, 1}},
        {{0, 1}, {1, -1}, {1, 0}, {1, 1}}
    }
};

static const math3d::Vec3 kClassicNeonColors[7] = {
    {0.05f, 0.95f, 1.15f}, // I: Electric Cyan
    {1.15f, 0.96f, 0.08f}, // O: Laser Gold
    {0.90f, 0.16f, 1.15f}, // T: Vivid Violet
    {0.12f, 1.12f, 0.38f}, // S: Neon Emerald
    {1.18f, 0.16f, 0.28f}, // Z: Crimson Plasma
    {0.18f, 0.42f, 1.20f}, // J: Cobalt Blue
    {1.18f, 0.48f, 0.08f}  // L: Solar Orange
};

math3d::Vec3 EvalIQPalette(float t, const math3d::Vec3& a, const math3d::Vec3& b,
                           const math3d::Vec3& c, const math3d::Vec3& d) {
    return math3d::evalPalette4(t, a, b, c, d);
}

} // namespace

void TetrisScene::Init(uint32_t seed) {
    mRng = math3d::Rng(seed ? seed : 0x7E7515u);
    mOpaqueCubes.reserve(1024);
    mAdditiveCubes.reserve(512);
    mShards.reserve(650);
    ResetBoard();
}

void TetrisScene::ResetBoard() {
    for (int r = 0; r < kRows; ++r) {
        mRowClearing[r] = false;
        mClearingRowTimer[r] = 0.0f;
        for (int c = 0; c < kCols; ++c) {
            mBoard[r][c] = Cell{};
        }
    }
    for (int i = 0; i < kMaxActivePieces; ++i) {
        mPieces[i] = ActivePiece{};
    }
    mShards.clear();
    mLaserRings.clear();
    for (int i = 0; i < kMaxClearBursts; ++i) {
        mBursts[i] = ClearBurstEvent{};
    }
    mBagIdx = 7;
    mSpawnCooldown = 0.0f;
    mLinesCleared = 0;
    mCombo = 0;
    mComboResetTimer = 0.0f;
    mCameraShake = 0.0f;
    mBloomPulse = 0.0f;
}

void TetrisScene::SetConcurrentPieces(int count) {
    mConcurrentPieces = std::max(3, std::min(kMaxActivePieces, count));
}

const char* TetrisScene::GetColorModeName() const {
    switch (mColorMode) {
        case TetrisColorMode::ClassicNeon: return "CLASSIC NEON";
        case TetrisColorMode::PaletteSync: return "PALETTE SYNC";
        default:                           return "HYBRID BLEND";
    }
}

void TetrisScene::Mutate(uint32_t seed) {
    mRng = math3d::Rng(seed * 747796405u + 2891336453u);
    mSpeedScale = mRng.range(0.88f, 1.32f);
    mColorPhase = mRng.nextFloat();
}

int TetrisScene::NextBagPiece() {
    if (mBagIdx >= 7) {
        for (int i = 0; i < 7; ++i) mBag[i] = i;
        for (int i = 6; i > 0; --i) {
            int j = static_cast<int>(mRng.nextU32() % static_cast<uint32_t>(i + 1));
            std::swap(mBag[i], mBag[j]);
        }
        mBagIdx = 0;
    }
    return mBag[mBagIdx++];
}

bool TetrisScene::Collides(const Cell board[kRows][kCols], int type, int rot, int gx, int gy) const {
    for (int k = 0; k < 4; ++k) {
        int cx = gx + kShapes[type][rot][k].x;
        int cy = gy + kShapes[type][rot][k].y;
        if (cx < 0 || cx >= kCols || cy < 0) return true;
        if (cy < kRows && board[cy][cx].occupied) return true;
    }
    return false;
}

int TetrisScene::FindDropY(const Cell board[kRows][kCols], int type, int rot, int gx, int startY) const {
    int y = startY;
    while (!Collides(board, type, rot, gx, y - 1)) {
        --y;
        if (y < -2) break;
    }
    return y;
}

bool TetrisScene::SpawnCoordinatedPiece() {
    int freeSlot = -1;
    for (int i = 0; i < mConcurrentPieces; ++i) {
        if (!mPieces[i].active) {
            freeSlot = i;
            break;
        }
    }
    if (freeSlot < 0) return false;

    // Build virtual board = settled board + all active pieces' planned landing footprints
    Cell vBoard[kRows][kCols];
    std::memcpy(vBoard, mBoard, sizeof(mBoard));
    bool colReserved[kCols]{};

    for (int i = 0; i < kMaxActivePieces; ++i) {
        if (!mPieces[i].active) continue;
        const ActivePiece& ap = mPieces[i];
        int ly = FindDropY(vBoard, ap.type, ap.targetRot, ap.targetX, static_cast<int>(std::ceil(ap.y)));
        for (int k = 0; k < 4; ++k) {
            int cx = ap.targetX + kShapes[ap.type][ap.targetRot][k].x;
            int cy = ly + kShapes[ap.type][ap.targetRot][k].y;
            if (cx >= 0 && cx < kCols) {
                colReserved[cx] = true;
                if (cy >= 0 && cy < kRows) {
                    vBoard[cy][cx].occupied = true;
                }
            }
            int curX = static_cast<int>(std::round(ap.x)) + kShapes[ap.type][ap.targetRot][k].x;
            if (curX >= 0 && curX < kCols) colReserved[curX] = true;
        }
    }

    int type = NextBagPiece();
    float bestScore = -1e9f;
    int bestRot = 0;
    int bestX = -1;
    int bestLandY = 0;

    // Evaluate all placements across the 34-column board
    for (int rot = 0; rot < 4; ++rot) {
        for (int gx = -2; gx < kCols; ++gx) {
            bool validCols = true;
            bool hitsReserved = false;
            for (int k = 0; k < 4; ++k) {
                int cx = gx + kShapes[type][rot][k].x;
                if (cx < 0 || cx >= kCols) { validCols = false; break; }
                if (colReserved[cx]) hitsReserved = true;
            }
            if (!validCols || hitsReserved) continue;
            if (Collides(vBoard, type, rot, gx, kRows - 1)) continue;

            int landY = FindDropY(vBoard, type, rot, gx, kRows - 1);
            bool fitsInBoard = true;
            for (int k = 0; k < 4; ++k) {
                int cy = landY + kShapes[type][rot][k].y;
                if (cy >= kRows - 1) { fitsInBoard = false; break; }
            }
            if (!fitsInBoard) continue;

            // Simulate placement on temporary board
            Cell sim[kRows][kCols];
            std::memcpy(sim, vBoard, sizeof(vBoard));
            for (int k = 0; k < 4; ++k) {
                int cx = gx + kShapes[type][rot][k].x;
                int cy = landY + kShapes[type][rot][k].y;
                if (cy >= 0 && cy < kRows) sim[cy][cx].occupied = true;
            }

            // Compute Dellacherie / Pierre-style heuristics
            int cleared = 0;
            for (int r = 0; r < kRows; ++r) {
                bool full = true;
                for (int c = 0; c < kCols; ++c) {
                    if (!sim[r][c].occupied) { full = false; break; }
                }
                if (full) ++cleared;
            }

            int colHeights[kCols]{};
            int holes = 0;
            int aggHeight = 0;
            for (int c = 0; c < kCols; ++c) {
                bool seenBlock = false;
                for (int r = kRows - 1; r >= 0; --r) {
                    if (sim[r][c].occupied) {
                        if (!seenBlock) {
                            colHeights[c] = r + 1;
                            seenBlock = true;
                        }
                    } else if (seenBlock) {
                        ++holes;
                    }
                }
                aggHeight += colHeights[c];
            }

            int bumpiness = 0;
            for (int c = 0; c < kCols - 1; ++c) {
                bumpiness += std::abs(colHeights[c] - colHeights[c + 1]);
            }

            float score = static_cast<float>(cleared) * 24.0f
                        + static_cast<float>(cleared * cleared) * 14.0f
                        - static_cast<float>(holes) * 9.5f
                        - static_cast<float>(bumpiness) * 0.65f
                        - static_cast<float>(aggHeight) * 0.28f
                        - static_cast<float>(landY) * 1.15f
                        + mRng.range(-0.18f, 0.18f);

            if (score > bestScore) {
                bestScore = score;
                bestRot = rot;
                bestX = gx;
                bestLandY = landY;
            }
        }
    }

    if (bestX < 0) {
        // Fallback: check if board is simply too high and trigger spectacular Overdrive clear
        int highest = 0;
        for (int r = kRows - 1; r >= 0 && highest == 0; --r) {
            for (int c = 0; c < kCols; ++c) {
                if (mBoard[r][c].occupied) { highest = r + 1; break; }
            }
        }
        if (highest >= kRows - 4) {
            TriggerOverdriveClear();
        }
        return false;
    }

    ActivePiece& p = mPieces[freeSlot];
    p.active = true;
    p.type = type;
    p.targetRot = bestRot;
    p.targetX = bestX;
    p.plannedLandY = bestLandY;
    p.x = static_cast<float>(bestX) + mRng.range(-1.8f, 1.8f);
    p.x = math3d::clamp(p.x, 0.0f, static_cast<float>(kCols - 4));
    p.y = static_cast<float>(kRows) + mRng.range(0.2f, 1.4f);
    p.rotAngle = static_cast<float>(bestRot) * (math3d::kPi * 0.5f) + mRng.range(-0.8f, 0.8f);
    p.fallSpeed = mRng.range(8.5f, 13.5f) * mSpeedScale;
    p.hue = static_cast<float>(type) / 7.0f + mRng.range(-0.04f, 0.04f);
    p.settling = false;
    return true;
}

math3d::Vec3 TetrisScene::CellToWorld(float gx, float gy, float gz) const {
    return {
        (gx + 0.5f) - static_cast<float>(kCols) * 0.5f,
        (gy + 0.5f) - static_cast<float>(kRows) * 0.5f,
        gz
    };
}

void TetrisScene::SpawnShatterBlock(float wx, float wy, const math3d::Vec3& col, float speedMul) {
    int lvl = static_cast<int>(mClearFxLevel);
    size_t cap = (lvl == 0) ? 650u : ((lvl == 1) ? 900u : ((lvl == 2) ? 1200u : 1500u));
    if (mShards.size() >= cap) return;
    int count = (lvl == 0) ? ((mShards.size() > 450u) ? 2 : 3)
              : ((lvl == 1) ? 3
              : ((lvl == 2) ? ((mShards.size() > 800u) ? 3 : 4)
                            : ((mShards.size() > 950u) ? 3 : ((speedMul >= 1.1f) ? 6 : 4))));
    float vMul = (lvl == 0) ? 1.0f : ((lvl == 1) ? 1.15f : ((lvl == 2) ? 1.35f : 1.50f));
    float sMin = (lvl == 0) ? 0.22f : ((lvl == 1) ? 0.24f : 0.26f);
    float sMax = (lvl == 0) ? 0.44f : ((lvl == 1) ? 0.48f : ((lvl == 2) ? 0.52f : 0.56f));
    float lMin = (lvl >= 2) ? 0.85f : 0.75f;
    float lMax = (lvl >= 2) ? 1.50f : 1.35f;
    for (int i = 0; i < count; ++i) {
        ShatterShard s;
        s.pos = {wx + mRng.range(-0.25f, 0.25f), wy + mRng.range(-0.25f, 0.25f), mRng.range(-0.2f, 0.25f)};
        s.vel = {
            mRng.range(-9.5f, 9.5f) * speedMul * vMul,
            mRng.range(2.5f, 12.5f) * speedMul * vMul,
            mRng.range(3.0f, 14.0f) * speedMul * vMul
        };
        s.rot = {mRng.range(0.0f, 6.28f), mRng.range(0.0f, 6.28f), mRng.range(0.0f, 6.28f)};
        float av = (lvl >= 2) ? 18.0f : 14.0f;
        s.angVel = {mRng.range(-av, av), mRng.range(-av, av), mRng.range(-av, av)};
        s.color = col;
        s.size = mRng.range(sMin, sMax);
        s.life = 0.0f;
        s.maxLife = mRng.range(lMin, lMax);
        mShards.push_back(s);
    }
}

void TetrisScene::PushClearBurst(float worldY, float intensity, float hue) {
    mBursts[mNextBurstSlot] = {worldY, 0.0f, intensity, hue};
    mNextBurstSlot = (mNextBurstSlot + 1) % kMaxClearBursts;
}

void TetrisScene::LockPiece(ActivePiece& p) {
    int landY = FindDropY(mBoard, p.type, p.targetRot, p.targetX, static_cast<int>(std::ceil(p.y)));
    bool overflow = false;

    for (int k = 0; k < 4; ++k) {
        int cx = p.targetX + kShapes[p.type][p.targetRot][k].x;
        int cy = landY + kShapes[p.type][p.targetRot][k].y;
        if (cx < 0 || cx >= kCols || cy < 0) continue;
        if (cy >= kRows) {
            overflow = true;
            continue;
        }
        mBoard[cy][cx].occupied = true;
        mBoard[cy][cx].type = p.type;
        mBoard[cy][cx].hue = p.hue;
        mBoard[cy][cx].flash = 1.0f;
        mBoard[cy][cx].visualOffsetY = 0.0f;
    }

    int lvl = static_cast<int>(mClearFxLevel);
    math3d::Vec3 wp = CellToWorld(static_cast<float>(p.targetX) + 1.0f, static_cast<float>(landY));
    SpawnShatterBlock(wp.x, wp.y, kClassicNeonColors[p.type], (lvl == 0) ? 0.55f : 0.72f);
    mCameraShake = std::max(mCameraShake, (lvl == 0) ? 0.06f : ((lvl == 1) ? 0.09f : 0.14f));

    p.active = false;
    if (overflow) {
        TriggerOverdriveClear();
    } else {
        CheckCompletedRows();
    }
}

void TetrisScene::CheckCompletedRows() {
    int newlyMarked = 0;
    for (int r = 0; r < kRows; ++r) {
        if (mRowClearing[r]) continue;
        bool full = true;
        for (int c = 0; c < kCols; ++c) {
            if (!mBoard[r][c].occupied) { full = false; break; }
        }
        if (full) {
            mRowClearing[r] = true;
            mClearingRowTimer[r] = 0.24f;
            ++newlyMarked;
            math3d::Vec3 rowCenter = CellToWorld(static_cast<float>(kCols) * 0.5f, static_cast<float>(r));
            LaserRing lr;
            lr.worldY = rowCenter.y;
            lr.age = 0.0f;
            lr.maxAge = (mClearFxLevel == TetrisClearFxLevel::Classic) ? 0.55f : 0.68f;
            lr.color = (mClearFxLevel == TetrisClearFxLevel::Classic) ? math3d::Vec3{0.4f, 1.0f, 1.3f} : math3d::Vec3{0.45f, 1.15f, 1.45f};
            mLaserRings.push_back(lr);
        }
    }

    if (newlyMarked > 0) {
        int lvl = static_cast<int>(mClearFxLevel);
        mBloomPulse = std::min(1.6f + 0.3f * lvl, mBloomPulse + (0.35f + 0.08f * lvl) * static_cast<float>(newlyMarked));
        float sk = (0.14f + 0.07f * static_cast<float>(newlyMarked)) * (1.0f + 0.45f * static_cast<float>(lvl));
        mCameraShake = std::max(mCameraShake, std::min(1.35f, sk));
    }
}

void TetrisScene::FinalizeClearedRows() {
    int clearedNow = 0;
    int lvl = static_cast<int>(mClearFxLevel);
    float burstInten = (lvl == 0) ? 1.0f : ((lvl == 1) ? 1.25f : ((lvl == 2) ? 1.60f : 1.95f));
    float shardMul = (lvl == 0) ? 1.15f : 1.30f;
    for (int r = 0; r < kRows; ++r) {
        if (mRowClearing[r] && mClearingRowTimer[r] <= 0.0f) {
            ++clearedNow;
            math3d::Vec3 rowWorld = CellToWorld(0.0f, static_cast<float>(r));
            PushClearBurst(rowWorld.y, burstInten, mRng.nextFloat());
            if (lvl >= 2) {
                LaserRing lr2;
                lr2.worldY = rowWorld.y;
                lr2.age = 0.0f;
                lr2.maxAge = 0.62f;
                lr2.color = {1.35f, 0.45f, 1.25f};
                mLaserRings.push_back(lr2);
            }
            for (int c = 0; c < kCols; ++c) {
                math3d::Vec3 cp = CellToWorld(static_cast<float>(c), static_cast<float>(r));
                SpawnShatterBlock(cp.x, cp.y, kClassicNeonColors[mBoard[r][c].type], shardMul);
            }
        }
    }
    if (clearedNow == 0) return;

    mLinesCleared += clearedNow;
    mCombo = (mComboResetTimer > 0.0f) ? (mCombo + clearedNow) : clearedNow;
    mComboResetTimer = 3.2f;
    mBloomPulse = std::min(2.0f + 0.25f * lvl, mBloomPulse + (0.55f + 0.12f * lvl) * static_cast<float>(clearedNow));
    float finShake = (0.22f + 0.09f * static_cast<float>(clearedNow)) * (1.0f + 0.65f * static_cast<float>(lvl));
    mCameraShake = std::max(mCameraShake, std::min(1.65f, finShake));

    // Collapse rows cleanly with smooth visual drop offset
    int writeR = 0;
    for (int readR = 0; readR < kRows; ++readR) {
        if (mRowClearing[readR] && mClearingRowTimer[readR] <= 0.0f) {
            continue;
        }
        if (writeR != readR) {
            float dropDist = static_cast<float>(readR - writeR);
            for (int c = 0; c < kCols; ++c) {
                mBoard[writeR][c] = mBoard[readR][c];
                mBoard[writeR][c].visualOffsetY += dropDist;
            }
            mRowClearing[writeR] = mRowClearing[readR];
            mClearingRowTimer[writeR] = mClearingRowTimer[readR];
        }
        ++writeR;
    }
    for (int r = writeR; r < kRows; ++r) {
        mRowClearing[r] = false;
        mClearingRowTimer[r] = 0.0f;
        for (int c = 0; c < kCols; ++c) {
            mBoard[r][c] = Cell{};
        }
    }
}

void TetrisScene::TriggerOverdriveClear() {
    // Blast the top half of the stack into tumbling 3D crystals & GPU bursts
    int clearedRows = 0;
    for (int r = kRows - 1; r >= kRows / 3; --r) {
        bool any = false;
        for (int c = 0; c < kCols; ++c) {
            if (mBoard[r][c].occupied) {
                any = true;
                math3d::Vec3 cp = CellToWorld(static_cast<float>(c), static_cast<float>(r));
                SpawnShatterBlock(cp.x, cp.y, kClassicNeonColors[mBoard[r][c].type], 1.35f);
                mBoard[r][c] = Cell{};
            }
        }
        if (any) {
            ++clearedRows;
            if ((clearedRows % 2) == 1) {
                int lvl = static_cast<int>(mClearFxLevel);
                math3d::Vec3 rw = CellToWorld(0.0f, static_cast<float>(r));
                PushClearBurst(rw.y, 1.35f + 0.25f * static_cast<float>(lvl), mRng.nextFloat());
            }
        }
        mRowClearing[r] = false;
        mClearingRowTimer[r] = 0.0f;
    }
    int lvl = static_cast<int>(mClearFxLevel);
    mLinesCleared += std::max(clearedRows, 1);
    mBloomPulse = 1.9f + 0.2f * static_cast<float>(lvl);
    mCameraShake = (lvl == 0) ? 0.45f : std::min(1.65f, 0.45f + 0.40f * static_cast<float>(lvl));
}

const char* TetrisScene::GetClearFxLevelName() const {
    switch (mClearFxLevel) {
        case TetrisClearFxLevel::Enhanced:  return "ENHANCED";
        case TetrisClearFxLevel::Strong:    return "STRONG";
        case TetrisClearFxLevel::Overdrive: return "OVERDRIVE";
        default:                            return "CLASSIC";
    }
}

math3d::Vec3 TetrisScene::EvalPieceColor(int type, float hueSeed, float time,
                                          const math3d::Vec3& palA, const math3d::Vec3& palB,
                                          const math3d::Vec3& palC, const math3d::Vec3& palD) const {
    const math3d::Vec3& classic = kClassicNeonColors[type % 7];
    math3d::Vec3 pal = EvalIQPalette(hueSeed + mColorPhase + time * 0.04f, palA, palB, palC, palD);

    if (mColorMode == TetrisColorMode::ClassicNeon) {
        return classic;
    }
    if (mColorMode == TetrisColorMode::PaletteSync) {
        return pal;
    }
    // Hybrid Blend ("兩者兼具"): 55% classic iconic neon identity + 45% dynamic palette iridescence
    return math3d::lerp(classic, pal, 0.42f);
}

int TetrisScene::GetActivePieceCount() const {
    int n = 0;
    for (int i = 0; i < kMaxActivePieces; ++i) {
        if (mPieces[i].active) ++n;
    }
    return n;
}

void TetrisScene::GetClearBursts(math3d::Vec4 out[kMaxClearBursts]) const {
    for (int i = 0; i < kMaxClearBursts; ++i) {
        out[i] = {mBursts[i].worldY, mBursts[i].age, mBursts[i].intensity, mBursts[i].hue};
    }
}

void TetrisScene::Update(float dt, float time,
                         const math3d::Vec3& palA, const math3d::Vec3& palB,
                         const math3d::Vec3& palC, const math3d::Vec3& palD) {
    float safeDt = math3d::clamp(dt, 0.0005f, 0.05f);

    mCameraShake = std::max(0.0f, mCameraShake - safeDt * 1.4f);
    mBloomPulse = std::max(0.0f, mBloomPulse - safeDt * 2.2f);
    if (mComboResetTimer > 0.0f) {
        mComboResetTimer = std::max(0.0f, mComboResetTimer - safeDt);
        if (mComboResetTimer <= 0.0f) mCombo = 0;
    }

    for (int i = 0; i < kMaxClearBursts; ++i) {
        mBursts[i].age += safeDt;
    }

    // Update row clearing laser sweep timers
    bool anyReady = false;
    for (int r = 0; r < kRows; ++r) {
        if (mRowClearing[r]) {
            mClearingRowTimer[r] -= safeDt;
            if (mClearingRowTimer[r] <= 0.0f) anyReady = true;
        }
        for (int c = 0; c < kCols; ++c) {
            if (mBoard[r][c].occupied) {
                mBoard[r][c].flash = std::max(0.0f, mBoard[r][c].flash - safeDt * 2.8f);
                mBoard[r][c].visualOffsetY *= std::exp(-safeDt * 18.0f);
                if (mBoard[r][c].visualOffsetY < 0.002f) mBoard[r][c].visualOffsetY = 0.0f;
            }
        }
    }
    if (anyReady) {
        FinalizeClearedRows();
    }

    // Staggered multi-piece AI spawning up to mConcurrentPieces (default 6, range 3..8)
    mSpawnCooldown -= safeDt;
    if (mSpawnCooldown <= 0.0f && GetActivePieceCount() < mConcurrentPieces) {
        if (SpawnCoordinatedPiece()) {
            mSpawnCooldown = 0.11f;
        } else {
            mSpawnCooldown = 0.18f;
        }
    }

    // Advance all active pieces smoothly
    for (int i = 0; i < kMaxActivePieces; ++i) {
        ActivePiece& p = mPieces[i];
        if (!p.active) continue;

        float targetAngle = static_cast<float>(p.targetRot) * (math3d::kPi * 0.5f);
        p.x = math3d::lerp(p.x, static_cast<float>(p.targetX), math3d::clamp(safeDt * 12.0f, 0.0f, 1.0f));
        p.rotAngle = math3d::lerp(p.rotAngle, targetAngle, math3d::clamp(safeDt * 13.0f, 0.0f, 1.0f));

        int actualLandY = FindDropY(mBoard, p.type, p.targetRot, p.targetX, static_cast<int>(std::ceil(p.y)));
        p.plannedLandY = actualLandY;

        float xErr = std::abs(p.x - static_cast<float>(p.targetX));
        float speedBoost = (xErr < 0.18f) ? 1.55f : 0.72f;
        p.y -= p.fallSpeed * speedBoost * safeDt;

        if (p.y <= static_cast<float>(actualLandY)) {
            p.y = static_cast<float>(actualLandY);
            LockPiece(p);
        }
    }

    // Update 3D tumbling crystal shatter shards
    for (size_t i = 0; i < mShards.size();) {
        ShatterShard& s = mShards[i];
        s.life += safeDt;
        if (s.life >= s.maxLife) {
            mShards[i] = mShards.back();
            mShards.pop_back();
            continue;
        }
        s.vel.y -= 16.0f * safeDt;
        s.pos = s.pos + s.vel * safeDt;
        s.rot = s.rot + s.angVel * safeDt;
        ++i;
    }

    // Update expanding horizontal shockwave laser rings
    for (size_t i = 0; i < mLaserRings.size();) {
        mLaserRings[i].age += safeDt;
        if (mLaserRings[i].age >= mLaserRings[i].maxAge) {
            mLaserRings[i] = mLaserRings.back();
            mLaserRings.pop_back();
            continue;
        }
        ++i;
    }

    BuildInstances(time, palA, palB, palC, palD);
}

void TetrisScene::BuildInstances(float time,
                                 const math3d::Vec3& palA, const math3d::Vec3& palB,
                                 const math3d::Vec3& palC, const math3d::Vec3& palD) {
    mOpaqueCubes.clear();
    mAdditiveCubes.clear();

    auto pushOpaque = [&](const TetrisCubeInstance& inst) {
        if (static_cast<int>(mOpaqueCubes.size()) < kMaxCubes) mOpaqueCubes.push_back(inst);
    };
    auto pushAdd = [&](const TetrisCubeInstance& inst) {
        if (static_cast<int>(mAdditiveCubes.size()) < kMaxCubes) mAdditiveCubes.push_back(inst);
    };

    float boardW = static_cast<float>(kCols);
    float boardH = static_cast<float>(kRows);
    math3d::Vec3 frameCol = EvalIQPalette(time * 0.08f, palA, palB, palC, palD);

    // 1. Sleek glowing 3D Arena Frame Rails (Classic static glow, or overdrive pulse when FxLevel >= 1)
    int fxLvl = static_cast<int>(mClearFxLevel);
    {
        float railThick = (fxLvl == 0) ? 0.22f : (0.22f + std::min(0.16f, mBloomPulse * 0.04f * static_cast<float>(fxLvl)));
        float railBoost = (fxLvl == 0) ? 0.0f : (mBloomPulse * 0.45f * static_cast<float>(fxLvl));
        float railFlashBoost = (fxLvl == 0) ? 0.0f : std::min(0.65f, mBloomPulse * 0.14f * static_cast<float>(fxLvl));
        pushOpaque({{-boardW * 0.5f - railThick * 0.6f, 0.0f, 0.0f, 1.0f},
                    {railThick, boardH + railThick * 2.0f, 1.15f, 2.0f},
                    {0.0f, 0.0f, 0.0f, 1.4f + railBoost},
                    {frameCol.x, frameCol.y, frameCol.z, 0.10f + railFlashBoost}});
        pushOpaque({{boardW * 0.5f + railThick * 0.6f, 0.0f, 0.0f, 1.0f},
                    {railThick, boardH + railThick * 2.0f, 1.15f, 2.0f},
                    {0.0f, 0.0f, 0.0f, 1.4f + railBoost},
                    {frameCol.x, frameCol.y, frameCol.z, 0.10f + railFlashBoost}});
        pushOpaque({{0.0f, -boardH * 0.5f - railThick * 0.6f, 0.0f, 1.0f},
                    {boardW + railThick * 2.0f, railThick, 1.15f, 2.0f},
                    {0.0f, 0.0f, 0.0f, 1.5f + railBoost},
                    {frameCol.x, frameCol.y, frameCol.z, 0.12f + railFlashBoost}});
        pushOpaque({{0.0f, boardH * 0.5f + railThick * 0.6f, 0.0f, 1.0f},
                    {boardW + railThick * 2.0f, railThick * 0.7f, 0.9f, 2.0f},
                    {0.0f, 0.0f, 0.0f, 0.9f + railBoost * 0.7f},
                    {frameCol.x, frameCol.y, frameCol.z, 0.05f + railFlashBoost * 0.7f}});

        if (fxLvl >= 2 && mBloomPulse > 0.20f) {
            float pf = std::min(1.0f, mBloomPulse * 0.55f);
            pushAdd({{-boardW * 0.5f - 0.35f, 0.0f, 0.6f, pf * 0.80f},
                     {0.38f + pf * 0.30f, boardH * 1.10f, 0.60f, 2.0f},
                     {0.0f, 0.0f, 0.0f, 2.6f},
                     {frameCol.x * 1.25f, frameCol.y * 1.25f, frameCol.z * 1.25f, 0.60f * pf}});
            pushAdd({{boardW * 0.5f + 0.35f, 0.0f, 0.6f, pf * 0.80f},
                     {0.38f + pf * 0.30f, boardH * 1.10f, 0.60f, 2.0f},
                     {0.0f, 0.0f, 0.0f, 2.6f},
                     {frameCol.x * 1.25f, frameCol.y * 1.25f, frameCol.z * 1.25f, 0.60f * pf}});
        }
    }

    // 2. Settled 3D Blocks + Row Clear Laser Sweep
    for (int r = 0; r < kRows; ++r) {
        if (mRowClearing[r]) {
            float prog = 1.0f - math3d::clamp(mClearingRowTimer[r] / 0.24f, 0.0f, 1.0f);
            math3d::Vec3 rowPos = CellToWorld(boardW * 0.5f - 0.5f, static_cast<float>(r), 0.35f);
            math3d::Vec3 beamCol = EvalIQPalette(prog + time * 0.3f, palA, palB, palC, palD);
            float bScale = (fxLvl == 0) ? 1.0f : (1.0f + 0.16f * static_cast<float>(fxLvl));
            pushAdd({{rowPos.x, rowPos.y, rowPos.z, 0.95f},
                     {boardW * (0.35f + 0.75f * prog), 0.72f * bScale * (1.15f - 0.5f * prog), 1.45f * bScale, 2.0f},
                     {0.0f, 0.0f, 0.0f, 2.8f + 0.2f * static_cast<float>(fxLvl)},
                     {beamCol.x * 1.4f, beamCol.y * 1.4f, beamCol.z * 1.4f, 0.75f}});
            if (fxLvl >= 2) {
                pushAdd({{rowPos.x, rowPos.y, rowPos.z + 0.55f, 0.85f},
                         {boardW * (0.20f + 0.90f * prog), 0.34f, 0.70f, 2.0f},
                         {0.0f, 0.0f, 0.0f, 3.6f},
                         {1.0f, 0.96f, 1.0f, 0.88f}});
            }
        }

        for (int c = 0; c < kCols; ++c) {
            const Cell& cell = mBoard[r][c];
            if (!cell.occupied) continue;

            math3d::Vec3 col = EvalPieceColor(cell.type, cell.hue + static_cast<float>(c) * 0.015f, time,
                                              palA, palB, palC, palD);
            math3d::Vec3 wp = CellToWorld(static_cast<float>(c), static_cast<float>(r) + cell.visualOffsetY);
            if (mRowClearing[r] && fxLvl >= 2) {
                float jAmp = 0.045f * static_cast<float>(fxLvl);
                wp.x += std::sin(time * 95.0f + static_cast<float>(c) * 1.7f) * jAmp;
                wp.y += std::cos(time * 110.0f + static_cast<float>(c) * 2.3f) * jAmp;
            }
            float pulse = mRowClearing[r] ? 1.0f : cell.flash;
            float sz = mRowClearing[r] ? (0.94f + (0.14f + 0.03f * static_cast<float>(fxLvl)) * std::sin(time * 40.0f)) : 0.92f;

            pushOpaque({{wp.x, wp.y, wp.z, 1.0f},
                        {sz, sz, 0.92f, 0.0f},
                        {0.0f, 0.0f, 0.0f, 1.1f + pulse * ((fxLvl >= 2) ? 1.6f : 1.4f)},
                        {col.x, col.y, col.z, pulse}});
        }
    }

    // 3. Active Multi-Piece Falling Blocks + Holographic Ghost Landing Previews
    for (int i = 0; i < kMaxActivePieces; ++i) {
        const ActivePiece& p = mPieces[i];
        if (!p.active) continue;

        math3d::Vec3 col = EvalPieceColor(p.type, p.hue, time, palA, palB, palC, palD);
        float targetAngle = static_cast<float>(p.targetRot) * (math3d::kPi * 0.5f);
        float spinErr = p.rotAngle - targetAngle;

        for (int k = 0; k < 4; ++k) {
            float fx = p.x + static_cast<float>(kShapes[p.type][p.targetRot][k].x);
            float fy = p.y + static_cast<float>(kShapes[p.type][p.targetRot][k].y);
            math3d::Vec3 wp = CellToWorld(fx, fy, 0.06f);
            pushOpaque({{wp.x, wp.y, wp.z, 1.0f},
                        {0.93f, 0.93f, 0.95f, 0.0f},
                        {spinErr * 0.35f, spinErr * 0.45f, spinErr * 0.25f, 1.55f},
                        {col.x, col.y, col.z, 0.22f}});

            // Holographic ghost target cell
            int gx = p.targetX + kShapes[p.type][p.targetRot][k].x;
            int gy = p.plannedLandY + kShapes[p.type][p.targetRot][k].y;
            if (gy >= 0 && gy < kRows && p.y - static_cast<float>(p.plannedLandY) > 0.6f) {
                math3d::Vec3 gp = CellToWorld(static_cast<float>(gx), static_cast<float>(gy), 0.02f);
                pushAdd({{gp.x, gp.y, gp.z, 0.52f},
                         {0.88f, 0.88f, 0.88f, 1.0f},
                         {0.0f, 0.0f, 0.0f, 1.25f},
                         {col.x, col.y, col.z, 0.1f}});
            }
        }
    }

    // 4. Tumbling 3D Crystal Shatter Shards
    for (const ShatterShard& s : mShards) {
        float tNorm = s.life / s.maxLife;
        float fade = 1.0f - tNorm * tNorm;
        float sc = s.size * (1.0f - ((fxLvl == 0) ? 0.35f : 0.30f) * tNorm);
        pushOpaque({{s.pos.x, s.pos.y, s.pos.z, fade},
                    {sc, sc * 0.72f, sc * 0.85f, 3.0f},
                    {s.rot.x, s.rot.y, s.rot.z, ((fxLvl == 0) ? 1.9f : 2.3f) * fade},
                    {s.color.x, s.color.y, s.color.z, (1.0f - tNorm) * ((fxLvl == 0) ? 0.45f : 0.68f)}});
    }

    // 5. Horizontal Expanding Shockwave Laser Bars
    for (const LaserRing& lr : mLaserRings) {
        float u = lr.age / lr.maxAge;
        float fade = (1.0f - u) * (1.0f - u);
        if (fxLvl == 0) {
            pushAdd({{0.0f, lr.worldY, 0.55f + u * 2.5f, fade * 0.85f},
                     {boardW * (1.0f + u * 0.45f), 0.16f + (1.0f - u) * 0.35f, 0.22f, 2.0f},
                     {0.0f, 0.0f, 0.0f, 2.4f},
                     {lr.color.x, lr.color.y, lr.color.z, 0.65f * (1.0f - u)}});
        } else {
            pushAdd({{0.0f, lr.worldY, 0.65f + u * 3.8f, fade * 0.95f},
                     {boardW * (1.02f + u * 0.50f), 0.22f + (1.0f - u) * 0.45f, 0.30f, 2.0f},
                     {0.0f, 0.0f, 0.0f, 3.0f},
                     {lr.color.x, lr.color.y, lr.color.z, 0.75f * (1.0f - u)}});
            if (fxLvl >= 2) {
                float dy = u * 3.6f;
                pushAdd({{0.0f, lr.worldY + dy, 0.50f + u * 3.0f, fade * 0.65f},
                         {boardW * (1.0f + u * 0.35f), 0.14f + (1.0f - u) * 0.20f, 0.22f, 2.0f},
                         {0.0f, 0.0f, 0.0f, 2.5f},
                         {lr.color.x, lr.color.y, lr.color.z, 0.42f * (1.0f - u)}});
                pushAdd({{0.0f, lr.worldY - dy, 0.50f + u * 3.0f, fade * 0.65f},
                         {boardW * (1.0f + u * 0.35f), 0.14f + (1.0f - u) * 0.20f, 0.22f, 2.0f},
                         {0.0f, 0.0f, 0.0f, 2.5f},
                         {lr.color.x, lr.color.y, lr.color.z, 0.42f * (1.0f - u)}});
            }
        }
    }
}
