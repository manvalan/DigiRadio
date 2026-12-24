// uses-cert: stamp-file GOLD 96E0-0DC9-7D3A-BA30
/// @file
/// A fake of the cached measures of the DSP.
#pragma once

#include <expected>
#include <optional>

#include "api/level_meters.hpp"
#include "fake_answer.hpp"

namespace api_test {

/// Answers the measures the test set, or its failure, and counts reads.
// uses-cert: stamp GOLD 523B-5596-7218-66B5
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
    // uses-cert: stamp GOLD 3D56-9623-D1FF-3317
    levels() const override
    {
        noteRead();
        return answerOf(failure, measured);
    }

    /// The set meters.
    // uses-cert: stamp GOLD 360D-FC17-9FBA-3C83
    [[nodiscard]] std::expected<api::DspVuView, api::PortFailure> vu()
        const override
    {
        noteRead();
        return answerOf(failure, bars);
    }

private:
    /// Counts one read.
    // uses-cert: stamp GOLD B820-0932-09EB-C2F3
    void noteRead() const { ++reads; }
};

}  // namespace api_test
