#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <thread>

struct AudioFrame {
    float bass = 0.0f;
    float mid = 0.0f;
    float treble = 0.0f;
    float overall = 0.0f;
    float bands[16]{};
    bool liveDetected = false;
};

class AudioReactive {
public:
    bool Init(bool startCapture = true);
    void Shutdown();

    void SetEnabled(bool enabled) { mEnabled.store(enabled); }
    bool IsEnabled() const { return mEnabled.load(); }
    bool IsLiveDetected() const { return mLiveDetected.load(); }

    AudioFrame GetFrame(float time, bool allowSynthFallback) const;

private:
    void CaptureLoop();
    void ProcessSamples(const float* monoSamples, size_t count);

    std::atomic<bool> mRunning{false};
    std::atomic<bool> mEnabled{true};
    std::atomic<bool> mLiveDetected{false};
    std::thread mThread;

    mutable std::mutex mMutex;
    AudioFrame mLiveFrame{};
    float mRing[256]{};
    size_t mRingPos = 0;
    uint64_t mLastLiveTickMs = 0;
};
