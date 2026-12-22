// uses-cert: stamp-file GOLD 2EDC-D22F-2A20-E6A0
/// @file
/// Copy of the DSP status for tasks that may not use the bus.

#include "dsp/audio_snapshot.hpp"

namespace dsp {

// uses-cert: stamp GOLD EB85-0E72-F31C-07AE
void AudioSnapshot::publish(const DspSnapshot& status)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    status_ = status;
}

// uses-cert: stamp GOLD A7B1-0223-0394-6F65
DspSnapshot AudioSnapshot::latest() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

}  // namespace dsp
