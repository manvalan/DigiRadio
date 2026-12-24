// uses-cert: stamp-file GOLD 7F1B-7624-FC79-C609
/// @file
/// The way of a tuner to the chip, gated by the band it needs.
#pragma once

#include <cstdint>
#include <span>

#include "radio/band.hpp"
#include "radio/boot_status.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"
#include "radio/si_reply.hpp"
#include "radio/si_transport.hpp"
#include "radio/stc_waiter.hpp"

namespace radio {

/// Transport, boot query and STC wait of one tuner.
// uses-cert: stamp GOLD A8E0-7574-DC0C-EF95
class TunerLink {
public:
    /// The references must outlive the link; band is the one it needs.
    TunerLink(SiTransport& transport,
              const IBootStatus& boot,
              StcWaiter& stc,
              Band band) noexcept;

    /// NotBooted or WrongBand unless the band runs. Uses no bus.
    [[nodiscard]] RadioStatus requireBand() const noexcept;

    /// Sends a command and waits for CTS.
    [[nodiscard]] RadioStatus send(const SiCommand& command);

    /// Sends a command longer than a SiCommand and waits for CTS.
    [[nodiscard]] RadioStatus sendBytes(std::span<const std::uint8_t> bytes);

    /// Waits for STCINT at most timeoutMs.
    [[nodiscard]] RadioStatus waitStc(core::Delay<core::ms> timeout);

    /// One look at STCINT, without waiting.
    [[nodiscard]] RadioResult<TuneProgress> pollStc();

    /// Reads buffer.size() bytes of the reply of the last command and checks
    /// that the chip accepted it. The reply points into buffer.
    [[nodiscard]] RadioResult<SiReply> read(std::span<std::uint8_t> buffer);

    /// Sends the query, then reads as read does.
    [[nodiscard]] RadioResult<SiReply> query(const SiCommand& command,
                                             std::span<std::uint8_t> buffer);

private:
    SiTransport& transport_;
    const IBootStatus& boot_;
    StcWaiter& stc_;
    Band band_;
};

}  // namespace radio
