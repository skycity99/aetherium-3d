#pragma once

namespace shaders {

inline const char* kAquariumVS_Part1 = R"GLSL(
struct AquariumEntity {
    vec4 posScale;
    vec4 dirPhase;
    vec4 colorA;
    vec4 colorB;
    vec4 extra;
};

layout(std430, binding = 2) readonly buffer AquariumEntities {
    AquariumEntity entities[];
};

uniform mat4 uViewProj;
uniform vec3 uCamPos;
uniform float uTime;

out vec3 vNormal;
out vec2 vUV;
out vec3 vWorldPos;
out vec3 vColA;
out vec3 vColB;
out float vType;
out float vPart;
out float vEnergy;
out vec4 vMisc;

void quadTriCorner(uint qTri, uint triV, out vec2 q) {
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

void getEntityVertex(float eType, float subStyle, float phase, float seed, uint triId, uint triV,
                     out vec3 outP, out vec2 outUV, out float outPart) {
    outP = vec3(0.0);
    outUV = vec2(0.5);
    outPart = 0.0;

    if (eType < 2.5) {
        if (triId < 24u) {
            uint seg = triId / 8u;
            uint side = (triId % 8u) / 2u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float u = float(seg) + q.y;
            float ringT = u / 3.0;
            float zArr[4]; float rxArr[4]; float ryArr[4];
            if (eType < 0.5) {
                zArr = float[4](1.00, 0.35, -0.35, -0.95);
                rxArr = float[4](0.02, 0.25, 0.18, 0.04);
                ryArr = float[4](0.02, 0.36, 0.26, 0.06);
            } else if (eType < 1.5) {
                zArr = float[4](0.95, 0.25, -0.35, -0.90);
                rxArr = float[4](0.02, 0.17, 0.14, 0.04);
                ryArr = float[4](0.02, 0.65, 0.54, 0.09);
            } else {
                zArr = float[4](1.22, 0.42, -0.32, -1.08);
                rxArr = float[4](0.02, 0.31, 0.22, 0.05);
                ryArr = float[4](0.02, 0.34, 0.24, 0.07);
            }
            int i0 = clamp(int(floor(u)), 0, 2);
            float f = clamp(u - float(i0), 0.0, 1.0);
            float zPos = mix(zArr[i0], zArr[i0 + 1], f);
            float rx = mix(rxArr[i0], rxArr[i0 + 1], f);
            float ry = mix(ryArr[i0], ryArr[i0 + 1], f);
            float ang = (float(side) + q.x) * (TAU * 0.25);
            outP = vec3(sin(ang) * rx, cos(ang) * ry, zPos);
            outUV = vec2(ringT, (float(side) + q.x) * 0.25);
            outPart = 0.0;
        } else if (triId < 28u) {
            uint lobe = (triId - 24u) / 2u;
            uint st = (triId - 24u) & 1u;
            float sgn = (lobe == 0u) ? 1.0 : -1.0;
            float tailBack = (eType > 1.5) ? -1.78 : -1.48;
            float tailH = (eType > 1.5) ? 0.68 : ((eType > 0.5) ? 0.56 : 0.44);
            vec3 pts[3];
            if (st == 0u) {
                pts = vec3[3](vec3(0.0, 0.0, -0.92), vec3(0.0, sgn * tailH, tailBack), vec3(0.0, sgn * 0.14, tailBack * 0.80));
            } else {
                pts = vec3[3](vec3(0.0, 0.0, -0.92), vec3(0.0, sgn * 0.14, tailBack * 0.80), vec3(0.0, 0.0, -1.16));
            }
            outP = pts[triV];
            outUV = vec2(float(triV) * 0.5, 1.0);
            outPart = 1.0;
        } else if (triId < 30u) {
            float dorsalH = (eType > 1.5) ? 0.82 : ((eType > 0.5) ? 0.78 : 0.52);
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float z = mix(0.28, -0.36, q.x);
            float yBase = (eType > 0.5 && eType < 1.5) ? 0.46 : 0.24;
            float y = mix(yBase, dorsalH, q.y) - q.x * q.y * 0.18;
            outP = vec3(0.0, y, z);
            outUV = q;
            outPart = 1.0;
        } else if (triId < 34u) {
            uint side = (triId - 30u) / 2u;
            float sgn = (side == 0u) ? 1.0 : -1.0;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float span = (eType > 1.5) ? 0.88 : 0.64;
            outP = vec3(sgn * mix(0.14, span, q.y), -0.10 - q.y * 0.16, mix(0.26, -0.22, q.x) - q.y * 0.25);
            outUV = q;
            outPart = 1.0;
        } else {
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float yBot = (eType > 0.5 && eType < 1.5) ? -0.50 : -0.22;
            outP = vec3(0.0, mix(yBot, yBot - 0.34, q.y), mix(-0.10, -0.55, q.x));
            outUV = q;
            outPart = 1.0;
        }
        float bendAmp = (eType > 1.5) ? 0.14 : 0.17;
        float zWeight = smoothstep(0.95, -1.35, outP.z);
        outP.x += sin(phase - outP.z * 2.65) * bendAmp * (0.18 + 1.45 * zWeight);
    } else if (eType < 3.5) {
        if (triId < 24u) {
            uint cell = triId / 2u;
            uint ix = cell % 4u;
            uint iz = cell / 4u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            const float xVals[5] = float[5](-1.68, -0.58, 0.0, 0.58, 1.68);
            const float zVals[4] = float[4](0.88, 0.18, -0.45, -0.92);
            int jx = clamp(int(ix), 0, 3);
            int jz = clamp(int(iz), 0, 2);
            float wx = mix(xVals[jx], xVals[jx + 1], q.x);
            float wz = mix(zVals[jz], zVals[jz + 1], q.y);
            float ax = abs(wx);
            wz *= mix(1.0, 0.32, clamp(ax / 1.68, 0.0, 1.0));
            wz -= clamp(ax / 1.68, 0.0, 1.0) * 0.45;
            float dome = exp(-ax * ax * 3.5) * exp(-wz * wz * 1.8) * 0.22;
            outP = vec3(wx, dome, wz);
            outUV = vec2(clamp(ax / 1.68, 0.0, 1.0), (wz + 1.0) * 0.5);
            outPart = (ax > 0.72) ? 1.0 : 0.0;
        } else if (triId < 30u) {
            uint seg = (triId - 24u) / 2u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float u = (float(seg) + q.y) / 3.0;
            float w = mix(0.09, 0.01, u);
            outP = vec3((q.x - 0.5) * 2.0 * w, 0.02, mix(-0.82, -2.45, u));
            outUV = vec2(q.x, u);
            outPart = 1.0;
        } else {
            uint hi = (triId - 30u) / 2u;
            float sgn = (hi == 0u) ? 1.0 : ((hi == 1u) ? -1.0 : 0.0);
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            if (sgn != 0.0) {
                outP = vec3(sgn * (0.24 + q.y * 0.08 + (q.x - 0.5) * 0.08), 0.03, mix(0.80, 1.18, q.y));
            } else {
                outP = vec3((q.x - 0.5) * 0.14, 0.23, mix(0.55, -0.75, q.y));
            }
            outUV = q;
            outPart = 1.0;
        }
        float ax = abs(outP.x);
        outP.y += sin(phase - ax * 1.45 - outP.z * 0.5) * ax * 0.38;
    } else if (eType < 4.5) {
        float pulse = sin(phase);
        float bellR = 1.0 - 0.22 * pulse;
        float bellH = 1.0 + 0.18 * pulse;
        if (triId < 24u) {
            uint cell = triId / 2u;
            uint sec = cell % 6u;
            uint lat = cell / 6u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float theta = (float(sec) + q.x) * (TAU / 6.0);
            float phi = (float(lat) + q.y) * (PI * 0.5 / 2.0);
            float r = sin(phi) * 0.85 * bellR;
            float y = cos(phi) * 0.72 * bellH;
            outP = vec3(cos(theta) * r, y, sin(theta) * r);
            outUV = vec2((float(sec) + q.x) / 6.0, phi / (PI * 0.5));
            outPart = 0.0;
        } else {
            uint tIdx = (triId - 24u) / 2u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float theta = float(tIdx) * (TAU / 6.0);
            float baseR = 0.48 * bellR;
            float s = q.y;
            float waveX = sin(phase - s * 3.4 + float(tIdx) * 1.1) * (0.28 * s);
            float waveZ = cos(phase * 0.85 - s * 3.0 + float(tIdx)) * (0.24 * s);
            float w = mix(0.09, 0.015, s);
            outP = vec3(cos(theta) * baseR + waveX + (q.x - 0.5) * w,
                        mix(0.05, -2.55, s),
                        sin(theta) * baseR + waveZ);
            outUV = vec2(q.x, s);
            outPart = 1.0;
        }
    } else if (eType < 5.5) {
        uint cell = triId / 2u;
        uint frond = cell / 6u;
        uint seg = cell % 6u;
        vec2 q; quadTriCorner(triId & 1u, triV, q);
        float v = (float(seg) + q.y) / 6.0;
        float angle = float(frond) * (TAU / 3.0) + seed * 4.0;
        float w = 0.16 * (1.0 - v * 0.78) * (0.75 + 0.25 * sin(v * 18.0));
        float sway = sin(phase + v * 3.6 + float(frond) * 1.4) * (0.35 * v * v);
        vec3 local = vec3((q.x - 0.5) * 2.0 * w + sway, v, 0.0);
        local.xz = rot2(angle) * local.xz;
        outP = local;
        outUV = vec2(q.x, v);
        outPart = v;
    } else if (eType < 6.5) {
        if (subStyle < 1.5) {
            uint cell = triId / 2u;
            uint lon = cell % 6u;
            uint lat = cell / 6u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float theta = (float(lon) + q.x) * (TAU / 6.0);
            float phi = (float(lat) + q.y) * (PI / 3.0);
            outP = vec3(sin(phi) * cos(theta), cos(phi), sin(phi) * sin(theta));
            outUV = vec2((float(lon) + q.x) / 6.0, (float(lat) + q.y) / 3.0);
            outPart = 0.0;
        } else {
            uint seg = triId / 2u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float theta = (float(seg) + q.x) * (TAU / 18.0);
            float r = mix(0.76, 1.00, q.y);
            outP = vec3(cos(theta) * r, sin(theta) * r, 0.0);
            outUV = q;
            outPart = q.y;
        }
    }
}
)GLSL";

inline const char* kAquariumVS_Part2 = R"GLSL(
void getExtraMarineVertex(float eType, float phase, float seed, uint triId, uint triV,
                          out vec3 outP, out vec2 outUV, out float outPart) {
    outP = vec3(0.0);
    outUV = vec2(0.5);
    outPart = 0.0;
    if (eType < 7.5) {
        float sway = sin(phase * 1.4 + seed * 6.0) * 0.14;
        if (triId < 16u) {
            uint seg = triId / 8u;
            uint side = (triId % 8u) / 2u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float u = float(seg) + q.y;
            const float zArr[3]  = float[3]( 0.88, 0.22, -0.88 );
            const float rxArr[3] = float[3]( 0.34, 0.48,  0.07 );
            const float ryArr[3] = float[3]( 0.36, 0.46,  0.08 );
            int i0 = clamp(int(floor(u)), 0, 1);
            float f = clamp(u - float(i0), 0.0, 1.0);
            float zPos = mix(zArr[i0], zArr[i0 + 1], f);
            float rx = mix(rxArr[i0], rxArr[i0 + 1], f);
            float ry = mix(ryArr[i0], ryArr[i0 + 1], f);
            float ang = (float(side) + q.x) * (TAU * 0.25);
            outP = vec3(sin(ang) * rx, cos(ang) * ry, zPos);
            outUV = vec2(u * 0.5, (float(side) + q.x) * 0.25);
            outPart = 0.0;
        } else if (triId < 20u) {
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            if (triId < 18u) {
                outP = vec3(0.0, (q.y - 0.5) * 0.88 * (0.2 + 0.8 * q.x), mix(-0.82, -1.52, q.x));
            } else {
                outP = vec3(0.0, mix(0.32, 0.72, q.y), mix(0.20, -0.45, q.x));
            }
            outUV = q;
            outPart = 1.0;
        } else if (triId < 24u) {
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            uint si = (triId - 20u) / 2u;
            if (si == 0u) {
                outP = vec3(mix(0.28, 0.76, q.y), -0.10 - q.y * 0.14, mix(0.24, -0.20, q.x));
            } else {
                outP = vec3(mix(-0.28, -0.76, q.y), -0.10 - q.y * 0.14, mix(0.24, -0.20, q.x));
            }
            outUV = q;
            outPart = 1.0;
        } else if (triId < 30u) {
            uint seg = (triId - 24u) / 2u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float t0 = float(seg) / 3.0;
            float t1 = float(seg + 1u) / 3.0;
            float ts = mix(t0, t1, q.y);
            outP = vec3(sway * ts + (q.x - 0.5) * 0.06, 0.36 + sin(ts * PI * 0.85) * 0.42, mix(0.45, 1.38, ts));
            outUV = vec2(q.x, ts);
            outPart = 1.0;
        } else {
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            uint face = (triId - 30u) / 2u;
            float th = (float(face) + q.x) * (TAU / 3.0);
            float ph = q.y * PI;
            float rad = 0.19 * (0.9 + 0.25 * sin(phase * 2.5));
            outP = vec3(sway + sin(ph) * cos(th) * rad, 0.36 + cos(ph) * rad, 1.38 + sin(ph) * sin(th) * rad);
            outUV = vec2(0.5);
            outPart = 2.0;
        }
        float zWeight = smoothstep(0.65, -1.25, outP.z);
        outP.x += sin(phase - outP.z * 2.2) * 0.12 * zWeight;
    } else if (eType < 8.5) {
        if (triId < 30u) {
            uint arm = triId / 6u;
            uint sub = triId % 6u;
            float th = float(arm) * (TAU / 5.0);
            float thL = th - TAU / 10.0;
            float thR = th + TAU / 10.0;
            float tipLift = 0.05 + 0.07 * sin(phase + float(arm) * 1.3);
            vec3 hub  = vec3(0.0, 0.26, 0.0);
            vec3 mid  = vec3(cos(th) * 0.52, 0.18, sin(th) * 0.52);
            vec3 valL = vec3(cos(thL) * 0.34, 0.06, sin(thL) * 0.34);
            vec3 valR = vec3(cos(thR) * 0.34, 0.06, sin(thR) * 0.34);
            vec3 tip  = vec3(cos(th) * 1.12, tipLift, sin(th) * 1.12);
            vec3 pts[3];
            if (sub == 0u)      pts = vec3[3](hub, valL, mid);
            else if (sub == 1u) pts = vec3[3](hub, mid, valR);
            else if (sub == 2u) pts = vec3[3](mid, valL, tip);
            else if (sub == 3u) pts = vec3[3](mid, tip, valR);
            else if (sub == 4u) pts = vec3[3](valL, vec3(valL.x, 0.0, valL.z), tip);
            else                pts = vec3[3](tip, vec3(valR.x, 0.0, valR.z), valR);
            outP = pts[triV];
            outUV = vec2((outP.x + 1.2) * 0.4, (outP.z + 1.2) * 0.4);
            outPart = (sub < 2u) ? 1.0 : 0.0;
        } else {
            uint seg = triId - 30u;
            float th0 = float(seg % 5u) * (TAU / 5.0);
            float th1 = float((seg + 1u) % 5u) * (TAU / 5.0);
            vec3 pts[3] = vec3[3](vec3(0.0, 0.30, 0.0), vec3(cos(th0) * 0.34, 0.20, sin(th0) * 0.34), vec3(cos(th1) * 0.34, 0.20, sin(th1) * 0.34));
            outP = pts[triV];
            outUV = vec2(0.5);
            outPart = 1.0;
        }
    } else {
        float jetPulse = sin(phase * 1.3);
        float mR = 0.56 * (1.0 - 0.16 * jetPulse);
        float mH = 0.72 * (1.0 + 0.14 * jetPulse);
        if (triId < 12u) {
            uint cell = triId / 2u;
            uint sec = cell % 6u;
            uint lat = cell / 6u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float th = (float(sec) + q.x) * (TAU / 6.0);
            float ph = (float(lat) + q.y) * (PI * 0.38);
            float r = sin(ph) * mR + (lat == 1u ? 0.05 : 0.0);
            outP = vec3(cos(th) * r, 0.12 + cos(ph) * mH, sin(th) * r);
            outUV = vec2((float(sec) + q.x) / 6.0, (float(lat) + q.y) * 0.5);
            outPart = 0.0;
        } else {
            uint tIdx = (triId - 12u) / 3u;
            uint st = (triId - 12u) % 3u;
            float th = float(tIdx) * (TAU / 8.0);
            float w1 = sin(phase * 1.7 - 1.2 + float(tIdx) * 0.85) * 0.28;
            float w2 = sin(phase * 1.7 - 2.6 + float(tIdx) * 0.85) * 0.42;
            vec3 dir = vec3(cos(th), 0.0, sin(th));
            vec3 perp = vec3(-sin(th), 0.0, cos(th));
            vec3 pBase = dir * (mR * 0.72) + vec3(0.0, -0.08, 0.0);
            vec3 pMid  = dir * (0.84 + 0.12 * cos(phase + float(tIdx))) + perp * w1 + vec3(0.0, -0.78, 0.0);
            vec3 pTip  = dir * (1.36 + 0.18 * sin(phase * 1.2 + float(tIdx))) + perp * w2 + vec3(0.0, -1.52, 0.0);
            vec3 pts[3];
            float uvs[3];
            if (st == 0u) {
                pts = vec3[3](pBase - perp * 0.09, pBase + perp * 0.09, pMid + perp * 0.06);
                uvs = float[3](0.0, 0.0, 0.5);
            } else if (st == 1u) {
                pts = vec3[3](pBase - perp * 0.09, pMid + perp * 0.06, pMid - perp * 0.06);
                uvs = float[3](0.0, 0.5, 0.5);
            } else {
                pts = vec3[3](pMid - perp * 0.06, pMid + perp * 0.06, pTip);
                uvs = float[3](0.5, 0.5, 1.0);
            }
            outP = pts[triV];
            outUV = vec2(0.5, uvs[triV]);
            outPart = 1.0;
        }
    }
}

void main() {
    uint instId = uint(gl_VertexID) / 108u;
    uint vIdx   = uint(gl_VertexID) % 108u;
    uint triId  = vIdx / 3u;
    uint triV   = vIdx % 3u;

    AquariumEntity e = entities[instId];
    float eType    = e.colorA.w;
    float phase    = e.dirPhase.w;
    float subStyle = e.extra.y;
    float seed     = e.extra.w;
    float scale    = e.posScale.w;

    vec3 p0, p1, p2, lp;
    vec2 uv0, uv1, uv2, luv;
    float part0, part1, part2, lpart;
    if (eType < 6.5) {
        getEntityVertex(eType, subStyle, phase, seed, triId, 0u, p0, uv0, part0);
        getEntityVertex(eType, subStyle, phase, seed, triId, 1u, p1, uv1, part1);
        getEntityVertex(eType, subStyle, phase, seed, triId, 2u, p2, uv2, part2);
    } else {
        getExtraMarineVertex(eType, phase, seed, triId, 0u, p0, uv0, part0);
        getExtraMarineVertex(eType, phase, seed, triId, 1u, p1, uv1, part1);
        getExtraMarineVertex(eType, phase, seed, triId, 2u, p2, uv2, part2);
    }

    if (triV == 0u)      { lp = p0; luv = uv0; lpart = part0; }
    else if (triV == 1u) { lp = p1; luv = uv1; lpart = part1; }
    else                 { lp = p2; luv = uv2; lpart = part2; }

    vec3 localN = normalize(cross(p1 - p0, p2 - p0) + vec3(1e-6));
    if (eType >= 5.5 && eType < 6.5 && subStyle < 1.5) {
        localN = normalize(lp + vec3(1e-6));
    }

    vec3 worldP;
    vec3 worldN;
    if (eType >= 3.5 && eType < 5.5) {
        worldP = e.posScale.xyz + lp * scale;
        worldN = localN;
    } else if (eType >= 5.5 && eType < 6.5 && subStyle >= 1.5) {
        vec3 toCam = normalize(uCamPos - e.posScale.xyz);
        vec3 right = normalize(cross(vec3(0.0, 1.0, 0.0), toCam) + vec3(1e-5, 0.0, 0.0));
        vec3 up = cross(toCam, right);
        worldP = e.posScale.xyz + (right * lp.x + up * lp.y) * scale;
        worldN = toCam;
    } else if (eType >= 7.5 && eType < 8.5) {
        vec3 up = normalize(e.dirPhase.xyz);
        vec3 ref = (abs(up.x) > 0.9) ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0);
        vec3 right = normalize(cross(up, ref));
        vec3 fwd = cross(right, up);
        float cy = cos(e.extra.x), sy = sin(e.extra.x);
        vec3 rY = right * cy + fwd * sy;
        vec3 fY = -right * sy + fwd * cy;
        worldP = e.posScale.xyz + (rY * lp.x + up * lp.y + fY * lp.z) * scale;
        worldN = normalize(rY * localN.x + up * localN.y + fY * localN.z);
    } else if (eType >= 8.5) {
        vec3 fwd = normalize(vec3(e.dirPhase.x, 0.0, e.dirPhase.z) + vec3(0.0, 0.0, 1e-4));
        vec3 up = normalize(vec3(0.0, 1.0, 0.0) + fwd * 0.25);
        vec3 right = normalize(cross(up, fwd));
        fwd = cross(right, up);
        worldP = e.posScale.xyz + (right * lp.x + up * lp.y + fwd * lp.z) * scale;
        worldN = normalize(right * localN.x + up * localN.y + fwd * localN.z);
    } else {
        vec3 fwd = normalize(e.dirPhase.xyz + vec3(0.0, 0.0, 1e-5));
        vec3 upRef = (abs(fwd.y) > 0.94) ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
        vec3 right = normalize(cross(upRef, fwd));
        vec3 up = cross(fwd, right);
        float cr = cos(e.extra.x), sr = sin(e.extra.x);
        vec3 rRoll = right * cr + up * sr;
        vec3 uRoll = -right * sr + up * cr;
        worldP = e.posScale.xyz + (rRoll * lp.x + uRoll * lp.y + fwd * lp.z) * scale;
        worldN = normalize(rRoll * localN.x + uRoll * localN.y + fwd * localN.z);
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
    vMisc = vec4(subStyle, e.extra.z, seed, phase);
}
)GLSL";

