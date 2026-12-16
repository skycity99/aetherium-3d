#include "common.hlsli"

struct Particle {
    float4 posLife;
    float4 velSize;
    float4 colorSeed;
    float4 extra;
};

RWStructuredBuffer<Particle> particles : register(u0);

cbuffer ComputeCB : register(b0) {
    float4 uParamsA;
    float4 uParamsB;
    float4 uMouseWorld;
    float4 uClearBursts[4];
    float4 uAudio;
    float4 uAudioBands[4];
    int uParticleCount;
    float uTime;
    float uDt;
    int uTheme;
    float uPulse;
    float uQuality;
    float2 _pad;
};

float sampleBandCS(int idx) {
    int vecIdx = idx >> 2;
    int comp = idx & 3;
    float4 v = (vecIdx == 0) ? uAudioBands[0] : ((vecIdx == 1) ? uAudioBands[1] : ((vecIdx == 2) ? uAudioBands[2] : uAudioBands[3]));
    if (comp == 0) return v.x;
    if (comp == 1) return v.y;
    if (comp == 2) return v.z;
    return v.w;
}

void computeTimeMachine(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float role = seedData.z;
    float rnd = seedData.w;
    float t = uTime;
    float speed = 13.0 + 4.5 * uParamsA.w;
    float camZ = t * (9.5 + 3.0 * uParamsA.w);

    float relZ = pos.z - camZ;
    if (relZ < -3.0 || relZ > 44.0) {
        relZ = lerp(2.0, 42.0, frac(rnd * 7.13 + t * 0.11));
        pos.z = camZ + relZ;
        float2 c = tunnelPath(pos.z, t, uParamsA);
        float a = extra.x * TAU;
        float r = (role < 0.14) ? 3.5 : ((role < 0.72) ? 3.2 + rnd * 2.2 : 1.4 + rnd * 4.0);
        pos.xy = c + float2(cos(a), sin(a)) * r;
    }

    float2 c = tunnelPath(pos.z, t, uParamsA);
    float3 targetPos;

    if (role < 0.14) {
        float ringIdx = floor(extra.z * 10.0);
        float ringRelZ = glmod(ringIdx * 4.2 - t * 7.5, 42.0);
        float wz = camZ + ringRelZ;
        float2 wc = tunnelPath(wz, t, uParamsA);
        float clockAngle = extra.x * TAU + t * (1.2 + 0.6 * sin(ringIdx));
        float ringR = 3.05 + 0.85 * sin(ringIdx * 2.1 + t);
        if (frac(rnd * 17.0) < 0.22) {
            float handAngle = t * (frac(rnd * 3.0) > 0.5 ? 2.6 : 0.45) + ringIdx * 1.7;
            float radial = frac(rnd * 53.0) * ringR * 0.85;
            targetPos = float3(wc + float2(cos(handAngle), sin(handAngle)) * radial, wz);
        } else {
            targetPos = float3(wc + float2(cos(clockAngle), sin(clockAngle)) * ringR, wz);
        }
        pos = lerp(pos, targetPos, clamp(uDt * 11.0, 0.0, 1.0));
        vel = float3(cos(clockAngle + 1.57), sin(clockAngle + 1.57), -speed * 0.7);
        energy = 0.72 + 0.22 * sin(ringIdx * 1.3 + t * 2.0);
    } else if (role < 0.72) {
        float spiralAng = extra.x * TAU + pos.z * (0.28 + 0.12 * uParamsB.x) - t * 2.4;
        float wallR = 3.35 + 0.65 * sin(pos.z * 0.35 + t * 2.2) + rnd * 1.65;
        targetPos.xy = c + float2(cos(spiralAng), sin(spiralAng)) * wallR;
        targetPos.z = pos.z - speed * uDt * (0.85 + 0.45 * rnd);
        vel = (targetPos - pos) / max(uDt, 0.001);
        pos = targetPos;
        energy = 0.55 + 0.35 * sin(pos.z * 0.5 - t * 4.5);
    } else {
        float2 radial = pos.xy - c;
        if (length(radial) < 1.2) {
            float a = extra.x * TAU;
            radial = float2(cos(a), sin(a)) * (1.8 + rnd * 2.8);
            pos.xy = c + radial;
        }
        float2 swirl = float2(-radial.y, radial.x) * 0.95;
        vel = float3(swirl, -speed * (1.1 + rnd * 0.8));
        pos += vel * uDt;
        energy = 0.55 + 0.35 * rnd;
    }
}

void computeMilkyWay(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float role = seedData.z;
    float rnd = seedData.w;
    float t = uTime;
    if (role < 0.08) {
        float signY = (rnd > 0.5) ? 1.0 : -1.0;
        float jetH = glmod(extra.x * 16.0 + t * (4.0 + rnd * 3.0), 15.0);
        float coneR = 0.25 + jetH * 0.11;
        float a = extra.x * TAU * 7.0 + t * 5.0;
        float3 tgt = float3(cos(a) * coneR, signY * jetH, sin(a) * coneR);
        vel = (tgt - pos) * 4.5;
        pos += vel * uDt;
        energy = 0.85 * (1.0 - jetH / 18.0);
    } else {
        float arms = 3.0 + floor(clamp(uParamsA.x, 0.0, 1.0) * 3.0);
        float armIdx = floor(extra.z * arms);
        float r = 0.9 + pow(extra.y, 0.85) * 20.5;
        float twist = 0.34 + 0.22 * uParamsA.y;
        float angSpeed = (2.1 / (1.1 + pow(r, 0.68))) * (0.7 + 0.5 * uParamsA.w);
        float theta = (armIdx / arms) * TAU + r * twist - t * angSpeed + (rnd - 0.5) * (0.75 + 0.65 / (1.0 + r * 0.25));
        float diskH = (hash11(rnd * 91.7) - 0.5) * (2.6 / (1.0 + r * 0.35));
        float3 tgt = float3(cos(theta) * r, diskH, sin(theta) * r);
        float3 curl = curlNoise(pos * 0.22 + float3(0.0, t * 0.12, 0.0)) * 0.85;
        vel = lerp(vel, (tgt - pos) * 3.0 + curl, clamp(uDt * 6.0, 0.0, 1.0));
        pos += vel * uDt;
        energy = 0.50 + 0.55 * exp(-r * 0.14);
    }
}

void computeNebula(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float scale = 0.11 + 0.07 * uParamsA.x;
    float3 c1 = curlNoise(pos * scale + float3(t * 0.05, -t * 0.04, t * 0.03));
    float3 c2 = curlNoise(pos * (scale * 2.2) - float3(t * 0.08, t * 0.08, t * 0.08));
    float3 swirl = cross(normalize(pos + float3(0.001, 0.001, 0.001)), float3(0.15, 0.95, 0.25));
    float3 force = (c1 * 3.8 + c2 * 1.9 + swirl * 1.3) - pos * 0.055;
    vel = lerp(vel, force, clamp(uDt * 2.8, 0.0, 1.0));
    pos += vel * uDt;
    if (abs(pos.x) > 25.0 || abs(pos.y) > 16.0 || abs(pos.z) > 16.0) {
        pos = float3((extra.x - 0.5) * 38.0, (extra.y - 0.5) * 22.0, (seedData.w - 0.5) * 20.0);
        vel = float3(0.0, 0.0, 0.0);
    }
    energy = 0.45 + 0.45 * length(c1);
}

