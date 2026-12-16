#pragma once

namespace shaders {

inline const char* kGLSLHeader = R"GLSL(#version 430 core
)GLSL";

inline const char* kCommonGLSL_A = R"GLSL(
const float PI = 3.14159265359;
const float TAU = 6.28318530718;

mat2 rot2(float a) {
    float c = cos(a);
    float s = sin(a);
    return mat2(c, -s, s, c);
}

float hash11(float p) {
    p = fract(p * 0.1031);
    p *= p + 33.33;
    p *= p + p;
    return fract(p);
}

float hash21(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

vec3 hash31(float p) {
    vec3 p3 = fract(vec3(p) * vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.xxy + p3.yzz) * p3.zyx);
}

vec3 hash33(vec3 p3) {
    p3 = fract(p3 * vec3(0.1031, 0.1030, 0.0973));
    p3 += dot(p3, p3.yxz + 33.33);
    return fract((p3.xxy + p3.yxx) * p3.zyx);
}

// 3D Simplex Noise
float snoise(vec3 v) {
    const vec2 C = vec2(1.0 / 6.0, 1.0 / 3.0);
    const vec4 D = vec4(0.0, 0.5, 1.0, 2.0);
    vec3 i  = floor(v + dot(v, C.yyy));
    vec3 x0 = v - i + dot(i, C.xxx);
    vec3 g = step(x0.yzx, x0.xyz);
    vec3 l = 1.0 - g;
    vec3 i1 = min(g.xyz, l.zxy);
    vec3 i2 = max(g.xyz, l.zxy);
    vec3 x1 = x0 - i1 + C.xxx;
    vec3 x2 = x0 - i2 + C.yyy;
    vec3 x3 = x0 - D.yyy;
    i = mod(i, 289.0);
    vec4 p = mod(((i.z + vec4(0.0, i1.z, i2.z, 1.0)) * 34.0 + 1.0) * (i.z + vec4(0.0, i1.z, i2.z, 1.0)), 289.0);
    p = mod(((p + i.y + vec4(0.0, i1.y, i2.y, 1.0)) * 34.0 + 1.0) * (p + i.y + vec4(0.0, i1.y, i2.y, 1.0)), 289.0);
    p = mod(((p + i.x + vec4(0.0, i1.x, i2.x, 1.0)) * 34.0 + 1.0) * (p + i.x + vec4(0.0, i1.x, i2.x, 1.0)), 289.0);
    vec3 ns = 0.142857142857 * D.wyz - D.xzx;
    vec4 j = p - 49.0 * floor(p * ns.z * ns.z);
    vec4 x_ = floor(j * ns.z);
    vec4 y_ = floor(j - 7.0 * x_);
    vec4 x = x_ * ns.x + ns.yyyy;
    vec4 y = y_ * ns.x + ns.yyyy;
    vec4 h = 1.0 - abs(x) - abs(y);
    vec4 b0 = vec4(x.xy, y.xy);
    vec4 b1 = vec4(x.zw, y.zw);
    vec4 s0 = floor(b0) * 2.0 + 1.0;
    vec4 s1 = floor(b1) * 2.0 + 1.0;
    vec4 sh = -step(h, vec4(0.0));
    vec4 a0 = b0.xzyw + s0.xzyw * sh.xxyy;
    vec4 a1 = b1.xzyw + s1.xzyw * sh.zzww;
    vec3 p0 = vec3(a0.xy, h.x);
    vec3 p1 = vec3(a0.zw, h.y);
    vec3 p2 = vec3(a1.xy, h.z);
    vec3 p3 = vec3(a1.zw, h.w);
    vec4 norm = 1.79284291400159 - 0.85373472095314 * vec4(dot(p0,p0), dot(p1,p1), dot(p2,p2), dot(p3,p3));
    p0 *= norm.x; p1 *= norm.y; p2 *= norm.z; p3 *= norm.w;
    vec4 m = max(0.6 - vec4(dot(x0,x0), dot(x1,x1), dot(x2,x2), dot(x3,x3)), 0.0);
    m = m * m;
    return 42.0 * dot(m * m, vec4(dot(p0,x0), dot(p1,x1), dot(p2,x2), dot(p3,x3)));
}
)GLSL";

inline const char* kCommonGLSL_B = R"GLSL(
float fastNoise3(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float n000 = fract(sin(dot(i + vec3(0,0,0), vec3(127.1, 311.7, 74.7))) * 43758.5453);
    float n100 = fract(sin(dot(i + vec3(1,0,0), vec3(127.1, 311.7, 74.7))) * 43758.5453);
    float n010 = fract(sin(dot(i + vec3(0,1,0), vec3(127.1, 311.7, 74.7))) * 43758.5453);
    float n110 = fract(sin(dot(i + vec3(1,1,0), vec3(127.1, 311.7, 74.7))) * 43758.5453);
    float n001 = fract(sin(dot(i + vec3(0,0,1), vec3(127.1, 311.7, 74.7))) * 43758.5453);
    float n101 = fract(sin(dot(i + vec3(1,0,1), vec3(127.1, 311.7, 74.7))) * 43758.5453);
    float n011 = fract(sin(dot(i + vec3(0,1,1), vec3(127.1, 311.7, 74.7))) * 43758.5453);
    float n111 = fract(sin(dot(i + vec3(1,1,1), vec3(127.1, 311.7, 74.7))) * 43758.5453);
    float nx00 = mix(n000, n100, f.x);
    float nx10 = mix(n010, n110, f.x);
    float nx01 = mix(n001, n101, f.x);
    float nx11 = mix(n011, n111, f.x);
    return mix(mix(nx00, nx10, f.y), mix(nx01, nx11, f.y), f.z) * 2.0 - 1.0;
}

float fbm3(vec3 p) {
    float v = 0.0;
    float a = 0.5;
    for (int i = 0; i < 3; ++i) {
        v += a * fastNoise3(p);
        p = p * 2.03 + vec3(17.1, 31.7, 11.3);
        a *= 0.5;
    }
    return v;
}

vec3 curlNoise(vec3 p) {
    const float e = 0.12;
    float nx = fastNoise3(p + vec3(0.0, e, 0.0)) - fastNoise3(p - vec3(0.0, 0.0, e));
    float ny = fastNoise3(p + vec3(0.0, 0.0, e)) - fastNoise3(p - vec3(e, 0.0, 0.0));
    float nz = fastNoise3(p + vec3(e, 0.0, 0.0)) - fastNoise3(p - vec3(0.0, e, 0.0));
    return normalize(vec3(nx, ny, nz) + vec3(1e-5));
}

vec3 evalPalette(float t, vec3 c0, vec3 c1, vec3 c2, vec3 c3) {
    float p = fract(t) * 4.0;
    float f = smoothstep(0.0, 1.0, fract(p));
    vec3 col;
    if (p < 1.0)      col = mix(c0, c1, f);
    else if (p < 2.0) col = mix(c1, c2, f);
    else if (p < 3.0) col = mix(c2, c3, f);
    else              col = mix(c3, c0, f);
    float mn = min(col.r, min(col.g, col.b));
    float mx = max(col.r, max(col.g, col.b));
    col = max(col - vec3(mn * 0.85), vec3(0.0));
    float newMx = max(col.r, max(col.g, col.b));
    if (newMx > 1e-4) col *= (mx / newMx);
    return col * 1.28;
}

vec3 sanitizeColor(vec3 c) {
    if (any(isnan(c)) || any(isinf(c))) return vec3(0.0);
    return clamp(c, vec3(0.0), vec3(16.0));
}

// Shared centerline for Doraemon Time Machine 3D curved wormhole tunnel
vec2 tunnelPath(float z, float t, vec4 paramsA) {
    float ampX = 2.2 + 0.9 * paramsA.x;
    float ampY = 1.8 + 0.7 * paramsA.y;
    float freq = 0.095 + 0.03 * paramsA.z;
    return vec2(
        sin(z * freq + t * 0.85) * ampX + cos(z * freq * 0.45 - t * 0.55) * 1.1,
        cos(z * freq * 0.82 - t * 0.72) * ampY + sin(z * freq * 0.37 + t * 0.48) * 0.9
    );
}
)GLSL";

inline const char* kFullscreenVS = R"GLSL(
out vec2 vUV;
void main() {
    vec2 pos = vec2((gl_VertexID == 1) ? 3.0 : -1.0, (gl_VertexID == 2) ? 3.0 : -1.0);
    vUV = 0.5 * pos + 0.5;
    gl_Position = vec4(pos, 0.0, 1.0);
}
)GLSL";

inline const char* kEnvironmentFS_Part1 = R"GLSL(
in vec2 vUV;
out vec4 FragColor;

uniform vec2 uResolution;
uniform float uTime;
uniform int uTheme;
uniform int uPrevTheme;
uniform float uTransition;
uniform vec4 uParamsA;
uniform vec4 uParamsB;
uniform vec3 uCamPos;
uniform vec3 uCamForward;
uniform vec3 uCamRight;
uniform vec3 uCamUp;
uniform vec3 uPalA;
uniform vec3 uPalB;
uniform vec3 uPalC;
uniform vec3 uPalD;
uniform float uPulse;
uniform float uQuality;       // 0.6 (Eco) .. 1.0 (Ultra)
uniform float uEnvFlag;
uniform vec4 uClearBursts[4];
uniform vec4 uAudio;          // x=bass, y=mid, z=treble, w=overall
uniform vec4 uAudioBands[4];  // 16 spectrum bands packed into 4 vec4s

// Procedural glowing Doraemon-style Time Machine analog clock
vec3 evalTimeClock(vec2 p, float speedScale, float seed, float t) {
    float r = length(p);
    float ang = atan(p.y, p.x);

    // Outer neon rim & inner bevel
    float rim = exp(-abs(r - 0.84) * 32.0) + 0.50 * exp(-abs(r - 0.72) * 36.0);
    float faceGlow = smoothstep(0.84, 0.0, r) * 0.09;

    // 12 hour tick marks
    float tickAng = mod(ang + PI, TAU / 12.0) - TAU / 24.0;
    float tick = exp(-abs(tickAng) * 58.0) * smoothstep(0.56, 0.62, r) * smoothstep(0.76, 0.70, r);

    // Rapidly spinning minute & hour hands
    float minAng = t * speedScale * (2.6 + seed * 1.7) + seed * 6.28;
    float hrAng  = t * speedScale * (0.45 + seed * 0.3) + seed * 3.14;

    vec2 dMin = vec2(cos(minAng), sin(minAng));
    vec2 dHr  = vec2(cos(hrAng), sin(hrAng));

    float projMin = clamp(dot(p, dMin), 0.0, 0.62);
    float distMin = length(p - dMin * projMin);
    float handMin = exp(-distMin * 46.0);

    float projHr = clamp(dot(p, dHr), 0.0, 0.40);
    float distHr = length(p - dHr * projHr);
    float handHr = exp(-distHr * 36.0);

    float centerHub = exp(-r * 22.0);

    vec3 rimCol = evalPalette(seed * 1.3 + t * 0.12, uPalA, uPalB, uPalC, uPalD);
    vec3 handCol = evalPalette(seed * 1.3 + 0.25 + t * 0.12, uPalA, uPalB, uPalC, uPalD) * 1.15;
    vec3 col = rimCol * (rim * 0.78 + faceGlow + tick * 0.72) + handCol * (handMin * 0.85 + handHr * 0.85 + centerHub * 0.75);
    return col;
}

