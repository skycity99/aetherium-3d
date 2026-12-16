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

float3 evalTimeClock(float2 p, float speedScale, float seed, float t) {
    float r = length(p);
    float ang = atan2(p.y, p.x);
    float rim = exp(-abs(r - 0.84) * 32.0) + 0.50 * exp(-abs(r - 0.72) * 36.0);
    float faceGlow = smoothstep(0.84, 0.0, r) * 0.09;
    float tickAng = glmod(ang + PI, TAU / 12.0) - TAU / 24.0;
    float tick = exp(-abs(tickAng) * 58.0) * smoothstep(0.56, 0.62, r) * smoothstep(0.76, 0.70, r);
    float minAng = t * speedScale * (2.6 + seed * 1.7) + seed * 6.28;
    float hrAng  = t * speedScale * (0.45 + seed * 0.3) + seed * 3.14;
    float2 dMin = float2(cos(minAng), sin(minAng));
    float2 dHr  = float2(cos(hrAng), sin(hrAng));
    float projMin = clamp(dot(p, dMin), 0.0, 0.62);
    float distMin = length(p - dMin * projMin);
    float handMin = exp(-distMin * 46.0);
    float projHr = clamp(dot(p, dHr), 0.0, 0.40);
    float distHr = length(p - dHr * projHr);
    float handHr = exp(-distHr * 36.0);
    float centerHub = exp(-r * 22.0);
    float3 rimCol = evalPalette(seed * 1.3 + t * 0.12, uPalA, uPalB, uPalC, uPalD);
    float3 handCol = evalPalette(seed * 1.3 + 0.25 + t * 0.12, uPalA, uPalB, uPalC, uPalD) * 1.15;
    return rimCol * (rim * 0.78 + faceGlow + tick * 0.72) + handCol * (handMin * 0.85 + handHr * 0.85 + centerHub * 0.75);
}

float3 renderTimeMachine(float3 ro, float3 rd, float t) {
    float camZ = t * (9.5 + 3.0 * uParamsA.w);
    float2 camCenter = tunnelPath(camZ, t, uParamsA);
    float3 col = float3(0.005, 0.004, 0.018);
    float3 accumGlow = float3(0.0, 0.0, 0.0);
    float hitT = -1.0;
    float3 hitPos = float3(0.0, 0.0, 0.0);

    float marchT = 0.4;
    int maxSteps = int(lerp(18.0, 30.0, uQuality));
    [loop]
    for (int i = 0; i < 30; ++i) {
        if (i >= maxSteps) break;
        float3 p = float3(ro.xy + camCenter, camZ) + rd * marchT;
        float2 c = tunnelPath(p.z, t, uParamsA);
        float2 d = p.xy - c;
        float wallR = 4.45 + 0.55 * sin(p.z * 0.35 + t * 2.0) * sin(atan2(d.y, d.x) * 3.0);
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
        float2 c = tunnelPath(hitPos.z, t, uParamsA);
        float2 d = hitPos.xy - c;
        float ang = atan2(d.y, d.x);
        float u = ang / TAU + 0.5;
        float twist = hitPos.z * 0.095 + sin(hitPos.z * 0.14 - t * 1.4) * 0.35;
        float v = hitPos.z * 0.32;
        float2 gridUV = float2(u * 12.0 + twist * 1.8, v * 1.25);
        float2 cell = floor(gridUV);
        float2 fuv = frac(gridUV) - 0.5;
        float cellRnd = hash21(cell);
        float cellBorder = smoothstep(0.45, 0.49, max(abs(fuv.x), abs(fuv.y)));
        float cellDarkGap = smoothstep(0.48, 0.36, max(abs(fuv.x), abs(fuv.y)));
        float waveBand = 0.5 + 0.5 * sin(u * TAU * 5.0 + hitPos.z * 0.55 - t * 3.8);
        float hueTile = u * 1.0 + hitPos.z * 0.035 - t * 0.22 + cellRnd * 0.14;
        float3 tileCol = evalPalette(hueTile, uPalA, uPalB, uPalC, uPalD);
        float3 neonStripe = evalPalette(hueTile + 0.25, uPalA, uPalB, uPalC, uPalD);
        float3 wallCol = tileCol * (0.42 + 0.58 * waveBand) * (0.20 + 0.80 * cellDarkGap)
                       + neonStripe * cellBorder * 0.95;
        if (cellRnd > 0.74) {
            wallCol += evalTimeClock(fuv * 2.15, 1.3 + cellRnd * 2.0, cellRnd, t) * 1.05;
        }
        float streak = pow(max(0.0, sin(u * TAU * 14.0 + hitPos.z * 0.85 - t * 6.5)), 8.0);
        wallCol += evalPalette(u * 1.0 - t * 0.35, uPalA, uPalB, uPalC, uPalD) * streak * 0.85;
        float fog = exp(-hitT * 0.054);
        float3 farSpiral = evalPalette(u * 2.0 - t * 0.35, uPalA, uPalB, uPalC, uPalD) * 0.18;
        col = lerp(float3(0.005, 0.004, 0.018) + farSpiral, wallCol, fog);
    }

    for (int k = 0; k < 5; ++k) {
        float fk = float(k);
        float zPlane = floor((camZ + 2.0) / 7.5) * 7.5 + fk * 7.5 + 3.5;
        float relZ = zPlane - camZ;
        if (relZ > 0.8 && rd.z > 0.08) {
            float tPlane = relZ / rd.z;
            if (tPlane > 0.0 && (hitT < 0.0 || tPlane < hitT)) {
                float3 pPlane = float3(ro.xy + camCenter, camZ) + rd * tPlane;
                float2 cPlane = tunnelPath(zPlane, t, uParamsA);
                float slotSeed = hash11(floor(zPlane * 0.21) + fk * 13.7);
                float2 offset = float2(cos(slotSeed * TAU + t * 0.6), sin(slotSeed * TAU * 1.3 - t * 0.5)) * 1.95;
                float2 localP = (pPlane.xy - cPlane - offset) / (0.85 + 0.35 * sin(slotSeed * 19.0));
                localP = rot2mul(sin(t * 0.5 + slotSeed * 6.28) * 0.35, localP);
                if (length(localP) < 1.05) {
                    float3 clk = evalTimeClock(localP, (slotSeed > 0.5 ? 1.0 : -1.2) * (1.2 + slotSeed), slotSeed, t);
                    float fade = smoothstep(34.0, 5.0, relZ) * smoothstep(0.8, 3.0, relZ);
                    accumGlow += clk * fade * 0.72;
                }
            }
        }
    }

    float2 farCenter = tunnelPath(camZ + 24.0, t, uParamsA);
    float3 portalDir = normalize(float3((farCenter - camCenter) * 0.28, 1.0));
    float portalAlign = max(0.0, dot(rd, portalDir));
    float portalAng = atan2(rd.y - portalDir.y, rd.x - portalDir.x);
    float swirlArms = 0.5 + 0.5 * sin(portalAng * 6.0 - t * 4.2 + (1.0 - portalAlign) * 18.0);
    float portalRing = pow(portalAlign, 10.0) * (0.45 + 0.55 * swirlArms) * 0.62;
    float3 portalCol = evalPalette(portalAng / TAU + t * 0.25 + (1.0 - portalAlign) * 1.5, uPalA, uPalB, uPalC, uPalD);
    return col + accumGlow + portalCol * portalRing * (1.0 + 0.25 * uPulse);
}

