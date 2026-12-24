// uses-cert: stamp-file GOLD 2480-AFA0-5B17-2B6A
/// @file
/// Reading of the MSC data groups.

#include "radio/msc_group.hpp"

namespace radio {

namespace {

// uses-cert: stamp GOLD CD92-4929-6B9C-B2EA
std::uint8_t byteOf(std::byte value) noexcept
{
    return std::to_integer<std::uint8_t>(value);
}

/// Two bytes, the most significant first.
// uses-cert: stamp GOLD 599C-0D81-105D-13EF
std::uint16_t wordAt(std::span<const std::byte> bytes,
                     std::size_t at) noexcept
{
    return static_cast<std::uint16_t>((byteOf(bytes[at]) << kMscByteBits) |
                                      byteOf(bytes[at + 1]));
}

// uses-cert: stamp GOLD F977-DEB4-8550-930A
std::uint16_t crcShifted(std::uint16_t crc) noexcept
{
    const auto shifted = static_cast<std::uint16_t>(crc << 1);
    return (crc & kMscCrcTopBit) != 0
               ? static_cast<std::uint16_t>(shifted ^ kMscCrcPolynomial)
               : shifted;
}

// uses-cert: stamp GOLD 38C9-C4F0-8852-120E
std::uint16_t crcOf(std::span<const std::byte> bytes) noexcept
{
    std::uint16_t crc = kMscCrcPreset;
    for (const std::byte each : bytes) {
        crc = static_cast<std::uint16_t>(crc ^
                                         (byteOf(each) << kMscByteBits));
        for (unsigned bit = 0; bit < kMscByteBits; ++bit) {
            crc = crcShifted(crc);
        }
    }
    return static_cast<std::uint16_t>(~crc);
}

/// Whether the flags promise the CRC, the segment field and the user
/// access field.
// uses-cert: stamp GOLD 6D19-1E09-364D-9C6E
bool hasMotFlags(std::uint8_t flags) noexcept
{
    constexpr std::uint8_t kNeeded =
        kMscCrcFlag | kMscSegmentFlag | kMscUserAccessFlag;
    return (flags & kNeeded) == kNeeded;
}

/// What lies between the header, with its extension, and the CRC.
// uses-cert: stamp GOLD 8961-DBF1-65B1-722E
RadioResult<std::span<const std::byte>> sessionOf(
    std::span<const std::byte> group) noexcept
{
    if (group.size() < kMscHeaderBytes || !hasMotFlags(byteOf(group[0])) ||
        !mscCrcMatches(group)) {
        return std::unexpected(RadioError::BadReply);
    }
    const bool extended = (byteOf(group[0]) & kMscExtensionFlag) != 0;
    const std::size_t head =
        kMscHeaderBytes + (extended ? kMscExtensionBytes : 0);
    if (group.size() < head + kMscCrcBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return group.subspan(head, group.size() - head - kMscCrcBytes);
}

/// Length of the user access field; BadReply unless it holds a TransportId
/// that fits.
// uses-cert: stamp GOLD 7E8C-A8A9-C3AF-5C8F
RadioResult<std::size_t> accessBytes(
    std::span<const std::byte> session) noexcept
{
    if (session.size() < kMscSessionFixedBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    const std::uint8_t access = byteOf(session[kMscSegmentFieldBytes]);
    const std::size_t length = access & kMscAccessLengthMask;
    if ((access & kMscTransportIdFlag) == 0 ||
        length < kMscTransportIdBytes ||
        session.size() < kMscSessionFixedBytes + length) {
        return std::unexpected(RadioError::BadReply);
    }
    return length;
}

/// The segment behind its segmentation header, whose size must match.
// uses-cert: stamp GOLD 60D6-01F6-09A2-3F7D
RadioResult<std::span<const std::byte>> segmentOf(
    std::span<const std::byte> data) noexcept
{
    if (data.size() < kMotSegmentationBytes ||
        (wordAt(data, 0) & kMotSegmentSizeMask) !=
            data.size() - kMotSegmentationBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return data.subspan(kMotSegmentationBytes);
}

/// Segment number, Last bit, TransportId and segment of the session.
// uses-cert: stamp GOLD CE11-BB2D-CD76-6216
RadioResult<MscGroup> readSession(MotGroupType type,
                                  std::span<const std::byte> session) noexcept
{
    const auto length = accessBytes(session);
    if (!length) {
        return std::unexpected(length.error());
    }
    const std::uint16_t field = wordAt(session, 0);
    const auto number = SegmentNumber::make(field & kMscNumberMask);
    const auto segment =
        segmentOf(session.subspan(kMscSessionFixedBytes + *length));
    if (!number || !segment) {
        return std::unexpected(RadioError::BadReply);
    }
    return MscGroup{type, *number,
                    (field & kMscLastBit) != 0 ? SegmentEnd::Last
                                               : SegmentEnd::More,
                    TransportId{wordAt(session, kMscSessionFixedBytes)},
                    *segment};
}

}  // namespace

// uses-cert: stamp GOLD CE27-78C6-33A0-6463
bool mscCrcMatches(std::span<const std::byte> group) noexcept
{
    if (group.size() < kMscCrcBytes) {
        return false;
    }
    const std::size_t covered = group.size() - kMscCrcBytes;
    return crcOf(group.first(covered)) == wordAt(group, covered);
}

// uses-cert: stamp GOLD 285A-764A-F28B-EC0C
RadioResult<MscGroup> parseMscGroup(
    std::span<const std::byte> group) noexcept
{
    const auto session = sessionOf(group);
    if (!session) {
        return std::unexpected(session.error());
    }
    const auto type = static_cast<MotGroupType>(byteOf(group[0]) &
                                                kMscTypeMask);
    if (type != MotGroupType::Header && type != MotGroupType::Body) {
        return std::unexpected(RadioError::BadReply);
    }
    return readSession(type, *session);
}

}  // namespace radio
