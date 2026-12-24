// uses-cert: stamp-file GOLD 4D01-81D4-A72A-A081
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
// uses-cert: stamp GOLD 5E4A-FBCA-3D45-5A44
class FakeClock final : public core::IMonotonicClock {
public:
    /// Reading answered.
    std::uint32_t uptimeMs = 0;

    /// The set reading.
    // uses-cert: stamp GOLD A046-850D-AED5-C036
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{uptimeMs}};
    }
};

/// What a switch of the analog domain was asked.
// uses-cert: stamp GOLD 96D8-1E13-F113-B75D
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
// uses-cert: stamp GOLD 6BF2-E23C-DFA4-B965
class FakeAnalogSwitch final : public power::IAnalogControl {
public:
    /// Failure every command answers, when set.
    std::optional<platform::PlatformError> failure;
    /// The commands received.
    AnalogCalls calls;

    /// Notes a power-on.
    // uses-cert: stamp GOLD 9825-CEE9-7DE9-C087
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        core::Instant<core::ms> now) override
    {
        ++calls.ons;
        calls.onAtMs =
            static_cast<std::uint32_t>(now.fromOrigin().value());
        calls.source = command.source();
        return answer();
    }

    /// Notes a power-off.
    // uses-cert: stamp GOLD 290F-E1B8-A030-26A2
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override
    {
        ++calls.offs;
        calls.source = command.source();
        return answer();
    }

    /// Not used by the endpoints.
    // uses-cert: stamp GOLD 1BB3-9B41-DB3C-C826
    [[nodiscard]] power::AnalogStatus state(
        core::Instant<core::ms> /*now*/) const override
    {
        return {power::AnalogState::Off, power::Refusal::None,
                power::PowerOrigin::None, power::AutoPreference::Off};
    }

private:
    /// The scripted outcome.
    // uses-cert: stamp GOLD 9BA2-43D8-8623-47E8
    [[nodiscard]] platform::PlatformStatus answer() const
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }
};

/// A preference held in memory that can refuse to be written.
// uses-cert: stamp GOLD 5B25-0BCB-91EC-F98D
class FakeAutoStore final : public power::IAnalogPreference {
public:
    /// Failure set() answers, when set.
    std::optional<platform::PlatformError> failure;
    /// The value held.
    power::AutoPreference value = power::AutoPreference::Off;
    /// Writes asked.
    std::size_t writes = 0;

    /// The value held.
    // uses-cert: stamp GOLD C61B-091A-8F3F-1A60
    [[nodiscard]] power::AutoPreference current() const override
    {
        return value;
    }

    /// Stores the value unless a failure is set.
    // uses-cert: stamp GOLD 5928-DA69-D285-9DBE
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
