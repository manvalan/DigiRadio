// uses-cert: stamp-file GOLD C2CB-55DE-3C28-974D
/// @file
/// A validated request to drive one pin, parsed from its text fields.
#pragma once

#include <cstdint>
#include <string_view>

#include "core/bounded.hpp"
#include "core/gpio_number.hpp"
#include "core/pin_level.hpp"
#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "platform/probe_constants.hpp"

namespace platform {

/// The text fields of a probe request, as the caller received them.
// uses-cert: stamp GOLD AF1D-0F22-97DE-5582
struct ProbeFields {
    /// Number of the GPIO to drive.
    std::string_view gpio;
    /// Level to drive, "0" or "1".
    std::string_view level;
    /// Time to hold the level, in seconds.
    std::string_view seconds;
};

/// Time one probe may last, always inside ProbeDurationRange.
using ProbeDuration = core::Bounded<core::Delay<core::s>, ProbeDurationRange>;

/// Whether a probe may drive the GPIO. The analog enable and BOOT pins are
/// refused even if the allowed list ever named them.
[[nodiscard]] bool isProbeGpio(core::GpioNumber gpio) noexcept;

/// A probe request whose values are all in range. It can only be built by
/// parse, so holding one means the values were accepted.
// uses-cert: stamp GOLD 1281-44E8-1181-8F3A
class ProbeRequest {
public:
    /// Parses the fields. Any value that is not a plain decimal number in
    /// range is refused with BadArgument, never corrected.
    [[nodiscard]] static PlatformResult<ProbeRequest> parse(
        const ProbeFields& fields);

    /// GPIO to drive.
    // uses-cert: stamp GOLD F31D-6642-21C8-51EB
    [[nodiscard]] core::GpioNumber gpio() const noexcept { return gpio_; }

    /// Level to drive.
    // uses-cert: stamp GOLD 72AD-1E37-36B4-160B
    [[nodiscard]] core::PinLevel level() const noexcept { return level_; }

    /// Time to hold the level.
    // uses-cert: stamp GOLD 29B8-B97C-1E90-4A09
    [[nodiscard]] ProbeDuration duration() const noexcept
    {
        return duration_;
    }

private:
    /// Keeps values that parse has already checked.
    // uses-cert: stamp GOLD 5B11-F9BB-4869-F962
    ProbeRequest(core::GpioNumber gpio, core::PinLevel level,
                 ProbeDuration duration) noexcept
        : gpio_(gpio), level_(level), duration_(duration)
    {
    }

    core::GpioNumber gpio_;
    core::PinLevel level_;
    ProbeDuration duration_;
};

}  // namespace platform
