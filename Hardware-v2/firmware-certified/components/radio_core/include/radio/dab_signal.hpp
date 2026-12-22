// uses-cert: stamp-file GOLD 52B9-49D7-FFE1-0D6A
/// @file
/// Reading of the reply of DAB_DIGRAD_STATUS.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "radio/dab_channel.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// Radio levels of the tuned channel.
// uses-cert: stamp GOLD E979-3B74-6C00-6225
struct DabLevels {
    /// Received signal strength in dBuV.
    std::int8_t rssi;
    /// Signal to noise ratio in dB.
    core::Level<core::dB> snr{0};
    /// Carrier to noise ratio in dB.
    core::Level<core::dB> cnr{0};
};

/// State of the Fast Information Channel.
// uses-cert: stamp GOLD 30AF-4BC4-D9C6-37D1
struct DabFic {
    /// Quality from 0 to 100.
    core::Ratio<core::percent> quality{0};
    /// Blocks that failed their check since the tune.
    std::uint16_t errorCount;
    /// Errors are happening now.
    bool errors;
};

/// Whether the ensemble is received, and where.
// uses-cert: stamp GOLD EA16-3A04-699D-5889
struct DabLock {
    /// The chip has acquired the ensemble.
    bool acquired;
    /// The measures are usable: the FIC is being received (as the legacy).
    bool valid;
    /// Index of the tuned channel in the frequency list.
    DabChannelIndex tunedIndex{0};
};

/// Signal quality of the tuned DAB channel.
// uses-cert: stamp GOLD 5F52-4688-B35C-B91C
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
