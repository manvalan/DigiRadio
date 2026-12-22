// uses-cert: stamp-file GOLD B895-DFA1-935F-CD1F
/// @file
/// Test double of the tick seam.
#pragma once

#include <cstdint>
#include <vector>

#include "radio_shell/rtos_tick_api.hpp"

namespace radio_shell_test {

/// Tick seam with a chosen period that records every wait.
// uses-cert: stamp GOLD 52A8-8E7D-4905-8226
class FakeRtosTickApi final : public radio_shell::IRtosTickApi {
public:
    /// A tick that lasts the given milliseconds.
    // uses-cert: stamp GOLD 056D-5665-CDA8-5B4C
    explicit FakeRtosTickApi(std::uint32_t periodMs) noexcept
        : periodMs_(periodMs)
    {
    }

    /// The period given at construction.
    // uses-cert: stamp GOLD 7DEF-EA58-011A-5C28
    [[nodiscard]] core::Delay<core::ms> tickPeriod() const override
    {
        return core::Delay<core::ms>{periodMs_};
    }

    /// Records the wait.
    // uses-cert: stamp GOLD B22D-CCBB-C243-6068
    void delayTicks(radio_shell::TickCount ticks) override
    {
        waits_.push_back(ticks.value());
    }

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
