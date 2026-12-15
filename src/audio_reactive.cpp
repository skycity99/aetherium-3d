#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "audio_reactive.h"
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include <vector>

namespace {

constexpr float kTwoPiF = 6.28318530718f;

void InPlaceRadix2FFT(std::complex<float>* buf, size_t n) {
    // Bit-reversal permutation
    size_t j = 0;
    for (size_t i = 0; i < n; ++i) {
        if (i < j) std::swap(buf[i], buf[j]);
        size_t bit = n >> 1;
        while (bit && (j & bit)) {
            j ^= bit;
            bit >>= 1;
        }
        j |= bit;
    }

    for (size_t len = 2; len <= n; len <<= 1) {
        float ang = -kTwoPiF / static_cast<float>(len);
        std::complex<float> wlen(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<float> w(1.0f, 0.0f);
            for (size_t k = 0; k < len / 2; ++k) {
                std::complex<float> u = buf[i + k];
                std::complex<float> v = buf[i + k + len / 2] * w;
                buf[i + k] = u + v;
                buf[i + k + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
}

bool IsFloatFormat(const WAVEFORMATEX* wf) {
    if (!wf) return false;
    if (wf->wFormatTag == WAVE_FORMAT_IEEE_FLOAT) return true;
    if (wf->wFormatTag == WAVE_FORMAT_EXTENSIBLE && wf->cbSize >= 22) {
        const WAVEFORMATEXTENSIBLE* ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(wf);
        return ext->SubFormat.Data1 == 0x00000003u; // KSDATAFORMAT_SUBTYPE_IEEE_FLOAT
    }
    return false;
}

bool IsPcm16Format(const WAVEFORMATEX* wf) {
    if (!wf) return false;
    if (wf->wBitsPerSample != 16) return false;
    if (wf->wFormatTag == WAVE_FORMAT_PCM) return true;
    if (wf->wFormatTag == WAVE_FORMAT_EXTENSIBLE && wf->cbSize >= 22) {
        const WAVEFORMATEXTENSIBLE* ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE*>(wf);
        return ext->SubFormat.Data1 == 0x00000001u; // KSDATAFORMAT_SUBTYPE_PCM
    }
    return false;
}

} // namespace

bool AudioReactive::Init(bool startCapture) {
    if (!startCapture) {
        mRunning.store(false);
        return true;
    }
    if (mRunning.load()) return true;
    mRunning.store(true);
    mThread = std::thread(&AudioReactive::CaptureLoop, this);
    return true;
}

void AudioReactive::Shutdown() {
    mRunning.store(false);
    if (mThread.joinable()) {
        mThread.join();
    }
}

void AudioReactive::ProcessSamples(const float* monoSamples, size_t count) {
    if (!monoSamples || count == 0) return;

    float rmsAccum = 0.0f;
    for (size_t i = 0; i < count; ++i) {
        float s = monoSamples[i];
        rmsAccum += s * s;
        mRing[mRingPos] = s;
        mRingPos = (mRingPos + 1) & 255u;
    }
    float rms = std::sqrt(rmsAccum / static_cast<float>(count));

    std::complex<float> fftBuf[256];
    for (size_t i = 0; i < 256; ++i) {
        float hann = 0.5f * (1.0f - std::cos(kTwoPiF * static_cast<float>(i) / 255.0f));
        float sample = mRing[(mRingPos + i) & 255u];
        fftBuf[i] = std::complex<float>(sample * hann, 0.0f);
    }
    InPlaceRadix2FFT(fftBuf, 256);

    // Group 128 frequency bins logarithmically into 16 spectrum bands
    static const size_t kBinBounds[17] = {1, 2, 3, 4, 6, 8, 11, 15, 20, 27, 36, 48, 63, 80, 98, 114, 127};
    float rawBands[16]{};
    for (int b = 0; b < 16; ++b) {
        size_t lo = kBinBounds[b];
        size_t hi = std::max(lo + 1, kBinBounds[b + 1]);
        float sumMag = 0.0f;
        for (size_t k = lo; k < hi; ++k) {
            sumMag += std::abs(fftBuf[k]);
        }
        float avgMag = sumMag / static_cast<float>(hi - lo);
        float scaled = std::sqrt(avgMag * 0.22f) * (1.0f + 0.06f * static_cast<float>(b));
        rawBands[b] = std::min(1.45f, scaled);
    }

    float bass = (rawBands[0] + rawBands[1] + rawBands[2] + rawBands[3]) * 0.25f;
    float mid  = (rawBands[4] + rawBands[5] + rawBands[6] + rawBands[7] + rawBands[8] + rawBands[9]) / 6.0f;
    float treb = (rawBands[10] + rawBands[11] + rawBands[12] + rawBands[13] + rawBands[14] + rawBands[15]) / 6.0f;
    float ov   = bass * 0.45f + mid * 0.35f + treb * 0.20f;

    ULONGLONG nowMs = GetTickCount64();
    bool hasSignal = (rms > 0.0025f) || (ov > 0.03f);
    if (hasSignal) {
        mLastLiveTickMs = nowMs;
    }
    bool live = (mLastLiveTickMs != 0) && ((nowMs - mLastLiveTickMs) < 1500);
    mLiveDetected.store(live);

    std::lock_guard<std::mutex> lock(mMutex);
    for (int b = 0; b < 16; ++b) {
        float prev = mLiveFrame.bands[b];
        float rate = (rawBands[b] > prev) ? 0.45f : 0.16f;
        mLiveFrame.bands[b] = prev + (rawBands[b] - prev) * rate;
    }
    mLiveFrame.bass += (bass - mLiveFrame.bass) * 0.38f;
    mLiveFrame.mid  += (mid  - mLiveFrame.mid)  * 0.30f;
    mLiveFrame.treble += (treb - mLiveFrame.treble) * 0.28f;
    mLiveFrame.overall += (ov - mLiveFrame.overall) * 0.34f;
    mLiveFrame.liveDetected = live;
}

void AudioReactive::CaptureLoop() {
    HRESULT hrCom = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    IMMDeviceEnumerator* enumerator = nullptr;
    IMMDevice* device = nullptr;
    IAudioClient* audioClient = nullptr;
    IAudioCaptureClient* captureClient = nullptr;
    WAVEFORMATEX* waveFmt = nullptr;

    auto cleanup = [&]() {
        if (audioClient) audioClient->Stop();
        if (waveFmt) { CoTaskMemFree(waveFmt); waveFmt = nullptr; }
        if (captureClient) { captureClient->Release(); captureClient = nullptr; }
        if (audioClient) { audioClient->Release(); audioClient = nullptr; }
        if (device) { device->Release(); device = nullptr; }
        if (enumerator) { enumerator->Release(); enumerator = nullptr; }
    };

    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                  __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator));
    if (SUCCEEDED(hr) && enumerator) {
        hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
    }
    if (SUCCEEDED(hr) && device) {
        hr = device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&audioClient));
    }
    if (SUCCEEDED(hr) && audioClient) {
        hr = audioClient->GetMixFormat(&waveFmt);
    }
    if (SUCCEEDED(hr) && audioClient && waveFmt) {
        hr = audioClient->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK,
                                     1000000, 0, waveFmt, nullptr);
    }
    if (SUCCEEDED(hr) && audioClient) {
        hr = audioClient->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void**>(&captureClient));
    }
    if (SUCCEEDED(hr) && audioClient) {
        hr = audioClient->Start();
    }

    if (FAILED(hr) || !captureClient || !waveFmt) {
        cleanup();
        if (SUCCEEDED(hrCom)) CoUninitialize();
        return;
    }

    bool isFloat = IsFloatFormat(waveFmt);
    bool isPcm16 = IsPcm16Format(waveFmt);
    int channels = std::max<int>(1, waveFmt->nChannels);
    std::vector<float> monoBuf;
    monoBuf.reserve(2048);

    while (mRunning.load()) {
        Sleep(12);
        UINT32 packetLength = 0;
        if (FAILED(captureClient->GetNextPacketSize(&packetLength))) break;

        bool gotFrames = false;
        while (packetLength > 0 && mRunning.load()) {
            BYTE* data = nullptr;
            UINT32 numFrames = 0;
            DWORD flags = 0;
            if (FAILED(captureClient->GetBuffer(&data, &numFrames, &flags, nullptr, nullptr))) break;

            monoBuf.resize(numFrames);
            if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) || !data) {
                std::fill(monoBuf.begin(), monoBuf.end(), 0.0f);
            } else if (isFloat) {
                const float* fdata = reinterpret_cast<const float*>(data);
                for (UINT32 i = 0; i < numFrames; ++i) {
                    float sum = 0.0f;
                    for (int ch = 0; ch < channels; ++ch) sum += fdata[i * channels + ch];
                    monoBuf[i] = sum / static_cast<float>(channels);
                }
            } else if (isPcm16) {
                const int16_t* sdata = reinterpret_cast<const int16_t*>(data);
                for (UINT32 i = 0; i < numFrames; ++i) {
                    float sum = 0.0f;
                    for (int ch = 0; ch < channels; ++ch) sum += static_cast<float>(sdata[i * channels + ch]) / 32768.0f;
                    monoBuf[i] = sum / static_cast<float>(channels);
                }
            } else {
                std::fill(monoBuf.begin(), monoBuf.end(), 0.0f);
            }

            captureClient->ReleaseBuffer(numFrames);
            ProcessSamples(monoBuf.data(), numFrames);
            gotFrames = true;

            if (FAILED(captureClient->GetNextPacketSize(&packetLength))) break;
        }

        if (!gotFrames) {
            ULONGLONG nowMs = GetTickCount64();
            if (mLastLiveTickMs != 0 && (nowMs - mLastLiveTickMs) >= 1500) {
                mLiveDetected.store(false);
            }
        }
    }

    cleanup();
    if (SUCCEEDED(hrCom)) CoUninitialize();
}

