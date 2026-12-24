// uses-cert: stamp-file GOLD B39D-8826-5E53-0350
/// @file
/// What a fake port answers to a query.
#pragma once

#include <expected>
#include <optional>

#include "api/port_failure.hpp"

namespace api_test {

/// The failure when the test chose one, the value otherwise.
template <typename View>
// uses-cert: stamp GOLD EED6-DE40-87C7-91C3
std::expected<View, api::PortFailure> answerOf(
    const std::optional<api::PortFailure>& failure, const View& view)
{
    if (failure) {
        return std::unexpected(*failure);
    }
    return view;
}

}  // namespace api_test
