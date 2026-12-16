#pragma once

namespace shaders {

inline const char* kEnvironmentFS_Part3C = R"GLSL(
// Theme 18: Dream Kaleidoscope (Infinite Morphing 3D Mirror Crystal Chamber)
vec3 kaleidoColor(float hue, float facet, float depth, float colorMode, float t) {
    if (colorMode < 0.5) {
        return evalPalette(hue * 1.15 + facet * 0.22 + depth * 0.14 + t * 0.08,
                           vec3(0.00, 0.98, 1.00), vec3(1.00, 0.04, 0.70),
                           vec3(1.00, 0.80, 0.02), vec3(0.42, 0.04, 1.00));
    }
    if (colorMode < 1.5) {
        return evalPalette(hue + facet * 0.18 + depth * 0.12, uPalA, uPalB, uPalC, uPalD);
    }
    return evalPalette(hue * 1.10 + facet * 0.32,
                       vec3(1.00, 0.04, 0.30), vec3(0.02, 0.46, 1.00),
                       vec3(0.02, 1.00, 0.48), vec3(1.00, 0.78, 0.02));
}

vec2 foldPolar(vec2 p, float folds, float twist) {
    float r = length(p);
    float ang = atan(p.y, p.x) + twist;
    float sector = TAU / max(folds, 3.0);
    float a = abs(mod(ang + PI + TAU * 4.0, sector) - sector * 0.5);
    return vec2(cos(a), sin(a)) * r;
}

vec2 foldChamber(vec2 p, float folds, float topoInt, vec4 dna) {
    vec2 q = foldPolar(p, folds, dna.x * 0.38 + length(p) * 0.22 * sin(dna.y * 0.65));
    int tMode = int(topoInt + 0.5);
    if (tMode == 0) {
        return q * (1.0 + 0.12 * sin(length(q) * 3.0 - dna.z));
    }
    if (tMode == 1) {
        return abs(fract(q * 0.72 + vec2(dna.z * 0.14, -dna.w * 0.11)) - 0.5) * 2.15;
    }
    if (tMode == 2) {
        vec2 inv = q / (dot(q, q) + 0.36 + 0.10 * sin(dna.y));
        return rot2(dna.z * 0.42) * inv * 0.78;
    }
    vec2 o = q;
    for (int k = 0; k < 2; ++k) {
        float fk = float(k);
        o = abs(o) - vec2(0.58 + 0.16 * sin(dna.x + fk), 0.52 + 0.14 * cos(dna.y - fk));
        o = rot2(0.55 + 0.28 * sin(dna.w + fk * 1.4)) * o;
    }
    return o * 1.15;
}

vec3 evalStainedGlass(vec2 p, vec2 q, vec4 dna, float layerIdx, float colorMode, float t) {
    vec2 cellP = q * 1.25 + vec2(dna.x * 0.24, dna.y * 0.18);
    vec2 ip = floor(cellP - 0.5);
    vec2 fp = cellP - ip;

    float d1 = 8.0;
    float d2 = 8.0;
    float cellId = 0.0;
    for (int j = 0; j <= 1; ++j) {
        for (int i = 0; i <= 1; ++i) {
            vec2 g = vec2(float(i), float(j));
            float h = hash21(ip + g);
            vec2 site = g + vec2(0.5) + 0.30 * vec2(sin(h * TAU + dna.z * 0.8), cos(h * TAU * 1.3 - dna.w * 0.7)) - fp;
            float d = length(site);
            if (d < d1) {
                d2 = d1;
                d1 = d;
                cellId = h;
            } else if (d < d2) {
                d2 = d;
            }
        }
    }

    float edge = d2 - d1;
    float glassInterior = smoothstep(0.065, 0.135, edge);
    float filigree = exp(-edge * 24.0);
    float ring = exp(-abs(fract(length(p) * 1.25 - dna.z * 0.25) - 0.5) * 18.0);
    float caustic = pow(max(0.0, 0.5 + 0.5 * sin(dot(q, vec2(4.5, 3.8)) + cellId * TAU + t * 2.4)), 2.5);
    vec3 glassCol = kaleidoColor(cellId * 0.78 + length(p) * 0.16 + dna.x * 0.08, d1, layerIdx * 0.28, colorMode, t);
    vec3 rimCol = kaleidoColor(cellId * 0.35 + 0.45 + dna.y * 0.08, edge * 3.0, layerIdx * 0.28 + 0.2, colorMode, t);
    return glassCol * glassInterior * (0.04 + 0.78 * caustic) + rimCol * (filigree * 0.75 + ring * 0.50);
}

vec3 evalSacredLotus(vec2 qPolar, vec2 q, vec4 dna, float layerIdx, float colorMode, float t) {
    vec2 qMix = mix(qPolar, q, 0.38);
    float r = length(qMix);
    float ang = atan(qMix.y, qMix.x);
    vec3 acc = vec3(0.0);

    for (int k = 0; k < 3; ++k) {
        float fk = float(k);
        float petalR = (0.30 + fk * 0.34) * (1.0 + 0.38 * cos(ang * (2.0 + fk) + dna.x * 1.1 + fk * 1.4));
        float d = abs(r - petalR);
        float body = exp(-d * 10.0) * 0.28;
        float rim = exp(-d * 26.0) * 1.15;
        float vein = pow(max(0.0, 0.5 + 0.5 * sin(ang * 10.0 + r * 6.0 - dna.y * 1.6)), 5.0) * exp(-d * 6.5) * 0.62;
        vec2 tipPos = vec2(1.0, 0.0) * ((0.30 + fk * 0.34) * 1.38);
        float pearl = exp(-length(qMix - tipPos) * 12.0) * 0.72;
        vec3 pCol = kaleidoColor(fk * 0.24 + r * 0.30 + dna.z * 0.12, vein, layerIdx * 0.25 + fk * 0.12, colorMode, t);
        acc += pCol * (body + rim + vein + pearl);
    }
    return acc * 0.66;
}

vec3 evalMobiusFractal(vec2 q, vec4 dna, float layerIdx, float colorMode, float t) {
    vec2 z = q * 0.72;
    float minRing = 1e5;
    float minAxis = 1e5;
    float orbitSum = 0.0;
    float trapHue = 0.0;

    for (int k = 0; k < 3; ++k) {
        float fk = float(k);
        z = abs(z) / max(dot(z, z), 0.18) - vec2(0.76 + 0.24 * sin(dna.x + fk * 0.9), 0.64 + 0.24 * cos(dna.y - fk * 1.1));
        z = rot2(0.45 + 0.42 * sin(dna.z * 0.65 + fk)) * z;
        float rz = length(z);
        minRing = min(minRing, abs(rz - 0.58));
        minAxis = min(minAxis, min(abs(z.x), abs(z.y)));
        orbitSum += exp(-rz * 2.4) * (0.45 - 0.08 * fk);
        trapHue += rz * 0.20;
    }

    float web = exp(-minRing * 16.0) * 1.05 + exp(-minAxis * 20.0) * 0.68 + orbitSum * 0.36;
    vec3 c = kaleidoColor(trapHue + dna.w * 0.14, minRing, layerIdx * 0.3, colorMode, t);
    return c * web;
}

vec3 evalButterflyLace(vec2 q, vec4 dna, float layerIdx, float colorMode, float t) {
    float wingCurve = sin(q.x * 3.1 + sin(q.y * 2.6 + dna.x * 1.2) * 1.2) * cos(q.y * 2.9 - dna.y * 1.1);
    float membrane = smoothstep(0.14, 0.86, wingCurve) * 0.36;
    float vein = exp(-abs(wingCurve) * 14.0) * 0.96;

    vec2 eyeP = fract(q * 0.85 + 0.5) - 0.5;
    float eyeR = length(eyeP);
    float eyeRing1 = exp(-abs(eyeR - 0.24) * 24.0) * 0.95;
    float eyeRing2 = exp(-abs(eyeR - 0.12) * 28.0) * 0.82;
    float pupilMask = smoothstep(0.08, 0.14, eyeR);

    vec3 wingCol = kaleidoColor(length(q) * 0.32 + dna.z * 0.14, wingCurve * 0.5, layerIdx * 0.25, colorMode, t);
    vec3 eyeCol = kaleidoColor(eyeR * 2.2 + 0.42 + dna.w * 0.12, eyeRing1, layerIdx * 0.25 + 0.3, colorMode, t);
    return (wingCol * (membrane + vein) + eyeCol * (eyeRing1 + eyeRing2)) * (0.18 + 0.82 * pupilMask);
}

vec3 evalCrystalPrism3D(vec2 p, vec2 q, vec4 dna, float layerIdx, float colorMode, float t) {
    vec2 pTri = q * 1.35;
    vec2 skewed = vec2(pTri.x * 1.1547, pTri.y + pTri.x * 0.57735);
    vec2 cell = floor(skewed);
    vec2 f = fract(skewed);
    float diag = f.x + f.y;
    vec2 triUV = (diag > 1.0) ? (1.0 - f.yx) : f;
    float bevel = min(min(triUV.x, triUV.y), abs(1.0 - (triUV.x + triUV.y)));

    float rnd = hash21(cell + vec2(step(1.0, diag) * 17.0, 3.0));
    vec2 facetN = normalize(vec2(cos(rnd * TAU + dna.x), sin(rnd * TAU - dna.y)) + 1e-4);
    vec3 lightDir = normalize(vec3(cos(t * 1.4 + dna.z), sin(t * 1.2 + dna.w), 0.72));
    float diff = max(0.08, dot(normalize(vec3(facetN * 0.85, 0.65)), lightDir)) * 0.52;
    float spec = pow(max(0.0, dot(normalize(vec3(facetN, 0.65)), lightDir)), 10.0);
    float interiorMask = smoothstep(0.04, 0.11, bevel);
    float rib = exp(-bevel * 24.0) * 0.95;

    vec3 prismCol = kaleidoColor(rnd * 0.85 + length(p) * 0.20 + dna.z * 0.12 + spec * 0.15, bevel * 2.0, layerIdx * 0.26, colorMode, t);
    return prismCol * (interiorMask * (diff + spec * 0.90) + rib);
}

vec3 evalOpalSilk(vec2 q, vec4 dna, float layerIdx, float colorMode, float t) {
    float n1 = fastNoise3(vec3(q * 1.15, dna.x * 0.65));
    float n2 = fastNoise3(vec3(q * 1.85 + vec2(n1, -n1) * 1.45, dna.y * 0.55 + layerIdx));
    float silkRibbon = exp(-abs(n2) * 11.0) * 1.10 + smoothstep(0.22, 0.82, n2) * 0.28;
    float glintSeed = hash21(floor(q * 6.0));
    float sparkle = pow(max(0.0, glintSeed * sin(t * 4.5 + dna.w * 2.5 + q.x * 8.0)), 12.0);

    vec3 silkCol = kaleidoColor(n1 * 0.52 + n2 * 0.36 + length(q) * 0.18, n2, layerIdx * 0.3, colorMode, t);
    vec3 opalCol = kaleidoColor(glintSeed + t * 0.16, n1, layerIdx * 0.3 + 0.4, colorMode, t);
    return silkCol * silkRibbon + opalCol * sparkle * 1.25;
}

vec3 evalKaleidoArchetype(int style, vec2 p, float folds, float topoInt, vec4 dna, float layerIdx, float colorMode, float t) {
    vec2 qPolar = foldPolar(p, folds, dna.x * 0.32);
    vec2 q = foldChamber(p, folds, topoInt, dna);
    if (style == 0) return evalStainedGlass(p, q, dna, layerIdx, colorMode, t);
    if (style == 1) return evalSacredLotus(qPolar, q, dna, layerIdx, colorMode, t);
    if (style == 2) return evalMobiusFractal(q, dna, layerIdx, colorMode, t);
    if (style == 3) return evalButterflyLace(q, dna, layerIdx, colorMode, t);
    if (style == 4) return evalCrystalPrism3D(p, q, dna, layerIdx, colorMode, t);
    return evalOpalSilk(q, dna, layerIdx, colorMode, t);
}

vec3 renderKaleidoscope(vec3 ro, vec3 rd, float t) {
    int styleA = int(uClearBursts[0].x + 0.5);
    int styleB = int(uClearBursts[0].y + 0.5);
    float blend = clamp(uClearBursts[0].z, 0.0, 1.0);
    float foldsA = max(floor(uClearBursts[0].w + 0.5), 5.0);
    vec4 dna = uClearBursts[1];
    float foldsB = max(floor(uClearBursts[2].x + 0.5), 5.0);
    float topoA = uClearBursts[2].y;
    float topoB = uClearBursts[2].z;
    float burst = clamp(uClearBursts[2].w, 0.0, 1.0);
    vec2 mouseShift = uClearBursts[3].xy;
    float colorMode = uClearBursts[3].z;
    float pace = max(uClearBursts[3].w, 0.4);

    float fwdProj = max(dot(rd, uCamForward), 0.22);
    vec2 screenP = vec2(dot(rd, uCamRight), dot(rd, uCamUp)) / fwdProj;
    screenP += mouseShift * 0.16;

    float breath = 0.62 + 0.14 * sin(dna.x * 0.72) + 0.08 * cos(dna.y * 0.55) - 0.08 * uAudio.x - 0.06 * burst;
    vec2 heroP = rot2(t * 0.34 * pace + sin(dna.z * 0.6) * 0.5) * (screenP * breath) + ro.xy * 0.018;

    vec3 heroCol = evalKaleidoArchetype(styleA, heroP, foldsA, topoA, dna, 0.0, colorMode, t);
    if (blend > 0.002) {
        vec3 heroB = evalKaleidoArchetype(styleB, heroP, foldsB, topoB, dna, 0.0, colorMode, t);
        heroCol = mix(heroCol, heroB, blend);
    }

    vec3 echoCol = vec3(0.0);
    if (uQuality >= 0.72) {
        float echoBreath = breath * (1.42 + 0.16 * cos(dna.w * 0.8));
        vec2 echoP = rot2(-t * 0.26 * pace - cos(dna.y * 0.5) * 0.4) * (screenP * echoBreath) - ro.xy * 0.015;
        echoCol = evalKaleidoArchetype(styleA, echoP, foldsA, topoA, dna, 1.0, colorMode, t);
        if (blend > 0.002) {
            vec3 echoB = evalKaleidoArchetype(styleB, echoP, foldsB, topoB, dna, 1.0, colorMode, t);
            echoCol = mix(echoCol, echoB, blend);
        }
    }

    float heroMask = smoothstep(0.05, 0.42, max(heroCol.r, max(heroCol.g, heroCol.b)));
    vec3 col = vec3(0.002, 0.001, 0.008)
             + heroCol * (1.05 + 0.22 * burst + 0.14 * uAudio.w)
             + echoCol * (1.0 - heroMask) * 0.26;

    float rScreen = length(screenP);
    float ringHalo = exp(-abs(rScreen - (0.16 + 0.05 * sin(t * 2.4))) * 24.0) * 0.38;
    float coreJewel = exp(-rScreen * 16.0) * 0.18;
    vec3 centerCol = kaleidoColor(dna.x * 0.20 + t * 0.12, rScreen * 2.0, 0.5, colorMode, t);
    col += centerCol * (ringHalo + coreJewel);

    float mn = min(col.r, min(col.g, col.b));
    col = max(col - vec3(mn) * 0.78, vec3(0.0));
    col = max(col - vec3(0.075), vec3(0.0)) * 1.28;
    float peak = max(col.r, max(col.g, col.b));
    col = col / (1.0 + peak * 0.24);
    return col;
}
)GLSL";

