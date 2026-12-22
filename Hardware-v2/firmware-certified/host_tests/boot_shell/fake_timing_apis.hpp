// uses-cert: stamp-file GOLD F6A5-B177-6249-D1C7
/// @file
/// In-memory fakes of the timing seams and of the timeline shared by the
/// clock, the delay and the confirm task. Each fake keeps its state in its
/// own fields; none is global.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <vector>

#include <string>

#include "boot/boot_error.hpp"
#include "boot/delay.hpp"
#include "boot/run_condition.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_clock_api.hpp"
#include "boot_shell/esp_delay_api.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "boot_shell/esp_values.hpp"
#include "core/monotonic_clock.hpp"
#include "../instant_at.hpp"

namespace boot_shell_test {

/// Clock seam that reports the microseconds the test sets.
// uses-cert: stamp GOLD 3269-CF9F-1740-B6C9
class FakeEspClockApi final : public boot_shell::IEspClockApi {
public:
    /// Sets the microseconds reported from now on.
    // uses-cert: stamp GOLD 02CF-D6A7-FFA0-CDCB
    void setMicros(std::uint64_t micros) noexcept { micros_ = micros; }

    /// Microseconds set by the test.
    // uses-cert: stamp GOLD 0AA2-C134-CE10-B881
    [[nodiscard]] std::uint64_t microsSinceBoot() const override
    {
        return micros_;
    }

private:
    std::uint64_t micros_ = 0;
};

/// Delay seam that records every delay asked for.
// uses-cert: stamp GOLD BC20-0D15-CBA0-CC93
class FakeEspDelayApi final : public boot_shell::IEspDelayApi {
public:
    /// Every delay asked for, in order.
    // uses-cert: stamp GOLD 9465-DCC3-530F-3AFD
    [[nodiscard]] const std::vector<core::Delay<core::ms>>& delays()
        const noexcept
    {
        return delays_;
    }

    /// Records the delay.
    // uses-cert: stamp GOLD 3474-B960-226E-8F36
    void delay(core::Delay<core::ms> duration) override
    {
        delays_.push_back(duration);
    }

private:
    std::vector<core::Delay<core::ms>> delays_;
};

/// Task seam that records the spec of the last task and can fail to start.
// uses-cert: stamp GOLD 6E3B-473D-F7FD-624D
class FakeEspTaskApi final : public boot_shell::IEspTaskApi {
public:
    /// Makes every later start fail with the given code, or succeed again
    /// with kEspOk.
    // uses-cert: stamp GOLD 9872-63D3-E916-80E3
    void failWith(boot_shell::EspCode code) noexcept { fault_ = code; }

    /// Spec of the last task started, when one was started.
    // uses-cert: stamp GOLD 35D4-E026-77CA-135B
    [[nodiscard]] const std::optional<boot_shell::TaskSpec>& started()
        const noexcept
    {
        return started_;
    }

    /// True once the calling task has been suspended.
    // uses-cert: stamp GOLD F0EC-3442-D77D-63C7
    [[nodiscard]] bool suspended() const noexcept { return suspended_; }

    /// Records the spec unless a failure was set.
    [[nodiscard]] boot_shell::EspResult<void> createTask(
        const boot_shell::TaskSpec& spec) override;

private:
    /// Keeps the spec of the task that was started.
    // uses-cert: stamp GOLD 4FED-F415-30C1-5F2B
    void remember(const boot_shell::TaskSpec& spec) { started_ = spec; }

public:

    /// Records that the calling task was suspended.
    // uses-cert: stamp GOLD 8112-BDD0-1EFC-A12D
    void suspendCurrent() override { suspended_ = true; }

private:
    boot_shell::EspCode fault_ = boot_shell::kEspOk;
    std::optional<boot_shell::TaskSpec> started_;
    bool suspended_ = false;
};

/// One clock for the boot path: the time moves only when a delay passes.
// uses-cert: stamp GOLD 8B2D-C5E1-E6E7-9285
class FakeTimeline final : public core::IMonotonicClock,
                           public boot::IDelay {
public:
    /// Sets the uptime now.
    // uses-cert: stamp GOLD D391-6B82-858B-D924
    void setUptime(core::Delay<core::ms> uptime) noexcept
    {
        uptime_ = uptime;
    }

    /// The instant now.
    // uses-cert: stamp GOLD C04A-ACF5-441A-C877
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return test_time::at(uptime_);
    }

    /// Moves the time forward by the delay.
    // uses-cert: stamp GOLD 9022-21EA-9034-7FE4
    void wait(core::Delay<core::ms> duration) override
    {
        uptime_ = uptime_ + duration;
    }

private:
    core::Delay<core::ms> uptime_{0};
};

/// Wi-Fi station that the tests bring up and down.
// uses-cert: stamp GOLD E29B-30D8-5F92-3660
class FakeStation final : public boot::IWifi {
public:
    /// Brings the link up: the station holds the address the fake reports.
    // uses-cert: stamp GOLD 1291-9B3D-8912-6518
    void linkUp() noexcept { connected_ = true; }

    /// Brings the link down.
    // uses-cert: stamp GOLD 68DC-23C7-6A3F-3A94
    void linkDown() noexcept { connected_ = false; }

    /// Accepts the request and joins at once when the link is up.
    // uses-cert: stamp GOLD A047-25FF-A688-F57B
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override
    {
        static_cast<void>(credentials);
        return {};
    }

    /// True while the link is up.
    // uses-cert: stamp GOLD E4DE-F3D3-511F-0CE0
    [[nodiscard]] bool isConnected() const override { return connected_; }

    /// Fixed address of the fake station, empty when the link is down.
    // uses-cert: stamp GOLD C013-C1A1-18E2-C700
    [[nodiscard]] std::string ipAddress() const override
    {
        return connected_ ? std::string("192.0.2.1") : std::string();
    }

private:
    bool connected_ = false;
};

/// Stop condition that lets a loop run until the fake clock reaches a time.
/// It only reads the clock, so the number of periods follows from the time.
// uses-cert: stamp GOLD 2CB9-3368-81B6-5A08
class RunUntil final : public boot::IRunCondition {
public:
    /// Lets the loop run while the clock reads less than the limit.
    // uses-cert: stamp GOLD CE19-B100-71B8-9271
    RunUntil(const core::IMonotonicClock& clock,
             core::Delay<core::ms> limit) noexcept
        : clock_(clock), limit_(limit) {}

    /// True while the clock has not reached the limit.
    // uses-cert: stamp GOLD 3713-3C4F-15AF-3363
    [[nodiscard]] bool keepRunning() const override
    {
        return clock_.now().fromOrigin() < limit_;
    }

private:
    const core::IMonotonicClock& clock_;
    core::Delay<core::ms> limit_;
};

}  // namespace boot_shell_test
