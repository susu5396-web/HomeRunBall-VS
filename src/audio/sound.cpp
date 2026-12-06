#include "audio/sound.hpp"
#include <windows.h>
#include <xaudio2.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {
constexpr int sampleRate = 24000;
constexpr size_t cueCount = static_cast<size_t>(Sound::Count);

float whiteNoise(uint32_t &seed) {
    seed = seed * 1664525u + 1013904223u;
    return static_cast<float>(seed >> 8) / 8388608.f - 1.f;
}

// A brief toe click followed by a damped impact. Gain is lower for frequent footfalls.
void tap(std::vector<int16_t> &samples, float seconds, float startHz, float endHz, float gain) {
    int count = static_cast<int>(sampleRate * seconds);
    uint32_t seed = 15173;
    double phase = 0;
    for (int i = 0; i < count; ++i) {
        float u = static_cast<float>(i) / count;
        float hz = endHz + (startHz - endHz) * std::exp(-8.f * u);
        phase += 6.28318530718 * hz / sampleRate;
        float body = static_cast<float>(std::sin(phase) + .21 * std::sin(phase * 2.6));
        float click = whiteNoise(seed) * std::exp(-23.f * u);
        float envelope = std::min(i / 28.f, 1.f) * (1.f - u) * std::exp(-3.5f * u);
        samples.push_back(static_cast<int16_t>(gain * envelope * (.72f * body + .28f * click)));
    }
}

// Rounded pitch bend with a damped rebound and a soft attack on both ends of a mantle.
void bounce(std::vector<int16_t> &samples, float seconds, float fromHz, float toHz, float gain) {
    int count = static_cast<int>(sampleRate * seconds);
    double phase = 0;
    for (int i = 0; i < count; ++i) {
        float u = static_cast<float>(i) / (count - 1);
        float pitchBend = std::exp(-4.5f * u) * std::cos(7.5f * u);
        float hz = toHz + (fromHz - toHz) * pitchBend;
        phase += 6.28318530718 * hz / sampleRate;
        float attack = std::min(i / (.012f * sampleRate), 1.f);
        float envelope = attack * attack * (3 - 2 * attack) * (1 - u) * (1 - u);
        float wave = static_cast<float>(std::sin(phase) + .14 * std::sin(2 * phase));
        samples.push_back(static_cast<int16_t>(gain * envelope * wave));
    }
}

// A quiet descending glide with a little low-pass breath underneath.
void slideGlide(std::vector<int16_t> &samples) {
    constexpr int count = sampleRate * 3 / 5;
    uint32_t seed = 87943;
    float air = 0, smoothAir = 0;
    double phase = 0;
    for (int i = 0; i < count; ++i) {
        float u = static_cast<float>(i) / (count - 1);
        float bend = (1 - u) * (1 - u);
        phase += 6.28318530718 * (170.f + 165.f * bend) / sampleRate;
        air += .16f * (whiteNoise(seed) - air);
        smoothAir += .16f * (air - smoothAir);
        float swell = std::sin(3.14159265f * u);
        float envelope = swell * bend;
        float voice = static_cast<float>(std::sin(phase));
        samples.push_back(static_cast<int16_t>(envelope * (voice * 5800.f + smoothAir * 3600.f)));
    }
}

// Each short gesture combines a pitched sweep with a softly filtered impact or scrape.
void note(std::vector<int16_t> &samples, float seconds, float fromHz, float toHz, float noiseMix) {
    int count = static_cast<int>(sampleRate * seconds);
    double phase = 0;
    uint32_t seed = 98317;
    float filtered = 0;
    for (int i = 0; i < count; ++i) {
        float u = static_cast<float>(i) / count;
        phase += 6.28318530718 * (fromHz + (toHz - fromHz) * u) / sampleRate;
        float noise = whiteNoise(seed);
        filtered += .45f * (noise - filtered);
        float wave = (1 - noiseMix) * static_cast<float>(std::sin(phase)) + noiseMix * filtered;
        float envelope = std::min(i / 100.f, 1.f) * (1 - u) * (1 - u);
        samples.push_back(static_cast<int16_t>(wave * envelope * 17500));
    }
}

