// uses-cert: stamp-file GOLD 727B-AD7A-A5C6-C55E
/// @file
/// Signal quality of the tuned FM channel, read from the chip reply.
#pragma once

#include <cstdint>
#include <optional>

#include "core/quantity.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"
#include "radio/signal_types.hpp"

namespace radio {

/// What the AFC says about the carrier of the tuned channel.
// uses-cert: stamp GOLD 074E-8B27-FFAC-9BC7
struct FmCarrier {
    /// Frequency offset of the carrier.
    core::Deviation<core::ppm> offset{0};
    /// The AFC is at the end of its range.
    bool afcRail{false};
};

/// What FM_RSQ_STATUS says about the tuned channel.
// uses-cert: stamp GOLD C8FE-34F0-28D7-F6FC
struct FmSignal {
    /// Received signal strength.
    SignalStrength rssi{};
    /// Signal to noise ratio, in dB.
    core::Level<core::dB> snr{0};
    /// Multipath indicator, when the reply is long enough to carry it.
    std::optional<std::uint8_t> multipath{};
    /// Offset of the carrier and the AFC rail.
    FmCarrier carrier{};
    /// The chip holds the channel valid by its thresholds.
    SignalValidity validity{SignalValidity::Invalid};
    /// Frequency the chip is tuned to, in kHz.
    core::Frequency<core::kHz> frequency{0};
};

/// Reads a FM_RSQ_STATUS reply. NotReady or CommandRejected as the status
/// says; BadReply when the payload ends before SNR.
[[nodiscard]] RadioResult<FmSignal> parseFmRsq(const SiReply& reply) noexcept;

/// True when STCINT is set: the last tune or seek has finished.
[[nodiscard]] bool stcReached(const SiReply& reply) noexcept;

}  // namespace radio