float3 renderMilkyWay(float3 rd, float t) {
    float3 p = rd;
    p.yz = rot2mul(0.42 + 0.12 * sin(t * 0.11), p.yz);
    p.xz = rot2mul(t * 0.045, p.xz);
    float3 col = float3(0.005, 0.007, 0.018);

    for (int i = 0; i < 3; ++i) {
        float scale = 28.0 + float(i) * 34.0;
        float3 grid = floor(p * scale);
        float3 f = frac(p * scale) - 0.5;
        float3 rnd = hash33(grid + float(i) * 19.3);
        float starMask = step(0.91 - float(i) * 0.02, rnd.x);
        float d = length(f - (rnd - 0.5) * 0.55);
        float twinkle = 0.65 + 0.35 * sin(t * (2.5 + rnd.y * 5.0) + rnd.z * 20.0);
        float b = exp(-d * 18.0) * starMask * twinkle;
        float3 starCol = lerp(float3(0.65, 0.82, 1.3), float3(1.3, 0.95, 0.72), rnd.y);
        col += starCol * b * (1.1 - float(i) * 0.22);
    }

    float planeDist = abs(p.y);
    float band = exp(-planeDist * 7.5);
    float ang = atan2(p.z, p.x);
    float n1 = fbm3(p * 3.8 + float3(t * 0.03, 0.0, -t * 0.02));
    float n2 = fbm3(p * 8.2 - float3(0.0, t * 0.02, 0.0));
    float dust = smoothstep(-0.15, 0.45, n2) * exp(-planeDist * 18.0);
    float3 coreCol = evalPalette(0.15 + n1 * 0.25, uPalA, uPalB, uPalC, uPalD);
    float3 armCol  = evalPalette(ang / TAU + n1 * 0.35 + t * 0.04, uPalA, uPalB, uPalC, uPalD);
    float bulge = exp(-length(p - normalize(float3(0.25, 0.0, 0.96))) * 3.8);
    col += (armCol * band * (0.45 + 0.85 * max(0.0, n1 + 0.4)) + coreCol * bulge * 1.15);
    col *= (1.0 - 0.62 * dust);
    return col;
}

float3 renderNebula(float3 rd, float t) {
    float3 col = float3(0.008, 0.006, 0.022);
    float3 p = rd * 2.2;
    p.xy = rot2mul(t * 0.04, p.xy);

    int strata = (uQuality > 0.85) ? 3 : 2;
    [loop]
    for (int i = 0; i < 3; ++i) {
        if (i >= strata) break;
        float fi = float(i);
        float3 q = p * (1.25 + fi * 0.65) + float3(sin(t * 0.08 + fi), cos(t * 0.07 - fi), t * 0.05);
        float f = fbm3(q + curlNoise(q * 0.6) * 0.55);
        float density = smoothstep(-0.12, 0.72, f);
        float3 c = evalPalette(f * 0.65 + fi * 0.21 + t * 0.035, uPalA, uPalB, uPalC, uPalD);
        col += c * density * (0.42 - fi * 0.06);
    }

    float3 starCell = floor(rd * 22.0);
    float3 starRnd = hash33(starCell);
    if (starRnd.x > 0.92) {
        float3 starDir = normalize(starCell + 0.5 + (starRnd - 0.5) * 0.4);
        float ang = length(rd - starDir) * 24.0;
        float glow = exp(-ang * 2.4);
        float3 sc = evalPalette(starRnd.y + t * 0.05, uPalA, uPalB, uPalC, uPalD) + float3(0.5, 0.5, 0.5);
        col += sc * glow * 1.1;
    }
    return col;
}

float3 renderPhysicsBackdrop(float3 ro, float3 rd, float t) {
    float3 col = float3(0.008, 0.012, 0.03);
    if (rd.y < -0.02) {
        float tHit = (-3.8 - ro.y) / rd.y;
        if (tHit > 0.0 && tHit < 90.0) {
            float3 hp = ro + rd * tHit;
            float2 m0 = float2(cos(t * 0.9), sin(t * 0.9)) * 4.2;
            float2 m1 = float2(cos(t * 0.9 + 2.094), sin(t * 0.9 + 2.094)) * 4.2;
            float2 m2 = float2(cos(t * 0.9 + 4.188), sin(t * 0.9 + 4.188)) * 4.2;
            float warp = 1.6 / (0.6 + length(hp.xz - m0))
                       + 1.6 / (0.6 + length(hp.xz - m1))
                       + 1.6 / (0.6 + length(hp.xz - m2));
            float2 gCoord = hp.xz * (0.9 + 0.15 * warp) + float2(0.0, warp * 0.35);
            float2 grid = abs(frac(gCoord) - 0.5);
            float lineVal = exp(-min(grid.x, grid.y) * 22.0);
            float ripple = 0.5 + 0.5 * sin(length(hp.xz) * 2.5 - t * 4.0 + warp * 3.0);
            float3 gridCol = evalPalette(warp * 0.25 + length(hp.xz) * 0.04 - t * 0.1, uPalA, uPalB, uPalC, uPalD);
            float fade = exp(-tHit * 0.028);
            col += gridCol * (lineVal * 0.85 + ripple * 0.14) * fade;
        }
    }
    float centerRay = length(cross(ro, rd));
    float fieldGlow = exp(-centerRay * 0.38) * 0.35;
    col += evalPalette(t * 0.08 + rd.y * 0.3, uPalA, uPalB, uPalC, uPalD) * fieldGlow;
    return col;
}

