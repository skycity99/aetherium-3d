#include "common.hlsli"

struct GardenEntity {
    float4 posScale;
    float4 dirPhase;
    float4 colorA;
    float4 colorB;
    float4 extra;
};

StructuredBuffer<GardenEntity> entities : register(t0);

cbuffer GardenCB : register(b0) {
    float4x4 uViewProj;
    float3 uCamPos;
    float uTime;
};

struct PSIn {
    float4 pos      : SV_Position;
    float3 normal   : TEXCOORD0;
    float2 uv       : TEXCOORD1;
    float3 worldPos : TEXCOORD2;
    float3 colA     : TEXCOORD3;
    float3 colB     : TEXCOORD4;
    float  eType    : TEXCOORD5;
    float  part     : TEXCOORD6;
    float  energy   : TEXCOORD7;
    float4 misc     : TEXCOORD8; // x=subStyle, y=alpha, z=seed, w=phase
};

void quadTriCorner(uint qTri, uint triV, out float2 q) {
    if (qTri == 0u) {
        if (triV == 0u) q = float2(0.0, 0.0);
        else if (triV == 1u) q = float2(1.0, 0.0);
        else q = float2(1.0, 1.0);
    } else {
        if (triV == 0u) q = float2(0.0, 0.0);
        else if (triV == 1u) q = float2(1.0, 1.0);
        else q = float2(0.0, 1.0);
    }
}

