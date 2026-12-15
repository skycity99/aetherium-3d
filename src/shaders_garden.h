#pragma once

namespace shaders {

inline const char* kGardenVS_Part1 = R"GLSL(
struct GardenEntity {
    vec4 posScale;
    vec4 dirPhase;
    vec4 colorA;
    vec4 colorB;
    vec4 extra;
};

layout(std430, binding = 3) readonly buffer GardenEntities {
    GardenEntity entities[];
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

void getFlowerVertex(float species, vec3 swayBloom, float phase, float seed, uint triId, uint triV,
                     out vec3 outP, out vec2 outUV, out float outPart) {
    outP = vec3(0.0);
    outUV = vec2(0.5);
    outPart = 1.0;

    float sx = swayBloom.x;
    float bloom = clamp(swayBloom.y, 0.30, 1.15);
    float sz = swayBloom.z;

    if (triId < 6u) {
        uint seg = triId / 2u;
        vec2 q; quadTriCorner(triId & 1u, triV, q);
        float v = (float(seg) + q.y) / 3.0;
        float bend = v * v;
        float w = mix(0.056, 0.028, v);
        outP = vec3(sx * bend + (q.x - 0.5) * w, v, sz * bend + (q.x - 0.5) * w * 0.5);
        outUV = vec2(q.x, v);
        outPart = 0.0;
        return;
    }

    if (triId < 10u) {
        uint li = (triId - 6u) / 2u;
        vec2 q; quadTriCorner(triId & 1u, triV, q);
        float baseV = (li == 0u) ? 0.34 : 0.54;
        float sgn = (li == 0u) ? -1.0 : 1.0;
        float bend = baseV * baseV;
        float leafLen = 0.42 * q.y;
        float leafW = sin(q.y * PI) * 0.14 * (q.x - 0.5) * 2.0;
        float flutter = sin(phase * 1.8 + float(li) * 2.1) * 0.04 * q.y;
        vec3 baseP = vec3(sx * bend, baseV, sz * bend);
        float ang = seed * TAU + sgn * 1.4;
        float ca = cos(ang), sa = sin(ang);
        outP = baseP + vec3(ca * leafLen - sa * leafW, 0.14 * q.y + flutter, sa * leafLen + ca * leafW);
        outUV = q;
        outPart = 0.0;
        return;
    }

    vec3 headC = vec3(sx, 1.0, sz);
    uint fTri = triId - 10u;
    vec3 pLocal = vec3(0.0);

    if (species < 0.5) {
        if (fTri < 16u) {
            uint pet = fTri / 2u;
            vec2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 8.0) + seed * TAU;
            float r = (0.05 + q.y * 0.48 * bloom);
            float spread = (q.x - 0.5) * sin(q.y * PI * 0.85) * 0.38 * bloom;
            float y = q.y * 0.22 * bloom - q.y * q.y * 0.06;
            pLocal = vec3(cos(th) * r - sin(th) * spread, y, sin(th) * r + cos(th) * spread);
            outUV = q;
            outPart = 1.0;
        } else {
            uint pet = (fTri - 16u) / 2u;
            vec2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 5.0) + 0.4 + seed * TAU;
            float r = (0.03 + q.y * 0.25 * bloom);
            float spread = (q.x - 0.5) * sin(q.y * PI * 0.85) * 0.23 * bloom;
            float y = 0.05 + q.y * 0.25 * bloom;
            pLocal = vec3(cos(th) * r - sin(th) * spread, y, sin(th) * r + cos(th) * spread);
            outUV = q;
            outPart = (q.y < 0.25) ? 2.0 : 1.0;
        }
    } else if (species < 1.5) {
        if (fTri < 20u) {
            uint pet = fTri / 2u;
            vec2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 10.0) + seed * TAU;
            float r = 0.14 + q.y * 0.48 * bloom;
            float w = (q.x - 0.5) * 0.22 * sin(q.y * PI * 0.9) * bloom;
            float y = 0.05 + sin(q.y * PI * 0.5) * 0.07;
            pLocal = vec3(cos(th) * r - sin(th) * w, y, sin(th) * r + cos(th) * w);
            outUV = q;
            outPart = 1.0;
        } else {
            uint seg = fTri - 20u;
            float th0 = float(seg % 6u) * (TAU / 6.0);
            float th1 = float((seg + 1u) % 6u) * (TAU / 6.0);
            vec3 pts[3] = vec3[3](
                vec3(0.0, 0.18 * bloom, 0.0),
                vec3(cos(th0) * 0.21 * bloom, 0.03, sin(th0) * 0.21 * bloom),
                vec3(cos(th1) * 0.21 * bloom, 0.03, sin(th1) * 0.21 * bloom)
            );
            pLocal = pts[triV];
            outUV = vec2(0.5);
            outPart = 2.0;
        }
    } else if (species < 2.5) {
        if (fTri < 24u) {
            uint cell = fTri / 2u;
            uint pet = cell / 2u;
            uint band = cell % 2u;
            vec2 q; quadTriCorner(fTri & 1u, triV, q);
            float u = (float(band) + q.y) * 0.5;
            float th = float(pet) * (TAU / 6.0) + seed * TAU;
            float r = sin(u * PI * 0.72) * 0.36 * bloom + 0.03;
            float w = (q.x - 0.5) * 0.30 * sin(u * PI * 0.85 + 0.15) * bloom;
            float y = u * 0.44 * bloom;
            pLocal = vec3(cos(th) * r - sin(th) * w, y, sin(th) * r + cos(th) * w);
            outUV = vec2(q.x, u);
            outPart = 1.0;
        } else {
            vec2 q; quadTriCorner(fTri & 1u, triV, q);
            float ang = (fTri >= 24u) ? seed : (seed + 1.57);
            pLocal = vec3(cos(ang) * (q.x - 0.5) * 0.09, q.y * 0.35 * bloom, sin(ang) * (q.x - 0.5) * 0.09);
            outUV = q;
            outPart = 2.0;
        }
    } else if (species < 3.5) {
        const vec3 cOffsets[3] = vec3[3](
            vec3(-0.30, 0.03,  0.17),
            vec3( 0.30, 0.10, -0.10),
            vec3( 0.00, 0.26,  0.14)
        );
        if (fTri < 15u) {
            uint bl = fTri / 5u;
            uint pet = fTri % 5u;
            float th = float(pet) * (TAU / 5.0) + seed * TAU + float(bl) * 0.7;
            float thL = th - 0.42; float thR = th + 0.42;
            vec3 pts[3] = vec3[3](
                cOffsets[bl],
                cOffsets[bl] + vec3(cos(thL) * 0.26 * bloom, 0.06, sin(thL) * 0.26 * bloom),
                cOffsets[bl] + vec3(cos(thR) * 0.26 * bloom, 0.06, sin(thR) * 0.26 * bloom)
            );
            pLocal = pts[triV];
            outUV = vec2(float(triV) * 0.5, (triV == 0u) ? 0.0 : 1.0);
            outPart = 1.0;
        } else if (fTri < 18u) {
            uint bl = fTri - 15u;
            float th0 = float(triV) * (TAU / 3.0);
            pLocal = cOffsets[bl] + vec3(cos(th0) * 0.07, 0.07, sin(th0) * 0.07);
            outUV = vec2(0.5);
            outPart = 2.0;
        } else {
            uint bl = (fTri - 18u) / 4u;
            uint pet = (fTri - 18u) % 4u;
            vec3 cOff = (bl == 0u) ? vec3(-0.14, -0.16, -0.22) : vec3(0.24, -0.10, 0.24);
            float th = float(pet) * (TAU / 4.0) + seed * 4.0;
            vec3 pts[3] = vec3[3](
                cOff,
                cOff + vec3(cos(th - 0.45) * 0.22 * bloom, 0.05, sin(th - 0.45) * 0.22 * bloom),
                cOff + vec3(cos(th + 0.45) * 0.22 * bloom, 0.05, sin(th + 0.45) * 0.22 * bloom)
            );
            pLocal = pts[triV];
            outUV = vec2(0.5, (triV == 0u) ? 0.0 : 1.0);
            outPart = 1.0;
        }
    } else if (species < 4.5) {
        if (fTri < 24u) {
            uint whorl = fTri / 6u;
            uint floret = (fTri % 6u) / 2u;
            float wy = mix(-0.34, 0.36, float(whorl) / 3.0);
            float rMax = mix(0.24, 0.11, float(whorl) / 3.0) * bloom;
            float th = float(floret) * (TAU / 3.0) + float(whorl) * 0.9 + seed * TAU;
            vec3 pts[3];
            if ((fTri & 1u) == 0u) {
                pts = vec3[3](vec3(0.0, wy, 0.0), vec3(cos(th - 0.5) * rMax, wy + 0.08, sin(th - 0.5) * rMax), vec3(cos(th) * rMax * 1.15, wy + 0.18, sin(th) * rMax * 1.15));
            } else {
                pts = vec3[3](vec3(0.0, wy, 0.0), vec3(cos(th) * rMax * 1.15, wy + 0.18, sin(th) * rMax * 1.15), vec3(cos(th + 0.5) * rMax, wy + 0.08, sin(th + 0.5) * rMax));
            }
            pLocal = pts[triV];
            outUV = vec2(0.5, (triV == 0u) ? 0.0 : 1.0);
            outPart = (whorl == 3u) ? 2.0 : 1.0;
        } else {
            vec2 q; quadTriCorner(fTri & 1u, triV, q);
            pLocal = vec3((q.x - 0.5) * 0.09, 0.36 + q.y * 0.16, (q.x - 0.5) * 0.09);
            outUV = q;
            outPart = 2.0;
        }
    } else {
        if (fTri < 12u) {
            uint pet = fTri / 2u;
            vec2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 6.0) + seed * TAU;
            float r = q.y * 0.52 * bloom;
            float w = (q.x - 0.5) * 0.28 * sin(q.y * PI) * bloom;
            float y = sin(q.y * PI * 0.7) * 0.13 * bloom;
            pLocal = vec3(cos(th) * r - sin(th) * w, y, sin(th) * r + cos(th) * w);
            outUV = q;
            outPart = 1.0;
        } else if (fTri < 22u) {
            uint pet = (fTri - 12u) / 2u;
            vec2 q; quadTriCorner(fTri & 1u, triV, q);
            float th = float(pet) * (TAU / 5.0) + 0.5 + seed * TAU;
            float r = 0.06 + q.y * 0.28 * bloom;
            float w = (q.x - 0.5) * 0.19 * sin(q.y * PI) * bloom;
            float y = 0.03 + q.y * 0.24 * bloom;
            pLocal = vec3(cos(th) * r - sin(th) * w, y, sin(th) * r + cos(th) * w);
            outUV = q;
            outPart = 1.0;
        } else {
            uint seg = fTri - 22u;
            float th0 = float(seg) * (TAU / 4.0);
            float th1 = float(seg + 1u) * (TAU / 4.0);
            vec3 pts[3] = vec3[3](
                vec3(0.0, 0.20 * bloom, 0.0),
                vec3(cos(th0) * 0.14 * bloom, 0.05, sin(th0) * 0.14 * bloom),
                vec3(cos(th1) * 0.14 * bloom, 0.05, sin(th1) * 0.14 * bloom)
            );
            pLocal = pts[triV];
            outUV = vec2(0.5);
            outPart = 2.0;
        }
    }

    float tiltX = 0.32 + sin(seed * TAU) * 0.18;
    float ctx = cos(tiltX), stx = sin(tiltX);
    pLocal.yz = vec2(pLocal.y * ctx - pLocal.z * stx, pLocal.y * stx + pLocal.z * ctx);
    pLocal.y += pLocal.x * sx * 0.45 + pLocal.z * sz * 0.45;
    outP = headC + pLocal;
}
)GLSL";

