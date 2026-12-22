// uses-cert: stamp-file GOLD 6109-DDD0-B365-4125
/// @file
/// The calibration views and commands.

#include "radio_api/calibration_map.hpp"

#include <cstdint>
#include <utility>

#include "radio/crystal_constants.hpp"
#include "radio_api/calibration_map_constants.hpp"

namespace radio_api {

static_assert(api::kCrystalBiasSettingMax == radio::kCrystalBiasMax &&
                  api::kCrystalTrimSettingMax == radio::kCrystalTrimMax,
              "the HTTP ranges and the radio ranges must agree");

namespace {

/// The FM frequency of a value in kHz; Rejected outside the band.
// uses-cert: stamp GOLD D029-828A-A341-8DF7
std::expected<radio::FmFrequency, api::CalibrationFailure> stationOf(
    core::Frequency<core::kHz> khz)
{
    const auto station = radio::FmFrequency::fromKHz(
        static_cast<std::uint32_t>(khz.value()));
    if (!station) {
        return std::unexpected(api::CalibrationFailure::Rejected);
    }
    return *station;
}

/// The crystal frequency asked for, when the chip accepts it.
std::expected<std::optional<radio::CrystalFrequency>,
              api::CalibrationFailure>
// uses-cert: stamp GOLD 9475-7365-AE40-B8B8
crystalOf(const std::optional<core::Frequency<core::Hz>>& asked)
{
    if (!asked) {
        return std::nullopt;
    }
    const auto crystal = radio::CrystalFrequency::make(*asked);
    if (!crystal) {
        return std::unexpected(api::CalibrationFailure::Rejected);
    }
    return *crystal;
}

/// The bias of a setting; the ranges agree, so it cannot fail.
// uses-cert: stamp GOLD F591-17E5-16CE-B783
std::optional<radio::CrystalBias> biasOf(
    const std::optional<api::CrystalBiasSetting>& setting)
{
    if (!setting) {
        return std::nullopt;
    }
    return radio::CrystalBias::make(setting->value()).value();
}

/// The trim of a setting; the ranges agree, so it cannot fail.
// uses-cert: stamp GOLD 4F66-3665-3136-CA2E
std::optional<radio::CrystalTrim> trimOf(
    const std::optional<api::CrystalTrimSetting>& setting)
{
    if (!setting) {
        return std::nullopt;
    }
    return radio::CrystalTrim::make(setting->value()).value();
}

/// The view of the three values.
// uses-cert: stamp GOLD 26E7-31A1-FB67-21A2
api::CrystalValuesView valuesViewOf(const radio::PowerUpParams& values)
{
    return {api::CrystalBiasSetting::make(values.bias.value()).value(),
            values.crystal.value(),
            api::CrystalTrimSetting::make(values.trim.value()).value()};
}

/// The view of what happened to what played.
// uses-cert: stamp GOLD 95E8-5939-40C4-A869
api::RestoreView restoreViewOf(radio::RestoreOutcome restore) noexcept
{
    if (restore == radio::RestoreOutcome::Restored) {
        return api::RestoreView::Ok;
    }
    return restore == radio::RestoreOutcome::Failed ? api::RestoreView::Failed
                                                    : api::RestoreView::None;
}

}  // namespace

std::expected<radio::command::MeasureCrystal, api::CalibrationFailure>
// uses-cert: stamp GOLD 2A3F-BE85-BCAD-6FFF
measureCommandOf(const api::CrystalMeasureRequest& request)
{
    const auto policy =
        request.interrupt == api::InterruptChoice::Interrupt
            ? radio::ListeningPolicy::Interrupt
            : radio::ListeningPolicy::Keep;
    const auto first = stationOf(request.first);
    if (!first) {
        return std::unexpected(first.error());
    }
    radio::command::MeasureCrystal command{*first, std::nullopt, policy};
    if (request.second) {
        const auto second = stationOf(*request.second);
        if (!second) {
            return std::unexpected(second.error());
        }
        command.second = *second;
    }
    return command;
}

std::expected<radio::command::ApplyCrystal, api::CalibrationFailure>
// uses-cert: stamp GOLD 1019-25DB-B4C5-1DB2
applyCommandOf(const api::CrystalChange& change)
{
    return crystalOf(change.crystal)
        .transform([&](const std::optional<radio::CrystalFrequency>& hertz) {
            return radio::command::ApplyCrystal{
                biasOf(change.bias), hertz, trimOf(change.trim)};
        });
}

// uses-cert: stamp GOLD 6313-1D80-70AC-1BCE
api::CalibrationFailure calibrationFailureOf(
    radio::XtalError error) noexcept
{
    return kCalibrationFailures[std::to_underlying(error)];
}

// uses-cert: stamp GOLD 1D62-F177-F837-48ED
api::CrystalProposalView proposalViewOf(
    const radio::CrystalProposal& proposal)
{
    return {valuesViewOf(proposal.proposed), proposal.measured,
            proposal.kind == radio::ProposalKind::Unchanged
                ? api::ProposalView::Unchanged
                : api::ProposalView::Changes,
            proposal.stations == radio::StationCount::Two
                ? api::StationsView::Two
                : api::StationsView::One,
            restoreViewOf(proposal.restore)};
}

// uses-cert: stamp GOLD F524-26F4-048B-ABE9
api::CrystalAppliedView appliedViewOf(const radio::ApplyReport& report)
{
    return {valuesViewOf(report.applied),
            report.persisted == radio::PersistOutcome::Persisted
                ? api::PersistedView::Persisted
                : api::PersistedView::NotPersisted,
            restoreViewOf(report.restore)};
}

}  // namespace radio_api