// Theme 0: Doraemon Time Machine 3D Curved Wormhole + Floating Clocks
vec3 renderTimeMachine(vec3 ro, vec3 rd, float t) {
    float camZ = t * (9.5 + 3.0 * uParamsA.w);
    vec2 camCenter = tunnelPath(camZ, t, uParamsA);

    vec3 col = vec3(0.005, 0.004, 0.018);
    vec3 accumGlow = vec3(0.0);
    float hitT = -1.0;
    vec3 hitPos = vec3(0.0);

    // Raymarch curved spacetime tunnel cylinder
    float marchT = 0.4;
    int maxSteps = int(mix(18.0, 30.0, uQuality));
    for (int i = 0; i < maxSteps; ++i) {
        vec3 p = vec3(ro.xy + camCenter, camZ) + rd * marchT;
        vec2 c = tunnelPath(p.z, t, uParamsA);
        vec2 d = p.xy - c;
        float wallR = 4.45 + 0.55 * sin(p.z * 0.35 + t * 2.0) * sin(atan(d.y, d.x) * 3.0);
        float distToWall = wallR - length(d);

        if (distToWall < 0.10) {
            hitT = marchT;
            hitPos = p;
            break;
        }
        marchT += clamp(distToWall * 0.65, 0.18, 1.35);
        if (marchT > 44.0) break;
    }

    if (hitT > 0.0) {
        vec2 c = tunnelPath(hitPos.z, t, uParamsA);
        vec2 d = hitPos.xy - c;
        float ang = atan(d.y, d.x);
        float u = ang / TAU + 0.5;
        float twist = hitPos.z * 0.095 + sin(hitPos.z * 0.14 - t * 1.4) * 0.35;
        float v = hitPos.z * 0.32;

        // Psychedelic warped multi-color spacetime tiles with dark contrasting borders
        vec2 gridUV = vec2(u * 12.0 + twist * 1.8, v * 1.25);
        vec2 cell = floor(gridUV);
        vec2 fuv = fract(gridUV) - 0.5;
        float cellRnd = hash21(cell);

        float cellBorder = smoothstep(0.45, 0.49, max(abs(fuv.x), abs(fuv.y)));
        float cellDarkGap = smoothstep(0.48, 0.36, max(abs(fuv.x), abs(fuv.y)));
        float waveBand = 0.5 + 0.5 * sin(u * TAU * 5.0 + hitPos.z * 0.55 - t * 3.8);

        // High-chroma rainbow spread across tiles and spiral bands (seamless u*1.0 wrap)
        float hueTile = u * 1.0 + hitPos.z * 0.035 - t * 0.22 + cellRnd * 0.14;
        vec3 tileCol = evalPalette(hueTile, uPalA, uPalB, uPalC, uPalD);
        vec3 neonStripe = evalPalette(hueTile + 0.25, uPalA, uPalB, uPalC, uPalD);

        vec3 wallCol = tileCol * (0.42 + 0.58 * waveBand) * (0.20 + 0.80 * cellDarkGap)
                     + neonStripe * cellBorder * 0.95;
        if (cellRnd > 0.74) {
            wallCol += evalTimeClock(fuv * 2.15, 1.3 + cellRnd * 2.0, cellRnd, t) * 1.05;
        }

        // Colorful high-speed energy ribbons
        float streak = pow(max(0.0, sin(u * TAU * 14.0 + hitPos.z * 0.85 - t * 6.5)), 8.0);
        wallCol += evalPalette(u * 1.0 - t * 0.35, uPalA, uPalB, uPalC, uPalD) * streak * 0.85;

        float fog = exp(-hitT * 0.054);
        vec3 farSpiral = evalPalette(u * 2.0 - t * 0.35, uPalA, uPalB, uPalC, uPalD) * 0.18;
        col = mix(vec3(0.005, 0.004, 0.018) + farSpiral, wallCol, fog);
    }

    // Floating holographic clocks rushing past the camera inside the tunnel
    for (int k = 0; k < 5; ++k) {
        float fk = float(k);
        float zPlane = floor((camZ + 2.0) / 7.5) * 7.5 + fk * 7.5 + 3.5;
        float relZ = zPlane - camZ;
        if (relZ > 0.8 && rd.z > 0.08) {
            float tPlane = relZ / rd.z;
            if (tPlane > 0.0 && (hitT < 0.0 || tPlane < hitT)) {
                vec3 pPlane = vec3(ro.xy + camCenter, camZ) + rd * tPlane;
                vec2 cPlane = tunnelPath(zPlane, t, uParamsA);
                float slotSeed = hash11(floor(zPlane * 0.21) + fk * 13.7);
                vec2 offset = vec2(cos(slotSeed * TAU + t * 0.6), sin(slotSeed * TAU * 1.3 - t * 0.5)) * 1.95;
                vec2 localP = (pPlane.xy - cPlane - offset) / (0.85 + 0.35 * sin(slotSeed * 19.0));
                localP = rot2(sin(t * 0.5 + slotSeed * 6.28) * 0.35) * localP;
                float rClock = length(localP);
                if (rClock < 1.05) {
                    vec3 clk = evalTimeClock(localP, (slotSeed > 0.5 ? 1.0 : -1.2) * (1.2 + slotSeed), slotSeed, t);
                    float fade = smoothstep(34.0, 5.0, relZ) * smoothstep(0.8, 3.0, relZ);
                    accumGlow += clk * fade * 0.72;
                }
            }
        }
    }

    // Colorful swirling temporal vortex at vanishing point (no blinding white spotlight)
    vec2 farCenter = tunnelPath(camZ + 24.0, t, uParamsA);
    vec3 portalDir = normalize(vec3((farCenter - camCenter) * 0.28, 1.0));
    float portalAlign = max(0.0, dot(rd, portalDir));
    float portalAng = atan(rd.y - portalDir.y, rd.x - portalDir.x);
    float swirlArms = 0.5 + 0.5 * sin(portalAng * 6.0 - t * 4.2 + (1.0 - portalAlign) * 18.0);
    float portalRing = pow(portalAlign, 10.0) * (0.45 + 0.55 * swirlArms) * 0.62;
    vec3 portalCol = evalPalette(portalAng / TAU + t * 0.25 + (1.0 - portalAlign) * 1.5, uPalA, uPalB, uPalC, uPalD);

    return col + accumGlow + portalCol * portalRing * (1.0 + 0.25 * uPulse);
}

// Theme 1: Milky Way Galaxy Backdrop
vec3 renderMilkyWay(vec3 rd, float t) {
    vec3 p = rd;
    p.yz = rot2(0.42 + 0.12 * sin(t * 0.11)) * p.yz;
    p.xz = rot2(t * 0.045) * p.xz;

    vec3 col = vec3(0.005, 0.007, 0.018);

    // Twinkling multi-layer stars across celestial sphere
    for (int i = 0; i < 3; ++i) {
        float scale = 28.0 + float(i) * 34.0;
        vec3 grid = floor(p * scale);
        vec3 f = fract(p * scale) - 0.5;
        vec3 rnd = hash33(grid + float(i) * 19.3);
        float starMask = step(0.91 - float(i) * 0.02, rnd.x);
        float d = length(f - (rnd - 0.5) * 0.55);
        float twinkle = 0.65 + 0.35 * sin(t * (2.5 + rnd.y * 5.0) + rnd.z * 20.0);
        float b = exp(-d * 18.0) * starMask * twinkle;
        vec3 starCol = mix(vec3(0.65, 0.82, 1.3), vec3(1.3, 0.95, 0.72), rnd.y);
        col += starCol * b * (1.1 - float(i) * 0.22);
    }

    // Galactic plane glow & dark dust lane
    float planeDist = abs(p.y);
    float band = exp(-planeDist * 7.5);
    float ang = atan(p.z, p.x);
    float n1 = fbm3(p * 3.8 + vec3(t * 0.03, 0.0, -t * 0.02));
    float n2 = fbm3(p * 8.2 - vec3(0.0, t * 0.02, 0.0));
    float dust = smoothstep(-0.15, 0.45, n2) * exp(-planeDist * 18.0);

    vec3 coreCol = evalPalette(0.15 + n1 * 0.25, uPalA, uPalB, uPalC, uPalD);
    vec3 armCol  = evalPalette(ang / TAU + n1 * 0.35 + t * 0.04, uPalA, uPalB, uPalC, uPalD);
    float bulge = exp(-length(p - normalize(vec3(0.25, 0.0, 0.96))) * 3.8);

    col += (armCol * band * (0.45 + 0.85 * max(0.0, n1 + 0.4)) + coreCol * bulge * 1.15);
    col *= (1.0 - 0.62 * dust);
    return col;
}

// Theme 2: Deep Space Volumetric Nebula
vec3 renderNebula(vec3 rd, float t) {
    vec3 col = vec3(0.008, 0.006, 0.022);
    vec3 p = rd * 2.2;
    p.xy = rot2(t * 0.04) * p.xy;

    // 2-3 volumetric FBM nebula strata
    int strata = (uQuality > 0.85) ? 3 : 2;
    for (int i = 0; i < strata; ++i) {
        float fi = float(i);
        vec3 q = p * (1.25 + fi * 0.65) + vec3(sin(t * 0.08 + fi), cos(t * 0.07 - fi), t * 0.05);
        float f = fbm3(q + curlNoise(q * 0.6) * 0.55);
        float density = smoothstep(-0.12, 0.72, f);
        vec3 c = evalPalette(f * 0.65 + fi * 0.21 + t * 0.035, uPalA, uPalB, uPalC, uPalD);
        col += c * density * (0.42 - fi * 0.06);
    }

    // Internal glowing stars with soft diffraction spikes
    vec3 starCell = floor(rd * 22.0);
    vec3 starRnd = hash33(starCell);
    if (starRnd.x > 0.92) {
        vec3 starDir = normalize(starCell + 0.5 + (starRnd - 0.5) * 0.4);
        float ang = length(rd - starDir) * 24.0;
        float glow = exp(-ang * 2.4);
        vec3 sc = evalPalette(starRnd.y + t * 0.05, uPalA, uPalB, uPalC, uPalD) + vec3(0.5);
        col += sc * glow * 1.1;
    }
    return col;
}
)GLSL";

inline const char* kEnvironmentFS_Part2 = R"GLSL(
// Theme 3: 3D Physics Spacetime Gravity-Well Grid & EM Field
vec3 renderPhysicsBackdrop(vec3 ro, vec3 rd, float t) {
    vec3 col = vec3(0.008, 0.012, 0.03);

    // Ray-intersect warped y = -3.8 spacetime fabric plane
    if (rd.y < -0.02) {
        float tHit = (-3.8 - ro.y) / rd.y;
        if (tHit > 0.0 && tHit < 90.0) {
            vec3 hp = ro + rd * tHit;
            // 3 orbiting gravity cores
            vec2 m0 = vec2(cos(t * 0.9), sin(t * 0.9)) * 4.2;
            vec2 m1 = vec2(cos(t * 0.9 + 2.094), sin(t * 0.9 + 2.094)) * 4.2;
            vec2 m2 = vec2(cos(t * 0.9 + 4.188), sin(t * 0.9 + 4.188)) * 4.2;

            float warp = 1.6 / (0.6 + length(hp.xz - m0))
                       + 1.6 / (0.6 + length(hp.xz - m1))
                       + 1.6 / (0.6 + length(hp.xz - m2));
            vec2 gCoord = hp.xz * (0.9 + 0.15 * warp) + vec2(0.0, warp * 0.35);
            vec2 grid = abs(fract(gCoord) - 0.5);
            float line = exp(-min(grid.x, grid.y) * 22.0);
            float ripple = 0.5 + 0.5 * sin(length(hp.xz) * 2.5 - t * 4.0 + warp * 3.0);

            vec3 gridCol = evalPalette(warp * 0.25 + length(hp.xz) * 0.04 - t * 0.1, uPalA, uPalB, uPalC, uPalD);
            float fade = exp(-tHit * 0.028);
            col += gridCol * (line * 0.85 + ripple * 0.14) * fade;
        }
    }

    // Subtle glowing dipole field glow at center
    float centerRay = length(cross(ro, rd));
    float fieldGlow = exp(-centerRay * 0.38) * 0.35;
    col += evalPalette(t * 0.08 + rd.y * 0.3, uPalA, uPalB, uPalC, uPalD) * fieldGlow;
    return col;
}