void computePhysics(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float orbitR = 7.2 + 2.0 * uParamsA.x;
    float ang = t * (0.78 + 0.35 * uParamsA.w);
    float3 m0 = float3(cos(ang) * orbitR, sin(ang * 1.3) * 2.6, sin(ang) * orbitR);
    float3 m1 = float3(cos(ang + 2.094) * orbitR, sin(ang * 1.3 + 2.094) * 2.6, sin(ang + 2.094) * orbitR);
    float3 m2 = float3(cos(ang + 4.188) * orbitR, sin(ang * 1.3 + 4.188) * 2.6, sin(ang + 4.188) * orbitR);

    float3 acc = float3(0.0, 0.0, 0.0);
    float3 d0 = m0 - pos; acc += d0 * (24.0 / pow(dot(d0, d0) + 1.8, 1.5));
    float3 d1 = m1 - pos; acc += d1 * (24.0 / pow(dot(d1, d1) + 1.8, 1.5));
    float3 d2 = m2 - pos; acc += d2 * (24.0 / pow(dot(d2, d2) + 1.8, 1.5));
    float3 bAxis = normalize(float3(sin(t * 0.35), 1.0, cos(t * 0.35)));
    float charge = (seedData.z > 0.5) ? 1.45 : -1.45;
    acc += cross(vel, bAxis) * charge * (1.1 + 0.7 * uParamsB.x);
    acc -= pos * 0.065;

    vel = vel * 0.992 + acc * uDt;
    float spd = length(vel);
    if (spd > 18.0) vel *= 18.0 / spd;
    pos += vel * uDt;
    if (length(pos) > 24.0 || length(d0) < 0.55 || length(d1) < 0.55 || length(d2) < 0.55) {
        float a = seedData.w * TAU + t;
        float r = 5.0 + 12.0 * extra.y;
        pos = float3(cos(a) * r, (extra.x - 0.5) * 8.0, sin(a) * r);
        vel = float3(-sin(a), 0.25 * cos(a * 2.0), cos(a)) * 4.6;
    }
    energy = 0.45 + 0.055 * spd;
}

void computeAurora(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float freq = 0.14 + 0.09 * uParamsA.x;
    float3 c = curlNoise(pos * freq + float3(t * 0.14, -t * 0.09, t * 0.11));
    float3 c2 = curlNoise(pos * (freq * 2.3) + float3(-t * 0.18, -t * 0.18, -t * 0.18));
    float3 flow = c * 5.8 + c2 * 2.4 - pos * 0.045;
    vel = lerp(vel, flow, clamp(uDt * 4.2, 0.0, 1.0));
    pos += vel * uDt;
    if (abs(pos.x) > 25.0 || abs(pos.y) > 15.0 || abs(pos.z) > 16.0) {
        pos = float3((extra.x - 0.5) * 38.0, (extra.y - 0.5) * 20.0, (seedData.w - 0.5) * 20.0);
    }
    energy = 0.48 + 0.065 * length(vel);
}

void computeChaos(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float phase = glmod(t * 0.08 + uParamsA.z * 4.0, 4.0);
    int modeA = int(floor(phase)) % 4;
    int modeB = (modeA + 1) % 4;
    float blend = smoothstep(0.65, 1.0, frac(phase));

    float3 p = pos * 0.105;
    float3 pa = p * 1.15;
    float az = 0.95, bz = 0.7, cz = 0.6, dz = 3.5, ez = 0.25, fz = 0.1;
    float3 fAizawa = float3(
        (pa.z - bz) * pa.x - dz * pa.y,
        dz * pa.x + (pa.z - bz) * pa.y,
        cz + az * pa.z - (pa.z * pa.z * pa.z) / 3.0 - (pa.x * pa.x + pa.y * pa.y) * (1.0 + ez * pa.z) + fz * pa.z * pa.x * pa.x * pa.x
    ) * 5.5;
    float3 pl = p * 11.0 + float3(0.0, 0.0, 24.0);
    float3 fLorenz = float3(10.0 * (pl.y - pl.x), pl.x * (28.0 - pl.z) - pl.y, pl.x * pl.y - 2.666 * pl.z) * 0.22;
    float3 pt = p * 2.2;
    float bt = 0.19;
    float3 fThomas = float3(sin(pt.y) - bt * pt.x, sin(pt.z) - bt * pt.y, sin(pt.x) - bt * pt.z) * 5.8;
    float3 ph = p * 3.8;
    float ah = 1.4;
    float3 fHalvorsen = float3(
        -ah * ph.x - 4.0 * ph.y - 4.0 * ph.z - ph.y * ph.y,
        -ah * ph.y - 4.0 * ph.z - 4.0 * ph.x - ph.z * ph.z,
        -ah * ph.z - 4.0 * ph.x - 4.0 * ph.y - ph.x * ph.x
    ) * 0.72;

    float3 dA = (modeA == 0) ? fAizawa : ((modeA == 1) ? fLorenz : ((modeA == 2) ? fThomas : fHalvorsen));
    float3 dB = (modeB == 0) ? fAizawa : ((modeB == 1) ? fLorenz : ((modeB == 2) ? fThomas : fHalvorsen));
    float3 flow = lerp(dA, dB, blend) * (0.95 + 0.35 * uParamsA.w);
    vel = lerp(vel, flow, clamp(uDt * 6.5, 0.0, 1.0));
    pos += vel * uDt;
    if (length(pos) > 25.0 || any(isnan(pos))) {
        pos = (hash31(seedData.w * 211.0 + frac(t)) - 0.5) * 20.0;
        vel = float3(0.0, 0.0, 0.0);
    }
    energy = 0.50 + 0.04 * length(vel);
}

void computeMandala(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float3 target;
    if (seedData.z < 0.42) {
        float strand = (seedData.z < 0.21) ? 0.0 : PI;
        float h = (extra.x - 0.5) * 24.0;
        float twist = h * (0.45 + 0.22 * uParamsA.x) - t * 1.4;
        float rad = 4.8 + 0.8 * sin(h * 0.35 + t);
        if (frac(seedData.w * 19.0) < 0.26) {
            float rungH = (floor(extra.x * 28.0) / 28.0 - 0.5) * 24.0;
            float rungTwist = rungH * (0.45 + 0.22 * uParamsA.x) - t * 1.4;
            float bridge = (frac(seedData.w * 97.0) - 0.5) * 2.0 * rad;
            target = float3(cos(rungTwist) * bridge, rungH, sin(rungTwist) * bridge);
        } else {
            target = float3(cos(twist + strand) * rad, h, sin(twist + strand) * rad);
        }
        target.xy = rot2mul(sin(t * 0.35) * 0.42, target.xy);
    } else {
        float u = extra.x * TAU;
        float v = extra.y * PI;
        float m1 = 4.0 + floor(uParamsA.y * 5.0);
        float m2 = 3.0 + floor(uParamsA.z * 5.0);
        float harm = abs(sin(m1 * v + t * 0.8)) * 3.4 + abs(cos(m2 * u - t * 0.7)) * 3.8;
        float r = 5.4 + harm * (1.35 + 0.45 * sin(t * 1.1));
        target = float3(r * sin(v) * cos(u), r * cos(v) * 0.78, r * sin(v) * sin(u));
        target.xz = rot2mul(t * 0.28, target.xz);
    }
    vel = (target - pos) * 4.5 + curlNoise(pos * 0.28 + t * 0.2) * 0.65;
    pos += vel * uDt;
    energy = 0.52 + 0.32 * sin(length(pos) * 0.6 - t * 2.5);
}

