#pragma once

namespace shaders {

inline const char* kEnvironmentFS_Part3A = R"GLSL(
float sampleBand(int idx) {
    int vecIdx = idx >> 2;
    int comp = idx & 3;
    vec4 v = (vecIdx == 0) ? uAudioBands[0] : ((vecIdx == 1) ? uAudioBands[1] : ((vecIdx == 2) ? uAudioBands[2] : uAudioBands[3]));
    if (comp == 0) return v.x;
    if (comp == 1) return v.y;
    if (comp == 2) return v.z;
    return v.w;
}

// Theme 10: Cyberpunk Neon Skyscraper Flythrough
vec3 renderCyberCity(vec3 ro, vec3 rd, float t) {
    vec3 col = vec3(0.006, 0.005, 0.022);
    float flyZ = -t * 14.0;
    float horiz = exp(-abs(rd.y) * 9.0);
    col += evalPalette(rd.x * 0.4 + t * 0.06, uPalA, uPalB, uPalC, uPalD) * horiz * 0.25;

    float marchT = 0.6;
    bool hit = false;
    vec3 hitP = vec3(0.0);
    vec2 hitCell = vec2(0.0);
    int citySteps = int(mix(18.0, 28.0, uQuality));
    for (int i = 0; i < citySteps; ++i) {
        vec3 p = ro + vec3(0.0, 0.0, flyZ) + rd * marchT;
        float bldgMask = step(5.2, abs(p.x));
        vec2 cell = floor(p.xz * vec2(0.18, 0.16));
        float rnd = hash21(cell);
        float bHeight = (rnd > 0.22) ? (4.0 + rnd * 18.0) : 0.5;
        if (bldgMask > 0.5 && p.y < bHeight && p.y > -6.5) {
            vec2 f = abs(fract(p.xz * vec2(0.18, 0.16)) - 0.5);
            if (max(f.x, f.y) < 0.40) {
                hit = true;
                hitP = p;
                hitCell = cell;
                break;
            }
        }
        marchT += clamp(0.45 + marchT * 0.055, 0.45, 2.6);
        if (marchT > 62.0) break;
    }

    if (hit) {
        float rnd = hash21(hitCell);
        vec3 bCol = evalPalette(rnd * 1.4 + hitCell.y * 0.09 + t * 0.05, uPalA, uPalB, uPalC, uPalD);
        float winX = step(0.35, fract(hitP.x * 2.4 + hitP.z * 2.4));
        float winY = step(0.42, fract(hitP.y * 1.8));
        float litWin = step(0.45, hash21(floor(vec2(hitP.x + hitP.z, hitP.y * 1.8))));
        float roofGlow = exp(-abs(hitP.y - (4.0 + rnd * 18.0)) * 2.4);
        vec3 bShade = bCol * (0.14 + winX * winY * litWin * 0.85 + roofGlow * 1.25);
        col = mix(col, bShade, exp(-marchT * 0.032));
    }

    if (rd.y < -0.02) {
        float tFl = (-5.8 - ro.y) / rd.y;
        if (tFl > 0.0 && tFl < 90.0 && (!hit || tFl < marchT)) {
            vec3 fp = ro + vec3(0.0, 0.0, flyZ) + rd * tFl;
            vec2 g = abs(fract(fp.xz * vec2(0.35, 0.25)) - 0.5);
            float line = exp(-min(g.x, g.y) * 26.0);
            float lane = exp(-abs(abs(fp.x) - 2.4) * 5.0);
            vec3 fc = evalPalette(fp.z * 0.02 - t * 0.08, uPalA, uPalB, uPalC, uPalD);
            col += fc * (line * 0.32 + lane * 0.65) * exp(-tFl * 0.028);
        }
    }
    return col;
}

// Theme 11: 3D Boids Neon Flocking (Abyssal Bioluminescent Rays + Predators)
vec3 renderBoidsBackdrop(vec3 ro, vec3 rd, float t) {
    vec3 col = vec3(0.004, 0.008, 0.024);
    float shaft = fbm3(vec3(rd.x * 3.5, rd.z * 3.5, t * 0.14));
    float rayMask = smoothstep(-0.1, 0.65, shaft) * smoothstep(-0.4, 0.75, rd.y);
    col += evalPalette(shaft * 0.4 + t * 0.04, uPalA, uPalB, uPalC, uPalD) * rayMask * 0.22;
    for (int i = 0; i < 3; ++i) {
        float fi = float(i);
        vec3 pred = vec3(sin(t * 1.1 + fi * 2.1) * 11.0, cos(t * 0.85 + fi * 1.7) * 5.5, sin(t * 0.7 - fi * 2.4) * 9.0);
        float tP = max(dot(pred - ro, rd), 0.1);
        float d = length(ro + rd * tP - pred);
        vec3 pc = evalPalette(fi * 0.33 + t * 0.12, uPalA, uPalB, uPalC, uPalD);
        col += pc * exp(-d * d * 0.65) * 0.55;
    }
    return col;
}

// Theme 12: 3D Matrix Digital Rain (5 Parallax Holographic Depth Planes)
vec3 renderMatrixBackdrop(vec3 ro, vec3 rd, float t) {
    vec3 col = vec3(0.003, 0.010, 0.008);
    for (int layer = 0; layer < 5; ++layer) {
        float fl = float(layer);
        float planeZ = 4.0 - fl * 4.5;
        if (abs(rd.z) > 0.05) {
            float tHit = (planeZ - ro.z) / rd.z;
            if (tHit > 0.5 && tHit < 85.0) {
                vec3 p = ro + rd * tHit;
                vec2 uv = p.xy * (0.95 + fl * 0.22);
                float colIdx = floor(uv.x);
                float rnd = hash11(colIdx * 17.3 + fl * 41.1);
                float spd = 3.2 + rnd * 4.5;
                float yScroll = uv.y + t * spd + rnd * 30.0;
                float cellY = floor(yScroll);
                float trailPos = fract(yScroll * 0.065);
                float head = smoothstep(0.92, 1.0, trailPos);
                float tail = pow(trailPos, 3.2) * step(0.15, trailPos);
                vec2 local = fract(vec2(uv.x, yScroll));
                vec2 px = floor(local * 5.0);
                float gSeed = hash21(vec2(colIdx, cellY + floor(t * 4.0) * step(0.7, rnd)));
                float glyphOn = step(0.45, hash21(px + vec2(gSeed * 37.0, fl * 9.0)));
                float border = step(0.14, local.x) * step(local.x, 0.86) * step(0.12, local.y) * step(local.y, 0.88);
                vec3 emerald = mix(vec3(0.04, 0.95, 0.35), vec3(0.10, 0.95, 1.05), rnd * 0.45);
                vec3 pal = evalPalette(colIdx * 0.05 + t * 0.04, uPalA, uPalB, uPalC, uPalD);
                vec3 glyphCol = mix(emerald, pal, 0.25);
                float fade = exp(-fl * 0.24) * exp(-tHit * 0.018);
                col += glyphCol * glyphOn * border * (tail * 0.55 + head * 1.15) * fade;
            }
        }
    }
    return col;
}
)GLSL";