// Theme 4: Quantum Curl-Noise Aurora Curtains
vec3 renderAurora(vec3 rd, float t) {
    vec3 col = vec3(0.005, 0.012, 0.025);
    float horizon = smoothstep(-0.3, 0.65, rd.y);
    for (int i = 0; i < 4; ++i) {
        float fi = float(i);
        vec2 uv = rd.xz / (abs(rd.y) + 0.35);
        uv = rot2(fi * 0.4 + t * 0.04) * uv;
        float n = fbm3(vec3(uv * (1.1 + fi * 0.3), t * 0.18 + fi * 1.7));
        float curtain = exp(-abs(n) * 7.5) * (0.5 + 0.5 * sin(uv.x * 3.0 + n * 5.0 - t * 1.2));
        vec3 ac = evalPalette(n * 0.8 + fi * 0.25 + t * 0.06, uPalA, uPalB, uPalC, uPalD);
        col += ac * curtain * (0.45 + 0.4 * horizon);
    }
    return col;
}

// Theme 5: Hyper-Chaos Volumetric Prism Aura
vec3 renderChaosBackdrop(vec3 rd, float t) {
    float n = fbm3(rd * 3.0 + vec3(t * 0.12, -t * 0.09, t * 0.07));
    vec3 c1 = evalPalette(n * 0.7 + t * 0.05, uPalA, uPalB, uPalC, uPalD);
    float ring = exp(-abs(length(rd.xy) - 0.55 - 0.12 * sin(t * 1.3 + atan(rd.y, rd.x) * 3.0)) * 12.0);
    return vec3(0.01, 0.008, 0.025) + c1 * (0.28 + 0.35 * max(0.0, n)) + c1 * ring * 0.35;
}

// Theme 6: Sacred 3D Mandala Kaleidoscope Rays
vec3 renderMandalaBackdrop(vec3 rd, float t) {
    vec2 p = rd.xy / (abs(rd.z) + 0.65);
    float r = length(p);
    float ang = atan(p.y, p.x);
    float petals = 6.0 + floor(mod(uParamsA.x * 5.0, 6.0)) * 2.0;
    float sym = abs(sin(ang * petals + t * 0.5 + r * 3.0));
    float rings = 0.5 + 0.5 * cos(r * 14.0 - t * 2.5 + sym * 2.0);
    float mandala = pow(sym, 3.0) * rings * exp(-r * 0.75);
    vec3 c = evalPalette(r * 0.35 - t * 0.1 + sym * 0.25, uPalA, uPalB, uPalC, uPalD);
    return vec3(0.012, 0.006, 0.028) + c * mandala * 0.85;
}

// Theme 7: Supernova Shockwave & Pulsar Beams
vec3 renderSupernovaBackdrop(vec3 rd, float t) {
    float cycle = fract(t * 0.16);
    float shockR = cycle * 1.4;
    float r = length(rd.xy);
    float ang = atan(rd.y, rd.x);
    float rays = pow(0.5 + 0.5 * sin(ang * 14.0 + t * 2.4 + snoise(rd * 4.0) * 2.0), 4.0);
    float shock = exp(-abs(r - shockR) * 14.0) * (1.0 - cycle);
    float core = exp(-r * 3.2) * (0.55 + 0.55 * uPulse);
    vec3 c = evalPalette(r * 0.45 - t * 0.18 + rays * 0.2, uPalA, uPalB, uPalC, uPalD);
    return vec3(0.015, 0.005, 0.015) + c * (core + rays * 0.28 * exp(-r * 1.2) + shock * 0.95);
}

// Theme 8: Hyper Tetris AI Cyber Backdrop + Clear Shockwave Ripples
vec3 renderTetrisBackdrop(vec3 ro, vec3 rd, float t) {
    vec3 col = vec3(0.008, 0.010, 0.028);

    // Subtle deep-space twinkling stars behind arena
    vec3 sp = floor(rd * 34.0);
    vec3 sr = hash33(sp);
    if (sr.x > 0.94) {
        vec3 sdir = normalize(sp + 0.5 + (sr - 0.5) * 0.4);
        float glow = exp(-length(rd - sdir) * 42.0);
        col += evalPalette(sr.y + t * 0.03, uPalA, uPalB, uPalC, uPalD) * glow * 0.65;
    }

    // Perspective cyber floor & ceiling grid
    float burstGlow = 0.0;
    for (int bi = 0; bi < 4; ++bi) {
        if (uClearBursts[bi].y < 0.9 && uClearBursts[bi].z > 1.15) {
            burstGlow = max(burstGlow, (1.0 - uClearBursts[bi].y / 0.9) * clamp(uClearBursts[bi].z - 1.15, 0.0, 1.0));
        }
    }
    if (abs(rd.y) > 0.03) {
        float planeY = (rd.y < 0.0) ? -11.5 : 11.5;
        float tHit = (planeY - ro.y) / rd.y;
        if (tHit > 0.0 && tHit < 120.0) {
            vec3 hp = ro + rd * tHit;
            vec2 gCoord = hp.xz * 0.45 + vec2(0.0, t * 0.35);
            vec2 grid = abs(fract(gCoord) - 0.5);
            float line = exp(-min(grid.x, grid.y) * 26.0);
            vec3 gc = evalPalette(length(hp.xz) * 0.03 - t * 0.06, uPalA, uPalB, uPalC, uPalD);
            float fade = exp(-tHit * 0.025);
            col += gc * line * (0.42 + burstGlow * 0.55) * fade;
        }
    }

    // Back-wall subtle cyber matrix grid + line-clear horizontal shockwave ripples
    if (rd.z < -0.05) {
        float tBack = (-4.5 - ro.z) / rd.z;
        if (tBack > 0.0 && tBack < 120.0) {
            vec3 bp = ro + rd * tBack;
            vec2 bgrid = abs(fract(bp.xy) - 0.5);
            float bline = exp(-min(bgrid.x, bgrid.y) * 32.0) * (0.16 + burstGlow * 0.25);
            vec3 bc = evalPalette(bp.y * 0.04 + t * 0.05, uPalA, uPalB, uPalC, uPalD);
            col += bc * bline * smoothstep(26.0, 12.0, abs(bp.x)) * smoothstep(15.0, 8.0, abs(bp.y));

            for (int i = 0; i < 4; ++i) {
                float age = uClearBursts[i].y;
                float inten = uClearBursts[i].z;
                if (age < 1.2 && inten > 0.05) {
                    float dy = abs(bp.y - uClearBursts[i].x);
                    float wave = exp(-abs(dy - age * 14.0) * 3.5) * (1.0 - age / 1.2) * inten;
                    float extraFx = clamp((inten - 1.15) * 1.1, 0.0, 1.0);
                    float distR = length(vec2(bp.x * 0.45, dy));
                    float waveRing = exp(-abs(distR - age * 16.0) * 2.2) * (1.0 - age / 1.2) * extraFx * 0.75;
                    float coreFlash = exp(-dy * 2.2) * exp(-age * 6.5) * extraFx * 0.95;
                    vec3 wc = evalPalette(uClearBursts[i].w + age * 0.6, uPalA, uPalB, uPalC, uPalD) + vec3(0.35);
                    col += wc * (wave * 0.95 + waveRing + coreFlash);
                }
            }
        }
    }
    return col;
}

// Theme 9: Quantum Electrons (Pulsing Nucleus + High-Voltage Lightning Arcs)
vec3 renderElectronsBackdrop(vec3 ro, vec3 rd, float t) {
    vec3 col = vec3(0.008, 0.008, 0.028);

    // Closest approach to atomic core (0,0,0)
    float tProj = max(dot(-ro, rd), 0.1);
    vec3 closest = ro + rd * tProj;
    float dCore = length(closest);

    // Pulsing 3D proton-neutron cluster glow (vivid cobalt / magenta / crimson, zero white-out)
    for (int i = 0; i < 6; ++i) {
        float fi = float(i);
        vec3 nPos = vec3(
            sin(t * 2.4 + fi * 2.1),
            cos(t * 2.1 - fi * 1.7),
            sin(t * 1.9 + fi * 3.1)
        ) * 0.72;
        float tN = max(dot(nPos - ro, rd), 0.1);
        float distN = length(ro + rd * tN - nPos);
        float sphere = exp(-distN * distN * 5.2);
        vec3 nCol = (mod(fi, 2.0) < 0.5)
            ? vec3(1.15, 0.18, 0.65)  // Proton: hot crimson-magenta
            : vec3(0.15, 0.72, 1.25); // Neutron: electric cyan-cobalt
        col += nCol * sphere * 0.34;
    }

    // Concentric electromagnetic field interference ripples around nucleus
    float emWave = 0.5 + 0.5 * sin(dCore * 2.6 - t * 6.5);
    float emField = exp(-dCore * 0.16) * (0.14 + 0.18 * emWave);
    col += evalPalette(dCore * 0.08 - t * 0.18, uPalA, uPalB, uPalC, uPalD) * emField;

    // 6 crackling radial Tesla lightning arcs snapping across the 2D screen-projected plane
    float ang = atan(closest.y, closest.x);
    for (int b = 0; b < 6; ++b) {
        float fb = float(b);
        float boltTick = floor(t * 18.0 + fb * 2.3);
        float baseAng = fb * (TAU / 6.0) + t * 0.45 + hash11(boltTick + fb) * 0.65;
        float jag = snoise(vec3(dCore * 1.15, boltTick * 0.37, fb * 4.1)) * 0.34
                  + snoise(vec3(dCore * 3.4, boltTick * 0.91, fb * 7.3)) * 0.13;
        float da = abs(mod(ang - baseAng - jag + PI, TAU) - PI);
        float arcWidth = exp(-da * (18.0 + dCore * 1.4));
        float arcReach = smoothstep(0.6, 2.0, dCore) * exp(-dCore * 0.075);
        float flicker = 0.45 + 0.55 * hash11(boltTick * 3.1 + fb);
        vec3 arcCol = mix(vec3(0.12, 0.85, 1.35), vec3(0.95, 0.25, 1.30), fract(fb * 0.37 + boltTick * 0.17));
        col += arcCol * arcWidth * arcReach * flicker * 0.55;
    }

    return col;
}
)GLSL";

inline const char* kParticleCS_Part1 = R"GLSL(
layout(local_size_x = 256) in;

struct Particle {
    vec4 posLife;   // xyz = pos, w = life/phase
    vec4 velSize;   // xyz = vel, w = baseSize
    vec4 colorSeed; // x = hueOffset, y = energy, z = layerRole, w = randomSeed
    vec4 extra;     // x = homePhase, y = orbitRadius, z = arm/group, w = reserved
};

layout(std430, binding = 0) buffer Particles {
    Particle particles[];
};

uniform int uParticleCount;
uniform float uTime;
uniform float uDt;
uniform int uTheme;
uniform vec4 uParamsA;
uniform vec4 uParamsB;
uniform vec4 uMouseWorld; // xyz = attractor pos, w = strength (+attract / -repulse)
uniform float uPulse;
uniform float uQuality;       // 0.6 (Eco) .. 1.0 (Ultra)
uniform float uEnvFlag;
uniform vec4 uClearBursts[4]; // x=worldY, y=age, z=intensity, w=hue
uniform vec4 uAudio;          // x=bass, y=mid, z=treble, w=overall
uniform vec4 uAudioBands[4];  // 16 spectrum bands packed into 4 vec4s

