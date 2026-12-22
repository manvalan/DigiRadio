// uses-cert: stamp-file GOLD 77EF-8E5E-7AD7-6A6C
/// @file
/// The share of the audio test that only the Bluetooth module can answer.
/// Port as proposed in the element file of the BT1058 (B1).
#pragma once

#include <cstdint>
#include <optional>
#include <variant>

#include "core/point.hpp"
#include "core/quantity.hpp"

namespace bt1058 {

/// Why the A2DP line failed.
enum class A2dpFailure : std::uint8_t {
    ModuleFault,
    Unsupported,
    NotStreaming,
};

/// Why it was not tried.
enum class A2dpSkip : std::uint8_t { AnalogOff, ModuleNotReady, NoSpeaker };

/// The module is streaming.
// uses-cert: stamp GOLD C20A-55D6-899F-EA11
struct A2dpPass {};

/// The line failed.
// uses-cert: stamp GOLD 9115-FC0E-675C-00B0
struct A2dpFail {
    /// Cause.
    A2dpFailure why;
};

/// The line cannot be tried.
// uses-cert: stamp GOLD F93E-0243-3684-54E9
struct A2dpNotRun {
    /// Cause.
    A2dpSkip why;
};

/// Outcome of the module's side.
using A2dpOutcome = std::variant<A2dpPass, A2dpFail, A2dpNotRun>;

/// State of the A2DP link, read without waiting. Any task may call it.
// uses-cert: stamp GOLD 3025-C23D-F144-442B
class IA2dpProbe {
public:
    /// Lets the concrete probe release its resources.
    virtual ~IA2dpProbe() = default;

    /// Asks the module task for a fresh reading.
    virtual void refresh() noexcept = 0;

    /// The outcome from a reading not older than since; empty while none
    /// has come.
    [[nodiscard]] virtual std::optional<A2dpOutcome> check(
        core::Instant<core::ms> since) const = 0;
};

}  // namespace bt1058
