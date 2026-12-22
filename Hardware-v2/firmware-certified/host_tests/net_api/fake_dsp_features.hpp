// uses-cert: stamp-file GOLD 6A4C-2543-4BD5-B944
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
// uses-cert: stamp GOLD C735-01B5-1EB2-6442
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
    // uses-cert: stamp GOLD 7B40-2D29-AE9F-26D4
    features() const override
    {
        return answerOf(failure, view);
    }

    /// Records the change.
    // uses-cert: stamp GOLD FD51-0152-C4CE-4AF6
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const api::DspFeatureChange& change) override
    {
        changes.push_back(change);
        return outcomeOf(failure);
    }
};

}  // namespace api_test
