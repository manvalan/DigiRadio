// uses-cert: stamp-file GOLD 2A8E-D2CA-CE8E-254B
/// @file
/// GET_PROPERTY and TEST_GET_RSSI: the commands and their replies.
#pragma once

#include <cstdint>

#include "radio/property_address.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// RSSI of TEST_GET_RSSI: signed 8.8, in 1/256 dBuV.
// uses-cert: stamp GOLD 1AB0-FDE3-13DD-047C
struct FineRssi {
    /// The value, 256 to one dBuV.
    std::int16_t q8;
};

/// GET_PROPERTY of one property (AN649 p. 24): COUNT 1, then the id.
[[nodiscard]] SiCommand getProperty(PropertyAddress address) noexcept;

/// TEST_GET_RSSI of the tuned frequency (AN649 pp. 63 and 212).
[[nodiscard]] SiCommand testGetRssi() noexcept;

/// The value in RESP4-5; BadReply when the reply is shorter.
[[nodiscard]] RadioResult<PropertyWord> parsePropertyReply(
    const SiReply& reply) noexcept;

/// The RSSI in RESP4-5; BadReply when the reply is shorter.
[[nodiscard]] RadioResult<FineRssi> parseTestRssi(
    const SiReply& reply) noexcept;

}  // namespace radio
