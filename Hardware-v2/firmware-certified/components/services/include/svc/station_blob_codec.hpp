// uses-cert: stamp-file GOLD A751-B63B-5C34-216A
/// @file
/// Stored form of the station list: version, count, fixed-length records
/// and CRC-32.
#pragma once

#include <cstdint>
#include <vector>

#include "svc/station_list.hpp"

namespace svc {

/// Turns a station list into the bytes that are stored.
// uses-cert: stamp GOLD 3CEB-8C87-EE89-356B
class StationBlobCodec {
public:
    /// The bytes of the list.
    static std::vector<std::uint8_t> encode(const StationList& list);
};

}  // namespace svc
