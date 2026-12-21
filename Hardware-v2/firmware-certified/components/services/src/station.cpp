// uses-cert: stamp-file GOLD 4927-97BB-DB67-07F4
/// @file
/// Checks of a station and of its parts.

#include "svc/station.hpp"

#include <expected>

#include "svc/station_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 2562-3FE4-035D-4DD9
std::expected<PresetSlot, StationError> PresetSlot::create(int number)
{
    if (number < kMinPresetSlot || number > kMaxPresetSlot) {
        return std::unexpected(StationError::BadSlot);
    }
    return PresetSlot(number);
}

// uses-cert: stamp GOLD 0070-419A-26CE-6E9E
int PresetSlot::number() const noexcept { return number_; }

// uses-cert: stamp GOLD 7B71-AF9F-8FA7-ECDF
PresetSlot::PresetSlot(int number) : number_(number) {}

}  // namespace svc