inline const char* kEnvironmentFS_Part3B = R"GLSL(
float synthWaveHeight(float x, float z, float t, float bass, float bandVal) {
    float swell1 = sin(z * 0.34 - t * 2.8 + sin(x * 0.18) * 1.4) * (1.85 + bass * 2.4);
    float swell2 = sin(x * 0.28 + z * 0.22 - t * 2.1) * (1.15 + bandVal * 2.1);
    float crestPhase = 0.5 + 0.5 * sin(z * 0.24 - t * 2.4 + x * 0.08);
    float crest = crestPhase * crestPhase * (2.6 + bass * 3.0);
    float audioPeak = smoothstep(2.0, 14.0, abs(x)) * bandVal * 2.4;
    return -3.8 + swell1 + swell2 + crest + audioPeak;
}

// Theme 13: Audio-Reactive Giant Rolling Tsunami Ocean
vec3 renderSynthwaveBackdrop(vec3 ro, vec3 rd, float t) {
    vec3 col = vec3(0.010, 0.004, 0.032);
    float bass = uAudio.x;

    vec3 sp = floor(rd * 36.0);
    vec3 sr = hash33(sp);
    if (sr.x > 0.93 && rd.y > 0.02) {
        col += vec3(0.45, 0.85, 1.25) * exp(-length(rd - normalize(sp + 0.5)) * 45.0) * 0.72;
    }

    vec3 sunDir = normalize(vec3(0.0, 0.18, -1.0));
    float sunDist = length(rd - sunDir);
    float sunR = 0.24 + 0.038 * bass;
    if (sunDist < sunR) {
        float yNorm = clamp((rd.y - (sunDir.y - sunR)) / (2.0 * sunR), 0.0, 1.0);
        float stripes = (yNorm < 0.56) ? step(0.26, fract(yNorm * 12.0 - t * 0.65)) : 1.0;
        vec3 sunCol = mix(vec3(1.25, 0.08, 0.68), vec3(1.30, 0.84, 0.04), yNorm);
        col += sunCol * stripes * (1.0 + 0.38 * bass);
    }
    col += vec3(1.05, 0.10, 0.72) * exp(-sunDist * 7.2) * (0.30 + 0.24 * bass);

    if (rd.y > -0.02 && rd.y < 0.42) {
        int skyBand = int(clamp(abs(rd.x) * 18.0, 0.0, 15.0));
        float skyAmp = sampleBand(skyBand);
        float oscY = 0.09 + (0.04 + 0.14 * skyAmp) * sin(rd.x * 16.0 - t * 6.5)
                   + 0.04 * cos(rd.x * 32.0 + t * 9.0);
        float oscGlow = exp(-abs(rd.y - oscY) * 65.0);
        vec3 oscCol = mix(vec3(0.00, 1.05, 1.25), vec3(1.15, 0.12, 0.85), skyAmp);
        col += oscCol * oscGlow * (0.45 + 0.75 * skyAmp);
    }

    if (rd.y < 0.18) {
        int waveSteps = int(mix(18.0, 26.0, uQuality));
        float marchT = 1.4;
        bool hitWave = false;
        vec3 hitP = vec3(0.0);
        float hitH = -3.8;
        float hitBand = 0.0;

        for (int i = 0; i < 26; ++i) {
            if (i >= waveSteps) break;
            vec3 wp = ro + rd * marchT;
            int bandIdx = int(clamp(abs(wp.x) * 0.72, 0.0, 15.0));
            float amp = sampleBand(bandIdx);
            float h = synthWaveHeight(wp.x, wp.z - t * 6.0, t, bass, amp);
            float diff = wp.y - h;
            if (diff < 0.14) {
                hitWave = true;
                hitP = wp;
                hitH = h;
                hitBand = amp;
                break;
            }
            marchT += max(0.32, diff * 0.46) + marchT * 0.022;
            if (marchT > 58.0) break;
        }

        if (hitWave) {
            vec3 hp = hitP + vec3(0.0, 0.0, -t * 6.0);
            vec2 grid = abs(fract(hp.xz * vec2(0.45, 0.36)) - 0.5);
            float lineVal = exp(-min(grid.x, grid.y) * 24.0);
            float crestNorm = clamp((hitH + 4.5) / 7.5, 0.0, 1.0);
            float contour = exp(-abs(fract(hitH * 0.85) - 0.5) * 18.0);
            float foam = smoothstep(0.58, 0.95, crestNorm);

            vec3 troughCol = vec3(0.04, 0.28, 1.10);
            vec3 wallCol   = vec3(0.00, 0.98, 1.25);
            vec3 crestCol  = mix(vec3(1.18, 0.10, 0.85), vec3(0.25, 1.25, 1.15), foam * 0.55);
            vec3 waveCol   = mix(troughCol, wallCol, smoothstep(0.10, 0.55, crestNorm));
            waveCol        = mix(waveCol, crestCol, smoothstep(0.52, 0.92, crestNorm));

            float fade = exp(-marchT * 0.024);
            float surfShade = 0.24 + lineVal * 0.90 + contour * 0.45 + foam * 0.55;
            col += waveCol * surfShade * (0.72 + 0.78 * max(hitBand, bass)) * fade;
        }
    }
    return col;
}

