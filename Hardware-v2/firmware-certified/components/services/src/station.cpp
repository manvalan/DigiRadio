// uses-cert: stamp-file GOLD F4B0-1E6D-0ECE-47FF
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

// uses-cert: stamp GOLD 858D-3990-C77B-7A2D
std::expected<void, StationError> checkFmKhz(std::uint32_t khz) noexcept
{
    if (!isInFmBand(khz)) {
        return std::unexpected(StationError::OutOfRange);
    }
    if (!isOnFmRaster(khz)) {
        return std::unexpected(StationError::BadStep);
    }
    return {};
}

// uses-cert: stamp GOLD ACD5-08D7-4A1E-A468
std::expected<void, StationError> checkDabTarget(
    const DabTarget& target) noexcept
{
    if (target.freqIndex > kDabMaxFreqIndex) {
        return std::unexpected(StationError::OutOfRange);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 9800-B14D-E586-C953
std::expected<void, StationError> checkTuneTarget(const TuneTarget& target)
{
    if (const auto* khz = std::get_if<std::uint32_t>(&target)) {
        return checkFmKhz(*khz);
    }
    return checkDabTarget(std::get<DabTarget>(target));
}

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

// uses-cert: stamp GOLD BC88-451A-ACDD-A35E
std::expected<Station, StationError> Station::fm(
    std::uint32_t khz, StationName name, std::optional<PresetSlot> slot)
{
    if (const auto checked = checkTuneTarget(khz); !checked) {
        return std::unexpected(checked.error());
    }
    return Station(TuneTarget{khz}, std::move(name), slot);
}

// uses-cert: stamp GOLD C946-952C-462A-FD70
std::expected<Station, StationError> Station::dab(
    DabTarget target, StationName name, std::optional<PresetSlot> slot)
{
    if (const auto checked = checkTuneTarget(target); !checked) {
        return std::unexpected(checked.error());
    }
    return Station(TuneTarget{target}, std::move(name), slot);
}

// uses-cert: stamp GOLD 90EA-353D-78C3-305B
Band Station::band() const noexcept
{
    return std::holds_alternative<DabTarget>(target_) ? Band::Dab : Band::Fm;
}

// uses-cert: stamp GOLD C5C7-9BEF-754C-15BF
std::optional<std::uint32_t> Station::fmKhz() const noexcept
{
    if (const auto* khz = std::get_if<std::uint32_t>(&target_)) {
        return *khz;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD A22F-7B90-1DC5-0AEA
std::optional<DabTarget> Station::dabTarget() const noexcept
{
    if (const auto* dab = std::get_if<DabTarget>(&target_)) {
        return *dab;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 3D77-FAB3-DA32-1660
TuneTarget Station::tuneTarget() const noexcept { return target_; }

// uses-cert: stamp GOLD 4FF3-0088-CE83-1A0B
std::string_view Station::name() const noexcept { return name_.text(); }

// uses-cert: stamp GOLD 8642-B313-F66B-F413
std::optional<PresetSlot> Station::presetSlot() const noexcept
{
    return slot_;
}

// uses-cert: stamp GOLD EEEF-5FFC-A0B3-54EF
bool Station::sameTuneTarget(const Station& other) const noexcept
{
    return target_ == other.target_;
}

// uses-cert: stamp GOLD 9623-2A41-77C2-8E4D
Station::Station(TuneTarget target, StationName name,
                 std::optional<PresetSlot> slot)
    : target_(std::move(target)), name_(std::move(name)), slot_(slot)
{
}

}  // namespace svc