// Theme 0: Doraemon Time Machine Stream (clock rings, helical time ribbons, temporal dust)
void computeTimeMachine(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float role = seedData.z;
    float rnd = seedData.w;
    float t = uTime;
    float speed = 13.0 + 4.5 * uParamsA.w;
    float camZ = t * (9.5 + 3.0 * uParamsA.w);

    // Keep particles in sliding Z window ahead of camera [-3, +44] relative to camZ
    float relZ = pos.z - camZ;
    if (relZ < -3.0 || relZ > 44.0) {
        relZ = mix(2.0, 42.0, fract(rnd * 7.13 + t * 0.11));
        pos.z = camZ + relZ;
        vec2 c = tunnelPath(pos.z, t, uParamsA);
        float a = extra.x * TAU;
        float r = (role < 0.14) ? 3.5 : ((role < 0.72) ? 3.2 + rnd * 2.2 : 1.4 + rnd * 4.0);
        pos.xy = c + vec2(cos(a), sin(a)) * r;
    }

    vec2 c = tunnelPath(pos.z, t, uParamsA);
    vec3 targetPos;

    if (role < 0.14) {
        // Spinning 3D clock rings & portal hoops spaced widely down the tunnel
        float ringIdx = floor(extra.z * 10.0);
        float ringRelZ = mod(ringIdx * 4.2 - t * 7.5, 42.0);
        float wz = camZ + ringRelZ;
        vec2 wc = tunnelPath(wz, t, uParamsA);
        float clockAngle = extra.x * TAU + t * (1.2 + 0.6 * sin(ringIdx));
        float ringR = 3.05 + 0.85 * sin(ringIdx * 2.1 + t);
        if (fract(rnd * 17.0) < 0.22) {
            float handAngle = t * (fract(rnd * 3.0) > 0.5 ? 2.6 : 0.45) + ringIdx * 1.7;
            float radial = fract(rnd * 53.0) * ringR * 0.85;
            targetPos = vec3(wc + vec2(cos(handAngle), sin(handAngle)) * radial, wz);
        } else {
            targetPos = vec3(wc + vec2(cos(clockAngle), sin(clockAngle)) * ringR, wz);
        }
        pos = mix(pos, targetPos, clamp(uDt * 11.0, 0.0, 1.0));
        vel = vec3(cos(clockAngle + 1.57), sin(clockAngle + 1.57), -speed * 0.7);
        energy = 0.72 + 0.22 * sin(ringIdx * 1.3 + t * 2.0);
    } else if (role < 0.72) {
        // High-speed helical rainbow time streams wrapping wide along tunnel walls
        float spiralAng = extra.x * TAU + pos.z * (0.28 + 0.12 * uParamsB.x) - t * 2.4;
        float wallR = 3.35 + 0.65 * sin(pos.z * 0.35 + t * 2.2) + rnd * 1.65;
        targetPos.xy = c + vec2(cos(spiralAng), sin(spiralAng)) * wallR;
        targetPos.z = pos.z - speed * uDt * (0.85 + 0.45 * rnd);
        vel = (targetPos - pos) / max(uDt, 0.001);
        pos = targetPos;
        energy = 0.55 + 0.35 * sin(pos.z * 0.5 - t * 4.5);
    } else {
        // Wide outer corridor temporal stardust (avoid clumping in center)
        vec2 radial = pos.xy - c;
        float rr = length(radial);
        if (rr < 1.2) {
            float a = extra.x * TAU;
            radial = vec2(cos(a), sin(a)) * (1.8 + rnd * 2.8);
            pos.xy = c + radial;
        }
        vec2 swirl = vec2(-radial.y, radial.x) * 0.95;
        vel = vec3(swirl, -speed * (1.1 + rnd * 0.8));
        pos += vel * uDt;
        energy = 0.55 + 0.35 * rnd;
    }
}

// Theme 1: Milky Way Spiral Galaxy (wide full-screen disk)
void computeMilkyWay(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float role = seedData.z;
    float rnd = seedData.w;
    float t = uTime;

    if (role < 0.08) {
        // Relativistic bipolar jets from galactic core
        float signY = (rnd > 0.5) ? 1.0 : -1.0;
        float jetH = mod(extra.x * 16.0 + t * (4.0 + rnd * 3.0), 15.0);
        float coneR = 0.25 + jetH * 0.11;
        float a = extra.x * TAU * 7.0 + t * 5.0;
        vec3 tgt = vec3(cos(a) * coneR, signY * jetH, sin(a) * coneR);
        vel = (tgt - pos) * 4.5;
        pos += vel * uDt;
        energy = 0.85 * (1.0 - jetH / 18.0);
    } else {
        // Wide logarithmic multi-arm spiral disk filling the viewport
        float arms = 3.0 + floor(clamp(uParamsA.x, 0.0, 1.0) * 3.0);
        float armIdx = floor(extra.z * arms);
        float r = 0.9 + pow(extra.y, 0.85) * 20.5;
        float twist = 0.34 + 0.22 * uParamsA.y;
        float angSpeed = (2.1 / (1.1 + pow(r, 0.68))) * (0.7 + 0.5 * uParamsA.w);
        float theta = (armIdx / arms) * TAU + r * twist - t * angSpeed + (rnd - 0.5) * (0.75 + 0.65 / (1.0 + r * 0.25));
        float diskH = (hash11(rnd * 91.7) - 0.5) * (2.6 / (1.0 + r * 0.35));
        vec3 tgt = vec3(cos(theta) * r, diskH, sin(theta) * r);
        vec3 curl = curlNoise(pos * 0.22 + vec3(0.0, t * 0.12, 0.0)) * 0.85;
        vel = mix(vel, (tgt - pos) * 3.0 + curl, clamp(uDt * 6.0, 0.0, 1.0));
        pos += vel * uDt;
        energy = 0.50 + 0.55 * exp(-r * 0.14);
    }
}

// Theme 2: Deep Space Volumetric Nebula (wide full-viewport filaments)
void computeNebula(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float scale = 0.11 + 0.07 * uParamsA.x;
    vec3 c1 = curlNoise(pos * scale + vec3(t * 0.05, -t * 0.04, t * 0.03));
    vec3 c2 = curlNoise(pos * (scale * 2.2) - vec3(t * 0.08));
    vec3 swirl = cross(normalize(pos + vec3(0.001)), vec3(0.15, 0.95, 0.25));
    vec3 force = (c1 * 3.8 + c2 * 1.9 + swirl * 1.3) - pos * 0.055;
    vel = mix(vel, force, clamp(uDt * 2.8, 0.0, 1.0));
    pos += vel * uDt;
    if (abs(pos.x) > 25.0 || abs(pos.y) > 16.0 || abs(pos.z) > 16.0) {
        pos = vec3((extra.x - 0.5) * 38.0, (extra.y - 0.5) * 22.0, (seedData.w - 0.5) * 20.0);
        vel = vec3(0.0);
    }
    energy = 0.45 + 0.45 * length(c1);
}

// Theme 3: 3D Physics N-Body Gravity + Lorentz Magnetic Field
void computePhysics(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float orbitR = 7.2 + 2.0 * uParamsA.x;
    float ang = t * (0.78 + 0.35 * uParamsA.w);

    vec3 m0 = vec3(cos(ang) * orbitR, sin(ang * 1.3) * 2.6, sin(ang) * orbitR);
    vec3 m1 = vec3(cos(ang + 2.094) * orbitR, sin(ang * 1.3 + 2.094) * 2.6, sin(ang + 2.094) * orbitR);
    vec3 m2 = vec3(cos(ang + 4.188) * orbitR, sin(ang * 1.3 + 4.188) * 2.6, sin(ang + 4.188) * orbitR);

    // Newtonian gravity with Plummer softening
    vec3 acc = vec3(0.0);
    vec3 d0 = m0 - pos; acc += d0 * (24.0 / pow(dot(d0, d0) + 1.8, 1.5));
    vec3 d1 = m1 - pos; acc += d1 * (24.0 / pow(dot(d1, d1) + 1.8, 1.5));
    vec3 d2 = m2 - pos; acc += d2 * (24.0 / pow(dot(d2, d2) + 1.8, 1.5));

    // Rotating 3D magnetic dipole Lorentz force q * (v x B)
    vec3 bAxis = normalize(vec3(sin(t * 0.35), 1.0, cos(t * 0.35)));
    float charge = (seedData.z > 0.5) ? 1.45 : -1.45;
    acc += cross(vel, bAxis) * charge * (1.1 + 0.7 * uParamsB.x);

    // Weak restoring force so wide plasma ribbons fill the viewport
    acc -= pos * 0.065;

    vel = vel * 0.992 + acc * uDt;
    float spd = length(vel);
    if (spd > 18.0) vel *= 18.0 / spd;
    pos += vel * uDt;

    // Slingshot respawn across wide orbital ring
    if (length(pos) > 24.0 || length(d0) < 0.55 || length(d1) < 0.55 || length(d2) < 0.55) {
        float a = seedData.w * TAU + t;
        float r = 5.0 + 12.0 * extra.y;
        pos = vec3(cos(a) * r, (extra.x - 0.5) * 8.0, sin(a) * r);
        vel = vec3(-sin(a), 0.25 * cos(a * 2.0), cos(a)) * 4.6;
    }
    energy = 0.45 + 0.055 * spd;
}
)GLSL";

inline const char* kParticleCS_Part2 = R"GLSL(
// Theme 4: Quantum Curl-Noise Aurora Fluid (wide silky ribbons filling full screen)
void computeAurora(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float freq = 0.14 + 0.09 * uParamsA.x;
    vec3 c = curlNoise(pos * freq + vec3(t * 0.14, -t * 0.09, t * 0.11));
    vec3 c2 = curlNoise(pos * (freq * 2.3) + vec3(-t * 0.18));
    vec3 flow = c * 5.8 + c2 * 2.4 - pos * 0.045;
    vel = mix(vel, flow, clamp(uDt * 4.2, 0.0, 1.0));
    pos += vel * uDt;
    if (abs(pos.x) > 25.0 || abs(pos.y) > 15.0 || abs(pos.z) > 16.0) {
        pos = vec3((extra.x - 0.5) * 38.0, (extra.y - 0.5) * 20.0, (seedData.w - 0.5) * 20.0);
    }
    energy = 0.48 + 0.065 * length(vel);
}

// Theme 5: Hyper-Chaos Attractors (wide 3D sculptures across Aizawa, Lorenz, Thomas, Halvorsen)
void computeChaos(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float phase = mod(t * 0.08 + uParamsA.z * 4.0, 4.0);
    int modeA = int(floor(phase)) % 4;
    int modeB = (modeA + 1) % 4;
    float blend = smoothstep(0.65, 1.0, fract(phase));

    vec3 p = pos * 0.105;
    vec3 dA, dB;

    // 0: Aizawa
    vec3 pa = p * 1.15;
    float az = 0.95, bz = 0.7, cz = 0.6, dz = 3.5, ez = 0.25, fz = 0.1;
    vec3 fAizawa = vec3(
        (pa.z - bz) * pa.x - dz * pa.y,
        dz * pa.x + (pa.z - bz) * pa.y,
        cz + az * pa.z - (pa.z * pa.z * pa.z) / 3.0 - (pa.x * pa.x + pa.y * pa.y) * (1.0 + ez * pa.z) + fz * pa.z * pa.x * pa.x * pa.x
    ) * 5.5;

    // 1: Lorenz (re-centered)
    vec3 pl = p * 11.0 + vec3(0.0, 0.0, 24.0);
    vec3 fLorenz = vec3(10.0 * (pl.y - pl.x), pl.x * (28.0 - pl.z) - pl.y, pl.x * pl.y - 2.666 * pl.z) * 0.22;

    // 2: Thomas
    vec3 pt = p * 2.2;
    float bt = 0.19;
    vec3 fThomas = vec3(sin(pt.y) - bt * pt.x, sin(pt.z) - bt * pt.y, sin(pt.x) - bt * pt.z) * 5.8;

    // 3: Halvorsen
    vec3 ph = p * 3.8;
    float ah = 1.4;
    vec3 fHalvorsen = vec3(
        -ah * ph.x - 4.0 * ph.y - 4.0 * ph.z - ph.y * ph.y,
        -ah * ph.y - 4.0 * ph.z - 4.0 * ph.x - ph.z * ph.z,
        -ah * ph.z - 4.0 * ph.x - 4.0 * ph.y - ph.x * ph.x
    ) * 0.72;

    dA = (modeA == 0) ? fAizawa : ((modeA == 1) ? fLorenz : ((modeA == 2) ? fThomas : fHalvorsen));
    dB = (modeB == 0) ? fAizawa : ((modeB == 1) ? fLorenz : ((modeB == 2) ? fThomas : fHalvorsen));

    vec3 flow = mix(dA, dB, blend) * (0.95 + 0.35 * uParamsA.w);
    vel = mix(vel, flow, clamp(uDt * 6.5, 0.0, 1.0));
    pos += vel * uDt;

    if (length(pos) > 25.0 || any(isnan(pos))) {
        pos = (hash31(seedData.w * 211.0 + fract(t)) - 0.5) * 20.0;
        vel = vec3(0.0);
    }
    energy = 0.50 + 0.04 * length(vel);
}

