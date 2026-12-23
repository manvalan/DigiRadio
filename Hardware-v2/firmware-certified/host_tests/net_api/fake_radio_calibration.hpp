// uses-cert: stamp-file GOLD E880-7D46-6DEF-99AE
/// @file
/// Fake of the calibration port.
#pragma once

#include <optional>
#include <vector>

#include "api/radio_calibration.hpp"
#include "radio_test_constants.hpp"

namespace api_test {

/// The values a board could propose.
// uses-cert: stamp GOLD 13D4-FE4E-E3DF-2290
inline api::CrystalChange proposedChange()
{
    return {api::CrystalFrequencySetting::fixed(
                core::Frequency<core::Hz>{kCrystalHz}),
            api::CrystalBiasSetting::fixed(
                core::Id<api::CrystalBiasTag>{kBias}),
            api::CrystalTrimSetting::fixed(
                core::Id<api::CrystalTrimTag>{kTrim})};
}

/// What the measures asked.
// uses-cert: stamp GOLD A787-246B-C006-4C29
struct MeasureCalls {
    /// Every request.
    std::vector<api::CrystalMeasureRequest> requests;
    /// The time each one was given.
    std::vector<core::Delay<core::ms>> deadlines;
};

/// What the applies asked.
// uses-cert: stamp GOLD 80DD-E4D2-07A7-5C1E
struct ApplyCalls {
    /// Every change.
    std::vector<api::CrystalChange> changes;
    /// The time each one was given.
    std::vector<core::Delay<core::ms>> deadlines;
};

/// A calibration that records what it was asked.
// uses-cert: stamp GOLD A1D2-487B-EBC6-9190
class FakeRadioCalibration final : public api::IRadioCalibration {
public:
    /// Failure the save answers, when set.
    std::optional<api::PortFailure> failure;
    /// Every antenna setting saved.
    std::vector<api::AntennaCalibration> saved;
    /// Failure the measure and the apply answer, when set.
    std::optional<api::CalibrationFailure> crystalFailure;
    /// Proposal the measure answers.
    api::CrystalProposalView proposal{.proposed = proposedChange()};
    /// The measures asked.
    MeasureCalls measures;
    /// Whether the apply could save the values.
    api::PersistOutcome persisted = api::PersistOutcome::Persisted;
    /// The applies asked.
    ApplyCalls applies;

    /// Records the setting.
    // uses-cert: stamp GOLD FCA0-EB3A-469B-811D
    [[nodiscard]] std::expected<void, api::PortFailure> saveAntennaCap(
        const api::AntennaCalibration& calibration) override
    {
        saved.push_back(calibration);
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }

    /// Records the request.
    [[nodiscard]] std::expected<api::CrystalProposalView,
                                api::CalibrationFailure>
    // uses-cert: stamp GOLD 47E7-994F-C84D-E3A9
    measureCrystal(const api::CrystalMeasureRequest& request,
                   core::Delay<core::ms> within) override
    {
        measures.requests.push_back(request);
        measures.deadlines.push_back(within);
        if (crystalFailure) {
            return std::unexpected(*crystalFailure);
        }
        return proposal;
    }

    /// Records the change.
    [[nodiscard]] std::expected<api::CrystalAppliedView,
                                api::CalibrationFailure>
    // uses-cert: stamp GOLD 7D42-95B7-2B07-DDD7
    applyCrystal(const api::CrystalChange& change,
                 core::Delay<core::ms> within) override
    {
        applies.changes.push_back(change);
        applies.deadlines.push_back(within);
        if (crystalFailure) {
            return std::unexpected(*crystalFailure);
        }
        return api::CrystalAppliedView{change, persisted};
    }
};

}  // namespace api_test