inline const char* kParticleCS_Part4C = R"GLSL(
void computeKaleidoscope(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    float folds = max(floor(uClearBursts[0].w + 0.5), 5.0);
    vec4 dna = uClearBursts[1];
    float burst = clamp(uClearBursts[2].w, 0.0, 1.0);
    float pace = max(uClearBursts[3].w, 0.4);

    float arm = floor(extra.z * folds);
    float mirrorSign = ((id & 1u) == 0u) ? 1.0 : -1.0;
    float sector = TAU / folds;
    float baseAng = arm * sector + t * 0.34 * pace;
    float breathR = 0.85 + 0.25 * sin(dna.x * 0.72);

    if (role < 0.45) {
        float u = extra.x * TAU;
        float petalAng = baseAng + mirrorSign * (0.38 * sector * (0.5 + 0.5 * sin(u * 2.0 + dna.x)));
        float petalR = (2.4 + 8.2 * extra.y * (0.72 + 0.28 * cos(u * 3.0 + dna.y)) + 1.4 * burst) * breathR;
        float zWave = sin(u * 2.0 + dna.z + arm * 0.6) * 4.5 - 0.5;
        vec3 target = vec3(cos(petalAng) * petalR, sin(petalAng) * petalR, zWave);
        vel = (target - pos) * (5.2 + 3.0 * burst);
        pos += vel * uDt;
        energy = 0.72 + 0.55 * burst + 0.25 * sin(u + t * 2.5);
    } else if (role < 0.80) {
        float rXY = length(pos.xy);
        float targetR = max(rXY, 0.6);
        float rayAng = baseAng + mirrorSign * 0.22 * sector * sin(rXY * 0.45 + dna.w);
        float outSpd = (3.6 + 4.8 * extra.y + 7.5 * burst + 4.0 * uAudio.x) * pace;
        vec3 radDir = vec3(cos(rayAng), sin(rayAng), 0.18 * sin(rnd * 12.0 + t));
        vec3 curl = curlNoise(pos * 0.22 + dna.xyz * 0.25) * 1.8;
        vel = mix(vel, radDir * outSpd + curl, clamp(uDt * 5.0, 0.0, 1.0));
        pos += vel * uDt;
        if (targetR > 16.5 || abs(pos.z) > 12.0) {
            float spawnR = 0.6 + rnd * 1.4;
            float sa = baseAng + mirrorSign * (extra.x - 0.5) * sector * 0.45;
            pos = vec3(cos(sa) * spawnR, sin(sa) * spawnR, (extra.y - 0.5) * 6.0);
        }
        energy = 0.68 + 0.48 * burst + 0.30 * rnd;
    } else {
        float orbA = baseAng + mirrorSign * 0.4 * sector + t * 0.16 * pace * (0.5 + rnd);
        float orbR = (4.5 + extra.y * 11.5) * breathR;
        float orbZ = sin(dna.y + rnd * 10.0) * 6.0;
        vec3 tgt = vec3(cos(orbA) * orbR, sin(orbA) * orbR, orbZ);
        vel = (tgt - pos) * 2.8;
        pos += vel * uDt;
        energy = 0.58 + 0.42 * sin(t * 3.2 + rnd * 20.0);
    }
}

