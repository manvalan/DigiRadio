// uses-cert: stamp-file GOLD F67B-41FE-A9AC-C590
/// @file
/// Builders of the MSC data groups of the host tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "slide_test_constants.hpp"

namespace radio_test {

using Octets = std::vector<std::byte>;

/// Appends the low byte of the value.
// uses-cert: stamp GOLD E990-DFD1-FB9D-F98E
inline void putByte(Octets& out, unsigned value)
{
    out.push_back(static_cast<std::byte>(value & kByteMask));
}

/// Appends two bytes, the most significant first.
// uses-cert: stamp GOLD 95D6-F932-C736-2575
inline void putWord(Octets& out, unsigned value)
{
    putByte(out, value >> kByteBits);
    putByte(out, value);
}

/// The bytes of a text.
// uses-cert: stamp GOLD 817B-55A2-B2DA-A4E9
inline Octets octetsOf(std::string_view text)
{
    Octets out;
    for (const char each : text) {
        putByte(out, static_cast<unsigned char>(each));
    }
    return out;
}

/// The CRC of a data group, written apart from the one under test.
// uses-cert: stamp GOLD 3228-E908-DEB6-AD3B
inline std::uint16_t groupCrc(std::span<const std::byte> bytes)
{
    std::uint16_t crc = kGroupCrcPreset;
    for (const std::byte each : bytes) {
        crc ^= static_cast<std::uint16_t>(std::to_integer<unsigned>(each)
                                          << kByteBits);
        for (unsigned bit = 0; bit < kByteBits; ++bit) {
            const bool top = (crc & kGroupCrcTop) != 0;
            crc = static_cast<std::uint16_t>(crc << 1);
            crc ^= top ? kGroupCrcPolynomial : 0;
        }
    }
    return static_cast<std::uint16_t>(~crc);
}

/// The group with its CRC at the end.
// uses-cert: stamp GOLD 5E1D-781E-EBF2-8190
inline Octets sealed(Octets group)
{
    putWord(group, groupCrc(group));
    return group;
}

/// What one group says.
// uses-cert: stamp GOLD 7401-1E3E-4584-4B78
struct GroupSpec {
    /// Data group type.
    std::uint8_t type{kTypeBody};
    /// Segment number.
    std::uint16_t number{0};
    /// The Last bit.
    bool last{true};
    /// TransportId.
    std::uint16_t id{kTransport};
    /// Flags of the header.
    std::uint8_t flags{kGroupFlags};
};

/// Header, session and segmentation header in front of the segment.
// uses-cert: stamp GOLD CE91-27AC-BD91-DB0D
inline Octets unsealedOf(const GroupSpec& spec, const Octets& segment)
{
    Octets out;
    putByte(out, spec.flags | spec.type);
    putByte(out, 0);
    if ((spec.flags & kGroupExtensionFlag) != 0) {
        putWord(out, 0);
    }
    putWord(out, spec.number | (spec.last ? kGroupLastBit : 0));
    putByte(out, kGroupAccess);
    putWord(out, spec.id);
    putWord(out, segment.size());
    out.insert(out.end(), segment.begin(), segment.end());
    return out;
}

/// A whole data group.
// uses-cert: stamp GOLD 989A-97C5-E12B-3FDA
inline Octets groupOf(const GroupSpec& spec, const Octets& segment)
{
    return sealed(unsealedOf(spec, segment));
}

}  // namespace radio_test
