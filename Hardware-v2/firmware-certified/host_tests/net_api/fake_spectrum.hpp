// uses-cert: stamp-file GOLD 3895-0135-04AB-152C
/// @file
/// Fake of the sweep port.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "api/spectrum.hpp"
#include "fake_answer.hpp"

namespace api_test {

/// A sweep that records what it was asked.
// uses-cert: stamp GOLD 28DA-0251-6491-9342
class FakeSpectrum final : public api::ISpectrum {
public:
    /// Failure both calls answer, when set.
    std::optional<api::PortFailure> failure;
    /// Sweep answered.
    api::SpectrumView view;
    /// Every band started.
    std::vector<api::TunerBand> started;
    /// Sweeps read.
    mutable std::size_t reads = 0;

    /// The chosen sweep.
    [[nodiscard]] std::expected<api::SpectrumView, api::PortFailure>
    // uses-cert: stamp GOLD C5C4-4AA8-9E25-6F07
    snapshot() const override
    {
        noteRead();
        return answerOf(failure, view);
    }

    /// Records the band.
    // uses-cert: stamp GOLD C92A-8C7B-C752-3C8D
    [[nodiscard]] std::expected<void, api::PortFailure> start(
        api::TunerBand band) override
    {
        started.push_back(band);
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }

private:
    // uses-cert: stamp GOLD ADD6-4707-95F1-62ED
    void noteRead() const { ++reads; }
};

}  // namespace api_test
