// uses-cert: stamp-file GOLD 6FC9-6D34-C054-02CF
/// @file
/// What a fake port answers to a query.
#pragma once

#include <expected>
#include <optional>

#include "api/port_failure.hpp"

namespace api_test {

/// The failure when the test chose one, the value otherwise.
template <typename View>
// uses-cert: stamp GOLD 5B09-2D1F-C3EB-4F86
std::expected<View, api::PortFailure> answerOf(
    const std::optional<api::PortFailure>& failure, const View& view)
{
    if (failure) {
        return std::unexpected(*failure);
    }
    return view;
}

}  // namespace api_test
