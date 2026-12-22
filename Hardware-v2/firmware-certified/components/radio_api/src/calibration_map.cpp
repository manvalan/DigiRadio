// uses-cert: stamp-file GOLD A611-1FDC-978B-F81F
/// @file
/// The calibration views and commands.

#include "radio_api/calibration_map.hpp"

#include <cstdint>
#include <utility>

#include "radio/crystal_constants.hpp"
#include "radio_api/calibration_map_constants.hpp"

namespace radio_api {

static_assert(api::kMaxCrystalBias == radio::kCrystalBiasMax &&
                  api::kMaxCrystalTrim == radio::kCrystalTrimMax,
              "the HTTP ranges and the radio ranges must agree");
static_assert(api::CrystalFrequencySettingRange::kMin ==
                      radio::CrystalFrequencyRange::kMin &&
                  api::CrystalFrequencySettingRange::kMax ==
                      radio::CrystalFrequencyRange::kMax,
              "the HTTP and the radio crystal frequencies must agree");

namespace {

/// The FM frequency of a value in kHz; Rejected outside the band.
// uses-cert: stamp GOLD 178F-C596-4796-FFA5
std::expected<radio::FmFrequency, api::CalibrationFailure> stationOf(
    core::Frequency<core::kHz> khz)
{
    const auto station = radio::FmFrequency::make(khz);
    if (!station) {
        return std::unexpected(api::CalibrationFailure::Rejected);
    }
    return *station;
}

/// The values in use, as the port writes them: the ranges agree.
// uses-cert: stamp GOLD 459D-704A-8811-5508
api::CrystalChange changeViewOf(const radio::PowerUpParams& values)
{
    return {api::CrystalFrequencySetting::make(values.crystal.value()).value(),
            api::CrystalBiasSetting::make(
                core::Id<api::CrystalBiasTag>{values.bias.value()})
                .value(),
            api::CrystalTrimSetting::make(
                core::Id<api::CrystalTrimTag>{values.trim.value()})
                .value()};
}

/// What happened to the listening.
// uses-cert: stamp GOLD E5E0-0AB4-73E7-495A
api::RestoreOutcome restoreViewOf(radio::RestoreOutcome restore) noexcept
{
    if (restore == radio::RestoreOutcome::Restored) {
        return api::RestoreOutcome::Restored;
    }
    return restore == radio::RestoreOutcome::Failed
               ? api::RestoreOutcome::Failed
               : api::RestoreOutcome::Nothing;
}

}  // namespace

std::expected<radio::command::MeasureCrystal, api::CalibrationFailure>
// uses-cert: stamp GOLD 5E10-4F30-5F55-1A34
measureCommandOf(const api::CrystalMeasureRequest& request)
{
    const auto policy =
        request.policy == api::ListeningPolicy::Interrupt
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
// uses-cert: stamp GOLD 4C12-C1BE-0275-37DC
applyCommandOf(const api::CrystalChange& change)
{
    const auto hertz =
        radio::CrystalFrequency::make(change.frequency.value());
    const auto bias = radio::CrystalBias::make(change.bias.value().value());
    const auto trim = radio::CrystalTrim::make(change.trim.value().value());
    if (!hertz || !bias || !trim) {
        return std::unexpected(api::CalibrationFailure::Rejected);
    }
    return radio::command::ApplyCrystal{*bias, *hertz, *trim};
}

// uses-cert: stamp GOLD 6313-1D80-70AC-1BCE
api::CalibrationFailure calibrationFailureOf(
    radio::XtalError error) noexcept
{
    return kCalibrationFailures[std::to_underlying(error)];
}

// uses-cert: stamp GOLD A83F-9D6C-A873-4D3C
api::CrystalProposalView proposalViewOf(
    const radio::CrystalProposal& proposal)
{
    return {.offset = proposal.measured,
            .stations = proposal.stations == radio::StationCount::Two
                            ? api::StationCount::Two
                            : api::StationCount::One,
            .change = proposal.kind == radio::ProposalKind::Unchanged
                          ? api::ProposalChange::Unchanged
                          : api::ProposalChange::Changed,
            .restore = restoreViewOf(proposal.restore),
            .proposed = changeViewOf(proposal.proposed)};
}

// uses-cert: stamp GOLD 686A-3CC1-FCA4-9840
api::CrystalAppliedView appliedViewOf(const radio::ApplyReport& report)
{
    return {.applied = changeViewOf(report.applied),
            .persisted = report.persisted == radio::PersistOutcome::Persisted
                             ? api::PersistOutcome::Persisted
                             : api::PersistOutcome::NotPersisted};
}

}  // namespace radio_api
