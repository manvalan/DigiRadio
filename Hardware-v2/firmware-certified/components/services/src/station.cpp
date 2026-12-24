// uses-cert: stamp-file GOLD 9E9C-C4AD-0A7E-DE15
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

// uses-cert: stamp GOLD B210-0DF9-207C-9BAA
bool isInFmBand(core::Frequency<core::kHz> frequency) noexcept
{
    return frequency >= kFmMin && frequency <= kFmMax;
}

// uses-cert: stamp GOLD F407-1273-AB8A-E8BA
bool isOnFmRaster(core::Frequency<core::kHz> frequency) noexcept
{
    return (frequency - kFmMin).value() % kFmStep.value() == 0;
}

// uses-cert: stamp GOLD D970-7545-32E4-18A3
std::expected<void, StationError> checkFm(
    core::Frequency<core::kHz> frequency) noexcept
{
    if (!isInFmBand(frequency)) {
        return std::unexpected(StationError::OutOfRange);
    }
    if (!isOnFmRaster(frequency)) {
        return std::unexpected(StationError::BadStep);
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 49FD-F0AA-5E60-9D02
std::expected<void, StationError> checkTuneTarget(const TuneTarget& target)
{
    if (const auto* fm = std::get_if<core::Frequency<core::kHz>>(&target)) {
        return checkFm(*fm);
    }
    // A DabTarget holds a channel that exists.
    return {};
}

// uses-cert: stamp GOLD 28F6-1AC3-9481-454B
std::expected<PresetSlot, StationError> PresetSlot::make(int number)
{
    if (number < kMinPresetSlot || number > kMaxPresetSlot) {
        return std::unexpected(StationError::BadSlot);
    }
    return PresetSlot(number);
}

// uses-cert: stamp GOLD B638-8F89-8665-08D3
int PresetSlot::number() const noexcept { return number_; }

// uses-cert: stamp GOLD 9680-08F7-C18B-030F
PresetSlot::PresetSlot(int number) : number_(number) {}

// uses-cert: stamp GOLD D04D-1034-6BC7-A45D
std::expected<StationName, StationError> StationName::make(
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

// uses-cert: stamp GOLD 2146-352B-931E-DB7A
std::string_view StationName::text() const noexcept { return text_; }

// uses-cert: stamp GOLD A687-EBA1-3E2C-1AED
StationName::StationName(std::string_view text) : text_(text) {}

// uses-cert: stamp GOLD B3F1-B452-72B6-674D
std::expected<Station, StationError> Station::fm(
    core::Frequency<core::kHz> frequency, StationName name,
    std::optional<PresetSlot> slot)
{
    if (const auto checked = checkTuneTarget(frequency); !checked) {
        return std::unexpected(checked.error());
    }
    return Station(TuneTarget{frequency}, std::move(name), slot);
}

// uses-cert: stamp GOLD D762-EEE5-EF2F-D3C1
std::expected<Station, StationError> Station::dab(
    DabTarget target, StationName name, std::optional<PresetSlot> slot)
{
    if (const auto checked = checkTuneTarget(target); !checked) {
        return std::unexpected(checked.error());
    }
    return Station(TuneTarget{target}, std::move(name), slot);
}

// uses-cert: stamp GOLD 4E39-221B-E3AE-1BB5
radio::Band Station::band() const noexcept
{
    return std::holds_alternative<DabTarget>(target_) ? radio::Band::Dab
                                                      : radio::Band::Fm;
}

std::optional<core::Frequency<core::kHz>>
// uses-cert: stamp GOLD B8FD-BC64-F6A6-34DF
Station::fmFrequency() const noexcept
{
    if (const auto* fm =
            std::get_if<core::Frequency<core::kHz>>(&target_)) {
        return *fm;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD D4FB-04E3-D978-EF34
std::optional<DabTarget> Station::dabTarget() const noexcept
{
    if (const auto* dab = std::get_if<DabTarget>(&target_)) {
        return *dab;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD AE05-2FDA-F9BB-A380
TuneTarget Station::tuneTarget() const noexcept { return target_; }

// uses-cert: stamp GOLD 5D53-DC02-5346-AD7F
std::string_view Station::name() const noexcept { return name_.text(); }

// uses-cert: stamp GOLD 0733-FC2B-64EE-0B04
std::optional<PresetSlot> Station::presetSlot() const noexcept
{
    return slot_;
}

// uses-cert: stamp GOLD 5985-AB7A-EAF4-5166
bool Station::sameTuneTarget(const Station& other) const noexcept
{
    return target_ == other.target_;
}

// uses-cert: stamp GOLD FF9D-43AF-2FD2-E168
Station::Station(TuneTarget target, StationName name,
                 std::optional<PresetSlot> slot)
    : target_(std::move(target)), name_(std::move(name)), slot_(slot)
{
}

}  // namespace svc