// Theme 14: 3D Grand Finale Neon Fireworks
vec3 renderFireworksBackdrop(vec3 ro, vec3 rd, float t) {
    vec3 col = vec3(0.005, 0.007, 0.024);
    if (rd.y > -0.02) {
        vec3 sp = floor(rd * 34.0);
        vec3 sr = hash33(sp);
        if (sr.x > 0.90) {
            float tw = 0.65 + 0.35 * sin(t * 3.5 + sr.z * 20.0);
            col += evalPalette(sr.y, uPalA, uPalB, uPalC, uPalD) * exp(-length(rd - normalize(sp + 0.5)) * 38.0) * 0.78 * tw;
        }
    }

    float tempoMul = (uClearBursts[0].z > 0.1) ? uClearBursts[0].z : 1.0;
    float finaleBoost = uClearBursts[0].w;
    float seedOff = uClearBursts[1].z;
    float ft = t * tempoMul;
    for (int f = 0; f < 12; ++f) {
        float ff = float(f);
        float cyc = 2.1 + hash11(ff * 9.7 + seedOff) * 1.1;
        float lt = mod(ft + ff * 0.43 + seedOff * 1.3, cyc);
        float bid = floor((ft + ff * 0.43 + seedOff * 1.3) / cyc);
        if (lt > 0.42) {
            float bt = (lt - 0.42) / (cyc - 0.42);
            vec3 origin = vec3((hash11(bid * 13.7 + ff + seedOff) - 0.5) * 30.0,
                               0.0 + hash11(bid * 29.1 + ff + seedOff) * 12.5,
                               (hash11(bid * 41.3 + ff + seedOff) - 0.5) * 20.0 - 2.0);
            vec3 bDir = normalize(origin - ro);
            float align = max(0.0, dot(rd, bDir));
            float flashGlow = pow(align, 7.5) * exp(-bt * 4.2);
            vec3 fCol = evalPalette(ff * 0.17 + bid * 0.27 + t * 0.05, uPalA, uPalB, uPalC, uPalD);
            col += fCol * flashGlow * (0.36 + 0.28 * finaleBoost);
        }
    }

    float bldIdx = floor(rd.x * 28.0);
    float bldH = -0.02 + 0.08 * hash11(bldIdx * 3.1);
    float skyline = step(rd.y, bldH) * step(-0.08, rd.y);
    float winLit = step(0.55, hash21(vec2(floor(rd.x * 110.0), floor(rd.y * 140.0))));
    vec3 skyTint = evalPalette(bldIdx * 0.13 + 0.2, uPalA, uPalB, uPalC, uPalD);
    col += skyline * (vec3(0.02, 0.03, 0.07) + skyTint * (0.14 + 0.35 * winLit));

    if (rd.y < -0.03) {
        float tW = (-4.8 - ro.y) / rd.y;
        if (tW > 0.0 && tW < 110.0) {
            vec3 wp = ro + rd * tW;
            float rip = 0.5 + 0.5 * sin(wp.z * 3.2 - t * 2.5 + snoise(vec3(wp.xz * 0.7, t * 1.1)) * 4.5);
            float shimmer = pow(rip, 2.2);
            vec3 wc = evalPalette(wp.x * 0.055 + t * 0.12 + shimmer * 0.22, uPalA, uPalB, uPalC, uPalD);
            col += wc * shimmer * 0.28 * exp(-tW * 0.026);
        }
    }
    return col;
}

vec3 renderSnakeBackdrop(vec3 ro, vec3 rd, float t) {
    return renderTetrisBackdrop(ro, rd, t);
}

// Theme 16: Gargantua Black Hole (Inhale -> Charge -> Quasar Eruption Cycle)
vec3 renderBlackHoleBackdrop(vec3 ro, vec3 rd, float t) {
    float phase = fract(t * 0.105);
    float charge = smoothstep(0.32, 0.55, phase) * (1.0 - smoothstep(0.56, 0.68, phase));
    float eruptT = clamp((phase - 0.55) / 0.42, 0.0, 1.0);
    float eruptPower = smoothstep(0.54, 0.58, phase) * exp(-eruptT * 2.4);

    vec3 p = ro;
    vec3 dir = normalize(rd);
    vec3 diskAccum = vec3(0.0);
    vec3 quasarAccum = vec3(0.0);
    float bhRadius = 1.85 - 0.18 * charge + 0.22 * eruptPower;
    float minR = 100.0;
    bool swallowed = false;

    int bhSteps = int(mix(24.0, 36.0, uQuality));
    for (int i = 0; i < 36; ++i) {
        if (i >= bhSteps) break;
        float r = length(p);
        minR = min(minR, r);
        if (r < bhRadius) {
            swallowed = true;
            break;
        }
        float gravStrength = 3.6 + 1.2 * charge;
        float force = gravStrength / (r * r * r + 0.25);
        dir = normalize(dir - p * force * 0.58);
        float stepSize = clamp(r * 0.16, 0.16, 1.35);
        vec3 nextP = p + dir * stepSize;

        float tiltY = p.y * 0.96 - p.z * 0.26;
        float nextTiltY = nextP.y * 0.96 - nextP.z * 0.26;
        if (tiltY * nextTiltY <= 0.0 || abs(tiltY) < 0.30) {
            float rDisk = length(p.xz);
            if (rDisk > 2.10 && rDisk < 11.8) {
                float ang = atan(p.z, p.x);
                float pullSpeed = 1.8 + 1.6 * charge + 2.2 * eruptPower;
                float swirl = fbm3(vec3(rDisk * 0.78 - t * (0.45 * (1.0 - eruptPower)),
                                        ang * 2.5 - t * (pullSpeed / (0.35 + rDisk * 0.18)), t * 0.22));
                float ringBand = 0.55 + 0.45 * sin(rDisk * 4.2 - t * 3.8 + swirl * 3.8 - eruptT * 14.0);
                float radialFade = smoothstep(2.05, 2.85, rDisk) * smoothstep(11.8, 4.2, rDisk);
                float doppler = 0.75 + 0.52 * clamp(dot(normalize(vec3(-p.z, 0.0, p.x)), -rd), -1.0, 1.0);
                vec3 dCol = evalPalette(rDisk * 0.09 + swirl * 0.25 - t * 0.07 + eruptPower * 0.35,
                                        vec3(1.00, 0.85, 0.14), vec3(1.00, 0.34, 0.04),
                                        vec3(0.95, 0.08, 0.30), vec3(0.55, 0.12, 1.00));
                float surge = 1.0 + charge * 0.65 + eruptPower * 1.15;
                float weight = (tiltY * nextTiltY <= 0.0) ? 0.68 : 0.15;
                diskAccum += dCol * radialFade * ringBand * doppler * weight * surge;
            }
        }

        if (eruptPower > 0.02) {
            float shockR = 2.4 + eruptT * 21.0;
            float distS = abs(r - shockR);
            if (distS < 1.8) {
                float shockNoise = 0.5 + 0.5 * fastNoise3(normalize(p) * 3.5 + t * 0.8);
                float shell = exp(-distS * distS * 1.8) * shockNoise;
                vec3 sCol = evalPalette(shockNoise * 0.6 + eruptT * 0.5,
                                        vec3(0.00, 0.95, 1.00), vec3(0.75, 0.14, 1.00),
                                        vec3(1.00, 0.22, 0.55), vec3(1.00, 0.80, 0.14));
                quasarAccum += sCol * shell * eruptPower * 0.42;
            }
        }

        p = nextP;
        if (r > 38.0 && dot(p, dir) > 0.0) break;
    }

    float photonRing = exp(-abs(minR - (bhRadius + 0.22)) * 6.5) * (0.45 + 1.15 * charge + 1.45 * eruptPower);
    vec3 ringCol = mix(vec3(1.00, 0.76, 0.18), vec3(0.25, 0.95, 1.35), eruptPower * 0.55);
    quasarAccum += ringCol * photonRing * 0.65;

    vec3 jetAxis = normalize(vec3(0.0, 0.96, 0.26));
    float jetAlign = abs(dot(normalize(rd), jetAxis));
    float jetBeam = pow(jetAlign, mix(28.0, 8.0, eruptPower)) * (0.15 + 1.65 * eruptPower);
    vec3 jetCol = mix(vec3(0.05, 0.88, 1.30), vec3(0.82, 0.16, 1.25), fract(t * 0.4));
    quasarAccum += jetCol * jetBeam * (swallowed ? 0.25 : 0.75);

    vec3 bg = vec3(0.0);
    if (!swallowed) {
        vec3 starDir = dir;
        starDir.xz = rot2(-t * 0.05) * starDir.xz;
        vec3 sp = floor(starDir * 34.0);
        vec3 sr = hash33(sp);
        if (sr.x > 0.88) {
            float b = exp(-length(starDir - normalize(sp + 0.5 + (sr - 0.5) * 0.35)) * 26.0);
            bg += mix(vec3(0.45, 0.85, 1.35), vec3(1.30, 0.82, 0.35), sr.y) * b * 1.10;
        }
        float neb = fbm3(dir * 3.0 + vec3(t * 0.04, -t * 0.03, t * 0.05));
        bg += evalPalette(neb * 0.65 + 0.2, uPalA, uPalB, uPalC, uPalD) * smoothstep(-0.05, 0.75, neb) * (0.34 + 0.30 * eruptPower);
    }
    return bg + clamp(diskAccum + quasarAccum, vec3(0.0), vec3(3.4));
}