float3 renderAurora(float3 rd, float t) {
    float3 col = float3(0.005, 0.012, 0.025);
    float horizon = smoothstep(-0.3, 0.65, rd.y);
    for (int i = 0; i < 4; ++i) {
        float fi = float(i);
        float2 uv = rd.xz / (abs(rd.y) + 0.35);
        uv = rot2mul(fi * 0.4 + t * 0.04, uv);
        float n = fbm3(float3(uv * (1.1 + fi * 0.3), t * 0.18 + fi * 1.7));
        float curtain = exp(-abs(n) * 7.5) * (0.5 + 0.5 * sin(uv.x * 3.0 + n * 5.0 - t * 1.2));
        float3 ac = evalPalette(n * 0.8 + fi * 0.25 + t * 0.06, uPalA, uPalB, uPalC, uPalD);
        col += ac * curtain * (0.45 + 0.4 * horizon);
    }
    return col;
}

float3 renderChaosBackdrop(float3 rd, float t) {
    float n = fbm3(rd * 3.0 + float3(t * 0.12, -t * 0.09, t * 0.07));
    float3 c1 = evalPalette(n * 0.7 + t * 0.05, uPalA, uPalB, uPalC, uPalD);
    float ring = exp(-abs(length(rd.xy) - 0.55 - 0.12 * sin(t * 1.3 + atan2(rd.y, rd.x) * 3.0)) * 12.0);
    return float3(0.01, 0.008, 0.025) + c1 * (0.28 + 0.35 * max(0.0, n)) + c1 * ring * 0.35;
}

float3 renderMandalaBackdrop(float3 rd, float t) {
    float2 p = rd.xy / (abs(rd.z) + 0.65);
    float r = length(p);
    float ang = atan2(p.y, p.x);
    float petals = 6.0 + floor(glmod(uParamsA.x * 5.0, 6.0)) * 2.0;
    float sym = abs(sin(ang * petals + t * 0.5 + r * 3.0));
    float rings = 0.5 + 0.5 * cos(r * 14.0 - t * 2.5 + sym * 2.0);
    float mandala = pow(sym, 3.0) * rings * exp(-r * 0.75);
    float3 c = evalPalette(r * 0.35 - t * 0.1 + sym * 0.25, uPalA, uPalB, uPalC, uPalD);
    return float3(0.012, 0.006, 0.028) + c * mandala * 0.85;
}

float3 renderSupernovaBackdrop(float3 rd, float t) {
    float cycle = frac(t * 0.16);
    float shockR = cycle * 1.4;
    float r = length(rd.xy);
    float ang = atan2(rd.y, rd.x);
    float rays = pow(0.5 + 0.5 * sin(ang * 14.0 + t * 2.4 + snoise(rd * 4.0) * 2.0), 4.0);
    float shock = exp(-abs(r - shockR) * 14.0) * (1.0 - cycle);
    float core = exp(-r * 3.2) * (0.55 + 0.55 * uPulse);
    float3 c = evalPalette(r * 0.45 - t * 0.18 + rays * 0.2, uPalA, uPalB, uPalC, uPalD);
    return float3(0.015, 0.005, 0.015) + c * (core + rays * 0.28 * exp(-r * 1.2) + shock * 0.95);
}

float3 renderTetrisBackdrop(float3 ro, float3 rd, float t) {
    float3 col = float3(0.008, 0.010, 0.028);
    float3 sp = floor(rd * 34.0);
    float3 sr = hash33(sp);
    if (sr.x > 0.94) {
        float3 sdir = normalize(sp + 0.5 + (sr - 0.5) * 0.4);
        float glow = exp(-length(rd - sdir) * 42.0);
        col += evalPalette(sr.y + t * 0.03, uPalA, uPalB, uPalC, uPalD) * glow * 0.65;
    }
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
            float3 hp = ro + rd * tHit;
            float2 gCoord = hp.xz * 0.45 + float2(0.0, t * 0.35);
            float2 grid = abs(frac(gCoord) - 0.5);
            float lineVal = exp(-min(grid.x, grid.y) * 26.0);
            float3 gc = evalPalette(length(hp.xz) * 0.03 - t * 0.06, uPalA, uPalB, uPalC, uPalD);
            float fade = exp(-tHit * 0.025);
            col += gc * lineVal * (0.42 + burstGlow * 0.55) * fade;
        }
    }
    if (rd.z < -0.05) {
        float tBack = (-4.5 - ro.z) / rd.z;
        if (tBack > 0.0 && tBack < 120.0) {
            float3 bp = ro + rd * tBack;
            float2 bgrid = abs(frac(bp.xy) - 0.5);
            float bline = exp(-min(bgrid.x, bgrid.y) * 32.0) * (0.16 + burstGlow * 0.25);
            float3 bc = evalPalette(bp.y * 0.04 + t * 0.05, uPalA, uPalB, uPalC, uPalD);
            col += bc * bline * smoothstep(26.0, 12.0, abs(bp.x)) * smoothstep(15.0, 8.0, abs(bp.y));
            for (int i = 0; i < 4; ++i) {
                float age = uClearBursts[i].y;
                float inten = uClearBursts[i].z;
                if (age < 1.2 && inten > 0.05) {
                    float dy = abs(bp.y - uClearBursts[i].x);
                    float wave = exp(-abs(dy - age * 14.0) * 3.5) * (1.0 - age / 1.2) * inten;
                    float extraFx = clamp((inten - 1.15) * 1.1, 0.0, 1.0);
                    float distR = length(float2(bp.x * 0.45, dy));
                    float waveRing = exp(-abs(distR - age * 16.0) * 2.2) * (1.0 - age / 1.2) * extraFx * 0.75;
                    float coreFlash = exp(-dy * 2.2) * exp(-age * 6.5) * extraFx * 0.95;
                    float3 wc = evalPalette(uClearBursts[i].w + age * 0.6, uPalA, uPalB, uPalC, uPalD) + float3(0.35, 0.35, 0.35);
                    col += wc * (wave * 0.95 + waveRing + coreFlash);
                }
            }
        }
    }
    return col;
}

