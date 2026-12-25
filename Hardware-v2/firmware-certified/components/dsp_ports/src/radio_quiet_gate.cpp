// uses-cert: stamp-file GOLD 9F24-6680-9852-BEE4
/// @file
/// The permit of the scan: no update and no hold of the sound.

#include "dsp_ports/radio_quiet_gate.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD C84B-E51D-3588-C3D2
RadioQuietGate::RadioQuietGate(const boot::IOtaState& update) noexcept
    : update_(update)
{
}

// uses-cert: stamp GOLD 68FD-49DF-3C76-8B37
void RadioQuietGate::attach(const dsp::SoundHold& hold) noexcept
{
    hold_.store(&hold);
}

// uses-cert: stamp GOLD AF9F-7FF8-E8BF-3189
bool RadioQuietGate::scanAllowed() const
{
    const dsp::SoundHold* hold = hold_.load();
    return !update_.inProgress() && (hold == nullptr || !hold->reason());
}

}  // namespace dsp_ports
