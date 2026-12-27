// uses-cert: stamp-file GOLD EE35-F3C2-BB6D-1237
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
// uses-cert: stamp GOLD C8C3-A8D4-D100-E889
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
    /// How many of the next cuts are refused.
    int cutsRefused{0};
    /// Whether REG09 fails to read while the rest answers.
    bool bitsUnread{false};
    /// What REG09 reads.
    power::ShipBits bits{0};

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
    // uses-cert: stamp GOLD 1BE2-3134-FB72-7686
    [[nodiscard]] platform::PlatformStatus disableBatfet() override
    {
        log_.emplace_back("disable");
        if (cutsRefused > 0) {
            --cutsRefused;
            return std::unexpected(platform::PlatformError::Driver);
        }
        return status();
    }

    /// Notes the end of the cut.
    // uses-cert: stamp GOLD F8BB-B301-D629-8887
    [[nodiscard]] platform::PlatformStatus enableBatfet() override
    {
        log_.emplace_back("enable");
        return status();
    }

    /// REG09 as bits, unless unread.
    // uses-cert: stamp GOLD 0347-06FF-E5DB-BD57
    [[nodiscard]] platform::PlatformResult<power::ShipBits> readShipBits()
        override
    {
        if (bitsUnread) {
            return std::unexpected(platform::PlatformError::Nack);
        }
        return answer(bits);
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
// uses-cert: stamp GOLD DCBD-A901-2800-0D6B
class FakeShutdownTrace final : public power::IShutdownTrace {
public:
    /// The log every port of the rig writes in.
    // uses-cert: stamp GOLD 5205-0045-0E97-EA5F
    explicit FakeShutdownTrace(std::vector<std::string>& log) noexcept
        : log_{log}
    {
    }

    /// Notes and keeps the trace.
    // uses-cert: stamp GOLD 532D-126C-5D67-5DF9
    [[nodiscard]] platform::PlatformStatus record(
        const power::ShutdownTrace& trace) override
    {
        log_.emplace_back("trace");
        if (refused) {
            return std::unexpected(platform::PlatformError::Driver);
        }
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
    /// Whether every write fails.
    bool refused{false};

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
