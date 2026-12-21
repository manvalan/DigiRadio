// uses-cert: stamp-file GOLD E6C2-21E7-B9EB-FAA3
/// @file
/// Reading of the reply of DAB_DIGRAD_STATUS.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// Radio levels of the tuned channel.
// uses-cert: stamp GOLD AE40-6B3E-5045-C4A5
struct DabLevels {
    /// Received signal strength in dBuV.
    std::int8_t rssi;
    /// Signal to noise ratio in dB.
    std::int8_t snr;
    /// Carrier to noise ratio in dB.
    std::uint8_t cnr;
};

/// State of the Fast Information Channel.
// uses-cert: stamp GOLD F968-5BD4-752C-62BA
struct DabFic {
    /// Quality from 0 to 100.
    std::uint8_t quality;
    /// Blocks that failed their check since the tune.
    std::uint16_t errorCount;
    /// Errors are happening now.
    bool errors;
};

/// Whether the ensemble is received, and where.
// uses-cert: stamp GOLD AA32-566B-34D6-F3D8
struct DabLock {
    /// The chip has acquired the ensemble.
    bool acquired;
    /// The measures are usable: the FIC is being received (as the legacy).
    bool valid;
    /// Index of the tuned channel in the frequency list.
    std::uint8_t tunedIndex;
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
