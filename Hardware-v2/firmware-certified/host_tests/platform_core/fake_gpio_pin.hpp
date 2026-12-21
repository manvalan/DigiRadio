// uses-cert: stamp-file GOLD F81F-DC64-742D-8CF6
/// @file
/// Test double of one GPIO pin. It records the calls the driver made, in
/// order, and returns the levels and the single forced error that the test
/// set.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "platform/gpio_pin.hpp"
#include "platform/platform_error.hpp"

namespace platform_test {

/// Names of the calls, as they appear in the call log.
constexpr char kCallSetOutput[] = "setOutput";
constexpr char kCallReadLevel[] = "readLevel";
constexpr char kCallReleaseToHighZ[] = "releaseToHighZ";

/// GPIO pin fake: a pin that is either floating or driven to a level.
// uses-cert: stamp GOLD 5067-3F4D-239A-FD92
class FakeGpioPin final : public platform::IGpioPin {
public:
    /// Direction the pin is in.
    enum class PinState { HighZ, Output };

    /// Sets the level an input pin reads from now on.
    // uses-cert: stamp GOLD 417F-E4A4-F5E4-B473
    void setInputLevel(std::uint8_t level) noexcept { inputLevel_ = level; }

    /// Makes the next call fail with the given error, leaving the pin as it
    /// is. Only that one call is affected.
    // uses-cert: stamp GOLD 3605-DDC3-DF42-8F08
    void failNext(platform::PlatformError error) noexcept
    {
        forced_ = error;
    }

    /// Direction the pin is in now.
    // uses-cert: stamp GOLD FBD3-4EF4-BF98-DA63
    [[nodiscard]] PinState state() const noexcept { return state_; }

    /// Level the pin drives, as the last setOutput left it.
    // uses-cert: stamp GOLD AB9F-FFD2-30FF-0B78
    [[nodiscard]] std::uint8_t outputLevel() const noexcept
    {
        return outputLevel_;
    }

    /// Names of the calls made so far, oldest first.
    // uses-cert: stamp GOLD 320C-5CB9-C738-7798
    [[nodiscard]] const std::vector<std::string>& calls() const noexcept
    {
        return calls_;
    }

    /// Records the call and drives the level, unless a failure is forced.
    // uses-cert: stamp GOLD 54A5-CCC6-F7F3-4759
    [[nodiscard]] platform::PlatformStatus setOutput(
        std::uint8_t level) override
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
    // uses-cert: stamp GOLD DD66-E1B3-EC55-560F
    [[nodiscard]] platform::PlatformResult<std::uint8_t> readLevel()
        const override
    {
        calls_.emplace_back(kCallReadLevel);
        if (const auto error = takeForcedError()) {
            return std::unexpected(*error);
        }
        return state_ == PinState::Output ? outputLevel_ : inputLevel_;
    }

    /// Records the call and puts the pin back in input with no pull.
    // uses-cert: stamp GOLD DCB6-A3C6-896E-5298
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
    // uses-cert: stamp GOLD 5EF3-17B5-2A17-D06D
    [[nodiscard]] std::optional<platform::PlatformError> takeForcedError()
        const noexcept
    {
        const std::optional<platform::PlatformError> error = forced_;
        forced_.reset();
        return error;
    }

    PinState state_ = PinState::HighZ;
    std::uint8_t outputLevel_ = 0;
    std::uint8_t inputLevel_ = 0;
    mutable std::optional<platform::PlatformError> forced_;
    mutable std::vector<std::string> calls_;
};

}  // namespace platform_test
