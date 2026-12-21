// uses-cert: stamp-file GOLD 4272-978C-E535-C829
/// @file
/// Checks of a station and of its parts.

#include "svc/station.hpp"

#include <expected>
#include <string_view>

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

// uses-cert: stamp GOLD 30FA-BE2D-BA91-67FE
std::expected<StationName, StationError> StationName::create(
    std::string_view text)
{
    if (text.empty()) {
        return std::unexpected(StationError::EmptyName);
    }
    if (text.size() > kMaxStationNameBytes) {
        return std::unexpected(StationError::NameTooLong);
    }
    return StationName(text);
}

// uses-cert: stamp GOLD D143-05E4-FD55-A61A
std::string_view StationName::text() const noexcept { return text_; }

// uses-cert: stamp GOLD 14BB-3130-4F9C-F5CE
StationName::StationName(std::string_view text) : text_(text) {}

}  // namespace svc