// Theme 17: Cyber Neon Aquarium (Night Abyssal Mode default OR Day Sunlit Caustics)
vec3 renderAquariumBackdrop(vec3 ro, vec3 rd, float t) {
    if (uEnvFlag > 0.5) {
        vec3 col = vec3(0.002, 0.003, 0.008);
        if (rd.y < -0.02) {
            float tBot = (-8.35 - ro.y) / rd.y;
            if (tBot > 0.0 && tBot < 240.0) {
                vec3 bp = ro + rd * tBot;
                float dune = 0.45 * sin(bp.x * 0.22 + bp.z * 0.15) + 0.25 * cos(bp.z * 0.34 - bp.x * 0.11);
                float n1 = fastNoise3(vec3(bp.xz * 0.42 + vec2(t * 0.22, -t * 0.15), t * 0.32));
                float n2 = fastNoise3(vec3(bp.xz * 0.78 - vec2(t * 0.18, t * 0.24), t * 0.42));
                float causticNet = exp(-abs(n1 + n2 * 0.55) * 11.5);
                vec3 sandDark = vec3(0.004, 0.006, 0.012) * (0.7 + 0.3 * dune);
                vec3 caustWisp = vec3(0.01, 0.14, 0.20) * causticNet * 0.22;
                float fade = exp(-tBot * 0.011);
                col = mix(col, (sandDark + caustWisp) * fade, 0.85 * fade);
            }
        }
        return col;
    }

    float vert = clamp(rd.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 deepCol = vec3(0.004, 0.025, 0.12);
    vec3 midCol  = vec3(0.008, 0.14, 0.42);
    vec3 topCol  = vec3(0.02, 0.58, 0.85);
    vec3 col = mix(deepCol, midCol, smoothstep(0.05, 0.58, vert));
    col = mix(col, topCol, smoothstep(0.62, 0.98, vert));

    if (rd.y > -0.35) {
        float beamUV = rd.x * 1.4 + rd.y * 0.42 + rd.z * 0.35;
        float r1 = pow(max(0.0, 0.5 + 0.5 * sin(beamUV * 5.2 + t * 0.65 + snoise(vec3(beamUV * 2.0, t * 0.25, 1.0)))), 5.0);
        float r2 = pow(max(0.0, 0.5 + 0.5 * cos(beamUV * 9.5 - t * 0.85)), 7.0);
        float heightFade = smoothstep(-0.35, 0.72, rd.y);
        vec3 rayCol = evalPalette(rd.x * 0.15 + t * 0.03,
                                  vec3(0.00, 0.95, 1.00), vec3(0.08, 0.46, 1.00),
                                  vec3(0.10, 1.00, 0.72), vec3(0.58, 0.16, 1.00));
        col += rayCol * (r1 * 0.24 + r2 * 0.14) * heightFade;
    }

    if (rd.y > 0.05) {
        float tSurf = (13.8 - ro.y) / rd.y;
        if (tSurf > 0.0 && tSurf < 220.0) {
            vec3 sp = ro + rd * tSurf;
            float n = fbm3(vec3(sp.xz * 0.28, t * 0.55));
            float caust = pow(clamp(1.0 - abs(n) * 3.8, 0.0, 1.0), 3.0);
            col += vec3(0.18, 0.95, 1.25) * caust * 0.42 * exp(-tSurf * 0.010);
        }
    }

    if (rd.y < -0.02) {
        float tBot = (-8.35 - ro.y) / rd.y;
        if (tBot > 0.0 && tBot < 240.0) {
            vec3 bp = ro + rd * tBot;
            float dune = 0.45 * sin(bp.x * 0.22 + bp.z * 0.15) + 0.25 * cos(bp.z * 0.34 - bp.x * 0.11);
            float n1 = fastNoise3(vec3(bp.xz * 0.42 + vec2(t * 0.22, -t * 0.15), t * 0.32));
            float n2 = fastNoise3(vec3(bp.xz * 0.78 - vec2(t * 0.18, t * 0.24), t * 0.42));
            float causticNet = exp(-abs(n1 + n2 * 0.55) * 9.5);
            vec3 sandBase = vec3(0.02, 0.12, 0.32) * (0.7 + 0.3 * dune);
            vec3 caustCol = vec3(0.06, 1.05, 1.28) * causticNet * 0.95;
            float fade = exp(-tBot * 0.010);
            col = mix(col, col * 0.35 + (sandBase + caustCol) * fade, 0.85 * fade);
        }
    }
    return col;
}
)GLSL";

inline const char* kParticleCS_Part4A = R"GLSL(
float sampleBandCS(int idx) {
    int vecIdx = idx >> 2;
    int comp = idx & 3;
    vec4 v = (vecIdx == 0) ? uAudioBands[0] : ((vecIdx == 1) ? uAudioBands[1] : ((vecIdx == 2) ? uAudioBands[2] : uAudioBands[3]));
    if (comp == 0) return v.x;
    if (comp == 1) return v.y;
    if (comp == 2) return v.z;
    return v.w;
}