// Theme 6: Sacred 3D Mandala & DNA Double Helix (expanded full-screen geometry)
void computeMandala(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    vec3 target;

    if (seedData.z < 0.42) {
        // Twin rotating 3D DNA double-helix spanning wide across viewport
        float strand = (seedData.z < 0.21) ? 0.0 : PI;
        float h = (extra.x - 0.5) * 24.0;
        float twist = h * (0.45 + 0.22 * uParamsA.x) - t * 1.4;
        float rad = 4.8 + 0.8 * sin(h * 0.35 + t);
        if (fract(seedData.w * 19.0) < 0.26) {
            float rungH = (floor(extra.x * 28.0) / 28.0 - 0.5) * 24.0;
            float rungTwist = rungH * (0.45 + 0.22 * uParamsA.x) - t * 1.4;
            float bridge = (fract(seedData.w * 97.0) - 0.5) * 2.0 * rad;
            target = vec3(cos(rungTwist) * bridge, rungH, sin(rungTwist) * bridge);
        } else {
            target = vec3(cos(twist + strand) * rad, h, sin(twist + strand) * rad);
        }
        target.xy = rot2(sin(t * 0.35) * 0.42) * target.xy;
    } else {
        // Large 3D Spherical Harmonics Mandala Lotus
        float u = extra.x * TAU;
        float v = extra.y * PI;
        float m1 = 4.0 + floor(uParamsA.y * 5.0);
        float m2 = 3.0 + floor(uParamsA.z * 5.0);
        float harm = abs(sin(m1 * v + t * 0.8)) * 3.4 + abs(cos(m2 * u - t * 0.7)) * 3.8;
        float r = 5.4 + harm * (1.35 + 0.45 * sin(t * 1.1));
        target = vec3(r * sin(v) * cos(u), r * cos(v) * 0.78, r * sin(v) * sin(u));
        target.xz = rot2(t * 0.28) * target.xz;
    }

    vec3 diff = target - pos;
    vel = diff * 4.5 + curlNoise(pos * 0.28 + t * 0.2) * 0.65;
    pos += vel * uDt;
    energy = 0.52 + 0.32 * sin(length(pos) * 0.6 - t * 2.5);
}

// Theme 7: Supernova Plasma Storm (wide multi-shell detonation)
void computeSupernova(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float cycle = fract(t * 0.16);
    float r = length(pos);
    vec3 dir = normalize(pos + vec3(1e-5));

    float radialForce = (cycle < 0.16)
        ? -20.0 * (1.0 - cycle / 0.16)
        : 22.0 * exp(-(cycle - 0.16) * 2.2) * (0.65 + 0.85 * seedData.z);

    vec3 swirlAxis = normalize(vec3(0.25 * sin(t * 0.5), 1.0, 0.25 * cos(t * 0.5)));
    vec3 swirl = cross(swirlAxis, dir) * (5.0 + 3.2 * uParamsA.y);
    vec3 turb = curlNoise(pos * 0.22 + vec3(t * 0.25)) * 5.2;

    vel = mix(vel, dir * radialForce + swirl + turb - pos * 0.11, clamp(uDt * 4.0, 0.0, 1.0));
    pos += vel * uDt;

    if (r > 24.5 || (cycle < 0.04 && r < 0.4)) {
        vec3 rndDir = normalize(hash31(seedData.w * 79.0 + floor(t * 0.16)) - 0.5);
        pos = rndDir * (1.5 + 7.5 * extra.y);
        vel = rndDir * (5.5 + 8.5 * seedData.z);
    }
    energy = 0.48 + 0.055 * length(vel) + 0.25 * uPulse;
}

// Theme 8: Hyper Tetris AI Particle Bursts + Ambient Cyber Sparks
void computeTetrisParticles(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;

    // Check if any recent line-clear burst matches this particle's slice
    int slice = int(id & 3u);
    vec4 burst = uClearBursts[slice];
    if (burst.y < 0.08 && burst.z > 0.05 && role < 0.82) {
        // Explosive supernova along the cleared 34-column row!
        float bx = (extra.x - 0.5) * 33.5;
        float by = burst.x + (rnd - 0.5) * 0.7;
        float bz = (extra.y - 0.5) * 1.4;
        pos = vec3(bx, by, bz);
        float ang = rnd * TAU * 3.0 + extra.z * TAU;
        float outSpd = 6.5 + 14.0 * extra.y * burst.z;
        vel = vec3(
            cos(ang) * outSpd * 0.7 + (extra.x - 0.5) * 10.0,
            sin(ang) * outSpd * 0.9 + 3.5,
            (rnd - 0.2) * outSpd * 1.3
        );
        energy = 1.9 + 0.9 * burst.z;
        return;
    }

    if (role < 0.82) {
        // Post-burst swirling curl-noise embers
        vec3 c = curlNoise(pos * 0.22 + vec3(t * 0.2));
        vel = vel * 0.965 + (c * 5.0 + vec3(0.0, -2.5, 0.0)) * uDt;
        pos += vel * uDt;
        energy = max(0.32, energy - uDt * 0.65);
        if (abs(pos.x) > 25.0 || abs(pos.y) > 16.0 || pos.z < -20.0 || pos.z > 22.0) {
            pos = vec3((extra.x - 0.5) * 38.0, (extra.y - 0.5) * 22.0, -4.0 - rnd * 10.0);
            vel = vec3(0.0, 1.2 + rnd * 1.8, 0.0);
            energy = 0.42;
        }
    } else {
        // Rising ambient cyber border sparks framing the 34x19 board
        float perimeter = extra.x * 4.0;
        vec3 target;
        if (perimeter < 1.0) target = vec3(-18.2, (perimeter - 0.5) * 20.0, -1.0);
        else if (perimeter < 2.0) target = vec3(18.2, (perimeter - 1.5) * 20.0, -1.0);
        else if (perimeter < 3.0) target = vec3((perimeter - 2.5) * 36.4, -10.4, -1.0);
        else target = vec3((perimeter - 3.5) * 36.4, 10.4, -1.0);

        vec3 c = curlNoise(pos * 0.35 + vec3(t * 0.3)) * 1.4;
        vel = mix(vel, (target - pos) * 3.2 + c, clamp(uDt * 4.0, 0.0, 1.0));
        pos += vel * uDt;
        energy = 0.72 + 0.35 * sin(t * 3.0 + rnd * 12.0);
    }
}
)GLSL";

inline const char* kParticleCS_Part3 = R"GLSL(
vec3 rotateOrbitPlane(vec3 p, float shellIdx, float t) {
    float ax = 0.45 + shellIdx * 0.78 + sin(t * 0.18 + shellIdx) * 0.15;
    float az = shellIdx * 0.92 + cos(t * 0.15 - shellIdx) * 0.15;
    float ay = t * (0.22 + 0.05 * mod(shellIdx, 3.0)) + shellIdx * 1.1;
    p.yz = rot2(ax) * p.yz;
    p.xy = rot2(az) * p.xy;
    p.xz = rot2(ay) * p.xz;
    return p;
}

// Theme 9: Quantum Electrons (high-speed multi-shell electrons + crackling Tesla lightning arcs)
void computeElectrons(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;

    if (role < 0.36) {
        // Group A: 8 inclined 3D high-speed orbital electron stream shells
        float shellIdx = floor(extra.z * 8.0);
        float rx = 4.6 + shellIdx * 1.75 + 0.6 * uParamsA.x;
        float rz = rx * (0.78 + 0.28 * sin(shellIdx * 1.7 + uParamsA.y));
        float angSpeed = (7.8 / (0.85 + shellIdx * 0.35)) * (0.85 + 0.45 * uParamsA.w);
        float theta = extra.x * TAU + t * angSpeed;
        float jitter = sin(t * 36.0 + rnd * 40.0) * 0.18;

        vec3 localP = vec3(cos(theta) * (rx + jitter), sin(theta * 3.0 + t * 8.0) * 0.22, sin(theta) * (rz + jitter));
        vec3 localV = vec3(-sin(theta) * rx, 0.0, cos(theta) * rz) * angSpeed;

        vec3 tgt = rotateOrbitPlane(localP, shellIdx, t);
        vec3 tgtVel = rotateOrbitPlane(localV, shellIdx, t);
        pos = mix(pos, tgt, clamp(uDt * 18.0, 0.0, 1.0));
        vel = tgtVel;
        energy = 0.72 + 0.35 * sin(theta * 2.0 + t * 12.0);
    } else if (role < 0.62) {
        // Group B: 16 jagged crackling 3D Tesla lightning arcs snapping from nucleus to shells & between shells
        float boltIdx = floor(extra.z * 16.0);
        float boltStep = floor(t * 20.0 + boltIdx * 1.73);
        float bRndA = hash11(boltStep * 13.7 + boltIdx);
        float bRndB = hash11(boltStep * 29.3 + boltIdx * 2.1);

        float shellA = floor(bRndA * 8.0);
        float shellB = mod(shellA + 1.0 + floor(bRndB * 3.0), 8.0);
        float angA = bRndA * TAU + t * 3.8;
        float angB = angA + (bRndB - 0.5) * 1.4;

        vec3 pStart = (boltIdx < 8.0)
            ? vec3(cos(angA), sin(bRndB * TAU), sin(angA)) * 1.5
            : rotateOrbitPlane(vec3(cos(angA), 0.0, sin(angA)) * (4.6 + shellA * 1.75), shellA, t);
        vec3 pEnd = rotateOrbitPlane(vec3(cos(angB), 0.0, sin(angB)) * (5.2 + shellB * 1.75), shellB, t);

        float s = extra.x;
        vec3 lineP = mix(pStart, pEnd, s);
        float env = sin(s * PI);
        vec3 jag = vec3(
            snoise(vec3(s * 6.5, boltStep * 0.4, boltIdx)),
            snoise(vec3(s * 6.5 + 11.0, boltStep * 0.4, boltIdx)),
            snoise(vec3(s * 6.5 + 23.0, boltStep * 0.4, boltIdx))
        ) * (1.85 * env);

        vec3 nextPos = lineP + jag;
        vel = (nextPos - pos) * 14.0;
        pos = nextPos;
        energy = 0.95 + 0.55 * env * hash11(boltStep * 7.1 + boltIdx);
    } else if (role < 0.86) {
        // Group C: 24 intensely charged fast-orbiting electron packets + peeling electrostatic sparks
        float eIdx = floor(extra.z * 24.0);
        float shellIdx = mod(eIdx, 8.0);
        float rx = 4.6 + shellIdx * 1.75 + 0.6 * uParamsA.x;
        float rz = rx * (0.78 + 0.28 * sin(shellIdx * 1.7 + uParamsA.y));
        float angSpeed = (8.8 / (0.8 + shellIdx * 0.32)) * (0.85 + 0.45 * uParamsA.w);
        float theta = (eIdx / 24.0) * TAU * 3.0 + t * angSpeed;

        vec3 eCenter = rotateOrbitPlane(vec3(cos(theta) * rx, 0.0, sin(theta) * rz), shellIdx, t);
        vec3 eTangent = normalize(rotateOrbitPlane(vec3(-sin(theta) * rx, 0.0, cos(theta) * rz), shellIdx, t) + vec3(1e-5));

        if (extra.y < 0.45) {
            // Dense glowing charged electron core packet
            vec3 offset = (hash31(rnd * 97.0 + floor(t * 24.0)) - 0.5) * 0.72;
            pos = mix(pos, eCenter + offset, clamp(uDt * 22.0, 0.0, 1.0));
            vel = eTangent * (angSpeed * rx * 0.45);
            energy = 1.15 + 0.35 * sin(t * 28.0 + eIdx);
        } else {
            // Electrostatic sparks peeling tangentially off the electron
            float phase = fract(extra.x + t * (1.8 + rnd * 1.6));
            if (phase < 0.08 || length(pos - eCenter) > 8.5) {
                pos = eCenter + (hash31(rnd * 53.0 + t) - 0.5) * 0.5;
                vel = eTangent * (10.0 + rnd * 12.0) + curlNoise(pos * 0.6 + t) * 5.0;
            } else {
                vel += (curlNoise(pos * 0.55 + t * 1.5) * 14.0 - pos * 0.2) * uDt;
                pos += vel * uDt;
            }
            energy = 0.78 + 0.45 * (1.0 - phase);
        }
    } else {
        // Group D: Pulsing nuclear core + wide outer electrostatic field corona
        if (rnd < 0.52) {
            float a = extra.x * TAU + t * 5.5;
            float b = extra.y * PI + t * 3.7;
            float rCore = 0.75 + 1.15 * rnd + 0.25 * sin(t * 14.0 + rnd * 10.0);
            vec3 tgt = vec3(rCore * sin(b) * cos(a), rCore * cos(b), rCore * sin(b) * sin(a));
            vel = (tgt - pos) * 10.0;
            pos = mix(pos, tgt, clamp(uDt * 14.0, 0.0, 1.0));
            energy = 0.85 + 0.4 * sin(t * 16.0 + rnd * 8.0);
        } else {
            vec3 c = curlNoise(pos * 0.22 + vec3(t * 0.65));
            vec3 tangent = cross(normalize(pos + vec3(1e-5)), vec3(0.0, 1.0, 0.0));
            vel = mix(vel, tangent * 9.5 + c * 6.5 - pos * 0.14, clamp(uDt * 4.5, 0.0, 1.0));
            pos += vel * uDt;
            if (length(pos) > 24.0 || length(pos) < 8.0) {
                vec3 dir = normalize(hash31(rnd * 131.0 + t) - 0.5);
                pos = dir * (11.0 + 10.0 * extra.y);
            }
            energy = 0.55 + 0.35 * sin(t * 22.0 + rnd * 20.0);
        }
    }
}
)GLSL";

