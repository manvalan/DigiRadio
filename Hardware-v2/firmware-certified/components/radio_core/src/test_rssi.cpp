// uses-cert: stamp-file GOLD F2D7-3977-6DB8-AE24
/// @file
/// TEST_GET_RSSI: the command and its reply.

#include "radio/test_rssi.hpp"

#include <array>
#include <bit>

#include "command_bytes.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

/// Bytes read for the reply: the lead-in, the status and RESP4-5.
constexpr std::size_t kTestRssiReplyBytes =
    kReplyLeadInBytes + kStatusBytes + kTestRssiPayloadBytes;

}  // namespace

// uses-cert: stamp GOLD 104E-F1AA-8E29-3084
SiCommand testGetRssi() noexcept
{
    return withoutArguments(kOpTestGetRssi);
}

// uses-cert: stamp GOLD DF1B-163F-D57B-7D62
RadioResult<FineRssi> parseTestRssi(const SiReply& reply) noexcept
{
    const auto payload = reply.payload();
    if (payload.size() < kTestRssiPayloadBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return FineRssi{std::bit_cast<std::int16_t>(readLe16(payload, 0))};
}

// uses-cert: stamp GOLD 84F3-67B2-0505-B13A
RadioResult<FineRssi> readTestRssi(TunerLink& link)
{
    std::array<std::uint8_t, kTestRssiReplyBytes> buffer{};
    return link.requireBand()
        .and_then([&] { return link.query(testGetRssi(), buffer); })
        .and_then([](const SiReply& reply) { return parseTestRssi(reply); });
}

}  // namespace radio
