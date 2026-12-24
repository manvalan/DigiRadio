// uses-cert: stamp-file GOLD 1B2F-0A5A-C04A-776D
/// @file
/// Test double of the boot query: a state the test sets.
#pragma once

#include "radio/boot_status.hpp"

namespace radio_test {

/// Boot state chosen by the test.
// uses-cert: stamp GOLD BB8D-61E2-105E-E151
class FakeBootStatus final : public radio::IBootStatus {
public:
    /// Starts in the given state.
    // uses-cert: stamp GOLD AD84-A611-7710-1290
    explicit FakeBootStatus(const radio::BootState& state) noexcept
        : state_(state)
    {
    }

    /// The state given to the constructor.
    // uses-cert: stamp GOLD E014-DB43-8BBD-9602
    [[nodiscard]] radio::BootState state() const noexcept override
    {
        return state_;
    }

private:
    radio::BootState state_;
};

}  // namespace radio_test
