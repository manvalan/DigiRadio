// uses-cert: stamp-file GOLD 90C9-76B4-86F8-BD90
/// @file
/// GET_PROPERTY and TEST_GET_RSSI: the commands and their replies.

#include "radio/property_reply.hpp"

#include <bit>

#include "command_bytes.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

/// The 16 bits in RESP4-5; BadReply when the reply is shorter.
// uses-cert: stamp GOLD EFCF-FF08-D118-351F
RadioResult<std::uint16_t> wordOf(const SiReply& reply) noexcept
{
    const auto payload = reply.payload();
    if (payload.size() < kWordReplyBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return readLe16(payload, 0);
}

}  // namespace

// uses-cert: stamp GOLD AC46-54A8-6FA0-70E2
SiCommand getProperty(PropertyAddress address) noexcept
{
    SiCommand command;
    command.append(kOpGetProperty);
    command.append(kGetPropertyCount);
    appendLe16(command, address.raw());
    return command;
}

// uses-cert: stamp GOLD 88A9-3646-62FC-BDCB
SiCommand testGetRssi() noexcept
{
    return withoutArguments(kOpTestGetRssi);
}

// uses-cert: stamp GOLD C9CF-9F2D-69D9-BE79
RadioResult<PropertyWord> parsePropertyReply(const SiReply& reply) noexcept
{
    return wordOf(reply).transform(
        [](std::uint16_t bits) { return PropertyWord(bits); });
}

// uses-cert: stamp GOLD C496-F32A-AEDB-05A9
RadioResult<FineRssi> parseTestRssi(const SiReply& reply) noexcept
{
    return wordOf(reply).transform([](std::uint16_t bits) {
        return FineRssi{std::bit_cast<std::int16_t>(bits)};
    });
}

}  // namespace radio
