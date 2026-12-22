// uses-cert: stamp-file GOLD 46B0-AC72-DF2A-B735
/// @file
/// Copy of the DSP status for tasks that may not use the bus.

#include "dsp/audio_snapshot.hpp"

namespace dsp {

// uses-cert: stamp GOLD 767C-43C0-48C8-4E6D
void AudioSnapshot::publish(const DspSnapshot& status)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    status_ = status;
}

// uses-cert: stamp GOLD 95CB-E35E-D61C-2EC1
DspSnapshot AudioSnapshot::latest() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD DF04-F060-65EE-F53F
void AudioSnapshot::publishPaths(const PathState& paths)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    paths_ = paths;
}

// uses-cert: stamp GOLD 0385-4150-FA1B-A999
PathState AudioSnapshot::latestPaths() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return paths_;
}

}  // namespace dsp