inline const char* kGardenVS_Part2 = R"GLSL(
void getCritterVertex(float eType, float subStyle, float phase, uint triId, uint triV,
                      out vec3 outP, out vec2 outUV, out float outPart) {
    outP = vec3(0.0);
    outUV = vec2(0.5);
    outPart = 0.0;

    if (eType < 6.5) {
        if (triId < 4u) {
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            if (triId < 2u) {
                outP = vec3((q.x - 0.5) * 0.08, (q.x - 0.5) * 0.05, mix(0.52, -0.52, q.y));
            } else {
                float sgn = (triId == 2u) ? 1.0 : -1.0;
                vec3 pts[3] = vec3[3](vec3(0.0, 0.02, 0.48), vec3(sgn * 0.22, 0.20, 0.84), vec3(sgn * 0.17, 0.17, 0.84));
                outP = pts[triV];
            }
            outUV = vec2(0.5);
            outPart = 0.0;
        } else {
            uint wf = triId - 4u;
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
                float a = mix(1.18, -0.32, tSel);
                float r = (0.32 + 0.92 * pow(sin(clamp(tSel, 0.02, 0.98) * PI), 0.58))
                        * (1.0 + 0.24 * exp(-pow((tSel - 0.30) * 3.8, 2.0)))
                        * (1.0 + 0.035 * sin(tSel * PI * 6.0))
                        * ((subStyle >= 1.5) ? 1.08 : 1.0);
                xFlat = sgn * (0.04 + uRad * cos(a) * r * 1.15);
                zFlat = 0.12 + uRad * sin(a) * r * 1.05;
            } else {
                float a = mix(-0.18, -1.52, tSel);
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
            outP = vec3(xFlat * cos(flap), abs(xFlat) * sin(flap) + uRad * 0.04, zFlat);
            outUV = vec2(uRad, (isHind == 0u) ? (tSel * 0.5) : (0.5 + tSel * 0.5));
            outPart = 1.0;
        }
    } else if (eType < 7.5) {
        if (triId < 24u) {
            uint seg = triId / 8u;
            uint side = (triId % 8u) / 2u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float u = (float(seg) + q.y) / 3.0;
            float r = pow(sin(clamp(u, 0.03, 0.97) * PI), 0.72) * 0.46;
            float z = mix(0.68, -0.72, u);
            float ang = (float(side) + q.x + 0.5) * (TAU * 0.25);
            outP = vec3(sin(ang) * r, cos(ang) * r, z);
            outUV = vec2(u, (float(side) + q.x) * 0.25);
            outPart = 0.0;
        } else {
            uint wIdx = (triId - 24u) / 3u;
            uint st = (triId - 24u) % 3u;
            float sgn = (wIdx < 2u) ? 1.0 : -1.0;
            float zOff = ((wIdx & 1u) == 0u) ? 0.22 : -0.10;
            float buzz = sin(phase) * 0.88;
            if (st < 2u) {
                vec2 q; quadTriCorner(st, triV, q);
                float x = sgn * mix(0.10, 0.98, q.y);
                outP = vec3(x * cos(buzz), 0.22 + abs(x) * sin(buzz), zOff + (q.x - 0.5) * 0.36);
            } else {
                float x = sgn * 0.98;
                vec3 pts[3] = vec3[3](
                    vec3(x * cos(buzz), 0.22 + abs(x) * sin(buzz), zOff - 0.18),
                    vec3(x * cos(buzz), 0.22 + abs(x) * sin(buzz), zOff + 0.18),
                    vec3((sgn * 1.24) * cos(buzz), 0.22 + 1.24 * sin(buzz), zOff)
                );
                outP = pts[triV];
            }
            outUV = vec2(0.5);
            outPart = 2.0;
        }
    } else if (eType < 8.5) {
        if (triId < 8u) {
            uint cell = triId / 2u;
            vec2 q; quadTriCorner(triId & 1u, triV, q);
            float u = (float(cell % 2u) + q.x) * 0.5;
            float v = (float(cell / 2u) + q.y) * 0.5;
            float w = sin(v * PI) * 0.48;
            vec3 p = vec3((u - 0.5) * 2.0 * w, sin(v * PI) * 0.14, (v - 0.5) * 1.15);
            p.xy = rot2(phase * 1.3) * p.xy;
            p.yz = rot2(phase * 0.85) * p.yz;
            outP = p;
            outUV = vec2(u, v);
            outPart = 1.0;
        }
    } else if (eType < 9.5) {
        if (triId < 12u) {
            vec3 p = vec3(0.0);
            if (subStyle < 0.5 && triId < 10u) {
                uint lobe = triId / 2u;
                vec2 q; quadTriCorner(triId & 1u, triV, q);
                float a = (float(lobe) - 2.0) * 0.62;
                float len = (lobe == 2u) ? 0.78 : ((lobe == 1u || lobe == 3u) ? 0.62 : 0.42);
                float w = sin(q.y * PI) * 0.22 * (q.x - 0.5) * 2.0;
                p = vec3(sin(a) * q.y * len + cos(a) * w, sin(q.y * PI) * 0.08, cos(a) * q.y * len - sin(a) * w - 0.25);
                outUV = q;
            } else if (triId < 8u) {
                uint cell = triId / 2u;
                vec2 q; quadTriCorner(triId & 1u, triV, q);
                float u = (float(cell % 2u) + q.x) * 0.5;
                float v = (float(cell / 2u) + q.y) * 0.5;
                float w = sin(v * PI) * 0.24;
                p = vec3((u - 0.5) * 2.0 * w, sin(v * PI) * 0.08, (v - 0.5) * 1.35);
                outUV = vec2(u, v);
            }
            p.xy = rot2(phase) * p.xy;
            p.xz = rot2(phase * 0.7) * p.xz;
            outP = p;
            outPart = 1.0;
        }
    } else {
        uint seg = triId / 2u;
        vec2 q; quadTriCorner(triId & 1u, triV, q);
        float theta = (float(seg) + q.x) * (TAU / 18.0);
        float r = mix(0.72, 1.00, q.y);
        outP = vec3(cos(theta) * r, sin(theta) * r, 0.0);
        outUV = q;
        outPart = q.y;
    }
}

