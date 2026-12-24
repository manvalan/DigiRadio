// uses-cert: stamp-file GOLD 0DE2-9A21-6D33-4F5F
/// @file
/// The firmware update as the SigmaStudio+ bridge asks about it.
#pragma once

#include "boot/wifi_roaming.hpp"
#include "dsp/bridge_ports.hpp"

namespace dsp_ports {

/// Answers from the update state of the boot path.
// uses-cert: stamp GOLD 9463-AD70-8C0B-ACD4
class OtaUpdateActivity final : public dsp::IUpdateActivity {
public:
    /// The state must outlive the adapter.
    // uses-cert: stamp GOLD 6C4D-6282-CAAC-8D57
    explicit OtaUpdateActivity(const boot::IOtaState& ota) noexcept
        : ota_(ota) {}

    /// True while an image is being received.
    [[nodiscard]] bool inProgress() const override;

private:
    const boot::IOtaState& ota_;
};

}  // namespace dsp_ports
