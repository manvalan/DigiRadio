// uses-cert: stamp-file GOLD 35B7-2F8F-051B-1EF7
/// @file
/// Copy of the DSP status for tasks that may not use the bus.

#include "dsp/audio_snapshot.hpp"

namespace dsp {

// uses-cert: stamp GOLD 75A8-FC85-732C-1B41
void AudioSnapshot::publish(const DspSnapshot& status)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    status_ = status;
}

// uses-cert: stamp GOLD EAFC-0ED0-8FB1-250F
DspSnapshot AudioSnapshot::latest() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD AC96-C801-BA7B-6C91
void AudioSnapshot::publishMeters(const std::optional<MeterSweep>& sweep)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    meters_ = sweep;
}

// uses-cert: stamp GOLD 41B8-9B00-5134-8D3B
std::optional<MeterSweep> AudioSnapshot::meters() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return meters_;
}

// uses-cert: stamp GOLD 6D91-ECE5-2950-6D60
void AudioSnapshot::publishMixer(const std::optional<MixerChipState>& held)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    mixer_ = held;
}

// uses-cert: stamp GOLD C813-4C2D-826D-51BC
std::optional<MixerChipState> AudioSnapshot::mixer() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return mixer_;
}

}  // namespace dsp
