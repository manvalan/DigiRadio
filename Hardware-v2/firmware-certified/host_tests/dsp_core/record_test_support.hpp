// uses-cert: stamp-file GOLD 80FA-7DA3-5767-45EC
/// @file
/// Damages records, or changes them and closes them again.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "dsp/record_constants.hpp"
#include "dsp/record_frame.hpp"
#include "record_test_constants.hpp"

namespace record_test {

using Bytes = std::vector<std::uint8_t>;

/// The record with another byte there and a CRC that matches again.
// uses-cert: stamp GOLD 5D55-09D2-900C-9698
inline Bytes resealed(Bytes bytes, std::size_t at, std::uint8_t value)
{
    bytes.at(at) = value;
    bytes.resize(bytes.size() - dsp::kRecordCrcBytes);
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

/// The record with the byte there damaged.
// uses-cert: stamp GOLD 6CC8-42F9-F0BB-EB4E
inline Bytes flipped(Bytes bytes, std::size_t at)
{
    bytes.at(at) ^= kFlipMask;
    return bytes;
}

/// The record without its last byte.
// uses-cert: stamp GOLD 9A2D-D0F6-ADAB-A390
inline Bytes truncated(Bytes bytes)
{
    bytes.pop_back();
    return bytes;
}

/// The record with one more payload byte and a CRC that matches.
// uses-cert: stamp GOLD 8304-887A-175D-6DFF
inline Bytes lengthened(Bytes bytes)
{
    bytes.resize(bytes.size() - dsp::kRecordCrcBytes);
    bytes.push_back(0);
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

/// Whether the codec refuses the bytes as damaged.
template <typename Codec>
// uses-cert: stamp GOLD 6CF2-E555-B8C9-7102
bool isCorrupt(const Bytes& bytes)
{
    const auto decoded = Codec::decode(bytes);
    return !decoded && decoded.error() == dsp::RecordError::Corrupt;
}

/// Whether the codec refuses the record with any one byte damaged, cut by
/// one or longer by one.
template <typename Codec>
// uses-cert: stamp GOLD CD5A-258B-2BDB-0CCE
bool refusesEveryDamage(const Bytes& record)
{
    for (std::size_t at = 0; at < record.size(); ++at) {
        if (!isCorrupt<Codec>(flipped(record, at))) {
            return false;
        }
    }
    return isCorrupt<Codec>(truncated(record)) &&
           isCorrupt<Codec>(lengthened(record));
}

}  // namespace record_test
