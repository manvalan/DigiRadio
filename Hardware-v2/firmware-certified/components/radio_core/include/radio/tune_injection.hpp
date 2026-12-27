// uses-cert: stamp-file GOLD FAB1-AB75-A9B4-B128
/// @file
/// The side of the local oscillator that DAB_TUNE_FREQ asks for, and the
/// port the DAB tuner reads it from.
#pragma once

#include <cstdint>

namespace radio {

/// INJECTION, bits 1:0 of ARG1 of DAB_TUNE_FREQ (AN649).
enum class TuneInjection : std::uint8_t {
    /// The chip chooses: what the release always sends.
    Automatic = 0,
    /// Low side injection.
    Low = 1,
    /// High side injection.
    High = 2,
};

/// Tells the DAB tuner which injection to ask for at each tune.
// uses-cert: stamp GOLD C6C6-41C7-B7CB-A9D4
class ITuneInjection {
public:
    /// Lets the concrete port release its resources.
    virtual ~ITuneInjection() = default;

    /// The injection of the next tune.
    [[nodiscard]] virtual TuneInjection injection() const noexcept = 0;
};

/// The injection a port asks for; Automatic without a port, as in the
/// release.
[[nodiscard]] TuneInjection injectionOf(const ITuneInjection* port) noexcept;

}  // namespace radio