void computeSupernova(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float cycle = frac(t * 0.16);
    float r = length(pos);
    float3 dir = normalize(pos + float3(1e-5, 1e-5, 1e-5));
    float radialForce = (cycle < 0.16)
        ? -20.0 * (1.0 - cycle / 0.16)
        : 22.0 * exp(-(cycle - 0.16) * 2.2) * (0.65 + 0.85 * seedData.z);
    float3 swirlAxis = normalize(float3(0.25 * sin(t * 0.5), 1.0, 0.25 * cos(t * 0.5)));
    float3 swirl = cross(swirlAxis, dir) * (5.0 + 3.2 * uParamsA.y);
    float3 turb = curlNoise(pos * 0.22 + float3(t * 0.25, t * 0.25, t * 0.25)) * 5.2;
    vel = lerp(vel, dir * radialForce + swirl + turb - pos * 0.11, clamp(uDt * 4.0, 0.0, 1.0));
    pos += vel * uDt;
    if (r > 24.5 || (cycle < 0.04 && r < 0.4)) {
        float3 rndDir = normalize(hash31(seedData.w * 79.0 + floor(t * 0.16)) - 0.5);
        pos = rndDir * (1.5 + 7.5 * extra.y);
        vel = rndDir * (5.5 + 8.5 * seedData.z);
    }
    energy = 0.48 + 0.055 * length(vel) + 0.25 * uPulse;
}

void computeTetrisParticles(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    int slice = int(id & 3u);
    float4 burst = uClearBursts[slice];
    if (burst.y < 0.08 && burst.z > 0.05 && role < 0.82) {
        pos = float3((extra.x - 0.5) * 33.5, burst.x + (rnd - 0.5) * 0.7, (extra.y - 0.5) * 1.4);
        float ang = rnd * TAU * 3.0 + extra.z * TAU;
        float outSpd = 6.5 + 14.0 * extra.y * burst.z;
        vel = float3(cos(ang) * outSpd * 0.7 + (extra.x - 0.5) * 10.0, sin(ang) * outSpd * 0.9 + 3.5, (rnd - 0.2) * outSpd * 1.3);
        energy = 1.9 + 0.9 * burst.z;
        return;
    }
    if (role < 0.82) {
        float3 c = curlNoise(pos * 0.22 + float3(t * 0.2, t * 0.2, t * 0.2));
        vel = vel * 0.965 + (c * 5.0 + float3(0.0, -2.5, 0.0)) * uDt;
        pos += vel * uDt;
        energy = max(0.32, energy - uDt * 0.65);
        if (abs(pos.x) > 25.0 || abs(pos.y) > 16.0 || pos.z < -20.0 || pos.z > 22.0) {
            pos = float3((extra.x - 0.5) * 38.0, (extra.y - 0.5) * 22.0, -4.0 - rnd * 10.0);
            vel = float3(0.0, 1.2 + rnd * 1.8, 0.0);
            energy = 0.42;
        }
    } else {
        float perimeter = extra.x * 4.0;
        float3 target;
        if (perimeter < 1.0) target = float3(-18.2, (perimeter - 0.5) * 20.0, -1.0);
        else if (perimeter < 2.0) target = float3(18.2, (perimeter - 1.5) * 20.0, -1.0);
        else if (perimeter < 3.0) target = float3((perimeter - 2.5) * 36.4, -10.4, -1.0);
        else target = float3((perimeter - 3.5) * 36.4, 10.4, -1.0);
        float3 c = curlNoise(pos * 0.35 + float3(t * 0.3, t * 0.3, t * 0.3)) * 1.4;
        vel = lerp(vel, (target - pos) * 3.2 + c, clamp(uDt * 4.0, 0.0, 1.0));
        pos += vel * uDt;
        energy = 0.72 + 0.35 * sin(t * 3.0 + rnd * 12.0);
    }
}

float3 rotateOrbitPlane(float3 p, float shellIdx, float t) {
    float ax = 0.45 + shellIdx * 0.78 + sin(t * 0.18 + shellIdx) * 0.15;
    float az = shellIdx * 0.92 + cos(t * 0.15 - shellIdx) * 0.15;
    float ay = t * (0.22 + 0.05 * glmod(shellIdx, 3.0)) + shellIdx * 1.1;
    p.yz = rot2mul(ax, p.yz);
    p.xy = rot2mul(az, p.xy);
    p.xz = rot2mul(ay, p.xz);
    return p;
}

