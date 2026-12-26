// uses-cert: stamp-file GOLD 3608-10C4-CEF5-4A86
/// @file
/// Copy of the DSP status for tasks that may not use the bus.

#include "dsp/audio_snapshot.hpp"

namespace dsp {

// uses-cert: stamp GOLD 8319-8A08-D43C-5ABF
void AudioSnapshot::publish(const DspSnapshot& status)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    status_ = status;
}

// uses-cert: stamp GOLD 045B-A523-FF69-FF1E
DspSnapshot AudioSnapshot::latest() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 3C1C-F3F8-07C1-1560
void AudioSnapshot::publishMeters(const std::optional<MeterSweep>& sweep)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    meters_ = sweep;
}

// uses-cert: stamp GOLD 363D-C0E7-7B32-84F7
std::optional<MeterSweep> AudioSnapshot::meters() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return meters_;
}

// uses-cert: stamp GOLD F19E-52CD-68D8-4298
void AudioSnapshot::publishMixer(const std::optional<MixerChipState>& held)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    mixer_ = held;
}

// uses-cert: stamp GOLD EA75-B523-813A-9BC6
std::optional<MixerChipState> AudioSnapshot::mixer() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return mixer_;
}

// uses-cert: stamp GOLD 6815-BB5E-73C8-1CBE
void AudioSnapshot::publishOptical(std::optional<mixer::OpticalState> held)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    optical_ = held;
}

// uses-cert: stamp GOLD 4B70-3750-CBF1-8A48
std::optional<mixer::OpticalState> AudioSnapshot::optical() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return optical_;
}

// uses-cert: stamp GOLD 7B27-4E24-81C0-0CBD
void AudioSnapshot::publishSound(const PlayingSound& playing)
{
    const std::lock_guard lock(mutex_);
    sound_ = playing;
}

// uses-cert: stamp GOLD 8BDD-02C0-BF80-F6C7
std::optional<PlayingSound> AudioSnapshot::sound() const
{
    const std::lock_guard lock(mutex_);
    return sound_;
}

}  // namespace dsp