void getFlowerVertex(float species, float3 swayBloom, float phase, float seed, uint triId, uint triV,
                     out float3 outP, out float2 outUV, out float outPart) {
    outP = float3(0.0, 0.0, 0.0);
    outUV = float2(0.5, 0.5);
    outPart = 1.0;

    float sx = swayBloom.x;
    float bloom = clamp(swayBloom.y, 0.30, 1.15);
    float sz = swayBloom.z;

    if (triId < 6u) {
        // Curved wind-bent 3D stem (3 quad segments)
        uint seg = triId / 2u;
        float2 q; quadTriCorner(triId & 1u, triV, q);
        float v = (float(seg) + q.y) / 3.0;
        float bend = v * v;
        float w = lerp(0.056, 0.028, v);
        outP = float3(sx * bend + (q.x - 0.5) * w, v, sz * bend + (q.x - 0.5) * w * 0.5);
        outUV = float2(q.x, v);
        outPart = 0.0;
        return;
    }

    if (triId < 10u) {
        // Twin swaying stem leaves
        uint li = (triId - 6u) / 2u;
        float2 q; quadTriCorner(triId & 1u, triV, q);
        float baseV = (li == 0u) ? 0.34 : 0.54;
        float sgn = (li == 0u) ? -1.0 : 1.0;
        float bend = baseV * baseV;
        float leafLen = 0.42 * q.y;
        float leafW = sin(q.y * PI) * 0.14 * (q.x - 0.5) * 2.0;
        float flutter = sin(phase * 1.8 + float(li) * 2.1) * 0.04 * q.y;
        float3 baseP = float3(sx * bend, baseV, sz * bend);
        float ang = seed * TAU + sgn * 1.4;
        float ca = cos(ang), sa = sin(ang);
        outP = baseP + float3(ca * leafLen - sa * leafW, 0.14 * q.y + flutter, sa * leafLen + ca * leafW);
        outUV = q;
        outPart = 0.0;
        return;
    }

    // Flower head centered at bent stem tip
    float3 headC = float3(sx, 1.0, sz);
    uint fTri = triId - 10u; // 0..25 (26 tris)
    float3 pLocal = float3(0.0, 0.0, 0.0);

    if (species < 0.5) {
        // 0: Layered Rose / Peony (8 outer cupped + 5 inner upright petals)
        if (fTri < 16u) {
            uint pet = fTri / 2u;
            float2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 8.0) + seed * TAU;
            float r = (0.05 + q.y * 0.48 * bloom);
            float spread = (q.x - 0.5) * sin(q.y * PI * 0.85) * 0.38 * bloom;
            float y = q.y * 0.22 * bloom - q.y * q.y * 0.06;
            pLocal = float3(cos(th) * r - sin(th) * spread, y, sin(th) * r + cos(th) * spread);
            outUV = q;
            outPart = 1.0;
        } else {
            uint pet = (fTri - 16u) / 2u;
            float2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 5.0) + 0.4 + seed * TAU;
            float r = (0.03 + q.y * 0.25 * bloom);
            float spread = (q.x - 0.5) * sin(q.y * PI * 0.85) * 0.23 * bloom;
            float y = 0.05 + q.y * 0.25 * bloom;
            pLocal = float3(cos(th) * r - sin(th) * spread, y, sin(th) * r + cos(th) * spread);
            outUV = q;
            outPart = (q.y < 0.25) ? 2.0 : 1.0;
        }
    } else if (species < 1.5) {
        // 1: Radiating Sunflower / Daisy (10 long ray petals + 6-tri raised center disc)
        if (fTri < 20u) {
            uint pet = fTri / 2u;
            float2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 10.0) + seed * TAU;
            float r = 0.14 + q.y * 0.48 * bloom;
            float w = (q.x - 0.5) * 0.22 * sin(q.y * PI * 0.9) * bloom;
            float y = 0.05 + sin(q.y * PI * 0.5) * 0.07;
            pLocal = float3(cos(th) * r - sin(th) * w, y, sin(th) * r + cos(th) * w);
            outUV = q;
            outPart = 1.0;
        } else {
            uint seg = fTri - 20u;
            float th0 = float(seg % 6u) * (TAU / 6.0);
            float th1 = float((seg + 1u) % 6u) * (TAU / 6.0);
            float3 pts[3];
            pts[0] = float3(0.0, 0.18 * bloom, 0.0);
            pts[1] = float3(cos(th0) * 0.21 * bloom, 0.03, sin(th0) * 0.21 * bloom);
            pts[2] = float3(cos(th1) * 0.21 * bloom, 0.03, sin(th1) * 0.21 * bloom);
            pLocal = pts[triV];
            outUV = float2(0.5, 0.5);
            outPart = 2.0;
        }
    } else if (species < 2.5) {
        // 2: Sculpted Tulip / Lily Chalice (6 curved chalice petals + 2 stamen fins)
        if (fTri < 24u) {
            uint cell = fTri / 2u;
            uint pet = cell / 2u;
            uint band = cell % 2u;
            float2 q; quadTriCorner(fTri & 1u, triV, q);
            float u = (float(band) + q.y) * 0.5;
            float th = float(pet) * (TAU / 6.0) + seed * TAU;
            float r = sin(u * PI * 0.72) * 0.36 * bloom + 0.03;
            float w = (q.x - 0.5) * 0.30 * sin(u * PI * 0.85 + 0.15) * bloom;
            float y = u * 0.44 * bloom;
            pLocal = float3(cos(th) * r - sin(th) * w, y, sin(th) * r + cos(th) * w);
            outUV = float2(q.x, u);
            outPart = 1.0;
        } else {
            float2 q; quadTriCorner(fTri & 1u, triV, q);
            float ang = (fTri >= 24u) ? seed : (seed + 1.57);
            pLocal = float3(cos(ang) * (q.x - 0.5) * 0.09, q.y * 0.35 * bloom, sin(ang) * (q.x - 0.5) * 0.09);
            outUV = q;
            outPart = 2.0;
        }
    } else if (species < 3.5) {
        // 3: Cherry Blossom Cluster (3 blossoms x 5 petals + 3 glowing centers + 8 accent petals)
        float3 cOffsets[3] = {
            float3(-0.30, 0.03,  0.17),
            float3( 0.30, 0.10, -0.10),
            float3( 0.00, 0.26,  0.14)
        };
        if (fTri < 15u) {
            uint bl = fTri / 5u;
            uint pet = fTri % 5u;
            float th = float(pet) * (TAU / 5.0) + seed * TAU + float(bl) * 0.7;
            float thL = th - 0.42; float thR = th + 0.42;
            float3 pts[3];
            pts[0] = cOffsets[bl];
            pts[1] = cOffsets[bl] + float3(cos(thL) * 0.26 * bloom, 0.06, sin(thL) * 0.26 * bloom);
            pts[2] = cOffsets[bl] + float3(cos(thR) * 0.26 * bloom, 0.06, sin(thR) * 0.26 * bloom);
            pLocal = pts[triV];
            outUV = float2(float(triV) * 0.5, (triV == 0u) ? 0.0 : 1.0);
            outPart = 1.0;
        } else if (fTri < 18u) {
            uint bl = fTri - 15u;
            float th0 = float(triV) * (TAU / 3.0);
            pLocal = cOffsets[bl] + float3(cos(th0) * 0.07, 0.07, sin(th0) * 0.07);
            outUV = float2(0.5, 0.5);
            outPart = 2.0;
        } else {
            uint bl = (fTri - 18u) / 4u;
            uint pet = (fTri - 18u) % 4u;
            float3 cOff = (bl == 0u) ? float3(-0.14, -0.16, -0.22) : float3(0.24, -0.10, 0.24);
            float th = float(pet) * (TAU / 4.0) + seed * 4.0;
            float3 pts[3];
            pts[0] = cOff;
            pts[1] = cOff + float3(cos(th - 0.45) * 0.22 * bloom, 0.05, sin(th - 0.45) * 0.22 * bloom);
            pts[2] = cOff + float3(cos(th + 0.45) * 0.22 * bloom, 0.05, sin(th + 0.45) * 0.22 * bloom);
            pLocal = pts[triV];
            outUV = float2(0.5, (triV == 0u) ? 0.0 : 1.0);
            outPart = 1.0;
        }
    } else if (species < 4.5) {
        // 4: Tall Lavender / Lupine Spire (4 vertical whorls along spire)
        if (fTri < 24u) {
            uint whorl = fTri / 6u;
            uint floret = (fTri % 6u) / 2u;
            float wy = lerp(-0.34, 0.36, float(whorl) / 3.0);
            float rMax = lerp(0.24, 0.11, float(whorl) / 3.0) * bloom;
            float th = float(floret) * (TAU / 3.0) + float(whorl) * 0.9 + seed * TAU;
            float3 pts[3];
            if ((fTri & 1u) == 0u) {
                pts[0] = float3(0.0, wy, 0.0);
                pts[1] = float3(cos(th - 0.5) * rMax, wy + 0.08, sin(th - 0.5) * rMax);
                pts[2] = float3(cos(th) * rMax * 1.15, wy + 0.18, sin(th) * rMax * 1.15);
            } else {
                pts[0] = float3(0.0, wy, 0.0);
                pts[1] = float3(cos(th) * rMax * 1.15, wy + 0.18, sin(th) * rMax * 1.15);
                pts[2] = float3(cos(th + 0.5) * rMax, wy + 0.08, sin(th + 0.5) * rMax);
            }
            pLocal = pts[triV];
            outUV = float2(0.5, (triV == 0u) ? 0.0 : 1.0);
            outPart = (whorl == 3u) ? 2.0 : 1.0;
        } else {
            float2 q; quadTriCorner(fTri & 1u, triV, q);
            pLocal = float3((q.x - 0.5) * 0.09, 0.36 + q.y * 0.16, (q.x - 0.5) * 0.09);
            outUV = q;
            outPart = 2.0;
        }
    } else {
        // 5: Lotus / Orchid Star (6 wide star petals + 5 upright inner crown + 4 golden center tris)
        if (fTri < 12u) {
            uint pet = fTri / 2u;
            float2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 6.0) + seed * TAU;
            float r = q.y * 0.52 * bloom;
            float w = (q.x - 0.5) * 0.28 * sin(q.y * PI) * bloom;
            float y = sin(q.y * PI * 0.7) * 0.13 * bloom;
            pLocal = float3(cos(th) * r - sin(th) * w, y, sin(th) * r + cos(th) * w);
            outUV = q;
            outPart = 1.0;
        } else if (fTri < 22u) {
            uint pet = (fTri - 12u) / 2u;
            float2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 5.0) + 0.5 + seed * TAU;
            float r = 0.06 + q.y * 0.28 * bloom;
            float w = (q.x - 0.5) * 0.19 * sin(q.y * PI) * bloom;
            float y = 0.03 + q.y * 0.24 * bloom;
            pLocal = float3(cos(th) * r - sin(th) * w, y, sin(th) * r + cos(th) * w);
            outUV = q;
            outPart = 1.0;
        } else {
            uint seg = fTri - 22u;
            float th0 = float(seg) * (TAU / 4.0);
            float th1 = float(seg + 1u) * (TAU / 4.0);
            float3 pts[3];
            pts[0] = float3(0.0, 0.20 * bloom, 0.0);
            pts[1] = float3(cos(th0) * 0.14 * bloom, 0.05, sin(th0) * 0.14 * bloom);
            pts[2] = float3(cos(th1) * 0.14 * bloom, 0.05, sin(th1) * 0.14 * bloom);
            pLocal = pts[triV];
            outUV = float2(0.5, 0.5);
            outPart = 2.0;
        }
    }

    // Tilt flower head gently toward viewer (+Z) so blooms show lush vibrant faces
    float tiltX = 0.32 + sin(seed * TAU) * 0.18;
    float ctx = cos(tiltX), stx = sin(tiltX);
    pLocal.yz = float2(pLocal.y * ctx - pLocal.z * stx, pLocal.y * stx + pLocal.z * ctx);
    pLocal.y += pLocal.x * sx * 0.45 + pLocal.z * sz * 0.45;
    outP = headC + pLocal;
}

