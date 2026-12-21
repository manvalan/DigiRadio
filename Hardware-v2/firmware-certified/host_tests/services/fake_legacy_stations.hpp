// uses-cert: stamp-file GOLD CF0A-0616-1C4E-76BB
/// @file
/// Legacy reader in RAM that counts its reads and can be told to fail.
#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <string>

#include "svc/legacy_stations_port.hpp"

namespace legacy_test {

/// What the fake holds and what happened to it.
// uses-cert: stamp GOLD DA7C-B7EF-3AFB-56ED
struct FakeLegacyState {
    /// The stored text, if any.
    std::optional<std::string> text;
    /// The error to answer with, if any.
    std::optional<svc::LegacyReadError> failure;
    /// Reads asked for.
    std::size_t reads{0};
};

/// Stands for the legacy NVS reader.
// uses-cert: stamp GOLD F8B9-DF54-9FAB-D363
class FakeLegacyStations final : public svc::ILegacyStations {
public:
    /// The content and the counter, open to the test.
    // uses-cert: stamp GOLD 032F-EFAA-12D8-30A3
    [[nodiscard]] FakeLegacyState& state() const noexcept { return state_; }

    /// Counts the call and answers from the state.
    // uses-cert: stamp GOLD 3634-DB0F-8D86-DEE9
    std::expected<std::optional<std::string>, svc::LegacyReadError> read()
        const override
    {
        ++state_.reads;
        if (state_.failure) {
            return std::unexpected(*state_.failure);
        }
        return state_.text;
    }

private:
    mutable FakeLegacyState state_;
};

}  // namespace legacy_test
