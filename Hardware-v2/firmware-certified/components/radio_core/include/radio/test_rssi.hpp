// uses-cert: stamp-file GOLD 2ADB-2E4A-DC24-0BEF
/// @file
/// TEST_GET_RSSI: the fine RSSI of the tuned frequency, for the curve of the
/// antenna (from the trial image of PR 362: the command and its reading
/// only).
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"
#include "radio/si_reply.hpp"
#include "radio/tuner_link.hpp"

namespace radio {

/// RSSI of TEST_GET_RSSI: signed 8.8, in 1/256 dBuV.
// uses-cert: stamp GOLD A4C6-ED82-3220-8F7F
struct FineRssi {
    /// The value, 256 to one dBuV.
    std::int16_t q8;

    /// Same value.
    [[nodiscard]] constexpr bool operator==(const FineRssi&) const noexcept =
        default;
};

/// TEST_GET_RSSI of the tuned frequency (AN649 pp. 63 and 212): the opcode
/// and a zero ARG1.
[[nodiscard]] SiCommand testGetRssi() noexcept;

/// The RSSI in RESP4-5; BadReply when the reply is shorter.
[[nodiscard]] RadioResult<FineRssi> parseTestRssi(
    const SiReply& reply) noexcept;

/// Sends TEST_GET_RSSI over the link and reads it. NotBooted or WrongBand,
/// without using the bus, unless the band of the link runs.
[[nodiscard]] RadioResult<FineRssi> readTestRssi(TunerLink& link);

}  // namespace radio