void getCritterVertex(float eType, float subStyle, float phase, uint triId, uint triV,
                      out float3 outP, out float2 outUV, out float outPart) {
    outP = float3(0.0, 0.0, 0.0);
    outUV = float2(0.5, 0.5);
    outPart = 0.0;

    if (eType < 6.5) {
        // Type 6: Butterfly (3 sculpted wing shapes via radial fans: 0=Swallowtail, 1=Morpho, 2=Monarch)
        if (triId < 4u) {
            float2 q; quadTriCorner(triId & 1u, triV, q);
            if (triId < 2u) {
                outP = float3((q.x - 0.5) * 0.08, (q.x - 0.5) * 0.05, lerp(0.52, -0.52, q.y));
            } else {
                float sgn = (triId == 2u) ? 1.0 : -1.0;
                float3 pts[3];
                pts[0] = float3(0.0, 0.02, 0.48);
                pts[1] = float3(sgn * 0.22, 0.20, 0.84);
                pts[2] = float3(sgn * 0.17, 0.17, 0.84);
                outP = pts[triV];
            }
            outUV = float2(0.5, 0.5);
            outPart = 0.0;
        } else {
            uint wf = triId - 4u; // 0..31 -> 16 per wing side, 8 radial fan forewing + 8 hindwing
            float sgn = (wf < 16u) ? 1.0 : -1.0;
            uint loc = wf % 16u;
            uint isHind = (loc >= 8u) ? 1u : 0u;
            uint slice = loc % 8u;
            float t0 = float(slice) / 8.0;
            float t1 = float(slice + 1u) / 8.0;
            float uRad = (triV == 0u) ? 0.0 : 1.0;
            float tSel = (triV == 2u) ? t1 : ((triV == 1u) ? t0 : (0.5 * (t0 + t1)));

            float xFlat, zFlat;
            if (isHind == 0u) {
                float a = lerp(1.18, -0.32, tSel);
                float r = (0.32 + 0.92 * pow(sin(clamp(tSel, 0.02, 0.98) * PI), 0.58))
                        * (1.0 + 0.24 * exp(-pow((tSel - 0.30) * 3.8, 2.0)))
                        * (1.0 + 0.035 * sin(tSel * PI * 6.0))
                        * ((subStyle >= 1.5) ? 1.08 : 1.0);
                xFlat = sgn * (0.04 + uRad * cos(a) * r * 1.15);
                zFlat = 0.12 + uRad * sin(a) * r * 1.05;
            } else {
                float a = lerp(-0.18, -1.52, tSel);
                float r = (0.26 + 0.72 * pow(sin(clamp(tSel, 0.02, 0.98) * PI), 0.55))
                        * (1.0 + 0.05 * sin(tSel * PI * 5.0));
                if (subStyle < 0.5) {
                    r += 0.42 * exp(-pow((tSel - 0.65) * 9.0, 2.0));
                } else if (subStyle < 1.5) {
                    r *= 1.12;
                }
                xFlat = sgn * (0.04 + uRad * cos(a) * r * 1.02);
                zFlat = -0.06 + uRad * sin(a) * r * 1.05;
            }
            float flap = sin(phase) * 0.92 + uRad * 0.16 * cos(phase);
            outP = float3(xFlat * cos(flap), abs(xFlat) * sin(flap) + uRad * 0.04, zFlat);
            outUV = float2(uRad, (isHind == 0u) ? (tSel * 0.5) : (0.5 + tSel * 0.5));
            outPart = 1.0;
        }
    } else if (eType < 7.5) {
        // Type 7: Honeybee (plump ellipsoid body tri 0..23, 4 large shimmering wings tri 24..35)
        if (triId < 24u) {
            uint seg = triId / 8u;
            uint side = (triId % 8u) / 2u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float u = (float(seg) + q.y) / 3.0;
            float r = pow(sin(clamp(u, 0.03, 0.97) * PI), 0.72) * 0.46;
            float z = lerp(0.68, -0.72, u);
            float ang = (float(side) + q.x + 0.5) * (TAU * 0.25);
            outP = float3(sin(ang) * r, cos(ang) * r, z);
            outUV = float2(u, (float(side) + q.x) * 0.25);
            outPart = 0.0;
        } else {
            uint wIdx = (triId - 24u) / 3u; // 4 wings
            uint st = (triId - 24u) % 3u;
            float sgn = (wIdx < 2u) ? 1.0 : -1.0;
            float zOff = ((wIdx & 1u) == 0u) ? 0.22 : -0.10;
            float buzz = sin(phase) * 0.88;
            float3 pts[3];
            if (st < 2u) {
                float2 q; quadTriCorner(st, triV, q);
                float x = sgn * lerp(0.10, 0.98, q.y);
                outP = float3(x * cos(buzz), 0.22 + abs(x) * sin(buzz), zOff + (q.x - 0.5) * 0.36);
            } else {
                float x = sgn * 0.98;
                pts[0] = float3(x * cos(buzz), 0.22 + abs(x) * sin(buzz), zOff - 0.18);
                pts[1] = float3(x * cos(buzz), 0.22 + abs(x) * sin(buzz), zOff + 0.18);
                pts[2] = float3((sgn * 1.24) * cos(buzz), 0.22 + 1.24 * sin(buzz), zOff);
                outP = pts[triV];
            }
            outUV = float2(0.5, 0.5);
            outPart = 2.0;
        }
    } else if (eType < 8.5) {
        // Type 8: Curved Tumbling Petal (tri 0..7)
        if (triId < 8u) {
            uint cell = triId / 2u;
            uint ix = cell % 2u;
            uint iy = cell / 2u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float u = (float(ix) + q.x) * 0.5;
            float v = (float(iy) + q.y) * 0.5;
            float w = sin(v * PI) * 0.48;
            float3 p = float3((u - 0.5) * 2.0 * w, sin(v * PI) * 0.14, (v - 0.5) * 1.15);
            p.xy = rot2mul(phase * 1.3, p.xy);
            p.yz = rot2mul(phase * 0.85, p.yz);
            outP = p;
            outUV = float2(u, v);
            outPart = 1.0;
        }
    } else if (eType < 9.5) {
        // Type 9: Drifting Maple / Willow Leaf (tri 0..11)
        if (triId < 12u) {
            float3 p = float3(0.0, 0.0, 0.0);
            if (subStyle < 0.5 && triId < 10u) {
                uint lobe = triId / 2u;
                float2 q; quadTriCorner(triId & 1u, triV, q);
                float a = (float(lobe) - 2.0) * 0.62;
                float len = (lobe == 2u) ? 0.78 : ((lobe == 1u || lobe == 3u) ? 0.62 : 0.42);
                float w = sin(q.y * PI) * 0.22 * (q.x - 0.5) * 2.0;
                p = float3(sin(a) * q.y * len + cos(a) * w, sin(q.y * PI) * 0.08, cos(a) * q.y * len - sin(a) * w - 0.25);
                outUV = q;
            } else if (triId < 8u) {
                uint cell = triId / 2u;
                float2 q; quadTriCorner(triId & 1u, triV, q);
                float u = (float(cell % 2u) + q.x) * 0.5;
                float v = (float(cell / 2u) + q.y) * 0.5;
                float w = sin(v * PI) * 0.24;
                p = float3((u - 0.5) * 2.0 * w, sin(v * PI) * 0.08, (v - 0.5) * 1.35);
                outUV = float2(u, v);
            }
            p.xy = rot2mul(phase, p.xy);
            p.xz = rot2mul(phase * 0.7, p.xz);
            outP = p;
            outPart = 1.0;
        }
    } else {
        // Type 10: Glowing Pollen Halo Ring
        uint seg = triId / 2u;
        float2 q; quadTriCorner(triId & 1u, triV, q);
        float theta = (float(seg) + q.x) * (TAU / 18.0);
        float r = lerp(0.72, 1.00, q.y);
        outP = float3(cos(theta) * r, sin(theta) * r, 0.0);
        outUV = q;
        outPart = q.y;
    }
}