inline const char* kParticleVS = R"GLSL(
struct Particle {
    vec4 posLife;
    vec4 velSize;
    vec4 colorSeed;
    vec4 extra;
};

layout(std430, binding = 0) readonly buffer Particles {
    Particle particles[];
};

uniform mat4 uViewProj;
uniform vec3 uCamPos;
uniform vec2 uResolution;
uniform float uTime;
uniform int uTheme;
uniform vec3 uPalA;
uniform vec3 uPalB;
uniform vec3 uPalC;
uniform vec3 uPalD;
uniform vec4 uParamsA;

out vec2 vQuadUV;
out vec3 vColor;
out float vAlpha;

void main() {
    uint id = uint(gl_VertexID) / 6u;
    uint cornerId = uint(gl_VertexID) % 6u;

    const vec2 corners[6] = vec2[6](
        vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
        vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0)
    );
    vec2 c = corners[cornerId];
    vQuadUV = c;

    Particle p = particles[id];
    vec3 worldPos = p.posLife.xyz;
    vec3 worldVel = p.velSize.xyz;

    // For Time Machine theme, transform world particles relative to moving tunnel camera
    if (uTheme == 0) {
        float camZ = uTime * (9.5 + 3.0 * uParamsA.w);
        vec2 camCenter = tunnelPath(camZ, uTime, uParamsA);
        worldPos -= vec3(camCenter, camZ);
    }

    vec4 clipHead = uViewProj * vec4(worldPos, 1.0);
    if (clipHead.w <= 0.08) {
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
        vColor = vec3(0.0);
        vAlpha = 0.0;
        return;
    }

    float tailStep = (uTheme == 14) ? 0.044 : ((uTheme == 16) ? 0.036 : ((uTheme == 9 || uTheme == 10) ? 0.030 : 0.022));
    vec3 tailPos = worldPos - worldVel * tailStep;
    vec4 clipTail = uViewProj * vec4(tailPos, 1.0);

    vec2 ndcHead = clipHead.xy / clipHead.w;
    vec2 ndcTail = (clipTail.w > 0.08) ? (clipTail.xy / clipTail.w) : ndcHead;

    vec2 screenDelta = (ndcHead - ndcTail) * (uResolution * 0.5);
    float maxStreak = (uTheme == 14) ? 44.0 : ((uTheme == 16) ? 36.0 : ((uTheme == 9 || uTheme == 10) ? 28.0 : 20.0));
    float streakLen = clamp(length(screenDelta), 0.0, maxStreak);
    vec2 dir = (streakLen > 0.25) ? normalize(screenDelta) : vec2(1.0, 0.0);
    vec2 perp = vec2(-dir.y, dir.x);

    float distFactor = clamp(10.0 / clipHead.w, 0.35, 2.0);
    float resScale = min(uResolution.y / 720.0, 1.35);
    float fwSparkle = (uTheme == 14) ? fract(p.posLife.w) : 0.0;
    float radiusPx = clamp(p.velSize.w * 0.42 * distFactor * resScale, 0.85, 3.8);
    if (uTheme == 14) radiusPx *= (1.0 + fwSparkle * 0.65);
    float halfLenPx = radiusPx + streakLen * 0.52;

    vec2 offsetPx = dir * (c.x * halfLenPx) + perp * (c.y * radiusPx);
    vec2 ndcOffset = offsetPx / (uResolution * 0.5);

    gl_Position = vec4(ndcHead + ndcOffset, clamp(clipHead.z / clipHead.w, -0.99, 0.99), 1.0);

    // Spatially-coherent color bands (eliminates muddy complementary-color grey noise)
    float angHue = atan(worldPos.y, worldPos.x) / TAU;
    float hueArg = angHue + length(worldPos) * 0.026 + worldPos.z * 0.014
                 + p.extra.z * 0.10 + uTime * 0.06;
    vec3 palCol = evalPalette(hueArg, uPalA, uPalB, uPalC, uPalD);
    if (uTheme == 9) {
        vec3 elecCol = evalPalette(p.colorSeed.z * 0.65 + p.extra.z * 0.25 + uTime * 0.08,
                                   vec3(0.00, 0.95, 1.00), vec3(0.10, 0.42, 1.00),
                                   vec3(0.72, 0.12, 1.00), vec3(1.00, 0.14, 0.72));
        palCol = mix(palCol, elecCol, 0.78);
    } else if (uTheme == 12) {
        vec3 matCol = mix(vec3(0.04, 1.15, 0.40), vec3(0.04, 0.95, 1.15), p.extra.z);
        palCol = mix(matCol, palCol, 0.25);
    } else if (uTheme == 13) {
        float hNorm = clamp((worldPos.y + 4.2) / 7.5, 0.0, 1.0);
        vec3 oceanCol = evalPalette(hNorm * 0.62 + worldPos.x * 0.012 - uTime * 0.08,
                                    vec3(0.04, 0.30, 1.00), vec3(0.00, 0.96, 1.00),
                                    vec3(1.00, 0.10, 0.78), vec3(0.25, 1.00, 0.95));
        palCol = mix(oceanCol, palCol, 0.25);
    } else if (uTheme == 14) {
        int m = int(floor(p.extra.w + 0.01));
        float shellHue = fract(p.extra.w);
        int colorMode = int(floor(p.posLife.w + 0.01));
        vec3 fwCol;
        if (colorMode == 2) {
            fwCol = evalPalette(shellHue + p.extra.y * 0.16 + uTime * 0.04, uPalA, uPalB, uPalC, uPalD);
        } else if (colorMode == 1) {
            fwCol = evalPalette(shellHue + p.extra.y * 0.14,
                                vec3(1.10, 0.94, 0.48), vec3(0.92, 0.98, 1.15),
                                vec3(1.00, 0.54, 0.10), vec3(0.68, 0.86, 1.12));
        } else {
            fwCol = evalPalette(shellHue + p.extra.y * 0.16 + uTime * 0.04,
                                vec3(1.00, 0.12, 0.48), vec3(1.00, 0.78, 0.04),
                                vec3(0.02, 0.98, 0.82), vec3(0.32, 0.42, 1.00));
            fwCol = mix(fwCol, palCol, 0.28);
        }
        if (m == 1 || m == 8 || (m == 11 && p.extra.y >= 0.35)) {
            vec3 goldCol = evalPalette(p.extra.y * 0.35 + p.colorSeed.y * 0.2,
                                       vec3(1.05, 0.88, 0.16), vec3(1.00, 0.46, 0.04),
                                       vec3(1.00, 0.80, 0.42), vec3(1.00, 0.22, 0.48));
            fwCol = mix(fwCol, goldCol, 0.72);
        } else if (m == 5) {
            vec3 silverCol = mix(vec3(0.95, 1.00, 1.12), vec3(0.42, 0.82, 1.18), smoothstep(0.28, 0.95, p.extra.y));
            fwCol = mix(silverCol, fwCol, (colorMode == 2) ? 0.35 : 0.18);
        } else if (m == 6) {
            fwCol = mix(fwCol, vec3(1.05, 1.08, 1.18), clamp(fwSparkle * 0.85, 0.0, 0.85));
        } else if (m == 4) {
            fwCol = mix(vec3(1.08, 0.62, 0.06), fwCol * 1.15, smoothstep(0.15, 0.85, p.extra.y));
        }
        palCol = fwCol + vec3(0.25, 0.25, 0.30) * (fwSparkle * 0.55);
    } else if (uTheme == 16) {
        float role = p.colorSeed.z;
        if (role >= 0.62 && role < 0.84) {
            palCol = evalPalette(length(worldPos) * 0.06 - uTime * 0.14,
                                 vec3(0.00, 0.96, 1.00), vec3(0.18, 0.46, 1.00),
                                 vec3(0.76, 0.12, 1.00), vec3(1.00, 0.14, 0.72));
        } else if (role >= 0.34) {
            palCol = evalPalette(length(worldPos) * 0.05 + p.colorSeed.z * 0.35 - uTime * 0.05,
                                 vec3(1.00, 0.84, 0.14), vec3(1.00, 0.34, 0.04),
                                 vec3(0.95, 0.08, 0.30), vec3(0.55, 0.12, 1.00));
        } else {
            vec3 nebCol = evalPalette(angHue * 0.6 + length(worldPos) * 0.04 - uTime * 0.06,
                                      vec3(0.06, 0.42, 1.00), vec3(0.68, 0.14, 1.00),
                                      vec3(1.00, 0.16, 0.65), vec3(0.00, 0.95, 1.00));
            palCol = mix(nebCol, palCol, 0.35);
        }
    } else if (uTheme == 17) {
        vec3 seaCol = evalPalette(p.colorSeed.z * 0.65 + worldPos.y * 0.04 + uTime * 0.04,
                                  vec3(0.00, 0.98, 1.00), vec3(0.08, 0.48, 1.00),
                                  vec3(0.12, 1.00, 0.68), vec3(0.82, 0.14, 1.00));
        palCol = mix(seaCol, palCol, 0.25);
    } else if (uTheme == 18) {
        palCol = evalPalette(angHue * 1.2 + length(worldPos) * 0.04 + uTime * 0.08, uPalA, uPalB, uPalC, uPalD);
    } else if (uTheme == 19) {
        palCol = evalPalette(p.colorSeed.z * 0.8 + worldPos.x * 0.03 + uTime * 0.05,
                             vec3(1.00, 0.86, 0.14), vec3(1.00, 0.34, 0.68),
                             vec3(0.18, 0.96, 0.48), vec3(1.00, 0.62, 0.08));
    } else if (uTheme == 20) {
        if (p.colorSeed.z < 0.75) {
            palCol = mix(vec3(0.96, 0.99, 1.18), vec3(1.18, 1.22, 1.32), p.colorSeed.w);
        } else {
            palCol = evalPalette(p.colorSeed.z * 1.4 + uTime * 0.08,
                                 vec3(1.18, 0.88, 0.24), vec3(1.15, 0.24, 0.38),
                                 vec3(0.24, 1.02, 0.56), vec3(0.85, 0.94, 1.18));
        }
    } else if (uTheme == 21) {
        palCol = mix(
            evalPalette(p.colorSeed.x * 1.8 + p.colorSeed.w * 0.9 + uTime * 0.14,
                        vec3(0.04, 0.96, 1.25), vec3(0.10, 1.15, 0.56),
                        vec3(0.22, 0.65, 1.28), vec3(1.18, 0.22, 0.42)),
            vec3(1.18, 0.92, 0.12), 0.22);
    }
    vColor = palCol * (0.78 + 0.68 * p.colorSeed.y);
    float themeFade = (uTheme == 0) ? 0.72 : ((uTheme == 8 || uTheme == 15 || uTheme == 21) ? smoothstep(0.32, 1.1, p.colorSeed.y) : ((uTheme == 17) ? 0.65 : ((uTheme == 18) ? 0.36 : ((uTheme == 19) ? 0.52 : ((uTheme == 20) ? 0.86 : 1.0)))));
    vAlpha = clamp(0.085 + 0.075 * distFactor, 0.05, 0.23) * themeFade;
}
)GLSL";

