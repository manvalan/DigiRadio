// uses-cert: stamp-file GOLD 1682-D194-FE56-5C41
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
#include "dsp/program_origin.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sigma_blocks.hpp"
#include "dsp/sigma_policy.hpp"
#include "dsp/sigma_protocol.hpp"

namespace dsp {

/// Executes one request at a time. It uses the bus, so it belongs to the
/// task that owns it.
// uses-cert: stamp GOLD 59E2-9B1E-4463-2CA3
class SigmaBridgeCore {
public:
    /// Uses the bus, the delay and the origin, which must outlive this
    /// object.
    // uses-cert: stamp GOLD 6250-48A8-5CB9-C3FE
    SigmaBridgeCore(IAdauBus& bus, IDspDelay& delay, SigmaPolicy policy,
        IProgramOrigin& origin) noexcept
        : bus_(bus), delay_(delay), writer_(bus, delay), policy_(policy),
          origin_(origin) {}

    /// Carries out the request if the policy admits it in the scope. A write
    /// that brings a foreign program marks the origin first. A large transfer
    /// goes out in blocks and a long safeload in groups of
    /// kSafeloadMaxWords words; the first failure stops it. A refused
    /// request touches no bus.
    std::expected<void, DspError> execute(
        const SigmaRequest& request, BridgeScope scope);

    /// Bytes to send back for the last request: the response of a read, a
    /// failure response if it was refused or failed, nothing for a write.
    // uses-cert: stamp GOLD 4015-46EF-0827-4A4C
    [[nodiscard]] std::span<const std::uint8_t> response() const
    {
        return response_;
    }

private:
    std::expected<void, DspError> carryOut(const SigmaWrite& write);
    std::expected<void, DspError> carryOut(const SigmaRead& read);
    std::expected<void, DspError> send(const SigmaWrite& write);
    std::expected<void, DspError> sendBlock(
        const SigmaWrite& write, const BusBlock& block);
    std::expected<void, DspError> readBlocks(
        AdauAddress first, std::span<std::uint8_t> out);

    IAdauBus& bus_;
    IDspDelay& delay_;
    SafeloadWriter writer_;
    SigmaPolicy policy_;
    IProgramOrigin& origin_;
    std::vector<std::uint8_t> response_;
};

}  // namespace dsp
