// uses-cert: stamp-file GOLD 067E-BCC5-5E29-8137
/// @file
/// Serves one client of the bridge until it goes or the bridge closes.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "dsp/bridge_controller.hpp"
#include "dsp/bridge_exchange.hpp"
#include "dsp/sigma_parser.hpp"
#include "dsp/sigma_ports.hpp"

namespace dsp {

/// Runs in the network task and never touches the bus. The protocol has no
/// answer to a write, so a write that is refused or fails ends the
/// connection; a refused read is answered with its failure.
// uses-cert: stamp GOLD 78F3-8A08-C146-6F76
class SigmaConnectionLoop {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 5A90-A797-B2B2-F978
    SigmaConnectionLoop(
        BridgeExchange& exchange, BridgeController& control) noexcept
        : exchange_(exchange), control_(control) {}

    /// Reads, parses and answers while the bridge stays Connected. The
    /// message buffer lives only as long as this call.
    void serve(ISigmaConnection& connection);

private:
    /// The connection must end.
    // uses-cert: stamp GOLD 1031-C076-DB4C-DCBA
    struct Drop {};
    using Kept = std::expected<void, Drop>;

    /// The client and what was read of its stream.
    // uses-cert: stamp GOLD F0B9-2479-BC0E-48A9
    struct Stream {
        ISigmaConnection& connection;
        SigmaFrameParser parser{};
        std::vector<std::uint8_t> chunk{};
    };

    [[nodiscard]] Kept pump(Stream& stream);
    [[nodiscard]] Kept answerAll(Stream& stream);
    [[nodiscard]] Kept answer(
        SigmaRequest request, ISigmaConnection& connection);

    BridgeExchange& exchange_;
    BridgeController& control_;
};

}  // namespace dsp
