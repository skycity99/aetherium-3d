#pragma once

namespace shaders {

inline const char* kChristmasVS_Part1 = R"GLSL(
struct ChristmasEntity {
    vec4 posScale;
    vec4 dirPhase;
    vec4 colorA;
    vec4 colorB;
    vec4 extra;
};

layout(std430, binding = 4) readonly buffer ChristmasEntities {
    ChristmasEntity entities[];
};

uniform mat4 uViewProj;
uniform vec3 uCamPos;
uniform float uTime;
uniform uint uVertStride;

out vec3 vNormal;
out vec2 vUV;
out vec3 vWorldPos;
out vec3 vColA;
out vec3 vColB;
out float vType;
out float vPart;
out float vEnergy;
out vec4 vMisc;

void xmasQuadCorner(uint qTri, uint triV, out vec2 q) {
    if (qTri == 0u) {
        if (triV == 0u) q = vec2(0.0, 0.0);
        else if (triV == 1u) q = vec2(1.0, 0.0);
        else q = vec2(1.0, 1.0);
    } else {
        if (triV == 0u) q = vec2(0.0, 0.0);
        else if (triV == 1u) q = vec2(1.0, 1.0);
        else q = vec2(0.0, 1.0);
    }
}

void xmasBoxTri(vec3 c, vec3 hs, uint boxTri, uint triV, out vec3 outP, out vec3 outN, out vec2 outUV) {
    uint face = boxTri / 2u;
    vec2 q; xmasQuadCorner(boxTri & 1u, triV, q);
    outUV = q;
    vec2 s = q * 2.0 - 1.0;
    if (face == 0u)      { outP = c + vec3( s.x * hs.x,  s.y * hs.y,  hs.z); outN = vec3( 0.0,  0.0,  1.0); }
    else if (face == 1u) { outP = c + vec3(-s.x * hs.x,  s.y * hs.y, -hs.z); outN = vec3( 0.0,  0.0, -1.0); }
    else if (face == 2u) { outP = c + vec3( hs.x,  s.y * hs.y, -s.x * hs.z); outN = vec3( 1.0,  0.0,  0.0); }
    else if (face == 3u) { outP = c + vec3(-hs.x,  s.y * hs.y,  s.x * hs.z); outN = vec3(-1.0,  0.0,  0.0); }
    else if (face == 4u) { outP = c + vec3( s.x * hs.x,  hs.y, -s.y * hs.z); outN = vec3( 0.0,  1.0,  0.0); }
    else                 { outP = c + vec3( s.x * hs.x, -hs.y,  s.y * hs.z); outN = vec3( 0.0, -1.0,  0.0); }
}

void xmasPyramidTri(vec3 baseC, float rx, float rz, float h, uint seg, uint triV, out vec3 outP, out vec3 outN, out vec2 outUV) {
    float a0 = float(seg) * (TAU / 4.0);
    float a1 = float(seg + 1u) * (TAU / 4.0);
    float am = 0.5 * (a0 + a1);
    if (triV == 0u) { outP = baseC + vec3(0.0, h, 0.0); outUV = vec2(0.5, 1.0); }
    else if (triV == 1u) { outP = baseC + vec3(cos(a0) * rx, 0.0, sin(a0) * rz); outUV = vec2(0.0, 0.0); }
    else { outP = baseC + vec3(cos(a1) * rx, 0.0, sin(a1) * rz); outUV = vec2(1.0, 0.0); }
    outN = normalize(vec3(cos(am), 0.45, sin(am)));
}

vec3 spherePt(float phi, float th) {
    float cp = cos(phi);
    return vec3(cp * cos(th), sin(phi), cp * sin(th));
}

// Smooth 16-triangle ellipsoid (4 bottom cap + 8 equator + 4 top cap) with analytical smooth normals
void xmasEllipsoid16(vec3 c, vec3 rad, uint triIdx, uint triV, out vec3 outP, out vec3 outN, out vec2 outUV) {
    vec3 u = vec3(0.0, 1.0, 0.0);
    if (triIdx < 4u) {
        float th0 = float(triIdx) * (TAU / 4.0);
        float th1 = float(triIdx + 1u) * (TAU / 4.0);
        float phi = -0.52;
        if (triV == 0u)      { u = vec3(0.0, -1.0, 0.0); outUV = vec2(0.5, 0.0); }
        else if (triV == 1u) { u = spherePt(phi, th1);   outUV = vec2(1.0, 0.25); }
        else                 { u = spherePt(phi, th0);   outUV = vec2(0.0, 0.25); }
    } else if (triIdx < 12u) {
        uint qId = triIdx - 4u;
        uint sec = qId / 2u;
        float th0 = float(sec) * (TAU / 4.0);
        float th1 = float(sec + 1u) * (TAU / 4.0);
        vec2 q; xmasQuadCorner(qId & 1u, triV, q);
        float th = mix(th0, th1, q.x);
        float phi = mix(-0.52, 0.52, q.y);
        u = spherePt(phi, th);
        outUV = vec2(q.x, 0.25 + q.y * 0.5);
    } else {
        uint sec = triIdx - 12u;
        float th0 = float(sec) * (TAU / 4.0);
        float th1 = float(sec + 1u) * (TAU / 4.0);
        float phi = 0.52;
        if (triV == 0u)      { u = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5, 1.0); }
        else if (triV == 1u) { u = spherePt(phi, th0);  outUV = vec2(0.0, 0.75); }
        else                 { u = spherePt(phi, th1);  outUV = vec2(1.0, 0.75); }
    }
    outP = c + u * rad;
    outN = normalize(u / max(rad, vec3(0.01)));
}

// Smooth 12-triangle ellipsoid (6 top + 6 bottom smooth dome)
void xmasEllipsoid12(vec3 c, vec3 rad, uint triIdx, uint triV, out vec3 outP, out vec3 outN, out vec2 outUV) {
    bool isTop = (triIdx < 6u);
    uint sec = triIdx % 6u;
    float th0 = float(sec) * (TAU / 6.0);
    float th1 = float(sec + 1u) * (TAU / 6.0);
    vec3 u;
    if (triV == 0u) {
        u = vec3(0.0, isTop ? 1.0 : -1.0, 0.0);
        outUV = vec2(0.5, isTop ? 1.0 : 0.0);
    } else if (triV == 1u) {
        u = spherePt(0.0, isTop ? th0 : th1);
        outUV = vec2(0.0, 0.5);
    } else {
        u = spherePt(0.0, isTop ? th1 : th0);
        outUV = vec2(1.0, 0.5);
    }
    outP = c + u * rad;
    outN = normalize(u / max(rad, vec3(0.01)));
}