void computeElectrons(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    if (role < 0.36) {
        float shellIdx = floor(extra.z * 8.0);
        float rx = 4.6 + shellIdx * 1.75 + 0.6 * uParamsA.x;
        float rz = rx * (0.78 + 0.28 * sin(shellIdx * 1.7 + uParamsA.y));
        float angSpeed = (7.8 / (0.85 + shellIdx * 0.35)) * (0.85 + 0.45 * uParamsA.w);
        float theta = extra.x * TAU + t * angSpeed;
        float jitter = sin(t * 36.0 + rnd * 40.0) * 0.18;
        float3 localP = float3(cos(theta) * (rx + jitter), sin(theta * 3.0 + t * 8.0) * 0.22, sin(theta) * (rz + jitter));
        float3 localV = float3(-sin(theta) * rx, 0.0, cos(theta) * rz) * angSpeed;
        float3 tgt = rotateOrbitPlane(localP, shellIdx, t);
        pos = lerp(pos, tgt, clamp(uDt * 18.0, 0.0, 1.0));
        vel = rotateOrbitPlane(localV, shellIdx, t);
        energy = 0.72 + 0.35 * sin(theta * 2.0 + t * 12.0);
    } else if (role < 0.62) {
        float boltIdx = floor(extra.z * 16.0);
        float boltStep = floor(t * 20.0 + boltIdx * 1.73);
        float bRndA = hash11(boltStep * 13.7 + boltIdx);
        float bRndB = hash11(boltStep * 29.3 + boltIdx * 2.1);
        float shellA = floor(bRndA * 8.0);
        float shellB = glmod(shellA + 1.0 + floor(bRndB * 3.0), 8.0);
        float angA = bRndA * TAU + t * 3.8;
        float angB = angA + (bRndB - 0.5) * 1.4;
        float3 pStart = (boltIdx < 8.0)
            ? float3(cos(angA), sin(bRndB * TAU), sin(angA)) * 1.5
            : rotateOrbitPlane(float3(cos(angA), 0.0, sin(angA)) * (4.6 + shellA * 1.75), shellA, t);
        float3 pEnd = rotateOrbitPlane(float3(cos(angB), 0.0, sin(angB)) * (5.2 + shellB * 1.75), shellB, t);
        float s = extra.x;
        float env = sin(s * PI);
        float3 jag = float3(
            snoise(float3(s * 6.5, boltStep * 0.4, boltIdx)),
            snoise(float3(s * 6.5 + 11.0, boltStep * 0.4, boltIdx)),
            snoise(float3(s * 6.5 + 23.0, boltStep * 0.4, boltIdx))
        ) * (1.85 * env);
        float3 nextPos = lerp(pStart, pEnd, s) + jag;
        vel = (nextPos - pos) * 14.0;
        pos = nextPos;
        energy = 0.95 + 0.55 * env * hash11(boltStep * 7.1 + boltIdx);
    } else if (role < 0.86) {
        float eIdx = floor(extra.z * 24.0);
        float shellIdx = glmod(eIdx, 8.0);
        float rx = 4.6 + shellIdx * 1.75 + 0.6 * uParamsA.x;
        float rz = rx * (0.78 + 0.28 * sin(shellIdx * 1.7 + uParamsA.y));
        float angSpeed = (8.8 / (0.8 + shellIdx * 0.32)) * (0.85 + 0.45 * uParamsA.w);
        float theta = (eIdx / 24.0) * TAU * 3.0 + t * angSpeed;
        float3 eCenter = rotateOrbitPlane(float3(cos(theta) * rx, 0.0, sin(theta) * rz), shellIdx, t);
        float3 eTangent = normalize(rotateOrbitPlane(float3(-sin(theta) * rx, 0.0, cos(theta) * rz), shellIdx, t) + float3(1e-5, 1e-5, 1e-5));
        if (extra.y < 0.45) {
            float3 offset = (hash31(rnd * 97.0 + floor(t * 24.0)) - 0.5) * 0.72;
            pos = lerp(pos, eCenter + offset, clamp(uDt * 22.0, 0.0, 1.0));
            vel = eTangent * (angSpeed * rx * 0.45);
            energy = 1.15 + 0.35 * sin(t * 28.0 + eIdx);
        } else {
            float phase = frac(extra.x + t * (1.8 + rnd * 1.6));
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
        if (rnd < 0.52) {
            float a = extra.x * TAU + t * 5.5;
            float b = extra.y * PI + t * 3.7;
            float rCore = 0.75 + 1.15 * rnd + 0.25 * sin(t * 14.0 + rnd * 10.0);
            float3 tgt = float3(rCore * sin(b) * cos(a), rCore * cos(b), rCore * sin(b) * sin(a));
            vel = (tgt - pos) * 10.0;
            pos = lerp(pos, tgt, clamp(uDt * 14.0, 0.0, 1.0));
            energy = 0.85 + 0.4 * sin(t * 16.0 + rnd * 8.0);
        } else {
            float3 c = curlNoise(pos * 0.22 + float3(t * 0.65, t * 0.65, t * 0.65));
            float3 tangent = cross(normalize(pos + float3(1e-5, 1e-5, 1e-5)), float3(0.0, 1.0, 0.0));
            vel = lerp(vel, tangent * 9.5 + c * 6.5 - pos * 0.14, clamp(uDt * 4.5, 0.0, 1.0));
            pos += vel * uDt;
            if (length(pos) > 24.0 || length(pos) < 8.0) {
                float3 dir = normalize(hash31(rnd * 131.0 + t) - 0.5);
                pos = dir * (11.0 + 10.0 * extra.y);
            }
            energy = 0.55 + 0.35 * sin(t * 22.0 + rnd * 20.0);
        }
    }
}

void computeCyberCity(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    if (role < 0.55) {
        float laneIdx = floor(extra.z * 8.0);
        float laneX = (laneIdx - 3.5) * 1.15;
        float laneY = -4.2 + glmod(laneIdx, 3.0) * 3.4;
        float dirZ = (glmod(laneIdx, 2.0) < 0.5) ? 1.0 : -1.0;
        pos.x = lerp(pos.x, laneX + sin(t * 1.5 + rnd * 6.0) * 0.18, clamp(uDt * 8.0, 0.0, 1.0));
        pos.y = lerp(pos.y, laneY, clamp(uDt * 8.0, 0.0, 1.0));
        vel = float3(0.0, 0.0, dirZ * (18.0 + rnd * 14.0));
        pos.z += vel.z * uDt;
        if (pos.z > 28.0) pos.z = -28.0;
        if (pos.z < -28.0) pos.z = 28.0;
        energy = 0.85 + 0.35 * sin(pos.z * 0.4 + t * 5.0);
    } else {
        vel = float3(-1.8, -14.0 - rnd * 8.0, 4.0);
        pos += vel * uDt;
        if (pos.y < -6.5 || abs(pos.x) > 24.0 || abs(pos.z) > 28.0) {
            pos = float3((extra.x - 0.5) * 42.0, 14.0 + rnd * 6.0, (extra.y - 0.5) * 48.0);
        }
        energy = 0.55 + 0.35 * rnd;
    }
}

void computeBoids(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float flockId = floor(extra.z * 5.0);
    float fAng = t * (0.65 + 0.12 * flockId) + flockId * 1.256;
    float3 flockCenter = float3(cos(fAng) * 9.5, sin(fAng * 1.4) * 5.2, sin(fAng * 0.85) * 8.5);
    float3 flockFwd = normalize(float3(-sin(fAng) * 9.5, cos(fAng * 1.4) * 5.2 * 1.4, cos(fAng * 0.85) * 8.5 * 0.85) + float3(1e-5, 1e-5, 1e-5));
    float3 target = flockCenter + (hash31(seedData.w * 71.0) - 0.5) * 4.8;
    float3 steer = (target - pos) * 2.8 + flockFwd * 6.5 + curlNoise(pos * 0.25 + t * 0.3) * 2.5;
    float fleeBoost = 0.0;
    for (int i = 0; i < 3; ++i) {
        float fi = float(i);
        float3 pred = float3(sin(t * 1.1 + fi * 2.1) * 11.0, cos(t * 0.85 + fi * 1.7) * 5.5, sin(t * 0.7 - fi * 2.4) * 9.0);
        float3 away = pos - pred;
        float d2 = dot(away, away) + 0.8;
        if (d2 < 24.0) {
            steer += normalize(away + float3(1e-5, 1e-5, 1e-5)) * (55.0 / d2);
            fleeBoost += 0.5;
        }
    }
    vel = lerp(vel, steer, clamp(uDt * 4.5, 0.0, 1.0));
    pos += vel * uDt;
    energy = 0.58 + 0.35 * clamp(fleeBoost, 0.0, 1.0);
}

void computeMatrix(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float rnd = seedData.w;
    float colX = (floor(extra.x * 48.0) - 24.0) * 0.85;
    float colZ = (floor(extra.y * 28.0) - 14.0) * 1.1;
    float fallSpd = 6.5 + hash11(floor(extra.x * 48.0) + floor(extra.y * 28.0) * 7.0) * 9.5;
    pos.x = lerp(pos.x, colX, clamp(uDt * 12.0, 0.0, 1.0));
    pos.z = lerp(pos.z, colZ, clamp(uDt * 12.0, 0.0, 1.0));
    vel = float3(0.0, -fallSpd, 0.0);
    pos.y += vel.y * uDt;
    if (pos.y < -14.0 || pos.y > 14.0) pos.y = 13.5 - rnd * 2.5;
    energy = (frac(pos.y * 0.25 + rnd * 5.0) > 0.86) ? 1.25 : 0.62;
}

void computeSynthwave(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float bass = uAudio.x;
    float role = seedData.z;
    float rnd = seedData.w;
    int bandIdx = int(floor(extra.z * 16.0)) & 15;
    float bandVal = sampleBandCS(bandIdx);

    if (role < 0.70) {
        // Giant Rolling 3D Tsunami Ocean Wave Sheet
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

        // Forward curl & crashing sea-spray mist at high wave crests
        float foam = smoothstep(0.3, 3.2, wy);
        float curlFwd = foam * (1.2 + rnd * 1.4);
        float3 tgt = float3(wx + sin(t * 2.0 + rnd * 6.0) * foam * 0.7, wy + foam * rnd * 1.1, wz + curlFwd);
        vel = (tgt - pos) * 12.0;
        pos = lerp(pos, tgt, clamp(uDt * 14.0, 0.0, 1.0));
        energy = 0.62 + 0.55 * wAmp + 0.65 * foam;
    } else if (role < 0.90) {
        // 3 Stacked Hovering Neon Oscilloscope Ribbons in the Canyon Sky
        float ribbon = floor(rnd * 3.0);
        float rx = (extra.x - 0.5) * 42.0;
        int rBand = int(clamp(abs(rx) * 0.72, 0.0, 15.0));
        float rAmp = sampleBandCS(rBand);
        float ry = 2.8 + ribbon * 2.2 + (0.8 + rAmp * 2.8) * sin(rx * 0.35 - t * 5.2 + ribbon * 1.8)
                 + 0.45 * cos(rx * 0.8 + t * 8.0);
        float rz = -14.0 - ribbon * 3.5;
        float3 tgt = float3(rx, ry, rz);
        vel = (tgt - pos) * 14.0;
        pos = lerp(pos, tgt, clamp(uDt * 15.0, 0.0, 1.0));
        energy = 0.85 + 0.65 * rAmp;
    } else {
        // High-speed crashing surf mist & bass sparks flying off crests
        vel = float3(sin(t * 2.5 + extra.x * 8.0) * 3.0, 1.5 + bass * 5.5, 18.0 + bass * 14.0);
        pos += vel * uDt;
        if (pos.z > 16.0 || pos.y > 12.0) {
            pos = float3((extra.x - 0.5) * 38.0, -1.5 + rnd * 3.5, -24.0 + extra.y * 8.0);
        }
        energy = 0.75 + 0.7 * bass;
    }
}

void computeFireworks(uint id, inout float3 pos, inout float3 vel, inout float energy,
                      float4 seedData, float4 extra, inout float fwTag, inout float fwAux) {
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
    float localT = glmod(t + timeShift, cycleTime);
    float burstId = floor((t + timeShift) / cycleTime);
    float3 launchOrigin = float3(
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

    // Tilted 3D wheel basis for Spinning Pinwheel (morph == 4) & Silver Blossom (morph == 5)
    float yawW = hash11(burstId * 17.3 + fwIdx + seedOff) * TAU;
    float pitchW = (hash11(burstId * 23.1 + fwIdx + seedOff) - 0.5) * 1.15;
    float3 wAxis = normalize(float3(sin(yawW) * sin(pitchW), cos(pitchW), cos(yawW) * sin(pitchW)) + float3(0.0, 1e-4, 0.0));
    float3 wU = normalize(cross(wAxis, (abs(wAxis.y) > 0.9) ? float3(1.0, 0.0, 0.0) : float3(0.0, 1.0, 0.0)));
    float3 wV = cross(wAxis, wU);

    float sparkleFlash = 0.0;

    if (localT < launchDur) {
        float u = localT / launchDur;
        float3 rPos = float3(launchOrigin.x, lerp(-7.0, launchOrigin.y, 1.0 - (1.0 - u) * (1.0 - u)), launchOrigin.z);
        pos = rPos + (hash31(seedData.w * 31.0 + t) - 0.5) * 0.35;
        vel = float3(0.0, 14.0 * (1.0 - u), 0.0);
        energy = 1.15 + finaleBoost * 0.45;
        sparkleFlash = 0.25 * sparkleMul;
    } else {
        float bt = localT - launchDur;
        if (bt < uDt * 1.8) {
            float3 dir = normalize(hash31(seedData.w * 97.0 + burstId + seedOff) - 0.5);
            float spd = 8.2 + extra.y * 7.8;
            if (morph == 0) {
                // 0: Dual-Layer Chrysanthemum
                spd = (extra.y < 0.42) ? (5.0 + extra.y * 6.5) : (9.6 + extra.y * 7.0);
            } else if (morph == 1) {
                // 1: Golden Weeping Willow
                spd = 6.8 + extra.y * 6.2;
            } else if (morph == 2) {
                // 2: Double Tilted Saturn Rings + Central Core
                if (extra.y < 0.30) {
                    spd = 4.6 + extra.y * 8.2;
                } else {
                    float a = extra.x * TAU;
                    dir = float3(cos(a), sin(a) * 0.35, sin(a));
                    if (extra.y > 0.65) dir = float3(cos(a) * 0.45, sin(a), sin(a) * 0.85);
                    dir = normalize(dir);
                    spd = 10.2 + hash11(burstId * 3.7) * 2.8;
                }
            } else if (morph == 3) {
                // 3: 3D Giant Neon Heart
                float a = extra.x * TAU;
                float sA = sin(a);
                float hx = 16.0 * (sA * sA * sA);
                float hy = 13.0 * cos(a) - 5.0 * cos(2.0 * a) - 2.0 * cos(3.0 * a) - cos(4.0 * a);
                float3 hDir = float3(hx, hy, (seedData.w - 0.5) * 4.0) * 0.068;
                hDir.xz = rot2mul(yawW * 0.4, hDir.xz);
                dir = hDir;
                spd = 7.8 + extra.y * 2.0;
            } else if (morph == 4) {
                // 4: Spinning Pinwheel / Catherine Wheel (6 spiraling fire spokes)
                float arm = floor(extra.x * 6.0);
                float a = arm * (TAU / 6.0) + extra.y * 0.45;
                float3 rad = wU * cos(a) + wV * sin(a);
                float3 tanDir = cross(wAxis, rad);
                dir = normalize(rad * 0.55 + tanDir * 1.15 + wAxis * ((seedData.w - 0.5) * 0.14));
                spd = 7.5 + extra.y * 6.5;
            } else if (morph == 5) {
                // 5: Silver Blossom Bloom (8-petal 3D lotus flower + glowing silver core)
                float a = extra.x * TAU;
                float c4 = abs(cos(4.0 * a));
                if (extra.y < 0.28) {
                    dir = normalize(hash31(seedData.w * 71.0 + burstId) - 0.5);
                    spd = 3.5 + extra.y * 9.0;
                } else {
                    float rPet = 0.42 + 0.72 * pow(c4, 1.5);
                    float3 pVec = (wU * cos(a) + wV * sin(a)) * rPet + wAxis * (0.28 * rPet + (seedData.w - 0.5) * 0.15);
                    dir = normalize(pVec);
                    spd = 8.0 + rPet * 4.8;
                }
            } else if (morph == 6) {
                // 6: Starlight Twinkle / Diamond Strobe Cloud
                if (extra.y < 0.40) {
                    float a = extra.x * TAU;
                    float starMod = 0.46 + 0.78 * pow(abs(cos(2.5 * a)), 2.0);
                    float3 starV = (wU * cos(a) + wV * sin(a)) * starMod + wAxis * ((seedData.w - 0.5) * 0.28);
                    dir = starV;
                    spd = 8.6 + extra.y * 3.8;
                } else {
                    spd = 7.5 + extra.y * 9.0;
                }
            } else if (morph == 7) {
                // 7: Two-Stage Crossette Sub-Shells
                spd = 8.8 + extra.y * 4.8;
            } else if (morph == 8) {
                // 8: 9-Frond Royal Palm
                float branch = floor(extra.x * 9.0);
                float bAng = branch * (TAU / 9.0) + burstId * 1.7;
                float pitch = 0.35 + 0.55 * hash11(branch * 5.7 + burstId);
                dir = normalize(float3(cos(bAng) * cos(pitch), sin(pitch), sin(bAng) * cos(pitch))
                                + (hash31(seedData.w * 61.0 + t) - 0.5) * 0.16);
                spd = 7.8 + extra.y * 8.8;
            } else if (morph == 9) {
                // 9: 3D Double Helix Spiral
                float strand = (extra.x < 0.5) ? 0.0 : PI;
                float hPhase = extra.y * TAU * 2.5 + strand;
                float3 hx = (wU * cos(hPhase) + wV * sin(hPhase)) * 0.65 + wAxis * ((extra.y - 0.5) * 1.35);
                dir = normalize(hx);
                spd = 8.2 + extra.y * 5.5;
            } else if (morph == 10) {
                // 10: 3D Butterfly Burst
                float a = extra.x * TAU;
                float sB = sin(a * 0.083333);
                float rB = exp(cos(a)) - 2.0 * cos(4.0 * a) + (sB * sB * sB * sB * sB);
                float3 bVec = wU * (sin(a) * rB * 0.34) + wV * (cos(a) * rB * 0.34) + wAxis * ((seedData.w - 0.5) * 0.22);
                dir = bVec;
                spd = 5.4 + extra.y * 1.4;
            } else {
                // 11: Grand Brocade Crown & Peony Core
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
            // Spinning Pinwheel continuous hub emission along 6 rotating fire arms
            if (morph == 4) {
                float emitTime = extra.y * 1.30;
                if (bt > emitTime && bt < emitTime + uDt * 1.8) {
                    float arm = floor(extra.x * 6.0);
                    float hubAng = bt * 9.5 + arm * (TAU / 6.0);
                    float3 rad = wU * cos(hubAng) + wV * sin(hubAng);
                    float3 tanDir = cross(wAxis, rad);
                    pos = launchOrigin + rad * 0.45;
                    vel = normalize(rad * 0.45 + tanDir * 1.25 + wAxis * ((seedData.w - 0.5) * 0.12)) * (9.5 + seedData.w * 4.5);
                } else {
                    float3 swirl = cross(wAxis, normalize(vel + float3(1e-5, 1e-5, 1e-5)));
                    vel += swirl * (16.5 * uDt);
                }
            }
            // Silver Blossom secondary open-petal bloom
            if (morph == 5 && bt > 0.42 && bt < 0.42 + uDt * 1.8 && extra.y >= 0.28) {
                float3 bloomSpread = normalize(vel + float3(1e-5, 1e-5, 1e-5));
                float3 sidePert = normalize(hash31(seedData.w * 113.0 + burstId) - 0.5);
                vel = bloomSpread * 5.8 + sidePert * 4.2 + wAxis * 1.6;
            }
            // Crossette mid-air secondary sub-shells
            if (morph == 7 && bt > 0.40 && bt < 0.40 + uDt * 2.0) {
                float3 subDir = normalize(hash31(seedData.w * 149.0 + floor(t * 20.0)) - 0.5);
                vel = vel * 0.35 + subDir * (6.8 + extra.y * 5.2);
            }
            // Double Helix axial twist
            if (morph == 9) {
                float3 tw = cross(wAxis, normalize(vel + float3(1e-5, 1e-5, 1e-5)));
                vel += tw * (11.0 * uDt);
            }

            float drag = (morph == 6) ? 0.932 : ((morph == 1 || morph == 8 || morph == 11) ? 0.952 : 0.968);
            float grav = (morph == 6) ? -1.4 : ((morph == 1 || morph == 11) ? -5.8 : -4.2);
            vel = vel * drag + float3(0.0, grav, 0.0) * uDt;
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

    float shellHue = frac(fwIdx * 0.173 + burstId * 0.317 + seedOff * 0.11);
    fwTag = float(morph) + clamp(shellHue, 0.0, 0.99);
    fwAux = float(colorMode) + clamp(sparkleFlash, 0.0, 0.94);
}

void computeSnakeParticles(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    computeTetrisParticles(id, pos, vel, energy, seedData, extra);
}

void computeBlackHole(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;

    // Synchronized 9.5-second Quasar Breathing Cycle (Inhale -> Charge -> Eruption)
    float phase = frac(t * 0.105);
    float inhaleWeight = 1.0 - smoothstep(0.42, 0.56, phase);
    float charge = smoothstep(0.32, 0.55, phase) * (1.0 - smoothstep(0.56, 0.68, phase));
    float eruptT = clamp((phase - 0.55) / 0.42, 0.0, 1.0);
    float eruptPower = smoothstep(0.54, 0.58, phase) * exp(-eruptT * 2.4);

    if (role < 0.34) {
        // Tidal Infalling Nebula & Shredded Star Streams (Sucked violently into Black Hole during Inhale!)
        float r = length(pos);
        float3 dir = normalize(pos + float3(1e-5, 1e-5, 1e-5));
        float3 tangent = normalize(cross(float3(0.0, 1.0, 0.26), dir) + float3(1e-5, 1e-5, 1e-5));
        float3 curl = curlNoise(pos * 0.22 + float3(t * 0.25, -t * 0.18, t * 0.2));

        float radialAccel = lerp(-12.0 * (1.0 + 0.8 * charge), 26.0 * eruptPower, smoothstep(0.50, 0.58, phase));
        float3 tgtVel = dir * radialAccel + tangent * (6.5 + 7.5 * charge) + curl * 4.5;
        vel = lerp(vel, tgtVel, clamp(uDt * 4.5, 0.0, 1.0));
        pos += vel * uDt;

        if (r < 2.1 || r > 29.0) {
            float arm = floor(extra.z * 4.0) * (TAU * 0.25) + rnd * 0.65 + t * 0.25;
            float spawnR = (r < 2.1) ? (18.0 + extra.y * 10.0) : (7.0 + extra.y * 15.0);
            pos = float3(cos(arm) * spawnR, (extra.x - 0.5) * 9.0, sin(arm) * spawnR);
            vel = float3(-cos(arm) * 6.0, 0.0, -sin(arm) * 6.0);
        }
        energy = 0.65 + 0.75 * exp(-r * 0.12) + 0.55 * charge + 0.65 * eruptPower;
    } else if (role < 0.62) {
        // Superheated Tilted Accretion Disk (Compresses on Charge, Surges on Eruption)
        float diskScale = 1.0 - 0.22 * charge + 0.45 * eruptPower;
        float r = (2.2 + pow(extra.y, 1.08) * 14.5) * diskScale;
        float angSpd = (6.8 + 4.5 * charge + 3.5 * eruptPower) / (0.55 + pow(r, 0.82));
        float theta = extra.x * TAU + t * angSpd;
        float h = (rnd - 0.5) * (0.45 + r * 0.04 + eruptPower * 1.4);
        float3 diskP = float3(cos(theta) * r, h, sin(theta) * r);
        float3 diskV = float3(-sin(theta), 0.0, cos(theta)) * (angSpd * r);
        diskP.yz = rot2mul(0.26, diskP.yz);
        diskV.yz = rot2mul(0.26, diskV.yz);
        pos = lerp(pos, diskP, clamp(uDt * 11.0, 0.0, 1.0));
        vel = diskV;
        energy = 0.75 + 0.70 * exp(-r * 0.16) + 0.65 * charge + 0.75 * eruptPower;
    } else if (role < 0.84) {
        // Colossal Bipolar Relativistic Quasar Jets (Simmer during Inhale -> Detonate ±28 units on Eruption!)
        float signY = (rnd > 0.5) ? 1.0 : -1.0;
        float jetReach = lerp(9.0, 28.0, eruptPower);
        float jetSpd = lerp(6.0, 26.0, eruptPower);
        float jetH = glmod(extra.x * jetReach + t * (jetSpd + rnd * 5.0), jetReach);
        float coneR = (0.28 + jetH * (0.08 + 0.10 * eruptPower));
        float a = extra.x * TAU * 6.0 + t * (7.0 + 8.0 * eruptPower);
        float3 jetP = float3(cos(a) * coneR, signY * (1.85 + jetH), sin(a) * coneR);
        float3 jetV = float3(-sin(a) * 4.5, signY * (12.0 + 22.0 * eruptPower), cos(a) * 4.5);
        jetP.yz = rot2mul(0.26, jetP.yz);
        jetV.yz = rot2mul(0.26, jetV.yz);
        pos = lerp(pos, jetP, clamp(uDt * 14.0, 0.0, 1.0));
        vel = jetV;
        energy = (0.75 + 1.15 * eruptPower + 0.45 * charge) * (1.0 - jetH / (jetReach + 2.0));
    } else {
        // Ejected 3D Nebula Shockwave & Starburst Shrapnel
        if (phase > 0.54 && phase < 0.57) {
            float3 burstDir = normalize(hash31(seedData.w * 113.0 + floor(t * 0.105)) - 0.5);
            pos = burstDir * (2.5 + rnd * 2.5);
            vel = burstDir * (16.0 + extra.y * 18.0) + curlNoise(pos * 0.4) * 5.0;
        } else {
            float3 toCenter = normalize(-pos + float3(1e-5, 1e-5, 1e-5));
            float3 pull = toCenter * (14.0 * inhaleWeight + 4.0);
            vel = vel * 0.968 + (pull + curlNoise(pos * 0.25 + t * 0.3) * 4.5) * uDt;
            pos += vel * uDt;
        }
        energy = 0.72 + 1.15 * eruptPower + 0.45 * inhaleWeight;
    }
}

void computeAquariumParticles(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;

    int slice = int(id & 3u);
    float4 bite = uClearBursts[slice];
    if (bite.w < 0.08 && role < 0.45) {
        float3 bDir = normalize(hash31(rnd * 83.0 + t) - 0.5);
        pos = bite.xyz + bDir * 0.25;
        vel = bDir * (5.5 + 11.5 * extra.y) + float3(0.0, 2.2, 0.0);
        energy = 2.0;
        return;
    }

    if (role < 0.55) {
        float3 c = curlNoise(pos * 0.24 + float3(t * 0.12, -t * 0.08, t * 0.10));
        vel = lerp(vel, c * 2.2 + float3(cos(t * 0.4 + rnd * 6.0) * 0.6, 0.25 * sin(t + rnd * 8.0), 0.0), clamp(uDt * 3.5, 0.0, 1.0));
        pos += vel * uDt;
        if (abs(pos.x) > 46.0 || abs(pos.y) > 13.5 || pos.z < -28.0 || pos.z > 18.0) {
            pos = float3((extra.x - 0.5) * 86.0, (extra.y - 0.5) * 20.0 + 1.5, -26.0 + rnd * 42.0);
        }
        energy = 0.55 + 0.38 * sin(t * 2.8 + rnd * 15.0);
    } else if (role < 0.85) {
        vel = float3(sin(t * 3.0 + rnd * 20.0) * 0.6, 2.4 + rnd * 2.6, cos(t * 2.4 + rnd * 15.0) * 0.4);
        pos += vel * uDt;
        if (pos.y > 13.5 || abs(pos.x) > 46.0) {
            float vent = (floor(extra.z * 6.0) - 2.5) * 14.5 + (extra.x - 0.5) * 4.5;
            pos = float3(vent, -8.2 + rnd * 0.6, -24.0 + extra.y * 38.0);
        }
        energy = 0.72 + 0.32 * rnd;
    } else {
        float cx = (extra.x - 0.5) * 84.0 + sin(t * 0.8 + extra.y * 6.0) * 2.0;
        float cy = 10.6 + sin(t * 1.6 + rnd * 10.0) * 0.8;
        float cz = -24.0 + extra.y * 38.0;
        vel = (float3(cx, cy, cz) - pos) * 3.5;
        pos += vel * uDt;
        energy = 0.70 + 0.45 * sin(t * 4.0 + rnd * 18.0);
    }
}

void computeKaleidoscope(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    float folds = max(floor(uClearBursts[0].w + 0.5), 5.0);
    float4 dna = uClearBursts[1];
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
        float3 target = float3(cos(petalAng) * petalR, sin(petalAng) * petalR, zWave);
        vel = (target - pos) * (5.2 + 3.0 * burst);
        pos += vel * uDt;
        energy = 0.72 + 0.55 * burst + 0.25 * sin(u + t * 2.5);
    } else if (role < 0.80) {
        float rXY = length(pos.xy);
        float aXY = atan2(pos.y, pos.x);
        float targetR = max(rXY, 0.6);
        float rayAng = baseAng + mirrorSign * 0.22 * sector * sin(rXY * 0.45 + dna.w);
        float outSpd = (3.6 + 4.8 * extra.y + 7.5 * burst + 4.0 * uAudio.x) * pace;
        float3 radDir = float3(cos(rayAng), sin(rayAng), 0.18 * sin(rnd * 12.0 + t));
        float3 curl = curlNoise(pos * 0.22 + dna.xyz * 0.25) * 1.8;
        vel = lerp(vel, radDir * outSpd + curl, clamp(uDt * 5.0, 0.0, 1.0));
        pos += vel * uDt;
        if (targetR > 16.5 || abs(pos.z) > 12.0) {
            float spawnR = 0.6 + rnd * 1.4;
            float sa = baseAng + mirrorSign * (extra.x - 0.5) * sector * 0.45;
            pos = float3(cos(sa) * spawnR, sin(sa) * spawnR, (extra.y - 0.5) * 6.0);
        }
        energy = 0.68 + 0.48 * burst + 0.30 * rnd;
    } else {
        float orbA = baseAng + mirrorSign * 0.4 * sector + t * 0.16 * pace * (0.5 + rnd);
        float orbR = (4.5 + extra.y * 11.5) * breathR;
        float orbZ = sin(dna.y + rnd * 10.0) * 6.0;
        float3 tgt = float3(cos(orbA) * orbR, sin(orbA) * orbR, orbZ);
        vel = (tgt - pos) * 2.8;
        pos += vel * uDt;
        energy = 0.58 + 0.42 * sin(t * 3.2 + rnd * 20.0);
    }
}

void computeGardenParticles(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    float2 wind = uClearBursts[0].xy;
    float gust = clamp(uClearBursts[0].z, 0.2, 2.5);

    if (role < 0.65) {
        float3 c = curlNoise(pos * 0.22 + float3(t * 0.18, 0.0, -t * 0.14));
        float3 windVel = float3(wind.x * 3.2 + c.x * 1.8, 0.35 * sin(t * 1.6 + rnd * 12.0) + c.y * 0.8, wind.y * 2.8 + c.z * 1.8);
        vel = lerp(vel, windVel * (0.65 + 0.45 * gust), clamp(uDt * 4.0, 0.0, 1.0));
        pos += vel * uDt;
        if (abs(pos.x) > 26.0 || pos.y < -7.5 || pos.y > 11.5 || pos.z < -22.0 || pos.z > 10.5) {
            pos = float3(-sign(wind.x + 0.1) * 24.0 + (extra.x - 0.5) * 16.0, -5.8 + extra.y * 15.0, -18.0 + rnd * 26.5);
        }
        energy = 0.55 + 0.45 * sin(t * 3.5 + rnd * 16.0);
    } else {
        float ang = extra.x * TAU + t * (0.35 + rnd * 0.25);
        float r = 3.0 + extra.y * 20.0;
        float3 tgt = float3(cos(ang) * r + wind.x * 1.4, -4.8 + abs(sin(t * 0.7 + rnd * 9.0)) * 9.8, sin(ang) * r * 0.65 - 4.0);
        vel = (tgt - pos) * 2.2;
        pos += vel * uDt;
        energy = 0.62 + 0.48 * sin(t * 4.2 + rnd * 22.0);
    }
}

void computeChristmasParticles(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;
    float2 wind = uClearBursts[0].xy;
    float snowFactor = clamp(uClearBursts[0].z, 0.4, 2.2);
    float3 santaPos = uClearBursts[1].xyz;

    if (role < 0.75) {
        float3 c = curlNoise(pos * 0.18 + float3(t * 0.16, -t * 0.10, t * 0.12));
        float3 snowVel = float3(wind.x * 1.8 + c.x * 1.2, -1.55 * snowFactor + c.y * 0.35, wind.y * 1.5 + c.z * 1.1);
        vel = lerp(vel, snowVel, clamp(uDt * 3.5, 0.0, 1.0));
        pos += vel * uDt;
        if (abs(pos.x) > 30.0 || pos.y < -7.5 || pos.y > 16.5 || pos.z < -26.0 || pos.z > 12.0) {
            pos = float3((extra.x - 0.5) * 58.0, 12.0 + extra.y * 4.2, -25.0 + rnd * 36.0);
        }
        energy = 0.62 + 0.35 * sin(t * 2.5 + rnd * 14.0);
    } else {
        float ang = extra.x * TAU + t * (0.45 + rnd * 0.35);
        float r = 1.5 + extra.y * 12.0;
        float3 center = (role > 0.88) ? santaPos : float3(0.0, -2.5, -3.5);
        float3 tgt = center + float3(cos(ang) * r, sin(t * 1.4 + rnd * 10.0) * 2.8, sin(ang) * r * 0.7);
        vel = (tgt - pos) * 2.6;
        pos += vel * uDt;
        energy = 0.75 + 0.55 * sin(t * 5.0 + rnd * 20.0);
    }
}

void computeBreakoutParticles(uint id, inout float3 pos, inout float3 vel, inout float energy, float4 seedData, float4 extra) {
    float t = uTime;
    float role = seedData.z;
    float rnd = seedData.w;

    int slice = int(id & 3u);
    float4 burst = uClearBursts[slice];
    if (burst.z < 0.075 && burst.w > 0.05 && role < 0.84) {
        pos = float3(burst.x + (extra.x - 0.5) * 1.8, burst.y + (rnd - 0.5) * 0.7, (extra.y - 0.5) * 1.2);
        float ang = rnd * TAU * 3.0 + extra.z * TAU;
        float spd = (6.0 + 16.5 * extra.y) * burst.w;
        vel = float3(cos(ang) * spd, sin(ang) * spd + 2.5, (rnd - 0.15) * spd * 1.25);
        energy = 1.85 + 0.85 * burst.w;
        return;
    }

    if (role < 0.84) {
        float3 c = curlNoise(pos * 0.24 + float3(t * 0.25, t * 0.25, t * 0.25));
        vel = vel * 0.962 + (c * 5.2 + float3(0.0, -3.2, 0.0)) * uDt;
        pos += vel * uDt;
        energy = max(0.32, energy - uDt * 0.70);
        if (abs(pos.x) > 22.0 || abs(pos.y) > 13.5 || pos.z < -16.0 || pos.z > 18.0) {
            pos = float3((extra.x - 0.5) * 35.0, (extra.y - 0.5) * 19.0, -2.5 - rnd * 8.0);
            vel = float3((extra.z - 0.5) * 2.4, 1.0 + rnd * 2.2, 0.0);
            energy = 0.45;
        }
    } else {
        float lane = floor(extra.x * 8.0) - 3.5;
        float px = lane * 4.8 + sin(t * 1.2 + rnd * 6.0) * 0.35;
        float py = lerp(-9.6, 9.8, frac(extra.y + t * (0.14 + rnd * 0.10)));
        float3 target = float3(px, py, -1.6);
        vel = (target - pos) * 3.2;
        pos += vel * uDt;
        energy = 0.55 + 0.40 * sin(t * 4.5 + rnd * 14.0);
    }
}

[numthreads(256, 1, 1)]
void main(uint3 gid : SV_DispatchThreadID) {
    uint id = gid.x;
    if (int(id) >= uParticleCount) return;

    Particle p = particles[id];
    float3 pos = p.posLife.xyz;
    float3 vel = p.velSize.xyz;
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
        float3 toMouse = uMouseWorld.xyz - pos;
        float dist2 = dot(toMouse, toMouse) + 0.65;
        float3 swirl = cross(normalize(toMouse + float3(1e-5, 1e-5, 1e-5)), float3(0.0, 1.0, 0.0));
        float3 mForce = (normalize(toMouse + float3(1e-5, 1e-5, 1e-5)) * uMouseWorld.w + swirl * abs(uMouseWorld.w) * 0.55) * (28.0 / dist2);
        vel += mForce * uDt;
        pos += mForce * (uDt * uDt * 0.5);
        energy += clamp(8.0 / dist2, 0.0, 1.5);
    }

    if (any(isnan(pos) || isinf(pos))) pos = float3(0.0, 0.0, 0.0);
    if (any(isnan(vel) || isinf(vel))) vel = float3(0.0, 0.0, 0.0);
    if (uTheme == 17) pos = clamp(pos, float3(-54.0, -54.0, -54.0), float3(54.0, 54.0, 54.0));
    else if (uTheme != 0) pos = clamp(pos, float3(-34.0, -34.0, -34.0), float3(34.0, 34.0, 34.0));
    vel = clamp(vel, float3(-45.0, -45.0, -45.0), float3(45.0, 45.0, 45.0));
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
