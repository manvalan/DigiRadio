// uses-cert: stamp-file GOLD 047A-0743-CBFD-AC6D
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
// uses-cert: stamp GOLD 10F3-0539-41FA-79CF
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
    // uses-cert: stamp GOLD 1DC0-D27C-0304-734E
    list() const override
    {
        return answerOf(failure, named);
    }

    /// Records the write.
    // uses-cert: stamp GOLD 241B-9C9C-3660-E11E
    [[nodiscard]] std::expected<void, api::PortFailure> write(
        const api::DspParamName& name, api::DspParamValue value) override
    {
        writes.emplace_back(name, value);
        return outcomeOf(failure);
    }
};

}  // namespace api_test
