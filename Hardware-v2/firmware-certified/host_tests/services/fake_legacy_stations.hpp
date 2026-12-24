// uses-cert: stamp-file GOLD 9A40-78E2-2EB0-8B17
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
// uses-cert: stamp GOLD B986-D7D3-49F6-0348
struct FakeLegacyState {
    /// The stored text, if any.
    std::optional<std::string> text;
    /// The error to answer with, if any.
    std::optional<svc::LegacyReadError> failure;
    /// Reads asked for.
    std::size_t reads{0};
};

/// Stands for the legacy NVS reader.
// uses-cert: stamp GOLD 79A8-EF1A-D298-B95E
class FakeLegacyStations final : public svc::ILegacyStations {
public:
    /// The content and the counter, open to the test.
    // uses-cert: stamp GOLD 703B-1230-CD25-AF05
    [[nodiscard]] FakeLegacyState& state() const noexcept { return state_; }

    /// Counts the call and answers from the state.
    // uses-cert: stamp GOLD EC3F-F15A-5309-D698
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
