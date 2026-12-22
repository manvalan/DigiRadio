// uses-cert: stamp-file GOLD 039E-19E0-8A45-36AA
/// @file
/// The firmware update as the SigmaStudio+ bridge asks about it.
#pragma once

#include "boot/wifi_roaming.hpp"
#include "dsp/bridge_ports.hpp"

namespace dsp_ports {

/// Answers from the update state of the boot path.
// uses-cert: stamp GOLD 8FA2-8B3F-033D-B216
class OtaUpdateActivity final : public dsp::IUpdateActivity {
public:
    /// The state must outlive the adapter.
    // uses-cert: stamp GOLD EF9A-A723-1F0A-B4E9
    explicit OtaUpdateActivity(const boot::IOtaState& ota) noexcept
        : ota_(ota) {}

    /// True while an image is being received.
    [[nodiscard]] bool inProgress() const override;

private:
    const boot::IOtaState& ota_;
};

}  // namespace dsp_ports