void getTreeVertex(vec3 sway, float aspect, float phase, uint triId, uint triV,
                   out vec3 outP, out vec3 outN, out vec2 outUV, out float outPart) {
    outP = vec3(0.0); outN = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5); outPart = 1.0;
    if (triId < 4u) {
        float a0 = float(triId) * (TAU / 4.0);
        float a1 = float(triId + 1u) * (TAU / 4.0);
        float am = 0.5 * (a0 + a1);
        float r0 = 0.08 * aspect, r1 = 0.04 * aspect;
        if (triV == 0u)      { outP = vec3(cos(a0) * r0, 0.0, sin(a0) * r0); outUV = vec2(0.0, 0.0); }
        else if (triV == 1u) { outP = vec3(cos(a1) * r0, 0.0, sin(a1) * r0); outUV = vec2(1.0, 0.0); }
        else                 { outP = vec3(cos(am) * r1, 0.22, sin(am) * r1); outUV = vec2(0.5, 1.0); }
        outN = normalize(vec3(cos(am), 0.2, sin(am)));
        outPart = 0.0;
        return;
    }
    if (triId < 44u) {
        // 5 lush scalloped 8-sided pine tiers
        uint tIdx = triId - 4u;
        uint tier = tIdx / 8u;
        uint seg = tIdx % 8u;
        float baseY = 0.11 + float(tier) * 0.165;
        float topY = baseY + 0.27;
        float rad = (0.46 - float(tier) * 0.075) * aspect;
        float a0 = float(seg) * (TAU / 8.0) + float(tier) * 0.39;
        float a1 = float(seg + 1u) * (TAU / 8.0) + float(tier) * 0.39;
        float dip0 = -0.024 * (1.0 - float(tier) * 0.12);
        float dip1 = -0.024 * (1.0 - float(tier) * 0.12);
        float bendT = topY * topY;
        float bendB = baseY * baseY;
        float am = 0.5 * (a0 + a1);
        if (triV == 0u) {
            outP = vec3(sway.x * bendT, topY, sway.z * bendT);
            outN = normalize(vec3(cos(am), 0.55, sin(am)));
            outUV = vec2(0.5, 1.0);
        } else if (triV == 1u) {
            outP = vec3(cos(a0) * rad + sway.x * bendB, baseY + dip0, sin(a0) * rad + sway.z * bendB);
            outN = normalize(vec3(cos(a0), 0.38, sin(a0)));
            outUV = vec2(0.0, 0.0);
        } else {
            outP = vec3(cos(a1) * rad + sway.x * bendB, baseY + dip1, sin(a1) * rad + sway.z * bendB);
            outN = normalize(vec3(cos(a1), 0.38, sin(a1)));
            outUV = vec2(1.0, 0.0);
        }
        outPart = 1.0;
        return;
    }
    uint sTri = triId - 44u; // 4-point 3D rotating golden star
    vec3 starC = vec3(sway.x, 1.03, sway.z);
    float rot = phase * 0.35 + uTime * 1.1;
    float c = cos(rot), s = sin(rot);
    float arm = float(sTri) * (TAU / 4.0);
    vec3 p;
    if (triV == 0u) p = vec3(0.0, 0.0, 0.0);
    else if (triV == 1u) p = vec3(cos(arm) * 0.095, sin(arm) * 0.095, 0.02);
    else p = vec3(cos(arm + 0.78) * 0.036, sin(arm + 0.78) * 0.036, -0.02);
    outP = starC + vec3(p.x * c - p.z * s, p.y, p.x * s + p.z * c);
    outN = vec3(0.0, 0.0, 1.0);
    outUV = vec2(0.5, 0.8);
    outPart = 2.0;
}

void getCabinVertex(float aspect, uint triId, uint triV, out vec3 outP, out vec3 outN, out vec2 outUV, out float outPart) {
    outP = vec3(0.0); outN = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5); outPart = 0.0;
    float hw = 0.65 * aspect, hh = 0.38, hd = 0.52;
    if (triId < 8u) {
        uint wall = triId / 2u;
        vec2 q; xmasQuadCorner(triId & 1u, triV, q);
        vec2 s = q * 2.0 - 1.0;
        if (wall == 0u)      { outP = vec3(s.x * hw, q.y * hh * 2.0, hd);   outN = vec3(0,0,1); }
        else if (wall == 1u) { outP = vec3(-s.x * hw, q.y * hh * 2.0, -hd); outN = vec3(0,0,-1); }
        else if (wall == 2u) { outP = vec3(hw, q.y * hh * 2.0, -s.x * hd);  outN = vec3(1,0,0); }
        else                 { outP = vec3(-hw, q.y * hh * 2.0, s.x * hd);  outN = vec3(-1,0,0); }
        outUV = q; outPart = 0.0;
    } else if (triId < 14u) {
        if (triId < 12u) {
            uint side = (triId - 8u) / 2u;
            vec2 q; xmasQuadCorner(triId & 1u, triV, q);
            float xE = hw + 0.18, zE = hd + 0.18;
            float sgn = (side == 0u) ? 1.0 : -1.0;
            outP = vec3(mix(-xE, xE, q.x), mix(hh * 1.88, hh * 3.38, q.y), sgn * mix(zE, 0.0, q.y));
            outN = normalize(vec3(0.0, 0.72, sgn * 0.70));
            outUV = q; outPart = 1.0;
        } else {
            float zSgn = (triId == 12u) ? 1.0 : -1.0;
            if (triV == 0u) outP = vec3(-hw, hh * 2.0, zSgn * hd);
            else if (triV == 1u) outP = vec3(hw, hh * 2.0, zSgn * hd);
            else outP = vec3(0.0, hh * 3.30, zSgn * hd);
            outN = vec3(0.0, 0.0, zSgn);
            outUV = vec2(0.5); outPart = 0.0;
        }
    } else if (triId < 20u) {
        xmasBoxTri(vec3(0.42 * aspect, hh * 2.95, -0.22), vec3(0.11, 0.34, 0.11), triId - 14u, triV, outP, outN, outUV);
        outPart = 2.0;
    } else if (triId < 30u) {
        uint win = (triId - 20u) / 2u;
        vec2 q; xmasQuadCorner(triId & 1u, triV, q);
        vec2 s = (q - 0.5) * 0.28;
        if (win == 0u)      { outP = vec3(-0.34 * aspect + s.x, 0.42 + s.y, hd + 0.015); outN = vec3(0,0,1); }
        else if (win == 1u) { outP = vec3( 0.34 * aspect + s.x, 0.42 + s.y, hd + 0.015); outN = vec3(0,0,1); }
        else if (win == 2u) { outP = vec3( hw + 0.015, 0.44 + s.y, s.x);                outN = vec3(1,0,0); }
        else if (win == 3u) { outP = vec3(-hw - 0.015, 0.44 + s.y, s.x);                outN = vec3(-1,0,0); }
        else                { outP = vec3(s.x * 0.75, 0.98 + s.y * 0.75, hd + 0.015);   outN = vec3(0,0,1); }
        outUV = q; outPart = 3.0;
    } else if (triId < 36u) {
        vec2 q; xmasQuadCorner(triId & 1u, triV, q);
        if (triId < 32u) {
            outP = vec3((q.x - 0.5) * 0.24, q.y * 0.46, hd + 0.014);
            outN = vec3(0,0,1); outUV = q; outPart = 4.0;
        } else if (triId < 34u) {
            outP = vec3((q.x - 0.5) * 0.11, 0.28 + q.y * 0.12, hd + 0.022);
            outN = vec3(0,0,1); outUV = q; outPart = 3.0;
        } else {
            outP = vec3((q.x - 0.5) * 0.18, 0.27 + (q.y - 0.5) * 0.18, hd + 0.026);
            outN = vec3(0,0,1); outUV = q; outPart = 6.0;
        }
    } else {
        // 12 glistening roof-eave icicles
        uint ic = triId - 36u;
        float xIc = mix(-hw - 0.10, hw + 0.10, (float(ic) + 0.5) / 12.0);
        float icLen = 0.09 + 0.06 * fract(float(ic) * 0.37);
        if (triV == 0u)      outP = vec3(xIc - 0.024, hh * 1.88, hd + 0.16);
        else if (triV == 1u) outP = vec3(xIc + 0.024, hh * 1.88, hd + 0.16);
        else                 outP = vec3(xIc, hh * 1.88 - icLen, hd + 0.16);
        outN = vec3(0.0, 0.0, 1.0);
        outUV = vec2(0.5, 0.0); outPart = 7.0;
    }
}
)GLSL";

