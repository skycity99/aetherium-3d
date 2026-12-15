#include "common.hlsli"

cbuffer EnvCB : register(b0) {
    float4 uParamsA;
    float4 uParamsB;
    float4 uClearBursts[4];
    float4 uAudio;
    float4 uAudioBands[4];
    float3 uCamPos;    float uTime;
    float3 uCamForward; int uTheme;
    float3 uCamRight;  int uPrevTheme;
    float3 uCamUp;     float uTransition;
    float3 uPalA;      float uPulse;
    float3 uPalB;      float uQuality;
    float3 uPalC;      float uEnvFlag;
    float3 uPalD;      float _pad1;
    float2 uResolution; float2 _pad2;
};

struct PSIn {
    float4 pos : SV_Position;
    float2 uv  : TEXCOORD0;
};

float3 kaleidoColor(float hue, float facet, float depth, float colorMode, float t) {
    float3 res;
    if (colorMode < 0.5) {
        res = evalPalette(hue * 1.15 + facet * 0.22 + depth * 0.14 + t * 0.08,
                          float3(0.00, 0.98, 1.00), float3(1.00, 0.04, 0.70),
                          float3(1.00, 0.80, 0.02), float3(0.42, 0.04, 1.00));
    } else if (colorMode < 1.5) {
        res = evalPalette(hue + facet * 0.18 + depth * 0.12, uPalA, uPalB, uPalC, uPalD);
    } else {
        res = evalPalette(hue * 1.10 + facet * 0.32,
                          float3(1.00, 0.04, 0.30), float3(0.02, 0.46, 1.00),
                          float3(0.02, 1.00, 0.48), float3(1.00, 0.78, 0.02));
    }
    return res;
}

float2 foldPolar(float2 p, float folds, float twist) {
    float r = length(p);
    float ang = atan2(p.y, p.x) + twist;
    float sector = TAU / max(folds, 3.0);
    float a = abs(glmod(ang + PI + TAU * 4.0, sector) - sector * 0.5);
    return float2(cos(a), sin(a)) * r;
}

float2 foldChamber(float2 p, float folds, float topoInt, float4 dna) {
    float2 q = foldPolar(p, folds, dna.x * 0.38 + length(p) * 0.22 * sin(dna.y * 0.65));
    int tMode = int(topoInt + 0.5);
    if (tMode == 0) {
        return q * (1.0 + 0.12 * sin(length(q) * 3.0 - dna.z));
    }
    if (tMode == 1) {
        return abs(frac(q * 0.72 + float2(dna.z * 0.14, -dna.w * 0.11)) - 0.5) * 2.15;
    }
    if (tMode == 2) {
        float2 inv = q / (dot(q, q) + 0.36 + 0.10 * sin(dna.y));
        return rot2mul(dna.z * 0.42, inv) * 0.78;
    }
    float2 o = q;
    [unroll]
    for (int k = 0; k < 2; ++k) {
        float fk = float(k);
        o = abs(o) - float2(0.58 + 0.16 * sin(dna.x + fk), 0.52 + 0.14 * cos(dna.y - fk));
        o = rot2mul(0.55 + 0.28 * sin(dna.w + fk * 1.4), o);
    }
    return o * 1.15;
}

