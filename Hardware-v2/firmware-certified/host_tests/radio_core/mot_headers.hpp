// uses-cert: stamp-file GOLD 77B8-B58D-ED89-E8E0
/// @file
/// Builders of the MOT headers of the host tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "slide_groups.hpp"

namespace radio_test {

/// Appends four bytes, the most significant first.
// uses-cert: stamp GOLD 3D15-8225-57EE-5442
inline void putLong(Octets& out, std::uint32_t value)
{
    putWord(out, value >> (kByteBits + kByteBits));
    putWord(out, value);
}

/// A ContentName parameter in the long form.
// uses-cert: stamp GOLD CD3B-A0BB-C2D1-5877
inline Octets nameParam(std::string_view name)
{
    Octets out;
    putByte(out, kNameShort);
    if (name.size() + 1 > kExtendedLength - 1) {
        putByte(out, kExtendedLength);
    }
    putByte(out, name.size() + 1);
    putByte(out, kLatinSet);
    const Octets text = octetsOf(name);
    out.insert(out.end(), text.begin(), text.end());
    return out;
}

/// A TriggerTime parameter in the short form.
// uses-cert: stamp GOLD 080E-1338-CCC3-F251
inline Octets timeParam(std::uint32_t word)
{
    Octets out;
    putByte(out, kTimeFour);
    putLong(out, word);
    return out;
}

/// A TriggerTime parameter with seconds.
// uses-cert: stamp GOLD B945-90F1-7300-2500
inline Octets longTimeParam(std::uint32_t word, std::uint16_t seconds)
{
    Octets out;
    putByte(out, kTimeLong);
    putByte(out, sizeof(word) + sizeof(seconds));
    putLong(out, word | kUtcLong);
    putWord(out, seconds);
    return out;
}

/// The core of a header.
// uses-cert: stamp GOLD CFAC-BBFC-D0FA-F934
struct CoreSpec {
    /// BodySize.
    std::uint32_t body{kSomeBody};
    /// ContentType.
    std::uint8_t type{kImage};
    /// ContentSubType.
    std::uint16_t subtype{kJfif};
};

/// A header: the core, with the size of the whole, and its parameters.
// uses-cert: stamp GOLD 7DE1-05A1-9C95-97A5
inline Octets headerOf(const CoreSpec& spec, const Octets& params)
{
    const std::uint32_t size = kCoreSize + params.size();
    Octets out;
    putByte(out, spec.body >> kCoreBodyShift0);
    putByte(out, spec.body >> kCoreBodyShift1);
    putByte(out, spec.body >> kCoreBodyShift2);
    putByte(out, ((spec.body & kCoreNibble) << kCoreBodyShift2) |
                     (size >> kCoreSizeShift));
    putByte(out, size >> 1);
    putByte(out, ((size & 1U) << kCoreLowShift) | (spec.type << 1) |
                     (spec.subtype >> kByteBits));
    putByte(out, spec.subtype);
    out.insert(out.end(), params.begin(), params.end());
    return out;
}

/// Two parameter lists one after the other.
// uses-cert: stamp GOLD 0C2C-B76C-540C-A716
inline Octets joined(Octets first, const Octets& second)
{
    first.insert(first.end(), second.begin(), second.end());
    return first;
}

}  // namespace radio_test
