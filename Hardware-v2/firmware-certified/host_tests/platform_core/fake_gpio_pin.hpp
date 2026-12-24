// uses-cert: stamp-file GOLD 2766-D837-B2C8-F3AB
/// @file
/// Test double of one GPIO pin. It records the calls the driver made, in
/// order, and returns the levels and the single forced error that the test
/// set.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "core/pin_level.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/platform_error.hpp"

namespace platform_test {

/// Names of the calls, as they appear in the call log.
constexpr char kCallSetOutput[] = "setOutput";
constexpr char kCallReadLevel[] = "readLevel";
constexpr char kCallReleaseToHighZ[] = "releaseToHighZ";

/// GPIO pin fake: a pin that is either floating or driven to a level.
// uses-cert: stamp GOLD 48A0-5A32-BE5F-4929
class FakeGpioPin final : public platform::IGpioPin {
public:
    /// Direction the pin is in.
    enum class PinState { HighZ, Output };

    /// Sets the level an input pin reads from now on.
    // uses-cert: stamp GOLD 85A9-2FC4-E226-E489
    void setInputLevel(core::PinLevel level) noexcept { inputLevel_ = level; }

    /// Makes the next call fail with the given error, leaving the pin as it
    /// is. Only that one call is affected.
    // uses-cert: stamp GOLD 3224-B68D-6F02-F5B7
    void failNext(platform::PlatformError error) noexcept
    {
        forced_ = error;
    }

    /// Direction the pin is in now.
    // uses-cert: stamp GOLD 751B-8420-ACB8-5174
    [[nodiscard]] PinState state() const noexcept { return state_; }

    /// Level the pin drives, as the last setOutput left it.
    // uses-cert: stamp GOLD 58F9-7063-8C9E-BBC4
    [[nodiscard]] core::PinLevel outputLevel() const noexcept
    {
        return outputLevel_;
    }

    /// Names of the calls made so far, oldest first.
    // uses-cert: stamp GOLD DB9A-60EA-5919-52F8
    [[nodiscard]] const std::vector<std::string>& calls() const noexcept
    {
        return calls_;
    }

    /// Records the call and drives the level, unless a failure is forced.
    // uses-cert: stamp GOLD 8023-7D1D-3259-431B
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override
    {
        calls_.emplace_back(kCallSetOutput);
        if (const auto error = takeForcedError()) {
            return std::unexpected(*error);
        }
        state_ = PinState::Output;
        outputLevel_ = level;
        return {};
    }

    /// Records the call and reads the pin: the drive level when it is an
    /// output, the configured level otherwise.
    // uses-cert: stamp GOLD 30E6-AEC3-3E16-8CBC
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        calls_.emplace_back(kCallReadLevel);
        if (const auto error = takeForcedError()) {
            return std::unexpected(*error);
        }
        return state_ == PinState::Output ? outputLevel_ : inputLevel_;
    }

    /// Records the call and puts the pin back in input with no pull.
    // uses-cert: stamp GOLD 24C3-ADF4-BF69-7DD9
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        calls_.emplace_back(kCallReleaseToHighZ);
        if (const auto error = takeForcedError()) {
            return std::unexpected(*error);
        }
        state_ = PinState::HighZ;
        return {};
    }

private:
    /// Returns the forced error, if any, and clears it.
    // uses-cert: stamp GOLD A978-34C6-22C6-ABF1
    [[nodiscard]] std::optional<platform::PlatformError> takeForcedError()
        const noexcept
    {
        const std::optional<platform::PlatformError> error = forced_;
        forced_.reset();
        return error;
    }

    PinState state_ = PinState::HighZ;
    core::PinLevel outputLevel_ = core::PinLevel::Low;
    core::PinLevel inputLevel_ = core::PinLevel::Low;
    mutable std::optional<platform::PlatformError> forced_;
    mutable std::vector<std::string> calls_;
};

}  // namespace platform_test
