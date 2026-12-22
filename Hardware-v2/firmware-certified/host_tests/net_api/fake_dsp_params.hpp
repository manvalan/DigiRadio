// uses-cert: stamp-file GOLD 960C-B097-3953-F632
/// @file
/// A fake of the access to the DSP parameters.
#pragma once

#include <expected>
#include <optional>
#include <utility>
#include <vector>

#include "api/dsp_param_access.hpp"
#include "fake_answer.hpp"
#include "fake_outcome.hpp"

namespace api_test {

/// Lists what the test set and records every write.
// uses-cert: stamp GOLD 1CE8-267E-AC4B-B7B8
class FakeDspParams final : public api::IDspParamAccess {
public:
    /// Failure both calls answer, when set.
    std::optional<api::PortFailure> failure;
    /// Parameters listed.
    std::vector<api::DspParamView> named;
    /// Writes asked.
    std::vector<std::pair<api::DspParamName, api::DspParamValue>> writes;

    /// The set list.
    [[nodiscard]] std::expected<std::vector<api::DspParamView>,
                                api::PortFailure>
    // uses-cert: stamp GOLD 565E-5A34-70AD-533C
    list() const override
    {
        return answerOf(failure, named);
    }

    /// Records the write.
    // uses-cert: stamp GOLD E311-4998-F2E4-F95A
    [[nodiscard]] std::expected<void, api::PortFailure> write(
        const api::DspParamName& name, api::DspParamValue value) override
    {
        writes.emplace_back(name, value);
        return outcomeOf(failure);
    }
};

}  // namespace api_test
