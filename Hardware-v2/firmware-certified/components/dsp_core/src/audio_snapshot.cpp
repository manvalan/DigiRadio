// uses-cert: stamp-file GOLD A898-BC44-7DF6-2F6A
/// @file
/// Copy of the DSP status for tasks that may not use the bus.

#include "dsp/audio_snapshot.hpp"

namespace dsp {

// uses-cert: stamp GOLD 2593-467E-C32F-5159
void AudioSnapshot::publish(const DspSnapshot& status)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    status_ = status;
}

// uses-cert: stamp GOLD A2F3-3DAB-ADC8-D114
DspSnapshot AudioSnapshot::latest() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 4882-2C4E-A874-7450
void AudioSnapshot::publishMeters(const std::optional<MeterSweep>& sweep)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    meters_ = sweep;
}

// uses-cert: stamp GOLD F283-0521-4782-26A0
std::optional<MeterSweep> AudioSnapshot::meters() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return meters_;
}

// uses-cert: stamp GOLD 7278-C341-DD36-608A
void AudioSnapshot::publishMixer(const std::optional<MixerChipState>& held)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    mixer_ = held;
}

// uses-cert: stamp GOLD DBFE-9D43-4614-BEF5
std::optional<MixerChipState> AudioSnapshot::mixer() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return mixer_;
}

}  // namespace dsp
