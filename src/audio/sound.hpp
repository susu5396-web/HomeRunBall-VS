#pragma once

#include <memory>

enum class Sound { Jump, Land, Slide, WallKick, Climb, Checkpoint, Recover, Finish, WalkStep, RunStep, Count };

class SoundSystem {
public:
    SoundSystem();
    ~SoundSystem();
    bool enable();
    void setVolume(float level);
    void play(Sound sound);
    void stop(Sound sound);
    void preview() { play(Sound::Checkpoint); }

private:
    struct Device;
    std::unique_ptr<Device> device;
    float volume = .7f;
};
