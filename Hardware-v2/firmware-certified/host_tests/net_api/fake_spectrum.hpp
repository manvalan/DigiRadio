// uses-cert: stamp-file GOLD BE11-D3B6-3CD2-479D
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
// uses-cert: stamp GOLD 4F5B-CC74-6D39-704F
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
    // uses-cert: stamp GOLD DF22-1061-2CB4-69E5
    snapshot() const override
    {
        noteRead();
        return answerOf(failure, view);
    }

    /// Records the band.
    // uses-cert: stamp GOLD B402-6909-331B-1DE6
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
    // uses-cert: stamp GOLD 6E1E-F60B-F51E-5E22
    void noteRead() const { ++reads; }
};

}  // namespace api_test
