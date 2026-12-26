// uses-cert: stamp-file GOLD CD71-759B-818B-912E
/// @file
/// Test doubles of the ports of the battery shutdown.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "boot/wifi_roaming.hpp"
#include "power/ship_ports.hpp"

namespace power_test {

/// The shutdown bits of a charger, noting every call in one log.
// uses-cert: stamp GOLD 296F-0FE8-DD0B-18FC
class FakeShipControl final : public power::IShipControl {
public:
    /// The log every port of the rig writes in.
    // uses-cert: stamp GOLD CDBD-DC54-86FE-12DF
    explicit FakeShipControl(std::vector<std::string>& log) noexcept
        : log_{log}
    {
    }

    /// What VBUS_GD reads.
    power::VbusPresence input{power::VbusPresence::Absent};
    /// Whether every read and write fails.
    bool broken{false};
    /// Whether the delay is refused.
    bool delayRefused{false};

    /// Notes the read.
    // uses-cert: stamp GOLD 7E06-5531-D758-13C0
    [[nodiscard]] platform::PlatformResult<power::VbusPresence> readInput()
        override
    {
        log_.emplace_back("input");
        return answer(input);
    }

    /// Notes the delay asked.
    // uses-cert: stamp GOLD A67B-6D27-6C69-F565
    [[nodiscard]] platform::PlatformStatus armDelay(
        power::ShipDelay delay) override
    {
        log_.emplace_back(delay == power::ShipDelay::Delayed ? "delay"
                                                             : "immediate");
        if (delayRefused) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        return status();
    }

    /// Notes the cut.
    // uses-cert: stamp GOLD 9F68-2B77-2F74-A511
    [[nodiscard]] platform::PlatformStatus disableBatfet() override
    {
        log_.emplace_back("disable");
        return status();
    }

    /// Notes the end of the cut.
    // uses-cert: stamp GOLD F8BB-B301-D629-8887
    [[nodiscard]] platform::PlatformStatus enableBatfet() override
    {
        log_.emplace_back("enable");
        return status();
    }

    /// REG09 as zero.
    // uses-cert: stamp GOLD A570-99DD-C567-33B7
    [[nodiscard]] platform::PlatformResult<power::ShipBits> readShipBits()
        override
    {
        return answer(power::ShipBits{0});
    }

private:
    /// The value, or the error of a broken charger.
    template <typename Value>
    // uses-cert: stamp GOLD 93B7-483A-AB20-955A
    [[nodiscard]] platform::PlatformResult<Value> answer(Value value) const
    {
        if (broken) {
            return std::unexpected(platform::PlatformError::Nack);
        }
        return value;
    }

    /// Done, or the error of a broken charger.
    // uses-cert: stamp GOLD CD22-E3EF-9537-28BC
    [[nodiscard]] platform::PlatformStatus status() const
    {
        if (broken) {
            return std::unexpected(platform::PlatformError::Nack);
        }
        return {};
    }

    std::vector<std::string>& log_;
};

/// Keeps the traces it is given, noting each write in the log.
// uses-cert: stamp GOLD 536C-B9E2-7764-959F
class FakeShutdownTrace final : public power::IShutdownTrace {
public:
    /// The log every port of the rig writes in.
    // uses-cert: stamp GOLD 5205-0045-0E97-EA5F
    explicit FakeShutdownTrace(std::vector<std::string>& log) noexcept
        : log_{log}
    {
    }

    /// Notes and keeps the trace.
    // uses-cert: stamp GOLD B478-A538-68B2-3F9E
    [[nodiscard]] platform::PlatformStatus record(
        const power::ShutdownTrace& trace) override
    {
        log_.emplace_back("trace");
        written.push_back(trace);
        return {};
    }

    /// The last trace written.
    // uses-cert: stamp GOLD 897A-CF2D-9CD0-B333
    [[nodiscard]] std::optional<power::ShutdownTrace> last() const override
    {
        if (written.empty()) {
            return std::nullopt;
        }
        return written.back();
    }

    /// Every trace written, in order.
    std::vector<power::ShutdownTrace> written;

private:
    std::vector<std::string>& log_;
};

/// A trial the test sets.
// uses-cert: stamp GOLD 3CB9-6A92-318D-2A1D
class FakeImageTrial final : public power::IImageTrial {
public:
    /// Whether the image is on trial.
    bool trial{false};

    // uses-cert: stamp GOLD 67FB-92CD-B0E8-B8E2
    [[nodiscard]] bool onTrial() const override { return trial; }
};

/// An update the test sets.
// uses-cert: stamp GOLD 6FB3-6667-1CD3-B898
class FakeUpdate final : public boot::IOtaState {
public:
    /// Whether an update is being received.
    bool receiving{false};

    // uses-cert: stamp GOLD 45DE-84FA-89A1-C2A6
    [[nodiscard]] bool inProgress() const override { return receiving; }
};

}  // namespace power_test
