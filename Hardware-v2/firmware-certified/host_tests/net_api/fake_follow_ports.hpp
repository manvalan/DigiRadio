// uses-cert: stamp-file GOLD 750B-9EBE-9E6F-726A
/// @file
/// Fakes of the following and signal ports.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "api/af_follow.hpp"
#include "api/signal_meter.hpp"
#include "fake_answer.hpp"

namespace api_test {

/// What the following was asked.
// uses-cert: stamp GOLD 4D51-C131-257B-4151
struct AfCalls {
    /// Counters read.
    std::size_t reads = 0;
    /// Every change asked.
    std::vector<api::AfSettings> changes;
};

/// A following that records what it was asked.
// uses-cert: stamp GOLD AA0E-0730-1132-7DD8
class FakeAfFollow final : public api::IAfFollow {
public:
    /// Failure both calls answer, when set.
    std::optional<api::PortFailure> failure;
    /// Counters answered.
    api::AfStatsView view;
    /// The calls received.
    mutable AfCalls calls;

    /// The chosen counters.
    // uses-cert: stamp GOLD BEB9-C104-1E6D-DFCA
    [[nodiscard]] std::expected<api::AfStatsView, api::PortFailure> stats()
        const override
    {
        noteRead();
        return answerOf(failure, view);
    }

    /// Records the change.
    // uses-cert: stamp GOLD 3686-8401-ED93-E418
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const api::AfSettings& settings) override
    {
        calls.changes.push_back(settings);
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }

private:
    // uses-cert: stamp GOLD 5DED-E585-95D3-9851
    void noteRead() const { ++calls.reads; }
};

/// A meter that answers what the test chose.
// uses-cert: stamp GOLD A1EE-190C-182E-0B18
class FakeSignalMeter final : public api::ISignalMeter {
public:
    /// Failure the query answers, when set.
    std::optional<api::PortFailure> failure;
    /// Measure answered.
    api::SignalQualityView view;
    /// Queries received.
    mutable std::size_t reads = 0;

    /// The chosen measure.
    [[nodiscard]] std::expected<api::SignalQualityView, api::PortFailure>
    // uses-cert: stamp GOLD 480B-0776-2751-564D
    quality() const override
    {
        noteRead();
        return answerOf(failure, view);
    }

private:
    // uses-cert: stamp GOLD 730E-0DEA-85F8-09AE
    void noteRead() const { ++reads; }
};

}  // namespace api_test
