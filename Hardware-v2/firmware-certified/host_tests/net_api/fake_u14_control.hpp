// uses-cert: stamp-file GOLD C860-D5C5-EF67-908D
/// @file
/// EEPROM port that answers what a test chose.
#pragma once

#include <expected>
#include <optional>

#include "api/u14_control.hpp"

namespace api_test {

/// Keeps the channel of every read it was asked for.
// uses-cert: stamp GOLD FAB9-864D-90B0-5378
class FakeU14Control final : public api::IU14Control {
public:
    // uses-cert: stamp GOLD 9C46-E078-D31D-DBB3
    std::expected<api::U14View, api::PortFailure> status() const override
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return view;
    }

    // uses-cert: stamp GOLD 5CDD-E425-BF5A-7295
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