void computeGardenParticles(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    vec2 wind = uClearBursts[0].xy;
    float gust = clamp(uClearBursts[0].z, 0.2, 2.5);

    if (role < 0.65) {
        vec3 c = curlNoise(pos * 0.22 + vec3(t * 0.18, 0.0, -t * 0.14));
        vec3 windVel = vec3(wind.x * 3.2 + c.x * 1.8, 0.35 * sin(t * 1.6 + rnd * 12.0) + c.y * 0.8, wind.y * 2.8 + c.z * 1.8);
        vel = mix(vel, windVel * (0.65 + 0.45 * gust), clamp(uDt * 4.0, 0.0, 1.0));
        pos += vel * uDt;
        if (abs(pos.x) > 26.0 || pos.y < -7.5 || pos.y > 11.5 || pos.z < -22.0 || pos.z > 10.5) {
            pos = vec3(-sign(wind.x + 0.1) * 24.0 + (extra.x - 0.5) * 16.0, -5.8 + extra.y * 15.0, -18.0 + rnd * 26.5);
        }
        energy = 0.55 + 0.45 * sin(t * 3.5 + rnd * 16.0);
    } else {
        float ang = extra.x * TAU + t * (0.35 + rnd * 0.25);
        float r = 3.0 + extra.y * 20.0;
        vec3 tgt = vec3(cos(ang) * r + wind.x * 1.4, -4.8 + abs(sin(t * 0.7 + rnd * 9.0)) * 9.8, sin(ang) * r * 0.65 - 4.0);
        vel = (tgt - pos) * 2.2;
        pos += vel * uDt;
        energy = 0.62 + 0.48 * sin(t * 4.2 + rnd * 22.0);
    }
}

