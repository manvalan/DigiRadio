// uses-cert: stamp-file GOLD 714E-2440-F50F-1273
/// @file
/// Test double of the boot query: a state the test sets.
#pragma once

#include "radio/boot_status.hpp"

namespace radio_test {

/// Boot state chosen by the test.
// uses-cert: stamp GOLD 967A-3BEC-349C-6B6A
class FakeBootStatus final : public radio::IBootStatus {
public:
    /// Starts in the given state.
    // uses-cert: stamp GOLD 74E1-9440-F83B-9E30
    explicit FakeBootStatus(const radio::BootState& state) noexcept
        : state_(state)
    {
    }

    /// The state given to the constructor.
    // uses-cert: stamp GOLD 1F99-8BD9-5B79-55B6
    [[nodiscard]] radio::BootState state() const noexcept override
    {
        return state_;
    }

private:
    radio::BootState state_;
};

}  // namespace radio_test