inline const char* kAquariumFS = R"GLSL(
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
    float fresnel = pow(clamp(1.0 - ndotv, 0.0, 1.0), 2.2);
    vec3 L = normalize(vec3(0.25, 0.95, 0.45));
    float diff = 0.45 + 0.55 * clamp(abs(dot(N, L)), 0.0, 1.0);

    if (vType < 3.5) {
        float stripe = 0.5 + 0.5 * sin(vUV.x * 18.0 + vUV.y * 12.0 - vMisc.w * 0.5);
        float circuit = step(0.76, fract(vUV.x * 7.5)) * 0.55;
        vec3 bodyCol = mix(vColA, vColB, stripe * 0.55 + vPart * 0.72);
        bodyCol = bodyCol * (0.48 + 0.65 * diff) + vColB * (fresnel * 1.25 + circuit * 0.65);
        float eyeDist = length((vUV - vec2(0.16, 0.25)) * vec2(3.5, 1.0));
        if (vPart < 0.5 && eyeDist < 0.28) {
            bodyCol += vec3(1.15, 1.25, 1.35) * (1.0 - eyeDist / 0.28);
        }
        float alpha = (vPart > 0.5) ? 0.78 : 1.0;
        FragColor = vec4(sanitizeColor(bodyCol * vEnergy), alpha);
        return;
    }

    if (vType < 4.5) {
        float vein = pow(0.5 + 0.5 * cos(vUV.x * TAU * 6.0), 4.0);
        float rim = fresnel * 1.45 + 0.22;
        float tentFade = (vPart > 0.5) ? (1.0 - vUV.y * 0.72) : (0.55 + 0.45 * vein);
        vec3 jCol = mix(vColA, vColB, vPart * 0.5 + fresnel * 0.5) * (rim + 0.55 * vein) * tentFade * vEnergy;
        float alpha = clamp((0.28 + fresnel * 0.68) * tentFade, 0.0, 1.0) * vMisc.y;
        FragColor = vec4(sanitizeColor(jCol), alpha);
        return;
    }

    if (vType < 5.5) {
        float tip = vUV.y;
        float edge = exp(-abs(vUV.x - 0.5) * 3.0);
        vec3 kCol = mix(vColA * 0.35, vColB * 1.15, tip * 0.85) * (0.55 + 0.65 * edge + fresnel * 0.45);
        FragColor = vec4(sanitizeColor(kCol * vEnergy), 1.0);
        return;
    }

    if (vType >= 6.5 && vType < 7.5) {
        if (vPart > 1.5) {
            float glowPulse = 1.2 + 0.55 * sin(vMisc.w * 2.5);
            vec3 lure = mix(vColB, vec3(0.25, 1.45, 1.55), fresnel * 0.5) * (1.4 + fresnel) * glowPulse;
            FragColor = vec4(sanitizeColor(lure * vEnergy), 1.0);
            return;
        }
        float spots = pow(max(0.0, sin(vUV.x * 22.0) * cos(vUV.y * 16.0)), 6.0);
        vec3 bodyCol = mix(vColA, vColB, vPart * 0.6 + spots * 0.55);
        bodyCol = bodyCol * (0.42 + 0.68 * diff) + vColB * (fresnel * 1.15 + spots * 0.65);
        float eyeDist = length((vUV - vec2(0.18, 0.24)) * vec2(3.2, 1.0));
        if (vPart < 0.5 && eyeDist < 0.25) {
            bodyCol += vec3(1.25, 1.45, 0.35) * (1.0 - eyeDist / 0.25);
        }
        FragColor = vec4(sanitizeColor(bodyCol * vEnergy), 1.0);
        return;
    }

    if (vType >= 7.5 && vType < 8.5) {
        float dots = pow(max(0.0, 0.5 + 0.5 * sin(vUV.x * 28.0) * sin(vUV.y * 28.0)), 6.0);
        vec3 sCol = mix(vColA, vColB, vPart * 0.65 + dots * 0.5) * (0.50 + 0.65 * diff + fresnel * 0.95);
        sCol += vColB * dots * 0.55;
        FragColor = vec4(sanitizeColor(sCol * vEnergy), 1.0);
        return;
    }

    if (vType >= 8.5) {
        float wave = 0.5 + 0.5 * sin(vUV.y * 12.0 - vMisc.w * 2.4);
        float suckers = (vPart > 0.5) ? pow(max(0.0, 0.5 + 0.5 * sin(vUV.y * 42.0)), 8.0) * 0.65 : 0.0;
        vec3 oCol = mix(vColA, vColB, wave * 0.55 + vPart * 0.35);
        oCol = oCol * (0.48 + 0.65 * diff) + vColB * (fresnel * 1.25 + suckers);
        float eyeD = length(vUV - vec2(0.25, 0.72));
        if (vPart < 0.5 && eyeD < 0.14) {
            oCol += vec3(1.30, 1.45, 0.55) * (1.0 - eyeD / 0.14);
        }
        FragColor = vec4(sanitizeColor(oCol * vEnergy), 1.0);
        return;
    }

    if (vMisc.x < 0.5) {
        float spec = pow(max(0.0, dot(reflect(-L, N), V)), 14.0);
        vec3 bCol = mix(vColA, vColB, fresnel) * (fresnel * 1.45 + 0.14) + vec3(1.25, 1.35, 1.45) * spec;
        FragColor = vec4(sanitizeColor(bCol * vEnergy), clamp(fresnel * 0.82 + spec * 0.65 + 0.08, 0.0, 1.0));
        return;
    }

    if (vMisc.x < 1.5) {
        float pulse = 0.75 + 0.35 * sin(vMisc.w * 2.0);
        vec3 fCol = mix(vColA, vColB, fresnel) * (0.85 + fresnel * 0.95) * pulse * vEnergy;
        FragColor = vec4(sanitizeColor(fCol), 0.95);
        return;
    }

    float ringProfile = sin(vUV.y * PI);
    vec3 rCol = mix(vColA, vColB, vUV.y) * ringProfile * vEnergy;
    FragColor = vec4(sanitizeColor(rCol), clamp(ringProfile * vMisc.y, 0.0, 1.0));
}
)GLSL";

} // namespace shaders
