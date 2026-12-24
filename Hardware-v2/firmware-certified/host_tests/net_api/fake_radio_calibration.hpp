// uses-cert: stamp-file GOLD 296B-0A5B-A2D7-915C
/// @file
/// Fake of the calibration port.
#pragma once

#include <optional>
#include <vector>

#include "api/radio_calibration.hpp"
#include "radio_test_constants.hpp"

namespace api_test {

/// The values a board could propose.
// uses-cert: stamp GOLD 81F9-91BC-EC1A-1359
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
// uses-cert: stamp GOLD ADE1-84EC-7544-C87D
struct MeasureCalls {
    /// Every request.
    std::vector<api::CrystalMeasureRequest> requests;
    /// The time each one was given.
    std::vector<core::Delay<core::ms>> deadlines;
};

/// What the applies asked.
// uses-cert: stamp GOLD 92A7-042D-F21B-05CA
struct ApplyCalls {
    /// Every change.
    std::vector<api::CrystalChange> changes;
    /// The time each one was given.
    std::vector<core::Delay<core::ms>> deadlines;
};

/// A calibration that records what it was asked.
// uses-cert: stamp GOLD F41A-66BE-80E1-9572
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
    // uses-cert: stamp GOLD E970-2161-E0BE-7E21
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
    // uses-cert: stamp GOLD DBB3-9088-879D-501E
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
    // uses-cert: stamp GOLD D829-5D3B-BDF4-CE11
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
