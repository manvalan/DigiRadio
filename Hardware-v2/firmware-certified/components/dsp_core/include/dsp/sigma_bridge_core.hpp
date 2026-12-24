// uses-cert: stamp-file GOLD 38A2-2312-631D-AB0D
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
// uses-cert: stamp GOLD 5D8D-1253-E178-D36B
class SigmaBridgeCore {
public:
    /// Uses the bus, the delay and the origin, which must outlive this
    /// object.
    // uses-cert: stamp GOLD B064-5F1E-C129-098E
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
    // uses-cert: stamp GOLD C843-E205-25E9-1340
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
