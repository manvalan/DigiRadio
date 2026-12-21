// uses-cert: stamp-file GOLD DE62-7D4B-DB5F-B7B5
/// @file
/// Stored form of the station list: version, count, fixed-length records
/// and CRC-32.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "svc/station_list.hpp"

namespace svc {

/// Why stored bytes are not a station list.
enum class StationBlobError : std::uint8_t { UnknownVersion, Corrupt };

/// Turns a station list into the bytes that are stored.
// uses-cert: stamp GOLD 9599-03A6-0052-2AA3
class StationBlobCodec {
public:
    /// The bytes of the list.
    static std::vector<std::uint8_t> encode(const StationList& list);

    /// The whole list held by the bytes, or why they are refused.
    static std::expected<StationList, StationBlobError> decode(
        std::span<const std::uint8_t> bytes);
};

}  // namespace svc
