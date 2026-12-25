// uses-cert: stamp-file GOLD 9D2F-13FB-604C-F324
/// @file
/// Damages records, or changes them and closes them again.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "dsp/record_constants.hpp"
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

}  // namespace record_test
