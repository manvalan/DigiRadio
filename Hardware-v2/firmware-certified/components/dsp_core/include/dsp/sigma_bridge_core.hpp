// uses-cert: stamp-file GOLD 9A14-517E-33E4-2596
/// @file
/// Executes SigmaStudio+ requests on the ADAU1452. No sockets.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "dsp/adau_bus.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sigma_policy.hpp"
#include "dsp/sigma_protocol.hpp"

namespace dsp {

/// One session, which lasts until the next boot. It uses the bus, so it
/// belongs to the task that owns it.
// uses-cert: stamp GOLD 6EF1-6F00-258C-0952
class SigmaBridgeCore {
public:
    /// Uses the bus and the delay, which must outlive this object.
    // uses-cert: stamp GOLD C72E-D85E-C91D-6F09
    SigmaBridgeCore(
        IAdauBus& bus, IDspDelay& delay, SigmaPolicy policy) noexcept
        : bus_(bus), delay_(delay), writer_(bus, delay), policy_(policy) {}

    /// Carries out the request if the policy admits it. A safeload takes at
    /// most kSafeloadMaxWords words. A refused request touches no bus.
    std::expected<void, DspError> execute(const SigmaRequest& request);

    /// Bytes to send back for the last request: the response of a read, a
    /// failure response if it was refused or failed, nothing for a write.
    // uses-cert: stamp GOLD 4015-46EF-0827-4A4C
    [[nodiscard]] std::span<const std::uint8_t> response() const
    {
        return response_;
    }

    /// True once a foreign program was sent: the firmware's audio settings
    /// must stay paused until the next boot.
    // uses-cert: stamp GOLD 97F9-A358-67BA-83C9
    [[nodiscard]] bool foreignProgram() const noexcept { return foreign_; }

private:
    std::expected<void, DspError> carryOut(const SigmaWrite& write);
    std::expected<void, DspError> carryOut(const SigmaRead& read);
    std::expected<void, DspError> send(const SigmaWrite& write);
    std::expected<void, DspError> safeload(const SigmaWrite& write);

    IAdauBus& bus_;
    IDspDelay& delay_;
    SafeloadWriter writer_;
    SigmaPolicy policy_;
    std::vector<std::uint8_t> response_;
    bool foreign_ = false;
};

}  // namespace dsp