float3 renderElectronsBackdrop(float3 ro, float3 rd, float t) {
    float3 col = float3(0.008, 0.008, 0.028);
    float tProj = max(dot(-ro, rd), 0.1);
    float3 closest = ro + rd * tProj;
    float dCore = length(closest);

    for (int i = 0; i < 6; ++i) {
        float fi = float(i);
        float3 nPos = float3(sin(t * 2.4 + fi * 2.1), cos(t * 2.1 - fi * 1.7), sin(t * 1.9 + fi * 3.1)) * 0.72;
        float tN = max(dot(nPos - ro, rd), 0.1);
        float distN = length(ro + rd * tN - nPos);
        float sphere = exp(-distN * distN * 5.2);
        float3 nCol = (glmod(fi, 2.0) < 0.5) ? float3(1.15, 0.18, 0.65) : float3(0.15, 0.72, 1.25);
        col += nCol * sphere * 0.34;
    }

    float emWave = 0.5 + 0.5 * sin(dCore * 2.6 - t * 6.5);
    float emField = exp(-dCore * 0.16) * (0.14 + 0.18 * emWave);
    col += evalPalette(dCore * 0.08 - t * 0.18, uPalA, uPalB, uPalC, uPalD) * emField;

    float ang = atan2(closest.y, closest.x);
    for (int b = 0; b < 6; ++b) {
        float fb = float(b);
        float boltTick = floor(t * 18.0 + fb * 2.3);
        float baseAng = fb * (TAU / 6.0) + t * 0.45 + hash11(boltTick + fb) * 0.65;
        float jag = snoise(float3(dCore * 1.15, boltTick * 0.37, fb * 4.1)) * 0.34
                  + snoise(float3(dCore * 3.4, boltTick * 0.91, fb * 7.3)) * 0.13;
        float da = abs(glmod(ang - baseAng - jag + PI, TAU) - PI);
        float arcWidth = exp(-da * (18.0 + dCore * 1.4));
        float arcReach = smoothstep(0.6, 2.0, dCore) * exp(-dCore * 0.075);
        float flicker = 0.45 + 0.55 * hash11(boltTick * 3.1 + fb);
        float3 arcCol = lerp(float3(0.12, 0.85, 1.35), float3(0.95, 0.25, 1.30), frac(fb * 0.37 + boltTick * 0.17));
        col += arcCol * arcWidth * arcReach * flicker * 0.55;
    }
    return col;
}

float sampleBand(int idx) {
    int vecIdx = idx >> 2;
    int comp = idx & 3;
    float4 v = (vecIdx == 0) ? uAudioBands[0] : ((vecIdx == 1) ? uAudioBands[1] : ((vecIdx == 2) ? uAudioBands[2] : uAudioBands[3]));
    if (comp == 0) return v.x;
    if (comp == 1) return v.y;
    if (comp == 2) return v.z;
    return v.w;
}

