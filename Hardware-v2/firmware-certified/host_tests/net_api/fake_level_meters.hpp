// uses-cert: stamp-file GOLD 7CCF-65E7-8114-EB94
/// @file
/// A fake of the cached measures of the DSP.
#pragma once

#include <expected>
#include <optional>

#include "api/level_meters.hpp"
#include "fake_answer.hpp"

namespace api_test {

/// Answers the measures the test set, or its failure, and counts reads.
// uses-cert: stamp GOLD 9584-7191-A9F3-773D
class FakeLevelMeters final : public api::ILevelMeters {
public:
    /// Failure every read answers, when set.
    std::optional<api::PortFailure> failure;
    /// Levels answered.
    api::AudioLevelsView measured{};
    /// Meters answered.
    api::DspVuView bars{};
    /// Reads of the cache.
    mutable int reads = 0;

    /// The set levels.
    [[nodiscard]] std::expected<api::AudioLevelsView, api::PortFailure>
    // uses-cert: stamp GOLD B64E-C8F1-E2CC-99AB
    levels() const override
    {
        noteRead();
        return answerOf(failure, measured);
    }

    /// The set meters.
    // uses-cert: stamp GOLD C341-DC65-5D56-6113
    [[nodiscard]] std::expected<api::DspVuView, api::PortFailure> vu()
        const override
    {
        noteRead();
        return answerOf(failure, bars);
    }

private:
    /// Counts one read.
    // uses-cert: stamp GOLD 016A-765C-B02C-0958
    void noteRead() const { ++reads; }
};

}  // namespace api_test
