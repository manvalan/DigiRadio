// uses-cert: stamp-file GOLD 2F79-6AA6-1851-9A91
/// @file
/// Copy of the DSP status for tasks that may not use the bus.

#include "dsp/audio_snapshot.hpp"

namespace dsp {

// uses-cert: stamp GOLD AEED-09AE-ABD6-04AE
void AudioSnapshot::publish(const DspSnapshot& status)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    status_ = status;
}

// uses-cert: stamp GOLD FF03-8B61-FCBA-6C74
DspSnapshot AudioSnapshot::latest() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD B41D-6037-E045-2A9F
void AudioSnapshot::publishMeters(const std::optional<MeterSweep>& sweep)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    meters_ = sweep;
}

// uses-cert: stamp GOLD 111A-5E02-19B9-53F9
std::optional<MeterSweep> AudioSnapshot::meters() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return meters_;
}

// uses-cert: stamp GOLD 3E93-E8C0-8880-DC18
void AudioSnapshot::publishMixer(const std::optional<MixerChipState>& held)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    mixer_ = held;
}

// uses-cert: stamp GOLD 9BD9-05D2-3F8A-2E07
std::optional<MixerChipState> AudioSnapshot::mixer() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return mixer_;
}

// uses-cert: stamp GOLD 9019-768C-972F-E0E2
void AudioSnapshot::publishOptical(std::optional<mixer::OpticalState> held)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    optical_ = held;
}

// uses-cert: stamp GOLD C74F-CE16-5539-69FD
std::optional<mixer::OpticalState> AudioSnapshot::optical() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return optical_;
}

// uses-cert: stamp GOLD 5132-7D96-07C2-7FEB
void AudioSnapshot::publishSound(const PlayingSound& playing)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    sound_ = playing;
}

// uses-cert: stamp GOLD 7FF1-5F16-BE09-5DB9
std::optional<PlayingSound> AudioSnapshot::sound() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return sound_;
}

// uses-cert: stamp GOLD D23C-7596-D774-6622
void AudioSnapshot::publishLongest(const LongestCommands& longest)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    longest_ = longest;
}

// uses-cert: stamp GOLD 6D2B-F64E-2AD2-092F
LongestCommands AudioSnapshot::longest() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return longest_;
}

}  // namespace dsp
