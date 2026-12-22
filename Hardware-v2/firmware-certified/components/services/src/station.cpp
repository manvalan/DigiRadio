// uses-cert: stamp-file GOLD BD2C-DFD8-CDDC-7830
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

// uses-cert: stamp GOLD DA61-94F6-6D68-264A
bool isInFmBand(core::Frequency<core::kHz> frequency) noexcept
{
    return frequency >= kFmMin && frequency <= kFmMax;
}

// uses-cert: stamp GOLD 5205-0B7F-8831-79EE
bool isOnFmRaster(core::Frequency<core::kHz> frequency) noexcept
{
    return (frequency - kFmMin).value() % kFmStep.value() == 0;
}

// uses-cert: stamp GOLD F84D-9DBD-5FC3-C47A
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

// uses-cert: stamp GOLD D080-9933-90F1-B374
std::expected<void, StationError> checkTuneTarget(const TuneTarget& target)
{
    if (const auto* fm = std::get_if<core::Frequency<core::kHz>>(&target)) {
        return checkFm(*fm);
    }
    // A DabTarget holds a channel that exists.
    return {};
}

// uses-cert: stamp GOLD FC59-BCF2-1376-0150
std::expected<PresetSlot, StationError> PresetSlot::make(int number)
{
    if (number < kMinPresetSlot || number > kMaxPresetSlot) {
        return std::unexpected(StationError::BadSlot);
    }
    return PresetSlot(number);
}

// uses-cert: stamp GOLD E128-9FF0-02D2-09F0
int PresetSlot::number() const noexcept { return number_; }

// uses-cert: stamp GOLD 9EA9-0246-C67C-0B23
PresetSlot::PresetSlot(int number) : number_(number) {}

// uses-cert: stamp GOLD 7DD2-B733-8533-8331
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

// uses-cert: stamp GOLD B5F1-4C59-D947-DD23
std::string_view StationName::text() const noexcept { return text_; }

// uses-cert: stamp GOLD 5C39-31ED-F9FC-C694
StationName::StationName(std::string_view text) : text_(text) {}

// uses-cert: stamp GOLD 85DB-0823-0E59-0404
std::expected<Station, StationError> Station::fm(
    core::Frequency<core::kHz> frequency, StationName name,
    std::optional<PresetSlot> slot)
{
    if (const auto checked = checkTuneTarget(frequency); !checked) {
        return std::unexpected(checked.error());
    }
    return Station(TuneTarget{frequency}, std::move(name), slot);
}

// uses-cert: stamp GOLD 4F6F-789B-49DE-713F
std::expected<Station, StationError> Station::dab(
    DabTarget target, StationName name, std::optional<PresetSlot> slot)
{
    if (const auto checked = checkTuneTarget(target); !checked) {
        return std::unexpected(checked.error());
    }
    return Station(TuneTarget{target}, std::move(name), slot);
}

// uses-cert: stamp GOLD B32D-2A08-84B1-93C2
radio::Band Station::band() const noexcept
{
    return std::holds_alternative<DabTarget>(target_) ? radio::Band::Dab
                                                      : radio::Band::Fm;
}

std::optional<core::Frequency<core::kHz>>
// uses-cert: stamp GOLD CA6F-B45F-F4BA-F0BF
Station::fmFrequency() const noexcept
{
    if (const auto* fm =
            std::get_if<core::Frequency<core::kHz>>(&target_)) {
        return *fm;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 0854-1170-168B-834F
std::optional<DabTarget> Station::dabTarget() const noexcept
{
    if (const auto* dab = std::get_if<DabTarget>(&target_)) {
        return *dab;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 7F35-AC29-C71C-F9A9
TuneTarget Station::tuneTarget() const noexcept { return target_; }

// uses-cert: stamp GOLD 308A-93F3-A004-0A68
std::string_view Station::name() const noexcept { return name_.text(); }

// uses-cert: stamp GOLD B969-8647-40DF-55E8
std::optional<PresetSlot> Station::presetSlot() const noexcept
{
    return slot_;
}

// uses-cert: stamp GOLD A631-384A-E710-3818
bool Station::sameTuneTarget(const Station& other) const noexcept
{
    return target_ == other.target_;
}

// uses-cert: stamp GOLD 2FBF-CB45-EE82-F7C2
Station::Station(TuneTarget target, StationName name,
                 std::optional<PresetSlot> slot)
    : target_(std::move(target)), name_(std::move(name)), slot_(slot)
{
}

}  // namespace svc
