// uses-cert: stamp-file GOLD 7447-7489-2001-08AA
/// @file
/// Copy of the DSP status for tasks that may not use the bus.

#include "dsp/audio_snapshot.hpp"

namespace dsp {

// uses-cert: stamp GOLD 7BF3-975D-65AA-E0BE
void AudioSnapshot::publish(const DspSnapshot& status)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    status_ = status;
}

// uses-cert: stamp GOLD BB84-00F1-94C5-782E
DspSnapshot AudioSnapshot::latest() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 9913-C9A3-6073-7A36
void AudioSnapshot::publishMeters(const std::optional<MeterSweep>& sweep)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    meters_ = sweep;
}

// uses-cert: stamp GOLD 2C0C-3862-F0C9-D58D
std::optional<MeterSweep> AudioSnapshot::meters() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return meters_;
}

}  // namespace dsp
