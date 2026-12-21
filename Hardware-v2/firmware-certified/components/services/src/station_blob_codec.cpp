// uses-cert: stamp-file GOLD 9708-7A31-4098-814A
/// @file
/// Byte layout of the stored station list.

#include "svc/station_blob_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "ble_maint/crc32.hpp"
#include "svc/station_constants.hpp"

namespace svc {

namespace {

/// Appends the value as little-endian bytes.
// uses-cert: stamp GOLD C198-DEBF-38A9-5838
void appendWord(std::vector<std::uint8_t>& out, std::uint32_t value)
{
    for (std::size_t index = 0; index < kStationBlobWordBytes; ++index) {
        out.push_back(static_cast<std::uint8_t>(
            value >> (index * kStationBlobByteBits)));
    }
}

}  // namespace

// uses-cert: stamp GOLD 764E-5080-25CA-4B8A
std::vector<std::uint8_t> StationBlobCodec::encode(const StationList& list)
{
    std::vector<std::uint8_t> bytes{
        kStationBlobVersion,
        static_cast<std::uint8_t>(list.stations().size())};
    appendWord(bytes, ble_maint::crc32(bytes));
    return bytes;
}

}  // namespace svc
