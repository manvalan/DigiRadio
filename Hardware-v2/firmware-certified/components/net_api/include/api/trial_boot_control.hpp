// uses-cert: stamp-file GOLD 85C8-D0C7-6BA0-D2F9
/// @file
/// Port of the trial image for POWER_UP and the DAB injection, kept in RAM
/// only. Never composed in a release.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string_view>

namespace api {

/// INJECTION of DAB_TUNE_FREQ the next DAB tunes ask for.
enum class TrialInjectionMode : std::uint8_t {
    /// The chip chooses, as in the release.
    Automatic,
    /// Low side.
    Low,
    /// High side.
    High,
};

/// Why a trial of POWER_UP was refused.
enum class TrialPowerUpRefusal : std::uint8_t {
    /// A value is outside the range the chip accepts.
    OutOfRange,
};

/// Values of POWER_UP; an empty one is not set.
// uses-cert: stamp GOLD 5F3A-CF43-A301-DF5B
struct TrialPowerUpValues {
    /// IBIAS (ARG3).
    std::optional<std::uint8_t> ibias{};
    /// IBIAS_RUN (ARG13).
    std::optional<std::uint8_t> ibiasRun{};
    /// CTUN (ARG8).
    std::optional<std::uint8_t> ctun{};
    /// TR_SIZE (ARG2 bits 3:0).
    std::optional<std::uint8_t> trSize{};
    /// ARG9.
    std::optional<std::uint8_t> arg9{};
};

/// A boot with trial values that failed and fell back to the factory.
// uses-cert: stamp GOLD 2EB0-75B0-9BD6-9D88
struct TrialPowerUpFailure {
    /// The values dropped.
    TrialPowerUpValues discarded;
    /// Why the boot with them failed.
    std::string_view error;
};

/// Where the trial of POWER_UP stands.
// uses-cert: stamp GOLD 30E5-D86D-F9A9-73E1
struct TrialPowerUpView {
    /// Every value of the factory.
    TrialPowerUpValues factory;
    /// Every value of the next analog power-on.
    TrialPowerUpValues next;
    /// The values of the trial still to try.
    TrialPowerUpValues pending;
    /// The last boot with trial values that failed, if any.
    std::optional<TrialPowerUpFailure> fallback{};
};

/// POWER_UP and the injection of the trial, in RAM only.
// uses-cert: stamp GOLD 47A7-5C1E-EC52-34BB
class ITrialBoot {
public:
    /// Lets the concrete port release its resources.
    virtual ~ITrialBoot() = default;

    /// The trial of POWER_UP now.
    [[nodiscard]] virtual TrialPowerUpView powerUp() const = 0;

    /// Puts the values set over the pending ones; the next analog
    /// power-on boots with them. OutOfRange changes nothing.
    [[nodiscard]] virtual std::expected<void, TrialPowerUpRefusal> adopt(
        const TrialPowerUpValues& values) = 0;

    /// The injection of the next DAB tunes.
    [[nodiscard]] virtual TrialInjectionMode injection() const = 0;

    /// The next DAB tunes ask for this injection.
    virtual void choose(TrialInjectionMode mode) = 0;

    /// Factory POWER_UP and automatic injection again.
    virtual void clear() = 0;
};

}  // namespace api
