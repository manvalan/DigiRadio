// uses-cert: stamp-file GOLD 50B1-98A1-64BD-34FC
/// @file
/// When the Wi-Fi may scan without disturbing what the board is doing.
#pragma once

#include <atomic>

#include "boot/join_plan.hpp"
#include "boot/wifi_roaming.hpp"
#include "dsp/sound_hold.hpp"

namespace dsp_ports {

/// No scan while an image is being received, nor while something holds the
/// sound: the switch-off, the sleep fade or a load of the DSP.
// uses-cert: stamp GOLD 3A6C-E6AF-F548-167C
class RadioQuietGate final : public boot::IScanPermit {
public:
    /// Reads the update state, which must outlive the gate.
    explicit RadioQuietGate(const boot::IOtaState& update) noexcept;

    /// The holds of the sound, built later; they must outlive the gate.
    void attach(const dsp::SoundHold& hold) noexcept;

    /// Whether a scan may run now. Safe from any task.
    [[nodiscard]] bool scanAllowed() const override;

private:
    const boot::IOtaState& update_;
    std::atomic<const dsp::SoundHold*> hold_{nullptr};
};

}  // namespace dsp_ports
