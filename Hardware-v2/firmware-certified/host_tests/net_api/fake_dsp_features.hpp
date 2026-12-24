// uses-cert: stamp-file GOLD 1F71-24FD-D264-45BD
/// @file
/// A fake of the DSP features.
#pragma once

#include <expected>
#include <optional>
#include <vector>

#include "api/dsp_features.hpp"
#include "fake_answer.hpp"
#include "fake_outcome.hpp"

namespace api_test {

/// Answers the view the test set and records every change.
// uses-cert: stamp GOLD 1B7F-52DF-F3ED-310D
class FakeDspFeatures final : public api::IDspFeatures {
public:
    /// Failure both calls answer, when set.
    std::optional<api::PortFailure> failure;
    /// State answered.
    api::DspFeaturesView view;
    /// Changes asked.
    std::vector<api::DspFeatureChange> changes;

    /// The set view.
    [[nodiscard]] std::expected<api::DspFeaturesView, api::PortFailure>
    // uses-cert: stamp GOLD 2037-CD91-C198-1630
    features() const override
    {
        return answerOf(failure, view);
    }

    /// Records the change.
    // uses-cert: stamp GOLD 2A18-D91A-C0C9-3E0A
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const api::DspFeatureChange& change) override
    {
        changes.push_back(change);
        return outcomeOf(failure);
    }
};

}  // namespace api_test
