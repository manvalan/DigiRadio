// uses-cert: stamp-file GOLD AAF5-B245-20E7-6DAF
/// @file
/// A validated request to drive one pin, parsed from its text fields.
#pragma once

#include <cstdint>
#include <string_view>

#include "core/bounded.hpp"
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
[[nodiscard]] bool isProbeGpio(std::uint32_t gpio) noexcept;

/// A probe request whose values are all in range. It can only be built by
/// parse, so holding one means the values were accepted.
// uses-cert: stamp GOLD D767-340B-9200-9ACA
class ProbeRequest {
public:
    /// Parses the fields. Any value that is not a plain decimal number in
    /// range is refused with BadArgument, never corrected.
    [[nodiscard]] static PlatformResult<ProbeRequest> parse(
        const ProbeFields& fields);

    /// GPIO to drive.
    // uses-cert: stamp GOLD 2719-9079-80CF-616B
    [[nodiscard]] std::uint8_t gpio() const noexcept { return gpio_; }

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
    // uses-cert: stamp GOLD C556-2535-5FCB-AE2F
    ProbeRequest(std::uint8_t gpio, core::PinLevel level,
                 ProbeDuration duration) noexcept
        : gpio_(gpio), level_(level), duration_(duration)
    {
    }

    std::uint8_t gpio_;
    core::PinLevel level_;
    ProbeDuration duration_;
};

}  // namespace platform