float3 renderCyberCity(float3 ro, float3 rd, float t) {
    float3 col = float3(0.006, 0.005, 0.022);
    float flyZ = -t * 14.0;
    float horiz = exp(-abs(rd.y) * 9.0);
    col += evalPalette(rd.x * 0.4 + t * 0.06, uPalA, uPalB, uPalC, uPalD) * horiz * 0.25;

    float marchT = 0.6;
    bool hit = false;
    float3 hitP = float3(0.0, 0.0, 0.0);
    float2 hitCell = float2(0.0, 0.0);
    int citySteps = int(lerp(18.0, 28.0, uQuality));
    [loop]
    for (int i = 0; i < 28; ++i) {
        if (i >= citySteps) break;
        float3 p = ro + float3(0.0, 0.0, flyZ) + rd * marchT;
        float bldgMask = step(5.2, abs(p.x));
        float2 cell = floor(p.xz * float2(0.18, 0.16));
        float rnd = hash21(cell);
        float bHeight = (rnd > 0.22) ? (4.0 + rnd * 18.0) : 0.5;
        if (bldgMask > 0.5 && p.y < bHeight && p.y > -6.5) {
            float2 f = abs(frac(p.xz * float2(0.18, 0.16)) - 0.5);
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
        float3 bCol = evalPalette(rnd * 1.4 + hitCell.y * 0.09 + t * 0.05, uPalA, uPalB, uPalC, uPalD);
        float winX = step(0.35, frac(hitP.x * 2.4 + hitP.z * 2.4));
        float winY = step(0.42, frac(hitP.y * 1.8));
        float litWin = step(0.45, hash21(floor(float2(hitP.x + hitP.z, hitP.y * 1.8))));
        float roofGlow = exp(-abs(hitP.y - (4.0 + rnd * 18.0)) * 2.4);
        float3 bShade = bCol * (0.14 + winX * winY * litWin * 0.85 + roofGlow * 1.25);
        col = lerp(col, bShade, exp(-marchT * 0.032));
    }

    if (rd.y < -0.02) {
        float tFl = (-5.8 - ro.y) / rd.y;
        if (tFl > 0.0 && tFl < 90.0 && (!hit || tFl < marchT)) {
            float3 fp = ro + float3(0.0, 0.0, flyZ) + rd * tFl;
            float2 g = abs(frac(fp.xz * float2(0.35, 0.25)) - 0.5);
            float lineVal = exp(-min(g.x, g.y) * 26.0);
            float lane = exp(-abs(abs(fp.x) - 2.4) * 5.0);
            float3 fc = evalPalette(fp.z * 0.02 - t * 0.08, uPalA, uPalB, uPalC, uPalD);
            col += fc * (lineVal * 0.32 + lane * 0.65) * exp(-tFl * 0.028);
        }
    }
    return col;
}

float3 renderBoidsBackdrop(float3 ro, float3 rd, float t) {
    float3 col = float3(0.004, 0.008, 0.024);
    float shaft = fbm3(float3(rd.x * 3.5, rd.z * 3.5, t * 0.14));
    float rayMask = smoothstep(-0.1, 0.65, shaft) * smoothstep(-0.4, 0.75, rd.y);
    col += evalPalette(shaft * 0.4 + t * 0.04, uPalA, uPalB, uPalC, uPalD) * rayMask * 0.22;
    for (int i = 0; i < 3; ++i) {
        float fi = float(i);
        float3 pred = float3(sin(t * 1.1 + fi * 2.1) * 11.0, cos(t * 0.85 + fi * 1.7) * 5.5, sin(t * 0.7 - fi * 2.4) * 9.0);
        float tP = max(dot(pred - ro, rd), 0.1);
        float d = length(ro + rd * tP - pred);
        float3 pc = evalPalette(fi * 0.33 + t * 0.12, uPalA, uPalB, uPalC, uPalD);
        col += pc * exp(-d * d * 0.65) * 0.55;
    }
    return col;
}

float3 renderMatrixBackdrop(float3 ro, float3 rd, float t) {
    float3 col = float3(0.003, 0.010, 0.008);
    for (int layer = 0; layer < 5; ++layer) {
        float fl = float(layer);
        float planeZ = 4.0 - fl * 4.5;
        if (abs(rd.z) > 0.05) {
            float tHit = (planeZ - ro.z) / rd.z;
            if (tHit > 0.5 && tHit < 85.0) {
                float3 p = ro + rd * tHit;
                float2 uv = p.xy * (0.95 + fl * 0.22);
                float colIdx = floor(uv.x);
                float rnd = hash11(colIdx * 17.3 + fl * 41.1);
                float spd = 3.2 + rnd * 4.5;
                float yScroll = uv.y + t * spd + rnd * 30.0;
                float cellY = floor(yScroll);
                float trailPos = frac(yScroll * 0.065);
                float head = smoothstep(0.92, 1.0, trailPos);
                float tail = pow(trailPos, 3.2) * step(0.15, trailPos);
                float2 localP = frac(float2(uv.x, yScroll));
                float2 px = floor(localP * 5.0);
                float gSeed = hash21(float2(colIdx, cellY + floor(t * 4.0) * step(0.7, rnd)));
                float glyphOn = step(0.45, hash21(px + float2(gSeed * 37.0, fl * 9.0)));
                float border = step(0.14, localP.x) * step(localP.x, 0.86) * step(0.12, localP.y) * step(localP.y, 0.88);
                float3 emerald = lerp(float3(0.04, 0.95, 0.35), float3(0.10, 0.95, 1.05), rnd * 0.45);
                float3 pal = evalPalette(colIdx * 0.05 + t * 0.04, uPalA, uPalB, uPalC, uPalD);
                float3 glyphCol = lerp(emerald, pal, 0.25);
                float fade = exp(-fl * 0.24) * exp(-tHit * 0.018);
                col += glyphCol * glyphOn * border * (tail * 0.55 + head * 1.15) * fade;
            }
        }
    }
    return col;
}

float synthWaveHeight(float x, float z, float t, float bass, float bandVal) {
    float swell1 = sin(z * 0.34 - t * 2.8 + sin(x * 0.18) * 1.4) * (1.85 + bass * 2.4);
    float swell2 = sin(x * 0.28 + z * 0.22 - t * 2.1) * (1.15 + bandVal * 2.1);
    float crestPhase = 0.5 + 0.5 * sin(z * 0.24 - t * 2.4 + x * 0.08);
    float crest = crestPhase * crestPhase * (2.6 + bass * 3.0);
    float audioPeak = smoothstep(2.0, 14.0, abs(x)) * bandVal * 2.4;
    return -3.8 + swell1 + swell2 + crest + audioPeak;
}

float3 renderSynthwaveBackdrop(float3 ro, float3 rd, float t) {
    float3 col = float3(0.010, 0.004, 0.032);
    float bass = uAudio.x;

    // Starry midnight synth sky
    float3 sp = floor(rd * 36.0);
    float3 sr = hash33(sp);
    if (sr.x > 0.93 && rd.y > 0.02) {
        col += float3(0.45, 0.85, 1.25) * exp(-length(rd - normalize(sp + 0.5)) * 45.0) * 0.72;
    }

    // Pulsing Striped Outrun Sun
    float3 sunDir = normalize(float3(0.0, 0.18, -1.0));
    float sunDist = length(rd - sunDir);
    float sunR = 0.24 + 0.038 * bass;
    if (sunDist < sunR) {
        float yNorm = clamp((rd.y - (sunDir.y - sunR)) / (2.0 * sunR), 0.0, 1.0);
        float stripes = (yNorm < 0.56) ? step(0.26, frac(yNorm * 12.0 - t * 0.65)) : 1.0;
        float3 sunCol = lerp(float3(1.25, 0.08, 0.68), float3(1.30, 0.84, 0.04), yNorm);
        col += sunCol * stripes * (1.0 + 0.38 * bass);
    }
    col += float3(1.05, 0.10, 0.72) * exp(-sunDist * 7.2) * (0.30 + 0.24 * bass);

    // Sky horizon live audio oscilloscope wave ribbon
    if (rd.y > -0.02 && rd.y < 0.42) {
        int skyBand = int(clamp(abs(rd.x) * 18.0, 0.0, 15.0));
        float skyAmp = sampleBand(skyBand);
        float oscY = 0.09 + (0.04 + 0.14 * skyAmp) * sin(rd.x * 16.0 - t * 6.5)
                   + 0.04 * cos(rd.x * 32.0 + t * 9.0);
        float oscGlow = exp(-abs(rd.y - oscY) * 65.0);
        float3 oscCol = lerp(float3(0.00, 1.05, 1.25), float3(1.15, 0.12, 0.85), skyAmp);
        col += oscCol * oscGlow * (0.45 + 0.75 * skyAmp);
    }

    // 3D Raymarched Giant Rolling Tsunami Audio Ocean
    if (rd.y < 0.18) {
        int waveSteps = int(lerp(18.0, 26.0, uQuality));
        float marchT = 1.4;
        bool hitWave = false;
        float3 hitP = float3(0.0, 0.0, 0.0);
        float hitH = -3.8;
        float hitBand = 0.0;

        [loop]
        for (int i = 0; i < 26; ++i) {
            if (i >= waveSteps) break;
            float3 wp = ro + rd * marchT;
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
            float3 hp = hitP + float3(0.0, 0.0, -t * 6.0);
            float2 grid = abs(frac(hp.xz * float2(0.45, 0.36)) - 0.5);
            float lineVal = exp(-min(grid.x, grid.y) * 24.0);
            float crestNorm = clamp((hitH + 4.5) / 7.5, 0.0, 1.0);
            float contour = exp(-abs(frac(hitH * 0.85) - 0.5) * 18.0);
            float foam = smoothstep(0.58, 0.95, crestNorm);

            float3 troughCol = float3(0.04, 0.28, 1.10);
            float3 wallCol   = float3(0.00, 0.98, 1.25);
            float3 crestCol  = lerp(float3(1.18, 0.10, 0.85), float3(0.25, 1.25, 1.15), foam * 0.55);
            float3 waveCol   = lerp(troughCol, wallCol, smoothstep(0.10, 0.55, crestNorm));
            waveCol          = lerp(waveCol, crestCol, smoothstep(0.52, 0.92, crestNorm));

            float fade = exp(-marchT * 0.024);
            float surfShade = 0.24 + lineVal * 0.90 + contour * 0.45 + foam * 0.55;
            col += waveCol * surfShade * (0.72 + 0.78 * max(hitBand, bass)) * fade;
        }
    }
    return col;
}

float3 renderFireworksBackdrop(float3 ro, float3 rd, float t) {
    float3 col = float3(0.005, 0.007, 0.024);

    // Rich starry midnight sky
    if (rd.y > -0.02) {
        float3 sp = floor(rd * 34.0);
        float3 sr = hash33(sp);
        if (sr.x > 0.90) {
            float tw = 0.65 + 0.35 * sin(t * 3.5 + sr.z * 20.0);
            col += evalPalette(sr.y, uPalA, uPalB, uPalC, uPalD) * exp(-length(rd - normalize(sp + 0.5)) * 38.0) * 0.78 * tw;
        }
    }

    // 12 Synchronized atmospheric sky illumination flashes from grand festival aerial shells
    float tempoMul = (uClearBursts[0].z > 0.1) ? uClearBursts[0].z : 1.0;
    float finaleBoost = uClearBursts[0].w;
    float seedOff = uClearBursts[1].z;
    float ft = t * tempoMul;
    for (int f = 0; f < 12; ++f) {
        float ff = float(f);
        float cyc = 2.1 + hash11(ff * 9.7 + seedOff) * 1.1;
        float lt = glmod(ft + ff * 0.43 + seedOff * 1.3, cyc);
        float bid = floor((ft + ff * 0.43 + seedOff * 1.3) / cyc);
        if (lt > 0.42) {
            float bt = (lt - 0.42) / (cyc - 0.42);
            float3 origin = float3((hash11(bid * 13.7 + ff + seedOff) - 0.5) * 30.0,
                                   0.0 + hash11(bid * 29.1 + ff + seedOff) * 12.5,
                                   (hash11(bid * 41.3 + ff + seedOff) - 0.5) * 20.0 - 2.0);
            float3 bDir = normalize(origin - ro);
            float align = max(0.0, dot(rd, bDir));
            float flashGlow = pow(align, 7.5) * exp(-bt * 4.2);
            float3 fCol = evalPalette(ff * 0.17 + bid * 0.27 + t * 0.05, uPalA, uPalB, uPalC, uPalD);
            col += fCol * flashGlow * (0.36 + 0.28 * finaleBoost);
        }
    }

    // Glowing city skyline + neon harbor windows
    float bldIdx = floor(rd.x * 28.0);
    float bldH = -0.02 + 0.08 * hash11(bldIdx * 3.1);
    float skyline = step(rd.y, bldH) * step(-0.08, rd.y);
    float winLit = step(0.55, hash21(float2(floor(rd.x * 110.0), floor(rd.y * 140.0))));
    float3 skyTint = evalPalette(bldIdx * 0.13 + 0.2, uPalA, uPalB, uPalC, uPalD);
    col += skyline * (float3(0.02, 0.03, 0.07) + skyTint * (0.14 + 0.35 * winLit));

    // Shimmering water reflections mirroring colorful fireworks
    if (rd.y < -0.03) {
        float tW = (-4.8 - ro.y) / rd.y;
        if (tW > 0.0 && tW < 110.0) {
            float3 wp = ro + rd * tW;
            float rip = 0.5 + 0.5 * sin(wp.z * 3.2 - t * 2.5 + snoise(float3(wp.xz * 0.7, t * 1.1)) * 4.5);
            float shimmer = pow(rip, 2.2);
            float3 wc = evalPalette(wp.x * 0.055 + t * 0.12 + shimmer * 0.22, uPalA, uPalB, uPalC, uPalD);
            col += wc * shimmer * 0.28 * exp(-tW * 0.026);
        }
    }
    return col;
}

float3 renderSnakeBackdrop(float3 ro, float3 rd, float t) {
    return renderTetrisBackdrop(ro, rd, t);
}

float3 renderBlackHoleBackdrop(float3 ro, float3 rd, float t) {
    // 9.5-second Quasar Breathing Cycle: Inhale (0..0.48) -> Charge (0.46..0.58) -> Eruption (0.56..0.96)
    float phase = frac(t * 0.105);
    float charge = smoothstep(0.32, 0.55, phase) * (1.0 - smoothstep(0.56, 0.68, phase));
    float eruptT = clamp((phase - 0.55) / 0.42, 0.0, 1.0);
    float eruptPower = smoothstep(0.54, 0.58, phase) * exp(-eruptT * 2.4);

    float3 p = ro;
    float3 dir = normalize(rd);
    float3 diskAccum = float3(0.0, 0.0, 0.0);
    float3 quasarAccum = float3(0.0, 0.0, 0.0);
    float bhRadius = 1.85 - 0.18 * charge + 0.22 * eruptPower;
    float minR = 100.0;
    bool swallowed = false;

    int bhSteps = int(lerp(24.0, 36.0, uQuality));
    [loop]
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
        float3 nextP = p + dir * stepSize;

        // Tilted superheated accretion disk + quasar wave ripples
        float tiltY = p.y * 0.96 - p.z * 0.26;
        float nextTiltY = nextP.y * 0.96 - nextP.z * 0.26;
        if (tiltY * nextTiltY <= 0.0 || abs(tiltY) < 0.30) {
            float rDisk = length(p.xz);
            if (rDisk > 2.10 && rDisk < 11.8) {
                float ang = atan2(p.z, p.x);
                float pullSpeed = 1.8 + 1.6 * charge + 2.2 * eruptPower;
                float swirl = fbm3(float3(rDisk * 0.78 - t * (0.45 * (1.0 - eruptPower)),
                                          ang * 2.5 - t * (pullSpeed / (0.35 + rDisk * 0.18)), t * 0.22));
                float ringBand = 0.55 + 0.45 * sin(rDisk * 4.2 - t * 3.8 + swirl * 3.8 - eruptT * 14.0);
                float radialFade = smoothstep(2.05, 2.85, rDisk) * smoothstep(11.8, 4.2, rDisk);
                float doppler = 0.75 + 0.52 * clamp(dot(normalize(float3(-p.z, 0.0, p.x)), -rd), -1.0, 1.0);
                float3 dCol = evalPalette(rDisk * 0.09 + swirl * 0.25 - t * 0.07 + eruptPower * 0.35,
                                          float3(1.00, 0.85, 0.14), float3(1.00, 0.34, 0.04),
                                          float3(0.95, 0.08, 0.30), float3(0.55, 0.12, 1.00));
                float surge = 1.0 + charge * 0.65 + eruptPower * 1.15;
                float weight = (tiltY * nextTiltY <= 0.0) ? 0.68 : 0.15;
                diskAccum += dCol * radialFade * ringBand * doppler * weight * surge;
            }
        }

        // Expanding 3D Nebula Shockwave Shell during Eruption
        if (eruptPower > 0.02) {
            float shockR = 2.4 + eruptT * 21.0;
            float distS = abs(r - shockR);
            if (distS < 1.8) {
                float shockNoise = 0.5 + 0.5 * fastNoise3(normalize(p) * 3.5 + t * 0.8);
                float shell = exp(-distS * distS * 1.8) * shockNoise;
                float3 sCol = evalPalette(shockNoise * 0.6 + eruptT * 0.5,
                                          float3(0.00, 0.95, 1.00), float3(0.75, 0.14, 1.00),
                                          float3(1.00, 0.22, 0.55), float3(1.00, 0.80, 0.14));
                quasarAccum += sCol * shell * eruptPower * 0.42;
            }
        }

        p = nextP;
        if (r > 38.0 && dot(p, dir) > 0.0) break;
    }

    // Surging Photon Ring right outside horizon + Polar Quasar Beam Cones
    float photonRing = exp(-abs(minR - (bhRadius + 0.22)) * 6.5) * (0.45 + 1.15 * charge + 1.45 * eruptPower);
    float3 ringCol = lerp(float3(1.00, 0.76, 0.18), float3(0.25, 0.95, 1.35), eruptPower * 0.55);
    quasarAccum += ringCol * photonRing * 0.65;

    float3 jetAxis = normalize(float3(0.0, 0.96, 0.26));
    float jetAlign = abs(dot(normalize(rd), jetAxis));
    float jetBeam = pow(jetAlign, lerp(28.0, 8.0, eruptPower)) * (0.15 + 1.65 * eruptPower);
    float3 jetCol = lerp(float3(0.05, 0.88, 1.30), float3(0.82, 0.16, 1.25), frac(t * 0.4));
    quasarAccum += jetCol * jetBeam * (swallowed ? 0.25 : 0.75);

    float3 bg = float3(0.0, 0.0, 0.0);
    if (!swallowed) {
        // Gravitationally lensed stars & swirling infalling nebula tendrils
        float3 starDir = dir;
        starDir.xz = rot2mul(-t * 0.05, starDir.xz);
        float3 sp = floor(starDir * 34.0);
        float3 sr = hash33(sp);
        if (sr.x > 0.88) {
            float b = exp(-length(starDir - normalize(sp + 0.5 + (sr - 0.5) * 0.35)) * 26.0);
            bg += lerp(float3(0.45, 0.85, 1.35), float3(1.30, 0.82, 0.35), sr.y) * b * 1.10;
        }
        float neb = fbm3(dir * 3.0 + float3(t * 0.04, -t * 0.03, t * 0.05));
        bg += evalPalette(neb * 0.65 + 0.2, uPalA, uPalB, uPalC, uPalD) * smoothstep(-0.05, 0.75, neb) * (0.34 + 0.30 * eruptPower);
    }
    return bg + clamp(diskAccum + quasarAccum, float3(0.0, 0.0, 0.0), float3(3.4, 3.4, 3.4));
}

