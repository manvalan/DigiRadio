// uses-cert: stamp-file GOLD 84EA-54B6-93AC-897E
/// @file
/// Signal quality of the tuned FM channel, read from the chip reply.
#pragma once

#include <cstdint>
#include <optional>

#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// What FM_RSQ_STATUS says about the tuned channel.
// uses-cert: stamp GOLD 41C0-DBD1-5866-BBB4
struct FmSignal {
    /// Received signal strength, in dBuV.
    std::int8_t rssiDbuv;
    /// Signal to noise ratio, in dB.
    std::int8_t snrDb;
    /// Multipath indicator, when the reply is long enough to carry it.
    std::optional<std::uint8_t> multipath;
    /// Frequency offset of the carrier, in ppm.
    std::int16_t freqOffsetPpm;
    /// The chip holds the channel valid by its thresholds.
    bool valid;
    /// The AFC is at the end of its range.
    bool afcRail;
    /// Frequency the chip is tuned to, in kHz.
    std::uint32_t frequencyKhz;
};

/// Reads a FM_RSQ_STATUS reply. NotReady or CommandRejected as the status
/// says; BadReply when the payload ends before SNR.
[[nodiscard]] RadioResult<FmSignal> parseFmRsq(const SiReply& reply) noexcept;

/// True when STCINT is set: the last tune or seek has finished.
[[nodiscard]] bool stcReached(const SiReply& reply) noexcept;

}  // namespace radio