PSIn VSMain(uint vid : SV_VertexID) {
    PSIn o;
    uint instId = vid / 108u;
    uint vIdx   = vid % 108u;
    uint triId  = vIdx / 3u;
    uint triV   = vIdx % 3u;

    GardenEntity e = entities[instId];
    float eType    = e.colorA.w;
    float phase    = e.dirPhase.w;
    float subStyle = e.extra.y;
    float seed     = e.extra.w;
    float scale    = e.posScale.w;

    float3 p0, p1, p2, lp;
    float2 uv0, uv1, uv2, luv;
    float part0, part1, part2, lpart;
    if (eType < 5.5) {
        getFlowerVertex(eType, e.dirPhase.xyz, phase, seed, triId, 0u, p0, uv0, part0);
        getFlowerVertex(eType, e.dirPhase.xyz, phase, seed, triId, 1u, p1, uv1, part1);
        getFlowerVertex(eType, e.dirPhase.xyz, phase, seed, triId, 2u, p2, uv2, part2);
    } else {
        getCritterVertex(eType, subStyle, phase, triId, 0u, p0, uv0, part0);
        getCritterVertex(eType, subStyle, phase, triId, 1u, p1, uv1, part1);
        getCritterVertex(eType, subStyle, phase, triId, 2u, p2, uv2, part2);
    }

    if (triV == 0u)      { lp = p0; luv = uv0; lpart = part0; }
    else if (triV == 1u) { lp = p1; luv = uv1; lpart = part1; }
    else                 { lp = p2; luv = uv2; lpart = part2; }

    float3 localN = normalize(cross(p1 - p0, p2 - p0) + float3(1e-6, 1e-6, 1e-6));
    float3 worldP;
    float3 worldN;
    if (eType < 5.5 || eType >= 7.5 && eType < 9.5) {
        worldP = e.posScale.xyz + lp * scale;
        worldN = localN;
    } else if (eType >= 9.5) {
        float3 toCam = normalize(uCamPos - e.posScale.xyz);
        float3 right = normalize(cross(float3(0.0, 1.0, 0.0), toCam) + float3(1e-5, 0.0, 0.0));
        float3 up = cross(toCam, right);
        worldP = e.posScale.xyz + (right * lp.x + up * lp.y) * scale;
        worldN = toCam;
    } else {
        float3 fwd = normalize(e.dirPhase.xyz + float3(0.0, 0.0, 1e-5));
        float3 upRef = (abs(fwd.y) > 0.94) ? float3(1.0, 0.0, 0.0) : float3(0.0, 1.0, 0.0);
        float3 right = normalize(cross(upRef, fwd));
        float3 up = cross(fwd, right);
        float cr = cos(e.extra.x), sr = sin(e.extra.x);
        float3 rRoll = right * cr + up * sr;
        float3 uRoll = -right * sr + up * cr;
        worldP = e.posScale.xyz + (rRoll * lp.x + uRoll * lp.y + fwd * lp.z) * scale;
        worldN = normalize(rRoll * localN.x + uRoll * localN.y + fwd * localN.z);
    }

    o.pos = mul(uViewProj, float4(worldP, 1.0));
    o.normal = worldN;
    o.uv = luv;
    o.worldPos = worldP;
    o.colA = e.colorA.rgb;
    o.colB = e.colorB.rgb;
    o.eType = eType;
    o.part = lpart;
    o.energy = e.colorB.w;
    o.misc = float4(subStyle, e.extra.z, seed, phase);
    return o;
}