float3 renderAquariumBackdrop(float3 ro, float3 rd, float t) {
    if (uEnvFlag > 0.5) {
        // Night Deep-Sea Mode (Pure velvety black abyssal ocean so glowing fish & creatures pop)
        float3 col = float3(0.002, 0.003, 0.008);
        if (rd.y < -0.02) {
            float tBot = (-8.35 - ro.y) / rd.y;
            if (tBot > 0.0 && tBot < 240.0) {
                float3 bp = ro + rd * tBot;
                float dune = 0.45 * sin(bp.x * 0.22 + bp.z * 0.15) + 0.25 * cos(bp.z * 0.34 - bp.x * 0.11);
                float n1 = fastNoise3(float3(bp.xz * 0.42 + float2(t * 0.22, -t * 0.15), t * 0.32));
                float n2 = fastNoise3(float3(bp.xz * 0.78 - float2(t * 0.18, t * 0.24), t * 0.42));
                float causticNet = exp(-abs(n1 + n2 * 0.55) * 11.5);
                float3 sandDark = float3(0.004, 0.006, 0.012) * (0.7 + 0.3 * dune);
                float3 caustWisp = float3(0.01, 0.14, 0.20) * causticNet * 0.22;
                float fade = exp(-tBot * 0.011);
                col = lerp(col, (sandDark + caustWisp) * fade, 0.85 * fade);
            }
        }
        return col;
    }

    float vert = clamp(rd.y * 0.5 + 0.5, 0.0, 1.0);
    float3 deepCol = float3(0.004, 0.025, 0.12);
    float3 midCol  = float3(0.008, 0.14, 0.42);
    float3 topCol  = float3(0.02, 0.58, 0.85);
    float3 col = lerp(deepCol, midCol, smoothstep(0.05, 0.58, vert));
    col = lerp(col, topCol, smoothstep(0.62, 0.98, vert));

    if (rd.y > -0.35) {
        float beamUV = rd.x * 1.4 + rd.y * 0.42 + rd.z * 0.35;
        float r1 = pow(max(0.0, 0.5 + 0.5 * sin(beamUV * 5.2 + t * 0.65 + snoise(float3(beamUV * 2.0, t * 0.25, 1.0)))), 5.0);
        float r2 = pow(max(0.0, 0.5 + 0.5 * cos(beamUV * 9.5 - t * 0.85)), 7.0);
        float heightFade = smoothstep(-0.35, 0.72, rd.y);
        float3 rayCol = evalPalette(rd.x * 0.15 + t * 0.03,
                                    float3(0.00, 0.95, 1.00), float3(0.08, 0.46, 1.00),
                                    float3(0.10, 1.00, 0.72), float3(0.58, 0.16, 1.00));
        col += rayCol * (r1 * 0.24 + r2 * 0.14) * heightFade;
    }

    if (rd.y > 0.05) {
        float tSurf = (13.8 - ro.y) / rd.y;
        if (tSurf > 0.0 && tSurf < 220.0) {
            float3 sp = ro + rd * tSurf;
            float n = fbm3(float3(sp.xz * 0.28, t * 0.55));
            float caust = pow(clamp(1.0 - abs(n) * 3.8, 0.0, 1.0), 3.0);
            col += float3(0.18, 0.95, 1.25) * caust * 0.42 * exp(-tSurf * 0.010);
        }
    }

    if (rd.y < -0.02) {
        float tBot = (-8.35 - ro.y) / rd.y;
        if (tBot > 0.0 && tBot < 240.0) {
            float3 bp = ro + rd * tBot;
            float dune = 0.45 * sin(bp.x * 0.22 + bp.z * 0.15) + 0.25 * cos(bp.z * 0.34 - bp.x * 0.11);
            float n1 = fastNoise3(float3(bp.xz * 0.42 + float2(t * 0.22, -t * 0.15), t * 0.32));
            float n2 = fastNoise3(float3(bp.xz * 0.78 - float2(t * 0.18, t * 0.24), t * 0.42));
            float causticNet = exp(-abs(n1 + n2 * 0.55) * 9.5);
            float3 sandBase = float3(0.02, 0.12, 0.32) * (0.7 + 0.3 * dune);
            float3 caustCol = float3(0.06, 1.05, 1.28) * causticNet * 0.95;
            float fade = exp(-tBot * 0.010);
            col = lerp(col, col * 0.35 + (sandBase + caustCol) * fade, 0.85 * fade);
        }
    }
    return col;
}