inline const char* kChristmasVS_Part2 = R"GLSL(
void getPropVertex(float subStyle, float phase, float isCandy, uint triId, uint triV,
                   out vec3 outP, out vec3 outN, out vec2 outUV, out float outPart) {
    outP = vec3(0.0); outN = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5); outPart = 0.0;
    if (subStyle < 0.5) {
        if (triId < 12u) {
            xmasBoxTri(vec3(0.0, 0.42, 0.0), vec3(0.45, 0.42, 0.45), triId, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 24u) {
            xmasBoxTri(vec3(0.0, 0.42, 0.0), vec3(0.47, 0.44, 0.10), triId - 12u, triV, outP, outN, outUV);
            outPart = 1.0;
        } else if (triId < 36u) {
            xmasBoxTri(vec3(0.0, 0.42, 0.0), vec3(0.10, 0.44, 0.47), triId - 24u, triV, outP, outN, outUV);
            outPart = 1.0;
        } else {
            xmasEllipsoid12(vec3(0.0, 0.90, 0.0), vec3(0.26, 0.12, 0.14), triId - 36u, triV, outP, outN, outUV);
            outPart = 1.0;
        }
    } else if (subStyle < 1.5) {
        float sway = sin(phase) * 0.025;
        if (triId < 16u) {
            xmasEllipsoid16(vec3(0.0, 0.25, 0.0), vec3(0.32, 0.26, 0.32), triId, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 28u) {
            xmasEllipsoid12(vec3(sway, 0.62, 0.0), vec3(0.21, 0.19, 0.21), triId - 16u, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 34u) {
            xmasBoxTri(vec3(sway, 0.46, 0.0), vec3(0.23, 0.045, 0.23), triId - 28u, triV, outP, outN, outUV);
            outPart = 1.0;
        } else if (triId < 42u) {
            xmasBoxTri(vec3(sway, 0.85, 0.0), vec3(0.14, 0.11, 0.14), triId - 34u, triV, outP, outN, outUV);
            outPart = 2.0;
        } else if (triId < 46u) {
            xmasPyramidTri(vec3(sway, 0.61, 0.20), 0.04, 0.04, 0.18, triId - 42u, triV, outP, outN, outUV);
            outP = vec3(sway + (outP.x - sway), 0.61 + (outP.z), 0.20 + (outP.y - 0.61));
            outPart = 3.0;
        } else {
            vec2 q; xmasQuadCorner((triId - 46u) & 1u, triV, q);
            outP = vec3(sway + 0.14 + (q.x - 0.5) * 0.10, 0.45 - q.y * 0.22, 0.21);
            outN = vec3(0,0,1); outUV = q; outPart = 1.0;
        }
    } else if (subStyle < 2.5) {
        if (isCandy > 0.5) {
            // Curved 3D Candy Cane hook (12 quads front + 12 quads back = 48 tris)
            uint seg = (triId % 24u) / 2u;
            bool isBack = (triId >= 24u);
            vec2 q; xmasQuadCorner(triId & 1u, triV, q);
            float t0 = float(seg) / 12.0;
            float t1 = float(seg + 1u) / 12.0;
            float tt = mix(t0, t1, q.y);
            vec2 ctr = (tt < 0.62)
                     ? vec2(0.0, tt / 0.62 * 0.72)
                     : vec2(0.16 - cos((tt - 0.62) / 0.38 * PI) * 0.16, 0.72 + sin((tt - 0.62) / 0.38 * PI) * 0.18);
            float w = 0.068 * (q.x - 0.5) * 2.0;
            outP = vec3(ctr.x + w, ctr.y, isBack ? -0.045 : 0.045);
            outN = vec3(0.0, 0.0, isBack ? -1.0 : 1.0);
            outUV = vec2(q.x, tt * 6.0);
            outPart = 4.0;
        } else {
            if (triId < 16u) {
                xmasEllipsoid16(vec3(0.0, 0.0, 0.0), vec3(0.38, 0.40, 0.38), triId, triV, outP, outN, outUV);
                outPart = 0.0;
            } else {
                xmasBoxTri(vec3(0.0, 0.42, 0.0), vec3(0.10, 0.07, 0.10), (triId - 16u) % 12u, triV, outP, outN, outUV);
                outPart = 1.0;
            }
        }
    } else {
        // Graceful Slender Victorian Streetlamp (thin post + curved crook + small lantern)
        if (triId < 12u) {
            xmasBoxTri(vec3(0.0, 0.46, 0.0), vec3(0.022, 0.46, 0.022), triId, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 24u) {
            xmasBoxTri(vec3(0.0, 0.05, 0.0), vec3(0.065, 0.05, 0.065), triId - 12u, triV, outP, outN, outUV);
            outPart = 0.0;
        } else if (triId < 36u) {
            xmasEllipsoid12(vec3(0.0, 0.96, 0.0), vec3(0.072, 0.088, 0.072), triId - 24u, triV, outP, outN, outUV);
            outPart = 1.0;
        } else if (triId < 44u) {
            xmasPyramidTri(vec3(0.0, 1.03, 0.0), 0.10, 0.10, 0.08, (triId - 36u) % 4u, triV, outP, outN, outUV);
            outPart = 0.0;
        } else {
            xmasBoxTri(vec3(0.0, 0.72, 0.0), vec3(0.045, 0.04, 0.045), (triId - 44u) * 2u, triV, outP, outN, outUV);
            outPart = 2.0;
        }
    }
}

void getSantaSleighVertex(float phase, uint triId, uint triV, out vec3 outP, out vec3 outN, out vec2 outUV, out float outPart) {
    outP = vec3(0.0); outN = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5); outPart = 0.0;
    if (triId < 8u) {
        uint side = triId / 4u;
        float sx = (side == 0u) ? -0.42 : 0.42;
        xmasBoxTri(vec3(sx, -0.25, 0.05), vec3(0.032, 0.042, 0.80), (triId % 4u) * 2u, triV, outP, outN, outUV);
        outPart = 1.0;
    } else if (triId < 20u) {
        xmasBoxTri(vec3(0.0, 0.02, -0.04), vec3(0.42, 0.22, 0.64), triId - 8u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 32u) {
        xmasEllipsoid12(vec3(0.0, 0.32, 0.08), vec3(0.22, 0.24, 0.22), triId - 20u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 40u) {
        if (triId < 36u) {
            xmasPyramidTri(vec3(0.0, 0.56, 0.08), 0.16, 0.16, 0.24, triId - 32u, triV, outP, outN, outUV);
            outPart = 0.0;
        } else {
            xmasBoxTri(vec3(0.0, 0.46, 0.24), vec3(0.11, 0.11, 0.06), (triId - 36u) * 2u, triV, outP, outN, outUV);
            outPart = 3.0;
        }
    } else if (triId < 46u) {
        xmasEllipsoid12(vec3(0.0, 0.26, -0.40), vec3(0.28, 0.24, 0.24), (triId - 40u) * 2u, triV, outP, outN, outUV);
        outPart = 3.0;
    } else {
        float sx = (triId == 46u) ? -0.18 : 0.18;
        float sway = sin(phase) * 0.04;
        if (triV == 0u) outP = vec3(sx, 0.26, 0.25);
        else if (triV == 1u) outP = vec3(sx * 0.5, 0.14 + sway, 1.55);
        else outP = vec3(sx * 0.5 + 0.03, 0.16 + sway, 1.55);
        outN = vec3(0.0, 1.0, 0.0);
        outPart = 1.0;
    }
}

void getDeerVertex(float subStyle, float phase, float lookTilt, uint triId, uint triV,
                   out vec3 outP, out vec3 outN, out vec2 outUV, out float outPart) {
    outP = vec3(0.0); outN = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5); outPart = 0.0;
    float stride = sin(phase);
    if (triId < 16u) {
        xmasEllipsoid16(vec3(0.0, 0.46, 0.0), vec3(0.19, 0.19, 0.46), triId, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 28u) {
        float lift = 0.70 + lookTilt * 0.22;
        xmasEllipsoid12(vec3(0.0, lift, 0.44), vec3(0.13, 0.14, 0.22), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 36u) {
        uint leg = (triId - 28u) / 2u;
        float lx = ((leg & 1u) == 0u) ? -0.13 : 0.13;
        float lz = (leg < 2u) ? 0.30 : -0.32;
        float swing = ((leg == 0u || leg == 3u) ? stride : -stride) * 0.22;
        vec2 q; xmasQuadCorner(triId & 1u, triV, q);
        outP = vec3(lx + (q.x - 0.5) * 0.075, q.y * 0.44, lz + (1.0 - q.y) * swing);
        outN = vec3(lx * 2.0, 0.2, 0.5); outUV = q; outPart = 0.0;
    } else if (triId < 44u) {
        uint ant = (triId - 36u) / 4u;
        float sgn = (ant == 0u) ? -1.0 : 1.0;
        float lift = 0.80 + lookTilt * 0.24;
        if (subStyle > 2.5) {
            if (triV == 0u) outP = vec3(sgn * 0.08, lift, 0.44);
            else if (triV == 1u) outP = vec3(sgn * 0.22, lift + 0.16, 0.40);
            else outP = vec3(sgn * 0.12, lift + 0.10, 0.46);
            outN = vec3(sgn * 0.5, 0.5, 0.5); outPart = 0.0;
        } else {
            uint seg = (triId - 36u) % 4u;
            vec3 base = vec3(sgn * 0.07, lift, 0.44);
            if (triV == 0u) outP = base + vec3(0.0, float(seg) * 0.07, 0.0);
            else if (triV == 1u) outP = base + vec3(sgn * (0.14 + float(seg) * 0.06), 0.28, -0.06 + float(seg) * 0.07);
            else outP = base + vec3(sgn * 0.18, 0.34, 0.05);
            outN = vec3(sgn * 0.4, 0.6, 0.4); outPart = 1.0;
        }
    } else {
        if (triId < 46u && subStyle < 0.5) {
            vec2 q; xmasQuadCorner(triId & 1u, triV, q);
            outP = vec3((q.x - 0.5) * 0.12, 0.68 + (q.y - 0.5) * 0.12, 0.67);
            outN = vec3(0,0,1); outUV = q; outPart = 2.0;
        } else {
            vec2 q; xmasQuadCorner(triId & 1u, triV, q);
            outP = vec3((q.x - 0.5) * 0.10, 0.50 + q.y * 0.12, -0.48 - q.y * 0.08);
            outN = vec3(0,0,-1); outUV = q; outPart = 3.0;
        }
    }
}
)GLSL";

inline const char* kChristmasVS_Part3 = R"GLSL(
void getBunnyVertex(float squash, float earWig, uint triId, uint triV,
                    out vec3 outP, out vec3 outN, out vec2 outUV, out float outPart) {
    outP = vec3(0.0); outN = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5); outPart = 0.0;
    float sy = clamp(squash, 0.72, 1.35);
    float sxz = 1.0 / sqrt(sy);
    if (triId < 16u) {
        xmasEllipsoid16(vec3(0.0, 0.24 * sy, -0.05), vec3(0.24 * sxz, 0.22 * sy, 0.30 * sxz), triId, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 28u) {
        xmasEllipsoid12(vec3(0.0, 0.48 * sy, 0.20), vec3(0.18 * sxz, 0.17 * sy, 0.18 * sxz), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 36u) {
        uint ear = (triId - 28u) / 4u;
        uint isInner = ((triId - 28u) % 4u) >= 2u ? 1u : 0u;
        float sgn = (ear == 0u) ? -1.0 : 1.0;
        vec2 q; xmasQuadCorner(triId & 1u, triV, q);
        float w = (isInner == 1u) ? 0.058 : 0.095;
        float zOff = (isInner == 1u) ? 0.015 : 0.0;
        outP = vec3(sgn * (0.09 + q.y * 0.05) + (q.x - 0.5) * w,
                    0.62 * sy + q.y * 0.42,
                    0.18 + zOff - q.y * (0.07 + earWig * 0.26));
        outN = vec3(sgn * 0.2, 0.2, 1.0);
        outUV = q; outPart = (isInner == 1u) ? 1.0 : 0.0;
    } else if (triId < 44u) {
        xmasEllipsoid12(vec3(0.0, 0.24 * sy, -0.36), vec3(0.11, 0.11, 0.11), (triId - 36u) % 12u, triV, outP, outN, outUV);
        outPart = 2.0;
    } else {
        uint feat = triId - 44u;
        if (feat < 2u) {
            float sgn = (feat == 0u) ? -1.0 : 1.0;
            vec3 c = vec3(sgn * 0.10, 0.52 * sy, 0.385);
            if (triV == 0u) outP = c + vec3(0.0, 0.038, 0.0);
            else if (triV == 1u) outP = c + vec3(-0.032, -0.022, 0.0);
            else outP = c + vec3(0.032, -0.022, 0.0);
            outN = vec3(0,0,1); outPart = 3.0;
        } else {
            vec2 q; xmasQuadCorner(feat & 1u, triV, q);
            outP = vec3((q.x - 0.5) * 0.07, 0.45 * sy + (q.y - 0.5) * 0.06, 0.39);
            outN = vec3(0,0,1); outUV = q; outPart = 1.0;
        }
    }
}

void getOwlVertex(float blinkOpen, float flightBlend, float phase, uint triId, uint triV,
                  out vec3 outP, out vec3 outN, out vec2 outUV, out float outPart) {
    outP = vec3(0.0); outN = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5); outPart = 0.0;
    if (triId < 16u) {
        xmasEllipsoid16(vec3(0.0, 0.34, 0.0), vec3(0.25, 0.31, 0.22), triId, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 28u) {
        xmasEllipsoid12(vec3(0.0, 0.68, 0.02), vec3(0.23, 0.18, 0.20), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 30u) {
        float sgn = (triId == 28u) ? -1.0 : 1.0;
        if (triV == 0u) outP = vec3(sgn * 0.16, 0.82, 0.04);
        else if (triV == 1u) outP = vec3(sgn * 0.28, 0.98, 0.0);
        else outP = vec3(sgn * 0.08, 0.85, 0.04);
        outN = vec3(0,0,1); outPart = 0.0;
    } else if (triId < 40u) {
        uint wSide = (triId - 30u) / 5u;
        float sgn = (wSide == 0u) ? -1.0 : 1.0;
        vec2 q; xmasQuadCorner((triId - 30u) & 1u, triV, q);
        float flap = sin(phase) * 0.52 * flightBlend;
        float spreadX = mix(0.24, 1.05, flightBlend);
        float wingY = mix(0.46 - q.y * 0.34, 0.46 + q.y * flap, flightBlend);
        float wingZ = mix(0.04 - q.y * 0.18, 0.04 - q.x * 0.26, flightBlend);
        outP = vec3(sgn * (0.20 + q.y * spreadX), wingY, wingZ);
        outN = vec3(0.0, 0.6, 0.8); outUV = q; outPart = 0.0;
    } else if (triId < 42u) {
        vec2 q; xmasQuadCorner(triId & 1u, triV, q);
        outP = vec3((q.x - 0.5) * 0.22, 0.14 - q.y * 0.22, -0.22 - q.y * 0.20);
        outN = vec3(0,0.4,-0.9); outUV = q; outPart = 0.0;
    } else if (triId < 44u) {
        vec3 c = vec3(0.0, 0.63, 0.24);
        if (triV == 0u) outP = c + vec3(0.0, -0.09, 0.07);
        else if (triV == 1u) outP = c + vec3(-0.05, 0.02, -0.02);
        else outP = c + vec3(0.05, 0.02, -0.02);
        outN = vec3(0,0,1); outPart = 1.0;
    } else {
        uint eye = (triId - 44u) / 2u;
        float sgn = (eye == 0u) ? -1.0 : 1.0;
        vec2 q; xmasQuadCorner((triId - 44u) & 1u, triV, q);
        float openH = mix(0.022, 0.135, clamp(blinkOpen, 0.0, 1.0));
        outP = vec3(sgn * 0.10 + (q.x - 0.5) * 0.135, 0.70 + (q.y - 0.5) * openH, 0.225);
        outN = vec3(0,0,1); outUV = q; outPart = 2.0;
    }
}

void getCritterMiscVertex(float subStyle, float tailWag, float phase, uint triId, uint triV,
                          out vec3 outP, out vec3 outN, out vec2 outUV, out float outPart) {
    outP = vec3(0.0); outN = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5); outPart = 0.0;
    if (triId < 16u) {
        vec3 bodySize = (subStyle < 0.5) ? vec3(0.18, 0.18, 0.42)
                      : ((subStyle < 1.5) ? vec3(0.15, 0.16, 0.24) : vec3(0.20, 0.24, 0.28));
        xmasEllipsoid16(vec3(0.0, 0.28, 0.0), bodySize, triId, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 28u) {
        vec3 hPos = (subStyle < 0.5) ? vec3(0.0, 0.48, 0.40) : vec3(0.0, 0.50, 0.22);
        xmasEllipsoid12(hPos, vec3(0.15, 0.15, 0.18), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 32u) {
        uint ear = (triId - 28u) / 2u;
        float sgn = (ear == 0u) ? -1.0 : 1.0;
        vec3 base = (subStyle < 0.5) ? vec3(sgn * 0.08, 0.58, 0.36) : vec3(sgn * 0.08, 0.60, 0.18);
        if (triV == 0u) outP = base + vec3(0.0, 0.16, 0.0);
        else if (triV == 1u) outP = base + vec3(-0.05, 0.0, 0.04);
        else outP = base + vec3(0.05, 0.0, -0.04);
        outN = vec3(0,0,1); outPart = 1.0;
    } else if (triId < 40u) {
        uint leg = (triId - 32u) / 2u;
        float lx = ((leg & 1u) == 0u) ? -0.11 : 0.11;
        float lz = (leg < 2u) ? 0.22 : -0.22;
        float swing = sin(phase + float(leg) * 1.5) * 0.08;
        vec2 q; xmasQuadCorner(triId & 1u, triV, q);
        outP = vec3(lx + (q.x - 0.5) * 0.07, q.y * 0.22, lz + swing);
        outN = vec3(lx, 0.2, 0.5); outUV = q; outPart = 0.0;
    } else {
        vec2 q; xmasQuadCorner((triId - 40u) & 1u, triV, q);
        float wag = tailWag * 0.30 * q.y;
        if (subStyle > 0.5 && subStyle < 1.5) {
            outP = vec3((q.x - 0.5) * 0.24 + wag * 0.4, 0.28 + q.y * 0.48, -0.24 - sin(q.y * PI) * 0.22);
        } else {
            outP = vec3((q.x - 0.5) * 0.20 + wag, 0.28 + q.y * 0.24, -0.34 - q.y * 0.52);
        }
        outN = vec3(0.0, 0.6, -0.8); outUV = q; outPart = 2.0;
    }
}

void getRobinVertex(float isFlying, float phase, uint triId, uint triV,
                    out vec3 outP, out vec3 outN, out vec2 outUV, out float outPart) {
    outP = vec3(0.0); outN = vec3(0.0, 1.0, 0.0); outUV = vec2(0.5); outPart = 0.0;
    if (triId < 16u) {
        xmasEllipsoid16(vec3(0.0, 0.18, 0.0), vec3(0.16, 0.16, 0.22), triId, triV, outP, outN, outUV);
        outPart = (outN.z > 0.2 && outN.y < 0.3) ? 1.0 : 0.0;
    } else if (triId < 28u) {
        xmasEllipsoid12(vec3(0.0, 0.30, 0.14), vec3(0.11, 0.11, 0.12), triId - 16u, triV, outP, outN, outUV);
        outPart = 0.0;
    } else if (triId < 40u) {
        uint wSide = (triId - 28u) / 6u;
        float sgn = (wSide == 0u) ? -1.0 : 1.0;
        vec2 q; xmasQuadCorner((triId - 28u) & 1u, triV, q);
        float flap = sin(phase) * 0.42 * isFlying;
        outP = vec3(sgn * (0.14 + q.y * mix(0.06, 0.55, isFlying)), 0.22 + q.y * flap, -q.x * 0.20);
        outN = vec3(0.0, 0.8, 0.4); outUV = q; outPart = 0.0;
    } else {
        vec2 q; xmasQuadCorner(triId & 1u, triV, q);
        outP = vec3((q.x - 0.5) * 0.10, 0.20 + q.y * 0.08, -0.22 - q.y * 0.26);
        outN = vec3(0,0.4,-0.9); outUV = q; outPart = 0.0;
    }
}

void main() {
    uint stride = max(uVertStride, 12u);
    uint vid = uint(gl_VertexID);
    uint instId = vid / stride;
    uint vIdx   = vid % stride;
    uint triId  = vIdx / 3u;
    uint triV   = vIdx % 3u;

    ChristmasEntity e = entities[instId];
    float eType = e.colorA.w;
    float scale = e.posScale.w;
    float phase = e.dirPhase.w;
    float seed  = e.extra.w;

    vec3 lp = vec3(0.0), ln = vec3(0.0, 1.0, 0.0);
    vec2 luv = vec2(0.5);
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
        vec2 q; xmasQuadCorner(triId & 1u, triV, q);
        float w = (eType >= 11.5 && eType < 13.5) ? (eType > 12.5 ? 6.5 : 5.2) : 0.5;
        vec2 s = (q - 0.5) * 2.0;
        if (eType >= 11.5 && eType < 13.5) {
            lp = vec3(s.x * 0.45, (q.y - 0.92) * w, 0.0);
        } else {
            lp = vec3(s.x * 0.5, s.y * 0.5, 0.0);
        }
        luv = q; lpart = 0.0;
    }

    vec3 worldP;
    vec3 worldN;
    if (eType < 0.5) {
        worldP = e.posScale.xyz + lp * scale;
        worldN = ln;
    } else if (eType < 8.5) {
        vec3 fwd = normalize(e.dirPhase.xyz + vec3(0.0, 0.0, 1e-5));
        vec3 upRef = (abs(fwd.y) > 0.94) ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
        vec3 right = normalize(cross(upRef, fwd));
        vec3 up = cross(fwd, right);
        float roll = (eType > 2.5 && eType < 3.5) || (eType > 5.5 && eType < 6.5) ? e.extra.x : 0.0;
        float cr = cos(roll), sr = sin(roll);
        vec3 rRoll = right * cr + up * sr;
        vec3 uRoll = -right * sr + up * cr;
        worldP = e.posScale.xyz + (rRoll * lp.x + uRoll * lp.y + fwd * lp.z) * scale;
        worldN = normalize(rRoll * ln.x + uRoll * ln.y + fwd * ln.z);
    } else if (eType >= 11.5 && eType < 13.5) {
        vec3 dir = normalize(e.dirPhase.xyz + vec3(1e-5, 0.0, 0.0));
        vec3 toCam = normalize(uCamPos - e.posScale.xyz);
        vec3 perp = normalize(cross(dir, toCam) + vec3(0.0, 1e-5, 0.0));
        worldP = e.posScale.xyz + (perp * lp.x + dir * lp.y) * scale;
        worldN = toCam;
    } else if (eType > 8.5 && eType < 9.5 && e.extra.y > 1.5 && e.extra.y < 2.5) {
        // Horizontal ground warm snow light pool
        worldP = e.posScale.xyz + vec3(lp.x, 0.02, lp.y) * scale;
        worldN = vec3(0.0, 1.0, 0.0);
    } else {
        vec3 toCam = normalize(uCamPos - e.posScale.xyz);
        vec3 right = normalize(cross(vec3(0.0, 1.0, 0.0), toCam) + vec3(1e-5, 0.0, 0.0));
        vec3 up = cross(toCam, right);
        float rot = (eType > 9.5 && eType < 10.5) ? phase : 0.0;
        float cr = cos(rot), sr = sin(rot);
        vec3 rR = right * cr + up * sr;
        vec3 uR = -right * sr + up * cr;
        worldP = e.posScale.xyz + (rR * lp.x + uR * lp.y) * scale;
        worldN = toCam;
    }

    gl_Position = uViewProj * vec4(worldP, 1.0);
    vNormal = worldN;
    vUV = luv;
    vWorldPos = worldP;
    vColA = e.colorA.rgb;
    vColB = e.colorB.rgb;
    vType = eType;
    vPart = lpart;
    vEnergy = e.colorB.w;
    vMisc = vec4(e.extra.y, e.extra.z, seed, phase);
}
)GLSL";

inline const char* kChristmasFS = R"GLSL(
in vec3 vNormal;
in vec2 vUV;
in vec3 vWorldPos;
in vec3 vColA;
in vec3 vColB;
in float vType;
in float vPart;
in float vEnergy;
in vec4 vMisc;

uniform vec3 uCamPos;
uniform float uTime;

out vec4 FragColor;

void main() {
    vec3 V = normalize(uCamPos - vWorldPos);
    vec3 N = normalize(vNormal);
    float ndotv = abs(dot(N, V));
    float fresnel = pow(clamp(1.0 - ndotv, 0.0, 1.0), 2.1);
    vec3 Lmoon = normalize(vec3(-0.35, 0.85, 0.40));
    vec3 Lwarm = normalize(vec3(0.25, 0.25, 0.85));
    float diff = 0.36 + 0.46 * clamp(abs(dot(N, Lmoon)), 0.0, 1.0)
               + 0.30 * clamp(abs(dot(N, Lwarm)), 0.0, 1.0);

    if (vType < 0.5) {
        if (vPart < 0.5) {
            FragColor = vec4(sanitizeColor(vec3(0.24, 0.13, 0.08) * diff), 1.0);
            return;
        }
        if (vPart > 1.5) {
            float glow = 1.0 + 0.35 * sin(uTime * 3.5 + vMisc.z * 12.0);
            FragColor = vec4(sanitizeColor(vColB * (1.45 + fresnel * 0.7) * glow), 1.0);
            return;
        }
        float needle = 0.82 + 0.18 * sin(vWorldPos.y * 28.0 + vWorldPos.x * 16.0);
        float snowRim = smoothstep(0.28, 0.0, vUV.y) * 0.75 + fresnel * 0.28;
        vec3 pine = mix(vColA * 0.72 * needle, vec3(0.84, 0.94, 1.08), clamp(snowRim, 0.0, 0.88));
        // Subtle neon fairy-rim glow blending storybook & glowing look
        pine += vec3(0.06, 0.38, 0.22) * fresnel * 0.45;
        FragColor = vec4(sanitizeColor(pine * diff * vEnergy), 1.0);
        return;
    }

    if (vType < 1.5) {
        if (vPart < 0.5) {
            float logStripes = 0.80 + 0.20 * sin(vUV.y * 34.0);
            FragColor = vec4(sanitizeColor(vColA * logStripes * diff), 1.0);
            return;
        }
        if (vPart < 1.5) {
            vec3 roofSnow = mix(vec3(0.76, 0.86, 1.00), vec3(1.06, 1.10, 1.18), fresnel * 0.5 + 0.35);
            FragColor = vec4(sanitizeColor(roofSnow * (0.58 + 0.45 * diff)), 1.0);
            return;
        }
        if (vPart < 2.5) {
            FragColor = vec4(sanitizeColor(vec3(0.36, 0.28, 0.30) * diff), 1.0);
            return;
        }
        if (vPart < 3.5) {
            vec2 g = abs(fract(vUV * 2.0) - 0.5);
            float mullion = smoothstep(0.42, 0.48, max(g.x, g.y));
            vec3 wCol = mix(vColB * 1.55, vec3(0.20, 0.10, 0.06), mullion * 0.80);
            FragColor = vec4(sanitizeColor(wCol * vEnergy), 1.0);
            return;
        }
        if (vPart < 4.5) {
            FragColor = vec4(sanitizeColor(vec3(0.36, 0.14, 0.10) * diff), 1.0);
            return;
        }
        if (vPart > 6.5) {
            FragColor = vec4(sanitizeColor(vec3(0.72, 0.94, 1.18) * (0.85 + fresnel * 0.7)), 1.0);
            return;
        }
        vec2 p = vUV * 2.0 - 1.0;
        float ring = smoothstep(0.92, 0.70, length(p)) * smoothstep(0.32, 0.48, length(p));
        if (ring < 0.1) discard;
        vec3 wreathCol = (sin(atan(p.y, p.x) * 6.0) > 0.72) ? vec3(1.15, 0.14, 0.18) : vec3(0.10, 0.56, 0.22);
        FragColor = vec4(sanitizeColor(wreathCol * 1.1), 1.0);
        return;
    }

    if (vType < 2.5) {
        float sub = vMisc.x;
        if (sub > 0.5 && sub < 1.5) {
            if (vPart < 0.5) {
                FragColor = vec4(sanitizeColor(vec3(0.92, 0.96, 1.05) * (0.70 + 0.42 * diff + fresnel * 0.35)), 1.0);
            } else if (vPart < 1.5) {
                FragColor = vec4(sanitizeColor(vColB * diff * 1.25), 1.0);
            } else if (vPart < 2.5) {
                FragColor = vec4(sanitizeColor(vec3(0.08, 0.08, 0.12) * diff), 1.0);
            } else {
                FragColor = vec4(sanitizeColor(vec3(1.10, 0.44, 0.06) * 1.30), 1.0);
            }
            return;
        }
        if (sub >= 1.5 && sub < 2.5 && vPart > 3.5) {
            float stripe = step(0.5, fract(vUV.y + vUV.x * 0.5));
            vec3 caneCol = mix(vec3(1.05, 0.10, 0.14), vec3(1.02, 1.02, 1.06), stripe);
            FragColor = vec4(sanitizeColor(caneCol * (0.78 + 0.40 * diff + fresnel * 0.35)), 1.0);
            return;
        }
        if (sub >= 2.5 && vPart > 0.5) {
            vec3 col = (vPart > 1.5) ? vec3(1.05, 0.14, 0.18) : vColB * (1.50 + fresnel * 0.6);
            FragColor = vec4(sanitizeColor(col), 1.0);
            return;
        }
        vec3 col = (vPart > 0.5) ? vColB : vColA;
        float spec = pow(max(0.0, dot(reflect(-Lmoon, N), V)), 16.0) * 0.55;
        FragColor = vec4(sanitizeColor(col * (0.75 + 0.45 * diff + fresnel * 0.40) * vEnergy + vec3(spec)), 1.0);
        return;
    }

    if (vType < 3.5) {
        vec3 col = (vPart < 0.5) ? vColA : ((vPart < 1.5) ? vColB : ((vPart < 2.5) ? vec3(1.00, 0.80, 0.68) : vec3(0.98, 0.98, 1.04)));
        float boost = (vPart > 0.5 && vPart < 1.5) ? 1.40 : 1.10;
        FragColor = vec4(sanitizeColor(col * (0.68 + 0.45 * diff) * boost), 1.0);
        return;
    }

    if (vType < 4.5) {
        if (vPart > 1.5 && vPart < 2.5) {
            FragColor = vec4(sanitizeColor(vec3(1.85, 0.14, 0.18)), 1.0);
            return;
        }
        vec3 col = (vPart < 0.5) ? vColA : ((vPart < 1.5) ? vec3(0.76, 0.64, 0.46) : vColB);
        if (vMisc.x > 2.5 && vPart < 0.5) {
            float spot = step(0.78, sin(vUV.x * 26.0) * sin(vUV.y * 20.0));
            col = mix(col, vec3(0.98, 0.94, 0.84), spot * 0.65);
        }
        FragColor = vec4(sanitizeColor(col * (0.65 + 0.48 * diff + fresnel * 0.28)), 1.0);
        return;
    }

    if (vType < 5.5) {
        if (vPart > 2.5) {
            vec2 p = vUV * 2.0 - 1.0;
            float sparkle = exp(-dot(p - vec2(0.3, 0.3), p - vec2(0.3, 0.3)) * 14.0);
            FragColor = vec4(sanitizeColor(vec3(0.04, 0.03, 0.05) + vec3(1.1, 1.1, 1.2) * sparkle), 1.0);
            return;
        }
        vec3 col = (vPart < 0.5) ? vColA : ((vPart < 1.5) ? vColB : vec3(1.04, 1.04, 1.08));
        FragColor = vec4(sanitizeColor(col * (0.72 + 0.42 * diff + fresnel * 0.35)), 1.0);
        return;
    }

    if (vType < 6.5) {
        if (vPart > 0.5 && vPart < 1.5) {
            FragColor = vec4(sanitizeColor(vec3(1.10, 0.72, 0.14) * diff), 1.0);
            return;
        }
        if (vPart > 1.5) {
            float openAmt = vMisc.x;
            vec2 p = vUV * 2.0 - 1.0;
            float r2 = dot(p, p);
            if (openAmt < 0.24) {
                float lineMask = smoothstep(0.55, 0.08, abs(p.y));
                FragColor = vec4(vec3(0.10, 0.07, 0.05) * lineMask, 1.0);
                return;
            }
            if (r2 > 1.0) discard;
            float catchlight = exp(-dot(p - vec2(0.24, 0.26), p - vec2(0.24, 0.26)) * 22.0);
            vec3 eyeCol = (r2 < 0.28) ? (vec3(0.03, 0.02, 0.04) + vec3(1.2, 1.2, 1.3) * catchlight) : vec3(1.45, 1.02, 0.18);
            FragColor = vec4(sanitizeColor(eyeCol), 1.0);
            return;
        }
        float breast = smoothstep(0.25, 0.75, sin(vWorldPos.y * 22.0) * cos(vWorldPos.x * 20.0));
        vec3 col = mix(vColA, vColB, breast * 0.42);
        FragColor = vec4(sanitizeColor(col * (0.72 + 0.45 * diff + fresnel * 0.32)), 1.0);
        return;
    }

    if (vType < 7.5) {
        vec3 col = (vPart < 0.5) ? vColA : vColB;
        if (vPart > 1.5 && vMisc.x < 0.5) col = mix(vColA, vColB, smoothstep(0.55, 0.85, vUV.y));
        FragColor = vec4(sanitizeColor(col * (0.70 + 0.45 * diff + fresnel * 0.32)), 1.0);
        return;
    }

    if (vType < 8.5) {
        vec3 col = (vPart > 0.5) ? vColB : vColA;
        FragColor = vec4(sanitizeColor(col * (0.72 + 0.45 * diff + fresnel * 0.34)), 1.0);
        return;
    }

    // Additive elements (9=bulb/star/snow-pool/halo, 10=snowflake, 11=smoke, 12=meteor, 13=comet, 14=stardust)
    vec2 p = vUV * 2.0 - 1.0;
    float r2 = dot(p, p);

    if (vType < 9.5) {
        if (r2 > 1.0) discard;
        if (vMisc.x > 1.5 && vMisc.x < 2.5) {
            float pool = exp(-r2 * 4.2) * smoothstep(1.0, 0.15, sqrt(r2));
            FragColor = vec4(sanitizeColor(vColA * pool * vEnergy * 0.36), clamp(pool * vMisc.y * 0.55, 0.0, 1.0));
            return;
        }
        float core = exp(-r2 * 9.5);
        float halo = exp(-r2 * 3.0);
        float crossRays = exp(-abs(p.x) * 11.0) * exp(-abs(p.y) * 2.4)
                        + exp(-abs(p.y) * 11.0) * exp(-abs(p.x) * 2.4);
        float glintMul = (vMisc.x > 0.5 && vMisc.x < 1.5) ? 0.95 : 0.24;
        vec3 col = vColA * (halo * 0.72 + core * 1.28 + crossRays * glintMul) * vEnergy;
        float alpha = (halo * 0.75 + core * 0.68) * vMisc.y;
        FragColor = vec4(sanitizeColor(col), clamp(alpha, 0.0, 1.0));
        return;
    }

    if (vType < 10.5) {
        if (r2 > 1.0) discard;
        if (vMisc.x > 0.5) {
            float orb = exp(-r2 * 3.2) * smoothstep(1.0, 0.2, sqrt(r2));
            FragColor = vec4(sanitizeColor(vColA * orb * vEnergy * 0.75), clamp(orb * vMisc.y * 0.55, 0.0, 1.0));
            return;
        }
        float ang = atan(p.y, p.x);
        float r = sqrt(r2);
        float arm = pow(abs(cos(ang * 3.0)), 7.0) * smoothstep(0.96, 0.12, r);
        float branch = pow(abs(cos(ang * 3.0 + sin(r * 16.0) * 0.35)), 9.0) * smoothstep(0.85, 0.30, r) * 0.65;
        float core = exp(-r2 * 10.0);
        float shape = max(core * 0.92, max(arm, branch));
        vec3 col = mix(vColA, vColB, core) * shape * vEnergy;
        FragColor = vec4(sanitizeColor(col), clamp(shape * vMisc.y, 0.0, 1.0));
        return;
    }

    if (vType < 11.5) {
        if (r2 > 1.0) discard;
        float wisp = 0.78 + 0.22 * sin(p.x * 4.5 + p.y * 3.5 + vMisc.z * 12.0);
        float soft = exp(-r2 * 2.5) * smoothstep(1.0, 0.22, sqrt(r2)) * wisp;
        vec3 col = mix(vColA, vColB, 0.35) * soft * vEnergy;
        FragColor = vec4(sanitizeColor(col), clamp(soft * vMisc.y * 0.72, 0.0, 0.90));
        return;
    }

    if (vType < 12.5) {
        float along = clamp(vUV.y, 0.0, 1.0);
        float across = exp(-p.x * p.x * 26.0);
        float streak = pow(along, 2.2) * across;
        float head = exp(-((p.x * p.x) * 14.0 + pow((vUV.y - 0.94) * 14.0, 2.0)));
        vec3 col = mix(vColA, vColB, head) * (streak * 0.95 + head * 1.85) * vEnergy;
        float alpha = clamp((streak + head) * vMisc.y, 0.0, 1.0);
        FragColor = vec4(sanitizeColor(col), alpha);
        return;
    }

    if (vType < 13.5) {
        float along = clamp(vUV.y, 0.0, 1.0);
        float ion = pow(along, 1.8) * exp(-p.x * p.x * 16.0);
        float dust = pow(along, 2.5) * exp(-pow(p.x - 0.24 * (1.0 - along), 2.0) * 8.0);
        float coma = exp(-(p.x * p.x * 8.0 + pow((vUV.y - 0.93) * 11.0, 2.0)));
        vec3 col = vColB * ion * 1.15 + vec3(1.22, 0.98, 0.68) * dust * 0.65 + vColA * coma * 1.95;
        float alpha = clamp(ion + dust * 0.8 + coma, 0.0, 1.0);
        FragColor = vec4(sanitizeColor(col * vEnergy), alpha);
        return;
    }

    if (r2 > 1.0) discard;
    float spCore = exp(-r2 * 11.0);
    float spCross = exp(-abs(p.x) * 9.0) * exp(-abs(p.y) * 2.5) + exp(-abs(p.y) * 9.0) * exp(-abs(p.x) * 2.5);
    vec3 spCol = mix(vColA, vColB, spCore) * (spCore + spCross * 0.80) * vEnergy;
    FragColor = vec4(sanitizeColor(spCol), clamp((spCore + spCross * 0.55) * vMisc.y, 0.0, 1.0));
}
)GLSL";

inline const char* kEnvironmentFS_Part3E = R"GLSL(
vec3 starLayer(vec3 rd, float N, float thresh, float t, float seedOff, float bright) {
    vec3 cell = floor(rd * N);
    vec3 r = hash33(cell + seedOff);
    if (r.x < thresh) return vec3(0.0);
    vec3 sdir = normalize(cell + 0.30 + r * 0.40);
    float d = length(rd - sdir);
    float edgeMask = smoothstep(0.22 / N, 0.02 / N, d);
    float core = exp(-d * N * 16.0) * edgeMask;
    float tw = 0.58 + 0.42 * sin(t * (2.4 + r.y * 4.8) + r.z * 32.0);
    vec3 tint = mix(vec3(0.68, 0.88, 1.25), vec3(1.22, 1.00, 0.70), r.y);
    return tint * (core * tw * bright);
}

vec3 renderChristmasBackdrop(vec3 ro, vec3 rd, float t) {
    float atmo = uEnvFlag;
    float auroraStr = (atmo > 0.5 && atmo < 1.5) ? max(uClearBursts[0].w, 0.85) : ((atmo < 0.5) ? 0.22 : 0.12);

    float h = clamp(rd.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 skyBot = (atmo > 1.5) ? vec3(0.008, 0.014, 0.036) : vec3(0.004, 0.007, 0.018);
    vec3 skyMid = vec3(0.0015, 0.003, 0.009);
    vec3 skyTop = vec3(0.0004, 0.0008, 0.003);
    vec3 col = mix(skyBot, skyMid, smoothstep(0.46, 0.64, h));
    col = mix(col, skyTop, smoothstep(0.64, 0.94, h));

    if (rd.y > -0.05) {
        col += starLayer(rd,  55.0, 0.86, t,  1.3, 1.35);
        col += starLayer(rd, 110.0, 0.89, t, 17.7, 0.95);
        col += starLayer(rd, 190.0, 0.91, t, 43.1, 0.65);

        float band = exp(-pow(rd.y * 0.88 - rd.x * 0.34 - 0.22, 2.0) * 16.0);
        float neb = 0.5 + 0.5 * fastNoise3(rd * 6.0 + vec3(0.0, 0.0, t * 0.01));
        col += vec3(0.012, 0.020, 0.044) * band * neb;

        float auWave = sin(rd.x * 5.8 + t * 0.28 + fastNoise3(rd * 3.6 + t * 0.09) * 1.9);
        float auMask = smoothstep(0.08, 0.36, rd.y) * smoothstep(0.84, 0.32, rd.y);
        float auCurtain = pow(max(0.0, 0.58 + 0.42 * auWave), 3.2) * auMask;
        vec3 auCol = mix(vec3(0.06, 0.96, 0.52), vec3(0.42, 0.28, 1.10), 0.5 + 0.5 * sin(rd.x * 3.2 - t * 0.20));
        col += auCol * auCurtain * (0.28 * auroraStr);

        vec3 moonDir = normalize(vec3(-0.30, 0.24, -0.92));
        float mDot = dot(rd, moonDir);
        float moonDisk = smoothstep(0.9964, 0.9974, mDot);
        vec3 mLocal = rd - moonDir * mDot;
        float maria = 0.80 + 0.20 * fbm3(mLocal * 95.0 + vec3(2.1, 4.3, 1.7));
        float limb = smoothstep(0.9964, 0.9985, mDot) * 0.30 + 0.70;
        float moonHalo = pow(max(0.0, mDot), 42.0) * 0.38 + pow(max(0.0, mDot), 9.0) * 0.07;
        vec3 moonTint = (atmo > 1.5) ? vec3(0.92, 0.98, 1.22) : vec3(1.18, 1.08, 0.88);
        col += moonTint * moonHalo * (atmo > 1.5 ? 1.35 : 1.0);
        col = mix(col, moonTint * maria * limb * 1.45, moonDisk);
    }

    float ridgeH = 0.025 + 0.052 * abs(sin(rd.x * 4.2 + 0.5)) + 0.026 * cos(rd.x * 9.5);
    if (rd.y < ridgeH && rd.y > -0.05) {
        float mMask = smoothstep(ridgeH, ridgeH - 0.009, rd.y);
        float rim = exp(-abs(rd.y - ridgeH) * 180.0) * 0.14;
        vec3 mCol = vec3(0.004, 0.008, 0.018) + vec3(0.24, 0.36, 0.62) * rim;
        col = mix(col, mCol, mMask * 0.94);
    }

    float tGround = -1.0;
    float denomSlope = rd.y + 0.13 * rd.z;
    if (denomSlope < -0.004) {
        float tSlope = (-7.52 - (ro.y + 0.13 * ro.z)) / denomSlope;
        if (tSlope > 0.0 && (ro.z + rd.z * tSlope) <= -4.0) tGround = tSlope;
    }
    if (tGround < 0.0 && rd.y < -0.008) {
        float tFlat = (-7.00 - ro.y) / rd.y;
        if (tFlat > 0.0 && (ro.z + rd.z * tFlat) > -4.0) tGround = tFlat;
    }

    if (tGround > 0.0 && tGround < 155.0) {
        vec3 gp = ro + rd * tGround;
        float drift = 0.5 + 0.5 * sin(gp.x * 0.11 + gp.z * 0.09);
        float tex = fastNoise3(vec3(gp.xz * 0.55, 1.4));
        float sparkle = pow(max(0.0, fastNoise3(vec3(gp.xz * 5.5 + t * 0.18, 3.2))), 16.0);
        float fade = exp(-tGround * 0.012);

        vec3 snowShadow = vec3(0.010, 0.016, 0.034);
        vec3 snowLit    = vec3(0.042, 0.062, 0.112);
        vec3 snow = mix(snowShadow, snowLit, 0.30 + 0.40 * drift + 0.20 * tex);
        snow += vec3(0.85, 0.96, 1.25) * sparkle * 0.55;

        float plazaGlow = exp(-dot(gp.xz - vec2(0.0, -3.2), gp.xz - vec2(0.0, -3.2)) * 0.022);
        snow += vec3(0.95, 0.52, 0.14) * plazaGlow * 0.16;

        float mist = smoothstep(50.0, 145.0, tGround) * 0.72;
        col = mix(col, snow, 0.96 * fade);
        col = mix(col, skyBot, mist);
    }
    return col;
}

vec3 renderBreakoutBackdrop(vec3 ro, vec3 rd, float t) {
    // Pure deep OLED black void (zero heavy purple haze!)
    vec3 col = vec3(0.002, 0.003, 0.008);

    // uEnvFlag: 0 = OLED Cool Cyan Grid (default), 1 = Pure Black, 2 = Subtle Synthwave
    if (uEnvFlag < 0.5 || uEnvFlag > 1.5) {
        if (abs(rd.y) > 0.015) {
            float planeY = (rd.y < 0.0) ? -11.2 : 11.2;
            float tPl = (planeY - ro.y) / rd.y;
            if (tPl > 0.0 && tPl < 150.0) {
                vec3 gp = ro + rd * tPl;
                vec2 g = abs(fract(gp.xz * vec2(0.28, 0.22) + vec2(0.0, t * 0.22)) - 0.5);
                float line = exp(-min(g.x, g.y) * 32.0);
                float fade = exp(-tPl * 0.024);
                vec3 gridCol = (uEnvFlag > 1.5)
                             ? vec3(0.45, 0.06, 0.34)
                             : vec3(0.05, 0.32, 0.54);
                col += gridCol * line * 0.28 * fade;
            }
        }
    }

    if (abs(rd.z) > 0.04) {
        float tBack = (-2.2 - ro.z) / rd.z;
        if (tBack > 0.5 && tBack < 120.0) {
            vec3 bp = ro + rd * tBack;

            // Sleek razor-thin electric horizon laser beam at y = -9.45
            float dLaser = abs(bp.y + 9.45);
            float core = exp(-dLaser * 14.0);
            float halo = exp(-dLaser * 2.8);
            float beamPulse = 1.0 + uPulse * 0.10 + uAudio.x * 0.20;
            vec3 baseHalo = (uEnvFlag > 1.5) ? vec3(0.75, 0.08, 0.55) : vec3(0.06, 0.58, 0.92);
            vec3 baseCore = (uEnvFlag > 1.5) ? vec3(1.25, 0.55, 1.05) : vec3(0.45, 1.15, 1.35);
            float beamScale = (uEnvFlag > 0.5 && uEnvFlag < 1.5) ? 0.45 : 0.72;
            col += (baseHalo * halo * 0.32 + baseCore * core * 0.75) * beamPulse * beamScale * exp(-tBack * 0.008);

            // Subtle back-wall impact ripples
            for (int i = 0; i < 4; ++i) {
                vec4 b = uClearBursts[i];
                if (b.z < 1.10 && b.w > 0.05) {
                    float dImpact = length(bp.xy - b.xy);
                    float ringR = 0.5 + b.z * 9.5;
                    float ring = exp(-abs(dImpact - ringR) * 4.5) * exp(-b.z * 2.8);
                    vec3 bCol = evalPalette(float(i) * 0.25 + t * 0.10,
                                            vec3(0.04, 0.96, 1.18), vec3(0.10, 1.12, 0.48),
                                            vec3(1.18, 0.88, 0.06), vec3(1.18, 0.44, 0.08));
                    col += bCol * ring * b.w * 0.34;
                }
            }
        }
    }

    return col;
}

vec3 renderTheme(int themeId, vec3 ro, vec3 rd, float t) {
    if (themeId == 0)  return renderTimeMachine(ro, rd, t);
    if (themeId == 1)  return renderMilkyWay(rd, t);
    if (themeId == 2)  return renderNebula(rd, t);
    if (themeId == 3)  return renderPhysicsBackdrop(ro, rd, t);
    if (themeId == 4)  return renderAurora(rd, t);
    if (themeId == 5)  return renderChaosBackdrop(rd, t);
    if (themeId == 6)  return renderMandalaBackdrop(rd, t);
    if (themeId == 7)  return renderSupernovaBackdrop(rd, t);
    if (themeId == 8)  return renderTetrisBackdrop(ro, rd, t);
    if (themeId == 9)  return renderElectronsBackdrop(ro, rd, t);
    if (themeId == 10) return renderCyberCity(ro, rd, t);
    if (themeId == 11) return renderBoidsBackdrop(ro, rd, t);
    if (themeId == 12) return renderMatrixBackdrop(ro, rd, t);
    if (themeId == 13) return renderSynthwaveBackdrop(ro, rd, t);
    if (themeId == 14) return renderFireworksBackdrop(ro, rd, t);
    if (themeId == 15) return renderSnakeBackdrop(ro, rd, t);
    if (themeId == 16) return renderBlackHoleBackdrop(ro, rd, t);
    if (themeId == 17) return renderAquariumBackdrop(ro, rd, t);
    if (themeId == 18) return renderKaleidoscope(ro, rd, t);
    if (themeId == 19) return renderGardenBackdrop(ro, rd, t);
    if (themeId == 20) return renderChristmasBackdrop(ro, rd, t);
    return renderBreakoutBackdrop(ro, rd, t);
}

void main() {
    vec2 ndc = vUV * 2.0 - 1.0;
    float aspect = uResolution.x / max(uResolution.y, 1.0);
    vec3 rd = normalize(uCamForward + uCamRight * (ndc.x * aspect * 0.72) + uCamUp * (ndc.y * 0.72));
    vec3 col = renderTheme(uTheme, uCamPos, rd, uTime);
    if (uTransition < 0.999 && uPrevTheme != uTheme) {
        vec3 prevCol = renderTheme(uPrevTheme, uCamPos, rd, uTime);
        col = mix(prevCol, col, smoothstep(0.0, 1.0, uTransition));
    }
    FragColor = vec4(sanitizeColor(col), 1.0);
}
)GLSL";

} // namespace shaders
