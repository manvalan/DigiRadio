// uses-cert: stamp-file GOLD 323B-1CD4-F749-C1F5
/// @file
/// Test double of the tick seam.
#pragma once

#include <cstdint>
#include <vector>

#include "radio_shell/rtos_tick_api.hpp"

namespace radio_shell_test {

/// Tick seam with a chosen period that records every wait.
// uses-cert: stamp GOLD 3EAE-3770-1067-EB77
class FakeRtosTickApi final : public radio_shell::IRtosTickApi {
public:
    /// A tick that lasts the given milliseconds.
    // uses-cert: stamp GOLD 77C7-76CB-EEBF-9D78
    explicit FakeRtosTickApi(std::uint32_t periodMs) noexcept
        : periodMs_(periodMs)
    {
    }

    /// The period given at construction.
    // uses-cert: stamp GOLD 112F-FC47-FE1A-7D6D
    [[nodiscard]] core::Delay<core::ms> tickPeriod() const override
    {
        return core::Delay<core::ms>{periodMs_};
    }

    /// Records the wait.
    // uses-cert: stamp GOLD 4DF8-5009-D452-921F
    void delayTicks(radio_shell::TickCount ticks) override
    {
        waits_.push_back(ticks.value());
    }

    /// Every wait asked for, in ticks, in order.
    // uses-cert: stamp GOLD BEA1-1F94-4B16-BC11
    [[nodiscard]] const std::vector<std::uint32_t>& waits() const noexcept
    {
        return waits_;
    }

private:
    std::uint32_t periodMs_;
    std::vector<std::uint32_t> waits_;
};

}  // namespace radio_shell_test
