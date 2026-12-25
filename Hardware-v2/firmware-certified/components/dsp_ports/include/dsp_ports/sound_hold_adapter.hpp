// uses-cert: stamp-file GOLD EA05-185F-AE01-6C96
/// @file
/// One reason of the gate of the DSP task, as a service holds it.
#pragma once

#include "dsp/sound_hold.hpp"
#include "svc/sound_hold_port.hpp"

namespace dsp_ports {

/// Holds and releases one reason.
// uses-cert: stamp GOLD B1BA-2989-7848-AFD5
class SoundHoldAdapter final : public svc::ISoundHold {
public:
    /// The hold must outlive the adapter.
    // uses-cert: stamp GOLD 697E-2DE4-56F8-4FE2
    SoundHoldAdapter(dsp::SoundHold& gate, dsp::HoldReason reason) noexcept
        : gate_(gate), reason_(reason) {}

    void hold() noexcept override;
    void release() noexcept override;

private:
    dsp::SoundHold& gate_;
    dsp::HoldReason reason_;
};

}  // namespace dsp_ports
