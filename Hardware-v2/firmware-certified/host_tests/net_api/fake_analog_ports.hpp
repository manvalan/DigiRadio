// uses-cert: stamp-file GOLD 57CA-27A2-C990-7F67
/// @file
/// Fakes of the dispatcher's analog ports and of the clock.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "core/monotonic_clock.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"

namespace api_test {

/// A clock that reads what the test set.
// uses-cert: stamp GOLD 3E97-14BD-3F55-8F12
class FakeClock final : public core::IMonotonicClock {
public:
    /// Reading answered.
    std::uint32_t uptimeMs = 0;

    /// The set reading.
    // uses-cert: stamp GOLD 4466-9303-92FB-D122
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{uptimeMs}};
    }
};

/// What a switch of the analog domain was asked.
// uses-cert: stamp GOLD 99B4-15C9-8C76-C8D5
struct AnalogCalls {
    /// Power-on commands.
    std::size_t ons = 0;
    /// Power-off commands.
    std::size_t offs = 0;
    /// Clock reading of the last power-on.
    std::uint32_t onAtMs = 0;
    /// Source of the last token.
    std::optional<platform::CommandSource> source;
};

/// A control that answers success, or the failure when one is set.
// uses-cert: stamp GOLD 078B-5324-48F4-FCC6
class FakeAnalogSwitch final : public power::IAnalogControl {
public:
    /// Failure every command answers, when set.
    std::optional<platform::PlatformError> failure;
    /// The commands received.
    AnalogCalls calls;

    /// Notes a power-on.
    // uses-cert: stamp GOLD 87A8-CEEE-F376-2A02
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        std::uint32_t nowMs) override
    {
        ++calls.ons;
        calls.onAtMs = nowMs;
        calls.source = command.source();
        return answer();
    }

    /// Notes a power-off.
    // uses-cert: stamp GOLD 64C6-AAEA-5B30-2C85
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override
    {
        ++calls.offs;
        calls.source = command.source();
        return answer();
    }

    /// Not used by the endpoints.
    // uses-cert: stamp GOLD D17D-E3A2-2931-1916
    [[nodiscard]] power::AnalogStatus state(
        std::uint32_t /*nowMs*/) const override
    {
        return {power::AnalogState::Off, power::Refusal::None,
                power::PowerOrigin::None, power::AutoPreference::Off};
    }

private:
    /// The scripted outcome.
    // uses-cert: stamp GOLD 8751-5224-B8F2-68BB
    [[nodiscard]] platform::PlatformStatus answer() const
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

/// A preference held in memory that can refuse to be written.
// uses-cert: stamp GOLD 82F2-1885-FBA5-70CD
class FakeAutoStore final : public power::IAnalogPreference {
public:
    /// Failure set() answers, when set.
    std::optional<platform::PlatformError> failure;
    /// The value held.
    power::AutoPreference value = power::AutoPreference::Off;
    /// Writes asked.
    std::size_t writes = 0;

    /// The value held.
    // uses-cert: stamp GOLD 9ECA-8649-C397-1E85
    [[nodiscard]] power::AutoPreference current() const override
    {
        return value;
    }

    /// Stores the value unless a failure is set.
    // uses-cert: stamp GOLD B2C2-4B9E-8340-1BA4
    [[nodiscard]] platform::PlatformStatus set(
        const platform::ExplicitCommand& /*command*/,
        power::AutoPreference preference) override
    {
        ++writes;
        if (failure) {
            return std::unexpected(*failure);
        }
        value = preference;
        return {};
    }
};

}  // namespace api_test