void computeCyberCity(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    if (role < 0.55) {
        float laneIdx = floor(extra.z * 8.0);
        float laneX = (laneIdx - 3.5) * 1.15;
        float laneY = -4.2 + mod(laneIdx, 3.0) * 3.4;
        float dirZ = (mod(laneIdx, 2.0) < 0.5) ? 1.0 : -1.0;
        pos.x = mix(pos.x, laneX + sin(t * 1.5 + rnd * 6.0) * 0.18, clamp(uDt * 8.0, 0.0, 1.0));
        pos.y = mix(pos.y, laneY, clamp(uDt * 8.0, 0.0, 1.0));
        vel = vec3(0.0, 0.0, dirZ * (18.0 + rnd * 14.0));
        pos.z += vel.z * uDt;
        if (pos.z > 28.0) pos.z = -28.0;
        if (pos.z < -28.0) pos.z = 28.0;
        energy = 0.85 + 0.35 * sin(pos.z * 0.4 + t * 5.0);
    } else {
        vel = vec3(-1.8, -14.0 - rnd * 8.0, 4.0);
        pos += vel * uDt;
        if (pos.y < -6.5 || abs(pos.x) > 24.0 || abs(pos.z) > 28.0) {
            pos = vec3((extra.x - 0.5) * 42.0, 14.0 + rnd * 6.0, (extra.y - 0.5) * 48.0);
        }
        energy = 0.55 + 0.35 * rnd;
    }
}

void computeBoids(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float flockId = floor(extra.z * 5.0);
    float fAng = t * (0.65 + 0.12 * flockId) + flockId * 1.256;
    vec3 flockCenter = vec3(cos(fAng) * 9.5, sin(fAng * 1.4) * 5.2, sin(fAng * 0.85) * 8.5);
    vec3 flockFwd = normalize(vec3(-sin(fAng) * 9.5, cos(fAng * 1.4) * 5.2 * 1.4, cos(fAng * 0.85) * 8.5 * 0.85) + vec3(1e-5));
    vec3 target = flockCenter + (hash31(seedData.w * 71.0) - 0.5) * 4.8;
    vec3 steer = (target - pos) * 2.8 + flockFwd * 6.5 + curlNoise(pos * 0.25 + t * 0.3) * 2.5;
    float fleeBoost = 0.0;
    for (int i = 0; i < 3; ++i) {
        float fi = float(i);
        vec3 pred = vec3(sin(t * 1.1 + fi * 2.1) * 11.0, cos(t * 0.85 + fi * 1.7) * 5.5, sin(t * 0.7 - fi * 2.4) * 9.0);
        vec3 away = pos - pred;
        float d2 = dot(away, away) + 0.8;
        if (d2 < 24.0) {
            steer += normalize(away + vec3(1e-5)) * (55.0 / d2);
            fleeBoost += 0.5;
        }
    }
    vel = mix(vel, steer, clamp(uDt * 4.5, 0.0, 1.0));
    pos += vel * uDt;
    energy = 0.58 + 0.35 * clamp(fleeBoost, 0.0, 1.0);
}

void computeMatrix(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float rnd = seedData.w;
    float colX = (floor(extra.x * 48.0) - 24.0) * 0.85;
    float colZ = (floor(extra.y * 28.0) - 14.0) * 1.1;
    float fallSpd = 6.5 + hash11(floor(extra.x * 48.0) + floor(extra.y * 28.0) * 7.0) * 9.5;
    pos.x = mix(pos.x, colX, clamp(uDt * 12.0, 0.0, 1.0));
    pos.z = mix(pos.z, colZ, clamp(uDt * 12.0, 0.0, 1.0));
    vel = vec3(0.0, -fallSpd, 0.0);
    pos.y += vel.y * uDt;
    if (pos.y < -14.0 || pos.y > 14.0) pos.y = 13.5 - rnd * 2.5;
    energy = (fract(pos.y * 0.25 + rnd * 5.0) > 0.86) ? 1.25 : 0.62;
}
)GLSL";

inline const char* kParticleCS_Part4B = R"GLSL(
void computeSynthwave(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float bass = uAudio.x;
    float role = seedData.z;
    float rnd = seedData.w;

    if (role < 0.70) {
        float wx = (extra.x - 0.5) * 44.0;
        float wz = -26.0 + extra.y * 40.0;
        float scrollZ = wz - t * 6.0;
        int wBand = int(clamp(abs(wx) * 0.72, 0.0, 15.0));
        float wAmp = sampleBandCS(wBand);
        float swell1 = sin(scrollZ * 0.34 - t * 2.8 + sin(wx * 0.18) * 1.4) * (1.85 + bass * 2.4);
        float swell2 = sin(wx * 0.28 + scrollZ * 0.22 - t * 2.1) * (1.15 + wAmp * 2.1);
        float crestPhase = 0.5 + 0.5 * sin(scrollZ * 0.24 - t * 2.4 + wx * 0.08);
        float crest = crestPhase * crestPhase * (2.6 + bass * 3.0);
        float wy = -3.8 + swell1 + swell2 + crest + smoothstep(2.0, 14.0, abs(wx)) * wAmp * 2.4;

        float foam = smoothstep(0.3, 3.2, wy);
        float curlFwd = foam * (1.2 + rnd * 1.4);
        vec3 tgt = vec3(wx + sin(t * 2.0 + rnd * 6.0) * foam * 0.7, wy + foam * rnd * 1.1, wz + curlFwd);
        vel = (tgt - pos) * 12.0;
        pos = mix(pos, tgt, clamp(uDt * 14.0, 0.0, 1.0));
        energy = 0.62 + 0.55 * wAmp + 0.65 * foam;
    } else if (role < 0.90) {
        float ribbon = floor(rnd * 3.0);
        float rx = (extra.x - 0.5) * 42.0;
        int rBand = int(clamp(abs(rx) * 0.72, 0.0, 15.0));
        float rAmp = sampleBandCS(rBand);
        float ry = 2.8 + ribbon * 2.2 + (0.8 + rAmp * 2.8) * sin(rx * 0.35 - t * 5.2 + ribbon * 1.8)
                 + 0.45 * cos(rx * 0.8 + t * 8.0);
        float rz = -14.0 - ribbon * 3.5;
        vec3 tgt = vec3(rx, ry, rz);
        vel = (tgt - pos) * 14.0;
        pos = mix(pos, tgt, clamp(uDt * 15.0, 0.0, 1.0));
        energy = 0.85 + 0.65 * rAmp;
    } else {
        vel = vec3(sin(t * 2.5 + extra.x * 8.0) * 3.0, 1.5 + bass * 5.5, 18.0 + bass * 14.0);
        pos += vel * uDt;
        if (pos.z > 16.0 || pos.y > 12.0) {
            pos = vec3((extra.x - 0.5) * 38.0, -1.5 + rnd * 3.5, -24.0 + extra.y * 8.0);
        }
        energy = 0.75 + 0.7 * bass;
    }
}

