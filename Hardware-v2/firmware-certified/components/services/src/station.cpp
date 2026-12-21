// uses-cert: stamp-file GOLD 20D1-CB3E-EB92-BA56
/// @file
/// Checks of a station and of its parts.

#include "svc/station.hpp"

#include <expected>
#include <optional>
#include <string_view>
#include <utility>

#include "svc/station_constants.hpp"

namespace svc {

namespace {

// uses-cert: stamp GOLD 6D14-F0F1-697A-F74C
bool isInFmBand(std::uint32_t khz) noexcept
{
    return khz >= kFmMinKhz && khz <= kFmMaxKhz;
}

// uses-cert: stamp GOLD ED88-A639-B138-D3D8
bool isOnFmRaster(std::uint32_t khz) noexcept
{
    return (khz - kFmMinKhz) % kFmStepKhz == 0;
}

}  // namespace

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

// uses-cert: stamp GOLD 1272-28E1-7D95-D61F
std::expected<Station, StationError> Station::fm(
    std::uint32_t khz, StationName name, std::optional<PresetSlot> slot)
{
    if (!isInFmBand(khz)) {
        return std::unexpected(StationError::OutOfRange);
    }
    if (!isOnFmRaster(khz)) {
        return std::unexpected(StationError::BadStep);
    }
    return Station(khz, std::move(name), slot);
}

// uses-cert: stamp GOLD DFE3-410C-BD75-87EA
Band Station::band() const noexcept { return Band::Fm; }

// uses-cert: stamp GOLD AFF8-A50D-1AB5-D972
std::optional<std::uint32_t> Station::fmKhz() const noexcept { return khz_; }

// uses-cert: stamp GOLD 001B-1B42-46CD-2070
std::string_view Station::name() const noexcept { return name_.text(); }

// uses-cert: stamp GOLD DADA-4C00-6C89-7ADA
std::optional<PresetSlot> Station::presetSlot() const noexcept
{
    return slot_;
}

// uses-cert: stamp GOLD DC4E-A7CD-9EB5-6270
Station::Station(std::uint32_t khz, StationName name,
                 std::optional<PresetSlot> slot)
    : khz_(khz), name_(std::move(name)), slot_(slot)
{
}

}  // namespace svc