void main() {
    uint instId = uint(gl_VertexID) / 108u;
    uint vIdx   = uint(gl_VertexID) % 108u;
    uint triId  = vIdx / 3u;
    uint triV   = vIdx % 3u;

    GardenEntity e = entities[instId];
    float eType    = e.colorA.w;
    float phase    = e.dirPhase.w;
    float subStyle = e.extra.y;
    float seed     = e.extra.w;
    float scale    = e.posScale.w;

    vec3 p0, p1, p2, lp;
    vec2 uv0, uv1, uv2, luv;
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

    vec3 localN = normalize(cross(p1 - p0, p2 - p0) + vec3(1e-6));
    vec3 worldP;
    vec3 worldN;
    if (eType < 5.5 || (eType >= 7.5 && eType < 9.5)) {
        worldP = e.posScale.xyz + lp * scale;
        worldN = localN;
    } else if (eType >= 9.5) {
        vec3 toCam = normalize(uCamPos - e.posScale.xyz);
        vec3 right = normalize(cross(vec3(0.0, 1.0, 0.0), toCam) + vec3(1e-5, 0.0, 0.0));
        vec3 up = cross(toCam, right);
        worldP = e.posScale.xyz + (right * lp.x + up * lp.y) * scale;
        worldN = toCam;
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

inline const char* kGardenFS = R"GLSL(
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
    vec3 L = normalize(vec3(0.45, 0.90, 0.35));
    float diff = 0.52 + 0.48 * clamp(abs(dot(N, L)), 0.0, 1.0);

    if (vType < 5.5) {
        if (vPart < 0.5) {
            vec3 stem = mix(vec3(0.05, 0.42, 0.12), vec3(0.18, 0.88, 0.24), vUV.y * 0.75 + 0.2);
            FragColor = vec4(sanitizeColor(stem * diff * vEnergy), 1.0);
            return;
        }
        if (vPart > 1.5) {
            vec3 ctr = vColB * (0.95 + fresnel * 0.75) * vEnergy;
            FragColor = vec4(sanitizeColor(ctr), 1.0);
            return;
        }
        float edgeShade = smoothstep(0.0, 0.18, min(vUV.x, 1.0 - vUV.x));
        vec3 pCol = mix(vColB, vColA, smoothstep(0.10, 0.75, vUV.y)) * (0.78 + 0.22 * edgeShade);
        pCol = pCol * (0.65 + 0.55 * diff) + vColB * fresnel * 0.48;
        FragColor = vec4(sanitizeColor(pCol * vEnergy), 1.0);
        return;
    }

    if (vType < 6.5) {
        if (vPart < 0.5) {
            FragColor = vec4(vec3(0.06, 0.04, 0.08), 1.0);
            return;
        }
        float u = vUV.x;
        float v = vUV.y;
        float border = smoothstep(0.96, 0.76, u);
        float pearls = smoothstep(0.65, 0.92, sin(v * 56.0))
                     * smoothstep(0.78, 0.86, u) * smoothstep(0.95, 0.87, u);
        float veins = pow(abs(sin(v * 34.0)), 14.0) * smoothstep(0.10, 0.65, u);
        float spot = exp(-dot(vUV - vec2(0.58, 0.22), vUV - vec2(0.58, 0.22)) * 42.0)
                   + exp(-dot(vUV - vec2(0.56, 0.74), vUV - vec2(0.56, 0.74)) * 48.0);
        vec3 wing = mix(vColA, vColB, v * 0.65 + spot * 0.95);
        wing = wing * (0.72 + 0.50 * diff + fresnel * 0.85) * (0.06 + 0.94 * border);
        wing = mix(wing, vec3(0.03, 0.02, 0.05), veins * 0.55 * border);
        wing += vec3(1.05, 1.00, 0.92) * pearls * 0.85;
        FragColor = vec4(sanitizeColor(wing * vEnergy), 1.0);
        return;
    }

    if (vType < 7.5) {
        if (vPart > 1.5) {
            vec3 wCol = vec3(0.96, 1.08, 1.25) * (0.65 + fresnel * 0.90);
            FragColor = vec4(sanitizeColor(wCol), 0.80);
            return;
        }
        float u = vUV.x;
        vec3 bCol;
        if (u < 0.16 || u > 0.90) {
            bCol = vec3(0.02, 0.02, 0.03);
        } else if (u < 0.34) {
            bCol = vec3(1.12, 0.84, 0.04);
        } else {
            float band = step(0.45, fract(u * 4.8));
            bCol = mix(vec3(0.02, 0.02, 0.03), vec3(1.18, 0.92, 0.02), band);
        }
        bCol = bCol * (0.62 + 0.60 * diff + fresnel * 0.32);
        FragColor = vec4(sanitizeColor(bCol * vEnergy), 1.0);
        return;
    }

    if (vType < 9.5) {
        float vein = exp(-abs(vUV.x - 0.5) * 10.0) * 0.35;
        vec3 col = mix(vColA, vColB, vUV.y * 0.5 + vein) * (0.68 + 0.48 * diff + fresnel * 0.45);
        FragColor = vec4(sanitizeColor(col * vEnergy), vMisc.y);
        return;
    }

    float ringProfile = sin(vUV.y * PI);
    vec3 rCol = mix(vColA, vColB, vUV.y) * ringProfile * vEnergy;
    FragColor = vec4(sanitizeColor(rCol), clamp(ringProfile * vMisc.y, 0.0, 1.0));
}
)GLSL";