inline const char* kParticleFS = R"GLSL(
in vec2 vQuadUV;
in vec3 vColor;
in float vAlpha;

out vec4 FragColor;

void main() {
    float r2 = dot(vQuadUV, vQuadUV);
    if (r2 > 1.0) discard;

    float r = sqrt(r2);
    float halo = exp(-r2 * 5.0);
    float core = exp(-r2 * 18.0);
    float glint = exp(-abs(vQuadUV.x) * 10.0) * exp(-abs(vQuadUV.y) * 3.0)
                + exp(-abs(vQuadUV.y) * 10.0) * exp(-abs(vQuadUV.x) * 3.0);

    // Keep jewel-toned color even in particle cores (no white blowout)
    vec3 col = vColor * (halo * 0.55 + core * 0.85 + glint * 0.16);
    float alpha = (halo * 0.7 + core * 0.5) * vAlpha * smoothstep(1.0, 0.45, r);
    FragColor = vec4(sanitizeColor(col * alpha), 1.0);
}
)GLSL";

inline const char* kTrailDecayFS = R"GLSL(
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uPrevTrail;
uniform float uTrailDecay;
uniform float uWarpZoom;

void main() {
    vec2 uv = (vUV - 0.5) * (1.0 - uWarpZoom) + 0.5;
    vec3 prev = texture(uPrevTrail, clamp(uv, vec2(0.001), vec2(0.999))).rgb;
    FragColor = vec4(sanitizeColor(prev * uTrailDecay), 1.0);
}
)GLSL";

inline const char* kBrightExtractFS = R"GLSL(
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uSceneTex;
uniform sampler2D uTrailTex;
uniform float uThreshold;

void main() {
    vec3 hdr = texture(uSceneTex, vUV).rgb + texture(uTrailTex, vUV).rgb * 0.82;
    float lum = dot(hdr, vec3(0.2126, 0.7152, 0.0722));
    float soft = smoothstep(uThreshold * 0.80, uThreshold * 1.50, lum);
    vec3 bright = hdr * soft;
    float mn = min(bright.r, min(bright.g, bright.b));
    bright = max(bright - vec3(mn) * 0.55, vec3(0.0));
    float bLuma = dot(bright, vec3(0.2126, 0.7152, 0.0722));
    bright = mix(vec3(bLuma), bright, 1.45);
    FragColor = vec4(sanitizeColor(bright), 1.0);
}
)GLSL";

inline const char* kBlurFS = R"GLSL(
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uTex;
uniform vec2 uDirection;

void main() {
    const float w[5] = float[5](0.227027, 0.1945946, 0.1216216, 0.054054, 0.016216);
    vec3 result = texture(uTex, vUV).rgb * w[0];
    for (int i = 1; i < 5; ++i) {
        vec2 off = uDirection * (float(i) * 1.35);
        result += texture(uTex, clamp(vUV + off, vec2(0.001), vec2(0.999))).rgb * w[i];
        result += texture(uTex, clamp(vUV - off, vec2(0.001), vec2(0.999))).rgb * w[i];
    }
    FragColor = vec4(sanitizeColor(result), 1.0);
}
)GLSL";

inline const char* kFinalCompositeFS = R"GLSL(
in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uSceneTex;
uniform sampler2D uTrailTex;
uniform sampler2D uBloomHalfTex;
uniform sampler2D uBloomQuarterTex;
uniform float uBloomStrength;
uniform float uChromaticAmount;
uniform int uHdrMode;

vec3 acesFilm(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec2 centered = vUV - 0.5;
    float r2 = dot(centered, centered);
    vec2 caOff = centered * (uChromaticAmount * r2);

    vec3 scene;
    scene.r = texture(uSceneTex, clamp(vUV + caOff, 0.0, 1.0)).r;
    scene.g = texture(uSceneTex, vUV).g;
    scene.b = texture(uSceneTex, clamp(vUV - caOff, 0.0, 1.0)).b;

    vec3 trail;
    trail.r = texture(uTrailTex, clamp(vUV + caOff * 0.7, 0.0, 1.0)).r;
    trail.g = texture(uTrailTex, vUV).g;
    trail.b = texture(uTrailTex, clamp(vUV - caOff * 0.7, 0.0, 1.0)).b;

    // Faint-trail noise gate + chroma-preserving luminance compression (sinks residue to pure OLED black)
    const vec3 lumaW = vec3(0.2126, 0.7152, 0.0722);
    float tLuma = dot(trail, lumaW);
    if (tLuma > 1e-4) {
        float gate = smoothstep(0.018, 0.11, tLuma);
        float tMapped = (tLuma / (1.0 + tLuma * 0.55)) * gate;
        trail *= (tMapped / tLuma);
    }

    vec3 bloomHalf = texture(uBloomHalfTex, vUV).rgb;
    vec3 bloomQuarter = texture(uBloomQuarterTex, vUV).rgb;

    vec3 hdr = scene * 1.25 + trail * 1.38 + (bloomHalf * 0.48 + bloomQuarter * 0.58) * uBloomStrength;
    if (uHdrMode > 0) {
        hdr *= (uHdrMode > 1) ? 1.26 : 1.14;
    }

    // Chroma-locked max-channel exponential rolloff + additive grey-haze strip
    float peak = max(hdr.r, max(hdr.g, hdr.b));
    vec3 mapped = vec3(0.0);
    if (peak > 1e-5) {
        float kExp = (uHdrMode > 0) ? ((uHdrMode > 1) ? 1.52 : 1.38) : 1.28;
        float mappedPeak = 1.0 - exp(-peak * kExp);
        if (uHdrMode > 0) {
            mappedPeak *= smoothstep(0.010, 0.055, peak);
        }
        mapped = hdr * (mappedPeak / peak);
    }

    float mn = min(mapped.r, min(mapped.g, mapped.b));
    float mx = max(mapped.r, max(mapped.g, mapped.b));
    if (mx > 0.015) {
        float stripAmt = (uHdrMode > 0) ? 0.54 : 0.48;
        float strip = mn * stripAmt * (1.0 - smoothstep(0.90, 0.995, mn));
        vec3 pure = max(mapped - vec3(strip), vec3(0.0));
        float newMx = max(pure.r, max(pure.g, pure.b));
        if (newMx > 1e-4) mapped = pure * (mx / newMx);
    }

    float outLuma = dot(mapped, lumaW);
    float sat = (uHdrMode > 0) ? ((uHdrMode > 1) ? 1.58 : 1.48) : 1.42;
    mapped = clamp(mix(vec3(outLuma), mapped, sat), 0.0, 1.0);
    float gammaExp = (uHdrMode > 0) ? ((uHdrMode > 1) ? 0.84 : 0.87) : 0.90;
    mapped = pow(mapped, vec3(gammaExp));
    if (uHdrMode > 0) {
        float lumaContrast = dot(mapped, lumaW);
        float sCurve = lumaContrast * lumaContrast * (3.0 - 2.0 * lumaContrast);
        float blendC = (uHdrMode > 1) ? 0.34 : 0.22;
        if (lumaContrast > 1e-4) {
            mapped = clamp(mapped * mix(1.0, sCurve / lumaContrast, blendC), 0.0, 1.0);
        }
    }

    // Subtle cinematic vignette
    float vig = 1.0 - r2 * 0.24;
    mapped *= clamp(vig, 0.76, 1.0);

    FragColor = vec4(mapped, 1.0);
}
)GLSL";

inline const char* kHudVS = R"GLSL(
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;

uniform vec2 uResolution;

out vec2 vUV;
out vec4 vColor;

void main() {
    vec2 ndc = (aPos / max(uResolution, vec2(1.0))) * 2.0 - 1.0;
    ndc.y = -ndc.y;
    gl_Position = vec4(ndc, 0.0, 1.0);
    vUV = aUV;
    vColor = aColor;
}
)GLSL";

inline const char* kHudFS = R"GLSL(
in vec2 vUV;
in vec4 vColor;
out vec4 FragColor;

uniform sampler2D uFontTex;

void main() {
    if (vUV.x < 0.0) {
        FragColor = vColor;
    } else {
        float cov = texture(uFontTex, vUV).r;
        if (cov < 0.1) discard;
        FragColor = vec4(vColor.rgb, vColor.a * cov);
    }
}
)GLSL";

inline const char* kTetrisCubeVS = R"GLSL(
struct TetrisCube {
    vec4 posAlpha;
    vec4 scaleType;
    vec4 rotGlow;
    vec4 colorFlash;
};

layout(std430, binding = 1) readonly buffer TetrisCubes {
    TetrisCube cubes[];
};

uniform mat4 uViewProj;
uniform vec3 uCamPos;

out vec3 vNormal;
out vec2 vFaceUV;
out vec3 vWorldPos;
out vec3 vColor;
out float vAlpha;
out float vStyle;
out float vGlow;
out float vFlash;
out float vSeed;

vec3 rotateXYZ(vec3 p, vec3 r) {
    float cx = cos(r.x), sx = sin(r.x);
    float cy = cos(r.y), sy = sin(r.y);
    float cz = cos(r.z), sz = sin(r.z);
    p.yz = vec2(cx * p.y - sx * p.z, sx * p.y + cx * p.z);
    p.xz = vec2(cy * p.x + sy * p.z, -sy * p.x + cy * p.z);
    p.xy = vec2(cz * p.x - sz * p.y, sz * p.x + cz * p.y);
    return p;
}

