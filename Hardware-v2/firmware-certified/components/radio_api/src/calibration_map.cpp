// uses-cert: stamp-file GOLD 3908-971E-3E4F-9459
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
// uses-cert: stamp GOLD 524A-3850-E65B-E52B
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
// uses-cert: stamp GOLD A3EB-2E7E-D7E6-2E43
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
// uses-cert: stamp GOLD BCE8-321D-4D39-210D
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
// uses-cert: stamp GOLD 4F57-FABD-3C52-AA2C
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
// uses-cert: stamp GOLD 841E-B63C-044B-2754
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

// uses-cert: stamp GOLD 3AFA-0CB4-F0D5-C532
api::CalibrationFailure calibrationFailureOf(
    radio::XtalError error) noexcept
{
    return kCalibrationFailures[std::to_underlying(error)];
}

// uses-cert: stamp GOLD 6DA1-2749-895C-BA2E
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

// uses-cert: stamp GOLD 000F-CC57-9AA6-13B9
api::CrystalAppliedView appliedViewOf(const radio::ApplyReport& report)
{
    return {.applied = changeViewOf(report.applied),
            .persisted = report.persisted == radio::PersistOutcome::Persisted
                             ? api::PersistOutcome::Persisted
                             : api::PersistOutcome::NotPersisted};
}

}  // namespace radio_api