void computeChristmasParticles(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    vec2 wind = uClearBursts[0].xy;
    float snowFactor = clamp(uClearBursts[0].z, 0.4, 2.2);
    vec3 santaPos = uClearBursts[1].xyz;

    if (role < 0.75) {
        vec3 c = curlNoise(pos * 0.18 + vec3(t * 0.16, -t * 0.10, t * 0.12));
        vec3 snowVel = vec3(wind.x * 1.8 + c.x * 1.2, -1.55 * snowFactor + c.y * 0.35, wind.y * 1.5 + c.z * 1.1);
        vel = mix(vel, snowVel, clamp(uDt * 3.5, 0.0, 1.0));
        pos += vel * uDt;
        if (abs(pos.x) > 30.0 || pos.y < -7.5 || pos.y > 16.5 || pos.z < -26.0 || pos.z > 12.0) {
            pos = vec3((extra.x - 0.5) * 58.0, 12.0 + extra.y * 4.2, -25.0 + rnd * 36.0);
        }
        energy = 0.62 + 0.35 * sin(t * 2.5 + rnd * 14.0);
    } else {
        float ang = extra.x * TAU + t * (0.45 + rnd * 0.35);
        float r = 1.5 + extra.y * 12.0;
        vec3 center = (role > 0.88) ? santaPos : vec3(0.0, -2.5, -3.5);
        vec3 tgt = center + vec3(cos(ang) * r, sin(t * 1.4 + rnd * 10.0) * 2.8, sin(ang) * r * 0.7);
        vel = (tgt - pos) * 2.6;
        pos += vel * uDt;
        energy = 0.75 + 0.55 * sin(t * 5.0 + rnd * 20.0);
    }
}

