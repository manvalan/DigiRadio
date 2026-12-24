// uses-cert: stamp-file GOLD 549C-F29C-00CF-3EAB
/// @file
/// Reading of the DLS blocks.

#include "radio/dls.hpp"

#include <algorithm>

namespace radio {

namespace {

// uses-cert: stamp GOLD 50FB-A223-4553-6894
std::uint8_t byteOf(std::byte value) noexcept
{
    return std::to_integer<std::uint8_t>(value);
}

/// The toggle that the bit of the mask says.
// uses-cert: stamp GOLD 367B-D601-B0F9-4127
DlsToggle toggleOf(std::byte value, std::uint8_t mask) noexcept
{
    return (byteOf(value) & mask) != 0 ? DlsToggle::One : DlsToggle::Zero;
}

// uses-cert: stamp GOLD 6836-BC6F-7D47-5272
RadioResult<DlsBlock> messageOf(std::span<const std::byte> payload) noexcept
{
    const auto body = payload.subspan(kDlsPrefixBytes);
    const auto charset =
        makeDabCharset(byteOf(payload[1]) >> kDlsCharsetShift);
    if (body.size() > kDlsMaxBytes || !charset) {
        return std::unexpected(RadioError::BadReply);
    }
    DlsMessage message;
    message.toggle = toggleOf(payload[0], kDlsToggleBit);
    message.charset = *charset;
    message.bytes.size = body.size();
    std::ranges::copy(body, message.bytes.items.begin());
    return message;
}

// uses-cert: stamp GOLD 656D-76EA-E7BA-9F1B
DlPlusTag tagOf(std::span<const std::byte> bytes) noexcept
{
    const auto field = [&](std::size_t at) {
        return static_cast<std::uint8_t>(byteOf(bytes[at]) &
                                         kDlPlusFieldMask);
    };
    return {static_cast<DlPlusContentType>(field(kDlPlusTypeAt)),
            static_cast<CharPosition>(field(kDlPlusStartAt)),
            static_cast<CharCount>(field(kDlPlusLengthAt))};
}

/// The command of the first byte, without its tags.
// uses-cert: stamp GOLD 63D5-F766-EB5E-A97F
DlPlusCommand headOf(std::byte link, std::uint8_t first) noexcept
{
    DlPlusCommand command;
    command.link = toggleOf(link, kDlsLinkBit);
    command.item = (first & kDlPlusItemToggleBit) != 0 ? ItemToggle::One
                                                       : ItemToggle::Zero;
    command.running = (first & kDlPlusRunningBit) != 0
                          ? ItemRunning::Running
                          : ItemRunning::Stopped;
    command.tags.size =
        static_cast<std::size_t>(first & kDlPlusCountMask) + 1;
    return command;
}

/// The DL Plus command after the prefix: its first byte and the tags.
// uses-cert: stamp GOLD 8E32-CE47-0554-A748
RadioResult<DlsBlock> plusOf(std::span<const std::byte> payload) noexcept
{
    const auto body = payload.subspan(kDlsPrefixBytes);
    if (body.empty() ||
        byteOf(body[0]) >> kDlPlusCidShift != kDlPlusTagsCid) {
        return std::unexpected(RadioError::BadReply);
    }
    DlPlusCommand command = headOf(payload[1], byteOf(body[0]));
    if (body.size() - 1 < command.tags.size * kDlPlusTagBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    for (std::size_t index = 0; index < command.tags.size; ++index) {
        command.tags.items[index] =
            tagOf(body.subspan(1 + index * kDlPlusTagBytes));
    }
    return command;
}

// uses-cert: stamp GOLD FD6F-52AA-82A0-E06B
RadioResult<DlsBlock> commandOf(std::span<const std::byte> payload) noexcept
{
    const std::uint8_t code = byteOf(payload[0]) & kDlsCommandMask;
    if (code == kDlsCommandRemove) {
        return DlsRemove{};
    }
    if (code == kDlsCommandPlus) {
        return plusOf(payload);
    }
    return std::unexpected(RadioError::BadReply);
}

}  // namespace

// uses-cert: stamp GOLD 4741-0750-C988-0270
RadioResult<DlsBlock> parseDlsBlock(
    std::span<const std::byte> payload) noexcept
{
    if (payload.size() < kDlsPrefixBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    if ((byteOf(payload[0]) & kDlsCommandFlag) != 0) {
        return commandOf(payload);
    }
    return messageOf(payload);
}

}  // namespace radio
