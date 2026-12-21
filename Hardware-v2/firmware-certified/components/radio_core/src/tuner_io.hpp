// uses-cert: stamp-file GOLD A2A4-AA55-0261-976E
/// @file
/// One query of the chip, shared by the tuners.
#pragma once

#include <cstdint>
#include <span>

#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"
#include "radio/si_reply.hpp"
#include "radio/si_transport.hpp"

namespace radio {

/// Sends the query, reads buffer.size() bytes of reply and checks that the
/// chip accepted it. The reply points into buffer.
[[nodiscard]] RadioResult<SiReply> querySi(SiTransport& transport,
                                           const SiCommand& query,
                                           std::span<std::uint8_t> buffer);

}  // namespace radio