void computeSnakeParticles(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    computeTetrisParticles(id, pos, vel, energy, seedData, extra);
}

void computeBlackHole(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;

    float phase = fract(t * 0.105);
    float inhaleWeight = 1.0 - smoothstep(0.42, 0.56, phase);
    float charge = smoothstep(0.32, 0.55, phase) * (1.0 - smoothstep(0.56, 0.68, phase));
    float eruptT = clamp((phase - 0.55) / 0.42, 0.0, 1.0);
    float eruptPower = smoothstep(0.54, 0.58, phase) * exp(-eruptT * 2.4);

    if (role < 0.34) {
        float r = length(pos);
        vec3 dir = normalize(pos + vec3(1e-5));
        vec3 tangent = normalize(cross(vec3(0.0, 1.0, 0.26), dir) + vec3(1e-5));
        vec3 curl = curlNoise(pos * 0.22 + vec3(t * 0.25, -t * 0.18, t * 0.2));
        float radialAccel = mix(-12.0 * (1.0 + 0.8 * charge), 26.0 * eruptPower, smoothstep(0.50, 0.58, phase));
        vec3 tgtVel = dir * radialAccel + tangent * (6.5 + 7.5 * charge) + curl * 4.5;
        vel = mix(vel, tgtVel, clamp(uDt * 4.5, 0.0, 1.0));
        pos += vel * uDt;
        if (r < 2.1 || r > 29.0) {
            float arm = floor(extra.z * 4.0) * (TAU * 0.25) + rnd * 0.65 + t * 0.25;
            float spawnR = (r < 2.1) ? (18.0 + extra.y * 10.0) : (7.0 + extra.y * 15.0);
            pos = vec3(cos(arm) * spawnR, (extra.x - 0.5) * 9.0, sin(arm) * spawnR);
            vel = vec3(-cos(arm) * 6.0, 0.0, -sin(arm) * 6.0);
        }
        energy = 0.65 + 0.75 * exp(-r * 0.12) + 0.55 * charge + 0.65 * eruptPower;
    } else if (role < 0.62) {
        float diskScale = 1.0 - 0.22 * charge + 0.45 * eruptPower;
        float r = (2.2 + pow(extra.y, 1.08) * 14.5) * diskScale;
        float angSpd = (6.8 + 4.5 * charge + 3.5 * eruptPower) / (0.55 + pow(r, 0.82));
        float theta = extra.x * TAU + t * angSpd;
        float h = (rnd - 0.5) * (0.45 + r * 0.04 + eruptPower * 1.4);
        vec3 diskP = vec3(cos(theta) * r, h, sin(theta) * r);
        vec3 diskV = vec3(-sin(theta), 0.0, cos(theta)) * (angSpd * r);
        diskP.yz = rot2(0.26) * diskP.yz;
        diskV.yz = rot2(0.26) * diskV.yz;
        pos = mix(pos, diskP, clamp(uDt * 11.0, 0.0, 1.0));
        vel = diskV;
        energy = 0.75 + 0.70 * exp(-r * 0.16) + 0.65 * charge + 0.75 * eruptPower;
    } else if (role < 0.84) {
        float signY = (rnd > 0.5) ? 1.0 : -1.0;
        float jetReach = mix(9.0, 28.0, eruptPower);
        float jetSpd = mix(6.0, 26.0, eruptPower);
        float jetH = mod(extra.x * jetReach + t * (jetSpd + rnd * 5.0), jetReach);
        float coneR = (0.28 + jetH * (0.08 + 0.10 * eruptPower));
        float a = extra.x * TAU * 6.0 + t * (7.0 + 8.0 * eruptPower);
        vec3 jetP = vec3(cos(a) * coneR, signY * (1.85 + jetH), sin(a) * coneR);
        vec3 jetV = vec3(-sin(a) * 4.5, signY * (12.0 + 22.0 * eruptPower), cos(a) * 4.5);
        jetP.yz = rot2(0.26) * jetP.yz;
        jetV.yz = rot2(0.26) * jetV.yz;
        pos = mix(pos, jetP, clamp(uDt * 14.0, 0.0, 1.0));
        vel = jetV;
        energy = (0.75 + 1.15 * eruptPower + 0.45 * charge) * (1.0 - jetH / (jetReach + 2.0));
    } else {
        if (phase > 0.54 && phase < 0.57) {
            vec3 burstDir = normalize(hash31(seedData.w * 113.0 + floor(t * 0.105)) - 0.5);
            pos = burstDir * (2.5 + rnd * 2.5);
            vel = burstDir * (16.0 + extra.y * 18.0) + curlNoise(pos * 0.4) * 5.0;
        } else {
            vec3 toCenter = normalize(-pos + vec3(1e-5));
            vec3 pull = toCenter * (14.0 * inhaleWeight + 4.0);
            vel = vel * 0.968 + (pull + curlNoise(pos * 0.25 + t * 0.3) * 4.5) * uDt;
            pos += vel * uDt;
        }
        energy = 0.72 + 1.15 * eruptPower + 0.45 * inhaleWeight;
    }
}

void computeAquariumParticles(uint id, inout vec3 pos, inout vec3 vel, inout float energy, vec4 seedData, vec4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;

    int slice = int(id & 3u);
    vec4 bite = uClearBursts[slice];
    if (bite.w < 0.08 && role < 0.45) {
        vec3 bDir = normalize(hash31(rnd * 83.0 + t) - 0.5);
        pos = bite.xyz + bDir * 0.25;
        vel = bDir * (5.5 + 11.5 * extra.y) + vec3(0.0, 2.2, 0.0);
        energy = 2.0;
        return;
    }

    if (role < 0.55) {
        vec3 c = curlNoise(pos * 0.24 + vec3(t * 0.12, -t * 0.08, t * 0.10));
        vel = mix(vel, c * 2.2 + vec3(cos(t * 0.4 + rnd * 6.0) * 0.6, 0.25 * sin(t + rnd * 8.0), 0.0), clamp(uDt * 3.5, 0.0, 1.0));
        pos += vel * uDt;
        if (abs(pos.x) > 46.0 || abs(pos.y) > 13.5 || pos.z < -28.0 || pos.z > 18.0) {
            pos = vec3((extra.x - 0.5) * 86.0, (extra.y - 0.5) * 20.0 + 1.5, -26.0 + rnd * 42.0);
        }
        energy = 0.55 + 0.38 * sin(t * 2.8 + rnd * 15.0);
    } else if (role < 0.85) {
        vel = vec3(sin(t * 3.0 + rnd * 20.0) * 0.6, 2.4 + rnd * 2.6, cos(t * 2.4 + rnd * 15.0) * 0.4);
        pos += vel * uDt;
        if (pos.y > 13.5 || abs(pos.x) > 46.0) {
            float vent = (floor(extra.z * 6.0) - 2.5) * 14.5 + (extra.x - 0.5) * 4.5;
            pos = vec3(vent, -8.2 + rnd * 0.6, -24.0 + extra.y * 38.0);
        }
        energy = 0.72 + 0.32 * rnd;
    } else {
        float cx = (extra.x - 0.5) * 84.0 + sin(t * 0.8 + extra.y * 6.0) * 2.0;
        float cy = 10.6 + sin(t * 1.6 + rnd * 10.0) * 0.8;
        float cz = -24.0 + extra.y * 38.0;
        vel = (vec3(cx, cy, cz) - pos) * 3.5;
        pos += vel * uDt;
        energy = 0.70 + 0.45 * sin(t * 4.0 + rnd * 18.0);
    }
}
)GLSL";