void computeBreakoutParticles(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;

    int slice = int(id & 3u);
    vec4 burst = uClearBursts[slice];
    if (burst.z < 0.075 && burst.w > 0.05 && role < 0.84) {
        pos = vec3(burst.x + (extra.x - 0.5) * 1.8, burst.y + (rnd - 0.5) * 0.7, (extra.y - 0.5) * 1.2);
        float ang = rnd * TAU * 3.0 + extra.z * TAU;
        float spd = (6.0 + 16.5 * extra.y) * burst.w;
        vel = vec3(cos(ang) * spd, sin(ang) * spd + 2.5, (rnd - 0.15) * spd * 1.25);
        energy = 1.85 + 0.85 * burst.w;
        return;
    }

    if (role < 0.84) {
        vec3 c = curlNoise(pos * 0.24 + vec3(t * 0.25));
        vel = vel * 0.962 + (c * 5.2 + vec3(0.0, -3.2, 0.0)) * uDt;
        pos += vel * uDt;
        energy = max(0.32, energy - uDt * 0.70);
        if (abs(pos.x) > 22.0 || abs(pos.y) > 13.5 || pos.z < -16.0 || pos.z > 18.0) {
            pos = vec3((extra.x - 0.5) * 35.0, (extra.y - 0.5) * 19.0, -2.5 - rnd * 8.0);
            vel = vec3((extra.z - 0.5) * 2.4, 1.0 + rnd * 2.2, 0.0);
            energy = 0.45;
        }
    } else {
        float lane = floor(extra.x * 8.0) - 3.5;
        float px = lane * 4.8 + sin(t * 1.2 + rnd * 6.0) * 0.35;
        float py = mix(-9.6, 9.8, fract(extra.y + t * (0.14 + rnd * 0.10)));
        vec3 target = vec3(px, py, -1.6);
        vel = (target - pos) * 3.2;
        pos += vel * uDt;
        energy = 0.55 + 0.40 * sin(t * 4.5 + rnd * 14.0);
    }
}

