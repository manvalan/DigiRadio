// uses-cert: stamp-file GOLD 5FA7-DA4B-5880-FD67
/// @file
/// The station list the legacy firmware stored as JSON text.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "svc/station_list.hpp"

namespace svc {

/// Why the stored text is refused as a whole.
enum class LegacyDecodeError : std::uint8_t { Malformed };

/// What could be taken from the stored text.
// uses-cert: stamp GOLD 75F2-B8F4-A353-A07E
struct LegacyImport {
    /// The stations that meet the rules of this firmware.
    StationList list;
    /// How many did not; the count stops at its largest value.
    std::uint8_t skipped{0};
};

/// Turns the legacy text into a station list.
// uses-cert: stamp GOLD 2F8D-B4FC-DAE9-B9AC
class LegacyStationsCodec {
public:
    /// The stations of the text, or Malformed when it is too long or its
    /// structure is broken.
    [[nodiscard]] static std::expected<LegacyImport, LegacyDecodeError>
    decode(std::string_view json);
};

}  // namespace svc
