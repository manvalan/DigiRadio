// uses-cert: stamp-file GOLD 6619-DE19-571B-C7BA
/// @file
/// Reset port that counts the calls and answers what the test scripted.
#pragma once

#include <cstddef>
#include <expected>
#include <optional>

#include "svc/station_store_port.hpp"

namespace api_test {

/// A reset that succeeds, or answers the failure that was set.
// uses-cert: stamp GOLD 9F76-6793-98A1-19C2
class FakeStationReset final : public svc::IStationReset {
public:
    /// Failure the reset answers, when set.
    std::optional<svc::StationListError> failure;
    /// Number of resets asked.
    std::size_t resets = 0;

    /// Counts the call and answers the scripted outcome.
    // uses-cert: stamp GOLD A980-F440-75A5-9279
    [[nodiscard]] std::expected<void, svc::StationListError> resetUnreadable(
        svc::ResetConfirmation /*confirmation*/) override
    {
        ++resets;
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

}  // namespace api_test