inline const char* kParticleCS_Fireworks = R"GLSL(
void computeFireworks(uint id, inout vec3 pos, inout vec3 vel, inout float energy,
                      vec4 seedData, vec4 extra, inout float fwTag, inout float fwAux) {
    float shellCount  = (uClearBursts[0].x > 1.0) ? uClearBursts[0].x : 44.0;
    int   styleMode   = int(uClearBursts[0].y + 0.5);
    float tempoMul    = (uClearBursts[0].z > 0.1) ? uClearBursts[0].z : 1.0;
    float finaleBoost = uClearBursts[0].w;
    float sparkleMul  = (uClearBursts[1].x > 0.1) ? uClearBursts[1].x : 1.0;
    int   colorMode   = int(uClearBursts[1].y + 0.5);
    float seedOff     = uClearBursts[1].z;

    float t = uTime * tempoMul;
    float fwIdx = floor(extra.z * shellCount);
    float cycleTime = 2.15 + hash11(fwIdx * 5.3 + seedOff) * 1.15;
    float timeShift = fwIdx * 0.41 + seedOff * 1.3;
    float localT = mod(t + timeShift, cycleTime);
    float burstId = floor((t + timeShift) / cycleTime);
    vec3 launchOrigin = vec3(
        (hash11(burstId * 13.7 + fwIdx + seedOff) - 0.5) * 32.0,
        -0.5 + hash11(burstId * 29.1 + fwIdx + seedOff) * 13.5,
        (hash11(burstId * 41.3 + fwIdx + seedOff) - 0.5) * 22.0 - 2.0
    );
    float launchDur = 0.42;

    int hIdx = int(fwIdx) + int(burstId) * 5 + int(seedOff * 7.0);
    int morph = 0;
    if (styleMode == 1) {
        int m4 = int(fwIdx) & 3;
        morph = (m4 < 3) ? 4 : (((int(burstId) & 1) == 0) ? 5 : 6);
    } else if (styleMode == 2) {
        int m4 = int(fwIdx) & 3;
        morph = (m4 < 3) ? 5 : (((int(burstId) & 1) == 0) ? 6 : 1);
    } else if (styleMode == 3) {
        int m4 = int(fwIdx) & 3;
        morph = (m4 < 3) ? 6 : (((int(burstId) & 1) == 0) ? 5 : 11);
    } else if (styleMode == 4) {
        int m3 = ((hIdx % 3) + 3) % 3;
        morph = (m3 == 0) ? 0 : ((m3 == 1) ? 1 : 8);
    } else if (styleMode == 5) {
        int m3 = ((hIdx % 3) + 3) % 3;
        morph = (m3 == 0) ? 3 : ((m3 == 1) ? 10 : 2);
    } else if (styleMode == 6) {
        int m3 = ((hIdx % 3) + 3) % 3;
        morph = (m3 == 0) ? 7 : ((m3 == 1) ? 9 : 11);
    } else {
        morph = ((hIdx % 12) + 12) % 12;
    }

    float yawW = hash11(burstId * 17.3 + fwIdx + seedOff) * TAU;
    float pitchW = (hash11(burstId * 23.1 + fwIdx + seedOff) - 0.5) * 1.15;
    vec3 wAxis = normalize(vec3(sin(yawW) * sin(pitchW), cos(pitchW), cos(yawW) * sin(pitchW)) + vec3(0.0, 1e-4, 0.0));
    vec3 wU = normalize(cross(wAxis, (abs(wAxis.y) > 0.9) ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0)));
    vec3 wV = cross(wAxis, wU);

    float sparkleFlash = 0.0;

    if (localT < launchDur) {
        float u = localT / launchDur;
        vec3 rPos = vec3(launchOrigin.x, mix(-7.0, launchOrigin.y, 1.0 - (1.0 - u) * (1.0 - u)), launchOrigin.z);
        pos = rPos + (hash31(seedData.w * 31.0 + t) - 0.5) * 0.35;
        vel = vec3(0.0, 14.0 * (1.0 - u), 0.0);
        energy = 1.15 + finaleBoost * 0.45;
        sparkleFlash = 0.25 * sparkleMul;
    } else {
        float bt = localT - launchDur;
        if (bt < uDt * 1.8) {
            vec3 dir = normalize(hash31(seedData.w * 97.0 + burstId + seedOff) - 0.5);
            float spd = 8.2 + extra.y * 7.8;
            if (morph == 0) {
                spd = (extra.y < 0.42) ? (5.0 + extra.y * 6.5) : (9.6 + extra.y * 7.0);
            } else if (morph == 1) {
                spd = 6.8 + extra.y * 6.2;
            } else if (morph == 2) {
                if (extra.y < 0.30) {
                    spd = 4.6 + extra.y * 8.2;
                } else {
                    float a = extra.x * TAU;
                    dir = vec3(cos(a), sin(a) * 0.35, sin(a));
                    if (extra.y > 0.65) dir = vec3(cos(a) * 0.45, sin(a), sin(a) * 0.85);
                    dir = normalize(dir);
                    spd = 10.2 + hash11(burstId * 3.7) * 2.8;
                }
            } else if (morph == 3) {
                float a = extra.x * TAU;
                float sA = sin(a);
                float hx = 16.0 * (sA * sA * sA);
                float hy = 13.0 * cos(a) - 5.0 * cos(2.0 * a) - 2.0 * cos(3.0 * a) - cos(4.0 * a);
                vec3 hDir = vec3(hx, hy, (seedData.w - 0.5) * 4.0) * 0.068;
                hDir.xz = rot2(yawW * 0.4) * hDir.xz;
                dir = hDir;
                spd = 7.8 + extra.y * 2.0;
            } else if (morph == 4) {
                float arm = floor(extra.x * 6.0);
                float a = arm * (TAU / 6.0) + extra.y * 0.45;
                vec3 rad = wU * cos(a) + wV * sin(a);
                vec3 tanDir = cross(wAxis, rad);
                dir = normalize(rad * 0.55 + tanDir * 1.15 + wAxis * ((seedData.w - 0.5) * 0.14));
                spd = 7.5 + extra.y * 6.5;
            } else if (morph == 5) {
                float a = extra.x * TAU;
                float c4 = abs(cos(4.0 * a));
                if (extra.y < 0.28) {
                    dir = normalize(hash31(seedData.w * 71.0 + burstId) - 0.5);
                    spd = 3.5 + extra.y * 9.0;
                } else {
                    float rPet = 0.42 + 0.72 * pow(c4, 1.5);
                    vec3 pVec = (wU * cos(a) + wV * sin(a)) * rPet + wAxis * (0.28 * rPet + (seedData.w - 0.5) * 0.15);
                    dir = normalize(pVec);
                    spd = 8.0 + rPet * 4.8;
                }
            } else if (morph == 6) {
                if (extra.y < 0.40) {
                    float a = extra.x * TAU;
                    float starMod = 0.46 + 0.78 * pow(abs(cos(2.5 * a)), 2.0);
                    vec3 starV = (wU * cos(a) + wV * sin(a)) * starMod + wAxis * ((seedData.w - 0.5) * 0.28);
                    dir = starV;
                    spd = 8.6 + extra.y * 3.8;
                } else {
                    spd = 7.5 + extra.y * 9.0;
                }
            } else if (morph == 7) {
                spd = 8.8 + extra.y * 4.8;
            } else if (morph == 8) {
                float branch = floor(extra.x * 9.0);
                float bAng = branch * (TAU / 9.0) + burstId * 1.7;
                float pitch = 0.35 + 0.55 * hash11(branch * 5.7 + burstId);
                dir = normalize(vec3(cos(bAng) * cos(pitch), sin(pitch), sin(bAng) * cos(pitch))
                                + (hash31(seedData.w * 61.0 + t) - 0.5) * 0.16);
                spd = 7.8 + extra.y * 8.8;
            } else if (morph == 9) {
                float strand = (extra.x < 0.5) ? 0.0 : PI;
                float hPhase = extra.y * TAU * 2.5 + strand;
                vec3 hx = (wU * cos(hPhase) + wV * sin(hPhase)) * 0.65 + wAxis * ((extra.y - 0.5) * 1.35);
                dir = normalize(hx);
                spd = 8.2 + extra.y * 5.5;
            } else if (morph == 10) {
                float a = extra.x * TAU;
                float sB = sin(a * 0.083333);
                float rB = exp(cos(a)) - 2.0 * cos(4.0 * a) + (sB * sB * sB * sB * sB);
                vec3 bVec = wU * (sin(a) * rB * 0.34) + wV * (cos(a) * rB * 0.34) + wAxis * ((seedData.w - 0.5) * 0.22);
                dir = bVec;
                spd = 5.4 + extra.y * 1.4;
            } else {
                if (extra.y < 0.35) {
                    spd = 4.2 + extra.y * 8.0;
                } else {
                    float a = extra.x * TAU;
                    float ringP = (seedData.w - 0.5) * 0.55;
                    dir = normalize(wU * cos(a) + wV * sin(a) + wAxis * ringP);
                    spd = 10.6 + seedData.w * 3.6;
                }
            }
            pos = launchOrigin;
            vel = dir * spd;
        } else {
            if (morph == 4) {
                float emitTime = extra.y * 1.30;
                if (bt > emitTime && bt < emitTime + uDt * 1.8) {
                    float arm = floor(extra.x * 6.0);
                    float hubAng = bt * 9.5 + arm * (TAU / 6.0);
                    vec3 rad = wU * cos(hubAng) + wV * sin(hubAng);
                    vec3 tanDir = cross(wAxis, rad);
                    pos = launchOrigin + rad * 0.45;
                    vel = normalize(rad * 0.45 + tanDir * 1.25 + wAxis * ((seedData.w - 0.5) * 0.12)) * (9.5 + seedData.w * 4.5);
                } else {
                    vec3 swirl = cross(wAxis, normalize(vel + vec3(1e-5)));
                    vel += swirl * (16.5 * uDt);
                }
            }
            if (morph == 5 && bt > 0.42 && bt < 0.42 + uDt * 1.8 && extra.y >= 0.28) {
                vec3 bloomSpread = normalize(vel + vec3(1e-5));
                vec3 sidePert = normalize(hash31(seedData.w * 113.0 + burstId) - 0.5);
                vel = bloomSpread * 5.8 + sidePert * 4.2 + wAxis * 1.6;
            }
            if (morph == 7 && bt > 0.40 && bt < 0.40 + uDt * 2.0) {
                vec3 subDir = normalize(hash31(seedData.w * 149.0 + floor(t * 20.0)) - 0.5);
                vel = vel * 0.35 + subDir * (6.8 + extra.y * 5.2);
            }
            if (morph == 9) {
                vec3 tw = cross(wAxis, normalize(vel + vec3(1e-5)));
                vel += tw * (11.0 * uDt);
            }

            float drag = (morph == 6) ? 0.932 : ((morph == 1 || morph == 8 || morph == 11) ? 0.952 : 0.968);
            float grav = (morph == 6) ? -1.4 : ((morph == 1 || morph == 11) ? -5.8 : -4.2);
            vel = vel * drag + vec3(0.0, grav, 0.0) * uDt;
            pos += vel * uDt;
        }

        float lifeNorm = clamp(1.0 - bt / (cycleTime - launchDur), 0.0, 1.0);
        float twWave = sin(t * (14.0 + seedData.w * 18.0) + seedData.w * 60.0 + bt * 5.0);
        if (morph == 6) {
            sparkleFlash = (0.35 + 0.65 * pow(max(0.0, twWave), 3.0)) * sparkleMul;
        } else if (morph == 5 || morph == 11) {
            sparkleFlash = (0.20 + 0.55 * pow(max(0.0, twWave), 4.0)) * sparkleMul * lifeNorm;
        } else {
            sparkleFlash = 0.25 * pow(max(0.0, twWave), 5.0) * sparkleMul * lifeNorm;
        }
        float strobe = ((morph == 6 || morph == 7) && bt > 0.36)
                     ? (0.45 + 0.85 * pow(max(0.0, twWave), 2.0) * min(sparkleMul, 1.35))
                     : 1.0;
        energy = (0.52 + 1.15 * lifeNorm + finaleBoost * 0.35 + sparkleFlash * 0.45) * strobe;
    }

    float shellHue = fract(fwIdx * 0.173 + burstId * 0.317 + seedOff * 0.11);
    fwTag = float(morph) + clamp(shellHue, 0.0, 0.99);
    fwAux = float(colorMode) + clamp(sparkleFlash, 0.0, 0.94);
}
)GLSL";

} // namespace shaders