inline const char* kEnvironmentFS_Part3D = R"GLSL(
vec3 renderGardenBackdrop(vec3 ro, vec3 rd, float t) {
    float atmo = uEnvFlag;
    float gust = uClearBursts[0].z;
    vec3 col = vec3(0.0);

    if (atmo < 0.5) {
        float h = clamp(rd.y * 0.5 + 0.5, 0.0, 1.0);
        vec3 skyBot = vec3(0.32, 0.72, 0.92);
        vec3 skyMid = vec3(0.12, 0.52, 0.88);
        vec3 skyTop = vec3(0.06, 0.30, 0.72);
        col = mix(skyBot, skyMid, smoothstep(0.45, 0.68, h));
        col = mix(col, skyTop, smoothstep(0.68, 0.98, h));

        if (rd.y > -0.02) {
            float cl = fastNoise3(vec3(rd.xz / (max(rd.y, 0.0) + 0.26) * 1.4 + vec2(t * 0.03, 0.0), 1.7));
            float cloud = smoothstep(0.10, 0.72, cl) * smoothstep(-0.02, 0.25, rd.y) * 0.28;
            col = mix(col, vec3(0.90, 0.96, 1.00), cloud);
        }
        col += vec3(0.45, 0.65, 0.50) * exp(-abs(rd.y) * 9.0) * 0.20;

        vec3 sunDir = normalize(vec3(0.48, 0.44, -0.75));
        float sunAlign = max(0.0, dot(rd, sunDir));
        col += vec3(1.00, 0.86, 0.52) * pow(sunAlign, 24.0) * 0.55;
        col += vec3(0.95, 0.90, 0.72) * pow(sunAlign, 5.0) * 0.14;
    } else if (atmo < 1.5) {
        col = vec3(0.002, 0.004, 0.014);
        if (rd.y > -0.05) {
            vec3 sp = floor(rd * 34.0);
            vec3 sr = hash33(sp);
            if (sr.x > 0.91) {
                vec3 sdir = normalize(sp + 0.5 + (sr - 0.5) * 0.4);
                float tw = 0.65 + 0.35 * sin(t * (2.0 + sr.y * 4.0) + sr.z * 20.0);
                float glow = exp(-length(rd - sdir) * 32.0) * tw;
                col += mix(vec3(0.45, 0.85, 1.25), vec3(1.15, 0.92, 0.55), sr.y) * glow * 0.75;
            }
        }
    } else {
        float h = clamp(rd.y * 0.5 + 0.5, 0.0, 1.0);
        vec3 twTop = vec3(0.04, 0.02, 0.14);
        vec3 twMid = vec3(0.24, 0.07, 0.30);
        vec3 twHor = vec3(0.68, 0.22, 0.24);
        col = mix(twHor, twMid, smoothstep(0.46, 0.66, h));
        col = mix(col, twTop, smoothstep(0.66, 0.95, h));
        vec3 sunDir = normalize(vec3(-0.35, 0.14, -0.92));
        float sunAlign = max(0.0, dot(rd, sunDir));
        col += vec3(1.00, 0.55, 0.18) * pow(sunAlign, 18.0) * 0.55;
    }

    float tGround = -1.0;
    float denomSlope = rd.y + 0.14 * rd.z;
    if (denomSlope < -0.004) {
        float tSlope = (-7.81 - (ro.y + 0.14 * ro.z)) / denomSlope;
        if (tSlope > 0.0 && (ro.z + rd.z * tSlope) <= -4.0) {
            tGround = tSlope;
        }
    }
    if (tGround < 0.0 && rd.y < -0.008) {
        float tFlat = (-7.25 - ro.y) / rd.y;
        if (tFlat > 0.0 && (ro.z + rd.z * tFlat) > -4.0) {
            tGround = tFlat;
        }
    }

    if (tGround > 0.0 && tGround < 155.0) {
        vec3 gp = ro + rd * tGround;
        float hillWave = 0.5 + 0.5 * sin(gp.x * 0.13 + gp.z * 0.10);
        float windRipple = 0.5 + 0.5 * sin(gp.x * 0.28 - t * 1.45 + gp.z * 0.16);
        float grassTex = fastNoise3(vec3(gp.xz * 0.65 - vec2(t * 0.25 * gust, 0.0), 2.1));
        float fade = exp(-tGround * 0.011);

        vec2 bUV1 = gp.xz * 1.15;
        vec2 loc1 = fract(bUV1) - 0.5;
        vec3 hr1 = hash33(vec3(floor(bUV1), 5.1));
        float dot1 = smoothstep(0.32, 0.05, length(loc1 - (hr1.xy - 0.5) * 0.58)) * step(0.18, hr1.z);

        vec2 bUV2 = gp.xz * 0.48 + vec2(3.7, 9.2);
        vec2 loc2 = fract(bUV2) - 0.5;
        vec3 hr2 = hash33(vec3(floor(bUV2), 11.3));
        float dot2 = smoothstep(0.35, 0.06, length(loc2 - (hr2.xy - 0.5) * 0.55)) * step(0.28, hr2.z);

        vec3 fPal1 = 0.55 + 0.45 * cos(TAU * (hr1.x * 1.7 + hr1.y * 0.6 + vec3(0.0, 0.33, 0.67)));
        vec3 fPal2 = 0.55 + 0.45 * cos(TAU * (hr2.y * 1.9 + vec3(0.12, 0.45, 0.80)));
        vec3 bokehFlowers = fPal1 * dot1 + fPal2 * dot2 * 0.85;
        float farWeight = smoothstep(4.0, 22.0, -gp.z + 6.0);

        if (atmo < 0.5) {
            vec3 grassDark = vec3(0.05, 0.34, 0.11);
            vec3 grassLit  = vec3(0.18, 0.66, 0.18);
            vec3 meadow = mix(grassDark, grassLit, 0.38 + 0.32 * hillWave + 0.18 * windRipple + 0.12 * grassTex);
            meadow = mix(meadow, bokehFlowers * 1.08, clamp((dot1 + dot2) * 0.72 * (0.35 + 0.65 * farWeight), 0.0, 0.90));
            float horizonMist = smoothstep(55.0, 145.0, tGround) * 0.55;
            col = mix(col, meadow, 0.96 * fade);
            col = mix(col, vec3(0.45, 0.78, 0.94), horizonMist * 0.55);
        } else if (atmo < 1.5) {
            vec3 meadowNight = vec3(0.004, 0.018, 0.009) * (0.7 + 0.5 * windRipple + 0.3 * grassTex);
            meadowNight += bokehFlowers * clamp((dot1 + dot2) * 0.28, 0.0, 0.42);
            col = mix(col, meadowNight, 0.92 * fade);
        } else {
            vec3 meadowTw = mix(vec3(0.03, 0.08, 0.04), vec3(0.16, 0.20, 0.06), hillWave * 0.5 + windRipple * 0.35);
            meadowTw = mix(meadowTw, bokehFlowers * vec3(1.1, 0.75, 0.55), clamp((dot1 + dot2) * 0.58, 0.0, 0.75));
            col = mix(col, meadowTw, 0.94 * fade);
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
    return renderGardenBackdrop(ro, rd, t);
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