void main() {
    uint id = gl_GlobalInvocationID.x;
    if (int(id) >= uParticleCount) return;

    Particle p = particles[id];
    vec3 pos = p.posLife.xyz;
    vec3 vel = p.velSize.xyz;
    float energy = p.colorSeed.y;
    float fwTag = p.extra.w;
    float fwAux = p.posLife.w;

    if (uTheme == 0)       computeTimeMachine(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 1)  computeMilkyWay(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 2)  computeNebula(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 3)  computePhysics(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 4)  computeAurora(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 5)  computeChaos(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 6)  computeMandala(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 7)  computeSupernova(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 8)  computeTetrisParticles(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 9)  computeElectrons(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 10) computeCyberCity(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 11) computeBoids(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 12) computeMatrix(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 13) computeSynthwave(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 14) computeFireworks(id, pos, vel, energy, p.colorSeed, p.extra, fwTag, fwAux);
    else if (uTheme == 15) computeSnakeParticles(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 16) computeBlackHole(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 17) computeAquariumParticles(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 18) computeKaleidoscope(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 19) computeGardenParticles(id, pos, vel, energy, p.colorSeed, p.extra);
    else if (uTheme == 20) computeChristmasParticles(id, pos, vel, energy, p.colorSeed, p.extra);
    else                   computeBreakoutParticles(id, pos, vel, energy, p.colorSeed, p.extra);

    if (abs(uMouseWorld.w) > 0.01) {
        vec3 toMouse = uMouseWorld.xyz - pos;
        float dist2 = dot(toMouse, toMouse) + 0.65;
        vec3 swirl = cross(normalize(toMouse + vec3(1e-5)), vec3(0.0, 1.0, 0.0));
        vec3 mForce = (normalize(toMouse + vec3(1e-5)) * uMouseWorld.w + swirl * abs(uMouseWorld.w) * 0.55) * (28.0 / dist2);
        vel += mForce * uDt;
        pos += mForce * (uDt * uDt * 0.5);
        energy += clamp(8.0 / dist2, 0.0, 1.5);
    }

    if (any(isnan(pos)) || any(isinf(pos))) pos = vec3(0.0);
    if (any(isnan(vel)) || any(isinf(vel))) vel = vec3(0.0);
    if (uTheme == 17) pos = clamp(pos, vec3(-54.0), vec3(54.0));
    else if (uTheme != 0) pos = clamp(pos, vec3(-34.0), vec3(34.0));
    vel = clamp(vel, vec3(-45.0), vec3(45.0));
    energy = clamp(energy, 0.2, 3.5);

    p.posLife.xyz = pos;
    p.velSize.xyz = vel;
    p.colorSeed.y = energy;
    if (uTheme == 14) {
        p.extra.w = fwTag;
        p.posLife.w = fwAux;
    }
    particles[id] = p;
}
)GLSL";

} // namespace shaders
