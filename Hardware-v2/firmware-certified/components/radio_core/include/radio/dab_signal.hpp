// uses-cert: stamp-file GOLD 9C35-1427-B4A9-C5B3
/// @file
/// Reading of the reply of DAB_DIGRAD_STATUS.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "radio/dab_channel.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"
#include "radio/signal_types.hpp"

namespace radio {

/// Radio levels of the tuned channel.
// uses-cert: stamp GOLD 8691-2E1B-0F61-4FBA
struct DabLevels {
    /// Received signal strength.
    SignalStrength rssi;
    /// Signal to noise ratio in dB.
    core::Level<core::dB> snr{0};
    /// Carrier to noise ratio in dB.
    core::Level<core::dB> cnr{0};
};

/// State of the Fast Information Channel.
// uses-cert: stamp GOLD 8525-D75B-B259-BF7F
struct DabFic {
    /// Quality from 0 to 100.
    core::Ratio<core::percent> quality{0};
    /// Blocks that failed their check since the tune.
    std::uint16_t errorCount;
    /// Errors are happening now.
    bool errors;
};

/// Whether the ensemble is received, and where.
// uses-cert: stamp GOLD A650-3A81-72A9-6273
struct DabLock {
    /// The chip has acquired the ensemble.
    Acquisition acquisition;
    /// The measures are usable: the FIC is being received (as the legacy).
    SignalValidity validity;
    /// Index of the tuned channel in the frequency list.
    DabChannelIndex tunedIndex{0};
};

/// Signal quality of the tuned DAB channel.
// uses-cert: stamp GOLD A150-6B94-A813-12D8
struct DabSignal {
    /// Radio levels.
    DabLevels levels;
    /// Fast Information Channel.
    DabFic fic;
    /// Lock state.
    DabLock lock;
};

/// Reads a DAB_DIGRAD_STATUS reply; BadReply when it is too short. The
/// caller checks reply.accepted() first.
[[nodiscard]] RadioResult<DabSignal> parseDigradStatus(
    const SiReply& reply) noexcept;

}  // namespace radio