AudioFrame AudioReactive::GetFrame(float time, bool allowSynthFallback) const {
    if (!mEnabled.load()) {
        return AudioFrame{};
    }

    {
        std::lock_guard<std::mutex> lock(mMutex);
        if (mLiveFrame.liveDetected) {
            return mLiveFrame;
        }
    }

    AudioFrame synth{};
    if (!allowSynthFallback) return synth;

    // Rhythmic procedural synthwave beat fallback when no music is playing
    float beat = std::pow(0.5f + 0.5f * std::sin(time * 4.6f), 4.0f);
    float offBeat = std::pow(0.5f + 0.5f * std::sin(time * 9.2f + 1.2f), 3.0f);
    for (int b = 0; b < 16; ++b) {
        float fb = static_cast<float>(b);
        float env = std::exp(-fb * 0.08f);
        float wave = 0.5f + 0.5f * std::sin(time * (3.5f + fb * 0.45f) + fb * 0.8f);
        synth.bands[b] = std::min(1.2f, (0.22f + 0.65f * beat * env + 0.35f * offBeat * wave));
    }
    synth.bass = 0.25f + 0.72f * beat;
    synth.mid  = 0.25f + 0.45f * offBeat;
    synth.treble = 0.20f + 0.40f * (0.5f + 0.5f * std::sin(time * 11.0f));
    synth.overall = synth.bass * 0.45f + synth.mid * 0.35f + synth.treble * 0.20f;
    synth.liveDetected = false;
    return synth;
}
