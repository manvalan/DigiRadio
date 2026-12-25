// uses-cert: stamp-file GOLD 3BCE-DC90-6518-EF41
/// @file
/// Copy of the DSP status for tasks that may not use the bus.

#include "dsp/audio_snapshot.hpp"

namespace dsp {

// uses-cert: stamp GOLD CB62-4DD0-BEFA-1AC1
void AudioSnapshot::publish(const DspSnapshot& status)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    status_ = status;
}

// uses-cert: stamp GOLD 6B4D-838A-B5C3-622D
DspSnapshot AudioSnapshot::latest() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 8F8E-8A9C-7C27-31C9
void AudioSnapshot::publishMeters(const std::optional<MeterSweep>& sweep)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    meters_ = sweep;
}

// uses-cert: stamp GOLD D0A8-FE58-D4F6-2B37
std::optional<MeterSweep> AudioSnapshot::meters() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return meters_;
}

// uses-cert: stamp GOLD BA1E-941B-9E85-051B
void AudioSnapshot::publishMixer(const std::optional<MixerChipState>& held)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    mixer_ = held;
}

// uses-cert: stamp GOLD A2D8-6B06-B168-999C
std::optional<MixerChipState> AudioSnapshot::mixer() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return mixer_;
}

// uses-cert: stamp GOLD 56E5-CDD5-BA24-7B35
void AudioSnapshot::publishOptical(std::optional<mixer::OpticalState> held)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    optical_ = held;
}

// uses-cert: stamp GOLD AA24-68C8-0823-57BA
std::optional<mixer::OpticalState> AudioSnapshot::optical() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return optical_;
}

}  // namespace dsp
