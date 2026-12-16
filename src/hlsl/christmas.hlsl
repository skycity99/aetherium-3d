#include "common.hlsli"

struct ChristmasEntity {
    float4 posScale;
    float4 dirPhase;
    float4 colorA;
    float4 colorB;
    float4 extra;
};

StructuredBuffer<ChristmasEntity> entities : register(t0);

cbuffer ChristmasCB : register(b0) {
    float4x4 uViewProj;
    float3 uCamPos;
    float uTime;
    uint uVertStride;
    uint3 _pad;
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
    float4 misc     : TEXCOORD8;
};

void xmasQuadCorner(uint qTri, uint triV, out float2 q) {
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

void xmasBoxTri(float3 c, float3 hs, uint boxTri, uint triV, out float3 outP, out float3 outN, out float2 outUV) {
    uint face = boxTri / 2u;
    float2 q; xmasQuadCorner(boxTri & 1u, triV, q);
    outUV = q;
    float2 s = q * 2.0 - 1.0;
    if (face == 0u)      { outP = c + float3( s.x * hs.x,  s.y * hs.y,  hs.z); outN = float3( 0.0,  0.0,  1.0); }
    else if (face == 1u) { outP = c + float3(-s.x * hs.x,  s.y * hs.y, -hs.z); outN = float3( 0.0,  0.0, -1.0); }
    else if (face == 2u) { outP = c + float3( hs.x,  s.y * hs.y, -s.x * hs.z); outN = float3( 1.0,  0.0,  0.0); }
    else if (face == 3u) { outP = c + float3(-hs.x,  s.y * hs.y,  s.x * hs.z); outN = float3(-1.0,  0.0,  0.0); }
    else if (face == 4u) { outP = c + float3( s.x * hs.x,  hs.y, -s.y * hs.z); outN = float3( 0.0,  1.0,  0.0); }
    else                 { outP = c + float3( s.x * hs.x, -hs.y,  s.y * hs.z); outN = float3( 0.0, -1.0,  0.0); }
}

void xmasPyramidTri(float3 baseC, float rx, float rz, float h, uint seg, uint triV, out float3 outP, out float3 outN, out float2 outUV) {
    float a0 = float(seg) * (TAU / 4.0);
    float a1 = float(seg + 1u) * (TAU / 4.0);
    float am = 0.5 * (a0 + a1);
    if (triV == 0u) { outP = baseC + float3(0.0, h, 0.0); outUV = float2(0.5, 1.0); }
    else if (triV == 1u) { outP = baseC + float3(cos(a0) * rx, 0.0, sin(a0) * rz); outUV = float2(0.0, 0.0); }
    else { outP = baseC + float3(cos(a1) * rx, 0.0, sin(a1) * rz); outUV = float2(1.0, 0.0); }
    outN = normalize(float3(cos(am), 0.45, sin(am)));
}

float3 spherePt(float phi, float th) {
    float cp = cos(phi);
    return float3(cp * cos(th), sin(phi), cp * sin(th));
}

void xmasEllipsoid16(float3 c, float3 rad, uint triIdx, uint triV, out float3 outP, out float3 outN, out float2 outUV) {
    float3 u = float3(0.0, 1.0, 0.0);
    if (triIdx < 4u) {
        float th0 = float(triIdx) * (TAU / 4.0);
        float th1 = float(triIdx + 1u) * (TAU / 4.0);
        float phi = -0.52;
        if (triV == 0u)      { u = float3(0.0, -1.0, 0.0); outUV = float2(0.5, 0.0); }
        else if (triV == 1u) { u = spherePt(phi, th1);     outUV = float2(1.0, 0.25); }
        else                 { u = spherePt(phi, th0);     outUV = float2(0.0, 0.25); }
    } else if (triIdx < 12u) {
        uint qId = triIdx - 4u;
        uint sec = qId / 2u;
        float th0 = float(sec) * (TAU / 4.0);
        float th1 = float(sec + 1u) * (TAU / 4.0);
        float2 q; xmasQuadCorner(qId & 1u, triV, q);
        float th = lerp(th0, th1, q.x);
        float phi = lerp(-0.52, 0.52, q.y);
        u = spherePt(phi, th);
        outUV = float2(q.x, 0.25 + q.y * 0.5);
    } else {
        uint sec = triIdx - 12u;
        float th0 = float(sec) * (TAU / 4.0);
        float th1 = float(sec + 1u) * (TAU / 4.0);
        float phi = 0.52;
        if (triV == 0u)      { u = float3(0.0, 1.0, 0.0); outUV = float2(0.5, 1.0); }
        else if (triV == 1u) { u = spherePt(phi, th0);    outUV = float2(0.0, 0.75); }
        else                 { u = spherePt(phi, th1);    outUV = float2(1.0, 0.75); }
    }
    outP = c + u * rad;
    outN = normalize(u / max(rad, float3(0.01, 0.01, 0.01)));
}

void xmasEllipsoid12(float3 c, float3 rad, uint triIdx, uint triV, out float3 outP, out float3 outN, out float2 outUV) {
    bool isTop = (triIdx < 6u);
    uint sec = triIdx % 6u;
    float th0 = float(sec) * (TAU / 6.0);
    float th1 = float(sec + 1u) * (TAU / 6.0);
    float3 u;
    if (triV == 0u) {
        u = float3(0.0, isTop ? 1.0 : -1.0, 0.0);
        outUV = float2(0.5, isTop ? 1.0 : 0.0);
    } else if (triV == 1u) {
        u = spherePt(0.0, isTop ? th0 : th1);
        outUV = float2(0.0, 0.5);
    } else {
        u = spherePt(0.0, isTop ? th1 : th0);
        outUV = float2(1.0, 0.5);
    }
    outP = c + u * rad;
    outN = normalize(u / max(rad, float3(0.01, 0.01, 0.01)));
}

void getTreeVertex(float3 sway, float aspect, float phase, uint triId, uint triV,
                   out float3 outP, out float3 outN, out float2 outUV, out float outPart) {
    outP = float3(0,0,0); outN = float3(0,1,0); outUV = float2(0.5,0.5); outPart = 1.0;
    if (triId < 4u) {
        float a0 = float(triId) * (TAU / 4.0);
        float a1 = float(triId + 1u) * (TAU / 4.0);
        float am = 0.5 * (a0 + a1);
        float r0 = 0.08 * aspect, r1 = 0.04 * aspect;
        if (triV == 0u)      { outP = float3(cos(a0) * r0, 0.0, sin(a0) * r0); outUV = float2(0.0, 0.0); }
        else if (triV == 1u) { outP = float3(cos(a1) * r0, 0.0, sin(a1) * r0); outUV = float2(1.0, 0.0); }
        else                 { outP = float3(cos(am) * r1, 0.22, sin(am) * r1); outUV = float2(0.5, 1.0); }
        outN = normalize(float3(cos(am), 0.2, sin(am)));
        outPart = 0.0;
        return;
    }
    if (triId < 44u) {
        uint tIdx = triId - 4u;
        uint tier = tIdx / 8u;
        uint seg = tIdx % 8u;
        float baseY = 0.11 + float(tier) * 0.165;
        float topY = baseY + 0.27;
        float rad = (0.46 - float(tier) * 0.075) * aspect;
        float a0 = float(seg) * (TAU / 8.0) + float(tier) * 0.39;
        float a1 = float(seg + 1u) * (TAU / 8.0) + float(tier) * 0.39;
        float dip = -0.024 * (1.0 - float(tier) * 0.12);
        float bendT = topY * topY;
        float bendB = baseY * baseY;
        float am = 0.5 * (a0 + a1);
        if (triV == 0u) {
            outP = float3(sway.x * bendT, topY, sway.z * bendT);
            outN = normalize(float3(cos(am), 0.55, sin(am)));
            outUV = float2(0.5, 1.0);
        } else if (triV == 1u) {
            outP = float3(cos(a0) * rad + sway.x * bendB, baseY + dip, sin(a0) * rad + sway.z * bendB);
            outN = normalize(float3(cos(a0), 0.38, sin(a0)));
            outUV = float2(0.0, 0.0);
        } else {
            outP = float3(cos(a1) * rad + sway.x * bendB, baseY + dip, sin(a1) * rad + sway.z * bendB);
            outN = normalize(float3(cos(a1), 0.38, sin(a1)));
            outUV = float2(1.0, 0.0);
        }
        outPart = 1.0;
        return;
    }
    uint sTri = triId - 44u;
    float3 starC = float3(sway.x, 1.03, sway.z);
    float rot = phase * 0.35 + uTime * 1.1;
    float c = cos(rot), s = sin(rot);
    float arm = float(sTri) * (TAU / 4.0);
    float3 p;
    if (triV == 0u) p = float3(0.0, 0.0, 0.0);
    else if (triV == 1u) p = float3(cos(arm) * 0.095, sin(arm) * 0.095, 0.02);
    else p = float3(cos(arm + 0.78) * 0.036, sin(arm + 0.78) * 0.036, -0.02);
    outP = starC + float3(p.x * c - p.z * s, p.y, p.x * s + p.z * c);
    outN = float3(0.0, 0.0, 1.0);
    outUV = float2(0.5, 0.8);
    outPart = 2.0;
}

void getCabinVertex(float aspect, uint triId, uint triV, out float3 outP, out float3 outN, out float2 outUV, out float outPart) {
    outP = float3(0,0,0); outN = float3(0,1,0); outUV = float2(0.5,0.5); outPart = 0.0;
    float hw = 0.65 * aspect, hh = 0.38, hd = 0.52;
    if (triId < 8u) {
        uint wall = triId / 2u;
        float2 q; xmasQuadCorner(triId & 1u, triV, q);
        float2 s = q * 2.0 - 1.0;
        if (wall == 0u)      { outP = float3(s.x * hw, q.y * hh * 2.0, hd);   outN = float3(0,0,1); }
        else if (wall == 1u) { outP = float3(-s.x * hw, q.y * hh * 2.0, -hd); outN = float3(0,0,-1); }
        else if (wall == 2u) { outP = float3(hw, q.y * hh * 2.0, -s.x * hd);  outN = float3(1,0,0); }
        else                 { outP = float3(-hw, q.y * hh * 2.0, s.x * hd);  outN = float3(-1,0,0); }
        outUV = q; outPart = 0.0;
    } else if (triId < 14u) {
        if (triId < 12u) {
            uint side = (triId - 8u) / 2u;
            float2 q; xmasQuadCorner(triId & 1u, triV, q);
            float xE = hw + 0.18, zE = hd + 0.18;
            float sgn = (side == 0u) ? 1.0 : -1.0;
            outP = float3(lerp(-xE, xE, q.x), lerp(hh * 1.88, hh * 3.38, q.y), sgn * lerp(zE, 0.0, q.y));
            outN = normalize(float3(0.0, 0.72, sgn * 0.70));
            outUV = q; outPart = 1.0;
        } else {
            float zSgn = (triId == 12u) ? 1.0 : -1.0;
            if (triV == 0u) outP = float3(-hw, hh * 2.0, zSgn * hd);
            else if (triV == 1u) outP = float3(hw, hh * 2.0, zSgn * hd);
            else outP = float3(0.0, hh * 3.30, zSgn * hd);
            outN = float3(0.0, 0.0, zSgn);
            outUV = float2(0.5, 0.5); outPart = 0.0;
        }
    } else if (triId < 20u) {
        xmasBoxTri(float3(0.42 * aspect, hh * 2.95, -0.22), float3(0.11, 0.34, 0.11), triId - 14u, triV, outP, outN, outUV);
        outPart = 2.0;
    } else if (triId < 30u) {
        uint win = (triId - 20u) / 2u;
        float2 q; xmasQuadCorner(triId & 1u, triV, q);
        float2 s = (q - 0.5) * 0.28;
        if (win == 0u)      { outP = float3(-0.34 * aspect + s.x, 0.42 + s.y, hd + 0.015); outN = float3(0,0,1); }
        else if (win == 1u) { outP = float3( 0.34 * aspect + s.x, 0.42 + s.y, hd + 0.015); outN = float3(0,0,1); }
        else if (win == 2u) { outP = float3( hw + 0.015, 0.44 + s.y, s.x);                outN = float3(1,0,0); }
        else if (win == 3u) { outP = float3(-hw - 0.015, 0.44 + s.y, s.x);                outN = float3(-1,0,0); }
        else                { outP = float3(s.x * 0.75, 0.98 + s.y * 0.75, hd + 0.015);   outN = float3(0,0,1); }
        outUV = q; outPart = 3.0;
    } else if (triId < 36u) {
        float2 q; xmasQuadCorner(triId & 1u, triV, q);
        if (triId < 32u) {
            outP = float3((q.x - 0.5) * 0.24, q.y * 0.46, hd + 0.014);
            outN = float3(0,0,1); outUV = q; outPart = 4.0;
        } else if (triId < 34u) {
            outP = float3((q.x - 0.5) * 0.11, 0.28 + q.y * 0.12, hd + 0.022);
            outN = float3(0,0,1); outUV = q; outPart = 3.0;
        } else {
            outP = float3((q.x - 0.5) * 0.18, 0.27 + (q.y - 0.5) * 0.18, hd + 0.026);
            outN = float3(0,0,1); outUV = q; outPart = 6.0;
        }
    } else {
        uint ic = triId - 36u;
        float xIc = lerp(-hw - 0.10, hw + 0.10, (float(ic) + 0.5) / 12.0);
        float icLen = 0.09 + 0.06 * frac(float(ic) * 0.37);
        if (triV == 0u)      outP = float3(xIc - 0.024, hh * 1.88, hd + 0.16);
        else if (triV == 1u) outP = float3(xIc + 0.024, hh * 1.88, hd + 0.16);
        else                 outP = float3(xIc, hh * 1.88 - icLen, hd + 0.16);
        outN = float3(0.0, 0.0, 1.0);
        outUV = float2(0.5, 0.0); outPart = 7.0;
    }
}

void getPropVertex(float subStyle, float phase, float isCandy, uint triId, uint triV,
                   out float3 outP, out float3 outN, out float2 outUV, out float outPart) {
    outP = float3(0,0,0); outN = float3(0,1,0); outUV = float2(0.5,0.5); outPart = 0.0;
    if (subStyle < 0.5) {
        if (triId < 12u) {
            xmasBoxTri(float3(0.0, 0.42, 0.0), float3(0.45, 0.42, 0.45), triId, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 24u) {
            xmasBoxTri(float3(0.0, 0.42, 0.0), float3(0.47, 0.44, 0.10), triId - 12u, triV, outP, outN, outUV);
            outPart = 1.0;
        } else if (triId < 36u) {
            xmasBoxTri(float3(0.0, 0.42, 0.0), float3(0.10, 0.44, 0.47), triId - 24u, triV, outP, outN, outUV);
            outPart = 1.0;
        } else {
            xmasEllipsoid12(float3(0.0, 0.90, 0.0), float3(0.26, 0.12, 0.14), triId - 36u, triV, outP, outN, outUV);
            outPart = 1.0;
        }
    } else if (subStyle < 1.5) {
        float sway = sin(phase) * 0.025;
        if (triId < 16u) {
            xmasEllipsoid16(float3(0.0, 0.25, 0.0), float3(0.32, 0.26, 0.32), triId, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 28u) {
            xmasEllipsoid12(float3(sway, 0.62, 0.0), float3(0.21, 0.19, 0.21), triId - 16u, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 34u) {
            xmasBoxTri(float3(sway, 0.46, 0.0), float3(0.23, 0.045, 0.23), triId - 28u, triV, outP, outN, outUV);
            outPart = 1.0;
        } else if (triId < 42u) {
            xmasBoxTri(float3(sway, 0.85, 0.0), float3(0.14, 0.11, 0.14), triId - 34u, triV, outP, outN, outUV);
            outPart = 2.0;
        } else if (triId < 46u) {
            xmasPyramidTri(float3(sway, 0.61, 0.20), 0.04, 0.04, 0.18, triId - 42u, triV, outP, outN, outUV);
            outP = float3(outP.x, 0.61 + outP.z - 0.0, 0.20 + (outP.y - 0.61));
            outPart = 3.0;
        } else {
            float2 q; xmasQuadCorner((triId - 46u) & 1u, triV, q);
            outP = float3(sway + 0.14 + (q.x - 0.5) * 0.10, 0.45 - q.y * 0.22, 0.21);
            outN = float3(0,0,1); outUV = q; outPart = 1.0;
        }
    } else if (subStyle < 2.5) {
        if (isCandy > 0.5) {
            uint seg = (triId % 24u) / 2u;
            bool isBack = (triId >= 24u);
            float2 q; xmasQuadCorner(triId & 1u, triV, q);
            float t0 = float(seg) / 12.0;
            float t1 = float(seg + 1u) / 12.0;
            float tt = lerp(t0, t1, q.y);
            float2 ctr = (tt < 0.62)
                       ? float2(0.0, tt / 0.62 * 0.72)
                       : float2(0.16 - cos((tt - 0.62) / 0.38 * PI) * 0.16, 0.72 + sin((tt - 0.62) / 0.38 * PI) * 0.18);
            float w = 0.068 * (q.x - 0.5) * 2.0;
            outP = float3(ctr.x + w, ctr.y, isBack ? -0.045 : 0.045);
            outN = float3(0.0, 0.0, isBack ? -1.0 : 1.0);
            outUV = float2(q.x, tt * 6.0);
            outPart = 4.0;
        } else {
            if (triId < 16u) {
                xmasEllipsoid16(float3(0.0, 0.0, 0.0), float3(0.38, 0.40, 0.38), triId, triV, outP, outN, outUV);
                outPart = 0.0;
            } else {
                xmasBoxTri(float3(0.0, 0.42, 0.0), float3(0.10, 0.07, 0.10), (triId - 16u) % 12u, triV, outP, outN, outUV);
                outPart = 1.0;
            }
        }
    } else {
        if (triId < 12u) {
            xmasBoxTri(float3(0.0, 0.46, 0.0), float3(0.022, 0.46, 0.022), triId, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 24u) {
            xmasBoxTri(float3(0.0, 0.05, 0.0), float3(0.065, 0.05, 0.065), triId - 12u, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 36u) {
            xmasEllipsoid12(float3(0.0, 0.96, 0.0), float3(0.072, 0.088, 0.072), triId - 24u, triV, outP, outN, outUV);
            outPart = 1.0;
        } else if (triId < 44u) {
            xmasPyramidTri(float3(0.0, 1.03, 0.0), 0.10, 0.10, 0.08, (triId - 36u) % 4u, triV, outP, outN, outUV);
            outPart = 0.0;
        } else {
            xmasBoxTri(float3(0.0, 0.72, 0.0), float3(0.045, 0.04, 0.045), (triId - 44u) * 2u, triV, outP, outN, outUV);
            outPart = 2.0;
        }
    }
}

void getSantaSleighVertex(float phase, uint triId, uint triV, out float3 outP, out float3 outN, out float2 outUV, out float outPart) {
    outP = float3(0,0,0); outN = float3(0,1,0); outUV = float2(0.5,0.5); outPart = 0.0;
    if (triId < 8u) {
        uint side = triId / 4u;
        float sx = (side == 0u) ? -0.42 : 0.42;
        xmasBoxTri(float3(sx, -0.25, 0.05), float3(0.032, 0.042, 0.80), (triId % 4u) * 2u, triV, outP, outN, outUV);
        outPart = 1.0;
    } else if (triId < 20u) {
        xmasBoxTri(float3(0.0, 0.02, -0.04), float3(0.42, 0.22, 0.64), triId - 8u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 32u) {
        xmasEllipsoid12(float3(0.0, 0.32, 0.08), float3(0.22, 0.24, 0.22), triId - 20u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 40u) {
        if (triId < 36u) {
            xmasPyramidTri(float3(0.0, 0.56, 0.08), 0.16, 0.16, 0.24, triId - 32u, triV, outP, outN, outUV);
            outPart = 0.0;
        } else {
            xmasBoxTri(float3(0.0, 0.46, 0.24), float3(0.11, 0.11, 0.06), (triId - 36u) * 2u, triV, outP, outN, outUV);
            outPart = 3.0;
        }
    } else if (triId < 46u) {
        xmasEllipsoid12(float3(0.0, 0.26, -0.40), float3(0.28, 0.24, 0.24), (triId - 40u) * 2u, triV, outP, outN, outUV);
        outPart = 3.0;
    } else {
        float sx = (triId == 46u) ? -0.18 : 0.18;
        float sway = sin(phase) * 0.04;
        if (triV == 0u) outP = float3(sx, 0.26, 0.25);
        else if (triV == 1u) outP = float3(sx * 0.5, 0.14 + sway, 1.55);
        else outP = float3(sx * 0.5 + 0.03, 0.16 + sway, 1.55);
        outN = float3(0.0, 1.0, 0.0);
        outPart = 1.0;
    }
}

void getDeerVertex(float subStyle, float phase, float lookTilt, uint triId, uint triV,
                   out float3 outP, out float3 outN, out float2 outUV, out float outPart) {
    outP = float3(0,0,0); outN = float3(0,1,0); outUV = float2(0.5,0.5); outPart = 0.0;
    float stride = sin(phase);
    if (triId < 16u) {
        xmasEllipsoid16(float3(0.0, 0.46, 0.0), float3(0.19, 0.19, 0.46), triId, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 28u) {
        float lift = 0.70 + lookTilt * 0.22;
        xmasEllipsoid12(float3(0.0, lift, 0.44), float3(0.13, 0.14, 0.22), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 36u) {
        uint leg = (triId - 28u) / 2u;
        float lx = ((leg & 1u) == 0u) ? -0.13 : 0.13;
        float lz = (leg < 2u) ? 0.30 : -0.32;
        float swing = ((leg == 0u || leg == 3u) ? stride : -stride) * 0.22;
        float2 q; xmasQuadCorner(triId & 1u, triV, q);
        outP = float3(lx + (q.x - 0.5) * 0.075, q.y * 0.44, lz + (1.0 - q.y) * swing);
        outN = float3(lx * 2.0, 0.2, 0.5); outUV = q; outPart = 0.0;
    } else if (triId < 44u) {
        uint ant = (triId - 36u) / 4u;
        float sgn = (ant == 0u) ? -1.0 : 1.0;
        float lift = 0.80 + lookTilt * 0.24;
        if (subStyle > 2.5) {
            if (triV == 0u) outP = float3(sgn * 0.08, lift, 0.44);
            else if (triV == 1u) outP = float3(sgn * 0.22, lift + 0.16, 0.40);
            else outP = float3(sgn * 0.12, lift + 0.10, 0.46);
            outN = float3(sgn * 0.5, 0.5, 0.5); outPart = 0.0;
        } else {
            uint seg = (triId - 36u) % 4u;
            float3 base = float3(sgn * 0.07, lift, 0.44);
            if (triV == 0u) outP = base + float3(0.0, float(seg) * 0.07, 0.0);
            else if (triV == 1u) outP = base + float3(sgn * (0.14 + float(seg) * 0.06), 0.28, -0.06 + float(seg) * 0.07);
            else outP = base + float3(sgn * 0.18, 0.34, 0.05);
            outN = float3(sgn * 0.4, 0.6, 0.4); outPart = 1.0;
        }
    } else {
        if (triId < 46u && subStyle < 0.5) {
            float2 q; xmasQuadCorner(triId & 1u, triV, q);
            outP = float3((q.x - 0.5) * 0.12, 0.68 + (q.y - 0.5) * 0.12, 0.67);
            outN = float3(0,0,1); outUV = q; outPart = 2.0;
        } else {
            float2 q; xmasQuadCorner(triId & 1u, triV, q);
            outP = float3((q.x - 0.5) * 0.10, 0.50 + q.y * 0.12, -0.48 - q.y * 0.08);
            outN = float3(0,0,-1); outUV = q; outPart = 3.0;
        }
    }
}

void getBunnyVertex(float squash, float earWig, uint triId, uint triV,
                    out float3 outP, out float3 outN, out float2 outUV, out float outPart) {
    outP = float3(0,0,0); outN = float3(0,1,0); outUV = float2(0.5,0.5); outPart = 0.0;
    float sy = clamp(squash, 0.72, 1.35);
    float sxz = 1.0 / sqrt(sy);
    if (triId < 16u) {
        xmasEllipsoid16(float3(0.0, 0.24 * sy, -0.05), float3(0.24 * sxz, 0.22 * sy, 0.30 * sxz), triId, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 28u) {
        xmasEllipsoid12(float3(0.0, 0.48 * sy, 0.20), float3(0.18 * sxz, 0.17 * sy, 0.18 * sxz), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 36u) {
        uint ear = (triId - 28u) / 4u;
        uint isInner = ((triId - 28u) % 4u) >= 2u ? 1u : 0u;
        float sgn = (ear == 0u) ? -1.0 : 1.0;
        float2 q; xmasQuadCorner(triId & 1u, triV, q);
        float w = (isInner == 1u) ? 0.058 : 0.095;
        float zOff = (isInner == 1u) ? 0.015 : 0.0;
        outP = float3(sgn * (0.09 + q.y * 0.05) + (q.x - 0.5) * w,
                      0.62 * sy + q.y * 0.42,
                      0.18 + zOff - q.y * (0.07 + earWig * 0.26));
        outN = float3(sgn * 0.2, 0.2, 1.0);
        outUV = q; outPart = (isInner == 1u) ? 1.0 : 0.0;
    } else if (triId < 44u) {
        xmasEllipsoid12(float3(0.0, 0.24 * sy, -0.36), float3(0.11, 0.11, 0.11), (triId - 36u) % 12u, triV, outP, outN, outUV);
        outPart = 2.0;
    } else {
        uint feat = triId - 44u;
        if (feat < 2u) {
            float sgn = (feat == 0u) ? -1.0 : 1.0;
            float3 c = float3(sgn * 0.10, 0.52 * sy, 0.385);
            if (triV == 0u) outP = c + float3(0.0, 0.038, 0.0);
            else if (triV == 1u) outP = c + float3(-0.032, -0.022, 0.0);
            else outP = c + float3(0.032, -0.022, 0.0);
            outN = float3(0,0,1); outPart = 3.0;
        } else {
            float2 q; xmasQuadCorner(feat & 1u, triV, q);
            outP = float3((q.x - 0.5) * 0.07, 0.45 * sy + (q.y - 0.5) * 0.06, 0.39);
            outN = float3(0,0,1); outUV = q; outPart = 1.0;
        }
    }
}

void getOwlVertex(float blinkOpen, float flightBlend, float phase, uint triId, uint triV,
                  out float3 outP, out float3 outN, out float2 outUV, out float outPart) {
    outP = float3(0,0,0); outN = float3(0,1,0); outUV = float2(0.5,0.5); outPart = 0.0;
    if (triId < 16u) {
        xmasEllipsoid16(float3(0.0, 0.34, 0.0), float3(0.25, 0.31, 0.22), triId, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 28u) {
        xmasEllipsoid12(float3(0.0, 0.68, 0.02), float3(0.23, 0.18, 0.20), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 30u) {
        float sgn = (triId == 28u) ? -1.0 : 1.0;
        if (triV == 0u) outP = float3(sgn * 0.16, 0.82, 0.04);
        else if (triV == 1u) outP = float3(sgn * 0.28, 0.98, 0.0);
        else outP = float3(sgn * 0.08, 0.85, 0.04);
        outN = float3(0,0,1); outPart = 0.0;
    } else if (triId < 40u) {
        uint wSide = (triId - 30u) / 5u;
        float sgn = (wSide == 0u) ? -1.0 : 1.0;
        float2 q; xmasQuadCorner((triId - 30u) & 1u, triV, q);
        float flap = sin(phase) * 0.52 * flightBlend;
        float spreadX = lerp(0.24, 1.05, flightBlend);
        float wingY = lerp(0.46 - q.y * 0.34, 0.46 + q.y * flap, flightBlend);
        float wingZ = lerp(0.04 - q.y * 0.18, 0.04 - q.x * 0.26, flightBlend);
        outP = float3(sgn * (0.20 + q.y * spreadX), wingY, wingZ);
        outN = float3(0.0, 0.6, 0.8); outUV = q; outPart = 0.0;
    } else if (triId < 42u) {
        float2 q; xmasQuadCorner(triId & 1u, triV, q);
        outP = float3((q.x - 0.5) * 0.22, 0.14 - q.y * 0.22, -0.22 - q.y * 0.20);
        outN = float3(0,0.4,-0.9); outUV = q; outPart = 0.0;
    } else if (triId < 44u) {
        float3 c = float3(0.0, 0.63, 0.24);
        if (triV == 0u) outP = c + float3(0.0, -0.09, 0.07);
        else if (triV == 1u) outP = c + float3(-0.05, 0.02, -0.02);
        else outP = c + float3(0.05, 0.02, -0.02);
        outN = float3(0,0,1); outPart = 1.0;
    } else {
        uint eye = (triId - 44u) / 2u;
        float sgn = (eye == 0u) ? -1.0 : 1.0;
        float2 q; xmasQuadCorner((triId - 44u) & 1u, triV, q);
        float openH = lerp(0.022, 0.135, clamp(blinkOpen, 0.0, 1.0));
        outP = float3(sgn * 0.10 + (q.x - 0.5) * 0.135, 0.70 + (q.y - 0.5) * openH, 0.225);
        outN = float3(0,0,1); outUV = q; outPart = 2.0;
    }
}

void getCritterMiscVertex(float subStyle, float tailWag, float phase, uint triId, uint triV,
                          out float3 outP, out float3 outN, out float2 outUV, out float outPart) {
    outP = float3(0,0,0); outN = float3(0,1,0); outUV = float2(0.5,0.5); outPart = 0.0;
    if (triId < 16u) {
        float3 bodySize = (subStyle < 0.5) ? float3(0.18, 0.18, 0.42)
                        : ((subStyle < 1.5) ? float3(0.15, 0.16, 0.24) : float3(0.20, 0.24, 0.28));
        xmasEllipsoid16(float3(0.0, 0.28, 0.0), bodySize, triId, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 28u) {
        float3 hPos = (subStyle < 0.5) ? float3(0.0, 0.48, 0.40) : float3(0.0, 0.50, 0.22);
        xmasEllipsoid12(hPos, float3(0.15, 0.15, 0.18), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 32u) {
        uint ear = (triId - 28u) / 2u;
        float sgn = (ear == 0u) ? -1.0 : 1.0;
        float3 base = (subStyle < 0.5) ? float3(sgn * 0.08, 0.58, 0.36) : float3(sgn * 0.08, 0.60, 0.18);
        if (triV == 0u) outP = base + float3(0.0, 0.16, 0.0);
        else if (triV == 1u) outP = base + float3(-0.05, 0.0, 0.04);
        else outP = base + float3(0.05, 0.0, -0.04);
        outN = float3(0,0,1); outPart = 1.0;
    } else if (triId < 40u) {
        uint leg = (triId - 32u) / 2u;
        float lx = ((leg & 1u) == 0u) ? -0.11 : 0.11;
        float lz = (leg < 2u) ? 0.22 : -0.22;
        float swing = sin(phase + float(leg) * 1.5) * 0.08;
        float2 q; xmasQuadCorner(triId & 1u, triV, q);
        outP = float3(lx + (q.x - 0.5) * 0.07, q.y * 0.22, lz + swing);
        outN = float3(lx, 0.2, 0.5); outUV = q; outPart = 0.0;
    } else {
        float2 q; xmasQuadCorner((triId - 40u) & 1u, triV, q);
        float wag = tailWag * 0.30 * q.y;
        if (subStyle > 0.5 && subStyle < 1.5) {
            outP = float3((q.x - 0.5) * 0.24 + wag * 0.4, 0.28 + q.y * 0.48, -0.24 - sin(q.y * PI) * 0.22);
        } else {
            outP = float3((q.x - 0.5) * 0.20 + wag, 0.28 + q.y * 0.24, -0.34 - q.y * 0.52);
        }
        outN = float3(0.0, 0.6, -0.8); outUV = q; outPart = 2.0;
    }
}

void getRobinVertex(float isFlying, float phase, uint triId, uint triV,
                    out float3 outP, out float3 outN, out float2 outUV, out float outPart) {
    outP = float3(0,0,0); outN = float3(0,1,0); outUV = float2(0.5,0.5); outPart = 0.0;
    if (triId < 16u) {
        xmasEllipsoid16(float3(0.0, 0.18, 0.0), float3(0.16, 0.16, 0.22), triId, triV, outP, outN, outUV);
        outPart = (outN.z > 0.2 && outN.y < 0.3) ? 1.0 : 0.0;
    } else if (triId < 28u) {
        xmasEllipsoid12(float3(0.0, 0.30, 0.14), float3(0.11, 0.11, 0.12), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 40u) {
        uint wSide = (triId - 28u) / 6u;
        float sgn = (wSide == 0u) ? -1.0 : 1.0;
        float2 q; xmasQuadCorner((triId - 28u) & 1u, triV, q);
        float flap = sin(phase) * 0.42 * isFlying;
        outP = float3(sgn * (0.14 + q.y * lerp(0.06, 0.55, isFlying)), 0.22 + q.y * flap, -q.x * 0.20);
        outN = float3(0.0, 0.8, 0.4); outUV = q; outPart = 0.0;
    } else {
        float2 q; xmasQuadCorner(triId & 1u, triV, q);
        outP = float3((q.x - 0.5) * 0.10, 0.20 + q.y * 0.08, -0.22 - q.y * 0.26);
        outN = float3(0,0.4,-0.9); outUV = q; outPart = 0.0;
    }
}

PSIn VSMain(uint vid : SV_VertexID) {
    PSIn o;
    uint stride = max(uVertStride, 12u);
    uint instId = vid / stride;
    uint vIdx   = vid % stride;
    uint triId  = vIdx / 3u;
    uint triV   = vIdx % 3u;

    ChristmasEntity e = entities[instId];
    float eType = e.colorA.w;
    float scale = e.posScale.w;
    float phase = e.dirPhase.w;
    float seed  = e.extra.w;

    float3 lp = float3(0,0,0), ln = float3(0,1,0);
    float2 luv = float2(0.5, 0.5);
    float lpart = 0.0;

    if (eType < 0.5)       getTreeVertex(e.dirPhase.xyz, e.extra.x, phase, triId, triV, lp, ln, luv, lpart);
    else if (eType < 1.5)  getCabinVertex(e.extra.x, triId, triV, lp, ln, luv, lpart);
    else if (eType < 2.5)  getPropVertex(e.extra.y, phase, e.extra.z, triId, triV, lp, ln, luv, lpart);
    else if (eType < 3.5)  getSantaSleighVertex(phase, triId, triV, lp, ln, luv, lpart);
    else if (eType < 4.5)  getDeerVertex(e.extra.y, phase, e.extra.x, triId, triV, lp, ln, luv, lpart);
    else if (eType < 5.5)  getBunnyVertex(e.extra.x, e.extra.y, triId, triV, lp, ln, luv, lpart);
    else if (eType < 6.5)  getOwlVertex(e.extra.y, e.extra.z, phase, triId, triV, lp, ln, luv, lpart);
    else if (eType < 7.5)  getCritterMiscVertex(e.extra.y, e.extra.x, phase, triId, triV, lp, ln, luv, lpart);
    else if (eType < 8.5)  getRobinVertex(e.extra.z, phase, triId, triV, lp, ln, luv, lpart);
    else if (triId < 2u) {
        float2 q; xmasQuadCorner(triId & 1u, triV, q);
        float w = (eType >= 11.5 && eType < 13.5) ? (eType > 12.5 ? 6.5 : 5.2) : 0.5;
        float2 s = (q - 0.5) * 2.0;
        if (eType >= 11.5 && eType < 13.5) {
            lp = float3(s.x * 0.45, (q.y - 0.92) * w, 0.0);
        } else {
            lp = float3(s.x * 0.5, s.y * 0.5, 0.0);
        }
        luv = q; lpart = 0.0;
    }

    float3 worldP;
    float3 worldN;
    if (eType < 0.5) {
        worldP = e.posScale.xyz + lp * scale;
        worldN = ln;
    } else if (eType < 8.5) {
        float3 fwd = normalize(e.dirPhase.xyz + float3(0.0, 0.0, 1e-5));
        float3 upRef = (abs(fwd.y) > 0.94) ? float3(1.0, 0.0, 0.0) : float3(0.0, 1.0, 0.0);
        float3 right = normalize(cross(upRef, fwd));
        float3 up = cross(fwd, right);
        float roll = ((eType > 2.5 && eType < 3.5) || (eType > 5.5 && eType < 6.5)) ? e.extra.x : 0.0;
        float cr = cos(roll), sr = sin(roll);
        float3 rRoll = right * cr + up * sr;
        float3 uRoll = -right * sr + up * cr;
        worldP = e.posScale.xyz + (rRoll * lp.x + uRoll * lp.y + fwd * lp.z) * scale;
        worldN = normalize(rRoll * ln.x + uRoll * ln.y + fwd * ln.z);
    } else if (eType >= 11.5 && eType < 13.5) {
        float3 dir = normalize(e.dirPhase.xyz + float3(1e-5, 0.0, 0.0));
        float3 toCam = normalize(uCamPos - e.posScale.xyz);
        float3 perp = normalize(cross(dir, toCam) + float3(0.0, 1e-5, 0.0));
        worldP = e.posScale.xyz + (perp * lp.x + dir * lp.y) * scale;
        worldN = toCam;
    } else if (eType > 8.5 && eType < 9.5 && e.extra.y > 1.5 && e.extra.y < 2.5) {
        worldP = e.posScale.xyz + float3(lp.x, 0.02, lp.y) * scale;
        worldN = float3(0.0, 1.0, 0.0);
    } else {
        float3 toCam = normalize(uCamPos - e.posScale.xyz);
        float3 right = normalize(cross(float3(0.0, 1.0, 0.0), toCam) + float3(1e-5, 0.0, 0.0));
        float3 up = cross(toCam, right);
        float rot = (eType > 9.5 && eType < 10.5) ? phase : 0.0;
        float cr = cos(rot), sr = sin(rot);
        float3 rR = right * cr + up * sr;
        float3 uR = -right * sr + up * cr;
        worldP = e.posScale.xyz + (rR * lp.x + uR * lp.y) * scale;
        worldN = toCam;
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
    o.misc = float4(e.extra.y, e.extra.z, seed, phase);
    return o;
}

float4 PSMain(PSIn i) : SV_Target {
    float3 V = normalize(uCamPos - i.worldPos);
    float3 N = normalize(i.normal);
    float ndotv = abs(dot(N, V));
    float fresnel = pow(saturate(1.0 - ndotv), 2.1);
    float3 Lmoon = normalize(float3(-0.35, 0.85, 0.40));
    float3 Lwarm = normalize(float3(0.25, 0.25, 0.85));
    float diff = 0.36 + 0.46 * saturate(abs(dot(N, Lmoon)))
               + 0.30 * saturate(abs(dot(N, Lwarm)));

    if (i.eType < 0.5) {
        if (i.part < 0.5) return float4(sanitizeColor(float3(0.24, 0.13, 0.08) * diff), 1.0);
        if (i.part > 1.5) {
            float glow = 1.0 + 0.35 * sin(uTime * 3.5 + i.misc.z * 12.0);
            return float4(sanitizeColor(i.colB * (1.45 + fresnel * 0.7) * glow), 1.0);
        }
        float needle = 0.82 + 0.18 * sin(i.worldPos.y * 28.0 + i.worldPos.x * 16.0);
        float snowRim = smoothstep(0.28, 0.0, i.uv.y) * 0.75 + fresnel * 0.28;
        float3 pine = lerp(i.colA * 0.72 * needle, float3(0.84, 0.94, 1.08), clamp(snowRim, 0.0, 0.88));
        pine += float3(0.06, 0.38, 0.22) * fresnel * 0.45;
        return float4(sanitizeColor(pine * diff * i.energy), 1.0);
    }

    if (i.eType < 1.5) {
        if (i.part < 0.5) {
            float logStripes = 0.80 + 0.20 * sin(i.uv.y * 34.0);
            return float4(sanitizeColor(i.colA * logStripes * diff), 1.0);
        }
        if (i.part < 1.5) {
            float3 roofSnow = lerp(float3(0.76, 0.86, 1.00), float3(1.06, 1.10, 1.18), fresnel * 0.5 + 0.35);
            return float4(sanitizeColor(roofSnow * (0.58 + 0.45 * diff)), 1.0);
        }
        if (i.part < 2.5) return float4(sanitizeColor(float3(0.36, 0.28, 0.30) * diff), 1.0);
        if (i.part < 3.5) {
            float2 g = abs(frac(i.uv * 2.0) - 0.5);
            float mullion = smoothstep(0.42, 0.48, max(g.x, g.y));
            float3 wCol = lerp(i.colB * 1.55, float3(0.20, 0.10, 0.06), mullion * 0.80);
            return float4(sanitizeColor(wCol * i.energy), 1.0);
        }
        if (i.part < 4.5) return float4(sanitizeColor(float3(0.36, 0.14, 0.10) * diff), 1.0);
        if (i.part > 6.5) return float4(sanitizeColor(float3(0.72, 0.94, 1.18) * (0.85 + fresnel * 0.7)), 1.0);
        float2 p = i.uv * 2.0 - 1.0;
        float ring = smoothstep(0.92, 0.70, length(p)) * smoothstep(0.32, 0.48, length(p));
        if (ring < 0.1) discard;
        float3 wreathCol = (sin(atan2(p.y, p.x) * 6.0) > 0.72) ? float3(1.15, 0.14, 0.18) : float3(0.10, 0.56, 0.22);
        return float4(sanitizeColor(wreathCol * 1.1), 1.0);
    }

    if (i.eType < 2.5) {
        float sub = i.misc.x;
        if (sub > 0.5 && sub < 1.5) {
            if (i.part < 0.5) return float4(sanitizeColor(float3(0.92, 0.96, 1.05) * (0.70 + 0.42 * diff + fresnel * 0.35)), 1.0);
            if (i.part < 1.5) return float4(sanitizeColor(i.colB * diff * 1.25), 1.0);
            if (i.part < 2.5) return float4(sanitizeColor(float3(0.08, 0.08, 0.12) * diff), 1.0);
            return float4(sanitizeColor(float3(1.10, 0.44, 0.06) * 1.30), 1.0);
        }
        if (sub >= 1.5 && sub < 2.5 && i.part > 3.5) {
            float stripe = step(0.5, frac(i.uv.y + i.uv.x * 0.5));
            float3 caneCol = lerp(float3(1.05, 0.10, 0.14), float3(1.02, 1.02, 1.06), stripe);
            return float4(sanitizeColor(caneCol * (0.78 + 0.40 * diff + fresnel * 0.35)), 1.0);
        }
        if (sub >= 2.5 && i.part > 0.5) {
            float3 col = (i.part > 1.5) ? float3(1.05, 0.14, 0.18) : i.colB * (1.50 + fresnel * 0.6);
            return float4(sanitizeColor(col), 1.0);
        }
        float3 col = (i.part > 0.5) ? i.colB : i.colA;
        float spec = pow(max(0.0, dot(reflect(-Lmoon, N), V)), 16.0) * 0.55;
        return float4(sanitizeColor(col * (0.75 + 0.45 * diff + fresnel * 0.40) * i.energy + float3(spec, spec, spec)), 1.0);
    }

    if (i.eType < 3.5) {
        float3 col = (i.part < 0.5) ? i.colA : ((i.part < 1.5) ? i.colB : ((i.part < 2.5) ? float3(1.00, 0.80, 0.68) : float3(0.98, 0.98, 1.04)));
        float boost = (i.part > 0.5 && i.part < 1.5) ? 1.40 : 1.10;
        return float4(sanitizeColor(col * (0.68 + 0.45 * diff) * boost), 1.0);
    }

    if (i.eType < 4.5) {
        if (i.part > 1.5 && i.part < 2.5) return float4(sanitizeColor(float3(1.85, 0.14, 0.18)), 1.0);
        float3 col = (i.part < 0.5) ? i.colA : ((i.part < 1.5) ? float3(0.76, 0.64, 0.46) : i.colB);
        if (i.misc.x > 2.5 && i.part < 0.5) {
            float spot = step(0.78, sin(i.uv.x * 26.0) * sin(i.uv.y * 20.0));
            col = lerp(col, float3(0.98, 0.94, 0.84), spot * 0.65);
        }
        return float4(sanitizeColor(col * (0.65 + 0.48 * diff + fresnel * 0.28)), 1.0);
    }

    if (i.eType < 5.5) {
        if (i.part > 2.5) {
            float2 p = i.uv * 2.0 - 1.0;
            float sparkle = exp(-dot(p - float2(0.3, 0.3), p - float2(0.3, 0.3)) * 14.0);
            return float4(sanitizeColor(float3(0.04, 0.03, 0.05) + float3(1.1, 1.1, 1.2) * sparkle), 1.0);
        }
        float3 col = (i.part < 0.5) ? i.colA : ((i.part < 1.5) ? i.colB : float3(1.04, 1.04, 1.08));
        return float4(sanitizeColor(col * (0.72 + 0.42 * diff + fresnel * 0.35)), 1.0);
    }

    if (i.eType < 6.5) {
        if (i.part > 0.5 && i.part < 1.5) return float4(sanitizeColor(float3(1.10, 0.72, 0.14) * diff), 1.0);
        if (i.part > 1.5) {
            float openAmt = i.misc.x;
            float2 p = i.uv * 2.0 - 1.0;
            float r2 = dot(p, p);
            if (openAmt < 0.24) {
                float lineMask = smoothstep(0.55, 0.08, abs(p.y));
                return float4(float3(0.10, 0.07, 0.05) * lineMask, 1.0);
            }
            if (r2 > 1.0) discard;
            float catchlight = exp(-dot(p - float2(0.24, 0.26), p - float2(0.24, 0.26)) * 22.0);
            float3 eyeCol = (r2 < 0.28) ? (float3(0.03, 0.02, 0.04) + float3(1.2, 1.2, 1.3) * catchlight) : float3(1.45, 1.02, 0.18);
            return float4(sanitizeColor(eyeCol), 1.0);
        }
        float breast = smoothstep(0.25, 0.75, sin(i.worldPos.y * 22.0) * cos(i.worldPos.x * 20.0));
        float3 col = lerp(i.colA, i.colB, breast * 0.42);
        return float4(sanitizeColor(col * (0.72 + 0.45 * diff + fresnel * 0.32)), 1.0);
    }

    if (i.eType < 7.5) {
        float3 col = (i.part < 0.5) ? i.colA : i.colB;
        if (i.part > 1.5 && i.misc.x < 0.5) col = lerp(i.colA, i.colB, smoothstep(0.55, 0.85, i.uv.y));
        return float4(sanitizeColor(col * (0.70 + 0.45 * diff + fresnel * 0.32)), 1.0);
    }

    if (i.eType < 8.5) {
        float3 col = (i.part > 0.5) ? i.colB : i.colA;
        return float4(sanitizeColor(col * (0.72 + 0.45 * diff + fresnel * 0.34)), 1.0);
    }

    float2 p = i.uv * 2.0 - 1.0;
    float r2 = dot(p, p);

    if (i.eType < 9.5) {
        if (r2 > 1.0) discard;
        if (i.misc.x > 1.5 && i.misc.x < 2.5) {
            float pool = exp(-r2 * 4.2) * smoothstep(1.0, 0.15, sqrt(r2));
            return float4(sanitizeColor(i.colA * pool * i.energy * 0.36), clamp(pool * i.misc.y * 0.55, 0.0, 1.0));
        }
        float core = exp(-r2 * 9.5);
        float halo = exp(-r2 * 3.0);
        float crossRays = exp(-abs(p.x) * 11.0) * exp(-abs(p.y) * 2.4)
                        + exp(-abs(p.y) * 11.0) * exp(-abs(p.x) * 2.4);
        float glintMul = (i.misc.x > 0.5 && i.misc.x < 1.5) ? 0.95 : 0.24;
        float3 col = i.colA * (halo * 0.72 + core * 1.28 + crossRays * glintMul) * i.energy;
        float alpha = (halo * 0.75 + core * 0.68) * i.misc.y;
        return float4(sanitizeColor(col), clamp(alpha, 0.0, 1.0));
    }

    if (i.eType < 10.5) {
        if (r2 > 1.0) discard;
        if (i.misc.x > 0.5) {
            float orb = exp(-r2 * 3.2) * smoothstep(1.0, 0.2, sqrt(r2));
            return float4(sanitizeColor(i.colA * orb * i.energy * 0.75), clamp(orb * i.misc.y * 0.55, 0.0, 1.0));
        }
        float ang = atan2(p.y, p.x);
        float r = sqrt(r2);
        float arm = pow(abs(cos(ang * 3.0)), 7.0) * smoothstep(0.96, 0.12, r);
        float branch = pow(abs(cos(ang * 3.0 + sin(r * 16.0) * 0.35)), 9.0) * smoothstep(0.85, 0.30, r) * 0.65;
        float core = exp(-r2 * 10.0);
        float shape = max(core * 0.92, max(arm, branch));
        float3 col = lerp(i.colA, i.colB, core) * shape * i.energy;
        return float4(sanitizeColor(col), clamp(shape * i.misc.y, 0.0, 1.0));
    }

    if (i.eType < 11.5) {
        if (r2 > 1.0) discard;
        float wisp = 0.78 + 0.22 * sin(p.x * 4.5 + p.y * 3.5 + i.misc.z * 12.0);
        float soft = exp(-r2 * 2.5) * smoothstep(1.0, 0.22, sqrt(r2)) * wisp;
        float3 col = lerp(i.colA, i.colB, 0.35) * soft * i.energy;
        return float4(sanitizeColor(col), clamp(soft * i.misc.y * 0.72, 0.0, 0.90));
    }

    if (i.eType < 12.5) {
        float along = clamp(i.uv.y, 0.0, 1.0);
        float across = exp(-p.x * p.x * 26.0);
        float streak = pow(along, 2.2) * across;
        float head = exp(-((p.x * p.x) * 14.0 + pow((i.uv.y - 0.94) * 14.0, 2.0)));
        float3 col = lerp(i.colA, i.colB, head) * (streak * 0.95 + head * 1.85) * i.energy;
        float alpha = clamp((streak + head) * i.misc.y, 0.0, 1.0);
        return float4(sanitizeColor(col), alpha);
    }

    if (i.eType < 13.5) {
        float along = clamp(i.uv.y, 0.0, 1.0);
        float ion = pow(along, 1.8) * exp(-p.x * p.x * 16.0);
        float dust = pow(along, 2.5) * exp(-pow(p.x - 0.24 * (1.0 - along), 2.0) * 8.0);
        float coma = exp(-(p.x * p.x * 8.0 + pow((i.uv.y - 0.93) * 11.0, 2.0)));
        float3 col = i.colB * ion * 1.15 + float3(1.22, 0.98, 0.68) * dust * 0.65 + i.colA * coma * 1.95;
        float alpha = clamp(ion + dust * 0.8 + coma, 0.0, 1.0);
        return float4(sanitizeColor(col * i.energy), alpha);
    }

    if (r2 > 1.0) discard;
    float spCore = exp(-r2 * 11.0);
    float spCross = exp(-abs(p.x) * 9.0) * exp(-abs(p.y) * 2.5) + exp(-abs(p.y) * 9.0) * exp(-abs(p.x) * 2.5);
    float3 spCol = lerp(i.colA, i.colB, spCore) * (spCore + spCross * 0.80) * i.energy;
    return float4(sanitizeColor(spCol), clamp((spCore + spCross * 0.55) * i.misc.y, 0.0, 1.0));
}