float3 evalStainedGlass(float2 p, float2 q, float4 dna, float layerIdx, float colorMode, float t) {
    float2 cellP = q * 1.25 + float2(dna.x * 0.24, dna.y * 0.18);
    float2 ip = floor(cellP - 0.5);
    float2 fp = cellP - ip;

    float d1 = 8.0;
    float d2 = 8.0;
    float cellId = 0.0;
    [unroll]
    for (int j = 0; j <= 1; ++j) {
        [unroll]
        for (int i = 0; i <= 1; ++i) {
            float2 g = float2(float(i), float(j));
            float h = hash21(ip + g);
            float2 site = g + float2(0.5, 0.5) + 0.30 * float2(sin(h * TAU + dna.z * 0.8), cos(h * TAU * 1.3 - dna.w * 0.7)) - fp;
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
    float ring = exp(-abs(frac(length(p) * 1.25 - dna.z * 0.25) - 0.5) * 18.0);
    float caustic = pow(max(0.0, 0.5 + 0.5 * sin(dot(q, float2(4.5, 3.8)) + cellId * TAU + t * 2.4)), 2.5);
    float3 glassCol = kaleidoColor(cellId * 0.78 + length(p) * 0.16 + dna.x * 0.08, d1, layerIdx * 0.28, colorMode, t);
    float3 rimCol = kaleidoColor(cellId * 0.35 + 0.45 + dna.y * 0.08, edge * 3.0, layerIdx * 0.28 + 0.2, colorMode, t);
    return glassCol * glassInterior * (0.04 + 0.78 * caustic) + rimCol * (filigree * 0.75 + ring * 0.50);
}

float3 evalSacredLotus(float2 qPolar, float2 q, float4 dna, float layerIdx, float colorMode, float t) {
    float2 qMix = lerp(qPolar, q, 0.38);
    float r = length(qMix);
    float ang = atan2(qMix.y, qMix.x);
    float3 acc = float3(0.0, 0.0, 0.0);

    [unroll]
    for (int k = 0; k < 3; ++k) {
        float fk = float(k);
        float petalR = (0.30 + fk * 0.34) * (1.0 + 0.38 * cos(ang * (2.0 + fk) + dna.x * 1.1 + fk * 1.4));
        float d = abs(r - petalR);
        float body = exp(-d * 10.0) * 0.28;
        float rim = exp(-d * 26.0) * 1.15;
        float vein = pow(max(0.0, 0.5 + 0.5 * sin(ang * 10.0 + r * 6.0 - dna.y * 1.6)), 5.0) * exp(-d * 6.5) * 0.62;
        float2 tipPos = float2(1.0, 0.0) * ((0.30 + fk * 0.34) * 1.38);
        float pearl = exp(-length(qMix - tipPos) * 12.0) * 0.72;
        float3 pCol = kaleidoColor(fk * 0.24 + r * 0.30 + dna.z * 0.12, vein, layerIdx * 0.25 + fk * 0.12, colorMode, t);
        acc += pCol * (body + rim + vein + pearl);
    }
    return acc * 0.66;
}

float3 evalMobiusFractal(float2 q, float4 dna, float layerIdx, float colorMode, float t) {
    float2 z = q * 0.72;
    float minRing = 1e5;
    float minAxis = 1e5;
    float orbitSum = 0.0;
    float trapHue = 0.0;

    [unroll]
    for (int k = 0; k < 3; ++k) {
        float fk = float(k);
        z = abs(z) / max(dot(z, z), 0.18) - float2(0.76 + 0.24 * sin(dna.x + fk * 0.9), 0.64 + 0.24 * cos(dna.y - fk * 1.1));
        z = rot2mul(0.45 + 0.42 * sin(dna.z * 0.65 + fk), z);
        float rz = length(z);
        minRing = min(minRing, abs(rz - 0.58));
        minAxis = min(minAxis, min(abs(z.x), abs(z.y)));
        orbitSum += exp(-rz * 2.4) * (0.45 - 0.08 * fk);
        trapHue += rz * 0.20;
    }

    float web = exp(-minRing * 16.0) * 1.05 + exp(-minAxis * 20.0) * 0.68 + orbitSum * 0.36;
    float3 c = kaleidoColor(trapHue + dna.w * 0.14, minRing, layerIdx * 0.3, colorMode, t);
    return c * web;
}

float3 evalButterflyLace(float2 q, float4 dna, float layerIdx, float colorMode, float t) {
    float wingCurve = sin(q.x * 3.1 + sin(q.y * 2.6 + dna.x * 1.2) * 1.2) * cos(q.y * 2.9 - dna.y * 1.1);
    float membrane = smoothstep(0.14, 0.86, wingCurve) * 0.36;
    float vein = exp(-abs(wingCurve) * 14.0) * 0.96;

    float2 eyeP = frac(q * 0.85 + 0.5) - 0.5;
    float eyeR = length(eyeP);
    float eyeRing1 = exp(-abs(eyeR - 0.24) * 24.0) * 0.95;
    float eyeRing2 = exp(-abs(eyeR - 0.12) * 28.0) * 0.82;
    float pupilMask = smoothstep(0.08, 0.14, eyeR);

    float3 wingCol = kaleidoColor(length(q) * 0.32 + dna.z * 0.14, wingCurve * 0.5, layerIdx * 0.25, colorMode, t);
    float3 eyeCol = kaleidoColor(eyeR * 2.2 + 0.42 + dna.w * 0.12, eyeRing1, layerIdx * 0.25 + 0.3, colorMode, t);
    return (wingCol * (membrane + vein) + eyeCol * (eyeRing1 + eyeRing2)) * (0.18 + 0.82 * pupilMask);
}

float3 evalCrystalPrism3D(float2 p, float2 q, float4 dna, float layerIdx, float colorMode, float t) {
    float2 pTri = q * 1.35;
    float2 skewed = float2(pTri.x * 1.1547, pTri.y + pTri.x * 0.57735);
    float2 cell = floor(skewed);
    float2 f = frac(skewed);
    float diag = f.x + f.y;
    float2 triUV = (diag > 1.0) ? (1.0 - f.yx) : f;
    float bevel = min(min(triUV.x, triUV.y), abs(1.0 - (triUV.x + triUV.y)));

    float rnd = hash21(cell + float2(step(1.0, diag) * 17.0, 3.0));
    float2 facetN = normalize(float2(cos(rnd * TAU + dna.x), sin(rnd * TAU - dna.y)) + 1e-4);
    float3 lightDir = normalize(float3(cos(t * 1.4 + dna.z), sin(t * 1.2 + dna.w), 0.72));
    float diff = max(0.08, dot(normalize(float3(facetN * 0.85, 0.65)), lightDir)) * 0.52;
    float spec = pow(max(0.0, dot(normalize(float3(facetN, 0.65)), lightDir)), 10.0);
    float interiorMask = smoothstep(0.04, 0.11, bevel);
    float rib = exp(-bevel * 24.0) * 0.95;

    float3 prismCol = kaleidoColor(rnd * 0.85 + length(p) * 0.20 + dna.z * 0.12 + spec * 0.15, bevel * 2.0, layerIdx * 0.26, colorMode, t);
    return prismCol * (interiorMask * (diff + spec * 0.90) + rib);
}

float3 evalOpalSilk(float2 q, float4 dna, float layerIdx, float colorMode, float t) {
    float n1 = fastNoise3(float3(q * 1.15, dna.x * 0.65));
    float n2 = fastNoise3(float3(q * 1.85 + float2(n1, -n1) * 1.45, dna.y * 0.55 + layerIdx));
    float silkRibbon = exp(-abs(n2) * 11.0) * 1.10 + smoothstep(0.22, 0.82, n2) * 0.28;
    float glintSeed = hash21(floor(q * 6.0));
    float sparkle = pow(max(0.0, glintSeed * sin(t * 4.5 + dna.w * 2.5 + q.x * 8.0)), 12.0);

    float3 silkCol = kaleidoColor(n1 * 0.52 + n2 * 0.36 + length(q) * 0.18, n2, layerIdx * 0.3, colorMode, t);
    float3 opalCol = kaleidoColor(glintSeed + t * 0.16, n1, layerIdx * 0.3 + 0.4, colorMode, t);
    return silkCol * silkRibbon + opalCol * sparkle * 1.25;
}

float3 evalKaleidoArchetype(int style, float2 p, float folds, float topoInt, float4 dna, float layerIdx, float colorMode, float t) {
    float2 qPolar = foldPolar(p, folds, dna.x * 0.32);
    float2 q = foldChamber(p, folds, topoInt, dna);
    float3 res = float3(0.0, 0.0, 0.0);
    [branch] if (style == 0) res = evalStainedGlass(p, q, dna, layerIdx, colorMode, t);
    else [branch] if (style == 1) res = evalSacredLotus(qPolar, q, dna, layerIdx, colorMode, t);
    else [branch] if (style == 2) res = evalMobiusFractal(q, dna, layerIdx, colorMode, t);
    else [branch] if (style == 3) res = evalButterflyLace(q, dna, layerIdx, colorMode, t);
    else [branch] if (style == 4) res = evalCrystalPrism3D(p, q, dna, layerIdx, colorMode, t);
    else res = evalOpalSilk(q, dna, layerIdx, colorMode, t);
    return res;
}

float3 renderKaleidoscope(float3 ro, float3 rd, float t) {
    int styleA = int(uClearBursts[0].x + 0.5);
    int styleB = int(uClearBursts[0].y + 0.5);
    float blend = clamp(uClearBursts[0].z, 0.0, 1.0);
    float foldsA = max(floor(uClearBursts[0].w + 0.5), 5.0);
    float4 dna = uClearBursts[1];
    float foldsB = max(floor(uClearBursts[2].x + 0.5), 5.0);
    float topoA = uClearBursts[2].y;
    float topoB = uClearBursts[2].z;
    float burst = clamp(uClearBursts[2].w, 0.0, 1.0);
    float2 mouseShift = uClearBursts[3].xy;
    float colorMode = uClearBursts[3].z;
    float pace = max(uClearBursts[3].w, 0.4);

    float fwdProj = max(dot(rd, uCamForward), 0.22);
    float2 screenP = float2(dot(rd, uCamRight), dot(rd, uCamUp)) / fwdProj;
    screenP += mouseShift * 0.16;

    float breath = 0.62 + 0.14 * sin(dna.x * 0.72) + 0.08 * cos(dna.y * 0.55) - 0.08 * uAudio.x - 0.06 * burst;
    float2 heroP = rot2mul(t * 0.34 * pace + sin(dna.z * 0.6) * 0.5, screenP * breath) + ro.xy * 0.018;

    float3 heroCol = evalKaleidoArchetype(styleA, heroP, foldsA, topoA, dna, 0.0, colorMode, t);
    [branch]
    if (blend > 0.002) {
        float3 heroB = evalKaleidoArchetype(styleB, heroP, foldsB, topoB, dna, 0.0, colorMode, t);
        heroCol = lerp(heroCol, heroB, blend);
    }

    float3 echoCol = float3(0.0, 0.0, 0.0);
    if (uQuality >= 0.72) {
        float echoBreath = breath * (1.42 + 0.16 * cos(dna.w * 0.8));
        float2 echoP = rot2mul(-t * 0.26 * pace - cos(dna.y * 0.5) * 0.4, screenP * echoBreath) - ro.xy * 0.015;
        echoCol = evalKaleidoArchetype(styleA, echoP, foldsA, topoA, dna, 1.0, colorMode, t);
        [branch]
        if (blend > 0.002) {
            float3 echoB = evalKaleidoArchetype(styleB, echoP, foldsB, topoB, dna, 1.0, colorMode, t);
            echoCol = lerp(echoCol, echoB, blend);
        }
    }

    float heroMask = smoothstep(0.05, 0.42, max(heroCol.r, max(heroCol.g, heroCol.b)));
    float3 col = float3(0.002, 0.001, 0.008)
               + heroCol * (1.05 + 0.22 * burst + 0.14 * uAudio.w)
               + echoCol * (1.0 - heroMask) * 0.26;

    float rScreen = length(screenP);
    float ringHalo = exp(-abs(rScreen - (0.16 + 0.05 * sin(t * 2.4))) * 24.0) * 0.38;
    float coreJewel = exp(-rScreen * 16.0) * 0.18;
    float3 centerCol = kaleidoColor(dna.x * 0.20 + t * 0.12, rScreen * 2.0, 0.5, colorMode, t);
    col += centerCol * (ringHalo + coreJewel);

    float mn = min(col.r, min(col.g, col.b));
    col = max(col - float3(mn, mn, mn) * 0.78, float3(0.0, 0.0, 0.0));
    col = max(col - float3(0.075, 0.075, 0.075), float3(0.0, 0.0, 0.0)) * 1.28;
    float peak = max(col.r, max(col.g, col.b));
    col = col / (1.0 + peak * 0.24);
    return col;
}

float4 main(PSIn i) : SV_Target {
    float2 ndc = float2(i.uv.x * 2.0 - 1.0, (1.0 - i.uv.y) * 2.0 - 1.0);
    float aspect = uResolution.x / max(uResolution.y, 1.0);
    float3 rd = normalize(uCamForward + uCamRight * (ndc.x * aspect * 0.72) + uCamUp * (ndc.y * 0.72));
    float3 col = renderKaleidoscope(uCamPos, rd, uTime);
    float alpha = 1.0;
    if (uTransition < 0.999 && uPrevTheme != uTheme) {
        float tr = smoothstep(0.0, 1.0, uTransition);
        alpha = (uTheme == 18) ? tr : (1.0 - tr);
    }
    return float4(sanitizeColor(col), alpha);
}