float3 renderBreakoutBackdrop(float3 ro, float3 rd, float t) {
    float3 col = float3(0.002, 0.003, 0.008);

    if (uEnvFlag < 0.5 || uEnvFlag > 1.5) {
        if (abs(rd.y) > 0.015) {
            float planeY = (rd.y < 0.0) ? -11.2 : 11.2;
            float tPl = (planeY - ro.y) / rd.y;
            if (tPl > 0.0 && tPl < 150.0) {
                float3 gp = ro + rd * tPl;
                float2 g = abs(frac(gp.xz * float2(0.28, 0.22) + float2(0.0, t * 0.22)) - 0.5);
                float lineVal = exp(-min(g.x, g.y) * 32.0);
                float fade = exp(-tPl * 0.024);
                float3 gridCol = (uEnvFlag > 1.5)
                               ? float3(0.45, 0.06, 0.34)
                               : float3(0.05, 0.32, 0.54);
                col += gridCol * lineVal * 0.28 * fade;
            }
        }
    }

    if (abs(rd.z) > 0.04) {
        float tBack = (-2.2 - ro.z) / rd.z;
        if (tBack > 0.5 && tBack < 120.0) {
            float3 bp = ro + rd * tBack;

            float dLaser = abs(bp.y + 9.45);
            float core = exp(-dLaser * 14.0);
            float halo = exp(-dLaser * 2.8);
            float beamPulse = 1.0 + uPulse * 0.10 + uAudio.x * 0.20;
            float3 baseHalo = (uEnvFlag > 1.5) ? float3(0.75, 0.08, 0.55) : float3(0.06, 0.58, 0.92);
            float3 baseCore = (uEnvFlag > 1.5) ? float3(1.25, 0.55, 1.05) : float3(0.45, 1.15, 1.35);
            float beamScale = (uEnvFlag > 0.5 && uEnvFlag < 1.5) ? 0.45 : 0.72;
            col += (baseHalo * halo * 0.32 + baseCore * core * 0.75) * beamPulse * beamScale * exp(-tBack * 0.008);

            for (int i = 0; i < 4; ++i) {
                float4 b = uClearBursts[i];
                if (b.z < 1.10 && b.w > 0.05) {
                    float dImpact = length(bp.xy - b.xy);
                    float ringR = 0.5 + b.z * 9.5;
                    float ring = exp(-abs(dImpact - ringR) * 4.5) * exp(-b.z * 2.8);
                    float3 bCol = evalPalette(float(i) * 0.25 + t * 0.10,
                                              float3(0.04, 0.96, 1.18), float3(0.10, 1.12, 0.48),
                                              float3(1.18, 0.88, 0.06), float3(1.18, 0.44, 0.08));
                    col += bCol * ring * b.w * 0.34;
                }
            }
        }
    }

    return col;
}

float3 renderTheme(int themeId, float3 ro, float3 rd, float t) {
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
    if (themeId == 21) return renderBreakoutBackdrop(ro, rd, t);
    return renderAquariumBackdrop(ro, rd, t);
}

float4 main(PSIn i) : SV_Target {
    float2 ndc = float2(i.uv.x * 2.0 - 1.0, (1.0 - i.uv.y) * 2.0 - 1.0);
    float aspect = uResolution.x / max(uResolution.y, 1.0);
    float3 rd = normalize(uCamForward + uCamRight * (ndc.x * aspect * 0.72) + uCamUp * (ndc.y * 0.72));
    float3 col = renderTheme(uTheme, uCamPos, rd, uTime);
    if (uTransition < 0.999 && uPrevTheme != uTheme) {
        float3 prevCol = renderTheme(uPrevTheme, uCamPos, rd, uTime);
        col = lerp(prevCol, col, smoothstep(0.0, 1.0, uTransition));
    }
    return float4(sanitizeColor(col), 1.0);
}
