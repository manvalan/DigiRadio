// uses-cert: stamp-file GOLD 4647-C30E-5C6C-6E53
/// @file
/// EEPROM port that answers what a test chose.
#pragma once

#include <expected>
#include <optional>

#include "api/u14_control.hpp"

namespace api_test {

/// Keeps the channel of every read it was asked for.
// uses-cert: stamp GOLD 5C79-449E-97E1-1D62
class FakeU14Control final : public api::IU14Control {
public:
    // uses-cert: stamp GOLD 1EA5-6E1F-2FC5-1581
    std::expected<api::U14View, api::PortFailure> status() const override
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return view;
    }

    // uses-cert: stamp GOLD 497C-0854-27D0-4AB3
    std::expected<void, api::PortFailure> read(
        const platform::ExplicitCommand& command) override
    {
        asked = command.source();
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }

    /// What status() answers.
    api::U14View view;
    /// Failure of both calls, if any.
    std::optional<api::PortFailure> failure;
    /// Channel of the last read asked.
    std::optional<platform::CommandSource> asked;
};

}  // namespace api_test
