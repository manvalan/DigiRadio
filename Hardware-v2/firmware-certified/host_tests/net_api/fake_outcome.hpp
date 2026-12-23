// uses-cert: stamp-file GOLD 57C4-C128-1AB5-144B
/// @file
/// The outcome a fake port answers.
#pragma once

#include <expected>
#include <optional>

#include "api/port_failure.hpp"

namespace api_test {

/// The scripted failure, or success when none is set.
// uses-cert: stamp GOLD 8D04-F2E3-49CA-FE4D
[[nodiscard]] inline std::expected<void, api::PortFailure> outcomeOf(
    const std::optional<api::PortFailure>& failure)
{
    if (failure) {
        return std::unexpected(*failure);
    }
    return {};
}

}  // namespace api_test
