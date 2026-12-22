// uses-cert: stamp-file GOLD 1E04-CB0F-8229-038B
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
// uses-cert: stamp GOLD BD83-7DBA-F01E-CEB2
struct AfCalls {
    /// Counters read.
    std::size_t reads = 0;
    /// Every change asked.
    std::vector<api::AfSettings> changes;
};

/// A following that records what it was asked.
// uses-cert: stamp GOLD 1BA6-359E-CAE5-38F4
class FakeAfFollow final : public api::IAfFollow {
public:
    /// Failure both calls answer, when set.
    std::optional<api::PortFailure> failure;
    /// Counters answered.
    api::AfStatsView view;
    /// The calls received.
    mutable AfCalls calls;

    /// The chosen counters.
    // uses-cert: stamp GOLD 4663-4DF6-514F-EBF8
    [[nodiscard]] std::expected<api::AfStatsView, api::PortFailure> stats()
        const override
    {
        noteRead();
        return answerOf(failure, view);
    }

    /// Records the change.
    // uses-cert: stamp GOLD 5DF0-65B9-5D10-731D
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
    // uses-cert: stamp GOLD DCD2-E8F8-6042-81E0
    void noteRead() const { ++calls.reads; }
};

/// A meter that answers what the test chose.
// uses-cert: stamp GOLD 271B-7B00-E6BE-F879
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
    // uses-cert: stamp GOLD 626A-0C36-B624-7FA1
    quality() const override
    {
        noteRead();
        return answerOf(failure, view);
    }

private:
    // uses-cert: stamp GOLD 444D-3375-E86F-B70F
    void noteRead() const { ++reads; }
};

}  // namespace api_test