std::vector<int16_t> makeCue(Sound sound) {
    std::vector<int16_t> samples;
    switch (sound) {
    case Sound::Jump:
        tap(samples, .042f, 350, 165, 8400);
        bounce(samples, .125f, 235, 490, 11000);
        break;
    case Sound::Land:
        tap(samples, .062f, 305, 140, 10900);
        bounce(samples, .105f, 155, 210, 6700);
        break;
    case Sound::Slide:      slideGlide(samples); break;
    case Sound::WallKick:   bounce(samples, .19f, 185, 475, 8450); break;
    case Sound::Climb:
        bounce(samples, .14f, 200, 380, 11000);
        samples.insert(samples.end(), sampleRate / 45, 0);
        bounce(samples, .18f, 265, 505, 9700);
        break;
    case Sound::Checkpoint: note(samples, .11f, 660, 660, 0); note(samples, .20f, 880, 880, 0); break;
    case Sound::Recover:    note(samples, .24f, 360, 115, .12f); break;
    case Sound::Finish:
        for (float pitch : {523.f, 659.f, 784.f, 1047.f})
            note(samples, pitch == 1047.f ? .36f : .12f, pitch, pitch, 0);
        break;
    case Sound::WalkStep:   bounce(samples, .076f, 280, 215, 3250); break;
    case Sound::RunStep:    bounce(samples, .068f, 240, 170, 4450); break;
    case Sound::Count: break;
    }
    return samples;
}
} // namespace

struct SoundSystem::Device {
    IXAudio2 *engine = nullptr;
    IXAudio2MasteringVoice *master = nullptr;
    struct Cue {
        IXAudio2SourceVoice *voice = nullptr;
        unsigned stepIndex = 0;
        std::vector<int16_t> samples;
    };
    std::array<Cue, cueCount> cues{};
    bool ownsCom = false;

    ~Device() {
        for (auto &cue : cues)
            if (cue.voice)
                cue.voice->DestroyVoice();
        if (master)
            master->DestroyVoice();
        if (engine)
            engine->Release();
        if (ownsCom)
            CoUninitialize();
    }

    bool open() {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        ownsCom = SUCCEEDED(hr);
        if (!ownsCom && hr != RPC_E_CHANGED_MODE)
            return false;
        if (FAILED(XAudio2Create(&engine)) || FAILED(engine->CreateMasteringVoice(&master)))
            return false;

        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 1;
        format.nSamplesPerSec = sampleRate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = sizeof(int16_t);
        format.nAvgBytesPerSec = sampleRate * format.nBlockAlign;
        for (size_t i = 0; i < cues.size(); ++i) {
            cues[i].samples = makeCue(static_cast<Sound>(i));
            if (FAILED(engine->CreateSourceVoice(&cues[i].voice, &format)))
                return false;
        }
        return true;
    }
};

SoundSystem::SoundSystem() = default;
SoundSystem::~SoundSystem() = default;

bool SoundSystem::enable() {
    if (device)
        return true;
    auto candidate = std::make_unique<Device>();
    if (!candidate->open())
        return false;
    device = std::move(candidate);
    setVolume(volume);
    return true;
}

void SoundSystem::setVolume(float level) {
    volume = std::clamp(level, 0.f, 1.f);
    if (device)
        device->master->SetVolume(volume);
}

void SoundSystem::stop(Sound sound) {
    if (!device || sound == Sound::Count)
        return;
    auto *voice = device->cues[static_cast<size_t>(sound)].voice;
    voice->Stop();
    voice->FlushSourceBuffers();
}

void SoundSystem::play(Sound sound) {
    if (!device || volume <= 0 || sound == Sound::Count)
        return;
    auto &cue = device->cues[static_cast<size_t>(sound)];
    stop(sound);
    if (sound == Sound::WalkStep || sound == Sound::RunStep) {
        constexpr std::array<float, 4> pitch{1.f, 1.055f, .975f, 1.035f};
        constexpr std::array<float, 4> accent{1.f, .83f, .94f, .88f};
        size_t beat = cue.stepIndex++ % pitch.size();
        cue.voice->SetFrequencyRatio(pitch[beat]);
        cue.voice->SetVolume(accent[beat]);
    }
    XAUDIO2_BUFFER buffer{};
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.AudioBytes = static_cast<UINT32>(cue.samples.size() * sizeof(int16_t));
    buffer.pAudioData = reinterpret_cast<const BYTE *>(cue.samples.data());
    if (SUCCEEDED(cue.voice->SubmitSourceBuffer(&buffer)))
        cue.voice->Start();
}
