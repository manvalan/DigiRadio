// uses-cert: stamp-file GOLD 5409-F8BB-037B-5990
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
#include "boot/clock.hpp"
#include "boot/delay.hpp"
#include "boot/run_condition.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_clock_api.hpp"
#include "boot_shell/esp_delay_api.hpp"
#include "boot_shell/esp_task_api.hpp"
#include "boot_shell/esp_values.hpp"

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
// uses-cert: stamp GOLD BE20-836F-D8AD-D876
class FakeEspDelayApi final : public boot_shell::IEspDelayApi {
public:
    /// Every delay asked for, in order.
    // uses-cert: stamp GOLD BF77-E877-7D6B-1006
    [[nodiscard]] const std::vector<std::uint32_t>& delays() const noexcept
    {
        return delays_;
    }

    /// Records the delay.
    // uses-cert: stamp GOLD C47F-1379-98DD-44A3
    void delayMs(std::uint32_t milliseconds) override
    {
        delays_.push_back(milliseconds);
    }

private:
    std::vector<std::uint32_t> delays_;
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
// uses-cert: stamp GOLD B11D-E647-E2DB-E30A
class FakeTimeline final : public boot::IClock, public boot::IDelay {
public:
    /// Sets the uptime now, in milliseconds.
    // uses-cert: stamp GOLD 9C4C-0B32-23A3-CC2E
    void setNowMs(std::uint32_t milliseconds) noexcept
    {
        nowMs_ = milliseconds;
    }

    /// Uptime now, in milliseconds.
    // uses-cert: stamp GOLD 7BFA-0851-41FA-A8AA
    [[nodiscard]] std::uint32_t nowMs() const override { return nowMs_; }

    /// Moves the time forward by the delay.
    // uses-cert: stamp GOLD FE2A-B8EB-0738-BBB9
    void waitMs(std::uint32_t milliseconds) override
    {
        nowMs_ += milliseconds;
    }

private:
    std::uint32_t nowMs_ = 0;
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
// uses-cert: stamp GOLD 0B32-CAEB-F963-3508
class RunUntil final : public boot::IRunCondition {
public:
    /// Lets the loop run while the clock reads less than the limit.
    // uses-cert: stamp GOLD 63C3-2129-CA2F-2145
    RunUntil(const boot::IClock& clock, std::uint32_t limitMs) noexcept
        : clock_(clock), limitMs_(limitMs) {}

    /// True while the clock has not reached the limit.
    // uses-cert: stamp GOLD 17D3-11EC-1467-E44F
    [[nodiscard]] bool keepRunning() const override
    {
        return clock_.nowMs() < limitMs_;
    }

private:
    const boot::IClock& clock_;
    std::uint32_t limitMs_;
};

}  // namespace boot_shell_test
