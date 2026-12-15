#include "common.hlsli"

struct AquariumEntity {
    float4 posScale;
    float4 dirPhase;
    float4 colorA;
    float4 colorB;
    float4 extra;
};

StructuredBuffer<AquariumEntity> entities : register(t0);

cbuffer AquariumCB : register(b0) {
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
    // qTri = 0 or 1, triV = 0..2 -> (0,0), (1,0), (1,1) / (0,0), (1,1), (0,1)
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

void getEntityVertex(float eType, float subStyle, float phase, float seed, uint triId, uint triV,
                     out float3 outP, out float2 outUV, out float outPart) {
    outP = float3(0.0, 0.0, 0.0);
    outUV = float2(0.5, 0.5);
    outPart = 0.0;

    if (eType < 2.5) {
        // Types 0 (Small Neon), 1 (Tropical Angel), 2 (Cyber Shark)
        if (triId < 24u) {
            uint seg = triId / 8u;         // 0..2 along Z
            uint side = (triId % 8u) / 2u; // 0..3 around perimeter
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float u = float(seg) + q.y;
            float ringT = u / 3.0;
            float zArr[4]; float rxArr[4]; float ryArr[4];
            if (eType < 0.5) {
                zArr[0] = 1.00; zArr[1] = 0.35; zArr[2] = -0.35; zArr[3] = -0.95;
                rxArr[0] = 0.02; rxArr[1] = 0.25; rxArr[2] = 0.18; rxArr[3] = 0.04;
                ryArr[0] = 0.02; ryArr[1] = 0.36; ryArr[2] = 0.26; ryArr[3] = 0.06;
            } else if (eType < 1.5) {
                zArr[0] = 0.95; zArr[1] = 0.25; zArr[2] = -0.35; zArr[3] = -0.90;
                rxArr[0] = 0.02; rxArr[1] = 0.17; rxArr[2] = 0.14; rxArr[3] = 0.04;
                ryArr[0] = 0.02; ryArr[1] = 0.65; ryArr[2] = 0.54; ryArr[3] = 0.09;
            } else {
                zArr[0] = 1.22; zArr[1] = 0.42; zArr[2] = -0.32; zArr[3] = -1.08;
                rxArr[0] = 0.02; rxArr[1] = 0.31; rxArr[2] = 0.22; rxArr[3] = 0.05;
                ryArr[0] = 0.02; ryArr[1] = 0.34; ryArr[2] = 0.24; ryArr[3] = 0.07;
            }
            int i0 = clamp(int(floor(u)), 0, 2);
            float f = saturate(u - float(i0));
            float zPos = lerp(zArr[i0], zArr[i0 + 1], f);
            float rx = lerp(rxArr[i0], rxArr[i0 + 1], f);
            float ry = lerp(ryArr[i0], ryArr[i0 + 1], f);
            float ang = (float(side) + q.x) * (TAU * 0.25);
            outP = float3(sin(ang) * rx, cos(ang) * ry, zPos);
            outUV = float2(ringT, (float(side) + q.x) * 0.25);
            outPart = 0.0;
        } else if (triId < 28u) {
            // Forked Tail Fin (triId 24..27)
            uint lobe = (triId - 24u) / 2u; // 0=upper, 1=lower
            uint st = (triId - 24u) & 1u;
            float sgn = (lobe == 0u) ? 1.0 : -1.0;
            float tailBack = (eType > 1.5) ? -1.78 : -1.48;
            float tailH = (eType > 1.5) ? 0.68 : ((eType > 0.5) ? 0.56 : 0.44);
            float3 pts[3];
            if (st == 0u) {
                pts[0] = float3(0.0, 0.0, -0.92);
                pts[1] = float3(0.0, sgn * tailH, tailBack);
                pts[2] = float3(0.0, sgn * 0.14, tailBack * 0.80);
            } else {
                pts[0] = float3(0.0, 0.0, -0.92);
                pts[1] = float3(0.0, sgn * 0.14, tailBack * 0.80);
                pts[2] = float3(0.0, 0.0, -1.16);
            }
            outP = pts[triV];
            outUV = float2(float(triV) * 0.5, 1.0);
            outPart = 1.0;
        } else if (triId < 30u) {
            // Dorsal Fin
            float dorsalH = (eType > 1.5) ? 0.82 : ((eType > 0.5) ? 0.78 : 0.52);
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float z = lerp(0.28, -0.36, q.x);
            float yBase = (eType > 0.5 && eType < 1.5) ? 0.46 : 0.24;
            float y = lerp(yBase, dorsalH, q.y) - q.x * q.y * 0.18;
            outP = float3(0.0, y, z);
            outUV = q;
            outPart = 1.0;
        } else if (triId < 34u) {
            // Left & Right Pectoral Fins
            uint side = (triId - 30u) / 2u;
            float sgn = (side == 0u) ? 1.0 : -1.0;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float span = (eType > 1.5) ? 0.88 : 0.64;
            outP = float3(sgn * lerp(0.14, span, q.y), -0.10 - q.y * 0.16, lerp(0.26, -0.22, q.x) - q.y * 0.25);
            outUV = q;
            outPart = 1.0;
        } else {
            // Ventral Stabilizer Fin
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float yBot = (eType > 0.5 && eType < 1.5) ? -0.50 : -0.22;
            outP = float3(0.0, lerp(yBot, yBot - 0.34, q.y), lerp(-0.10, -0.55, q.x));
            outUV = q;
            outPart = 1.0;
        }

        // Smooth S-curve spine swimming animation
        float bendAmp = (eType > 1.5) ? 0.14 : 0.17;
        float zWeight = smoothstep(0.95, -1.35, outP.z);
        outP.x += sin(phase - outP.z * 2.65) * bendAmp * (0.18 + 1.45 * zWeight);
    } else if (eType < 3.5) {
        // Type 3: Neon Manta Ray (wide gliding wings + whip tail + cephalic horns)
        if (triId < 24u) {
            uint cell = triId / 2u; // 4 x 3 grid
            uint ix = cell % 4u;
            uint iz = cell / 4u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float xVals[5] = { -1.68, -0.58, 0.0, 0.58, 1.68 };
            float zVals[4] = {  0.88,  0.18, -0.45, -0.92 };
            int jx = clamp(int(ix), 0, 3);
            int jz = clamp(int(iz), 0, 2);
            float wx = lerp(xVals[jx], xVals[jx + 1], q.x);
            float wz = lerp(zVals[jz], zVals[jz + 1], q.y);
            float ax = abs(wx);
            // Sweep diamond manta silhouette
            wz *= lerp(1.0, 0.32, saturate(ax / 1.68));
            wz -= saturate(ax / 1.68) * 0.45;
            float dome = exp(-ax * ax * 3.5) * exp(-wz * wz * 1.8) * 0.22;
            outP = float3(wx, dome, wz);
            outUV = float2(saturate(ax / 1.68), (wz + 1.0) * 0.5);
            outPart = (ax > 0.72) ? 1.0 : 0.0;
        } else if (triId < 30u) {
            // Long whip tail (triId 24..29)
            uint seg = (triId - 24u) / 2u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float u = (float(seg) + q.y) / 3.0;
            float w = lerp(0.09, 0.01, u);
            outP = float3((q.x - 0.5) * 2.0 * w, 0.02, lerp(-0.82, -2.45, u));
            outUV = float2(q.x, u);
            outPart = 1.0;
        } else {
            // Cephalic horns + central spine highlight
            uint hi = (triId - 30u) / 2u;
            float sgn = (hi == 0u) ? 1.0 : ((hi == 1u) ? -1.0 : 0.0);
            float2 q; quadTriCorner(triId & 1u, triV, q);
            if (sgn != 0.0) {
                outP = float3(sgn * (0.24 + q.y * 0.08 + (q.x - 0.5) * 0.08), 0.03, lerp(0.80, 1.18, q.y));
            } else {
                outP = float3((q.x - 0.5) * 0.14, 0.23, lerp(0.55, -0.75, q.y));
            }
            outUV = q;
            outPart = 1.0;
        }
        float ax = abs(outP.x);
        outP.y += sin(phase - ax * 1.45 - outP.z * 0.5) * ax * 0.38;
    } else if (eType < 4.5) {
        // Type 4: Bioluminescent Jellyfish (pulsing bell + 6 swaying tentacles)
        float pulse = sin(phase);
        float bellR = 1.0 - 0.22 * pulse;
        float bellH = 1.0 + 0.18 * pulse;
        if (triId < 24u) {
            uint cell = triId / 2u; // 6 sectors x 2 lat bands
            uint sec = cell % 6u;
            uint lat = cell / 6u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float theta = (float(sec) + q.x) * (TAU / 6.0);
            float phi = (float(lat) + q.y) * (PI * 0.5 / 2.0); // 0 top .. PI/2 rim
            float r = sin(phi) * 0.85 * bellR;
            float y = cos(phi) * 0.72 * bellH;
            outP = float3(cos(theta) * r, y, sin(theta) * r);
            outUV = float2((float(sec) + q.x) / 6.0, phi / (PI * 0.5));
            outPart = 0.0;
        } else {
            // 6 Flowing Tentacle Ribbons (triId 24..35)
            uint tIdx = (triId - 24u) / 2u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float theta = float(tIdx) * (TAU / 6.0);
            float baseR = 0.48 * bellR;
            float s = q.y; // 0 top -> 1 bottom tip
            float waveX = sin(phase - s * 3.4 + float(tIdx) * 1.1) * (0.28 * s);
            float waveZ = cos(phase * 0.85 - s * 3.0 + float(tIdx)) * (0.24 * s);
            float w = lerp(0.09, 0.015, s);
            outP = float3(cos(theta) * baseR + waveX + (q.x - 0.5) * w,
                          lerp(0.05, -2.55, s),
                          sin(theta) * baseR + waveZ);
            outUV = float2(q.x, s);
            outPart = 1.0;
        }
    } else if (eType < 5.5) {
        // Type 5: Waving Neon Seabed Kelp Cluster (3 crossing fronds x 6 vertical segments)
        uint cell = triId / 2u; // 18 quads -> 3 fronds x 6 segs
        uint frond = cell / 6u;
        uint seg = cell % 6u;
        float2 q; quadTriCorner(triId & 1u, triV, q);
        float v = (float(seg) + q.y) / 6.0;
        float angle = float(frond) * (TAU / 3.0) + seed * 4.0;
        float w = 0.16 * (1.0 - v * 0.78) * (0.75 + 0.25 * sin(v * 18.0));
        float sway = sin(phase + v * 3.6 + float(frond) * 1.4) * (0.35 * v * v);
        float3 local = float3((q.x - 0.5) * 2.0 * w + sway, v, 0.0);
        local.xz = rot2mul(angle, local.xz);
        outP = local;
        outUV = float2(q.x, v);
        outPart = v;
    } else if (eType < 6.5) {
        // Type 6: SubStyle 0=Bubble, 1=FoodOrb, 2=Bite Shockwave Ring
        if (subStyle < 1.5) {
            uint cell = triId / 2u; // 6 lon x 3 lat sphere
            uint lon = cell % 6u;
            uint lat = cell / 6u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float theta = (float(lon) + q.x) * (TAU / 6.0);
            float phi = (float(lat) + q.y) * (PI / 3.0);
            outP = float3(sin(phi) * cos(theta), cos(phi), sin(phi) * sin(theta));
            outUV = float2((float(lon) + q.x) / 6.0, (float(lat) + q.y) / 3.0);
            outPart = 0.0;
        } else {
            uint seg = triId / 2u; // 18-segment glowing ring
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float theta = (float(seg) + q.x) * (TAU / 18.0);
            float r = lerp(0.76, 1.00, q.y);
            outP = float3(cos(theta) * r, sin(theta) * r, 0.0);
            outUV = q;
            outPart = q.y;
        }
    } else if (eType < 7.5) {
        // Type 7: Deep-Sea Bioluminescent Anglerfish (燈籠魚)
        float sway = sin(phase * 1.4 + seed * 6.0) * 0.14;
        if (triId < 16u) {
            uint seg = triId / 8u;
            uint side = (triId % 8u) / 2u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float u = float(seg) + q.y;
            float zArr[3]  = { 0.88, 0.22, -0.88 };
            float rxArr[3] = { 0.34, 0.48,  0.07 };
            float ryArr[3] = { 0.36, 0.46,  0.08 };
            int i0 = clamp(int(floor(u)), 0, 1);
            float f = saturate(u - float(i0));
            float zPos = lerp(zArr[i0], zArr[i0 + 1], f);
            float rx = lerp(rxArr[i0], rxArr[i0 + 1], f);
            float ry = lerp(ryArr[i0], ryArr[i0 + 1], f);
            float ang = (float(side) + q.x) * (TAU * 0.25);
            outP = float3(sin(ang) * rx, cos(ang) * ry, zPos);
            outUV = float2(u * 0.5, (float(side) + q.x) * 0.25);
            outPart = 0.0;
        } else if (triId < 20u) {
            float2 q; quadTriCorner(triId & 1u, triV, q);
            if (triId < 18u) {
                outP = float3(0.0, (q.y - 0.5) * 0.88 * (0.2 + 0.8 * q.x), lerp(-0.82, -1.52, q.x));
            } else {
                outP = float3(0.0, lerp(0.32, 0.72, q.y), lerp(0.20, -0.45, q.x));
            }
            outUV = q;
            outPart = 1.0;
        } else if (triId < 24u) {
            float2 q; quadTriCorner(triId & 1u, triV, q);
            uint si = (triId - 20u) / 2u;
            if (si == 0u) {
                outP = float3(lerp(0.28, 0.76, q.y), -0.10 - q.y * 0.14, lerp(0.24, -0.20, q.x));
            } else {
                outP = float3(lerp(-0.28, -0.76, q.y), -0.10 - q.y * 0.14, lerp(0.24, -0.20, q.x));
            }
            outUV = q;
            outPart = 1.0;
        } else if (triId < 30u) {
            // Arching fishing rod (illicium)
            uint seg = (triId - 24u) / 2u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float t0 = float(seg) / 3.0;
            float t1 = float(seg + 1u) / 3.0;
            float ts = lerp(t0, t1, q.y);
            float sx = sway * ts;
            float sy = 0.36 + sin(ts * PI * 0.85) * 0.42;
            float sz = lerp(0.45, 1.38, ts);
            outP = float3(sx + (q.x - 0.5) * 0.06, sy, sz);
            outUV = float2(q.x, ts);
            outPart = 1.0;
        } else {
            // Luminous pulsing lantern orb (triId 30..35)
            float2 q; quadTriCorner(triId & 1u, triV, q);
            uint face = (triId - 30u) / 2u;
            float th = (float(face) + q.x) * (TAU / 3.0);
            float ph = (q.y) * PI;
            float rad = 0.19 * (0.9 + 0.25 * sin(phase * 2.5));
            outP = float3(sway + sin(ph) * cos(th) * rad, 0.36 + cos(ph) * rad, 1.38 + sin(ph) * sin(th) * rad);
            outUV = float2(0.5, 0.5);
            outPart = 2.0;
        }
        float zWeight = smoothstep(0.65, -1.25, outP.z);
        outP.x += sin(phase - outP.z * 2.2) * 0.12 * zWeight;
    } else if (eType < 8.5) {
        // Type 8: Bioluminescent 5-Arm Starfish (海星)
        if (triId < 30u) {
            uint arm = triId / 6u;
            uint sub = triId % 6u;
            float th = float(arm) * (TAU / 5.0);
            float thL = th - TAU / 10.0;
            float thR = th + TAU / 10.0;
            float tipLift = 0.05 + 0.07 * sin(phase + float(arm) * 1.3);
            float3 hub   = float3(0.0, 0.26, 0.0);
            float3 mid   = float3(cos(th) * 0.52, 0.18, sin(th) * 0.52);
            float3 valL  = float3(cos(thL) * 0.34, 0.06, sin(thL) * 0.34);
            float3 valR  = float3(cos(thR) * 0.34, 0.06, sin(thR) * 0.34);
            float3 tip   = float3(cos(th) * 1.12, tipLift, sin(th) * 1.12);
            float3 pts[3];
            if (sub == 0u)      { pts[0] = hub;  pts[1] = valL; pts[2] = mid; }
            else if (sub == 1u) { pts[0] = hub;  pts[1] = mid;  pts[2] = valR; }
            else if (sub == 2u) { pts[0] = mid;  pts[1] = valL; pts[2] = tip; }
            else if (sub == 3u) { pts[0] = mid;  pts[1] = tip;  pts[2] = valR; }
            else if (sub == 4u) { pts[0] = valL; pts[1] = float3(valL.x, 0.0, valL.z); pts[2] = tip; }
            else                { pts[0] = tip;  pts[1] = float3(valR.x, 0.0, valR.z); pts[2] = valR; }
            outP = pts[triV];
            outUV = float2((outP.x + 1.2) * 0.4, (outP.z + 1.2) * 0.4);
            outPart = (sub < 2u) ? 1.0 : 0.0;
        } else {
            uint seg = triId - 30u;
            float th0 = float(seg % 5u) * (TAU / 5.0);
            float th1 = float((seg + 1u) % 5u) * (TAU / 5.0);
            float3 pts[3];
            pts[0] = float3(0.0, 0.30, 0.0);
            pts[1] = float3(cos(th0) * 0.34, 0.20, sin(th0) * 0.34);
            pts[2] = float3(cos(th1) * 0.34, 0.20, sin(th1) * 0.34);
            outP = pts[triV];
            outUV = float2(0.5, 0.5);
            outPart = 1.0;
        }
    } else {
        // Type 9: Bioluminescent Cyber Octopus (霓虹章魚: pulsing mantle + 8 tentacles)
        float jetPulse = sin(phase * 1.3);
        float mR = 0.56 * (1.0 - 0.16 * jetPulse);
        float mH = 0.72 * (1.0 + 0.14 * jetPulse);
        if (triId < 12u) {
            uint cell = triId / 2u;
            uint sec = cell % 6u;
            uint lat = cell / 6u;
            float2 q; quadTriCorner(triId & 1u, triV, q);
            float th = (float(sec) + q.x) * (TAU / 6.0);
            float ph = (float(lat) + q.y) * (PI * 0.38);
            float r = sin(ph) * mR + (lat == 1u ? 0.05 : 0.0);
            float y = 0.12 + cos(ph) * mH;
            outP = float3(cos(th) * r, y, sin(th) * r);
            outUV = float2((float(sec) + q.x) / 6.0, (float(lat) + q.y) * 0.5);
            outPart = 0.0;
        } else {
            uint tIdx = (triId - 12u) / 3u; // 8 tentacles
            uint st = (triId - 12u) % 3u;
            float th = float(tIdx) * (TAU / 8.0);
            float w1 = sin(phase * 1.7 - 1.2 + float(tIdx) * 0.85) * 0.28;
            float w2 = sin(phase * 1.7 - 2.6 + float(tIdx) * 0.85) * 0.42;
            float3 dir = float3(cos(th), 0.0, sin(th));
            float3 perp = float3(-sin(th), 0.0, cos(th));
            float3 pBase = dir * (mR * 0.72) + float3(0.0, -0.08, 0.0);
            float3 pMid  = dir * (0.84 + 0.12 * cos(phase + float(tIdx))) + perp * w1 + float3(0.0, -0.78, 0.0);
            float3 pTip  = dir * (1.36 + 0.18 * sin(phase * 1.2 + float(tIdx))) + perp * w2 + float3(0.0, -1.52, 0.0);
            float3 pts[3];
            float uvs[3];
            if (st == 0u) {
                pts[0] = pBase - perp * 0.09; pts[1] = pBase + perp * 0.09; pts[2] = pMid + perp * 0.06;
                uvs[0] = 0.0; uvs[1] = 0.0; uvs[2] = 0.5;
            } else if (st == 1u) {
                pts[0] = pBase - perp * 0.09; pts[1] = pMid + perp * 0.06; pts[2] = pMid - perp * 0.06;
                uvs[0] = 0.0; uvs[1] = 0.5; uvs[2] = 0.5;
            } else {
                pts[0] = pMid - perp * 0.06; pts[1] = pMid + perp * 0.06; pts[2] = pTip;
                uvs[0] = 0.5; uvs[1] = 0.5; uvs[2] = 1.0;
            }
            outP = pts[triV];
            outUV = float2(0.5, uvs[triV]);
            outPart = 1.0;
        }
    }
}

PSIn VSMain(uint vid : SV_VertexID) {
    PSIn o;
    uint instId = vid / 108u;
    uint vIdx   = vid % 108u;
    uint triId  = vIdx / 3u;
    uint triV   = vIdx % 3u;

    AquariumEntity e = entities[instId];
    float eType    = e.colorA.w;
    float phase    = e.dirPhase.w;
    float subStyle = e.extra.y;
    float seed     = e.extra.w;
    float scale    = e.posScale.w;

    float3 p0, p1, p2, lp;
    float2 uv0, uv1, uv2, luv;
    float part0, part1, part2, lpart;
    getEntityVertex(eType, subStyle, phase, seed, triId, 0u, p0, uv0, part0);
    getEntityVertex(eType, subStyle, phase, seed, triId, 1u, p1, uv1, part1);
    getEntityVertex(eType, subStyle, phase, seed, triId, 2u, p2, uv2, part2);

    if (triV == 0u)      { lp = p0; luv = uv0; lpart = part0; }
    else if (triV == 1u) { lp = p1; luv = uv1; lpart = part1; }
    else                 { lp = p2; luv = uv2; lpart = part2; }

    float3 localN = normalize(cross(p1 - p0, p2 - p0) + float3(1e-6, 1e-6, 1e-6));
    if (eType >= 5.5 && subStyle < 1.5) {
        localN = normalize(lp + float3(1e-6, 1e-6, 1e-6));
    }

    // Build orthonormal entity basis
    float3 worldP;
    float3 worldN;
    if (eType >= 3.5 && eType < 5.5) {
        // Upright entities (Jellyfish & Kelp)
        worldP = e.posScale.xyz + lp * scale;
        worldN = localN;
    } else if (eType >= 5.5 && eType < 6.5 && subStyle >= 1.5) {
        // Camera-facing Bite Shockwave Ring
        float3 toCam = normalize(uCamPos - e.posScale.xyz);
        float3 right = normalize(cross(float3(0.0, 1.0, 0.0), toCam) + float3(1e-5, 0.0, 0.0));
        float3 up = cross(toCam, right);
        worldP = e.posScale.xyz + (right * lp.x + up * lp.y) * scale;
        worldN = toCam;
    } else if (eType >= 7.5 && eType < 8.5) {
        // Seabed Starfish aligned to surface normal + random yaw
        float3 up = normalize(e.dirPhase.xyz);
        float3 ref = (abs(up.x) > 0.9) ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0);
        float3 right = normalize(cross(up, ref));
        float3 fwd = cross(right, up);
        float cy = cos(e.extra.x), sy = sin(e.extra.x);
        float3 rY = right * cy + fwd * sy;
        float3 fY = -right * sy + fwd * cy;
        worldP = e.posScale.xyz + (rY * lp.x + up * lp.y + fY * lp.z) * scale;
        worldN = normalize(rY * localN.x + up * localN.y + fY * localN.z);
    } else if (eType >= 8.5) {
        // Octopus upright with subtle swim lean
        float3 fwd = normalize(float3(e.dirPhase.x, 0.0, e.dirPhase.z) + float3(0.0, 0.0, 1e-4));
        float3 up = normalize(float3(0.0, 1.0, 0.0) + fwd * 0.25);
        float3 right = normalize(cross(up, fwd));
        fwd = cross(right, up);
        worldP = e.posScale.xyz + (right * lp.x + up * lp.y + fwd * lp.z) * scale;
        worldN = normalize(right * localN.x + up * localN.y + fwd * localN.z);
    } else {
        float3 fwd = normalize(e.dirPhase.xyz + float3(0.0, 0.0, 1e-5));
        float3 upRef = (abs(fwd.y) > 0.94) ? float3(1.0, 0.0, 0.0) : float3(0.0, 1.0, 0.0);
        float3 right = normalize(cross(upRef, fwd));
        float3 up = cross(fwd, right);
        // Apply roll banking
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
    float3 L = normalize(float3(0.25, 0.95, 0.45));
    float diff = 0.45 + 0.55 * saturate(abs(dot(N, L)));

    if (i.eType < 3.5) {
        // Articulated Neon Fish / Tropical Fish / Cyber Shark / Manta Ray
        float stripe = 0.5 + 0.5 * sin(i.uv.x * 18.0 + i.uv.y * 12.0 - i.misc.w * 0.5);
        float circuit = step(0.76, frac(i.uv.x * 7.5)) * 0.55;
        float3 bodyCol = lerp(i.colA, i.colB, stripe * 0.55 + i.part * 0.72);
        bodyCol = bodyCol * (0.48 + 0.65 * diff) + i.colB * (fresnel * 1.25 + circuit * 0.65);

        // Luminous eye near head
        float eyeDist = length((i.uv - float2(0.16, 0.25)) * float2(3.5, 1.0));
        if (i.part < 0.5 && eyeDist < 0.28) {
            bodyCol += float3(1.15, 1.25, 1.35) * (1.0 - eyeDist / 0.28);
        }
        float alpha = (i.part > 0.5) ? 0.78 : 1.0;
        return float4(sanitizeColor(bodyCol * i.energy), alpha);
    }

    if (i.eType < 4.5) {
        // Translucent Bioluminescent Jellyfish
        float vein = pow(0.5 + 0.5 * cos(i.uv.x * TAU * 6.0), 4.0);
        float rim = fresnel * 1.45 + 0.22;
        float tentFade = (i.part > 0.5) ? (1.0 - i.uv.y * 0.72) : (0.55 + 0.45 * vein);
        float3 jCol = lerp(i.colA, i.colB, i.part * 0.5 + fresnel * 0.5) * (rim + 0.55 * vein) * tentFade * i.energy;
        float alpha = saturate((0.28 + fresnel * 0.68) * tentFade) * i.misc.y;
        return float4(sanitizeColor(jCol), alpha);
    }

    if (i.eType < 5.5) {
        // Waving Neon Seabed Kelp
        float tip = i.uv.y;
        float edge = exp(-abs(i.uv.x - 0.5) * 3.0);
        float3 kCol = lerp(i.colA * 0.35, i.colB * 1.15, tip * 0.85) * (0.55 + 0.65 * edge + fresnel * 0.45);
        return float4(sanitizeColor(kCol * i.energy), 1.0);
    }

    if (i.eType >= 6.5 && i.eType < 7.5) {
        // Deep-Sea Anglerfish
        if (i.part > 1.5) {
            float glowPulse = 1.2 + 0.55 * sin(i.misc.w * 2.5);
            float3 lure = lerp(i.colB, float3(0.25, 1.45, 1.55), fresnel * 0.5) * (1.4 + fresnel) * glowPulse;
            return float4(sanitizeColor(lure * i.energy), 1.0);
        }
        float spots = pow(max(0.0, sin(i.uv.x * 22.0) * cos(i.uv.y * 16.0)), 6.0);
        float3 bodyCol = lerp(i.colA, i.colB, i.part * 0.6 + spots * 0.55);
        bodyCol = bodyCol * (0.42 + 0.68 * diff) + i.colB * (fresnel * 1.15 + spots * 0.65);
        float eyeDist = length((i.uv - float2(0.18, 0.24)) * float2(3.2, 1.0));
        if (i.part < 0.5 && eyeDist < 0.25) {
            bodyCol += float3(1.25, 1.45, 0.35) * (1.0 - eyeDist / 0.25);
        }
        return float4(sanitizeColor(bodyCol * i.energy), 1.0);
    }

    if (i.eType >= 7.5 && i.eType < 8.5) {
        // Bioluminescent Starfish
        float dots = pow(max(0.0, 0.5 + 0.5 * sin(i.uv.x * 28.0) * sin(i.uv.y * 28.0)), 6.0);
        float3 sCol = lerp(i.colA, i.colB, i.part * 0.65 + dots * 0.5) * (0.50 + 0.65 * diff + fresnel * 0.95);
        sCol += i.colB * dots * 0.55;
        return float4(sanitizeColor(sCol * i.energy), 1.0);
    }

    if (i.eType >= 8.5) {
        // Bioluminescent Cyber Octopus
        float wave = 0.5 + 0.5 * sin(i.uv.y * 12.0 - i.misc.w * 2.4);
        float suckers = (i.part > 0.5) ? pow(max(0.0, 0.5 + 0.5 * sin(i.uv.y * 42.0)), 8.0) * 0.65 : 0.0;
        float3 oCol = lerp(i.colA, i.colB, wave * 0.55 + i.part * 0.35);
        oCol = oCol * (0.48 + 0.65 * diff) + i.colB * (fresnel * 1.25 + suckers);
        float eyeD = length(i.uv - float2(0.25, 0.72));
        if (i.part < 0.5 && eyeD < 0.14) {
            oCol += float3(1.30, 1.45, 0.55) * (1.0 - eyeD / 0.14);
        }
        return float4(sanitizeColor(oCol * i.energy), 1.0);
    }

    // Type 6: Bubbles / Food Orbs / Bite Shockwave Rings
    if (i.misc.x < 0.5) {
        // Iridescent Glass Bubble
        float spec = pow(max(0.0, dot(reflect(-L, N), V)), 14.0);
        float3 bCol = lerp(i.colA, i.colB, fresnel) * (fresnel * 1.45 + 0.14) + float3(1.25, 1.35, 1.45) * spec;
        return float4(sanitizeColor(bCol * i.energy), saturate(fresnel * 0.82 + spec * 0.65 + 0.08));
    }
    if (i.misc.x < 1.5) {
        // Glowing Nutrient Food Orb
        float pulse = 0.75 + 0.35 * sin(i.misc.w * 2.0);
        float3 fCol = lerp(i.colA, i.colB, fresnel) * (0.85 + fresnel * 0.95) * pulse * i.energy;
        return float4(sanitizeColor(fCol), 0.95);
    }
    // Bite Shockwave Ring
    float ringProfile = sin(i.uv.y * PI);
    float3 rCol = lerp(i.colA, i.colB, i.uv.y) * ringProfile * i.energy;
    return float4(sanitizeColor(rCol), saturate(ringProfile * i.misc.y));
}
