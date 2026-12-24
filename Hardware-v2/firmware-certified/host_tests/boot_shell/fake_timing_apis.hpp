// uses-cert: stamp-file GOLD 0D9B-E154-2F50-83B9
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
// uses-cert: stamp GOLD 9545-C502-709C-4B64
class FakeEspClockApi final : public boot_shell::IEspClockApi {
public:
    /// Sets the microseconds reported from now on.
    // uses-cert: stamp GOLD D9EA-E3F2-D320-FBBC
    void setMicros(std::uint64_t micros) noexcept { micros_ = micros; }

    /// Microseconds set by the test.
    // uses-cert: stamp GOLD 0115-363E-07C1-6352
    [[nodiscard]] std::uint64_t microsSinceBoot() const override
    {
        return micros_;
    }

private:
    std::uint64_t micros_ = 0;
};

/// Delay seam that records every delay asked for.
// uses-cert: stamp GOLD 4D81-B97F-14E9-CA3B
class FakeEspDelayApi final : public boot_shell::IEspDelayApi {
public:
    /// Every delay asked for, in order.
    // uses-cert: stamp GOLD 3306-E00C-ABFA-AA93
    [[nodiscard]] const std::vector<core::Delay<core::ms>>& delays()
        const noexcept
    {
        return delays_;
    }

    /// Records the delay.
    // uses-cert: stamp GOLD 6209-E804-A32F-8B60
    void delay(core::Delay<core::ms> duration) override
    {
        delays_.push_back(duration);
    }

private:
    std::vector<core::Delay<core::ms>> delays_;
};

/// Task seam that records the spec of the last task and can fail to start.
// uses-cert: stamp GOLD 031E-3FE4-BCC5-8623
class FakeEspTaskApi final : public boot_shell::IEspTaskApi {
public:
    /// Makes every later start fail with the given code, or succeed again
    /// with kEspOk.
    // uses-cert: stamp GOLD 75F2-AE18-8C30-5B9C
    void failWith(boot_shell::EspCode code) noexcept { fault_ = code; }

    /// Spec of the last task started, when one was started.
    // uses-cert: stamp GOLD A8E8-8D17-47B4-3BC1
    [[nodiscard]] const std::optional<boot_shell::TaskSpec>& started()
        const noexcept
    {
        return started_;
    }

    /// True once the calling task has been suspended.
    // uses-cert: stamp GOLD 6346-CE2C-3C50-4E75
    [[nodiscard]] bool suspended() const noexcept { return suspended_; }

    /// Records the spec unless a failure was set.
    [[nodiscard]] boot_shell::EspResult<void> createTask(
        const boot_shell::TaskSpec& spec) override;

private:
    /// Keeps the spec of the task that was started.
    // uses-cert: stamp GOLD DBFE-8E3E-5D0A-12DD
    void remember(const boot_shell::TaskSpec& spec) { started_ = spec; }

public:

    /// Records that the calling task was suspended.
    // uses-cert: stamp GOLD 9F67-A481-97E6-A08C
    void suspendCurrent() override { suspended_ = true; }

private:
    boot_shell::EspCode fault_ = boot_shell::kEspOk;
    std::optional<boot_shell::TaskSpec> started_;
    bool suspended_ = false;
};

/// One clock for the boot path: the time moves only when a delay passes.
// uses-cert: stamp GOLD 2E3D-4C27-4EDC-B785
class FakeTimeline final : public core::IMonotonicClock,
                           public boot::IDelay {
public:
    /// Sets the uptime now.
    // uses-cert: stamp GOLD 4D51-7FC1-8A6B-9242
    void setUptime(core::Delay<core::ms> uptime) noexcept
    {
        uptime_ = uptime;
    }

    /// The instant now.
    // uses-cert: stamp GOLD F31A-0A03-60D3-BA5D
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return test_time::at(uptime_);
    }

    /// Moves the time forward by the delay.
    // uses-cert: stamp GOLD 074E-A235-0B37-BFB9
    void wait(core::Delay<core::ms> duration) override
    {
        uptime_ = uptime_ + duration;
    }

private:
    core::Delay<core::ms> uptime_{0};
};

/// Wi-Fi station that the tests bring up and down.
// uses-cert: stamp GOLD 8766-4009-AA88-8B72
class FakeStation final : public boot::IWifi {
public:
    /// Brings the link up: the station holds the address the fake reports.
    // uses-cert: stamp GOLD ADD3-03F5-BBC9-BE25
    void linkUp() noexcept { connected_ = true; }

    /// Brings the link down.
    // uses-cert: stamp GOLD F497-4719-FB2A-BF09
    void linkDown() noexcept { connected_ = false; }

    /// Accepts the request and joins at once when the link is up.
    // uses-cert: stamp GOLD 9858-F9EF-B012-A4F3
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override
    {
        static_cast<void>(credentials);
        return {};
    }

    /// True while the link is up.
    // uses-cert: stamp GOLD 4C06-4ED7-3D98-7EE3
    [[nodiscard]] bool isConnected() const override { return connected_; }

    /// Fixed address of the fake station, empty when the link is down.
    // uses-cert: stamp GOLD 9850-827C-566F-95AE
    [[nodiscard]] std::string ipAddress() const override
    {
        return connected_ ? std::string("192.0.2.1") : std::string();
    }

private:
    bool connected_ = false;
};

/// Stop condition that lets a loop run until the fake clock reaches a time.
/// It only reads the clock, so the number of periods follows from the time.
// uses-cert: stamp GOLD F74D-F14C-FE95-973C
class RunUntil final : public boot::IRunCondition {
public:
    /// Lets the loop run while the clock reads less than the limit.
    // uses-cert: stamp GOLD B090-A186-C0E5-1523
    RunUntil(const core::IMonotonicClock& clock,
             core::Delay<core::ms> limit) noexcept
        : clock_(clock), limit_(limit) {}

    /// True while the clock has not reached the limit.
    // uses-cert: stamp GOLD B2CC-78A3-0E9F-66D5
    [[nodiscard]] bool keepRunning() const override
    {
        return clock_.now().fromOrigin() < limit_;
    }

private:
    const core::IMonotonicClock& clock_;
    core::Delay<core::ms> limit_;
};

}  // namespace boot_shell_test