float4 PSMain(PSIn i) : SV_Target {
    float3 V = normalize(uCamPos - i.worldPos);
    float3 N = normalize(i.normal);
    float ndotv = abs(dot(N, V));
    float fresnel = pow(saturate(1.0 - ndotv), 2.2);
    float3 L = normalize(float3(0.45, 0.90, 0.35));
    float diff = 0.52 + 0.48 * saturate(abs(dot(N, L)));

    if (i.eType < 5.5) {
        if (i.part < 0.5) {
            // Vivid green flower stems & leaves
            float3 stem = lerp(float3(0.05, 0.42, 0.12), float3(0.18, 0.88, 0.24), i.uv.y * 0.75 + 0.2);
            return float4(sanitizeColor(stem * diff * i.energy), 1.0);
        }
        if (i.part > 1.5) {
            // Luminous flower center / stamen
            float3 ctr = i.colB * (0.95 + fresnel * 0.75) * i.energy;
            return float4(sanitizeColor(ctr), 1.0);
        }
        float edgeShade = smoothstep(0.0, 0.18, min(i.uv.x, 1.0 - i.uv.x));
        float3 pCol = lerp(i.colB, i.colA, smoothstep(0.10, 0.75, i.uv.y)) * (0.78 + 0.22 * edgeShade);
        pCol = pCol * (0.65 + 0.55 * diff) + i.colB * fresnel * 0.48;
        return float4(sanitizeColor(pCol * i.energy), 1.0);
    }

    if (i.eType < 6.5) {
        // Iridescent Butterfly with veins, pearled black outer border & luminous eyespots
        if (i.part < 0.5) {
            return float4(float3(0.06, 0.04, 0.08), 1.0);
        }
        float u = i.uv.x;
        float v = i.uv.y;
        float border = smoothstep(0.96, 0.76, u);
        float pearls = smoothstep(0.65, 0.92, sin(v * 56.0))
                     * smoothstep(0.78, 0.86, u) * smoothstep(0.95, 0.87, u);
        float veins = pow(abs(sin(v * 34.0)), 14.0) * smoothstep(0.10, 0.65, u);
        float spot = exp(-dot(i.uv - float2(0.58, 0.22), i.uv - float2(0.58, 0.22)) * 42.0)
                   + exp(-dot(i.uv - float2(0.56, 0.74), i.uv - float2(0.56, 0.74)) * 48.0);
        float3 wing = lerp(i.colA, i.colB, v * 0.65 + spot * 0.95);
        wing = wing * (0.72 + 0.50 * diff + fresnel * 0.85) * (0.06 + 0.94 * border);
        wing = lerp(wing, float3(0.03, 0.02, 0.05), veins * 0.55 * border);
        wing += float3(1.05, 1.00, 0.92) * pearls * 0.85;
        return float4(sanitizeColor(wing * i.energy), 1.0);
    }

    if (i.eType < 7.5) {
        // Crisp high-contrast golden-yellow & jet-black honeybee + icy shimmering wings
        if (i.part > 1.5) {
            float3 wCol = float3(0.96, 1.08, 1.25) * (0.65 + fresnel * 0.90);
            return float4(sanitizeColor(wCol), 0.80);
        }
        float u = i.uv.x;
        float3 bCol;
        if (u < 0.16 || u > 0.90) {
            bCol = float3(0.02, 0.02, 0.03);
        } else if (u < 0.34) {
            bCol = float3(1.12, 0.84, 0.04);
        } else {
            float band = step(0.45, frac(u * 4.8));
            bCol = lerp(float3(0.02, 0.02, 0.03), float3(1.18, 0.92, 0.02), band);
        }
        bCol = bCol * (0.62 + 0.60 * diff + fresnel * 0.32);
        return float4(sanitizeColor(bCol * i.energy), 1.0);
    }

    if (i.eType < 9.5) {
        // Falling Petals & Drifting Leaves with midrib vein
        float vein = exp(-abs(i.uv.x - 0.5) * 10.0) * 0.35;
        float3 col = lerp(i.colA, i.colB, i.uv.y * 0.5 + vein) * (0.68 + 0.48 * diff + fresnel * 0.45);
        return float4(sanitizeColor(col * i.energy), i.misc.y);
    }

    // Pollen Halo Ring
    float ringProfile = sin(i.uv.y * PI);
    float3 rCol = lerp(i.colA, i.colB, i.uv.y) * ringProfile * i.energy;
    return float4(sanitizeColor(rCol), saturate(ringProfile * i.misc.y));
}
