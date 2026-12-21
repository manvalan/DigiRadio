// uses-cert: stamp-file GOLD B737-7624-3914-5270
/// @file
/// Checks of a station and of its parts.

#include "svc/station.hpp"

#include <expected>
#include <optional>
#include <string_view>
#include <utility>
#include <variant>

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

// uses-cert: stamp GOLD D651-695C-9287-2E51
std::expected<Station, StationError> Station::fm(
    std::uint32_t khz, StationName name, std::optional<PresetSlot> slot)
{
    if (!isInFmBand(khz)) {
        return std::unexpected(StationError::OutOfRange);
    }
    if (!isOnFmRaster(khz)) {
        return std::unexpected(StationError::BadStep);
    }
    return Station(Target{khz}, std::move(name), slot);
}

// uses-cert: stamp GOLD 9845-A26D-16B3-BD22
std::expected<Station, StationError> Station::dab(
    DabTarget target, StationName name, std::optional<PresetSlot> slot)
{
    if (target.freqIndex > kDabMaxFreqIndex) {
        return std::unexpected(StationError::OutOfRange);
    }
    return Station(Target{target}, std::move(name), slot);
}

// uses-cert: stamp GOLD CDCC-6DD6-C88F-BEC2
Band Station::band() const noexcept
{
    return std::holds_alternative<DabTarget>(target_) ? Band::Dab : Band::Fm;
}

// uses-cert: stamp GOLD A78F-B667-1DE1-5529
std::optional<std::uint32_t> Station::fmKhz() const noexcept
{
    if (const auto* khz = std::get_if<std::uint32_t>(&target_)) {
        return *khz;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 2A21-6033-CC1A-D300
std::optional<DabTarget> Station::dabTarget() const noexcept
{
    if (const auto* dab = std::get_if<DabTarget>(&target_)) {
        return *dab;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 0A80-3BA5-1C0C-4FD1
std::string_view Station::name() const noexcept { return name_.text(); }

// uses-cert: stamp GOLD E29B-9460-B710-81E8
std::optional<PresetSlot> Station::presetSlot() const noexcept
{
    return slot_;
}

// uses-cert: stamp GOLD E63B-CDA1-0A55-480E
Station::Station(Target target, StationName name,
                 std::optional<PresetSlot> slot)
    : target_(std::move(target)), name_(std::move(name)), slot_(slot)
{
}

}  // namespace svc
