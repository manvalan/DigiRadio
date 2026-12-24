// uses-cert: stamp-file GOLD AA79-54F6-9E1C-7917
/// @file
/// The outcome a fake port answers.
#pragma once

#include <expected>
#include <optional>

#include "api/port_failure.hpp"

namespace api_test {

/// The scripted failure, or success when none is set.
// uses-cert: stamp GOLD 26DE-4BDA-EF1D-8401
[[nodiscard]] inline std::expected<void, api::PortFailure> outcomeOf(
    const std::optional<api::PortFailure>& failure)
{
    if (failure) {
        return std::unexpected(*failure);
    }
    return {};
}

}  // namespace api_test
