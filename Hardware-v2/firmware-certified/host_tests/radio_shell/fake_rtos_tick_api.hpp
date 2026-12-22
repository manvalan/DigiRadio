// uses-cert: stamp-file GOLD 2E6C-8839-9443-8188
/// @file
/// Test double of the tick seam.
#pragma once

#include <cstdint>
#include <vector>

#include "radio_shell/rtos_tick_api.hpp"

namespace radio_shell_test {

/// Tick seam with a chosen period that records every wait.
// uses-cert: stamp GOLD 43C4-2D6A-0807-3BB5
class FakeRtosTickApi final : public radio_shell::IRtosTickApi {
public:
    /// A tick that lasts the given milliseconds.
    // uses-cert: stamp GOLD 056D-5665-CDA8-5B4C
    explicit FakeRtosTickApi(std::uint32_t periodMs) noexcept
        : periodMs_(periodMs)
    {
    }

    /// The period given at construction.
    // uses-cert: stamp GOLD 5BB3-5249-0913-5A8B
    [[nodiscard]] std::uint32_t tickPeriodMs() const override
    {
        return periodMs_;
    }

    /// Records the wait.
    // uses-cert: stamp GOLD 7236-C8D1-4B45-0AF5
    void delayTicks(std::uint32_t ticks) override { waits_.push_back(ticks); }

    /// Every wait asked for, in ticks, in order.
    // uses-cert: stamp GOLD 7376-0FE6-C2F3-0121
    [[nodiscard]] const std::vector<std::uint32_t>& waits() const noexcept
    {
        return waits_;
    }

private:
    std::uint32_t periodMs_;
    std::vector<std::uint32_t> waits_;
};

}  // namespace radio_shell_test