void main() {
    uint instId = uint(gl_VertexID) / 36u;
    uint vIdx   = uint(gl_VertexID) % 36u;
    uint faceId = vIdx / 6u;
    uint triV   = vIdx % 6u;

    const vec2 q[6] = vec2[6](
        vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
        vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0)
    );
    vec2 uv = q[triV];

    vec3 localPos;
    vec3 localN;
    if (faceId == 0u) { localPos = vec3( uv.x,  uv.y,  1.0); localN = vec3( 0.0,  0.0,  1.0); }
    else if (faceId == 1u) { localPos = vec3(-uv.x,  uv.y, -1.0); localN = vec3( 0.0,  0.0, -1.0); }
    else if (faceId == 2u) { localPos = vec3( 1.0,  uv.y, -uv.x); localN = vec3( 1.0,  0.0,  0.0); }
    else if (faceId == 3u) { localPos = vec3(-1.0,  uv.y,  uv.x); localN = vec3(-1.0,  0.0,  0.0); }
    else if (faceId == 4u) { localPos = vec3( uv.x,  1.0, -uv.y); localN = vec3( 0.0,  1.0,  0.0); }
    else                   { localPos = vec3( uv.x, -1.0,  uv.y); localN = vec3( 0.0, -1.0,  0.0); }

    TetrisCube c = cubes[instId];
    float st = c.scaleType.w;
    if (st >= 3.5 && st < 5.5) {
        // Round camera-facing orb / plasma trail billboard (only faceId == 0u emits 1 quad)
        if (faceId > 0u) {
            gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
            vNormal = vec3(0.0, 0.0, 1.0);
            vFaceUV = vec2(0.0);
            vWorldPos = c.posAlpha.xyz;
            vColor = c.colorFlash.rgb;
            vAlpha = 0.0;
            vStyle = st;
            vGlow = 0.0;
            vFlash = 0.0;
            vSeed = 0.0;
            return;
        }
        vec3 toCam = normalize(uCamPos - c.posAlpha.xyz + vec3(0.0, 0.0, 1e-5));
        vec3 right = normalize(cross(vec3(0.0, 1.0, 0.0), toCam) + vec3(1e-5, 0.0, 0.0));
        vec3 up = cross(toCam, right);
        vec3 worldP = c.posAlpha.xyz + right * (uv.x * c.scaleType.x * 0.5) + up * (uv.y * c.scaleType.y * 0.5);
        gl_Position = uViewProj * vec4(worldP, 1.0);
        vNormal = toCam;
        vFaceUV = uv;
        vWorldPos = worldP;
        vColor = c.colorFlash.rgb;
        vAlpha = c.posAlpha.w;
        vStyle = st;
        vGlow  = c.rotGlow.w;
        vFlash = c.colorFlash.w;
        vSeed  = c.rotGlow.x;
        return;
    }

    vec3 scaled = localPos * (c.scaleType.xyz * 0.5);
    vec3 rotP   = rotateXYZ(scaled, c.rotGlow.xyz);
    vec3 rotN   = normalize(rotateXYZ(localN, c.rotGlow.xyz));
    vec3 worldP = c.posAlpha.xyz + rotP;

    gl_Position = uViewProj * vec4(worldP, 1.0);
    vNormal = rotN;
    vFaceUV = uv;
    vWorldPos = worldP;
    vColor = c.colorFlash.rgb;
    vAlpha = c.posAlpha.w;
    vStyle = c.scaleType.w;
    vGlow  = c.rotGlow.w;
    vFlash = c.colorFlash.w;
    vSeed  = 0.0;
}
)GLSL";

inline const char* kTetrisCubeFS = R"GLSL(
in vec3 vNormal;
in vec2 vFaceUV;
in vec3 vWorldPos;
in vec3 vColor;
in float vAlpha;
in float vStyle;
in float vGlow;
in float vFlash;
in float vSeed;

uniform vec3 uCamPos;
uniform float uTime;

out vec4 FragColor;

void main() {
    vec2 a = abs(vFaceUV);
    float maxEdge = max(a.x, a.y);
    vec3 V = normalize(uCamPos - vWorldPos);
    vec3 N = normalize(vNormal);
    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.5);

    if (vStyle > 0.5 && vStyle < 1.5) {
        // Holographic Ghost Landing Preview
        float rim = smoothstep(0.72, 0.96, maxEdge);
        float scan = 0.65 + 0.35 * sin(vWorldPos.y * 6.0 - uTime * 8.0);
        vec3 col = vColor * (rim * 1.45 + 0.14) * vGlow * scan;
        FragColor = vec4(sanitizeColor(col), clamp((rim * 0.85 + 0.12) * vAlpha, 0.0, 1.0));
        return;
    }

    if (vStyle >= 1.5 && vStyle < 2.5) {
        // Neon Arena Frame Rail or Horizontal Line-Clear Laser Sweep
        float core = exp(-maxEdge * maxEdge * 2.2);
        float edge = smoothstep(0.68, 0.98, maxEdge);
        vec3 col = mix(vColor, vec3(1.5, 1.5, 1.6), vFlash) * (core * 0.95 + edge * 0.85) * vGlow;
        FragColor = vec4(sanitizeColor(col), vAlpha);
        return;
    }

    if (vStyle >= 2.5 && vStyle < 3.5) {
        // 3D Tumbling Crystal Shatter Shard
        float rim = smoothstep(0.62, 0.98, maxEdge);
        vec3 col = mix(vColor, vec3(1.6, 1.5, 1.7), vFlash + fresnel * 0.45) * (0.75 + rim * 0.95) * vGlow;
        FragColor = vec4(sanitizeColor(col), vAlpha);
        return;
    }

    if (vStyle >= 3.5 && vStyle < 4.5) {
        // High-contrast 3D Tesla Lightning Sphere (dark glass shell + razor-sharp electric arcs)
        float r2 = dot(vFaceUV, vFaceUV);
        if (r2 > 1.0) discard;
        float r = sqrt(r2);
        float nz = sqrt(max(1.0 - r2, 0.0));
        vec3 sphN = normalize(vec3(vFaceUV, nz));

        vec3 Ls = normalize(vec3(-0.42, 0.62, 0.66));
        float diffS = max(dot(sphN, Ls), 0.0);
        float spec1 = pow(max(dot(reflect(-Ls, sphN), vec3(0.0, 0.0, 1.0)), 0.0), 42.0);
        float spec2 = pow(max(dot(reflect(-normalize(vec3(0.55, -0.45, 0.70)), sphN), vec3(0.0, 0.0, 1.0)), 0.0), 22.0);
        float rim = pow(1.0 - nz, 3.0);
        vec3 darkGlass = vColor * (0.032 + 0.06 * diffS + 0.12 * exp(-r2 * 2.8));

        float pulse = 0.88 + 0.12 * sin(uTime * 28.0 + vSeed * 19.0);
        float coreHot = exp(-r2 * 30.0) * pulse;
        float coreAura = exp(-r2 * 10.5) * 0.38;

        float tSnap = floor(uTime * 20.0 + vSeed * 13.0);
        float boltCore = 0.0;
        float boltGlow = 0.0;
        float tipSparks = 0.0;
        for (int k = 0; k < 3; ++k) {
            float fk = float(k);
            float jitter = sin(tSnap * (3.7 + fk * 1.9) + vSeed * 11.3 + fk * 5.1) * 0.42;
            float baseAng = fk * 2.094395 + uTime * (1.8 + 0.35 * fk) + vSeed * 6.28318 + jitter;
            float cs = cos(-baseAng);
            float sn = sin(-baseAng);
            float lx = vFaceUV.x * cs - vFaceUV.y * sn;
            float ly = vFaceUV.x * sn + vFaceUV.y * cs;
            if (lx > 0.0) {
                float ph1 = tSnap * 5.3 + fk * 7.1 + vSeed * 9.7;
                float ph2 = tSnap * 11.7 - fk * 4.3 + vSeed * 3.1;
                float kink = (sin(lx * 13.0 + ph1) * 0.115
                            + sin(lx * 29.0 + ph2) * 0.058
                            + sin(lx * 59.0 - ph1 * 1.7) * 0.026)
                           * smoothstep(0.0, 0.18, lx) * (1.0 - 0.18 * lx);
                float dBolt = abs(ly - kink);
                float spanMask = smoothstep(0.02, 0.10, lx) * smoothstep(0.97, 0.86, lx);
                boltCore += exp(-dBolt * 21.0) * spanMask;
                boltGlow += exp(-dBolt * 8.5) * spanMask;
                tipSparks += exp(-length(vec2(lx - 0.89, ly - kink)) * 18.0);
            }
        }

        float ang = atan(vFaceUV.y, vFaceUV.x + 1e-6);
        float rimJitter = sin(ang * 7.0 + tSnap * 4.3 + vSeed * 8.0) * 0.032
                        + sin(ang * 15.0 - tSnap * 8.9) * 0.016;
        float rimArc = exp(-abs(r - (0.88 + rimJitter)) * 24.0)
                     * (0.55 + 0.45 * sin(ang * 5.0 - uTime * 22.0 + vSeed * 12.0));

        float edgeMask = smoothstep(1.0, 0.91, r);
        vec3 electricWhite = mix(vColor, vec3(1.85, 1.95, 2.15), 0.76) * 1.15;
        vec3 boltCol = vColor * (min(boltGlow, 2.0) * 0.85 + coreAura + rim * 1.15 + rimArc * 0.90)
                     + electricWhite * (min(boltCore, 1.8) * 1.35 + coreHot * 1.55
                                      + min(tipSparks, 1.5) * 0.95 + rimArc * 0.65
                                      + spec1 * 1.15 + spec2 * 0.35);
        vec3 col = (darkGlass + boltCol) * edgeMask;
        col = mix(col, vec3(2.2, 2.3, 2.5), vFlash * 0.35) * vGlow;
        FragColor = vec4(sanitizeColor(col), clamp(edgeMask * vAlpha, 0.0, 1.0));
        return;
    }

    if (vStyle >= 4.5 && vStyle < 5.5) {
        // Round Glowing Plasma Comet Trail / Vortex Halo
        float r2 = dot(vFaceUV, vFaceUV);
        if (r2 > 1.0) discard;
        float r = sqrt(r2);
        float soft = exp(-r2 * 3.6) * smoothstep(1.0, 0.12, r);
        float core = exp(-r2 * 10.0);
        vec3 col = (vColor * soft * 0.95 + mix(vColor, vec3(1.3, 1.5, 1.7), 0.45) * core * 0.85) * vGlow;
        FragColor = vec4(sanitizeColor(col), clamp(soft * vAlpha, 0.0, 1.0));
        return;
    }

    if (vStyle >= 5.5) {
        // Crystal-Clear 3D Cut Glass Brick (translucent jewel body + bright chamfer + crisp seam)
        float outerSeam = 1.0 - smoothstep(0.91, 0.99, maxEdge) * 0.78;
        float bevelRidge = smoothstep(0.76, 0.86, maxEdge) * (1.0 - smoothstep(0.89, 0.96, maxEdge));
        vec3 L = normalize(vec3(0.32, 0.78, 0.65));
        float diff = 0.48 + 0.52 * max(dot(N, L), 0.0);
        vec2 causticOff = vFaceUV - vec2(0.12, -0.18);
        float innerTrans = 0.78 + 0.36 * exp(-dot(causticOff, causticOff) * 1.45);
        float diag = vFaceUV.y - vFaceUV.x * 0.62;
        float glassSheen = smoothstep(0.16, 0.86, diag) * 0.34 + smoothstep(0.56, 0.92, diag) * 0.24;
        float spec = pow(max(dot(reflect(-L, N), V), 0.0), 30.0) * 0.52;
        float glassRim = fresnel * 0.34;
        vec3 crystalBody = vColor * (0.46 + 0.58 * diff) * innerTrans;
        vec3 crystalShine = mix(vColor * 1.22, vec3(1.52, 1.60, 1.70), 0.56)
                          * (bevelRidge * 0.58 + glassSheen * ((abs(N.z) > 0.5) ? 0.52 : 0.24) + spec + glassRim);
        vec3 col = (crystalBody + crystalShine) * outerSeam * vGlow;
        col = mix(col, vec3(2.1, 2.1, 2.3), vFlash);
        FragColor = vec4(sanitizeColor(col), vAlpha);
        return;
    }

    // Solid 3D Neon Beveled Crystal Tetris Block
    float bevelEdge = smoothstep(0.76, 0.96, maxEdge);
    float innerCore = exp(-dot(vFaceUV, vFaceUV) * 1.65);
    vec3 L = normalize(vec3(0.35, 0.75, 0.85));
    float diff = 0.42 + 0.58 * max(dot(N, L), 0.0);

    vec3 bodyCol = vColor * (0.38 + 0.62 * diff + 0.45 * innerCore);
    vec3 neonEdgeCol = mix(vColor * 1.45, vec3(1.35, 1.4, 1.5), 0.32) * (bevelEdge * 1.45 + fresnel * 0.65);
    vec3 col = (bodyCol + neonEdgeCol) * vGlow;
    col = mix(col, vec3(2.2, 2.2, 2.4), vFlash);

    FragColor = vec4(sanitizeColor(col), vAlpha);
}
)GLSL";

} // namespace shaders
