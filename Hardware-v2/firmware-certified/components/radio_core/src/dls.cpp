// uses-cert: stamp-file GOLD FB80-22D0-F2E1-918C
/// @file
/// Reading of the DLS blocks.

#include "radio/dls.hpp"

#include <algorithm>

namespace radio {

namespace {

// uses-cert: stamp GOLD 5D6D-A17B-B53E-9C22
std::uint8_t byteOf(std::byte value) noexcept
{
    return std::to_integer<std::uint8_t>(value);
}

/// The toggle that the bit of the mask says.
// uses-cert: stamp GOLD 0DE9-9720-A159-3CAD
DlsToggle toggleOf(std::byte value, std::uint8_t mask) noexcept
{
    return (byteOf(value) & mask) != 0 ? DlsToggle::One : DlsToggle::Zero;
}

// uses-cert: stamp GOLD 3872-E1C6-50DA-C39F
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

// uses-cert: stamp GOLD 51C4-4047-609E-1FDD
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
// uses-cert: stamp GOLD ACD9-F26A-13FC-8364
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
// uses-cert: stamp GOLD 7711-2639-BEF8-9E19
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

// uses-cert: stamp GOLD 1E5A-1D32-00A2-332F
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

// uses-cert: stamp GOLD EDEC-19B3-C001-15A6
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
